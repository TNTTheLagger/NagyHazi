//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
/**
 * @file main.c
 * @brief Walk3D program fő belépési pontja és játék fő ciklusa.
 *
 * Ez a fájl tartalmazza a main() függvényt, amely inicializálja a képernyőt,
 * a játékost és a főmenüt, majd futtatja a játék fő ciklusát. A ciklusban
 * a menü bemeneteit, a játékos mozgását, a 3D képkocka renderelését, a minimapet
 * és a debug információkat kezeli, valamint figyeli a billentyűzetet
 * (ESC: menü, Q: kilépés).
 *
 * A program egy konzol alapú 3D labirintus-felfedező, amely ASCII karaktereket
 * használ a 3D környezet megjelenítésére, és billentyűzettel irányítható.
 *
 * @author Kaba Kevin Zsolt (Neptun: FF64XM)
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "debugmalloc.h"
#include "globals.h"
#include "menu.h"
#include "platform.h"
#include "player.h"
#include "render.h"
#include "screen.h"

bool running = false;
bool debug_mode = false;
bool map_shown = false;

static char *debug_buf = NULL;
static size_t debug_buf_cap = 0;

/**
 * @brief Program fő belépési pontja.
 *
 * Inicializálja a képernyő méretét, a játékost és a főmenüt, majd a
 * játék fő ciklusát futtatja addig, amíg a running változó igaz. A ciklusban:
 * - ha a menü aktív, feldolgozza a menü bemeneteit
 * - minden 60. képkockánál frissíti a képernyő méretét
 * - frissíti a játékos mozgását (időalapúan)
 * - rendereli a 3D képkockát, a minimapet (ha be van kapcsolva) és a debug infót
 * - kirajzolja a képernyőt, majd törli a puffert
 * - ESC lenyomása aktívvá teszi a menüt (ha nincs aktív menü)
 *
 * A program végekor felszabadítja az összes lefoglalt erőforrást
 * (munkaszálak, térkép, menü, kijelző, minimap, debug puffer).
 *
 * @return 0 sikeres lefutás esetén, 1 ha a képernyő inicializálása
 *         sikertelen volt.
 */
int main(void) {
    get_screen_size();
    if (!output_screen.display || output_screen.width <= 0 || output_screen.height <= 0) {
        return 1;
    }

    setup_player_global();
    setup_main_menu();

    menu_active = true;
    active_menu = &main_menu;

    for (int y = 0; y < output_screen.height; y++) {
        memset(output_screen.display[y], ' ', (size_t)output_screen.width);
    }
    menu_render(active_menu);

    uint64_t elapsed_time = 0;
    uint64_t tp2 = current_timestamp_ms();
    int f_counter = 0;

    running = true;

    while (running) {
        if (menu_active && active_menu) {
            menu_update_input();
            tp2 = current_timestamp_ms();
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
            double fps = elapsed_time > 0 ? 1000.0 / (double)elapsed_time : 0.0;
            int len = snprintf(NULL, 0, "Framerate: %.1f FPS", fps);
            if (len > 0) {
                size_t needed = (size_t)len + 1;
                if (debug_buf_cap < needed) {
                    char *tmp = realloc(debug_buf, needed);
                    if (tmp) {
                        debug_buf = tmp;
                        debug_buf_cap = needed;
                    }
                }

                if (debug_buf && debug_buf_cap >= needed && output_screen.width > 0) {
                    snprintf(debug_buf, debug_buf_cap, "Framerate: %.1f FPS", fps);
                    int copy_len = len < output_screen.width ? len : output_screen.width;
                    memcpy(output_screen.display[0], debug_buf, (size_t)copy_len);
                }
            }
        }
        render_screen();

        for (int y = 0; y < output_screen.height; y++) {
            memset(output_screen.display[y], ' ', (size_t)output_screen.width);
        }

        if (platform_get_key_state(VK_ESCAPE) && !active_menu) {
            menu_active = true;
            active_menu = &main_menu;
            menu_render(active_menu);
            tp2 = current_timestamp_ms();
            sleep_ms(200);
            continue;
        }

        uint64_t tp1 = current_timestamp_ms();
        elapsed_time = tp1 - tp2;
        tp2 = tp1;

        const uint64_t FRAME_TIME_MS = 1000 / 60;
        if (elapsed_time < FRAME_TIME_MS) {
            uint64_t remaining_ms = FRAME_TIME_MS - elapsed_time;
            sleep_ms(remaining_ms < 5 ? 5 : (int)remaining_ms);
        }
    }

    free_screen_workers();
    free_minimap();
    free_menus();
    free_screen();
    free(game_map.m);
    game_map.m = NULL;
    free(debug_buf);
    debug_buf = NULL;
    debug_buf_cap = 0;

    return 0;
}