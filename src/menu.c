//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
/**
 * @file menu.c
 * @brief Menürendszer megvalósítása a Walk3D-ben.
 *
 * Ez a fájl implementálja a menu.h-ban deklarált függvényeket. Kezeli a
 * főmenüt, a térképbetöltési menüt, a menüelemek műveleteit (Resume, Load
 * map, Save map, Quit), valamint a billentyűzet-bemenetek feldolgozását.
 *
 * A menü automatikusan elrejti a "Resume" és "Save map" elemeket, ha nincs
 * betöltött térkép, és megjeleníti őket, ha egy térkép betöltődött.
 *
 * Térkép betöltésekor az aktuális könyvtár .csv fájljait listázza, és a
 * kiválasztott fájlt betölti a load_map() függvénnyel.
 *
 * @author Kaba Kevin Zsolt (Neptun: FF64XM)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#endif

#include "debugmalloc.h"
#include "globals.h"
#include "map.h"
#include "menu.h"
#include "platform.h"
#include "player.h"
#include "screen.h"

menu_t main_menu = {0};
menu_t maps_menu = {0};
menu_t *active_menu = NULL;
bool menu_active = false;

static volatile int request_quit = 0;
static char *current_map_file = NULL;

/* Előre deklarált belső segédfüggvények. */
static void action_show_maps(void);
static void action_maps_back(void);

/**
 * @brief Karakterlánc dinamikus másolása malloc() használatával.
 *
 * Biztosítja, hogy a lefoglalt memória a debugmalloc által követett legyen,
 * és szabványos C környezetben is hordozható maradjon.
 *
 * @param s A másolandó nullával zárt karakterlánc.
 * @return A lefoglalt másolat mutatója, vagy NULL hiba esetén.
 */
static char *menu_strdup(const char *s) {
    if (!s) return NULL;
    size_t len = strlen(s) + 1;
    char *copy = malloc(len);
    if (copy) {
        memcpy(copy, s, len);
    }
    return copy;
}

/**
 * @brief Minden menü és kapcsolódó erőforrás felszabadítása.
 *
 * Felszabadítja a current_map_file-t, a főmenüt és a térképmenüt.
 * A program végi takarításkor hívandó.
 */
void free_menus(void) {
    if (current_map_file) {
        free(current_map_file);
        current_map_file = NULL;
    }
    menu_free(&main_menu);
    menu_free(&maps_menu);
}

/**
 * @brief Menü inicializálása.
 *
 * Létrehozza a menüelemek tömbjét (kezdetben 4 elemes kapacitással), és
 * nullázza a számlálókat. Ha a menü már rendelkezett elemekkel, előbb
 * felszabadítja őket.
 *
 * @param m Az inicializálandó menü mutatója.
 */
void menu_init(menu_t *m) {
    if (!m) return;
    if (m->items) {
        for (int i = 0; i < m->count; ++i) {
            free(m->items[i].text);
        }
        free(m->items);
    }
    m->count = 0;
    m->capacity = 4;
    m->selected = 0;
    m->items = malloc(sizeof(menu_item) * (size_t)m->capacity);
    if (!m->items) {
        m->capacity = 0;
    }
}

/**
 * @brief Menü felszabadítása.
 *
 * Felszabadítja az összes menüelem szövegét és az items tömböt, majd
 * nullázza a mezőket.
 *
 * @param m A felszabadítandó menü mutatója.
 */
void menu_free(menu_t *m) {
    if (!m) return;
    if (m->items) {
        for (int i = 0; i < m->count; ++i) {
            free(m->items[i].text);
        }
        free(m->items);
    }
    m->items = NULL;
    m->count = 0;
    m->capacity = 0;
    m->selected = 0;
}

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
void menu_add_item(menu_t *m, const char *text, menu_action_t action) {
    if (!m || !text) return;

    if (m->count >= m->capacity) {
        int new_cap = m->capacity > 0 ? m->capacity * 2 : 4;
        menu_item *tmp = realloc(m->items, sizeof(menu_item) * (size_t)new_cap);
        if (!tmp) return;
        m->items = tmp;
        m->capacity = new_cap;
    }

    char *copy = menu_strdup(text);
    if (!copy) return;

    m->items[m->count].text = copy;
    m->items[m->count].action = action;
    m->count++;
}

