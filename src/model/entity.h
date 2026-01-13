#ifndef ENTITY_H
#define ENTITY_H

#include "components.h"

#define MAX_ENTITIES 1000
#define ACTION_COST 100
#define DEFAULT_SPEED 100
#define AI_PERSISTENCE 10

typedef enum {
    ET_PLAYER,
    ET_RAT,
    ET_SPIDER,
    ET_DEMON,
    ET_IMP,
    ET_BOULDER,
    ET_FIREBALL,
    ET_POTION,
    ET_KEY
} EntityType;

typedef enum {
    COMP_NONE      = 0,
    COMP_POSITION  = 1 << 0,
    COMP_RENDER    = 1 << 1,
    COMP_HEALTH    = 1 << 2,
    COMP_ENERGY    = 1 << 3,
    COMP_SENSES    = 1 << 4,
    COMP_AI        = 1 << 5,
    COMP_PLAYER    = 1 << 6,
    COMP_ITEM      = 1 << 7,
    COMP_PUSHABLE  = 1 << 8,
    COMP_PROJECTILE = 1 << 9,
    COMP_INVENTORY = 1 << 10
} ComponentMask;

typedef struct {
    uint64_t mask[MAX_ENTITIES];
    Position pos[MAX_ENTITIES];
    Render   render[MAX_ENTITIES];
    Health   health[MAX_ENTITIES];
    Energy   energy[MAX_ENTITIES];
    Senses   senses[MAX_ENTITIES];
    Inventory inv[MAX_ENTITIES];
    AI       ai[MAX_ENTITIES];
    bool     active[MAX_ENTITIES];
    int count;
} EntityRegistry;

// Entity factory
int entity_spawn(EntityRegistry* reg, int x, int y, EntityType type, int link_id);
void entity_destroy(EntityRegistry* reg, int id);

#endif
