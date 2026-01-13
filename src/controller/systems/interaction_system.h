#ifndef INTERACTION_SYSTEM_H
#define INTERACTION_SYSTEM_H

#include "../../model/game_state.h"

void handle_trigger(GameState* state, Tile* tile);
void system_handle_stairs(GameState* state, int entity_id, bool down);
void system_inventory_use(GameState* state);
void system_inventory_drop(GameState* state);

#endif
