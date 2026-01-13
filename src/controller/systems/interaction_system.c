#include "interaction_system.h"
#include "fov_system.h"
#include "../game.h"
#include "../map_gen.h"
#include "../../model/world.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

void handle_trigger(GameState* state, Tile* tile) {
    int id = tile->link_id;
    bool found = false;
    for (int i = 0; i < state->map.width * state->map.height; i++) {
        if (state->map.tiles[i].link_id == id && state->map.tiles[i].type == TILE_BLOCKER) {
            state->map.tiles[i].blocks_move = !state->map.tiles[i].blocks_move;
            state->map.tiles[i].blocks_sight = !state->map.tiles[i].blocks_sight;
            found = true;
        }
    }
    if (found) game_log(state, "You hear a heavy mechanism shift.");
    else game_log(state, "The switch clicks, but nothing happens.");
}

void system_handle_stairs(GameState* state, int p_id, bool down) {
    Tile* t = &state->map.tiles[state->registry.pos[p_id].y * state->map.width + state->registry.pos[p_id].x];
    if (down && t->type == TILE_STAIRS_DOWN) {
        state->depth++;
    } else if (!down && t->type == TILE_STAIRS_UP) {
        if (state->depth == 1) { state->current_scene = SCENE_GAME_OVER; return; }
        state->depth--;
    } else {
        game_log(state, "No stairs here."); return;
    }
    
    uint64_t p_mask = state->registry.mask[p_id];
    Position p_pos = state->registry.pos[p_id];
    Render p_render = state->registry.render[p_id];
    Health p_health = state->registry.health[p_id];
    Energy p_energy = state->registry.energy[p_id];
    Senses p_senses = state->registry.senses[p_id];
    Inventory p_inv = state->registry.inv[p_id];

    game_free(state);
    state->map.tiles = malloc(sizeof(Tile) * state->map.width * state->map.height);
    
    memset(&state->registry, 0, sizeof(EntityRegistry));
    
    state->registry.active[p_id] = true;
    state->registry.mask[p_id] = p_mask;
    state->registry.pos[p_id] = p_pos;
    state->registry.render[p_id] = p_render;
    state->registry.health[p_id] = p_health;
    state->registry.energy[p_id] = p_energy;
    state->registry.senses[p_id] = p_senses;
    state->registry.inv[p_id] = p_inv;
    state->registry.count = 1;

    map_generate(&state->map, &state->registry, state->depth);
    system_compute_fov(state);
}

void system_inventory_use(GameState* state) {
    int p_id = 0;
    Inventory* inv = &state->registry.inv[p_id];
    if (inv->count == 0) return;

    int item_id = inv->items[state->inventory_cursor];
    int type = state->registry.ai[item_id].type;

    if (type == ET_POTION) {
        state->registry.health[p_id].hp = fmin(state->registry.health[p_id].max_hp, state->registry.health[p_id].hp + 10);
        game_log(state, "Healed 10 HP.");
    } else if (type == ET_KEY) {
        int key_id = state->registry.ai[item_id].timer;
        bool opened = false;
        for (int i = 0; i < state->map.width * state->map.height; i++) {
            if (state->map.tiles[i].link_id == key_id && state->map.tiles[i].type == TILE_BLOCKER) {
                state->map.tiles[i].type = TILE_FLOOR;
                state->map.tiles[i].blocks_move = false;
                state->map.tiles[i].blocks_sight = false;
                opened = true;
            }
        }
        if (!opened) {
            game_log(state, "No matching doors for this keycard.");
            state->current_scene = SCENE_PLAYING;
            return;
        }
        game_log(state, "Keycard used.");
    }

    for (int i = state->inventory_cursor; i < inv->count - 1; i++) inv->items[i] = inv->items[i+1];
    inv->count--;
    state->current_scene = SCENE_PLAYING;
}

void system_inventory_drop(GameState* state) {
    int p_id = 0;
    Inventory* inv = &state->registry.inv[p_id];
    if (inv->count == 0) return;
    int item_id = inv->items[state->inventory_cursor];
    state->registry.active[item_id] = true;
    state->registry.pos[item_id].x = state->registry.pos[p_id].x;
    state->registry.pos[item_id].y = state->registry.pos[p_id].y;
    for (int i = state->inventory_cursor; i < inv->count - 1; i++) inv->items[i] = inv->items[i+1];
    inv->count--;
    state->current_scene = SCENE_PLAYING;
}