/**
 * @brief "Resume" művelet: játék folytatása.
 *
 * Kikapcsolja a menüt (menu_active = false) és törli az aktív menü mutatóját,
 * visszatérve a játékhoz.
 */
static void action_resume(void) {
    menu_active = false;
    active_menu = NULL;
}

/**
 * @brief Egy adott szöveggel rendelkező elem indexének megkeresése.
 *
 * @param m A keresendő menü.
 * @param text A keresett elem szövege.
 * @return Az elem indexe, vagy -1 ha nem található.
 */
static int menu_find_item_index(menu_t *m, const char *text) {
    if (!m || !m->items || !text) return -1;
    for (int i = 0; i < m->count; ++i) {
        if (m->items[i].text && strcmp(m->items[i].text, text) == 0) {
            return i;
        }
    }
    return -1;
}

/**
 * @brief Elem beszúrása adott indexre.
 *
 * Ha a kapacitás eléri az elemek számát, megduplázza a kapacitást. A beszúrási
 * pont utáni elemek eggyel jobbra tolódnak.
 *
 * @param m A célmenü mutatója.
 * @param index A beszúrási index.
 * @param text Az elem szövege.
 * @param action Az elem művelete.
 */
static void menu_insert_item(menu_t *m, int index, const char *text, menu_action_t action) {
    if (!m || !text) return;
    if (index < 0) index = 0;
    if (index > m->count) index = m->count;

    if (m->count >= m->capacity) {
        int new_cap = m->capacity > 0 ? m->capacity * 2 : 4;
        menu_item *tmp = realloc(m->items, sizeof(menu_item) * (size_t)new_cap);
        if (!tmp) return;
        m->items = tmp;
        m->capacity = new_cap;
    }

    char *copy = menu_strdup(text);
    if (!copy) return;

    for (int i = m->count; i > index; --i) {
        m->items[i] = m->items[i - 1];
    }
    m->items[index].text = copy;
    m->items[index].action = action;
    m->count++;
}

/**
 * @brief Elem eltávolítása szöveg alapján.
 *
 * @param m A célmenü mutatója.
 * @param text Az eltávolítandó elem szövege.
 */
static void menu_remove_item_by_text(menu_t *m, const char *text) {
    if (!m || !m->items || !text) return;
    int idx = menu_find_item_index(m, text);
    if (idx < 0) return;

    free(m->items[idx].text);
    for (int i = idx; i + 1 < m->count; ++i) {
        m->items[i] = m->items[i + 1];
    }
    m->count--;
}

/**
 * @brief "Save map" művelet: térkép mentése.
 *
 * Elmenti az aktuális térképet a current_map_file fájlba (vagy az
 * alapértelmezett fájlba), majd bezárja a menüt.
 */
static void action_save_map(void) {
    save_map_to_file(current_map_file);
    menu_active = false;
    active_menu = NULL;
}

/**
 * @brief "Resume" és "Save map" elemek állapotának szinkronizálása.
 *
 * Ha van betöltött térkép (game_map.m != NULL), beszúrja a "Resume" és
 * "Save map" elemeket a főmenübe (ha még nincsenek benne). Ha nincs
 * betöltött térkép, eltávolítja ezeket az elemeket a főmenüből.
 */
static void ensure_resume_state(void) {
    bool has_map = (game_map.m != NULL);
    int idx = menu_find_item_index(&main_menu, "Resume");
    if (has_map && idx == -1) {
        menu_insert_item(&main_menu, 0, "Resume", action_resume);
        menu_insert_item(&main_menu, 2, "Save map", action_save_map);
    } else if (!has_map && idx != -1) {
        menu_remove_item_by_text(&main_menu, "Resume");
        menu_remove_item_by_text(&main_menu, "Save map");
        if (main_menu.selected >= main_menu.count) {
            main_menu.selected = main_menu.count - 1;
        }
        if (main_menu.selected < 0) {
            main_menu.selected = 0;
        }
    }
}

