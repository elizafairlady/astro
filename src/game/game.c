#include "game.h"
#include <stdlib.h>

void game_init(GameState* state, int width, int height) {
    state->is_running = true;
    state->turn_count = 0;
    
    // Initialize Map
    state->map.width = width;
    state->map.height = height;
    state->map.tiles = malloc(sizeof(Tile) * width * height);
    
    for (int i = 0; i < width * height; i++) {
        state->map.tiles[i].type = TILE_FLOOR;
        state->map.tiles[i].blocks_move = false;
        state->map.tiles[i].blocks_sight = false;
        state->map.tiles[i].explored = true; // For now, everything is explored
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

            // Bounds check
            if (new_x >= 0 && new_x < state->map.width && new_y >= 0 && new_y < state->map.height) {
                // Collision check
                if (!state->map.tiles[new_y * state->map.width + new_x].blocks_move) {
                    e->x = new_x;
                    e->y = new_y;
                    state->turn_count++;
                }
            }
        }
    }
}

void game_render(GameState* state, Terminal* term) {
    // 1. Render Map
    for (int y = 0; y < state->map.height; y++) {
        for (int x = 0; x < state->map.width; x++) {
            Tile* tile = &state->map.tiles[y * state->map.width + x];
            uint16_t glyph = ' ';
            SDL_Color fg = {100, 100, 100, 255};
            SDL_Color bg = {0, 0, 0, 255};

            switch (tile->type) {
                case TILE_FLOOR:
                    glyph = '.';
                    break;
                case TILE_WALL:
                    glyph = '#';
                    fg = (SDL_Color){200, 200, 200, 255};
                    break;
                default:
                    break;
            }
            
            terminal_put(term, x, y, glyph, fg, bg);
        }
    }

    // 2. Render Entities
    for (int i = 0; i < state->registry.count; i++) {
        Entity* e = &state->registry.entities[i];
        if (e->active && (e->components & COMP_RENDER) && (e->components & COMP_POSITION)) {
            terminal_put(term, e->x, e->y, e->glyph, e->color, (SDL_Color){0, 0, 0, 0});
        }
    }
}
