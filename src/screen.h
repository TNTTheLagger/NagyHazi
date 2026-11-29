//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
/**
 * @file screen.h
 * @brief Konzolos kijelzőpuffer és megjelenítés a Walk3D-ben.
 *
 * Ez a modul egy 2D karakterpuffert kezel, amely a terminálablak méretéhez
 * igazodik. A pufferelt kijelző lehetővé teszi, hogy a teljes képkockát
 * egyben írjuk ki a szabványos kimenetre, minimalizálva a képernyő villogását.
 *
 * @author Kaba Kevin Zsolt (Neptun: FF64XM)
 */

#ifndef INC_3DGAME_SCREEN_H
#define INC_3DGAME_SCREEN_H

/**
 * @brief A konzolos kijelzőpuffer reprezentációja.
 *
 * A display egy 2D karaktertömb (char **), amelyben display[y][x] az (x, y)
 * pozíción lévő karakter. A szélesség és magasság a terminálablak
 * méretéből származik (alapértelmezetten 80x24 karakter).
 */
typedef struct screen {
    /** @brief A kijelző szélessége karakterben (oszlopok száma). */
    int width;
    /** @brief A kijelző magassága karakterben (sorok száma). */
    int height;
    /** @brief 2D karaktertömb: display[y][x] az (x, y) pozíció karaktere. */
    char **display;
} screen;

/** @brief A globális kijelzőpéldány (definíció a screen.c fájlban). */
extern screen output_screen;

/**
 * @brief Kijelző inicializálása: kurzor elrejtése és méret lekérése.
 *
 * Elrejti a kurzort ANSI escape szekvenciával, majd lekérdezi és beállítja
 * a kezdeti képernyőméretet. Meghívása a program indításakor szükséges.
 */
void get_screen_size(void);

/**
 * @brief Kijelző méretének frissítése a terminál ablakmérete alapján.
 *
 * Lekéri a konzol méreteit a platformfüggő rétegtől, majd újrafoglalja a
 * display puffert, ha a méret megváltozott. A puffert szóközökkel tölti
 * fel, és törli a terminál képernyőjét.
 */
void update_screen_size(void);

/**
 * @brief A kijelzőpuffer tartalmának kiírása a kimenetre.
 *
 * Összefűzi a display puffert egyetlen karakterláncba ANSI szinkronizációs
 * keretszekvenciákkal, és egyetlen fwrite() hívással írja ki a szabványos
 * kimenetre, csökkentve a villogást.
 */
void render_screen(void);

/**
 * @brief A kijelzőpuffer és a kimeneti puffer felszabadítása, kurzor visszaállítása.
 */
void free_screen(void);

#endif // INC_3DGAME_SCREEN_H