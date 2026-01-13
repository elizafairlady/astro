#include "movement_system.h"
#include "interaction_system.h"
#include "../game.h"
#include "../../model/world.h"

void system_movement(GameState* state, int id, int dx, int dy) {
    EntityRegistry* reg = &state->registry;
    int nx = reg->pos[id].x + dx;
    int ny = reg->pos[id].y + dy;

    if (nx < 0 || nx >= state->map.width || ny < 0 || ny >= state->map.height) return;

    if (dx > 0) reg->pos[id].facing = DIR_RIGHT;
    else if (dx < 0) reg->pos[id].facing = DIR_LEFT;
    else if (dy > 0) reg->pos[id].facing = DIR_DOWN;
    else if (dy < 0) reg->pos[id].facing = DIR_UP;

    Tile* t = &state->map.tiles[ny * state->map.width + nx];

    if (reg->mask[id] & COMP_PLAYER) {
        if (t->type == TILE_TRIGGER) { handle_trigger(state, t); return; }
        if (t->type == TILE_BLOCKER && t->blocks_move) { game_log(state, "The way is blocked."); return; }
    }

    for (int i = 0; i < reg->count; i++) {
        if (reg->active[i] && i != id && reg->pos[i].x == nx && reg->pos[i].y == ny) {
            if (reg->mask[i] & COMP_PUSHABLE) {
                int px = nx + dx, py = ny + dy;
                if (px >= 0 && px < state->map.width && py >= 0 && py < state->map.height && !state->map.tiles[py * state->map.width + px].blocks_move) {
                    reg->pos[i].x = px; reg->pos[i].y = py;
                    reg->pos[id].x = nx; reg->pos[id].y = ny;
                }
                return;
            }
            if (reg->mask[i] & COMP_HEALTH) {
                if (reg->health[i].god_mode) return;
                reg->health[i].hp -= 2;
                game_log(state, "%s hits %s for 2 dmg!", (reg->mask[id] & COMP_PLAYER ? "You" : "Enemy"), (reg->mask[i] & COMP_PLAYER ? "you" : "enemy"));
                if (reg->health[i].hp <= 0) {
                    reg->active[i] = false;
                    if (reg->mask[i] & COMP_PLAYER) state->current_scene = SCENE_GAME_OVER;
                }
                return;
            }
        }
    }

    if (!t->blocks_move) {
        reg->pos[id].x = nx; reg->pos[id].y = ny;
        if (reg->mask[id] & COMP_PLAYER) {
            for (int i = 0; i < reg->count; i++) {
                if (reg->active[i] && (reg->mask[i] & COMP_ITEM) && reg->pos[i].x == nx && reg->pos[i].y == ny) {
                    if (reg->inv[id].count < 10) {
                        reg->inv[id].items[reg->inv[id].count++] = i;
                        reg->active[i] = false;
                        if (reg->ai[i].type == ET_KEY) {
                            game_log(state, "Picked up %s Keycard.", link_color_name(reg->ai[i].timer));
                        } else {
                            game_log(state, "You picked up an item.");
                        }
                    }
                }
            }
        }
    }
}
