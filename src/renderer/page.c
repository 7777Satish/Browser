#include "renderer/renderer.h"
#include "browser/tabs.h"
#include "HTML/parser.h"

void renderPage(Tab *tab)
{
    if (!tab || !tab->titleTexture)
        return;

    startTabLoad(tab);
    if (tab->state != TAB_READY)
        return;

    tab->hoveredElement = NULL;
    renderLayout(tab->LAYOUT, tab);

    LayoutNode *element = tab->hoveredElement;
    if (element && !strcasecmp(element->tag->name, "a"))
    {
        SDL_Rect rect = element->layout.r;
        rect.y -= tab->scrollY - 2 * BORDER_HEIGHT;
        SDL_SetRenderDrawColor(renderer, rand() % 255, rand() % 255, rand() % 255, 255);
        SDL_RenderDrawRect(renderer, &rect);
    }
}
