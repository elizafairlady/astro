#include "../game.h"

extern void handle_trigger(GameState* state, Tile* tile);

void entity_move_or_attack(GameState* state, Entity* e, int dx, int dy) {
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
                if (target->type == ET_PLAYER && target->god_mode) {
                    return; // Invincible
                }
                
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
