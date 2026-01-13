#ifndef ENTITY_H
#define ENTITY_H

#include <SDL2/SDL.h>
#include <stdint.h>
#include <stdbool.h>

#define MAX_ENTITIES 1000
#define ACTION_COST 100
#define DEFAULT_SPEED 100

typedef enum {
    COMP_NONE      = 0,
    COMP_POSITION  = 1 << 0,
    COMP_RENDER    = 1 << 1,
    COMP_HEALTH    = 1 << 2,
    COMP_PLAYER    = 1 << 3,
    COMP_AI        = 1 << 4
} ComponentMask;

typedef struct {
    bool active;
    ComponentMask components;

    // Position Component
    int x, y;

    // Render Component
    uint16_t glyph;
    SDL_Color color;

    // Health Component
    int hp;
    int max_hp;

    // Energy/Speed System
    int energy;
    int speed;

} Entity;

typedef struct {
    Entity entities[MAX_ENTITIES];
    int count;
} EntityRegistry;

#endif
