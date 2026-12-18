#include "browser/tabs.h"
#include "renderer/renderer.h"
#include "renderer/chrome.h"

ImageElms borderIcons = {
    .src1 = "assets/icons/logo.png",
    .src2 = "assets/icons/left.png",
    .src3 = "assets/icons/minus-square.png",
    .src4 = "assets/icons/right.png",
    .src5 = "assets/icons/x.png",
    .src6 = "assets/icons/add.png",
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

void drawBorder(Tab *tabHead, int tabOffset)
{

    if (borderIcons.t1 == 0)
    {
        initImageElms(&borderIcons);
    }

    SDL_Rect border_rect = {
        0, 0,
        WINDOW_W,
        BORDER_HEIGHT};

    SDL_SetRenderDrawColor(renderer, MAIN_COLOR.r, MAIN_COLOR.g, MAIN_COLOR.b, MAIN_COLOR.a);

    SDL_RenderFillRect(renderer, &border_rect);

    Tab *temp = tabHead;
    int i = 0;

    SDL_SetRenderDrawColor(renderer, 150, 8, 255, 255);
    while (temp != NULL)
    {
        SDL_Rect r = {
            TAB_WIDTH * i + 2 * BORDER_PADDING * (i + 1) - tabOffset,
            BORDER_PADDING * 1.3,
            TAB_WIDTH,
            BORDER_HEIGHT - 2.6 * BORDER_PADDING};

        if (temp == currentTab)
        {
            roundedBoxRGBA(renderer,
                           r.x,
                           r.y,
                           r.x + r.w,
                           r.y + r.h,
                           5,
                           ACCENT_COLOR.r, ACCENT_COLOR.g, ACCENT_COLOR.b, ACCENT_COLOR.a
                        );
        }
        else
        {

            SDL_SetRenderDrawColor(renderer, 101, 101, 101, 101);
            SDL_RenderDrawLine(renderer, r.x + r.w, r.y + 5, r.x + r.w, r.y + r.h - 5);
        }

        if (temp->state == TAB_READY && temp->titleSurface)
        {
            SDL_Texture *title = SDL_CreateTextureFromSurface(renderer, temp->titleSurface);
            if (title)
            {
                SDL_DestroyTexture(temp->titleTexture);
                temp->titleTexture = title;
            }
            SDL_FreeSurface(temp->titleSurface);
            temp->titleSurface = NULL;
        }

        int w, h;
        SDL_QueryTexture(temp->titleTexture, NULL, NULL, &w, &h);
        int FAVICON_WIDTH = 20;

        SDL_SetRenderDrawColor(renderer, temp->faviconColor.r, temp->faviconColor.g, temp->faviconColor.b, 255);
        SDL_Rect faviconRect = {
            r.x + BORDER_PADDING * 2,
            BORDER_HEIGHT / 2 - (FAVICON_WIDTH) / 2,
            FAVICON_WIDTH,
            FAVICON_WIDTH};

        SDL_RenderFillRect(renderer, &faviconRect);

        int wdth = w > TAB_WIDTH - 40 - FAVICON_WIDTH ? TAB_WIDTH - 40 - FAVICON_WIDTH : w;
        SDL_Rect textRect = {
            r.x + BORDER_PADDING * 4 + FAVICON_WIDTH,
            BORDER_HEIGHT / 2 - (BORDER_ICON_H + 4.5) / 2,
            (wdth + 0.0) / h * (BORDER_ICON_H + 4.5),
            BORDER_ICON_H + 4.5};

        SDL_Rect textRectSrc = {
            0,
            0,
            wdth,
            h};

        SDL_RenderCopy(renderer, temp->titleTexture, &textRectSrc, &textRect);

        SDL_Rect buttonRect = {
            r.x + r.w - BORDER_PADDING * 2 - BORDER_ICON_H,
            BORDER_HEIGHT / 2 - BORDER_ICON_H / 2,
            BORDER_ICON_H,
            BORDER_ICON_H};
        SDL_RenderCopy(renderer, borderIcons.t5, NULL, &buttonRect);

        i++;
        temp = temp->next;
    }

    SDL_Rect buttons_rect = {
        WINDOW_W - BORDER_PADDING * 8 - 3 * BORDER_ICON_H,
        0,
        BORDER_PADDING * 8 + 4 * BORDER_ICON_H,
        BORDER_HEIGHT};

    SDL_SetRenderDrawColor(renderer, MAIN_COLOR.r, MAIN_COLOR.g, MAIN_COLOR.b, MAIN_COLOR.a);
    SDL_RenderFillRect(renderer, &buttons_rect);

    SDL_Rect r1 = {
        WINDOW_W - BORDER_PADDING * 6 - 3 * BORDER_ICON_H,
        BORDER_HEIGHT / 2 - BORDER_ICON_H / 2,
        BORDER_ICON_H,
        BORDER_ICON_H};
    if (borderIcons.r2)
        filledCircleRGBA(renderer, r1.x + BORDER_ICON_H / 2, BORDER_HEIGHT / 2, BORDER_ICON_H / 2 + 5, 71, 71, 71, 255);
    SDL_RenderCopy(renderer, borderIcons.t2, NULL, &r1);

    SDL_Rect r2 = {
        WINDOW_W - BORDER_PADDING * 4 - 2 * BORDER_ICON_H,
        BORDER_HEIGHT / 2 - BORDER_ICON_H / 2,
        BORDER_ICON_H,
        BORDER_ICON_H};
    if (borderIcons.r4)
        filledCircleRGBA(renderer, r2.x + BORDER_ICON_H / 2, BORDER_HEIGHT / 2, BORDER_ICON_H / 2 + 5, 71, 71, 71, 255);
    SDL_RenderCopy(renderer, borderIcons.t4, NULL, &r2);

    SDL_Rect r3 = {
        WINDOW_W - BORDER_PADDING * 2 - BORDER_ICON_H,
        BORDER_HEIGHT / 2 - BORDER_ICON_H / 2,
        BORDER_ICON_H,
        BORDER_ICON_H};
    if (borderIcons.r6)
        filledCircleRGBA(renderer, r3.x + BORDER_ICON_H / 2, BORDER_HEIGHT / 2, BORDER_ICON_H / 2 + 5, 71, 71, 71, 255);
    SDL_RenderCopy(renderer, borderIcons.t6, NULL, &r3);
}
