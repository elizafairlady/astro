#include <SDL2/SDL.h>
#include <stdbool.h>
#include "core/terminal.h"
#include "game/game.h"

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    Terminal term;
    // Assuming 8x12 tileset as mentioned (Dwarf Fortress style)
    if (!terminal_init(&term, "Brogue-like Engine", 1280, 720, "res/curses_640x300.png", 8, 12)) {
        return 1;
    }

    GameState game;
    game_init(&game, term.width_in_tiles, term.height_in_tiles);

    SDL_Event e;

    while (game.is_running) {
        while (SDL_PollEvent(&e) != 0) {
            if (e.type == SDL_QUIT) {
                game.is_running = false;
            } else if (e.type == SDL_KEYDOWN) {
                switch (e.key.keysym.sym) {
                    case SDLK_ESCAPE:
                        game.is_running = false;
                        break;
                    case SDLK_UP:
                        game_move_player(&game, 0, -1);
                        break;
                    case SDLK_DOWN:
                        game_move_player(&game, 0, 1);
                        break;
                    case SDLK_LEFT:
                        game_move_player(&game, -1, 0);
                        break;
                    case SDLK_RIGHT:
                        game_move_player(&game, 1, 0);
                        break;
                }
            }
        }

        terminal_clear(&term);
        game_render(&game, &term);
        terminal_render(&term);
    }

    game_free(&game);
    terminal_close(&term);

    return 0;
}
