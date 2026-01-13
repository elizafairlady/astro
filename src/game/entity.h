#ifndef ENTITY_H
#define ENTITY_H

#include <SDL2/SDL.h>
#include <stdint.h>
#include <stdbool.h>

#define MAX_ENTITIES 1000
#define MAX_INVENTORY 10
#define ACTION_COST 100
#define DEFAULT_SPEED 100
#define AI_PERSISTENCE 10 // Number of turns an enemy will hunt after losing sight/sound

typedef enum {
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} Direction;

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
    STATE_IDLE,
    STATE_APPROACH,
    STATE_FLEE,
    STATE_RECOVER
} AIState;

typedef enum {
    COMP_NONE      = 0,
    COMP_POSITION  = 1 << 0,
    COMP_RENDER    = 1 << 1,
    COMP_HEALTH    = 1 << 2,
    COMP_PLAYER    = 1 << 3,
    COMP_AI        = 1 << 4,
    COMP_PUSHABLE  = 1 << 5,
    COMP_PROJECTILE = 1 << 6,
    COMP_ITEM      = 1 << 7
} ComponentMask;

typedef struct {
    bool active;
    ComponentMask components;
    EntityType type;

    // Position Component
    int x, y;
    Direction facing;

    // Render Component
    uint16_t glyph;
    SDL_Color color;

    // Health Component
    int hp;
    int max_hp;

    // Energy/Speed System
    int energy;
    int speed;

    // AI/Senses/State
    int vision_radius;
    int hearing_radius;
    AIState ai_state;
    int timer;      // Cooldowns or projectile life
    int hunt_timer; // Persistence after losing target

    // Inventory
    int inventory[MAX_INVENTORY]; // Indices into registry
    int inventory_count;

    // Debug
    bool god_mode;

} Entity;

typedef struct {
    Entity entities[MAX_ENTITIES];
    int count;
} EntityRegistry;

#endif
