//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
/**
 * @file render.c
 * @brief 3D raycasting képkocka renderelés és minimap megjelenítés.
 *
 * Ez a fájl implementálja a render.h-ban deklarált függvényeket. A fő
 * függvény a render_frame(), amely párhuzamosan (pthread szálakkal) számítja ki
 * a 3D nézet összes oszlopát (raycasting). Emellett tartalmazza a minimap
 * (render_map) kirajzolását, valamint a munkaszálak kezelését.
 *
 * Shading: a falak sötétségét a távolság alapján állítja be (minél közelebb van,
 * annál sötétebb karakter jelenik meg), a padlón pedig távolságalapú gradiens
 * kerül alkalmazásra.
 *
 * @author Kaba Kevin Zsolt (Neptun: FF64XM)
 */

#include <math.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "debugmalloc.h"
#include "globals.h"
#include "render.h"

/**
 * @brief Padló shading karakterek gradiense (távolitól a közelig).
 *
 * Az első elemek a távoli, az utóbbiak a közeli padlót jelölik.
 */
const char FLOOR_SHADING[] = {
    ' ', '.', '\'', '`', '^', '"', ',', ':', ';', 'i', 'l', 'I', '!', '>', '<',
    '~', '+', '_', '-', '?', ']', '[', '}', '{', '1', ')', '(', '|', '\\', '/',
    't', 'f', 'j', 'r', 'x', 'n', 'u', 'v', 'c', 'z', 'X', 'Y', 'U', 'J', 'C',
    'L', 'Q', '0', 'O', 'Z', 'm', 'w', 'q', 'p', 'd', 'b', 'k', 'h', 'a', 'o',
    '*', '#', 'M', 'W', '&', '8', '%', 'B', '@', '$'
};

/**
 * @brief Fal shading karakterek gradiense (távolitól a közelig).
 *
 * Az első elemek a távoli, az utóbbiak a közeli falat jelölik.
 */
const char SHADING[] = {
    ' ', '.', '\'', '`', '^', '"', ',', ':', ';', 'i', 'l', 'I', '!', '>', '<',
    '~', '+', '_', '-', '?', ']', '[', '}', '{', '1', ')', '(', '|', '\\', '/',
    't', 'f', 'j', 'r', 'x', 'n', 'u', 'v', 'c', 'z', 'X', 'Y', 'U', 'J', 'C',
    'L', 'Q', '0', 'O', 'Z', 'm', 'w', 'q', 'p', 'd', 'b', 'k', 'h', 'a', 'o',
    '*', '#', 'M', 'W', '&', '8', '%', 'B', '@', '$'
};

/** @brief A fal shading tömb mérete. */
#define SHADING_COUNT (sizeof(SHADING) / sizeof(SHADING[0]))
/** @brief A padló shading tömb mérete. */
#define FLOOR_SHADING_COUNT (sizeof(FLOOR_SHADING) / sizeof(FLOOR_SHADING[0]))

/**
 * @brief Fal shading karakter kiszámítása a távolság alapján.
 *
 * Minél közelebb van a fal, annál sötétebb (magasabb indexű) karaktert ad vissza.
 * Ha a távolság eléri vagy meghaladja a render_distance értékét, a legvilágosabb
 * karakter kerül visszaadásra.
 *
 * @param distance_to_wall A falig mért távolság cellákban.
 * @return A shading karakter a SHADING tömbből.
 */
char get_shade(double distance_to_wall) {
    if (player.render_distance <= 0.0 || distance_to_wall >= player.render_distance) {
        return SHADING[0];
    }
    if (distance_to_wall <= 0.0) {
        return SHADING[SHADING_COUNT - 1];
    }

    double fraction = distance_to_wall / player.render_distance;
    int index = (int)(fraction * (SHADING_COUNT - 1));
    index = (int)SHADING_COUNT - 1 - index;

    if (index < 0) index = 0;
    if (index >= (int)SHADING_COUNT) index = (int)SHADING_COUNT - 1;

    return SHADING[index];
}

