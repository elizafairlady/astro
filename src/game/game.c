#include "game.h"
#include "map_gen.h"
#include <stdlib.h>
#include <math.h>

static void compute_fov_recursive(Map* map, int pc_x, int pc_y, int dist, int max_dist, 
                                 float start_slope, float end_slope, 
                                 int octant);

void compute_fov(GameState* state) {
    Entity* player = NULL;
    for (int i = 0; i < state->registry.count; i++) {
        if (state->registry.entities[i].active && (state->registry.entities[i].components & COMP_PLAYER)) {
            player = &state->registry.entities[i];
            break;
        }
    }
    if (!player) return;

    // Reset visibility
    for (int i = 0; i < state->map.width * state->map.height; i++) {
        state->map.tiles[i].visible = false;
    }

    // Player's own tile is visible
    int p_idx = player->y * state->map.width + player->x;
    if (p_idx >= 0 && p_idx < state->map.width * state->map.height) {
        state->map.tiles[p_idx].visible = true;
        state->map.tiles[p_idx].explored = true;
    }

    // Compute 8 octants
    for (int octant = 0; octant < 8; octant++) {
        compute_fov_recursive(&state->map, player->x, player->y, 1, player->vision_radius, 1.0f, 0.0f, octant);
    }
}

static void compute_fov_recursive(Map* map, int pc_x, int pc_y, int dist, int max_dist, 
                                 float start_slope, float end_slope, 
                                 int octant) {
    if (start_slope < end_slope) return;
    if (dist > max_dist) return;

    bool was_opaque = false;
    float new_start_slope = start_slope;

    for (int i = dist; i >= 0; i--) {
        int dx = 0, dy = 0;
        switch(octant) {
            case 0: dx = dist; dy = -i; break;
            case 1: dx = i; dy = -dist; break;
            case 2: dx = -i; dy = -dist; break;
            case 3: dx = -dist; dy = -i; break;
            case 4: dx = -dist; dy = i; break;
            case 5: dx = -i; dy = dist; break;
            case 6: dx = i; dy = dist; break;
            case 7: dx = dist; dy = i; break;
        }

        int map_x = pc_x + dx;
        int map_y = pc_y + dy;

        if (map_x < 0 || map_x >= map->width || map_y < 0 || map_y >= map->height) continue;

        float l_slope = (float)(i + 0.5f) / (float)(dist - 0.5f);
        float r_slope = (float)(i - 0.5f) / (float)(dist + 0.5f);

        if (start_slope < r_slope) continue;
        if (end_slope > l_slope) break;

        if (dist * dist + i * i <= max_dist * max_dist) {
            map->tiles[map_y * map->width + map_x].visible = true;
            map->tiles[map_y * map->width + map_x].explored = true;
        }

        bool current_opaque = map->tiles[map_y * map->width + map_x].blocks_sight;

        if (was_opaque) {
            if (current_opaque) {
                new_start_slope = r_slope;
                continue;
            } else {
                was_opaque = false;
                start_slope = new_start_slope;
            }
        } else {
            if (current_opaque && dist < max_dist) {
                compute_fov_recursive(map, pc_x, pc_y, dist + 1, max_dist, start_slope, l_slope, octant);
                was_opaque = true;
                new_start_slope = r_slope;
            }
        }
    }

    if (!was_opaque && dist < max_dist) {
        compute_fov_recursive(map, pc_x, pc_y, dist + 1, max_dist, start_slope, end_slope, octant);
    }
}

