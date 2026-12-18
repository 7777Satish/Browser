#include "browser/events.h"
#include "renderer/renderer.h"
#include "browser/tabs.h"
#include "HTML/parser.h"
#include "network/network.h"
#include "utils/mouse.h"

static void updateAddressTexture(void)
{
    SDL_Surface *surface = TTF_RenderUTF8_Blended(poppins_regular, searchBar.text,
                                                  (SDL_Color){205, 205, 205, 255});
    if (!surface)
        return;

    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroyTexture(searchBar.t2);
    searchBar.t2 = texture;
    searchBar.tw = surface->w;
    searchBar.th = surface->h;
    SDL_FreeSurface(surface);
    SHOW_SEARCH_SUGGESTION = 1;
}

static void wheel(SDL_Event event, int mouseY)
{
    if (mouseY < BORDER_HEIGHT)
    {
        int scroll = event.wheel.y;

        if (event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED)
        {
            scroll = -scroll;
        }

        tabOffset -= scroll * 20;

        if (tabOffset < 0)
            tabOffset = 0;
    }
    else if (currentTab && mouseY > 2 * BORDER_HEIGHT)
    {

        int scroll = event.wheel.y;

        if (event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED)
        {
            scroll = -scroll;
        }

        currentTab->scrollY -= scroll * 80;
        if (currentTab->scrollY < 0)
            currentTab->scrollY = 0;
    }
}

static void textInput(SDL_Event event)
{
    SDL_Keymod mods = SDL_GetModState();
    if (searchBar.r1 == 1 && !(mods & KMOD_CTRL))
    {
        size_t len = strlen(searchBar.text);
        size_t len2 = strlen(event.text.text);
        char *txt = realloc(searchBar.text, len + len2 + 1);
        if (!txt)
            return;
        searchBar.text = txt;
        strcat(searchBar.text, event.text.text);
        updateAddressTexture();
    }
}

static void keyDown(SDL_Event event, int *running)
{
    SDL_KeyCode key = event.key.keysym.sym;
    if ((event.key.keysym.mod & KMOD_CTRL) &&
        (event.key.keysym.mod & KMOD_SHIFT) &&
        key == SDLK_c)
    {
        if (!currentTab || currentTab->state != TAB_READY)
        {
            fprintf(stderr, "Cannot copy parsed HTML: no page is ready\n");
        }
        else
        {
            char *html = serializeParsedHTML(currentTab);
            if (!html)
            {
                fprintf(stderr, "Failed to serialize parsed HTML\n");
            }
            else
            {
                if (SDL_SetClipboardText(html) < 0)
                    fprintf(stderr, "Failed to copy parsed HTML: %s\n", SDL_GetError());
                free(html);
            }
        }
    }

    if (searchBar.r1)
    {
        if (event.key.keysym.scancode == SDL_SCANCODE_BACKSPACE)
        {
            size_t len = strlen(searchBar.text);
            if (len > 0)
            {
                if (event.key.keysym.mod & KMOD_CTRL)
                {
                    while (len > 1 && searchBar.text[len - 2] != ' ')
                    {
                        len--;
                    }
                }
                searchBar.text[len - 1] = '\0';

                if (len == 1)
                {
                    SDL_DestroyTexture(searchBar.t2);
                    searchBar.t2 = 0;
                    searchBar.tw = 0;
                }
                else
                {
                    updateAddressTexture();
                }
            }
        }

        if (key == SDLK_RETURN && searchBar.text && currentTab)
        {
            char *url = strdup(searchBar.text);
            if (url)
                navigateTab(currentTab, url);
        }
    }

    if (key == SDLK_ESCAPE)
    {
        searchBar.r1 = 0;
    }

    if ((event.key.keysym.mod & KMOD_CTRL) &&
        key == SDLK_e)
    {
        searchBar.r1 = 1;
    }

    if ((event.key.keysym.mod & KMOD_CTRL) &&
        key == SDLK_t)
    {
        addTab("New Tab", "");
    }

    if ((event.key.keysym.mod & KMOD_CTRL) &&
        key == SDLK_w)
    {
        closeTab(currentTab);
        if (!currentTab)
            *running = 0;
    }

    if (tabHead && (event.key.keysym.mod & KMOD_CTRL) &&
        key >= SDLK_1 && key < SDLK_9)
    {
        int tab = key - SDLK_1;
        Tab *node = tabHead;
        int i = 0;
        for (; i < tab; i++)
        {
            if (!node->next)
                break;
            node = node->next;
        }
        currentTab = node;
    }

    if (tabHead && (event.key.keysym.mod & KMOD_CTRL) &&
        key == SDLK_9)
    {
        currentTab = tabTail;
    }

    if (tabHead && (event.key.keysym.mod & KMOD_CTRL) && (event.key.keysym.mod & KMOD_SHIFT) &&
        key == SDLK_TAB)
    {
        if (currentTab->prev)
            currentTab = currentTab->prev;
        else
            currentTab = tabTail;
    }
    else if (tabHead && (event.key.keysym.mod & KMOD_CTRL) &&
             key == SDLK_TAB)
    {
        if (currentTab->next)
            currentTab = currentTab->next;
        else
            currentTab = tabHead;
    }
}

