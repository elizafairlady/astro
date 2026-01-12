#include <SDL2/SDL.h>
#include <stdbool.h>
#include "core/terminal.h"

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    Terminal term;
    // Assuming 8x12 tileset as mentioned (Dwarf Fortress style)
    if (!terminal_init(&term, "Brogue-like Engine", 1280, 720, "res/curses_640x300.png", 8, 12)) {
        return 1;
    }

    bool quit = false;
    SDL_Event e;

    SDL_Color white = {255, 255, 255, 255};
    SDL_Color blue = {0, 0, 255, 255};
    SDL_Color black = {0, 0, 0, 255};

    while (!quit) {
        while (SDL_PollEvent(&e) != 0) {
            if (e.type == SDL_QUIT) {
                quit = true;
            }
        }

        terminal_clear(&term);

        // Test pattern
        for (int i = 0; i < 10; i++) {
            terminal_put(&term, 10 + i, 10, '@', white, blue);
        }

        terminal_render(&term);
    }

    terminal_close(&term);

    return 0;
}
