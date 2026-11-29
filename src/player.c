//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
/**
 * @file player.c
 * @brief Játékos állapotának inicializálása és mozgásának frissítése.
 *
 * Ez a fájl implementálja a player.h-ban deklarált függvényeket:
 * setup_player_global() és update_player_movement().
 *
 * A játékos pozíciója double pontossággal van tárolva, a mozgás pedig
 * időalapúan történik (az elapsed_ms paraméter alapján skálázódik), így
 * a sebesség független a képkockasebességtől.
 *
 * @author Kaba Kevin Zsolt (Neptun: FF64XM)
 */

#include <math.h>
#include <stdbool.h>

#include "debugmalloc.h"
#include "globals.h"
#include "platform.h"
#include "player.h"

/** @brief A globális játékos állapotpéldány. */
player_model player = {0};

/**
 * @brief Ellenőrzi, hogy az adott világkoordináta járható-e.
 *
 * @param x Cél X koordináta.
 * @param y Cél Y koordináta.
 * @return true, ha a cella a térképen belül van és nem fal ('#'), egyébként false.
 */
static bool is_walkable(double x, double y) {
    if (!game_map.m || game_map.width <= 0 || game_map.height <= 0) {
        return false;
    }

    int cell_x = (int)floor(x);
    int cell_y = (int)floor(y);
    if (cell_x < 0 || cell_x >= game_map.width ||
        cell_y < 0 || cell_y >= game_map.height) {
        return false;
    }

    return game_map.m[cell_y * game_map.width + cell_x] != '#';
}

/**
 * @brief Globális játékos inicializálása az aktuális térkép kezdőpontjára.
 *
 * A játékost a kezdőcella közepére (+0.5, +0.5) helyezi, és beállítja az
 * alapértelmezett látómezőt, nézési irányt, sebességet és látótávolságot.
 */
void setup_player_global(void) {
    player.x = game_map.player_start_x + 0.5;
    player.y = game_map.player_start_y + 0.5;
    player.fov = 3.14159265358979323846 / 3.0;
    player.a = 0.0;
    player.speed = 0.005;
    player.turn_speed = 0.001;
    player.render_distance = 15.0;
}

/**
 * @brief Játékos mozgásának, forgásának és gyorsbillentyűinek frissítése.
 *
 * Feldolgozza a W/S (előre/hátra mozgás ütközésvizsgálattal), A/D (balra/jobbra
 * fordulás), Q (kilépés), M (minimap kapcsolása) és N (debug mód kapcsolása)
 * billentyűket.
 *
 * @param elapsed_ms Az előző képkocka óta eltelt idő ezredmásodpercben.
 */
void update_player_movement(double elapsed_ms) {
    if (elapsed_ms < 0.0) {
        elapsed_ms = 0.0;
    }

    double dx = sin(player.a) * player.speed * elapsed_ms;
    double dy = cos(player.a) * player.speed * elapsed_ms;

    if (platform_get_key_state('W') & 0x8000) {
        if (is_walkable(player.x + dx, player.y)) {
            player.x += dx;
        }
        if (is_walkable(player.x, player.y + dy)) {
            player.y += dy;
        }
    }

    if (platform_get_key_state('S') & 0x8000) {
        if (is_walkable(player.x - dx, player.y)) {
            player.x -= dx;
        }
        if (is_walkable(player.x, player.y - dy)) {
            player.y -= dy;
        }
    }

    if (platform_get_key_state('A') & 0x8000) {
        player.a -= player.turn_speed * elapsed_ms;
    }
    if (platform_get_key_state('D') & 0x8000) {
        player.a += player.turn_speed * elapsed_ms;
    }

    if (platform_get_key_state('Q') & 0x8000) {
        running = false;
    }

    static bool prev_m_down = false;
    bool m_down = (platform_get_key_state('M') & 0x8000) != 0;
    if (m_down && !prev_m_down) {
        map_shown = !map_shown;
    }
    prev_m_down = m_down;

    static bool prev_n_down = false;
    bool n_down = (platform_get_key_state('N') & 0x8000) != 0;
    if (n_down && !prev_n_down) {
        debug_mode = !debug_mode;
    }
    prev_n_down = n_down;
}