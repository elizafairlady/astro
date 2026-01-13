#ifndef MAP_GEN_H
#define MAP_GEN_H

#include "../model/world.h"
#include "../model/entity.h"

typedef struct {
    int x, y, w, h;
} Rect;

void map_generate(Map* map, EntityRegistry* registry, int depth);

#endif
