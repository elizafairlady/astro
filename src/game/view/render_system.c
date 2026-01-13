#include "../game.h"
#include <stdio.h>
#include <math.h>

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

static SDL_Color get_link_color(int link_id) {
    switch (link_id) {
        case 1: return (SDL_Color){255, 50, 50, 255};   // Red
        case 2: return (SDL_Color){50, 100, 255, 255};  // Blue
        case 3: return (SDL_Color){50, 255, 50, 255};   // Green
        case 4: return (SDL_Color){255, 255, 50, 255};  // Yellow
        case 5: return (SDL_Color){255, 50, 255, 255};  // Magenta
        case 6: return (SDL_Color){50, 255, 255, 255};  // Cyan
        default: return (SDL_Color){200, 200, 200, 255}; // White/Gray
    }
}

static const char* get_link_color_name(int link_id) {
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

static void render_map(GameState* state, Terminal* term) {
    Entity* p = &state->registry.entities[0];
    float max_dist = 20.0f;
    SDL_Color white = {255, 255, 255, 255};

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
                    case TILE_BLOCKER: 
                        glyph = t->blocks_move ? 'X' : '/'; 
                        fg = get_link_color(t->link_id);
                        break;
                    case TILE_TRIGGER: glyph = '&'; fg = (SDL_Color){0, 255, 255, 255}; break;
                    case TILE_PRESSURE_PLATE: glyph = '_'; fg = (SDL_Color){150, 150, 150, 255}; break;
                    case TILE_KEY: glyph = 'k'; fg = (SDL_Color){255, 255, 0, 255}; break;
                    case TILE_STAIRS_DOWN: glyph = '>'; fg = white; break;
                    case TILE_STAIRS_UP: glyph = '<'; fg = white; break;
                    default: glyph = '.'; fg = (SDL_Color){(Uint8)(150*factor), (Uint8)(150*factor), (Uint8)(150*factor), 255}; break;
                }
            } else {
                switch(t->type) {
                    case TILE_WALL: glyph = '#'; break;
                    case TILE_BLOCKER: 
                        glyph = t->blocks_move ? 'X' : '/'; 
                        fg = get_link_color(t->link_id);
                        fg.r /= 2; fg.g /= 2; fg.b /= 2;
                        break;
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

    int win_w = 40, win_h = 15;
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
            char buf[64];
            if (item->type == ET_KEY) {
                snprintf(buf, sizeof(buf), "%c %s Keycard", (i == state->inventory_cursor ? '>' : '-'), get_link_color_name(item->timer));
            } else if (item->type == ET_POTION) {
                snprintf(buf, sizeof(buf), "%c Health Potion", (i == state->inventory_cursor ? '>' : '-'));
            } else {
                snprintf(buf, sizeof(buf), "%c Unknown Item", (i == state->inventory_cursor ? '>' : '-'));
            }
            
            SDL_Color fg = (i == state->inventory_cursor) ? yellow : item->color;
            draw_text(term, win_x + 1, win_y + 3 + i, buf, fg, (SDL_Color){20, 20, 20, 255});
        }
    }
    draw_text(term, win_x + 1, win_y + win_h - 2, "(w) Use  (d) Drop  (i) Close", gray, (SDL_Color){20, 20, 20, 255});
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
