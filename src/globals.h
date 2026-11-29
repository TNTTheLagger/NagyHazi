//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
/**
 * @file globals.h
 * @brief Globális változók és billentyűkódok a Walk3D-ben.
 *
 * Ez a header tartalmazza a program több modul által megosztott globális
 * állapotát: a játék futását (running), a térképet (game_map), a játékost
 * (player), a kijelzőt (output_screen), valamint a debug és minimap jelzőket.
 * Beemeli továbbá a map.h, player.h és screen.h típusdefinícióit.
 *
 * @author Kaba Kevin Zsolt (Neptun: FF64XM)
 */

#ifndef INC_3DGAME_GLOBALS_H
#define INC_3DGAME_GLOBALS_H

#include <stdbool.h>

#include "map.h"
#include "player.h"
#include "screen.h"

#ifndef VK_ESCAPE
#define VK_ESCAPE 0x1B
#endif
#ifndef VK_UP
#define VK_UP     0x26
#endif
#ifndef VK_DOWN
#define VK_DOWN   0x28
#endif
#ifndef VK_RETURN
#define VK_RETURN 0x0D
#endif

/** @brief A játék fő ciklusa fut-e (false esetén kilép). */
extern bool running;
/** @brief A jelenleg betöltött játéktérkép. */
extern map game_map;
/** @brief A játékos állapota. */
extern player_model player;
/** @brief A konzolos kijelző puffer. */
extern screen output_screen;
/** @brief Debug mód bekapcsolási jelzője (képkockasebesség megjelenítése). */
extern bool debug_mode;
/** @brief Minimap (térképnézet) bekapcsolási jelzője. */
extern bool map_shown;

#endif // INC_3DGAME_GLOBALS_H