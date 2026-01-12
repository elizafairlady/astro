#ifndef GAME_H
#define GAME_H

#include "world.h"
#include "entity.h"
#include "../core/terminal.h"

typedef struct {
    Map map;
    EntityRegistry registry;
    bool is_running;
    uint32_t turn_count;
} GameState;

void game_init(GameState* state, int width, int height);
void game_free(GameState* state);
void game_move_player(GameState* state, int dx, int dy);
void game_render(GameState* state, Terminal* term);

#endif
