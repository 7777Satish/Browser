#include "renderer/renderer.h"
#include "renderer/chrome.h"

ImageElms settingsIcons = {
    .src1 = "assets/icons/add.png",
    .src2 = "assets/icons/history.png",
    .src3 = "assets/icons/github.png",
    .src4 = "assets/icons/debug.png",
    .src5 = "assets/icons/help.png",
    .src6 = "assets/icons/settings2.png",
    .src7 = "assets/icons/exit.png",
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

ImageElms settingsText = {
    .src1 = "New Tab",
    .src2 = "History",
    .src3 = "Github",
    .src4 = "Debug",
    .src5 = "Help",
    .src6 = "Settings",
    .src7 = "Exit",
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

int SHOW_SETTINGS_MENU = 0;

void renderSetting(void)
{
    if (!SHOW_SETTINGS_MENU)
        return;

    if (!settingsIcons.t1)
        initImageElms(&settingsIcons);
    if (!settingsText.t1)
        initTextElms(&settingsText, poppins_regular, (SDL_Color){230, 230, 230});
    int w, h;
    if (SDL_QueryTexture(settingsText.t1, NULL, NULL, &w, &h) < 0)
        return;

    int height = h + 4 * BORDER_PADDING;
    int settingWidth = 300;
    SDL_Rect r = {
        WINDOW_W - settingWidth - 5,
        BORDER_HEIGHT * 2 + 5,
        settingWidth,
        7 * height};

    SDL_SetRenderDrawColor(renderer, MAIN_COLOR.r, MAIN_COLOR.g, MAIN_COLOR.b, MAIN_COLOR.a);

    roundedBoxRGBA(renderer,
                   r.x,
                   r.y,
                   r.x + r.w,
                   r.y + r.h,
                   10,
                   MAIN_COLOR.r, MAIN_COLOR.g, MAIN_COLOR.b, MAIN_COLOR.a);

    roundedRectangleRGBA(renderer,
                         r.x,
                         r.y,
                         r.x + r.w,
                         r.y + r.h,
                         10,
                         ACCENT_COLOR.r, ACCENT_COLOR.g, ACCENT_COLOR.b, ACCENT_COLOR.a);

    int iw, ih;
    if (SDL_QueryTexture(settingsIcons.t2, NULL, NULL, &iw, &ih) < 0 || ih == 0)
        return;

    iw = ((iw + 0.0) / ih) * (h - 1.5 * BORDER_PADDING);
    ih = h - 1.5 * BORDER_PADDING;

    SDL_Rect ir = {
        r.x + BORDER_PADDING * 2,
        r.y + height / 2 - ih / 2,
        iw,
        ih};

    SDL_Rect tr = {
        r.x + 2 * 2 * BORDER_PADDING + iw,
        r.y + height / 2 - h / 2,
        w,
        h};

    SDL_Texture *icons[] = {
        settingsIcons.t1, settingsIcons.t2, settingsIcons.t3, settingsIcons.t4,
        settingsIcons.t5, settingsIcons.t6, settingsIcons.t7
    };
    SDL_Texture *labels[] = {
        settingsText.t1, settingsText.t2, settingsText.t3, settingsText.t4,
        settingsText.t5, settingsText.t6, settingsText.t7
    };
    for (size_t row = 0; row < sizeof(icons) / sizeof(*icons); row++)
    {
        SDL_QueryTexture(labels[row], NULL, NULL, &tr.w, NULL);
        SDL_RenderCopy(renderer, icons[row], NULL, &ir);
        SDL_RenderCopy(renderer, labels[row], NULL, &tr);
        ir.y += height;
        tr.y += height;
    }
}