/**
 * @brief Kiválasztott térkép betöltése.
 *
 * Kiolvassa a maps_menu-ből a kijelölt fájl nevét, felszabadítja a korábbi
 * térképet, és betölti az újat a load_map() függvénnyel. Ezután inicializálja
 * a játékost (setup_player_global), eltárolja a fájlnevet, szinkronizálja a
 * főmenü állapotát (ensure_resume_state), bezárja a menüt és felszabadítja
 * a maps_menu-t.
 */
static void action_load_selected_map(void) {
    if (maps_menu.count == 0 || !maps_menu.items) return;
    int idx = maps_menu.selected;
    if (idx < 0 || idx >= maps_menu.count) return;

    const char *fname = maps_menu.items[idx].text;
    if (!fname) return;

    char *fname_copy = menu_strdup(fname);
    if (!fname_copy) return;

    free(game_map.m);
    game_map.m = NULL;
    game_map = load_map(fname_copy);
    setup_player_global();

    free(current_map_file);
    current_map_file = fname_copy;

    ensure_resume_state();

    menu_active = false;
    active_menu = NULL;
    menu_free(&maps_menu);

    if (output_screen.display) {
        for (int y = 0; y < output_screen.height; y++) {
            memset(output_screen.display[y], ' ', (size_t)output_screen.width);
        }
    }
}

/**
 * @brief Visszalépés a főmenübe a térképmenüből.
 *
 * Beállítja az aktív menüt a főmenüre, aktívvá teszi a menüt, törli a
 * kijelzőt és kirajzolja a főmenüt.
 */
static void action_maps_back(void) {
    active_menu = &main_menu;
    menu_active = true;

    if (output_screen.display) {
        for (int y = 0; y < output_screen.height; y++) {
            memset(output_screen.display[y], ' ', (size_t)output_screen.width);
        }
    }

    menu_render(active_menu);
}

/**
 * @brief Menü renderelése a kijelző pufferébe.
 *
 * Függőlegesen és vízszintesen középre igazítja az elemeket, a kijelölt
 * elemet pedig '>' és '<' jelekkel emeli ki. Végül meghívja a render_screen()
 * függvényt a megjelenítéshez.
 *
 * @param m A renderelendő menü mutatója.
 */
void menu_render(menu_t *m) {
    if (!m || m->count <= 0 || !m->items || !output_screen.display ||
        output_screen.width <= 0 || output_screen.height <= 0) {
        return;
    }

    for (int y = 0; y < output_screen.height; y++) {
        memset(output_screen.display[y], ' ', (size_t)output_screen.width);
    }

    int maxw = 0;
    for (int i = 0; i < m->count; ++i) {
        if (m->items[i].text) {
            int len = (int)strlen(m->items[i].text);
            if (len > maxw) maxw = len;
        }
    }

    int start_y = (output_screen.height - m->count) / 2;
    int start_x = (output_screen.width - maxw) / 2;

    for (int i = 0; i < m->count; ++i) {
        const char *it = m->items[i].text;
        if (!it) continue;

        int len = (int)strlen(it);
        int y = start_y + i;
        if (y < 0 || y >= output_screen.height) continue;

        if (i == m->selected) {
            if (start_x >= 2 && (start_x - 2) < output_screen.width) {
                output_screen.display[y][start_x - 2] = '>';
            }
            if ((start_x + len + 1) >= 0 && (start_x + len + 1) < output_screen.width) {
                output_screen.display[y][start_x + len + 1] = '<';
            }
        }

        for (int x = 0; x < len; ++x) {
            int col = start_x + x;
            if (col >= 0 && col < output_screen.width) {
                output_screen.display[y][col] = it[x];
            }
        }
    }

    render_screen();
}

/**
 * @brief Térképbetöltési menü megjelenítése.
 *
 * Újrainicializálja a maps_menu-t, hozzáadja a "< Back" elemet, majd
 * listázza az aktuális könyvtár .csv fájljait (Windows: FindFirstFile /
 * FindNextFile, POSIX: opendir / readdir). Minden talált fájlhoz felvesz egy
 * menüelemet az action_load_selected_map művelettel; ha nincs egyetlen .csv
 * fájl sem, egy "No maps found" elemet jelenít meg.
 */
