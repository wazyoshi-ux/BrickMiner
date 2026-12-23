#ifndef GOLD_VISUAL_H
#define GOLD_VISUAL_H
#include <SDL.h>
#include "mine.h"
int visual_init(SDL_Renderer *renderer);
void visual_close(void);
void visual_draw(const Mine *m,const char *title,const char *subtitle,
                 const char *const *items,int count,int selected);
#endif
