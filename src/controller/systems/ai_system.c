#include "ai_system.h"
#include <math.h>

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

    if (reg->ai[id].behavior) {
        reg->ai[id].behavior(state, id);
    }
}
