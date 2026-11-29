//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
/**
 * @file player.h
 * @brief Játékos állapota és mozgásának kezelése a Walk3D-ben.
 *
 * Ez a modul a játékos pozíciójának, nézési irányának, látómezejének és
 * mozgási sebességének tárolását, valamint a billentyűzetből érkező bemenetek
 * alapján történő mozgásfrissítést végzi.
 *
 * A játékos egy 2D síkon mozog (x, y pozíció), és egy adott irányszöggel
 * (a, radiánban) néz. A 3D raycasting megjelenítés a játékos látómezejét
 * (fov) és látótávolságát (render_distance) is felhasználja.
 *
 * @author Kaba Kevin Zsolt (Neptun: FF64XM)
 */

#ifndef INC_3DGAME_PLAYER_H
#define INC_3DGAME_PLAYER_H

#include <stdbool.h>

/**
 * @brief A játékosmodell, amely tárolja a játékos teljes állapotát.
 *
 * A pozíció (x, y) a térképrácson double pontossággal van megadva, így a
 * játékos a cellákon belül is folyamatosan mozoghat. A nézési irány (a)
 * radiánban van megadva; a 0 érték a +Y irányba nézést jelenti.
 */
typedef struct player_model {
    /** @brief A játékos X pozíciója a térképrácson (oszlop, double pontossággal). */
    double x;
    /** @brief A játékos Y pozíciója a térképrácson (sor, double pontossággal). */
    double y;
    /** @brief A játékos nézési iránya radiánban. */
    double a;
    /** @brief Teljes látómező szöge (field of view) radiánban. */
    double fov;
    /** @brief Mozgási sebesség (cella / ms). */
    double speed;
    /** @brief Fordulási sebesség (radián / ms). */
    double turn_speed;
    /** @brief Maximális látótávolság, meddig vizsgálja a falakat (cellákban). */
    int render_distance;
} player_model;

/** @brief A globális játékospéldány (definíció a player.c fájlban). */
extern player_model player;
/** @brief Debug mód bekapcsolási jelzője. */
extern bool debug_mode;
/** @brief Minimap (térképnézet) bekapcsolási jelzője. */
extern bool map_shown;

/**
 * @brief A globális játékos inicializálása a betöltött térkép alapján.
 *
 * A játékos kezdőpozícióját a játéktérképben megjelölt 'X' cellából veszi,
 * és 0.5 cellával eltolva a cella közepére helyezi. Beállítja az alapértelmezett
 * látómezőt, irányt, sebességet, fordulási sebességet és látótávolságot.
 *
 * Meghívása minden új térkép betöltése után szükséges.
 */
void setup_player_global(void);

/**
 * @brief Játékos mozgásának frissítése billentyűzet-bemenetek alapján.
 *
 * Ellenőrzi a lenyomott billentyűket, és időalapúan frissíti a játékos
 * pozícióját és nézési irányát az elapsed_ms időkülönbség szerint. A mozgás
 * tengelyenkénti ütközésvizsgálattal történik: ha a játékos falba ('#') vagy
 * pályán kívülre lépne, az adott tengely menti elmozdulás nem hajtódik végre.
 *
 * Billentyűk:
 * - 'W' = előre mozgás
 * - 'S' = hátrafelé mozgás
 * - 'A' = balra fordulás
 * - 'D' = jobbra fordulás
 * - 'Q' = kilépés a játékból (running = false)
 * - 'M' = minimap be-/kikapcsolása (map_shown)
 * - 'N' = debug mód be-/kikapcsolása (debug_mode)
 *
 * @param elapsed_ms Az előző képkocka óta eltelt idő ezredmásodpercben,
 *                   amely a mozgás és forgás skálázásához szükséges.
 */
void update_player_movement(double elapsed_ms);

#endif // INC_3DGAME_PLAYER_H