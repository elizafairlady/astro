#include "game.h"
#include "map_gen.h"
#include <stdlib.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static void compute_fov_recursive(Map* map, int pc_x, int pc_y, int dist, int max_dist, 
                                 float start_slope, float end_slope, 
                                 int octant);

void game_log(GameState* state, const char* fmt, ...) {
    for (int i = 0; i < MAX_MESSAGES - 1; i++) {
        strncpy(state->messages[i], state->messages[i+1], MSG_LEN);
    }
    
    va_list args;
    va_start(args, fmt);
    vsnprintf(state->messages[MAX_MESSAGES - 1], MSG_LEN, fmt, args);
    va_end(args);
}

void compute_fov(GameState* state) {
    Entity* player = NULL;
    for (int i = 0; i < state->registry.count; i++) {
        if (state->registry.entities[i].active && (state->registry.entities[i].components & COMP_PLAYER)) {
            player = &state->registry.entities[i];
            break;
        }
    }
    if (!player) return;

    for (int i = 0; i < state->map.width * state->map.height; i++) {
        state->map.tiles[i].visible = false;
    }

    int p_idx = player->y * state->map.width + player->x;
    if (p_idx >= 0 && p_idx < state->map.width * state->map.height) {
        state->map.tiles[p_idx].visible = true;
        state->map.tiles[p_idx].explored = true;
    }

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
    state->depth = 1;
    state->next_command = CMD_NONE;
    state->current_scene = SCENE_START;
    
    for (int i = 0; i < MAX_MESSAGES; i++) {
        state->messages[i][0] = '\0';
    }
    
    state->map.width = width;
    state->map.height = height;
    state->map.tiles = malloc(sizeof(Tile) * width * height);
    
    state->registry.count = 0;
    for (int i = 0; i < MAX_ENTITIES; i++) {
        state->registry.entities[i].active = false;
    }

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

    map_generate(&state->map, &state->registry, state->depth);
    compute_fov(state);
    game_log(state, "Welcome to Astro!");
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

    if (dx > 0) e->facing = DIR_RIGHT;
    else if (dx < 0) e->facing = DIR_LEFT;
    else if (dy > 0) e->facing = DIR_DOWN;
    else if (dy < 0) e->facing = DIR_UP;

    Tile* target_tile = &state->map.tiles[ny * state->map.width + nx];

    if (e->type == ET_PLAYER) {
        if (target_tile->type == TILE_STAIRS_DOWN) {
            game_log(state, "You descend deeper into the asteroid...");
            state->depth++;
            Entity player_save = *e;
            game_free(state);
            state->map.tiles = malloc(sizeof(Tile) * state->map.width * state->map.height);
            state->registry.count = 0;
            for (int i = 0; i < MAX_ENTITIES; i++) state->registry.entities[i].active = false;
            state->registry.entities[state->registry.count++] = player_save;
            map_generate(&state->map, &state->registry, state->depth);
            compute_fov(state);
            return;
        }

        if (target_tile->type == TILE_STAIRS_UP) {
            if (state->depth == 1) {
                game_log(state, "You escape to the surface!");
                state->current_scene = SCENE_GAME_OVER;
            } else {
                game_log(state, "You return to the previous level.");
                state->depth--;
                Entity player_save = *e;
                game_free(state);
                state->map.tiles = malloc(sizeof(Tile) * state->map.width * state->map.height);
                state->registry.count = 0;
                for (int i = 0; i < MAX_ENTITIES; i++) state->registry.entities[i].active = false;
                state->registry.entities[state->registry.count++] = player_save;
                map_generate(&state->map, &state->registry, state->depth);
                compute_fov(state);
            }
            return;
        }

        if (target_tile->type == TILE_KEY) {
            int id = target_tile->link_id;
            game_log(state, "You found a keycard!");
            for (int i = 0; i < state->map.width * state->map.height; i++) {
                if (state->map.tiles[i].link_id == id && state->map.tiles[i].type == TILE_BLOCKER) {
                    state->map.tiles[i].type = TILE_FLOOR;
                    state->map.tiles[i].blocks_move = false;
                    state->map.tiles[i].blocks_sight = false;
                }
            }
            target_tile->type = TILE_FLOOR;
            return;
        }

        if (target_tile->type == TILE_TRIGGER) {
            int id = target_tile->link_id;
            bool opening = false;
            // Find first matching blocker to check state
            for (int i = 0; i < state->map.width * state->map.height; i++) {
                if (state->map.tiles[i].link_id == id && state->map.tiles[i].type == TILE_BLOCKER) {
                    opening = state->map.tiles[i].blocks_move;
                    break;
                }
            }
            game_log(state, opening ? "You toggle the terminal: Access Granted." : "You toggle the terminal: Access Denied.");
            for (int i = 0; i < state->map.width * state->map.height; i++) {
                if (state->map.tiles[i].link_id == id && state->map.tiles[i].type == TILE_BLOCKER) {
                    state->map.tiles[i].blocks_move = !state->map.tiles[i].blocks_move;
                    state->map.tiles[i].blocks_sight = !state->map.tiles[i].blocks_sight;
                }
            }
            return;
        }

        if (target_tile->type == TILE_BLOCKER && target_tile->blocks_move) {
            game_log(state, "The way is blocked.");
            return;
        }
    }

    for (int i = 0; i < state->registry.count; i++) {
        Entity* target = &state->registry.entities[i];
        if (target->active && target != e && target->x == nx && target->y == ny && (target->components & COMP_HEALTH)) {
            int damage = 2;
            target->hp -= damage;
            
            const char* attacker = (e->type == ET_PLAYER) ? "You" : (e->type == ET_RAT ? "Rat" : "Spider");
            const char* victim = (target->type == ET_PLAYER) ? "you" : (target->type == ET_RAT ? "rat" : "spider");
            
            game_log(state, "%s hit %s for %d dmg!", attacker, victim, damage);

            if (target->hp <= 0) {
                target->active = false;
                game_log(state, "The %s dies!", victim);
                if (target->type == ET_PLAYER) {
                    state->current_scene = SCENE_GAME_OVER;
                }
            }
            return;
        }
    }

    if (!target_tile->blocks_move) {
        e->x = nx;
        e->y = ny;
    }
}

