//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
/**
 * @file menu.h
 * @brief Menürendszer a Walk3D-ben.
 *
 * Ez a modul egy rugalmas, szöveges menürendszert deklarál, amely
 * támogatja a főmenüt és a térképbetöltési menüt is. A menüelemek szöveget
 * és egy művelet-függvénypointert tárolnak. A navigáció nyílbillentyűkkel
 * (fel/le) vagy W/S billentyűkkel történik, a megerősítés pedig ENTER-rel.
 *
 * A menü automatikusan elrejti a "Resume" és "Save map" elemeket, ha nincs
 * betöltött térkép, és megjeleníti őket, ha egy térkép betöltődött.
 *
 * @author Kaba Kevin Zsolt (Neptun: FF64XM)
 */

#ifndef INC_3DGAME_MENU_H
#define INC_3DGAME_MENU_H

#include <stdbool.h>

/**
 * @brief Menüelem művelet-függvény típusa.
 *
 * Egy menüelem kiválasztásakor meghívandó függvény típusa. Nincs paramétere és
 * nincs visszatérési értéke.
 */
typedef void (*menu_action_t)(void);

/**
 * @brief Egyetlen menüelem reprezentációja.
 *
 * Minden menüelemben egy megjelenítendő szöveg és egy művelet-függvénypointer
 * található (NULL is lehet, ha nincs hozzárendelt művelet, pl. "No maps found").
 */
typedef struct menu_item {
    /** @brief A menüelem megjelenített szövege (dinamikusan foglalt). */
    char *text;
    /** @brief A kiválasztáskor futtatandó művelet, vagy NULL. */
    menu_action_t action;
} menu_item;

/**
 * @brief Menü reprezentációja.
 *
 * Egy dinamikusan bővíthető menu_item tömbből és a jelenleg kijelölt elem
 * indexéből áll.
 */
typedef struct menu_t {
    /** @brief A menüelemek tömbje. */
    menu_item *items;
    /** @brief A jelenlegi elemek száma. */
    int count;
    /** @brief Az items tömb lefoglalt kapacitása. */
    int capacity;
    /** @brief A jelenleg kijelölt elem indexe. */
    int selected;
} menu_t;

/** @brief A főmenü példánya (definíció a menu.c fájlban). */
extern menu_t main_menu;
/** @brief A térképbetöltési menü példánya (definíció a menu.c fájlban). */
extern menu_t maps_menu;
/** @brief A jelenleg aktív menü mutatója, vagy NULL ha nincs aktív menü. */
extern menu_t *active_menu;
/** @brief A menü aktív-e (jelenleg látszik-e a képernyőn). */
extern bool menu_active;

/**
 * @brief Menü inicializálása.
 *
 * Létrehozza a menüelemek tömbjét (kezdetben 4 elemes kapacitással), és
 * nullázza a számlálókat. Ha a menü már rendelkezett elemekkel, előbb
 * felszabadítja őket.
 *
 * @param m Az inicializálandó menü mutatója.
 */
void menu_init(menu_t *m);

/**
 * @brief Menü felszabadítása.
 *
 * Felszabadítja az összes menüelem szövegét és az items tömböt, majd
 * nullázza a mezőket.
 *
 * @param m A felszabadítandó menü mutatója.
 */
void menu_free(menu_t *m);

/**
 * @brief Menü bemenetek feldolgozása.
 *
 * Ellenőrzi a lenyomott billentyűket (fel/le nyíl vagy W/S a navigációhoz,
 * ENTER a megerősítéshez), frissíti a kijelölt elemet, és újrarendereli
 * a menüt. Ha a kijelölt elem művelete nem NULL, végrehajtja azt.
 */
void menu_update_input(void);

/**
 * @brief Új elem hozzáadása a menü végéhez.
 *
 * Ha a kapacitás eléri az elemek számát, megduplázza a kapacitást. A szöveg
 * dinamikusan másolásra kerül.
 *
 * @param m A célmenü mutatója.
 * @param text A hozzáadandó elem szövege.
 * @param action A kiválasztáskor futtatandó művelet, vagy NULL.
 */
void menu_add_item(menu_t *m, const char *text, menu_action_t action);

/**
 * @brief Menü renderelése a kijelző pufferébe.
 *
 * Függőlegesen és vízszintesen középre igazítja az elemeket, a kijelölt
 * elemet pedig '>' és '<' jelekkel emeli ki. Végül meghívja a render_screen()
 * függvényt a megjelenítéshez.
 *
 * @param m A renderelendő menü mutatója.
 */
void menu_render(menu_t *m);

/**
 * @brief Főmenü összeállítása.
 *
 * Létrehozza a főmenüt a Resume, Save map (ha van betöltött térkép),
 * Load map és Quit elemekkel.
 */
void setup_main_menu(void);

/**
 * @brief Minden menü és kapcsolódó erőforrás felszabadítása.
 *
 * Felszabadítja a tárolt térkép-fájlnevet, a főmenüt és a térképmenüt.
 */
void free_menus(void);

#endif // INC_3DGAME_MENU_H