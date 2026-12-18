#include "browser/tabs.h"
#include "HTML/parser.h"
#include "network/network.h"
#include "renderer/renderer.h"
#include <stdatomic.h>

Tab *tabHead = NULL;
Tab *tabTail = NULL;
Tab *currentTab = NULL;
int tabOffset = 0;

static int nextDefaultPage = 5;

static void waitForTabLoad(Tab *tab)
{
    if (tab->loader)
    {
        SDL_WaitThread(tab->loader, NULL);
        tab->loader = NULL;
    }
}

static void destroyTab(Tab *tab)
{
    waitForTabLoad(tab);
    freePage(tab);
    free(tab->src);
    free(tab->pendingURL);
    SDL_DestroyTexture(tab->titleTexture);
    SDL_DestroyTexture(tab->logoTexture);
    free(tab);
}

static SDL_Texture *loadTabTexture(SDL_Surface *surface)
{
    if (!surface)
        return NULL;
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_FreeSurface(surface);
    return texture;
}

void addTab(const char *title, const char *logoSrc)
{
    Tab *tab = calloc(1, sizeof(*tab));
    if (!tab)
    {
        fprintf(stderr, "addTab: failed to allocate tab\n");
        return;
    }

    atomic_init(&tab->state, TAB_UNINITIALIZED);
    tab->titleTexture = loadTabTexture(TTF_RenderUTF8_Blended(poppins_bold, title, tab_fg));
    if (!tab->titleTexture)
    {
        fprintf(stderr, "addTab: failed to create title texture: %s\n", SDL_GetError());
        destroyTab(tab);
        return;
    }

    tab->faviconColor.r = rand() % 255;
    tab->faviconColor.g = rand() % 255;
    tab->faviconColor.b = rand() % 255;
    tab->faviconColor.a = 255;

    if (logoSrc && *logoSrc)
    {
        tab->logoTexture = loadTabTexture(IMG_Load(logoSrc));
        if (!tab->logoTexture)
        {
            fprintf(stderr, "addTab: failed to load logo '%s': %s\n", logoSrc, IMG_GetError());
            destroyTab(tab);
            return;
        }
    }

    char defaultURL[sizeof("file://pages/default0.html")];
    snprintf(defaultURL, sizeof(defaultURL), "file://pages/default%d.html", nextDefaultPage);
    tab->src = strdup(defaultURL);
    if (!tab->src)
    {
        fprintf(stderr, "addTab: failed to allocate URL\n");
        destroyTab(tab);
        return;
    }

    tab->prev = tabTail;
    if (tabTail)
        tabTail->next = tab;
    else
        tabHead = tab;
    tabTail = tab;
    currentTab = tab;
    nextDefaultPage = (nextDefaultPage + 1) % 6;
}

static void replaceTabPage(Tab *tab, char *url)
{
    waitForTabLoad(tab);
    freePage(tab);
    free(tab->src);
    tab->src = url;
    tab->state = TAB_UNINITIALIZED;
}

void navigateTab(Tab *tab, char *url)
{
    if (!tab)
    {
        free(url);
        return;
    }

    free(tab->pendingURL);
    tab->pendingURL = NULL;

    if (tab->state == TAB_LOADING)
    {
        if (url && tab->src && strcmp(url, tab->src) == 0)
            free(url);
        else
            tab->pendingURL = url;
        return;
    }

    replaceTabPage(tab, url);
}

static int loadTab(void *arg)
{
    Tab *tab = arg;
    char *source = fetchUrlSync(tab->src);
    createDOM(source, &tab);
    free(source);
    tab->state = TAB_READY;
    return 0;
}

void startTabLoad(Tab *tab)
{
    TAB_STATE state = tab->state;
    if (state == TAB_LOADING)
        return;

    if (tab->pendingURL)
    {
        char *url = tab->pendingURL;
        tab->pendingURL = NULL;
        replaceTabPage(tab, url);
    }
    else if (state != TAB_UNINITIALIZED)
    {
        return;
    }

    tab->state = TAB_LOADING;
    tab->loader = SDL_CreateThread(loadTab, "page loader", tab);
    if (!tab->loader)
        tab->state = TAB_UNINITIALIZED;
}

void closeTab(Tab *tab)
{
    if (tab == NULL)
        return;

    if (tab->prev)
    {
        tab->prev->next = tab->next;
    }
    else
    {
        tabHead = tab->next;
    }

    if (tab->next)
    {
        tab->next->prev = tab->prev;
        if (currentTab == tab)
            currentTab = tab->next;
    }
    else
    {
        tabTail = tab->prev;
        if (currentTab == tab)
            currentTab = tab->prev;
    }

    if (!tab->next && !tab->prev)
    {
        currentTab = NULL;
    }

    destroyTab(tab);
}

void clearTabs(void)
{
    while (tabHead)
        closeTab(tabHead);
    tabOffset = 0;
}
