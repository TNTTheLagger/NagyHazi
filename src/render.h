//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
#ifndef INC_3DGAME_RENDER_H
#define INC_3DGAME_RENDER_H

#include <pthread.h>

void free_screen_workers();
void *calc_column(void *z);
void render_frame();

#endif //INC_3DGAME_RENDER_H