void game_init(GameState* state, int width, int height) {
    state->is_running = true;
    state->turn_count = 0;
    state->next_command = CMD_NONE;
    
    state->map.width = width;
    state->map.height = height;
    state->map.tiles = malloc(sizeof(Tile) * width * height);
    
    state->registry.count = 0;
    for (int i = 0; i < MAX_ENTITIES; i++) {
        state->registry.entities[i].active = false;
    }

    // Initialize player first so it's at index 0
    Entity* player = &state->registry.entities[state->registry.count++];
    player->active = true;
    player->type = ET_PLAYER;
    player->components = COMP_POSITION | COMP_RENDER | COMP_PLAYER | COMP_HEALTH;
    player->x = 0;
    player->y = 0;
    player->facing = DIR_DOWN;
    player->glyph = '@';
    player->color = (SDL_Color){255, 255, 0, 255};
    player->energy = 0;
    player->speed = DEFAULT_SPEED;
    player->hp = 30;
    player->max_hp = 30;
    player->vision_radius = 20;

    map_generate(&state->map, &state->registry);
    compute_fov(state);
}

void game_free(GameState* state) {
    if (state->map.tiles) {
        free(state->map.tiles);
        state->map.tiles = NULL;
    }
}

static void entity_move_or_attack(GameState* state, Entity* e, int dx, int dy) {
    int nx = e->x + dx;
    int ny = e->y + dy;

    if (nx < 0 || nx >= state->map.width || ny < 0 || ny >= state->map.height) return;

    // Update facing
    if (dx > 0) e->facing = DIR_RIGHT;
    else if (dx < 0) e->facing = DIR_LEFT;
    else if (dy > 0) e->facing = DIR_DOWN;
    else if (dy < 0) e->facing = DIR_UP;

    // Check for combat
    for (int i = 0; i < state->registry.count; i++) {
        Entity* target = &state->registry.entities[i];
        if (target->active && target != e && target->x == nx && target->y == ny && (target->components & COMP_HEALTH)) {
            target->hp -= 2;
            if (target->hp <= 0) target->active = false;
            return;
        }
    }

    // Move if not blocked
    if (!state->map.tiles[ny * state->map.width + nx].blocks_move) {
        e->x = nx;
        e->y = ny;
    }
}

void game_update(GameState* state) {
    while (state->is_running) {
        Entity* actor = NULL;
        int max_energy = -1;

        for (int i = 0; i < state->registry.count; i++) {
            Entity* e = &state->registry.entities[i];
            if (!e->active) continue;
            if (e->energy > max_energy) {
                max_energy = e->energy;
                actor = e;
            }
        }

        if (!actor || actor->energy < ACTION_COST) {
            for (int i = 0; i < state->registry.count; i++) {
                Entity* e = &state->registry.entities[i];
                if (e->active) e->energy += e->speed;
            }
            continue; 
        }

        if (actor->components & COMP_PLAYER) {
            if (state->next_command != CMD_NONE) {
                int dx = 0, dy = 0;
                switch (state->next_command) {
                    case CMD_MOVE_UP:    dy = -1; break;
                    case CMD_MOVE_DOWN:  dy = 1;  break;
                    case CMD_MOVE_LEFT:  dx = -1; break;
                    case CMD_MOVE_RIGHT: dx = 1;  break;
                    case CMD_WAIT:       break;
                    default: break;
                }
                if (dx != 0 || dy != 0) entity_move_or_attack(state, actor, dx, dy);
                actor->energy -= ACTION_COST;
                state->turn_count++;
                state->next_command = CMD_NONE;
                compute_fov(state);
            } else {
                return;
            }
        } else if (actor->components & COMP_AI) {
            Entity* player = NULL;
            for(int i=0; i<state->registry.count; i++) {
                if (state->registry.entities[i].active && (state->registry.entities[i].components & COMP_PLAYER)) {
                    player = &state->registry.entities[i];
                    break;
                }
            }
            if (player) {
                int dx = player->x - actor->x;
                int dy = player->y - actor->y;
                float dist = sqrtf((float)(dx*dx + dy*dy));

                // Bounds check before accessing map tiles
                int actor_idx = actor->y * state->map.width + actor->x;
                bool can_see = false;
                if (actor_idx >= 0 && actor_idx < state->map.width * state->map.height) {
                    can_see = (dist <= actor->vision_radius) && state->map.tiles[actor_idx].visible;
                }
                bool can_hear = (dist <= actor->hearing_radius);

                if (actor->type == ET_RAT && (can_see || can_hear)) {
                    int step_x = (dx > 0) ? 1 : (dx < 0 ? -1 : 0);
                    int step_y = (dy > 0) ? 1 : (dy < 0 ? -1 : 0);
                    entity_move_or_attack(state, actor, step_x, step_y);
                } else if (actor->type == ET_SPIDER && (can_see || can_hear)) {
                    int target_x = player->x;
                    int target_y = player->y;
                    switch(player->facing) {
                        case DIR_UP:    target_y += 1; break;
                        case DIR_DOWN:  target_y -= 1; break;
                        case DIR_LEFT:  target_x += 1; break;
                        case DIR_RIGHT: target_x -= 1; break;
                    }
                    int sdx = target_x - actor->x;
                    int sdy = target_y - actor->y;
                    if (sdx == 0 && sdy == 0) {
                        entity_move_or_attack(state, actor, player->x - actor->x, player->y - actor->y);
                    } else {
                        int step_x = (sdx > 0) ? 1 : (sdx < 0 ? -1 : 0);
                        int step_y = (sdy > 0) ? 1 : (sdy < 0 ? -1 : 0);
                        entity_move_or_attack(state, actor, step_x, step_y);
                    }
                }
            }
            actor->energy -= ACTION_COST;
        } else {
            actor->energy -= ACTION_COST;
        }
    }
}

