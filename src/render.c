//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
#include "debugmalloc.h"

#include "render.h"
#include "globals.h"
#include <math.h>
#include <string.h>

const char FLOOR_SHADING[] = {' ', '.', '\'', '`', '^', '"', ',', ':', ';', 'i', 'l', 'I', '!', '>', '<', '~', '+', '_', '-', '?', ']', '[', '}', '{', '1', ')', '(', '|', '\\', '/', 't', 'f', 'j', 'r', 'x', 'n', 'u', 'v', 'c', 'z', 'X', 'Y', 'U', 'J', 'C', 'L', 'Q', '0', 'O', 'Z', 'm', 'w', 'q', 'p', 'd', 'b', 'k', 'h', 'a', 'o', '*', '#', 'M', 'W', '&', '8', '%', 'B', '@', '$'};
const char SHADING[] = {' ', '.', '\'', '`', '^', '"', ',', ':', ';', 'i', 'l', 'I', '!', '>', '<', '~', '+', '_', '-', '?', ']', '[', '}', '{', '1', ')', '(', '|', '\\', '/', 't', 'f', 'j', 'r', 'x', 'n', 'u', 'v', 'c', 'z', 'X', 'Y', 'U', 'J', 'C', 'L', 'Q', '0', 'O', 'Z', 'm', 'w', 'q', 'p', 'd', 'b', 'k', 'h', 'a', 'o', '*', '#', 'M', 'W', '&', '8', '%', 'B', '@', '$'};

#define SHADING_COUNT (sizeof(SHADING)/sizeof(SHADING[0]))
#define FLOOR_SHADING_COUNT (sizeof(FLOOR_SHADING)/sizeof(FLOOR_SHADING[0]))

char get_shade(double distance_to_wall) {
    if (distance_to_wall >= player.render_distance)
        return SHADING[0];

    double fraction = distance_to_wall / player.render_distance;
    int index = (int)(fraction * (SHADING_COUNT - 1));
    index = SHADING_COUNT - 1 - index;
    return SHADING[index];
}

typedef struct ThArr {
    pthread_t *Th;
    int width;
    pthread_mutex_t mtx;
    pthread_cond_t start_cv;
    pthread_cond_t done_cv;
    int frame_id;
    int remaining;
    bool running;
} ThArr;

ThArr ScreenWorkers = {0};

static void render_single_column(int x) {
    double ray_angle = (player.a - player.fov / 2.0) + ((double)x / (double)output_screen.width) * player.fov;
    double distance_to_wall = 0;
    double eye_x = sin(ray_angle);
    double eye_y = cos(ray_angle);
    bool hit_wall = false;

    while (!hit_wall && distance_to_wall < player.render_distance) {
        distance_to_wall += 0.1;
        int test_x = (int)floor(player.x + eye_x * distance_to_wall);
        int test_y = (int)floor(player.y + eye_y * distance_to_wall);
        if (test_x < 0 || test_x >= game_map.width || test_y < 0 || test_y >= game_map.height) {
            hit_wall = true;
            distance_to_wall = player.render_distance;
        } else if (game_map.m[test_y * game_map.width + test_x] == '#') {
            hit_wall = true;
        }
    }

    int ceiling = (int)((output_screen.height / 2.0) - output_screen.height / distance_to_wall);
    int floor_y = output_screen.height - ceiling;

    char shade = get_shade(distance_to_wall);
    for (int y = 0; y < output_screen.height; y++) {
        if (y < ceiling) {
            output_screen.display[y][x] = ' ';
        } else if (y >= ceiling && y <= floor_y) {
            output_screen.display[y][x] = shade;
        } else {
            double b = 1.0 - (y - output_screen.height / 2.0) / (output_screen.height / 2.0);
            int index = (int)(b * (FLOOR_SHADING_COUNT - 1));
            if (index < 0) index = 0;
            if (index >= FLOOR_SHADING_COUNT) index = FLOOR_SHADING_COUNT - 1;
            index = FLOOR_SHADING_COUNT - 1 - index;
            output_screen.display[y][x] = FLOOR_SHADING[index];
        }
    }
}

void *calc_column(void *z) {
    int x = (int)(intptr_t)z;
    int local_frame = 0;

    while (1) {
        pthread_mutex_lock(&ScreenWorkers.mtx);
        while (ScreenWorkers.running && ScreenWorkers.frame_id == local_frame) {
            pthread_cond_wait(&ScreenWorkers.start_cv, &ScreenWorkers.mtx);
        }
        if (!ScreenWorkers.running) {
            pthread_mutex_unlock(&ScreenWorkers.mtx);
            return NULL;
        }
        local_frame = ScreenWorkers.frame_id;
        pthread_mutex_unlock(&ScreenWorkers.mtx);

        render_single_column(x);

        pthread_mutex_lock(&ScreenWorkers.mtx);
        ScreenWorkers.remaining--;
        if (ScreenWorkers.remaining == 0) {
            pthread_cond_signal(&ScreenWorkers.done_cv);
        }
        pthread_mutex_unlock(&ScreenWorkers.mtx);
    }
}

static void init_screen_workers(int width) {
    ScreenWorkers.Th = malloc(sizeof(pthread_t) * width);
    if (!ScreenWorkers.Th) {
        printf("Failed to allocate screen worker memory\n");
        return;
    }

    pthread_mutex_init(&ScreenWorkers.mtx, NULL);
    pthread_cond_init(&ScreenWorkers.start_cv, NULL);
    pthread_cond_init(&ScreenWorkers.done_cv, NULL);

    ScreenWorkers.width = width;
    ScreenWorkers.frame_id = 0;
    ScreenWorkers.remaining = 0;
    ScreenWorkers.running = true;

    for (int x = 0; x < width; x++) {
        pthread_create(&ScreenWorkers.Th[x], NULL, calc_column, (void *)(intptr_t)x);
    }
}

void free_screen_workers() {
    if (!ScreenWorkers.Th) return;

    pthread_mutex_lock(&ScreenWorkers.mtx);
    ScreenWorkers.running = false;
    pthread_cond_broadcast(&ScreenWorkers.start_cv);
    pthread_mutex_unlock(&ScreenWorkers.mtx);

    for (int x = 0; x < ScreenWorkers.width; x++) {
        pthread_join(ScreenWorkers.Th[x], NULL);
    }

    free(ScreenWorkers.Th);
    ScreenWorkers.Th = NULL;
    ScreenWorkers.width = 0;

    pthread_mutex_destroy(&ScreenWorkers.mtx);
    pthread_cond_destroy(&ScreenWorkers.start_cv);
    pthread_cond_destroy(&ScreenWorkers.done_cv);
}

void render_frame() {
    if (!output_screen.display || output_screen.width <= 0 || output_screen.height <= 0)
        return;

    if (output_screen.width != ScreenWorkers.width) {
        free_screen_workers();
        init_screen_workers(output_screen.width);
        if (!ScreenWorkers.Th) return;
    }

    pthread_mutex_lock(&ScreenWorkers.mtx);
    ScreenWorkers.remaining = ScreenWorkers.width;
    ScreenWorkers.frame_id++;
    pthread_cond_broadcast(&ScreenWorkers.start_cv);
    while (ScreenWorkers.remaining > 0) {
        pthread_cond_wait(&ScreenWorkers.done_cv, &ScreenWorkers.mtx);
    }
    pthread_mutex_unlock(&ScreenWorkers.mtx);
}