/**
 * @brief A képernyőt feldolgozó munkaszálak struktúrája (worker pool).
 *
 * A raycasting szálakat és azok szinkronizálását kezeli.
 */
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

/** @brief A globális képernyőfeldolgozó szálkészlet példánya. */
static ThArr ScreenWorkers = {0};

/**
 * @brief Térkép cella lekérése adott koordinátán.
 *
 * @param x Oszlop index.
 * @param y Sor index.
 * @return A cella karaktere ('#', '.', stb.), pályán kívül '#'.
 */
char get_map_char(int x, int y) {
    if (!game_map.m || x < 0 || x >= game_map.width || y < 0 || y >= game_map.height) {
        return '#';
    }
    return game_map.m[y * game_map.width + x];
}

/**
 * @brief Egy oszlop kiszámítása a 3D nézetben (raycasting).
 *
 * Kiszámítja az adott oszlophoz tartozó sugarat a játékos nézési iránya és a
 * látómező alapján. Lépteti a sugarat amíg falat ('#') nem talál vagy el nem éri
 * a render_distance határt, majd feltölti a kijelző puffer adott oszlopát:
 * - felül a plafonnal (mindig ' ')
 * - középen a fal megfelelő árnyalatával (get_shade)
 * - alul a padló gradiensével
 *
 * @param x A kiszámítandó oszlop indexe.
 */
static void render_single_column(int x) {
    double ray_angle = (player.a - player.fov / 2.0) +
                       ((double)x / (double)output_screen.width) * player.fov;
    double distance_to_wall = 0.0;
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
        } else if (get_map_char(test_x, test_y) == '#') {
            hit_wall = true;
        }
    }

    if (distance_to_wall <= 0.0) {
        distance_to_wall = 0.0001;
    }

    int ceiling = (int)((output_screen.height / 2.0) - output_screen.height / distance_to_wall);
    int floor_y = output_screen.height - ceiling;

    char shade = get_shade(distance_to_wall);
    for (int y = 0; y < output_screen.height; y++) {
        if (y < ceiling) {
            output_screen.display[y][x] = ' ';
        } else if (y <= floor_y) {
            output_screen.display[y][x] = shade;
        } else {
            double b = 1.0 - (y - output_screen.height / 2.0) / (output_screen.height / 2.0);
            int index = (int)(b * (FLOOR_SHADING_COUNT - 1));
            if (index < 0) index = 0;
            if (index >= (int)FLOOR_SHADING_COUNT) index = (int)FLOOR_SHADING_COUNT - 1;
            index = (int)FLOOR_SHADING_COUNT - 1 - index;
            output_screen.display[y][x] = FLOOR_SHADING[index];
        }
    }
}

/**
 * @brief Egy oszlop kiszámítása munkaszálon belül (pthread belépési pont).
 *
 * Várakozik a következő képkocka jelzésére, kiszámítja a hozzárendelt oszlopot
 * (render_single_column), majd csökkenti a remaining számlálót, és jelzi a
 * done_cv feltételi változón, ha minden oszlop elkészült.
 *
 * @param z A kezelendő oszlop indexe (void * pointerként átadva).
 * @return NULL.
 */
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

/**
 * @brief Képernyőfeldolgozó munkaszálak inicializálása.
 *
 * Létrehozza a szálakat (oszloponként egyet), inicializálja a mutexet és a
 * feltételi változókat, majd elindítja a szálakat.
 *
 * @param width A szálak száma (kijelző szélessége).
 */
static void init_screen_workers(int width) {
    if (width <= 0) return;

    ScreenWorkers.Th = malloc(sizeof(pthread_t) * (size_t)width);
    if (!ScreenWorkers.Th) {
        perror("Failed to allocate screen worker memory");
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
        if (pthread_create(&ScreenWorkers.Th[x], NULL, calc_column, (void *)(intptr_t)x) != 0) {
            perror("Failed to create screen worker thread");
            ScreenWorkers.width = x;
            free_screen_workers();
            return;
        }
    }
}

