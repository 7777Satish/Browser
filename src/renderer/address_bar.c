#include <stdlib.h>
#include "renderer/renderer.h"
#include "renderer/chrome.h"
#include "renderer/suggestions.h"

ImageElms searchIcons = {
    .src1 = "assets/icons/back.png",
    .src2 = "assets/icons/forward.png",
    .src3 = "assets/icons/x.png",
    .src4 = "assets/icons/reload.png",
    .src5 = "assets/icons/star.png",
    .src6 = "assets/icons/settings.png",
    .src7 = "assets/icons/search.png",
    .t1 = NULL,
    .t2 = NULL,
    .t3 = NULL,
    .t4 = NULL,
    .t5 = NULL,
    .t6 = NULL,
    .r1 = 0,
    .r2 = 0,
    .r3 = 0,
    .r4 = 0,
    .r5 = 0,
    .r6 = 0};

SearchBar searchBar = {
    .defaultText = "Search the web",
    .r1 = 0,
    .t2 = NULL};

int SHOW_SEARCH_SUGGESTION = 0;

static void renderSearchSuggestion(void);

void drawSearchBar()
{

    if (!searchIcons.t1)
        initImageElms(&searchIcons);

    SDL_Rect search_rect = {
        0, BORDER_HEIGHT,
        WINDOW_W,
        BORDER_HEIGHT};

    SDL_SetRenderDrawColor(renderer, ACCENT_COLOR.r, ACCENT_COLOR.g, ACCENT_COLOR.b, ACCENT_COLOR.a);
    SDL_RenderFillRect(renderer, &search_rect);

    SDL_Rect r1 = {
        2 * BORDER_PADDING,
        3 * BORDER_HEIGHT / 2 - BORDER_ICON_H / 2,
        BORDER_ICON_H,
        BORDER_ICON_H};
    SDL_RenderCopy(renderer, searchIcons.t1, NULL, &r1);

    SDL_Rect r2 = {
        5 * BORDER_PADDING + BORDER_ICON_H,
        3 * BORDER_HEIGHT / 2 - BORDER_ICON_H / 2,
        BORDER_ICON_H,
        BORDER_ICON_H};
    SDL_RenderCopy(renderer, searchIcons.t2, NULL, &r2);

    SDL_Rect r3 = {
        8 * BORDER_PADDING + 2 * BORDER_ICON_H,
        3 * BORDER_HEIGHT / 2 - BORDER_ICON_H / 2,
        BORDER_ICON_H,
        BORDER_ICON_H};
    SDL_RenderCopy(renderer, searchIcons.t4, NULL, &r3);

    roundedBoxRGBA(renderer, 11 * BORDER_PADDING + 3 * BORDER_ICON_H, 3 * BORDER_HEIGHT / 2 - BORDER_ICON_H - 1, WINDOW_W - (4 * BORDER_PADDING + BORDER_ICON_H), 3 * BORDER_HEIGHT / 2 + BORDER_ICON_H + 1, BORDER_ICON_H/2, MAIN_COLOR.r, MAIN_COLOR.g, MAIN_COLOR.b, MAIN_COLOR.a);

    SDL_Rect r4 = {
        14 * BORDER_PADDING + 3 * BORDER_ICON_H,
        3 * BORDER_HEIGHT / 2 - BORDER_ICON_H / 2,
        BORDER_ICON_H,
        BORDER_ICON_H};

    SDL_RenderCopy(renderer, borderIcons.t1, NULL, &r4);

    if (strcmp(searchBar.text, "") == 0)
    {
        SDL_Rect textR = {
            17 * BORDER_PADDING + 4 * BORDER_ICON_H,
            3 * BORDER_HEIGHT / 2 - searchBar.dth / 2,
            searchBar.dtw,
            searchBar.dth};
        SDL_RenderCopy(renderer, searchBar.t1, NULL, &textR);
    }
    else
    {
        SDL_Rect textR = {
            17 * BORDER_PADDING + 4 * BORDER_ICON_H,
            3 * BORDER_HEIGHT / 2 - searchBar.th / 2,
            searchBar.tw,
            searchBar.th};
        SDL_RenderCopy(renderer, searchBar.t2, NULL, &textR);
    }

    if (searchBar.r1)
    {
        SDL_Rect r = {
            17 * BORDER_PADDING + 4 * BORDER_ICON_H + searchBar.tw + 1,
            3 * BORDER_HEIGHT / 2 - searchBar.th / 2,
            1,
            searchBar.th};
        SDL_SetRenderDrawColor(renderer, 250, 250, 250, 255);
        SDL_RenderFillRect(renderer, &r);
    }

    SDL_Rect r5 = {
        WINDOW_W - (7 * BORDER_PADDING + 2 * BORDER_ICON_H),
        3 * BORDER_HEIGHT / 2 - BORDER_ICON_H / 2,
        BORDER_ICON_H,
        BORDER_ICON_H};
    SDL_RenderCopy(renderer, searchIcons.t5, NULL, &r5);

    SDL_Rect r6 = {
        WINDOW_W - BORDER_PADDING * 2 - BORDER_ICON_H,
        3 * BORDER_HEIGHT / 2 - BORDER_ICON_H / 2,
        BORDER_ICON_H,
        BORDER_ICON_H};
    if (borderIcons.r6)
        filledCircleRGBA(renderer, r6.x + BORDER_ICON_H / 2, BORDER_HEIGHT / 2, BORDER_ICON_H / 2 + 5, 71, 71, 71, 255);
    SDL_RenderCopy(renderer, searchIcons.t6, NULL, &r6);

    if (SHOW_SEARCH_SUGGESTION && searchBar.r1 && searchBar.text[0])
    {
        renderSearchSuggestion();
    }
}

