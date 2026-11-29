//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
#include "debugmalloc.h"

#include "screen.h"
#include "platform.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "globals.h"

screen output_screen;

void get_screen_size() {
    fwrite("\x1b[?25l", 1, 6, stdout);
    update_screen_size();
}

void update_screen_size() {
    int cols = 80, rows = 24;
    platform_get_console_size(&cols, &rows);

    int new_width = cols - 1;
    int new_height = rows;

    if (new_width <= 0 || new_height <= 0) {
        return;
    }

    if (output_screen.display &&
        new_width == output_screen.width &&
        new_height == output_screen.height) {
        return;
        }

    if (output_screen.display) {
        for (int i = 0; i < output_screen.height; i++) {
            free(output_screen.display[i]);
        }
        free(output_screen.display);
        output_screen.display = NULL;
    }

    output_screen.width = new_width;
    output_screen.height = new_height;

    output_screen.display = malloc(output_screen.height * sizeof(char*));
    if (!output_screen.display) {
        output_screen.width = 0;
        output_screen.height = 0;
        return;
    }

    for (int i = 0; i < output_screen.height; i++) {
        output_screen.display[i] = malloc(output_screen.width * sizeof(char));
        if (output_screen.display[i]) {
            memset(output_screen.display[i], ' ', output_screen.width);
        }
    }

    fwrite("\x1b[2J\x1b[H", 1, 7, stdout);
    fflush(stdout);
}

static char *render_buf = NULL;
static size_t render_buf_size = 0;

void render_screen() {
    if (!output_screen.display || output_screen.width <= 0 || output_screen.height <= 0)
        return;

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

void free_screen() {
    if (output_screen.display) {
        for (int i = 0; i < output_screen.height; i++) {
            free(output_screen.display[i]);
        }
        free(output_screen.display);
        output_screen.display = NULL;
    }

    output_screen.width = 0;
    output_screen.height = 0;

    free(render_buf);
    render_buf = NULL;
    render_buf_size = 0;

    fwrite("\x1b[?25h", 1, 6, stdout);
    fflush(stdout);
}
