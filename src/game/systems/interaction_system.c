#include "../game.h"
#include "../map_gen.h"
#include <stdlib.h>

void handle_trigger(GameState* state, Tile* tile) {
    int id = tile->link_id;
    bool opening = false;
    for (int i = 0; i < state->map.width * state->map.height; i++) {
        if (state->map.tiles[i].link_id == id && state->map.tiles[i].type == TILE_BLOCKER) {
            opening = state->map.tiles[i].blocks_move;
            state->map.tiles[i].blocks_move = !state->map.tiles[i].blocks_move;
            state->map.tiles[i].blocks_sight = !state->map.tiles[i].blocks_sight;
        }
    }
    game_log(state, opening ? "Mechanism toggled: Access Granted." : "Mechanism toggled: Access Denied.");
}

static void handle_stairs(GameState* state, Entity* e, bool down) {
    if (down) {
        game_log(state, "Descending to depth %d...", ++state->depth);
    } else {
        if (state->depth == 1) {
            game_log(state, "You escape the asteroid!");
            state->current_scene = SCENE_GAME_OVER;
            return;
        }
        game_log(state, "Returning to depth %d...", --state->depth);
    }
    Entity player_save = *e;
    game_free(state);
    state->map.tiles = malloc(sizeof(Tile) * state->map.width * state->map.height);
    state->registry.count = 0;
    for (int i = 0; i < MAX_ENTITIES; i++) state->registry.entities[i].active = false;
    state->registry.entities[state->registry.count++] = player_save;
    map_generate(&state->map, &state->registry, state->depth);
    game_compute_fov(state);
}

void system_handle_stairs(GameState* state, Entity* player, bool down) {
    Tile* current_tile = &state->map.tiles[player->y * state->map.width + player->x];
    if (down) {
        if (current_tile->type == TILE_STAIRS_DOWN) handle_stairs(state, player, true);
        else game_log(state, "There are no stairs leading down here.");
    } else {
        if (current_tile->type == TILE_STAIRS_UP) handle_stairs(state, player, false);
        else game_log(state, "There are no stairs leading up here.");
    }
}

void system_inventory_use(GameState* state) {
    Entity* p = &state->registry.entities[0];
    if (p->inventory_count == 0) return;

    int reg_idx = p->inventory[state->inventory_cursor];
    Entity* item = &state->registry.entities[reg_idx];

    if (item->type == ET_POTION) {
        p->hp = (p->hp + 10 > p->max_hp) ? p->max_hp : p->hp + 10;
        game_log(state, "You drink a health potion. You feel better.");
    } else if (item->type == ET_KEY) {
        bool used = false;
        int key_id = item->timer; // link_id stored in timer
        
        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                int nx = p->x + dx, ny = p->y + dy;
                if (nx < 0 || nx >= state->map.width || ny < 0 || ny >= state->map.height) continue;
                Tile* t = &state->map.tiles[ny * state->map.width + nx];
                if (t->type == TILE_BLOCKER && t->link_id == key_id) {
                    game_log(state, "Security clearance accepted. Doors opened.");
                    // Open ALL blockers with this ID
                    for (int i = 0; i < state->map.width * state->map.height; i++) {
                        if (state->map.tiles[i].link_id == key_id && state->map.tiles[i].type == TILE_BLOCKER) {
                            state->map.tiles[i].type = TILE_FLOOR;
                            state->map.tiles[i].blocks_move = false;
                            state->map.tiles[i].blocks_sight = false;
                        }
                    }
                    used = true;
                    break;
                }
            }
            if (used) break;
        }
        if (!used) {
            game_log(state, "This keycard doesn't match any nearby locks.");
            return;
        }
    }

    for (int i = state->inventory_cursor; i < p->inventory_count - 1; i++) {
        p->inventory[i] = p->inventory[i+1];
    }
    p->inventory_count--;
    if (state->inventory_cursor >= p->inventory_count && p->inventory_count > 0) state->inventory_cursor--;
    state->current_scene = SCENE_PLAYING;
}

void system_inventory_drop(GameState* state) {
    Entity* p = &state->registry.entities[0];
    if (p->inventory_count == 0) return;

    int reg_idx = p->inventory[state->inventory_cursor];
    Entity* item = &state->registry.entities[reg_idx];

    item->active = true;
    item->x = p->x;
    item->y = p->y;
    game_log(state, "You drop the item.");

    for (int i = state->inventory_cursor; i < p->inventory_count - 1; i++) {
        p->inventory[i] = p->inventory[i+1];
    }
    p->inventory_count--;
    if (state->inventory_cursor >= p->inventory_count && p->inventory_count > 0) state->inventory_cursor--;
    state->current_scene = SCENE_PLAYING;
}