/**
 * @brief Képernyőfeldolgozó szálak leállítása és felszabadítása.
 *
 * Leállítja a szálakat, megvárja a befejezésüket, felszabadítja a lefoglalt
 * memóriát és megszünteti a szinkronizációs primitíveket.
 */
void free_screen_workers(void) {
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
    ScreenWorkers.frame_id = 0;
    ScreenWorkers.remaining = 0;

    pthread_mutex_destroy(&ScreenWorkers.mtx);
    pthread_cond_destroy(&ScreenWorkers.start_cv);
    pthread_cond_destroy(&ScreenWorkers.done_cv);
}

/**
 * @brief Egy teljes 3D képkocka renderelése a kijelző pufferébe.
 *
 * Ha a kijelző szélessége megváltozott, újraindítja a munkaszálakat. Ezután
 * párhuzamosan kiszámítja az összes oszlopot, és megvárja, amíg minden szál
 * végez a munkával.
 */
void render_frame(void) {
    if (!output_screen.display || !game_map.m ||
        output_screen.width <= 0 || output_screen.height <= 0) {
        return;
    }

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

static const int MAX_MAP_VIEW_X = 10;
static const int MAX_MAP_VIEW_Y = 10;
static char *buf = NULL;
static size_t buf_capacity = 0;

/**
 * @brief Minimap (térkép nézet) renderelése a kijelző bal felső sarkába.
 *
 * A játékos körüli falakat ('#') kirajzolja egy fix méretű ideiglenes
 * pufferbe, majd átmásolja a kijelző felső részére. A játékos pozícióját
 * a puffer közepén egy 'P' karakter jelöli.
 */
void render_map(void) {
    if (!output_screen.display || !game_map.m ||
        output_screen.width <= 0 || output_screen.height <= 0) {
        return;
    }

    size_t needed = (size_t)MAX_MAP_VIEW_X * (size_t)MAX_MAP_VIEW_Y;
    if (buf_capacity < needed) {
        char *tmp = realloc(buf, needed * sizeof(char));
        if (!tmp) return;
        buf = tmp;
        buf_capacity = needed;
    }

    memset(buf, ' ', needed);

    int start_x = (int)floor(player.x) - (MAX_MAP_VIEW_X / 2);
    int start_y = (int)floor(player.y) - (MAX_MAP_VIEW_Y / 2);

    for (int by = 0; by < MAX_MAP_VIEW_Y; by++) {
        int wy = start_y + by;
        if (wy < 0 || wy >= game_map.height) continue;

        for (int bx = 0; bx < MAX_MAP_VIEW_X; bx++) {
            int wx = start_x + bx;
            if (wx < 0 || wx >= game_map.width) continue;
            if (get_map_char(wx, wy) == '#') {
                buf[by * MAX_MAP_VIEW_X + bx] = '#';
            }
        }
    }

    buf[(MAX_MAP_VIEW_Y / 2) * MAX_MAP_VIEW_X + (MAX_MAP_VIEW_X / 2)] = 'P';

    int draw_w = output_screen.width < MAX_MAP_VIEW_X ? output_screen.width : MAX_MAP_VIEW_X;
    int draw_h = output_screen.height < MAX_MAP_VIEW_Y ? output_screen.height : MAX_MAP_VIEW_Y;

    for (int by = 0; by < draw_h; by++) {
        memcpy(output_screen.display[by], &buf[by * MAX_MAP_VIEW_X], (size_t)draw_w);
    }
}

/**
 * @brief Minimap puffer felszabadítása.
 */
void free_minimap(void) {
    free(buf);
    buf = NULL;
    buf_capacity = 0;
}