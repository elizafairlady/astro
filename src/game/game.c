#include "game.h"
#include <stdlib.h>

void game_init(GameState* state, int width, int height) {
    state->is_running = true;
    state->turn_count = 0;
    state->next_command = CMD_NONE;
    
    // Initialize Map
    state->map.width = width;
    state->map.height = height;
    state->map.tiles = malloc(sizeof(Tile) * width * height);
    
    for (int i = 0; i < width * height; i++) {
        state->map.tiles[i].type = TILE_FLOOR;
        state->map.tiles[i].blocks_move = false;
        state->map.tiles[i].blocks_sight = false;
        state->map.tiles[i].explored = true; 
        state->map.tiles[i].visible = true;
    }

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
                }
            }
        }
    }
}

void game_update(GameState* state) {
    bool player_needs_input = false;

    while (!player_needs_input && state->is_running) {
        for (int i = 0; i < state->registry.count; i++) {
            Entity* e = &state->registry.entities[i];
            if (!e->active) continue;

            // If entity has enough energy to act
            if (e->energy >= ACTION_COST) {
                if (e->components & COMP_PLAYER) {
                    // Process player command
                    if (state->next_command != CMD_NONE) {
                        switch (state->next_command) {
                            case CMD_MOVE_UP:    game_move_player(state, 0, -1); break;
                            case CMD_MOVE_DOWN:  game_move_player(state, 0, 1);  break;
                            case CMD_MOVE_LEFT:  game_move_player(state, -1, 0); break;
                            case CMD_MOVE_RIGHT: game_move_player(state, 1, 0);  break;
                            case CMD_WAIT:       e->energy -= ACTION_COST;       break;
                            default: break;
                        }
                        state->next_command = CMD_NONE;
                    } else {
                        // Stop simulation and wait for player input
                        player_needs_input = true;
                        return;
                    }
                } else if (e->components & COMP_AI) {
                    // Future AI logic here
                    e->energy -= ACTION_COST;
                }
            } else {
                // Gain energy based on speed
                e->energy += e->speed;
            }
        }
    }
}

void game_render(GameState* state, Terminal* term) {
    for (int y = 0; y < state->map.height; y++) {
        for (int x = 0; x < state->map.width; x++) {
            Tile* tile = &state->map.tiles[y * state->map.width + x];
            uint16_t glyph = ' ';
            SDL_Color fg = {100, 100, 100, 255};
            SDL_Color bg = {0, 0, 0, 255};

            switch (tile->type) {
                case TILE_FLOOR: glyph = '.'; break;
                case TILE_WALL:  glyph = '#'; fg = (SDL_Color){200, 200, 200, 255}; break;
                default: break;
            }
            terminal_put(term, x, y, glyph, fg, bg);
        }
    }

    for (int i = 0; i < state->registry.count; i++) {
        Entity* e = &state->registry.entities[i];
        if (e->active && (e->components & COMP_RENDER) && (e->components & COMP_POSITION)) {
            terminal_put(term, e->x, e->y, e->glyph, e->color, (SDL_Color){0, 0, 0, 0});
        }
    }
}
