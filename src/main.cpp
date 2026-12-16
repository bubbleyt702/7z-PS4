#include <SDL2/SDL.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <cstdint>
#include <cstdio>

static void logStage(const char* message) {
    FILE* file = std::fopen("/data/7z-PS4.log", "a");
    if (file) {
        std::fprintf(file, "%s\n", message);
        std::fclose(file);
    }
}

// Keep the process alive on startup failures so the PS4 does not immediately
// close the app. The last successful stage is written to /data/7z-PS4.log.
static void stayAlive() {
    for (;;) SDL_Delay(1000);
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    logStage("ENTRY");

    // The working PS4 Calculator template initializes SDL video only and
    // reads the DualShock controller through the native Orbis Pad API.
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        logStage("SDL_VIDEO_INIT_FAILED");
        stayAlive();
    }
    logStage("SDL_VIDEO_INIT_OK");

    OrbisUserServiceInitializeParams userParams{};
    userParams.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST;
    int userId = -1;

    const int userServiceResult = sceUserServiceInitialize(&userParams);
    if (userServiceResult != 0) logStage("USER_SERVICE_INIT_FAILED");

    if (sceUserServiceGetInitialUser(&userId) != 0 || userId < 0) {
        logStage("GET_INITIAL_USER_FAILED");
        userId = -1;
    }

    const int padInitResult = scePadInit();
    if (padInitResult != 0) logStage("PAD_INIT_FAILED");

    int padHandle = -1;
    if (userId >= 0) {
        padHandle = scePadOpen(userId, ORBIS_PAD_PORT_TYPE_STANDARD, 0, nullptr);
    }
    if (padHandle < 0) logStage("PAD_OPEN_FAILED");
    else logStage("NATIVE_PAD_OPEN_OK");

    SDL_Window* window = SDL_CreateWindow(
        "7-Zip PS4",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        1280,
        720,
        SDL_WINDOW_SHOWN
    );
    if (!window) {
        logStage("WINDOW_CREATE_FAILED");
        if (padHandle >= 0) scePadClose(padHandle);
        stayAlive();
    }
    logStage("WINDOW_CREATE_OK");

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );
    if (!renderer) renderer = SDL_CreateRenderer(window, -1, 0);
    if (!renderer) {
        logStage("RENDERER_CREATE_FAILED");
        if (padHandle >= 0) scePadClose(padHandle);
        stayAlive();
    }
    logStage("RENDERER_CREATE_OK");

    SDL_RenderSetLogicalSize(renderer, 1280, 720);

    bool running = true;
    SDL_Event event;
    OrbisPadData padData{};
    std::uint32_t previousButtons = 0;

    logStage("UI_LOOP_ENTERED");

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
        }

        if (padHandle >= 0 && scePadReadState(padHandle, &padData) == 0) {
            const std::uint32_t pressed = padData.buttons & ~previousButtons;
            if (pressed & ORBIS_PAD_BUTTON_OPTIONS) {
                logStage("OPTIONS_EXIT");
                running = false;
            }
            previousButtons = padData.buttons;
        }

        SDL_SetRenderDrawColor(renderer, 12, 18, 30, 255);
        SDL_RenderClear(renderer);

        // Simple startup screen; ZIP browsing and extraction are not added
        // until this native SDL2 startup path is verified on-console.
        SDL_SetRenderDrawColor(renderer, 35, 130, 245, 255);
        SDL_Rect topBar{0, 0, 1280, 7};
        SDL_RenderFillRect(renderer, &topBar);

        SDL_SetRenderDrawColor(renderer, 25, 43, 68, 255);
        SDL_Rect panel{72, 180, 1136, 300};
        SDL_RenderFillRect(renderer, &panel);

        SDL_SetRenderDrawColor(renderer, 80, 150, 225, 255);
        SDL_Rect outline{72, 180, 1136, 300};
        SDL_RenderDrawRect(renderer, &outline);

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    logStage("UI_LOOP_EXITED");
    if (padHandle >= 0) scePadClose(padHandle);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    logStage("SDL_CLEANUP_DONE");

    // Avoid returning from the PS4 homebrew process; this mirrors the
    // already-tested Calculator template's shutdown behavior.
    stayAlive();
    return 0;
}
