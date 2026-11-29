//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
/**
 * @file screen.c
 * @brief Konzolos kijelzőpuffer implementációja.
 *
 * Ez a fájl implementálja a screen.h-ban deklarált függvényeket:
 * get_screen_size(), update_screen_size(), render_screen() és free_screen().
 *
 * A kijelző egy 2D karakterpuffer, amely a terminál méretéhez igazodik.
 * A render_screen() egyetlen összefüggő kimeneti pufferbe másolja a keretet,
 * és egyetlen fwrite() hívással írja ki a szabványos kimenetre, minimalizálva
 * a képernyő villogását. A kurzort elrejti induláskor, és visszaállítja
 * kilépéskor.
 *
 * @author Kaba Kevin Zsolt (Neptun: FF64XM)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "debugmalloc.h"
#include "globals.h"
#include "platform.h"
#include "screen.h"

/** @brief A globális konzolos kijelzőpuffer példánya. */
screen output_screen = {0};

static char *render_buf = NULL;
static size_t render_buf_size = 0;

/**
 * @brief A 2D karakterpuffer sorainak és mutatótömbjének felszabadítása.
 */
static void free_display_buffer(void) {
    if (output_screen.display) {
        for (int i = 0; i < output_screen.height; i++) {
            free(output_screen.display[i]);
        }
        free(output_screen.display);
        output_screen.display = NULL;
    }
    output_screen.width = 0;
    output_screen.height = 0;
}

/**
 * @brief Kezdeti képernyőméret lekérdezése és a kurzor elrejtése.
 */
void get_screen_size(void) {
    /* Kurzor elrejtése ANSI escape szekvenciával. */
    fwrite("\x1b[?25l", 1, 6, stdout);
    fflush(stdout);
    update_screen_size();
}

/**
 * @brief Kijelzőpuffer méretének frissítése az aktuális terminálmérethez.
 *
 * Lekérdezi a konzol oszlop- és sorszámát, és ha a méret megváltozott,
 * újrafoglalja a 2D karakterpuffert, szóközökkel tölti fel, valamint
 * törli a terminál képernyőjét.
 */
void update_screen_size(void) {
    int cols = 80;
    int rows = 24;
    platform_get_console_size(&cols, &rows);

    int new_width = cols - 1;
    int new_height = rows;

    if (new_width <= 0 || new_height <= 0) {
        return;
    }

    /* Ha a méret nem változott, nincs szükség újrafoglalásra. */
    if (output_screen.display &&
        new_width == output_screen.width &&
        new_height == output_screen.height) {
        return;
    }

    free_display_buffer();

    char **rows_ptr = malloc((size_t)new_height * sizeof(char *));
    if (!rows_ptr) {
        return;
    }

    for (int i = 0; i < new_height; i++) {
        rows_ptr[i] = malloc((size_t)new_width * sizeof(char));
        if (!rows_ptr[i]) {
            for (int j = 0; j < i; j++) {
                free(rows_ptr[j]);
            }
            free(rows_ptr);
            return;
        }
        memset(rows_ptr[i], ' ', (size_t)new_width);
    }

    output_screen.display = rows_ptr;
    output_screen.width = new_width;
    output_screen.height = new_height;

    /* Képernyő törlése és kurzor alaphelyzetbe mozgatása. */
    fwrite("\x1b[2J\x1b[H", 1, 7, stdout);
    fflush(stdout);
}

/**
 * @brief A kijelzőpuffer tartalmának kiírása a terminálra.
 *
 * Szinkronizált keretkezdő és -záró ANSI szekvenciákkal egyetlen fwrite()
 * hívással jeleníti meg a teljes képernyőpuffert.
 */
void render_screen(void) {
    if (!output_screen.display || output_screen.width <= 0 || output_screen.height <= 0) {
        return;
    }

    static const char FRAME_BEGIN[] = "\x1b[?2026h\x1b[H";
    static const char FRAME_END[]   = "\x1b[?2026l";

    size_t total_cells = (size_t)output_screen.width * (size_t)output_screen.height;
    size_t needed = (sizeof(FRAME_BEGIN) - 1)
                  + total_cells + (size_t)output_screen.height
                  + (sizeof(FRAME_END) - 1);

    if (render_buf_size < needed) {
        char *tmp = realloc(render_buf, needed);
        if (!tmp) return;
        render_buf = tmp;
        render_buf_size = needed;
    }

    char *dst = render_buf;
    memcpy(dst, FRAME_BEGIN, sizeof(FRAME_BEGIN) - 1);
    dst += sizeof(FRAME_BEGIN) - 1;

    for (int y = 0; y < output_screen.height; y++) {
        memcpy(dst, output_screen.display[y], (size_t)output_screen.width);
        dst += output_screen.width;
        if (y < output_screen.height - 1) {
            *dst++ = '\n';
        }
    }

    memcpy(dst, FRAME_END, sizeof(FRAME_END) - 1);
    dst += sizeof(FRAME_END) - 1;

    fwrite(render_buf, 1, (size_t)(dst - render_buf), stdout);
    fflush(stdout);
}

/**
 * @brief A kijelzőpuffer és a kimeneti puffer felszabadítása, kurzor visszaállítása.
 */
void free_screen(void) {
    free_display_buffer();

    free(render_buf);
    render_buf = NULL;
    render_buf_size = 0;

    /* Kurzor visszaállítása (láthatóvá tétele). */
    fwrite("\x1b[?25h", 1, 6, stdout);
    fflush(stdout);
}