static void mouseDown(SDL_Event event)
{
    int x = event.motion.x, y = event.motion.y;

    IsMouseDown = 1;

    if (y > BORDER_HEIGHT && y < 2 * BORDER_HEIGHT)
    {
        if (x > searchBar.rect.x && x < searchBar.rect.w && y > searchBar.rect.y && y < searchBar.rect.h)
        {
            searchBar.r1 = 1;
        }
        else
        {
            searchBar.r1 = 0;
            SHOW_SEARCH_SUGGESTION = 0;
        }

        SDL_Rect r6 = {
            WINDOW_W - BORDER_PADDING * 2 - BORDER_ICON_H,
            3 * BORDER_HEIGHT / 2 - BORDER_ICON_H / 2,
            BORDER_ICON_H,
            BORDER_ICON_H};
        if (x > r6.x && x < r6.x + r6.w && y > r6.y && y < r6.y + r6.h)
        {
            SHOW_SETTINGS_MENU = !SHOW_SETTINGS_MENU;
        }
    }
    else
    {
        searchBar.r1 = 0;
        SHOW_SEARCH_SUGGESTION = 0;
    }

    if (y < BORDER_HEIGHT + 50)
    {
        int i = 0;
        Tab *ptr = tabHead;
        while (ptr != NULL)
        {

            int a = TAB_WIDTH * i + 2 * BORDER_PADDING * (i + 1) + BORDER_ICON_H / 2 - tabOffset;

            int dx = x - (a + TAB_WIDTH - 2 * BORDER_PADDING - BORDER_ICON_H);
            int dy = y - BORDER_HEIGHT / 2;

            if (dx * dx + dy * dy <= (BORDER_ICON_H) * (BORDER_ICON_H))
            {
                Tab *next = ptr->next;
                closeTab(ptr);
                i++;
                ptr = next;
                continue;
            }

            if (x > BORDER_PADDING * 2 * (i + 1) + TAB_WIDTH * i - tabOffset && x < BORDER_PADDING * 2 * (i + 1) + TAB_WIDTH * (i + 1) - tabOffset && y > BORDER_PADDING * 1.3 && y < BORDER_HEIGHT - BORDER_PADDING)
            {
                currentTab = ptr;
            }

            i++;
            ptr = ptr->next;
        }
    }

    if (x > WINDOW_W - 200 && y < 100)
    {

        SDL_Rect r3 = {
            WINDOW_W - BORDER_PADDING * 2 - BORDER_ICON_H + BORDER_ICON_H / 2,
            BORDER_HEIGHT / 2,
            BORDER_ICON_H,
            BORDER_ICON_H};

        if ((x - r3.x) * (x - r3.x) + (y - r3.y) * (y - r3.y) <= (BORDER_ICON_H / 2 + 5) * (BORDER_ICON_H / 2 + 5))
        {
            addTab("New Tab", "");
        }
    }

    if (y > 2 * BORDER_HEIGHT)
    {
        if (currentTab && currentTab->hoveredElement && !strcasecmp(currentTab->hoveredElement->tag->name, "a"))
        {

            if (currentTab && currentTab->hoveredElement->tag->attr_href)
            {
                char *href = currentTab->hoveredElement->tag->attr_href;
                char *url = href ? resolveURL(currentTab->src, href) : NULL;

                if (url)
                {
                    printf("%s\n", url);
                    navigateTab(currentTab, url);
                }
            }
        }
    }
}

