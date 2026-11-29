//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
/**
 * @file map.c
 * @brief Térkép betöltésének és mentésének megvalósítása.
 *
 * Ez a fájl implementálja a map.h-ban deklarált függvényeket:
 * load_map() és save_map_to_file().
 *
 * A load_map() egy CSV fájlból olvassa be a labirintustérképet, érvényesíti
 * a láblécet, memóriát foglal a celláknak, és feltölti őket a tartalommal.
 * A save_map_to_file() az aktuális játéktérképet (a játékos pozíciójával
 * együtt) CSV fájlba menti.
 *
 * @author Kaba Kevin Zsolt (Neptun: FF64XM)
 */

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "debugmalloc.h"
#include "globals.h"
#include "map.h"

/** @brief A globális játéktérkép példánya. */
map game_map = {0};

/**
 * @brief Egy teljes sor beolvasása fájlból dinamikusan növelt pufferbe.
 *
 * @param fp A megnyitott fájl mutatója.
 * @param buf A sorpuffer mutatójának címe.
 * @param cap A sorpuffer aktuális kapacitásának címe.
 * @return A beolvasott sorra mutató pointer, vagy NULL EOF/hiba esetén.
 */
static char *read_line(FILE *fp, char **buf, size_t *cap) {
    if (*buf == NULL || *cap == 0) {
        size_t init_cap = 256;
        char *tmp = malloc(init_cap);
        if (!tmp) return NULL;
        *buf = tmp;
        *cap = init_cap;
    }

    size_t len = 0;
    while (fgets(*buf + len, (int)(*cap - len), fp) != NULL) {
        len += strlen(*buf + len);
        if (len > 0 && (*buf)[len - 1] == '\n') {
            return *buf;
        }
        if (*cap > (size_t)INT_MAX / 2) {
            break;
        }
        size_t new_cap = *cap * 2;
        char *tmp = realloc(*buf, new_cap);
        if (!tmp) {
            return NULL;
        }
        *buf = tmp;
        *cap = new_cap;
    }

    return len > 0 ? *buf : NULL;
}

/**
 * @brief Térkép betöltése CSV fájlból.
 *
 * Ellenőrzi a fájl végén található azonosító láblécet, meghatározza a térkép
 * szélességét és magasságát, lefoglalja a cellatömböt, majd beolvassa a
 * falakat ('#'), szabad mezőket ('.') és a játékos kezdőpozícióját ('X'/'x').
 *
 * @param file_path A betöltendő CSV fájl elérési útja.
 * @return A betöltött térkép struktúrája (sikertelen megnyitáskor nullázott).
 */
map load_map(char file_path[]) {
    map m = {0};
    if (file_path == NULL) {
        fprintf(stderr, "Hiba: Érvénytelen fájlútvonal (NULL).\n");
        return m;
    }

    FILE *fp = fopen(file_path, "r");
    if (fp == NULL) {
        perror("Fájl megnyitása sikertelen");
        return m;
    }

    char *buff = NULL;
    size_t buff_cap = 0;

    if (read_line(fp, &buff, &buff_cap) != NULL) {
        for (size_t i = 0; buff[i] != '\0'; i++) {
            if (buff[i] == ',') {
                m.width++;
            }
        }
        m.width++;
    }

    rewind(fp);
    if (buff != NULL) {
        buff[0] = '\0';
    }
    while (read_line(fp, &buff, &buff_cap) != NULL) {
        m.height++;
    }

    size_t last_len = buff ? strlen(buff) : 0;
    while (last_len > 0 && (buff[last_len - 1] == '\n' || buff[last_len - 1] == '\r')) {
        buff[--last_len] = '\0';
    }

    const char *expected_footer = "NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt";
    if (buff == NULL || strcmp(buff, expected_footer) != 0) {
        fprintf(stderr, "Hiba: A fájl sérült lehet (hiányzó vagy érvénytelen lábléc az utolsó sorban).\n");
        free(buff);
        fclose(fp);
        exit(EXIT_FAILURE);
    }

    m.height--;

    if (m.width <= 0 || m.height <= 0 || (size_t)m.width > SIZE_MAX / (size_t)m.height) {
        fprintf(stderr, "Hiba: A fájl sérült lehet (érvénytelen térképméretek).\n");
        free(buff);
        fclose(fp);
        exit(EXIT_FAILURE);
    }

    size_t cell_count = (size_t)m.width * (size_t)m.height;
    size_t bytes_needed = cell_count * sizeof(char);

    static size_t current_max_block = 1024 * 1024;
    if (bytes_needed > current_max_block) {
        if (bytes_needed > (size_t)LONG_MAX) {
            fprintf(stderr, "Hiba: A térkép túl nagy (%zu bájt).\n", bytes_needed);
            free(buff);
            fclose(fp);
            exit(EXIT_FAILURE);
        }
        current_max_block = bytes_needed;
        debugmalloc_max_block_size((long)current_max_block);
    }

    m.m = malloc(bytes_needed);
    if (m.m == NULL) {
        perror("Memóriafoglalás sikertelen");
        free(buff);
        fclose(fp);
        exit(EXIT_FAILURE);
    }
    memset(m.m, '.', cell_count);

    rewind(fp);
    int y = 0;
    while (y < m.height && read_line(fp, &buff, &buff_cap) != NULL) {
        int x = 0;
        for (size_t i = 0; buff[i] != '\0' && x < m.width; i++) {
            if (buff[i] == '#' || buff[i] == '.' || buff[i] == 'X' || buff[i] == 'x') {
                if (buff[i] == 'X' || buff[i] == 'x') {
                    m.player_start_x = x;
                    m.player_start_y = y;
                    m.m[y * m.width + x] = '.';
                } else {
                    m.m[y * m.width + x] = buff[i];
                }
                x++;
            }
        }
        y++;
    }

    free(buff);
    fclose(fp);
    return m;
}

/**
 * @brief Az aktuális játéktérkép mentése CSV fájlba.
 *
 * Kiírja a térkép celláit vesszővel elválasztva, a játékos aktuális celláját
 * 'X' karakterrel jelölve, majd a fájl végére illeszti az ellenőrző láblécet.
 *
 * @param fname A célfájl neve (NULL vagy üres karakterlánc esetén "map_saved.csv").
 */
void save_map_to_file(const char *fname) {
    if (game_map.m == NULL || game_map.width <= 0 || game_map.height <= 0) {
        return;
    }

    const char *outname = (fname && fname[0] != '\0') ? fname : "map_saved.csv";
    FILE *fp = fopen(outname, "w");
    if (!fp) {
        perror("Térképfájl megnyitása mentéshez sikertelen");
        return;
    }

    int px = (int)floor(player.x);
    int py = (int)floor(player.y);

    for (int y = 0; y < game_map.height; ++y) {
        for (int x = 0; x < game_map.width; ++x) {
            char ch = game_map.m[y * game_map.width + x];
            if (x == px && y == py) ch = 'X';
            fputc(ch, fp);
            if (x + 1 < game_map.width) fputc(',', fp);
        }
        fputc('\n', fp);
    }
    fputs("NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt\n", fp);

    fclose(fp);
}