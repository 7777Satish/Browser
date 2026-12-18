#include "HTML/formatting.h"
#include "HTML/parser.h"
#include "browser/tabs.h"
#include "renderer/renderer.h"
#include "utils/mouse.h"

static void renderInlineLines(const LayoutNode *node, const Tab *tab)
{
    LineNode *line = node->lines;

    while (line)
    {
        PositionedWord *placement = line->text;

        while (placement)
        {
            Text *word = placement->word;
            if (!word->s && !word->t)
            {
                placement = placement->next;
                continue;
            }

            if (!word->t)
            {
                word->t = SDL_CreateTextureFromSurface(renderer, word->s);
                SDL_FreeSurface(word->s);
                word->s = NULL;
            }
            if (word->t)
            {
                SDL_Rect r = {
                    placement->layout.x, placement->layout.y,
                    placement->layout.w, placement->layout.h
                };

                r.y -= tab->scrollY - 2 * BORDER_HEIGHT;

                if (r.x + r.w < 0 || r.x > WINDOW_W || r.y > WINDOW_H || r.y + r.h < 0)
                {
                    placement = placement->next;
                    continue;
                }

                SDL_RenderCopy(renderer, word->t, NULL, &r);
            }

            placement = placement->next;
        }

        line = line->next;
    }
}

void renderLayout(LayoutNode *root, Tab *tab)
{
    if (!root)
        return;

    if ((*tab).MAXHEIGHT > WINDOW_H)
    {
        if (tab->scrollY + WINDOW_H - 2 * BORDER_HEIGHT > (*tab).MAXHEIGHT)
            tab->scrollY = (*tab).MAXHEIGHT - WINDOW_H + 2 * BORDER_HEIGHT;
    }
    else
    {
        tab->scrollY = 0;
    }

    LayoutNode *ptr = root;

    while (ptr)
    {

        if (ptr->type == 2)
        {
            renderInlineLines(ptr, tab);
        }
        else
        {
            SDL_Rect r = ptr->layout.r;

            r.y -= tab->scrollY - 2 * BORDER_HEIGHT;

            if (r.x + r.w < 0 || r.x > WINDOW_W || r.y > WINDOW_H || r.y + r.h < 0)
            {
                ptr = ptr->next;
                continue;
            }

            if (MouseInitialized && MouseX > r.x && MouseX < r.x + r.w && MouseY > r.y && MouseY < r.y + r.h)
            {
                tab->hoveredElement = ptr;
            }

            SDL_SetRenderDrawColor(renderer, ptr->tag->style.background.r, ptr->tag->style.background.g, ptr->tag->style.background.b, ptr->tag->style.background.a);

            SDL_RenderFillRect(renderer, &r);

            SDL_SetRenderDrawColor(renderer, 100, 100, 100, 100);

            if (CSSPX(ptr->tag, border))
            {
                SDL_RenderDrawRect(renderer, &r);
            }
            if (CSSPX(ptr->tag, bordertop))
            {
                SDL_RenderDrawLine(renderer, r.x, r.y, r.x + r.w, r.y);
            }
            if (CSSPX(ptr->tag, borderright))
            {
                SDL_RenderDrawLine(renderer, r.x + r.w - 1, r.y, r.x + r.w - 1, r.y + r.h);
            }
            if (CSSPX(ptr->tag, borderbottom))
            {
                SDL_RenderDrawLine(renderer, r.x, r.y + r.h, r.x + r.w, r.y + r.h);
            }
            if (CSSPX(ptr->tag, borderleft))
            {
                SDL_RenderDrawLine(renderer, r.x, r.y, r.x, r.y + r.h);
            }
        }

        if (ptr->child)
        {
            renderLayout(ptr->child, tab);
        }

        ptr = ptr->next;
    }
}
