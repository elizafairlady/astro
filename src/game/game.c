#include "game.h"
#include "map_gen.h"
#include <stdlib.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* --- SYSTEM PROTOTYPES --- */
void system_ai_update(GameState* state, int entity_id);
void system_movement(GameState* state, int entity_id, int dx, int dy);
void system_handle_stairs(GameState* state, int entity_id, bool down);
void system_inventory_use(GameState* state);
void system_inventory_drop(GameState* state);
void system_projectiles(GameState* state);
void system_tile_timers(GameState* state);

/* --- CORE ENGINE LOGIC --- */

const char* game_get_link_color_name(int link_id) {
    switch (link_id) {
        case 1: return "Red";
        case 2: return "Blue";
        case 3: return "Green";
        case 4: return "Yellow";
        case 5: return "Magenta";
        case 6: return "Cyan";
        default: return "Gray";
    }
}

SDL_Color game_get_link_color(int link_id) {
    SDL_Color colors[] = {
        {255, 50, 50, 255},   // 1: Red
        {50, 100, 255, 255},  // 2: Blue
        {50, 255, 50, 255},   // 3: Green
        {255, 255, 50, 255},  // 4: Yellow
        {255, 50, 255, 255},  // 5: Magenta
        {50, 255, 255, 255}   // 6: Cyan
    };
    if (link_id >= 1 && link_id <= 6) return colors[link_id - 1];
    return (SDL_Color){200, 200, 200, 255};
}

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
            game_compute_fov(state);
        } else if (state->registry.mask[actor_id] & COMP_AI) {
            system_ai_update(state, actor_id);
            state->registry.energy[actor_id].energy -= ACTION_COST;
        } else {
            state->registry.energy[actor_id].energy -= ACTION_COST;
        }
    }
}

static void compute_fov_recursive(Map* map, int pc_x, int pc_y, int dist, int max_dist, float start_slope, float end_slope, int octant) {
    if (start_slope < end_slope || dist > max_dist) return;
    bool was_opaque = false;
    float new_start = start_slope;
    for (int i = dist; i >= 0; i--) {
        int dx = 0, dy = 0;
        switch(octant) {
            case 0: dx = dist; dy = -i; break; case 1: dx = i; dy = -dist; break;
            case 2: dx = -i; dy = -dist; break; case 3: dx = -dist; dy = -i; break;
            case 4: dx = -dist; dy = i; break; case 5: dx = -i; dy = dist; break;
            case 6: dx = i; dy = dist; break; case 7: dx = dist; dy = i; break;
        }
        int mx = pc_x + dx, my = pc_y + dy;
        if (mx < 0 || mx >= map->width || my < 0 || my >= map->height) continue;
        float l_slope = (float)(i + 0.5f) / (float)(dist - 0.5f), r_slope = (float)(i - 0.5f) / (float)(dist + 0.5f);
        if (start_slope < r_slope) continue;
        if (end_slope > l_slope) break;
        if (dist*dist + i*i <= max_dist*max_dist) {
            map->tiles[my * map->width + mx].visible = map->tiles[my * map->width + mx].explored = true;
        }
        if (was_opaque) {
            if (map->tiles[my * map->width + mx].blocks_sight) new_start = r_slope;
            else { was_opaque = false; start_slope = new_start; }
        } else if (map->tiles[my * map->width + mx].blocks_sight && dist < max_dist) {
            compute_fov_recursive(map, pc_x, pc_y, dist + 1, max_dist, start_slope, l_slope, octant);
            was_opaque = true; new_start = r_slope;
        }
    }
    if (!was_opaque && dist < max_dist) compute_fov_recursive(map, pc_x, pc_y, dist + 1, max_dist, start_slope, end_slope, octant);
}

void game_compute_fov(GameState* state) {
    int p_id = 0;
    for (int i = 0; i < state->map.width * state->map.height; i++) state->map.tiles[i].visible = false;
    state->map.tiles[state->registry.pos[p_id].y * state->map.width + state->registry.pos[p_id].x].visible = true;
    state->map.tiles[state->registry.pos[p_id].y * state->map.width + state->registry.pos[p_id].x].explored = true;
    for (int o = 0; o < 8; o++) compute_fov_recursive(&state->map, state->registry.pos[p_id].x, state->registry.pos[p_id].y, 1, state->registry.senses[p_id].vision, 1.0f, 0.0f, o);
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
    game_compute_fov(state);
}

void game_free(GameState* state) { free(state->map.tiles); }
