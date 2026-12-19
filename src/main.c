#include "browser/events.h"
#include "browser/tabs.h"
#include "network/network.h"
#include "renderer/renderer.h"

static void drawFrame(void)
{
    updateTabLoads();
    updateWindowSize();
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderClear(renderer);

    renderPage(currentTab);
    drawBorder(tabHead, tabOffset);
    drawSearchBar();
    renderSetting();

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_RenderPresent(renderer);
    SDL_Delay(16);
}

int main(void)
{
    srand(1000);
    if (!initRenderer())
    {
        shutdownRenderer();
        return -1;
    }

    networkInit();
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    addTab("New Tab", "");

    int running = 1;
    SDL_Event event;
    while (running)
    {
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT ||
                (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE))
            {
                running = 0;
                break;
            }
            handleEvent(event, &running);
        }

        if (!running)
            break;
        if (!currentTab)
            running = 0;
        drawFrame();
    }

    SDL_HideWindow(window);
    clearTabs();
    networkShutdown();
    shutdownRenderer();
    return 0;
}
