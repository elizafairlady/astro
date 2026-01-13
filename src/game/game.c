#include "game.h"
#include "map_gen.h"
#include <stdlib.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* --- FORWARD DECLARATIONS --- */
static void entity_move_or_attack(GameState* state, Entity* e, int dx, int dy);

/* --- CONTROLLER: AI SYSTEMS --- */

typedef void (*AIBehavior)(GameState* state, Entity* actor);

static void ai_rat(GameState* state, Entity* actor) {
    Entity* player = &state->registry.entities[0];
    int dx = player->x - actor->x;
    int dy = player->y - actor->y;
    float dist = sqrtf((float)(dx*dx + dy*dy));

    bool can_see = (dist <= actor->vision_radius) && state->map.tiles[actor->y * state->map.width + actor->x].visible;
    bool can_hear = (dist <= actor->hearing_radius);

    if (can_see || can_hear) {
        actor->hunt_timer = AI_PERSISTENCE;
    } else if (actor->hunt_timer > 0) {
        actor->hunt_timer--;
    }

    if (actor->hunt_timer > 0) {
        int step_x = (dx > 0) ? 1 : (dx < 0 ? -1 : 0);
        int step_y = (dy > 0) ? 1 : (dy < 0 ? -1 : 0);
        entity_move_or_attack(state, actor, step_x, step_y);
    }
}

static void ai_spider(GameState* state, Entity* actor) {
    Entity* player = &state->registry.entities[0];
    int dx = player->x - actor->x;
    int dy = player->y - actor->y;
    float dist = sqrtf((float)(dx*dx + dy*dy));

    bool can_see = (dist <= actor->vision_radius) && state->map.tiles[actor->y * state->map.width + actor->x].visible;
    bool can_hear = (dist <= actor->hearing_radius);

    if (can_see || can_hear) {
        actor->hunt_timer = AI_PERSISTENCE;
    } else if (actor->hunt_timer > 0) {
        actor->hunt_timer--;
    }

    if (actor->hunt_timer > 0) {
        int target_x = player->x;
        int target_y = player->y;
        switch(player->facing) {
            case DIR_UP:    target_y += 1; break;
            case DIR_DOWN:  target_y -= 1; break;
            case DIR_LEFT:  target_x += 1; break;
            case DIR_RIGHT: target_x -= 1; break;
        }
        int sdx = (target_x - actor->x > 0) ? 1 : (target_x - actor->x < 0 ? -1 : 0);
        int sdy = (target_y - actor->y > 0) ? 1 : (target_y - actor->y < 0 ? -1 : 0);
        
        if (actor->x == target_x && actor->y == target_y) {
            entity_move_or_attack(state, actor, player->x - actor->x, player->y - actor->y);
        } else {
            entity_move_or_attack(state, actor, sdx, sdy);
        }
    }
}

static void ai_demon(GameState* state, Entity* actor) {
    Entity* player = &state->registry.entities[0];
    int dx = player->x - actor->x;
    int dy = player->y - actor->y;
    float dist = sqrtf((float)(dx*dx + dy*dy));

    bool can_see = (dist <= actor->vision_radius) && state->map.tiles[actor->y * state->map.width + actor->x].visible;
    if (can_see) {
        actor->hunt_timer = AI_PERSISTENCE;
    } else if (actor->hunt_timer > 0) {
        actor->hunt_timer--;
    }

    if (actor->timer > 0) {
        actor->timer--;
        return;
    }

    if (actor->hunt_timer > 0) {
        if (dist <= 1.5f) {
            entity_move_or_attack(state, actor, (dx > 0 ? 1 : (dx < 0 ? -1 : 0)), (dy > 0 ? 1 : (dy < 0 ? -1 : 0)));
            actor->ai_state = STATE_FLEE;
            actor->timer = 3;
        } else if (actor->ai_state == STATE_FLEE) {
            entity_move_or_attack(state, actor, (dx > 0 ? -1 : (dx < 0 ? 1 : 0)), (dy > 0 ? -1 : (dy < 0 ? 1 : 0)));
            if (actor->timer <= 1) {
                actor->ai_state = STATE_RECOVER;
                actor->timer = 2;
            }
        } else {
            entity_move_or_attack(state, actor, (dx > 0 ? 1 : (dx < 0 ? -1 : 0)), (dy > 0 ? 1 : (dy < 0 ? -1 : 0)));
        }
    }
}

