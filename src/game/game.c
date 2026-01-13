#include "game.h"
#include "map_gen.h"
#include <stdlib.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* --- SYSTEM PROTOTYPES --- */
void system_ai_update(GameState* state, Entity* actor);
void entity_move_or_attack(GameState* state, Entity* e, int dx, int dy);
void system_handle_stairs(GameState* state, Entity* player, bool down);
void system_inventory_use(GameState* state);
void system_inventory_drop(GameState* state);
static void system_projectiles(GameState* state);
static void system_tile_timers(GameState* state);

/* --- CORE ENGINE LOGIC --- */

void game_update(GameState* state) {
    if (state->current_scene == SCENE_INVENTORY) {
        Entity* p = &state->registry.entities[0];
        switch (state->next_command) {
            case CMD_MOVE_UP: if (state->inventory_cursor > 0) state->inventory_cursor--; break;
            case CMD_MOVE_DOWN: if (state->inventory_cursor < p->inventory_count - 1) state->inventory_cursor++; break;
            case CMD_USE: system_inventory_use(state); break;
            case CMD_DROP: system_inventory_drop(state); break;
            case CMD_INVENTORY: state->current_scene = SCENE_PLAYING; break;
            default: break;
        }
        state->next_command = CMD_NONE;
        return;
    }

    // Process world systems before the entity scheduler to ensure immediate feedback
    system_tile_timers(state);
    system_projectiles(state);

    if (state->current_scene != SCENE_PLAYING) return;

    while (state->is_running && state->current_scene == SCENE_PLAYING) {
        Entity* actor = NULL;
        int max_energy = -1;
        for (int i = 0; i < state->registry.count; i++) {
            if (state->registry.entities[i].active && state->registry.entities[i].energy > max_energy) {
                max_energy = state->registry.entities[i].energy;
                actor = &state->registry.entities[i];
            }
        }
        if (!actor || actor->energy < ACTION_COST) {
            for (int i = 0; i < state->registry.count; i++) {
                if (state->registry.entities[i].active) state->registry.entities[i].energy += state->registry.entities[i].speed;
            }
            continue; 
        }
        if (actor->components & COMP_PLAYER) {
            if (state->next_command == CMD_NONE) return;
            int dx = 0, dy = 0;
            switch (state->next_command) {
                case CMD_MOVE_UP:    dy = -1; break;
                case CMD_MOVE_DOWN:  dy = 1;  break;
                case CMD_MOVE_LEFT:  dx = -1; break;
                case CMD_MOVE_RIGHT: dx = 1;  break;
                case CMD_STAIRS_DOWN: system_handle_stairs(state, actor, true); break;
                case CMD_STAIRS_UP:   system_handle_stairs(state, actor, false); break;
                case CMD_INVENTORY: state->current_scene = SCENE_INVENTORY; break;
                default: break;
            }
            if (dx != 0 || dy != 0) entity_move_or_attack(state, actor, dx, dy);
            actor->energy -= ACTION_COST;
            state->turn_count++;
            state->next_command = CMD_NONE;
            game_compute_fov(state);
        } else if (actor->components & COMP_AI) {
            system_ai_update(state, actor);
            actor->energy -= ACTION_COST;
        } else {
            actor->energy -= ACTION_COST;
        }
    }
}

static void system_projectiles(GameState* state) {
    Entity* player = &state->registry.entities[0];
    for (int i = 0; i < state->registry.count; i++) {
        Entity* e = &state->registry.entities[i];
        if (e->active && (e->components & COMP_PROJECTILE)) {
            int dx = (player->x > e->x) ? 1 : (player->x < e->x ? -1 : 0);
            int dy = (player->y > e->y) ? 1 : (player->y < e->y ? -1 : 0);
            e->x += dx; e->y += dy;
            e->timer--;

            if (e->x == player->x && e->y == player->y) {
                if (!player->god_mode) {
                    player->hp -= 5;
                    game_log(state, "The fireball explodes! You take 5 dmg.");
                    if (player->hp <= 0) state->current_scene = SCENE_GAME_OVER;
                } else {
                    game_log(state, "The fireball washes over you harmlessly.");
                }
                e->active = false;
            } else if (e->timer <= 0 || state->map.tiles[e->y * state->map.width + e->x].blocks_move) {
                e->active = false;
            }
        }
    }
}

static void system_tile_timers(GameState* state) {
    // 1. Determine which link_ids are currently active
    bool pressed[MAX_ENTITIES] = {0};

    for (int i = 0; i < state->map.width * state->map.height; i++) {
        Tile* t = &state->map.tiles[i];
        if (t->type == TILE_PRESSURE_PLATE) {
            int tx = i % state->map.width;
            int ty = i / state->map.width;
            bool occupied = false;

            for (int j = 0; j < state->registry.count; j++) {
                Entity* e = &state->registry.entities[j];
                if (e->active && e->x == tx && e->y == ty) {
                    occupied = true;
                    break;
                }
            }

            if (occupied) {
                pressed[t->link_id] = true;
                t->timer = 2; // Hold open for 2 ticks after stepping off
            } else if (t->timer > 0) {
                pressed[t->link_id] = true;
                t->timer--;
            }
        }
    }

    // 2. Apply the active states to all matching blockers
    for (int i = 0; i < state->map.width * state->map.height; i++) {
        Tile* t = &state->map.tiles[i];
        if (t->type == TILE_BLOCKER && t->link_id > 0) {
            if (pressed[t->link_id]) {
                t->blocks_move = false;
                t->blocks_sight = false;
            } else {
                t->blocks_move = true;
                t->blocks_sight = true;
            }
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
    Entity* p = &state->registry.entities[0];
    for (int i = 0; i < state->map.width * state->map.height; i++) state->map.tiles[i].visible = false;
    state->map.tiles[p->y * state->map.width + p->x].visible = state->map.tiles[p->y * state->map.width + p->x].explored = true;
    for (int o = 0; o < 8; o++) compute_fov_recursive(&state->map, p->x, p->y, 1, p->vision_radius, 1.0f, 0.0f, o);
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
    Entity* p = &state->registry.entities[state->registry.count++];
    p->active = true; p->type = ET_PLAYER; p->components = COMP_POSITION | COMP_RENDER | COMP_PLAYER | COMP_HEALTH;
    p->glyph = '@'; p->color = (SDL_Color){255,255,0,255}; p->speed = DEFAULT_SPEED; p->hp = p->max_hp = 30; p->vision_radius = 20;
    p->inventory_count = 0;
    p->god_mode = false;
    map_generate(&state->map, &state->registry, state->depth);
    game_compute_fov(state);
}

void game_free(GameState* state) { free(state->map.tiles); }
