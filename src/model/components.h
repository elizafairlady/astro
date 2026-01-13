#ifndef COMPONENTS_H
#define COMPONENTS_H

#include <SDL2/SDL.h>
#include <stdint.h>
#include <stdbool.h>

// Forward declaration for AI behavior callback
struct GameState;
typedef void (*AIBehavior)(struct GameState* state, int entity_id);

typedef enum {
    DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT
} Direction;

typedef enum {
    STATE_IDLE,
    STATE_APPROACH,
    STATE_FLEE,
    STATE_RECOVER
} AIState;

typedef struct { 
    int x, y; 
    Direction facing; 
} Position;

typedef struct { 
    uint16_t glyph; 
    SDL_Color color; 
} Render;

typedef struct { 
    int hp, max_hp; 
    bool god_mode;
} Health;

typedef struct { 
    int energy, speed; 
} Energy;

typedef struct { 
    int vision, hearing, hunt_timer; 
} Senses;

typedef struct { 
    int items[10]; 
    int count; 
} Inventory;

typedef struct { 
    AIBehavior behavior;
    int type;      // EntityType for items, unused for AI entities
    AIState state; 
    int timer; 
} AI;

#endif
