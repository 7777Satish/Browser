#ifndef RENDERER_CHROME_H
#define RENDERER_CHROME_H

#include "renderer/renderer.h"

extern const SDL_Color MAIN_COLOR;
extern const SDL_Color ACCENT_COLOR;

void initImageElms(ImageElms *elms);
void initTextElms(ImageElms *elms, TTF_Font *font, SDL_Color fg);

#endif