static void ai_imp(GameState* state, Entity* actor) {
    Entity* player = &state->registry.entities[0];
    int dx = player->x - actor->x;
    int dy = player->y - actor->y;
    float dist = sqrtf((float)(dx*dx + dy*dy));

    bool can_see = (dist <= 8.0f) && state->map.tiles[actor->y * state->map.width + actor->x].visible;

    if (can_see) {
        if (state->registry.count < MAX_ENTITIES) {
            Entity* f = &state->registry.entities[state->registry.count++];
            f->active = true;
            f->type = ET_FIREBALL;
            f->components = COMP_POSITION | COMP_RENDER | COMP_PROJECTILE;
            f->x = actor->x; f->y = actor->y;
            f->glyph = '*'; f->color = (SDL_Color){255, 100, 0, 255};
            f->timer = 10;
            game_log(state, "The Imp hurls a fireball!");
        }
    }
}

static AIBehavior ai_table[] = {
    [ET_PLAYER] = NULL,
    [ET_RAT] = ai_rat,
    [ET_SPIDER] = ai_spider,
    [ET_DEMON] = ai_demon,
    [ET_IMP] = ai_imp,
    [ET_BOULDER] = NULL,
    [ET_FIREBALL] = NULL,
    [ET_POTION] = NULL,
    [ET_KEY] = NULL
};

/* --- CONTROLLER: SYSTEMS --- */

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
                player->hp -= 5;
                game_log(state, "The fireball explodes! You take 5 dmg.");
                e->active = false;
                if (player->hp <= 0) state->current_scene = SCENE_GAME_OVER;
            } else if (e->timer <= 0 || state->map.tiles[e->y * state->map.width + e->x].blocks_move) {
                e->active = false;
            }
        }
    }
}

static void system_tile_timers(GameState* state) {
    for (int i = 0; i < state->map.width * state->map.height; i++) {
        Tile* t = &state->map.tiles[i];
        if (t->type == TILE_PRESSURE_PLATE) {
            bool occupied = false;
            for (int j = 0; j < state->registry.count; j++) {
                Entity* e = &state->registry.entities[j];
                if (e->active && e->x == (i % state->map.width) && e->y == (i / state->map.width)) {
                    occupied = true;
                    break;
                }
            }

            if (occupied) {
                for (int k = 0; k < state->map.width * state->map.height; k++) {
                    if (state->map.tiles[k].link_id == t->link_id && state->map.tiles[k].type == TILE_BLOCKER) {
                        state->map.tiles[k].blocks_move = false;
                        state->map.tiles[k].blocks_sight = false;
                    }
                }
                t->timer = 3;
            } else if (t->timer > 0) {
                t->timer--;
                if (t->timer == 0) {
                    for (int k = 0; k < state->map.width * state->map.height; k++) {
                        if (state->map.tiles[k].link_id == t->link_id && state->map.tiles[k].type == TILE_BLOCKER) {
                            state->map.tiles[k].blocks_move = true;
                            state->map.tiles[k].blocks_sight = true;
                        }
                    }
                }
            }
        }
    }
}