void game_update(GameState* state) {
    if (state->current_scene != SCENE_PLAYING) return;

    while (state->is_running && state->current_scene == SCENE_PLAYING) {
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

static void draw_text_centered(Terminal* term, int y, const char* text, SDL_Color fg, SDL_Color bg) {
    int len = strlen(text);
    int x = (term->width_in_tiles - len) / 2;
    for (int i = 0; i < len; i++) {
        terminal_put(term, x + i, y, text[i], fg, bg);
    }
}

void game_render(GameState* state, Terminal* term) {
    if (state->current_scene == SCENE_START) {
        SDL_Color white = {255, 255, 255, 255};
        SDL_Color black = {0, 0, 0, 255};
        draw_text_centered(term, term->height_in_tiles / 2 - 1, "ASTRO", white, black);
        draw_text_centered(term, term->height_in_tiles / 2 + 1, "Press any key to start", white, black);
        return;
    }

    Entity* player = NULL;
    for (int i = 0; i < state->registry.count; i++) {
        if (state->registry.entities[i].components & COMP_PLAYER) {
            player = &state->registry.entities[i];
            break;
        }
    }
    if (!player) return;

    int px = player->x;
    int py = player->y;

    // Draw Status Bar
    char stats[128];
    snprintf(stats, sizeof(stats), " HP: %d/%d | Depth: %d | Turn: %d | Pos: %d,%d", 
             player->hp, player->max_hp, state->depth, state->turn_count, player->x, player->y);
    for (int i = 0; stats[i] != '\0'; i++) {
        terminal_put(term, i, 0, stats[i], (SDL_Color){255, 255, 255, 255}, (SDL_Color){50, 50, 50, 255});
    }

    float max_fov_dist = 20.0f;

    // Render map offset by 1 row for status bar
    for (int y = 0; y < state->map.height - 1; y++) {
        for (int x = 0; x < state->map.width; x++) {
            Tile* tile = &state->map.tiles[y * state->map.width + x];
            if (!tile->explored) {
                terminal_put(term, x, y + 1, ' ', (SDL_Color){0,0,0,255}, (SDL_Color){0,0,0,255});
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
                } else if (tile->type == TILE_BLOCKER) {
                    fg = (SDL_Color){255, 0, 0, 255};
                    glyph = tile->blocks_move ? 'X' : '/';
                } else if (tile->type == TILE_TRIGGER) {
                    fg = (SDL_Color){0, 255, 255, 255};
                    glyph = '&';
                } else if (tile->type == TILE_KEY) {
                    fg = (SDL_Color){255, 255, 0, 255};
                    glyph = 'k';
                } else if (tile->type == TILE_STAIRS_DOWN) {
                    fg = (SDL_Color){255, 255, 255, 255};
                    glyph = '>';
                } else if (tile->type == TILE_STAIRS_UP) {
                    fg = (SDL_Color){255, 255, 255, 255};
                    glyph = '<';
                } else {
                    fg = (SDL_Color){(Uint8)(150 * factor), (Uint8)(150 * factor), (Uint8)(150 * factor), 255};
                    glyph = '.';
                }
            } else {
                if (tile->type == TILE_WALL) {
                    fg = (SDL_Color){40, 40, 40, 255};
                    glyph = '#';
                } else if (tile->type == TILE_BLOCKER) {
                    fg = (SDL_Color){100, 0, 0, 255};
                    glyph = tile->blocks_move ? 'X' : '/';
                } else if (tile->type == TILE_TRIGGER) {
                    fg = (SDL_Color){0, 100, 100, 255};
                    glyph = '&';
                } else if (tile->type == TILE_KEY) {
                    fg = (SDL_Color){100, 100, 0, 255};
                    glyph = 'k';
                } else if (tile->type == TILE_STAIRS_DOWN) {
                    fg = (SDL_Color){100, 100, 100, 255};
                    glyph = '>';
                } else if (tile->type == TILE_STAIRS_UP) {
                    fg = (SDL_Color){100, 100, 100, 255};
                    glyph = '<';
                } else {
                    fg = (SDL_Color){30, 30, 30, 255};
                    glyph = '.';
                }
            }
            terminal_put(term, x, y + 1, glyph, fg, bg);
        }
    }

    for (int i = 0; i < state->registry.count; i++) {
        Entity* e = &state->registry.entities[i];
        if (e->active && (e->components & COMP_RENDER) && (e->components & COMP_POSITION)) {
            int e_idx = e->y * state->map.width + e->x;
            if (e_idx >= 0 && e_idx < state->map.width * state->map.height) {
                if (state->map.tiles[e_idx].visible) {
                    terminal_put(term, e->x, e->y + 1, e->glyph, e->color, (SDL_Color){0, 0, 0, 255});
                }
            }
        }
    }

    // Draw Messages at the bottom
    for (int i = 0; i < MAX_MESSAGES; i++) {
        int msg_y = term->height_in_tiles - MAX_MESSAGES + i;
        if (state->messages[i][0] == '\0') continue;
        for (int j = 0; state->messages[i][j] != '\0'; j++) {
            terminal_put(term, j, msg_y, state->messages[i][j], (SDL_Color){200, 200, 200, 255}, (SDL_Color){0, 0, 0, 255});
        }
    }

    if (state->current_scene == SCENE_GAME_OVER) {
        SDL_Color red = {255, 0, 0, 255};
        SDL_Color black = {0, 0, 0, 255};
        draw_text_centered(term, term->height_in_tiles / 2, " YOU DIED ", red, black);
        draw_text_centered(term, term->height_in_tiles / 2 + 1, " Press any key to restart ", red, black);
    }
}
