//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
#include "debugmalloc.h"

#include "map.h"
#include "globals.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

map game_map = {0};

map load_map(char file_path[]) {
    map m = {0};
    FILE *fp = fopen(file_path, "r");
    if (fp == NULL) {
        perror("Fájl megnyitása sikertelen");
        return m;
    }

    char buff[100000];

    if (fgets(buff, sizeof(buff), fp)) {
        for (int i = 0; buff[i] != '\0'; i++) {
            if (buff[i] == ',') {
                m.width++;
            }
        }
        m.width++;
    }

    rewind(fp);
    buff[0] = '\0';
    while (fgets(buff, sizeof(buff), fp)) {
        m.height++;
    }

    size_t last_len = strlen(buff);
    while (last_len > 0 && (buff[last_len - 1] == '\n' || buff[last_len - 1] == '\r')) {
        buff[--last_len] = '\0';
    }

    const char *expected_footer = "NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt";
    if (strcmp(buff, expected_footer) != 0) {
        fprintf(stderr, "Hiba: A fájl sérült lehet (hiányzó vagy érvénytelen lábléc az utolsó sorban).\n");
        fclose(fp);
        exit(EXIT_FAILURE);
    }

    m.height--;

    if (m.width <= 0 || m.height <= 0) {
        fprintf(stderr, "Hiba: A fájl sérült lehet (érvénytelen térképméretek).\n");
        fclose(fp);
        exit(EXIT_FAILURE);
    }

    size_t cell_count = (size_t)m.width * (size_t)m.height;
    size_t bytes_needed = cell_count * sizeof(char);

    static size_t current_max_block = 1024 * 1024;
    if (bytes_needed > current_max_block) {
        if (bytes_needed > (size_t)LONG_MAX) {
            fprintf(stderr, "Hiba: A térkép túl nagy (%zu bájt).\n", bytes_needed);
            fclose(fp);
            exit(EXIT_FAILURE);
        }
        current_max_block = bytes_needed;
        debugmalloc_max_block_size((long)current_max_block);
    }

    m.m = malloc(bytes_needed);
    if (m.m == NULL) {
        perror("Memóriafoglalás sikertelen");
        fclose(fp);
        exit(EXIT_FAILURE);
    }
    memset(m.m, '.', cell_count);

    rewind(fp);
    int y = 0;
    while (fgets(buff, sizeof(buff), fp) && y < m.height) {
        int x = 0;
        for (int i = 0; buff[i] != '\0' && x < m.width; i++) {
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

    fclose(fp);
    return m;
}

void save_map_to_file(const char *fname) {
    if (game_map.m == NULL || game_map.width <= 0 || game_map.height <= 0) {
        return;
    }

    const char *outname = fname ? fname : "map_saved.csv";
    FILE *fp = fopen(outname, "w");
    if (!fp) {
        perror("Failed to open map file for saving");
        return;
    }

    int px = (int)player.x;
    int py = (int)player.y;

    for (int y = 0; y < game_map.height; ++y) {
        for (int x = 0; x < game_map.width; ++x) {
            char ch = game_map.m[y * game_map.width + x];
            if (x == px && y == py) ch = 'X';
            fputc(ch, fp);
            if (x + 1 < game_map.width) fputc(',', fp);
        }
        fputc('\n', fp);
    }
    fputs("NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt",fp);

    fclose(fp);
}