static void renderSearchSuggestion(void)
{
    if (!searchBar.r1)
        return;
    if (!searchBar.text)
        return;

    const char *filtered[6];
    size_t count = findSuggestions(searchBar.text, filtered, 6);
    if (!count)
        return;
    int suggestionHeight = BORDER_HEIGHT - 4;
    SDL_Rect suggestionRect = {
        8 * BORDER_PADDING + BORDER_ICON_H + 3 * BORDER_ICON_H,
        2 * BORDER_HEIGHT + 5,
        WINDOW_W - (4 * BORDER_PADDING + BORDER_ICON_H),
        suggestionHeight * (int)count};

    suggestionRect.w -= suggestionRect.x;

    roundedBoxRGBA(renderer,
                   suggestionRect.x,
                   suggestionRect.y,
                   suggestionRect.x + suggestionRect.w,
                   suggestionRect.y + suggestionRect.h,
                   10,
                   MAIN_COLOR.r, MAIN_COLOR.g, MAIN_COLOR.b, MAIN_COLOR.a);

    roundedRectangleRGBA(renderer,
                         suggestionRect.x,
                         suggestionRect.y,
                         suggestionRect.x + suggestionRect.w,
                         suggestionRect.y + suggestionRect.h,
                         10,
                         ACCENT_COLOR.r, ACCENT_COLOR.g, ACCENT_COLOR.b, ACCENT_COLOR.a);

    SDL_Rect r = {
        suggestionRect.x + BORDER_ICON_H + BORDER_PADDING * 6,
        suggestionRect.y + suggestionHeight / 2,
        0,
        0};

    SDL_Rect icon_r = {
        suggestionRect.x + BORDER_PADDING * 3,
        suggestionRect.y + suggestionHeight / 2 - BORDER_ICON_H / 2,
        BORDER_ICON_H,
        BORDER_ICON_H};

    static const char *labels[6];
    static SDL_Texture *textures[6];
    static int widths[6], heights[6];
    for (size_t i = 0; i < count; i++)
    {
        if (labels[i] != filtered[i])
        {
            SDL_Surface *surface = TTF_RenderUTF8_Blended(poppins_regular, filtered[i], tab_fg);
            if (!surface)
                continue;
            SDL_DestroyTexture(textures[i]);
            textures[i] = SDL_CreateTextureFromSurface(renderer, surface);
            widths[i] = surface->w;
            heights[i] = surface->h;
            labels[i] = textures[i] ? filtered[i] : NULL;
            SDL_FreeSurface(surface);
        }
        r.w = widths[i];
        r.h = heights[0];
        r.y = suggestionRect.y + (int)i * suggestionHeight + suggestionHeight / 2 - r.h / 2;
        icon_r.y = suggestionRect.y + (int)i * suggestionHeight + suggestionHeight / 2 - BORDER_ICON_H / 2;
        SDL_RenderCopy(renderer, searchIcons.t7, NULL, &icon_r);
        SDL_RenderCopy(renderer, textures[i], NULL, &r);
    }
}