static void mouseMotion(SDL_Event event)
{
    int x = event.motion.x, y = event.motion.y;
    MouseX = x;
    MouseY = y;
    if (x > WINDOW_W - 200 && y < 100)
    {
        SDL_Rect r1 = {
            WINDOW_W - BORDER_PADDING * 6 - 3 * BORDER_ICON_H + BORDER_ICON_H / 2,
            BORDER_HEIGHT / 2,
            BORDER_ICON_H,
            BORDER_ICON_H};
        SDL_Rect r2 = {
            WINDOW_W - BORDER_PADDING * 4 - 2 * BORDER_ICON_H + BORDER_ICON_H / 2,
            BORDER_HEIGHT / 2,
            BORDER_ICON_H,
            BORDER_ICON_H};
        SDL_Rect r3 = {
            WINDOW_W - BORDER_PADDING * 2 - BORDER_ICON_H + BORDER_ICON_H / 2,
            BORDER_HEIGHT / 2,
            BORDER_ICON_H,
            BORDER_ICON_H};

        if ((x - r1.x) * (x - r1.x) + (y - r1.y) * (y - r1.y) <= (BORDER_ICON_H / 2 + 5) * (BORDER_ICON_H / 2 + 5))
        {
            borderIcons.r2 = 1;
        }
        else
        {
            borderIcons.r2 = 0;
        }

        if ((x - r2.x) * (x - r2.x) + (y - r2.y) * (y - r2.y) <= (BORDER_ICON_H / 2 + 5) * (BORDER_ICON_H / 2 + 5))
        {
            borderIcons.r4 = 1;
        }
        else
        {
            borderIcons.r4 = 0;
        }

        if ((x - r3.x) * (x - r3.x) + (y - r3.y) * (y - r3.y) <= (BORDER_ICON_H / 2 + 5) * (BORDER_ICON_H / 2 + 5))
        {
            borderIcons.r6 = 1;
        }
        else
        {
            borderIcons.r6 = 0;
        }
    }
}

void handleEvent(SDL_Event event, int *running)
{
    SDL_GetMouseState(&MouseX, &MouseY);
    MouseInitialized = 1;

    switch (event.type)
    {
    case SDL_MOUSEWHEEL:
        wheel(event, MouseY);
        break;
    case SDL_TEXTINPUT:
        textInput(event);
        break;
    case SDL_KEYDOWN:
        keyDown(event, running);
        break;
    case SDL_MOUSEBUTTONDOWN:
        mouseDown(event);
        break;
    case SDL_MOUSEBUTTONUP:
        IsMouseDown = 0;
        break;
    case SDL_MOUSEMOTION:
        mouseMotion(event);
        break;
    case SDL_WINDOWEVENT:
        if (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
            event.window.event == SDL_WINDOWEVENT_MAXIMIZED ||
            event.window.event == SDL_WINDOWEVENT_RESTORED)
        {
            if (currentTab && currentTab->state == TAB_READY)
            {
                currentTab->MAXHEIGHT = 0;
                double width = 0, height = 0;
                BFCLayout(currentTab->LAYOUT, 0, 0, &width, &height, 0, 0);
            }
            updateWindowSize();
        }
        break;
    }
}
