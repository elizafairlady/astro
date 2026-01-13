#include "../game.h"
#include <math.h>
#include <stdlib.h>

void system_ai_update(GameState* state, int id) {
    EntityRegistry* reg = &state->registry;
    int p_id = 0;
    
    int dx = reg->pos[p_id].x - reg->pos[id].x;
    int dy = reg->pos[p_id].y - reg->pos[id].y;
    float dist = sqrtf((float)(dx*dx + dy*dy));

    bool can_see = (dist <= reg->senses[id].vision) && state->map.tiles[reg->pos[id].y * state->map.width + reg->pos[id].x].visible;
    bool can_hear = (dist <= reg->senses[id].hearing);

    if (can_see || can_hear) reg->senses[id].hunt_timer = AI_PERSISTENCE;
    else if (reg->senses[id].hunt_timer > 0) reg->senses[id].hunt_timer--;

    if (reg->senses[id].hunt_timer <= 0) return;

    int type = reg->ai[id].type;
    if (type == ET_RAT) {
        system_movement(state, id, (dx > 0 ? 1 : (dx < 0 ? -1 : 0)), (dy > 0 ? 1 : (dy < 0 ? -1 : 0)));
    } else if (type == ET_SPIDER) {
        int tx = reg->pos[p_id].x, ty = reg->pos[p_id].y;
        switch(reg->pos[p_id].facing) {
            case DIR_UP: ty++; break; case DIR_DOWN: ty--; break;
            case DIR_LEFT: tx++; break; case DIR_RIGHT: tx--; break;
        }
        system_movement(state, id, (tx > reg->pos[id].x ? 1 : -1), (ty > reg->pos[id].y ? 1 : -1));
    } else if (type == ET_DEMON) {
        if (reg->ai[id].timer > 0) { reg->ai[id].timer--; return; }
        if (dist <= 1.5f) {
            system_movement(state, id, (dx > 0 ? 1 : -1), (dy > 0 ? 1 : -1));
            reg->ai[id].state = STATE_FLEE; reg->ai[id].timer = 3;
        } else if (reg->ai[id].state == STATE_FLEE) {
            system_movement(state, id, (dx > 0 ? -1 : 1), (dy > 0 ? -1 : 1));
            if (reg->ai[id].timer <= 1) { reg->ai[id].state = STATE_RECOVER; reg->ai[id].timer = 2; }
        } else {
            system_movement(state, id, (dx > 0 ? 1 : -1), (dy > 0 ? 1 : -1));
        }
    } else if (type == ET_IMP) {
        if (reg->ai[id].timer > 0) reg->ai[id].timer--;
        if (can_see) {
            if (dist < 6.0f) system_movement(state, id, (dx > 0 ? -1 : 1), (dy > 0 ? -1 : 1));
            else if (dist > 8.0f) system_movement(state, id, (dx > 0 ? 1 : -1), (dy > 0 ? 1 : -1));
            if (reg->ai[id].timer == 0 && dist <= 8.0f) {
                int f_id = reg->count++;
                reg->active[f_id] = true; reg->mask[f_id] = COMP_POSITION | COMP_RENDER | COMP_PROJECTILE;
                reg->pos[f_id] = (Position){reg->pos[id].x, reg->pos[id].y, DIR_DOWN};
                reg->render[f_id] = (Render){'*', (SDL_Color){255,100,0,255}};
                reg->ai[f_id].timer = 10; reg->ai[id].timer = 15;
                game_log(state, "The Imp hurls a fireball!");
            }
        }
    }
}
