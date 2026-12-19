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

struct TabLoad
{
    Tab page;
    SDL_Thread *thread;
    atomic_bool cancelled;
    atomic_bool finished;
    struct TabLoad *next;
};

static TabLoad *cancelledLoads;

static void cancelTabLoad(Tab *tab)
{
    TabLoad *load = tab->load;
    if (load)
    {
        tab->load = NULL;
        atomic_store(&load->cancelled, 1);
        load->next = cancelledLoads;
        cancelledLoads = load;
    }
}

static void finishTabLoad(TabLoad *load, Tab *tab)
{
    SDL_WaitThread(load->thread, NULL);
    if (tab)
    {
        tab->DOM = load->page.DOM;
        tab->CSOM = load->page.CSOM;
        tab->LAYOUT = load->page.LAYOUT;
        tab->layoutAllocations = load->page.layoutAllocations;
        tab->stylenodes = load->page.stylenodes;
        tab->titleSurface = load->page.titleSurface;
        tab->MAXHEIGHT = load->page.MAXHEIGHT;
        tab->load = NULL;
        tab->state = TAB_READY;
    }
    else
    {
        freePage(&load->page);
    }
    free(load->page.src);
    free(load);
}

static void collectCancelledLoads(int wait)
{
    TabLoad **next = &cancelledLoads;
    while (*next)
    {
        TabLoad *load = *next;
        if (wait || atomic_load(&load->finished))
        {
            *next = load->next;
            finishTabLoad(load, NULL);
        }
        else
        {
            next = &load->next;
        }
    }
}

void updateTabLoads(void)
{
    for (Tab *tab = tabHead; tab; tab = tab->next)
    {
        if (tab->load && atomic_load(&tab->load->finished))
            finishTabLoad(tab->load, tab);
    }
    collectCancelledLoads(0);
}

static void destroyTab(Tab *tab)
{
    cancelTabLoad(tab);
    freePage(tab);
    free(tab->src);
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

    tab->state = TAB_UNINITIALIZED;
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

void navigateTab(Tab *tab, char *url)
{
    if (!tab || !url || (tab->load && strcmp(url, tab->src) == 0))
    {
        free(url);
        return;
    }

    cancelTabLoad(tab);
    freePage(tab);
    free(tab->src);
    tab->src = url;
    tab->state = TAB_UNINITIALIZED;
}

static int loadTab(void *arg)
{
    TabLoad *load = arg;
    char *source = fetchUrlSync(load->page.src, &load->cancelled);
    createDOM(source, &load->page, &load->cancelled);
    free(source);
    atomic_store(&load->finished, 1);
    return 0;
}

void startTabLoad(Tab *tab)
{
    if (tab->state != TAB_UNINITIALIZED)
        return;

    TabLoad *load = calloc(1, sizeof(*load));
    if (!load)
        return;
    load->page.src = strdup(tab->src);
    if (!load->page.src)
    {
        free(load);
        return;
    }

    atomic_init(&load->cancelled, 0);
    atomic_init(&load->finished, 0);
    load->thread = SDL_CreateThread(loadTab, "page loader", load);
    if (!load->thread)
    {
        free(load->page.src);
        free(load);
        return;
    }
    tab->load = load;
    tab->state = TAB_LOADING;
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
    collectCancelledLoads(1);
    tabOffset = 0;
}