void game_render(GameState* state, Terminal* term) {
    int px = 0, py = 0;
    for (int i = 0; i < state->registry.count; i++) {
        if (state->registry.entities[i].active && (state->registry.entities[i].components & COMP_PLAYER)) {
            px = state->registry.entities[i].x;
            py = state->registry.entities[i].y;
            break;
        }
    }

    float max_fov_dist = 20.0f;

    for (int y = 0; y < state->map.height; y++) {
        for (int x = 0; x < state->map.width; x++) {
            Tile* tile = &state->map.tiles[y * state->map.width + x];
            if (!tile->explored) {
                terminal_put(term, x, y, ' ', (SDL_Color){0,0,0,255}, (SDL_Color){0,0,0,255});
                continue;
            }

            uint16_t glyph = ' ';
            SDL_Color fg;
            SDL_Color bg = {0, 0, 0, 255};

            if (tile->visible) {
                float dx = (float)(x - px);
                float dy = (float)(y - py);
                float dist = sqrtf(dx*dx + dy*dy);
                float factor = 1.0f - (dist / max_fov_dist);
                if (factor < 0.2f) factor = 0.2f;

                if (tile->type == TILE_WALL) {
                    fg = (SDL_Color){(Uint8)(200 * factor), (Uint8)(200 * factor), (Uint8)(200 * factor), 255};
                    glyph = '#';
                } else {
                    fg = (SDL_Color){(Uint8)(150 * factor), (Uint8)(150 * factor), (Uint8)(150 * factor), 255};
                    glyph = '.';
                }
            } else {
                if (tile->type == TILE_WALL) {
                    fg = (SDL_Color){40, 40, 40, 255};
                    glyph = '#';
                } else {
                    fg = (SDL_Color){30, 30, 30, 255};
                    glyph = '.';
                }
            }
            terminal_put(term, x, y, glyph, fg, bg);
        }
    }

    for (int i = 0; i < state->registry.count; i++) {
        Entity* e = &state->registry.entities[i];
        if (e->active && (e->components & COMP_RENDER) && (e->components & COMP_POSITION)) {
            int e_idx = e->y * state->map.width + e->x;
            if (e_idx >= 0 && e_idx < state->map.width * state->map.height) {
                if (state->map.tiles[e_idx].visible) {
                    terminal_put(term, e->x, e->y, e->glyph, e->color, (SDL_Color){0, 0, 0, 255});
                }
            }
        }
    }
}
