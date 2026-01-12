#ifndef GAME_H
#define GAME_H

#include "world.h"
#include "entity.h"

typedef struct {
    Map map;
    EntityRegistry registry;
    bool is_running;
    uint32_t turn_count;
} GameState;

#endif
