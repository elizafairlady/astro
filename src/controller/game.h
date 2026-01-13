#ifndef GAME_H
#define GAME_H

#include "../model/game_state.h"
#include "../core/terminal.h"

// Core Lifecycle
void game_init(GameState* state, int width, int height);
void game_free(GameState* state);
void game_update(GameState* state);
void game_log(GameState* state, const char* fmt, ...);

#endif