static void action_show_maps(void) {
    if (maps_menu.items) menu_free(&maps_menu);
    menu_init(&maps_menu);
    menu_add_item(&maps_menu, "< Back", action_maps_back);

#ifdef _WIN32
    WIN32_FIND_DATA fdFile;
    HANDLE hFind = FindFirstFile("*.csv", &fdFile);

    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (!(fdFile.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                menu_add_item(&maps_menu, fdFile.cFileName, action_load_selected_map);
            }
        } while (FindNextFile(hFind, &fdFile));
        FindClose(hFind);
    }
#else
    DIR *d = opendir(".");
    if (d) {
        struct dirent *entry;
        while ((entry = readdir(d)) != NULL) {
            const char *name = entry->d_name;
            size_t len = strlen(name);
            if (len > 4 && strcmp(name + len - 4, ".csv") == 0) {
                menu_add_item(&maps_menu, name, action_load_selected_map);
            }
        }
        closedir(d);
    }
#endif

    if (maps_menu.count == 1) {
        menu_add_item(&maps_menu, "No maps found", NULL);
    }

    active_menu = &maps_menu;
    menu_active = true;

    if (output_screen.display) {
        for (int y = 0; y < output_screen.height; y++) {
            memset(output_screen.display[y], ' ', (size_t)output_screen.width);
        }
    }

    menu_render(active_menu);
}

/**
 * @brief "Load map" művelet: térképbetöltési menü megnyitása.
 */
static void action_load_map(void) {
    action_show_maps();
}

/**
 * @brief "Quit" művelet: kilépés a játékból.
 *
 * Beállítja a request_quit jelzőt, amely alapján a menu_update_input()
 * leállítja a játék fő ciklusát (running = false).
 */
static void action_quit(void) {
    request_quit = 1;
}

/**
 * @brief Főmenü összeállítása.
 *
 * Inicializálja a főmenüt a Resume, Save map (ha van betöltött térkép),
 * Load map és Quit elemekkel, majd szinkronizálja az állapotát.
 */
void setup_main_menu(void) {
    menu_init(&main_menu);
    if (game_map.m != NULL) {
        menu_add_item(&main_menu, "Resume", action_resume);
        menu_add_item(&main_menu, "Save map", action_save_map);
    }
    menu_add_item(&main_menu, "Load map", action_load_map);
    menu_add_item(&main_menu, "Quit", action_quit);
    ensure_resume_state();
}

/**
 * @brief Menü bemenetek feldolgozása.
 *
 * Ellenőrzi a lenyomott billentyűket:
 * - Fel/Le nyíl vagy W/S: navigáció a menüelemek között
 * - ENTER: a kijelölt elem műveletének végrehajtása
 *
 * Navigációkor újrarendereli a menüt. Ha a kijelölt elem művelete nem NULL,
 * meghívja azt; ha request_quit be van állítva, leállítja a játék futását.
 */
void menu_update_input(void) {
    if (!active_menu) return;

    if ((platform_get_key_state(VK_UP) & 0x8000) || (platform_get_key_state('W') & 0x8000)) {
        active_menu->selected--;
        if (active_menu->selected < 0) active_menu->selected = active_menu->count - 1;
        menu_render(active_menu);
        sleep_ms(100);
    }

    if ((platform_get_key_state(VK_DOWN) & 0x8000) || (platform_get_key_state('S') & 0x8000)) {
        active_menu->selected++;
        if (active_menu->selected >= active_menu->count) active_menu->selected = 0;
        menu_render(active_menu);
        sleep_ms(100);
    }

    if (platform_get_key_state(VK_RETURN) & 0x8000) {
        if (active_menu->count > 0 && active_menu->items) {
            menu_action_t act = active_menu->items[active_menu->selected].action;
            if (act) act();
            if (request_quit) running = false;

            if (!menu_active) {
                if (output_screen.display) {
                    for (int y = 0; y < output_screen.height; y++) {
                        memset(output_screen.display[y], ' ', (size_t)output_screen.width);
                    }
                }
                if (active_menu == &maps_menu) menu_free(&maps_menu);
                active_menu = NULL;
            } else {
                menu_render(active_menu);
            }
        }
        sleep_ms(150);
    }
}