#include <SDL2/SDL.h>
#include <stdbool.h>
#include <time.h>
#include "core/terminal.h"
#include "game/game.h"

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    srand(time(NULL));

    Terminal term;
    if (!terminal_init(&term, "Astro", 1280, 720, "res/curses_640x300.png", 8, 12)) {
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
                if (game.current_scene == SCENE_START || game.current_scene == SCENE_GAME_OVER) {
                    game_free(&game);
                    game_init(&game, term.width_in_tiles, term.height_in_tiles);
                    game.current_scene = SCENE_PLAYING;
                } else {
                    switch (e.key.keysym.sym) {
                        case SDLK_ESCAPE:
                            game.is_running = false;
                            break;
                        case SDLK_UP:
                            game.next_command = CMD_MOVE_UP;
                            break;
                        case SDLK_DOWN:
                            game.next_command = CMD_MOVE_DOWN;
                            break;
                        case SDLK_LEFT:
                            game.next_command = CMD_MOVE_LEFT;
                            break;
                        case SDLK_RIGHT:
                            game.next_command = CMD_MOVE_RIGHT;
                            break;
                        case SDLK_i:
                            game.next_command = CMD_INVENTORY;
                            break;
                        case SDLK_w:
                            game.next_command = CMD_USE;
                            break;
                        case SDLK_d:
                            game.next_command = CMD_DROP;
                            break;
                        case SDLK_0:
                            {
                                int p_id = 0; 
                                game.registry.health[p_id].god_mode = !game.registry.health[p_id].god_mode;
                                if (game.registry.health[p_id].god_mode) {
                                    game.registry.senses[p_id].vision = 50;
                                    game_log(&game, "GOD MODE ENABLED");
                                } else {
                                    game.registry.senses[p_id].vision = 20;
                                    game_log(&game, "GOD MODE DISABLED");
                                }
                                game.next_command = CMD_WAIT;
                            }
                            break;
                        case SDLK_PERIOD:
                            if (SDL_GetModState() & KMOD_SHIFT) game.next_command = CMD_STAIRS_DOWN;
                            else game.next_command = CMD_WAIT;
                            break;
                        case SDLK_COMMA:
                            if (SDL_GetModState() & KMOD_SHIFT) game.next_command = CMD_STAIRS_UP;
                            break;
                    }
                }
            }
        }

        game_update(&game);

        terminal_clear(&term);
        game_render(&game, &term);
        terminal_render(&term);
    }

    game_free(&game);
    terminal_close(&term);

    return 0;
}
