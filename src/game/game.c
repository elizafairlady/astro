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
    state->map.tiles[player->y * state->map.width + player->x].visible = true;
    state->map.tiles[player->y * state->map.width + player->x].explored = true;

    // Compute 8 octants
    for (int octant = 0; octant < 8; octant++) {
        compute_fov_recursive(&state->map, player->x, player->y, 1, 20, 1.0f, 0.0f, octant);
    }
}

static void compute_fov_recursive(Map* map, int pc_x, int pc_y, int dist, int max_dist, 
                                 float start_slope, float end_slope, 
                                 int octant) {
    if (start_slope < end_slope) return;
    if (dist > max_dist) return;

    bool was_opaque = false;

    for (int i = dist; i >= 0; i--) {
        int dx = 0, dy = 0;
        // Octant transformation logic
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

        float l_slope = (float)(i + 0.5f) / (dist - 0.5f);
        float r_slope = (float)(i - 0.5f) / (dist + 0.5f);

        if (start_slope < r_slope) continue;
        if (end_slope > l_slope) break;

        // Set visible if within range
        if (dist * dist + i * i <= max_dist * max_dist) {
            map->tiles[map_y * map->width + map_x].visible = true;
            map->tiles[map_y * map->width + map_x].explored = true;
        }

        bool current_opaque = map->tiles[map_y * map->width + map_x].blocks_sight;

        if (was_opaque) {
            if (current_opaque) {
                // Still in a wall, keep moving right to find a gap
                continue;
            } else {
                // Transition from wall to floor: clip the start slope
                was_opaque = false;
                start_slope = l_slope;
            }
        } else {
            if (current_opaque && dist < max_dist) {
                // Transition from floor to wall: recurse for the gap found so far
                compute_fov_recursive(map, pc_x, pc_y, dist + 1, max_dist, start_slope, l_slope, octant);
                was_opaque = true;
            }
        }
    }

    // If the row ended on a floor tile, recurse for the next row
    if (!was_opaque && dist < max_dist) {
        compute_fov_recursive(map, pc_x, pc_y, dist + 1, max_dist, start_slope, end_slope, octant);
    }
}

void game_init(GameState* state, int width, int height) {
    state->is_running = true;
    state->turn_count = 0;
    state->next_command = CMD_NONE;
    
    // Initialize Map
    state->map.width = width;
    state->map.height = height;
    state->map.tiles = malloc(sizeof(Tile) * width * height);
    
    // Initialize Registry
    state->registry.count = 0;
    for (int i = 0; i < MAX_ENTITIES; i++) {
        state->registry.entities[i].active = false;
    }

    // Create Player
    Entity* player = &state->registry.entities[state->registry.count++];
    player->active = true;
    player->components = COMP_POSITION | COMP_RENDER | COMP_PLAYER;
    player->x = width / 2;
    player->y = height / 2;
    player->glyph = '@';
    player->color = (SDL_Color){255, 255, 0, 255}; // Yellow
    player->energy = 0;
    player->speed = DEFAULT_SPEED;

    // Generate Map and place entities
    map_generate(&state->map, &state->registry);

    // Initial FOV
    compute_fov(state);
}

void game_free(GameState* state) {
    if (state->map.tiles) {
        free(state->map.tiles);
        state->map.tiles = NULL;
    }
}

void game_move_player(GameState* state, int dx, int dy) {
    for (int i = 0; i < state->registry.count; i++) {
        Entity* e = &state->registry.entities[i];
        if (e->active && (e->components & COMP_PLAYER)) {
            int new_x = e->x + dx;
            int new_y = e->y + dy;

            if (new_x >= 0 && new_x < state->map.width && new_y >= 0 && new_y < state->map.height) {
                if (!state->map.tiles[new_y * state->map.width + new_x].blocks_move) {
                    e->x = new_x;
                    e->y = new_y;
                    e->energy -= ACTION_COST;
                    state->turn_count++;
                    compute_fov(state);
                }
            }
        }
    }
}

void game_update(GameState* state) {
    while (state->is_running) {
        Entity* actor = NULL;
        int max_energy = -1;

        // Find the entity with the most energy
        for (int i = 0; i < state->registry.count; i++) {
            Entity* e = &state->registry.entities[i];
            if (!e->active) continue;
            if (e->energy > max_energy) {
                max_energy = e->energy;
                actor = e;
            }
        }

        // If no one has enough energy to act, increment everyone
        if (!actor || actor->energy < ACTION_COST) {
            for (int i = 0; i < state->registry.count; i++) {
                Entity* e = &state->registry.entities[i];
                if (e->active) {
                    e->energy += e->speed;
                }
            }
            continue; 
        }

        // An entity is ready to act
        if (actor->components & COMP_PLAYER) {
            if (state->next_command != CMD_NONE) {
                switch (state->next_command) {
                    case CMD_MOVE_UP:    game_move_player(state, 0, -1); break;
                    case CMD_MOVE_DOWN:  game_move_player(state, 0, 1);  break;
                    case CMD_MOVE_LEFT:  game_move_player(state, -1, 0); break;
                    case CMD_MOVE_RIGHT: game_move_player(state, 1, 0);  break;
                    case CMD_WAIT:       actor->energy -= ACTION_COST;   break;
                    default: break;
                }
                state->next_command = CMD_NONE;
            } else {
                // Wait for player input
                return;
            }
        } else if (actor->components & COMP_AI) {
            // Placeholder for AI logic
            actor->energy -= ACTION_COST;
        } else {
            // Fallback for active entities without logic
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
                
                // Calculate a visibility factor (1.0 at player, 0.0 at max distance)
                float factor = 1.0f - (dist / max_fov_dist);
                if (factor < 0.2f) factor = 0.2f; // Minimum brightness for visible tiles

                if (tile->type == TILE_WALL) {
                    fg.r = (Uint8)(200 * factor);
                    fg.g = (Uint8)(200 * factor);
                    fg.b = (Uint8)(200 * factor);
                    fg.a = 255;
                    glyph = '#';
                } else {
                    fg.r = (Uint8)(150 * factor);
                    fg.g = (Uint8)(150 * factor);
                    fg.b = (Uint8)(150 * factor);
                    fg.a = 255;
                    glyph = '.';
                }
            } else {
                // Explored but not visible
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
            if (state->map.tiles[e->y * state->map.width + e->x].visible) {
                terminal_put(term, e->x, e->y, e->glyph, e->color, (SDL_Color){0, 0, 0, 0});
            }
        }
    }
}
