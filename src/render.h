//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
#ifndef INC_3DGAME_RENDER_H
#define INC_3DGAME_RENDER_H

#include <pthread.h>

void free_screen_workers();
void *calc_column(void *z);
void render_frame();
void free_screen();
void render_map();
void render_debug();
void free_minimap();

#endif //INC_3DGAME_RENDER_H