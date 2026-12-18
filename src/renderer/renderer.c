#include "renderer/renderer.h"
#include "renderer/chrome.h"

SDL_Window *window = NULL;
SDL_Renderer *renderer = NULL;

_Atomic int WINDOW_W = 1200;
_Atomic int WINDOW_H = 850;

int BORDER_HEIGHT = 45;
int BORDER_PADDING = 5;
int BORDER_ICON_H = 15;
int TAB_WIDTH = 250;

TTF_Font *poppins_regular = NULL;
TTF_Font *poppins_bold = NULL;

SDL_Color tab_fg = {214, 214, 214};

const SDL_Color MAIN_COLOR = {15, 14, 13, 255};
const SDL_Color ACCENT_COLOR = {79, 50, 32, 255};

void updateWindowSize(void)
{
    int width, height;
    SDL_GetWindowSize(window, &width, &height);
    WINDOW_W = width;
    WINDOW_H = height;
}

int initRenderer(void)
{
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "2");   // best filtering for scaled textures
    SDL_SetHint(SDL_HINT_VIDEO_HIGHDPI_DISABLED, "0"); // allow native backing pixels
    SDL_SetHint(SDL_HINT_RENDER_VSYNC, "1");

    SDL_Init(0);
    IMG_Init(IMG_INIT_PNG);
    TTF_Init();

    window = SDL_CreateWindow("FlexIDE", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_W, WINDOW_H, SDL_WINDOW_BORDERLESS | SDL_WINDOW_MAXIMIZED);
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    if (!window || !renderer)
        return 0;

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    poppins_regular = TTF_OpenFont("assets/Poppins/Poppins-Regular.ttf", BORDER_ICON_H + 1);
    poppins_bold = TTF_OpenFont("assets/Poppins/Poppins-Bold.ttf", BORDER_ICON_H + 5);

    if (!poppins_regular || !poppins_bold)
        return 0;

    SDL_Color color = {140, 140, 140};
    SDL_Surface *searchSurface = TTF_RenderUTF8_Blended(poppins_regular, searchBar.defaultText, color);
    if (!searchSurface)
        return 0;
    searchBar.t1 = SDL_CreateTextureFromSurface(renderer, searchSurface);
    searchBar.dtw = searchSurface->w;
    searchBar.dth = searchSurface->h;
    SDL_FreeSurface(searchSurface);
    searchBar.text = calloc(1, 1);
    searchBar.tw = 0;
    searchBar.th = BORDER_ICON_H + 5;
    SDL_Rect searchRect = {
        12 * BORDER_PADDING + 4 * BORDER_ICON_H,
        3 * BORDER_HEIGHT / 2 - BORDER_ICON_H - 1,
        WINDOW_W - (4 * BORDER_PADDING + BORDER_ICON_H),
        3 * BORDER_HEIGHT / 2 + BORDER_ICON_H + 1};
    searchBar.rect = searchRect;
    return searchBar.text != NULL;
}

void shutdownRenderer(void)
{
    free(searchBar.text);
    if (poppins_regular)
        TTF_CloseFont(poppins_regular);
    if (poppins_bold)
        TTF_CloseFont(poppins_bold);

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
}

static void initElementTextures(ImageElms *elements, TTF_Font *font, SDL_Color fg)
{
    struct
    {
        const char *source;
        SDL_Texture **texture;
    } entries[] = {
        {elements->src1, &elements->t1}, {elements->src2, &elements->t2},
        {elements->src3, &elements->t3}, {elements->src4, &elements->t4},
        {elements->src5, &elements->t5}, {elements->src6, &elements->t6},
        {elements->src7, &elements->t7}, {elements->src8, &elements->t8},
        {elements->src9, &elements->t9}, {elements->src10, &elements->t10}
    };

    for (size_t i = 0; i < sizeof(entries) / sizeof(*entries); i++)
    {
        const char *source = entries[i].source;
        if (!*source || *entries[i].texture)
            continue;

        SDL_Surface *surface = font ? TTF_RenderUTF8_Blended(font, source, fg) : IMG_Load(source);
        if (surface)
        {
            *entries[i].texture = SDL_CreateTextureFromSurface(renderer, surface);
            SDL_FreeSurface(surface);
        }
    }
}

void initImageElms(ImageElms *elements)
{
    initElementTextures(elements, NULL, (SDL_Color){0});
}

void initTextElms(ImageElms *elements, TTF_Font *font, SDL_Color fg)
{
    initElementTextures(elements, font, fg);
}
