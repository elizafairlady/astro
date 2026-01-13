#include "../game.h"

void system_projectiles(GameState* state) {
    int p_id = 0;
    EntityRegistry* reg = &state->registry;
    for (int i = 0; i < reg->count; i++) {
        if (reg->active[i] && (reg->mask[i] & COMP_PROJECTILE)) {
            int dx = (reg->pos[p_id].x > reg->pos[i].x) ? 1 : (reg->pos[p_id].x < reg->pos[i].x ? -1 : 0);
            int dy = (reg->pos[p_id].y > reg->pos[i].y) ? 1 : (reg->pos[p_id].y < reg->pos[i].y ? -1 : 0);
            reg->pos[i].x += dx; reg->pos[i].y += dy;
            reg->ai[i].timer--;
            if (reg->pos[i].x == reg->pos[p_id].x && reg->pos[i].y == reg->pos[p_id].y) {
                if (!reg->health[p_id].god_mode) {
                    reg->health[p_id].hp -= 5;
                    game_log(state, "Fireball hit you!");
                    if (reg->health[p_id].hp <= 0) state->current_scene = SCENE_GAME_OVER;
                }
                reg->active[i] = false;
            } else if (reg->ai[i].timer <= 0 || state->map.tiles[reg->pos[i].y * state->map.width + reg->pos[i].x].blocks_move) {
                reg->active[i] = false;
            }
        }
    }
}

void system_tile_timers(GameState* state) {
    bool pressed[MAX_ENTITIES] = {0};
    for (int i = 0; i < state->map.width * state->map.height; i++) {
        Tile* t = &state->map.tiles[i];
        if (t->type == TILE_PRESSURE_PLATE) {
            int tx = i % state->map.width, ty = i / state->map.width;
            bool occupied = false;
            for (int j = 0; j < state->registry.count; j++) {
                if (state->registry.active[j] && state->registry.pos[j].x == tx && state->registry.pos[j].y == ty) {
                    occupied = true; break;
                }
            }
            if (occupied) { pressed[t->link_id] = true; t->timer = 2; }
            else if (t->timer > 0) { pressed[t->link_id] = true; t->timer--; }
        }
    }
    for (int i = 0; i < state->map.width * state->map.height; i++) {
        Tile* t = &state->map.tiles[i];
        if (t->type == TILE_BLOCKER && t->link_id > 0) {
            t->blocks_move = !pressed[t->link_id];
            t->blocks_sight = !pressed[t->link_id];
        }
    }
}