static void handle_trigger(GameState* state, Tile* tile) {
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

static void system_handle_stairs(GameState* state, Entity* player, bool down) {
    Tile* current_tile = &state->map.tiles[player->y * state->map.width + player->x];
    if (down) {
        if (current_tile->type == TILE_STAIRS_DOWN) handle_stairs(state, player, true);
        else game_log(state, "There are no stairs leading down here.");
    } else {
        if (current_tile->type == TILE_STAIRS_UP) handle_stairs(state, player, false);
        else game_log(state, "There are no stairs leading up here.");
    }
}

static void system_inventory_use(GameState* state) {
    Entity* p = &state->registry.entities[0];
    if (p->inventory_count == 0) return;

    int reg_idx = p->inventory[state->inventory_cursor];
    Entity* item = &state->registry.entities[reg_idx];

    if (item->type == ET_POTION) {
        p->hp = (p->hp + 10 > p->max_hp) ? p->max_hp : p->hp + 10;
        game_log(state, "You drink a health potion. You feel better.");
    } else if (item->type == ET_KEY) {
        bool used = false;
        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                int nx = p->x + dx, ny = p->y + dy;
                if (nx < 0 || nx >= state->map.width || ny < 0 || ny >= state->map.height) continue;
                Tile* t = &state->map.tiles[ny * state->map.width + nx];
                if (t->type == TILE_BLOCKER && t->link_id == item->timer) {
                    game_log(state, "You use the keycard. Security locks disengaged.");
                    for (int i = 0; i < state->map.width * state->map.height; i++) {
                        if (state->map.tiles[i].link_id == t->link_id && state->map.tiles[i].type == TILE_BLOCKER) {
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
            game_log(state, "There is nothing to use this key on here.");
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

static void system_inventory_drop(GameState* state) {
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
        if (target_tile->type == TILE_TRIGGER) { handle_trigger(state, target_tile); return; }
        if (target_tile->type == TILE_BLOCKER && target_tile->blocks_move) {
            game_log(state, "The way is blocked.");
            return;
        }
    }

    for (int i = 0; i < state->registry.count; i++) {
        Entity* target = &state->registry.entities[i];
        if (target->active && target != e && target->x == nx && target->y == ny) {
            if (target->components & COMP_PUSHABLE) {
                int px = nx + dx, py = ny + dy;
                if (px >= 0 && px < state->map.width && py >= 0 && py < state->map.height) {
                    if (!state->map.tiles[py * state->map.width + px].blocks_move) {
                        target->x = px; target->y = py;
                        e->x = nx; e->y = ny;
                        return;
                    }
                }
                return;
            }
            if (target->components & COMP_HEALTH) {
                int damage = 2;
                target->hp -= damage;
                game_log(state, "%s hit %s for %d dmg!", (e->type == ET_PLAYER ? "You" : "Enemy"), (target->type == ET_PLAYER ? "you" : "enemy"), damage);
                if (target->hp <= 0) {
                    target->active = false;
                    game_log(state, "The %s dies!", (target->type == ET_PLAYER ? "player" : "enemy"));
                    if (target->type == ET_PLAYER) state->current_scene = SCENE_GAME_OVER;
                }
                return;
            }
        }
    }

    if (!target_tile->blocks_move) {
        e->x = nx;
        e->y = ny;
        
        if (e->type == ET_PLAYER) {
            for (int i = 0; i < state->registry.count; i++) {
                Entity* item = &state->registry.entities[i];
                if (item->active && item->x == e->x && item->y == e->y && (item->components & COMP_ITEM)) {
                    if (e->inventory_count < MAX_INVENTORY) {
                        e->inventory[e->inventory_count++] = i;
                        item->active = false;
                        game_log(state, "You picked up an item.");
                    } else {
                        game_log(state, "Your inventory is full.");
                    }
                }
            }
        }
    }
}

static void draw_text(Terminal* term, int x, int y, const char* text, SDL_Color fg, SDL_Color bg) {
    for (int i = 0; text[i] != '\0'; i++) {
        terminal_put(term, x + i, y, text[i], fg, bg);
    }
}

static void render_ui(GameState* state, Terminal* term) {
    Entity* p = &state->registry.entities[0];
    char buf[128];
    SDL_Color white = {255, 255, 255, 255};
    SDL_Color gray = {50, 50, 50, 255};

    snprintf(buf, sizeof(buf), " HP: %d/%d | Depth: %d | Turn: %d | Pos: %d,%d", p->hp, p->max_hp, state->depth, state->turn_count, p->x, p->y);
    draw_text(term, 0, 0, buf, white, gray);

    for (int i = 0; i < MAX_MESSAGES; i++) {
        if (state->messages[i][0] != '\0') {
            draw_text(term, 0, term->height_in_tiles - MAX_MESSAGES + i, state->messages[i], white, (SDL_Color){0,0,0,255});
        }
    }
}

static void render_map(GameState* state, Terminal* term) {
    Entity* p = &state->registry.entities[0];
    float max_dist = 20.0f;
    for (int y = 0; y < state->map.height - 1; y++) {
        for (int x = 0; x < state->map.width; x++) {
            Tile* t = &state->map.tiles[y * state->map.width + x];
            if (!t->explored) continue;
            SDL_Color fg = {30, 30, 30, 255};
            uint16_t glyph = ' ';
            if (t->visible) {
                float dist = sqrtf(powf(x - p->x, 2) + powf(y - p->y, 2));
                float factor = fmaxf(0.2f, 1.0f - (dist / max_dist));
                switch(t->type) {
                    case TILE_WALL: glyph = '#'; fg = (SDL_Color){(Uint8)(200*factor), (Uint8)(200*factor), (Uint8)(200*factor), 255}; break;
                    case TILE_BLOCKER: glyph = t->blocks_move ? 'X' : '/'; fg = (SDL_Color){255, 0, 0, 255}; break;
                    case TILE_TRIGGER: glyph = '&'; fg = (SDL_Color){0, 255, 255, 255}; break;
                    case TILE_PRESSURE_PLATE: glyph = '_'; fg = (SDL_Color){150, 150, 150, 255}; break;
                    case TILE_KEY: glyph = 'k'; fg = (SDL_Color){255, 255, 0, 255}; break;
                    case TILE_STAIRS_DOWN: glyph = '>'; fg = (SDL_Color){255,255,255,255}; break;
                    case TILE_STAIRS_UP: glyph = '<'; fg = (SDL_Color){255,255,255,255}; break;
                    default: glyph = '.'; fg = (SDL_Color){(Uint8)(150*factor), (Uint8)(150*factor), (Uint8)(150*factor), 255}; break;
                }
            } else {
                switch(t->type) {
                    case TILE_WALL: glyph = '#'; break;
                    case TILE_BLOCKER: glyph = t->blocks_move ? 'X' : '/'; break;
                    case TILE_STAIRS_DOWN: glyph = '>'; break;
                    case TILE_STAIRS_UP: glyph = '<'; break;
                    default: glyph = '.'; break;
                }
            }
            terminal_put(term, x, y + 1, glyph, fg, (SDL_Color){0,0,0,255});
        }
    }
}

static void render_inventory(GameState* state, Terminal* term) {
    Entity* p = &state->registry.entities[0];
    SDL_Color white = {255, 255, 255, 255};
    SDL_Color yellow = {255, 255, 0, 255};
    SDL_Color black = {0, 0, 0, 255};
    SDL_Color gray = {150, 150, 150, 255};

    int win_w = 30, win_h = 15;
    int win_x = (term->width_in_tiles - win_w) / 2;
    int win_y = (term->height_in_tiles - win_h) / 2;

    for (int y = 0; y < win_h; y++) {
        for (int x = 0; x < win_w; x++) {
            terminal_put(term, win_x + x, win_y + y, ' ', black, (SDL_Color){20, 20, 20, 255});
        }
    }
    draw_text(term, win_x + 1, win_y + 1, "INVENTORY", yellow, (SDL_Color){20, 20, 20, 255});

    if (p->inventory_count == 0) {
        draw_text(term, win_x + 1, win_y + 3, "Empty", white, (SDL_Color){20, 20, 20, 255});
    } else {
        for (int i = 0; i < p->inventory_count; i++) {
            Entity* item = &state->registry.entities[p->inventory[i]];
            const char* name = (item->type == ET_POTION) ? "Health Potion" : "Keycard";
            SDL_Color fg = (i == state->inventory_cursor) ? yellow : white;
            char buf[40];
            snprintf(buf, sizeof(buf), "%c %s", (i == state->inventory_cursor ? '>' : '-'), name);
            draw_text(term, win_x + 1, win_y + 3 + i, buf, fg, (SDL_Color){20, 20, 20, 255});
        }
    }
    draw_text(term, win_x + 1, win_h + win_y - 2, "(w) Use  (d) Drop  (i) Close", gray, (SDL_Color){20, 20, 20, 255});
}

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
            system_tile_timers(state);
            system_projectiles(state);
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
            if (ai_table[actor->type]) ai_table[actor->type](state, actor);
            actor->energy -= ACTION_COST;
        } else {
            actor->energy -= ACTION_COST;
        }
    }
}

void game_render(GameState* state, Terminal* term) {
    terminal_clear(term);
    if (state->current_scene == SCENE_START) {
        draw_text(term, (term->width_in_tiles-5)/2, term->height_in_tiles/2, "ASTRO", (SDL_Color){255,255,255,255}, (SDL_Color){0,0,0,255});
    } else {
        render_map(state, term);
        render_ui(state, term);
        for (int i = 0; i < state->registry.count; i++) {
            Entity* e = &state->registry.entities[i];
            if (e->active && (e->components & COMP_RENDER) && state->map.tiles[e->y * state->map.width + e->x].visible) {
                terminal_put(term, e->x, e->y + 1, e->glyph, e->color, (SDL_Color){0,0,0,255});
            }
        }
        if (state->current_scene == SCENE_INVENTORY) render_inventory(state, term);
        if (state->current_scene == SCENE_GAME_OVER) {
            draw_text(term, (term->width_in_tiles-10)/2, term->height_in_tiles/2, "GAME OVER", (SDL_Color){255,0,0,255}, (SDL_Color){0,0,0,255});
        }
    }
    terminal_render(term);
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
    map_generate(&state->map, &state->registry, state->depth);
    game_compute_fov(state);
}

void game_free(GameState* state) { free(state->map.tiles); }
