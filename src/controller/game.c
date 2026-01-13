#include "game.h"
#include "map_gen.h"
#include "systems/fov_system.h"
#include "systems/ai_system.h"
#include "systems/movement_system.h"
#include "systems/interaction_system.h"
#include "systems/world_system.h"
#include <stdlib.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void game_update(GameState* state) {
    if (state->current_scene == SCENE_INVENTORY) {
        int p_id = 0; // Player is always 0
        switch (state->next_command) {
            case CMD_MOVE_UP: if (state->inventory_cursor > 0) state->inventory_cursor--; break;
            case CMD_MOVE_DOWN: if (state->inventory_cursor < state->registry.inv[p_id].count - 1) state->inventory_cursor++; break;
            case CMD_USE: system_inventory_use(state); break;
            case CMD_DROP: system_inventory_drop(state); break;
            case CMD_INVENTORY: state->current_scene = SCENE_PLAYING; break;
            default: break;
        }
        state->next_command = CMD_NONE;
        return;
    }

    system_tile_timers(state);
    system_projectiles(state);

    if (state->current_scene != SCENE_PLAYING) return;

    while (state->is_running && state->current_scene == SCENE_PLAYING) {
        int actor_id = -1;
        int max_energy = -1;

        for (int i = 0; i < state->registry.count; i++) {
            if (state->registry.active[i] && (state->registry.mask[i] & COMP_ENERGY)) {
                if (state->registry.energy[i].energy > max_energy) {
                    max_energy = state->registry.energy[i].energy;
                    actor_id = i;
                }
            }
        }

        if (actor_id == -1 || max_energy < ACTION_COST) {
            for (int i = 0; i < state->registry.count; i++) {
                if (state->registry.active[i] && (state->registry.mask[i] & COMP_ENERGY)) {
                    state->registry.energy[i].energy += state->registry.energy[i].speed;
                }
            }
            continue; 
        }

        if (state->registry.mask[actor_id] & COMP_PLAYER) {
            if (state->next_command == CMD_NONE) return;
            int dx = 0, dy = 0;
            switch (state->next_command) {
                case CMD_MOVE_UP:    dy = -1; break;
                case CMD_MOVE_DOWN:  dy = 1;  break;
                case CMD_MOVE_LEFT:  dx = -1; break;
                case CMD_MOVE_RIGHT: dx = 1;  break;
                case CMD_STAIRS_DOWN: system_handle_stairs(state, actor_id, true); break;
                case CMD_STAIRS_UP:   system_handle_stairs(state, actor_id, false); break;
                case CMD_INVENTORY: state->current_scene = SCENE_INVENTORY; break;
                default: break;
            }
            if (dx != 0 || dy != 0) system_movement(state, actor_id, dx, dy);
            state->registry.energy[actor_id].energy -= ACTION_COST;
            state->turn_count++;
            state->next_command = CMD_NONE;
            system_compute_fov(state);
        } else if (state->registry.mask[actor_id] & COMP_AI) {
            system_ai_update(state, actor_id);
            state->registry.energy[actor_id].energy -= ACTION_COST;
        } else {
            state->registry.energy[actor_id].energy -= ACTION_COST;
        }
    }
}

void game_log(GameState* state, const char* fmt, ...) {
    for (int i = 0; i < MAX_MESSAGES - 1; i++) strncpy(state->messages[i], state->messages[i+1], MSG_LEN);
    va_list args; va_start(args, fmt);
    vsnprintf(state->messages[MAX_MESSAGES - 1], MSG_LEN, fmt, args);
    va_end(args);
}

void game_init(GameState* state, int w, int h) {
    state->is_running = true; state->depth = 1; state->current_scene = SCENE_START;
    state->inventory_cursor = 0;
    state->map.width = w; state->map.height = h;
    state->map.tiles = malloc(sizeof(Tile) * w * h);
    state->registry.count = 0;
    
    int p_id = state->registry.count++;
    state->registry.active[p_id] = true;
    state->registry.mask[p_id] = COMP_POSITION | COMP_RENDER | COMP_PLAYER | COMP_HEALTH | COMP_ENERGY | COMP_SENSES | COMP_INVENTORY;
    state->registry.pos[p_id] = (Position){0, 0, DIR_DOWN};
    state->registry.render[p_id] = (Render){'@', (SDL_Color){255,255,0,255}};
    state->registry.health[p_id] = (Health){30, 30, false};
    state->registry.energy[p_id] = (Energy){0, DEFAULT_SPEED};
    state->registry.senses[p_id] = (Senses){20, 10, 0};
    state->registry.inv[p_id].count = 0;

    map_generate(&state->map, &state->registry, state->depth);
    system_compute_fov(state);
}

void game_free(GameState* state) { free(state->map.tiles); }
