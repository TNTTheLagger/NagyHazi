//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
#include "debugmalloc.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <windows.h>
#include "globals.h"
#include "platform.h"
#include "screen.h"
#include "menu.h"
#include "player.h"
#include "render.h"

bool running = false;
bool debug_mode = false;
bool map_shown = false;

char *debug_buf = NULL;
size_t debug_buf_cap = 0;

int main(void) {
    get_screen_size();
    if (output_screen.display == NULL) return 1;

    setup_player_global();
    setup_main_menu();

    menu_active = true;
    active_menu = &main_menu;

    if (output_screen.display) {
        for (int y = 0; y < output_screen.height; y++)
            memset(output_screen.display[y], ' ', output_screen.width);
        menu_render(active_menu);
    }

    long int elapsed_time = 0;
    uint64_t tp2 = current_timestamp_ms();
    uint64_t tp1;
    int f_counter = 0;

    running = true;

    while (running) {
        if (menu_active && active_menu) {
            menu_update_input();
            sleep_ms(20);
            continue;
        }

        f_counter++;
        if (f_counter > 60) {
            update_screen_size();
            f_counter = 0;
        }

        update_player_movement((double)elapsed_time);

        render_frame();
        if (map_shown) {
            render_map();
        }
        if (debug_mode) {
            int len = snprintf(NULL, 0, "Framerate: %.4f", (double)elapsed_time);
            if (len > 0) {
                size_t needed = (size_t)len + 1;
                if (debug_buf_cap < needed) {
                    char *tmp = realloc(debug_buf, needed);
                    if (tmp) {
                        debug_buf = tmp;
                        debug_buf_cap = needed;
                    }
                }

                if (debug_buf && debug_buf_cap >= needed) {
                    snprintf(debug_buf, debug_buf_cap, "Framerate: %.4f", (double)elapsed_time);

                    int copy_len = len < output_screen.width ? len : output_screen.width;
                    memcpy(output_screen.display[0], debug_buf, (size_t)copy_len);
                }
            }
        }
        render_screen();

        for (int y = 0; y < output_screen.height; y++)
            memset(output_screen.display[y], ' ', output_screen.width);

        if (platform_get_key_state(VK_ESCAPE) && !active_menu) {
            menu_active = true;
            active_menu = &main_menu;
            menu_render(active_menu);
            sleep_ms(200);
            continue;
        }

        tp1 = current_timestamp_ms();
        elapsed_time = tp1 - tp2;
        tp2 = tp1;

        const int FRAME_TIME_MS = 1000 / 60;
        if (elapsed_time < FRAME_TIME_MS) {
            if (FRAME_TIME_MS - elapsed_time < 5) sleep_ms(5);
            else sleep_ms(FRAME_TIME_MS - elapsed_time);
        }
    }

    if (game_map.m) free(game_map.m);
    free_menus();
    free_screen();
    free_screen_workers();
    free_minimap();
    free(debug_buf);
    return 0;
}
