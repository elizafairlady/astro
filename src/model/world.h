#ifndef WORLD_H
#define WORLD_H

#include <stdbool.h>
#include <stdint.h>
#include <SDL2/SDL.h>

typedef enum {
    TILE_FLOOR,
    TILE_WALL,
    TILE_CHASM,
    TILE_STAIRS_DOWN,
    TILE_STAIRS_UP,
    TILE_BLOCKER, // Generic: Door, Forcefield, Gate
    TILE_TRIGGER, // Toggleable: Lever, Terminal
    TILE_KEY,     // Consumable: Keycard, Data-chip
    TILE_PRESSURE_PLATE // Timed trigger
} TileType;

typedef struct {
    TileType type;
    bool explored;
    bool visible;
    bool blocks_move;
    bool blocks_sight;
    int link_id; // 0 if none, matches Blocker to Trigger/Key
    int timer;   // For timed doors
} Tile;

typedef struct {
    int width;
    int height;
    Tile* tiles;
} Map;

// Link/Puzzle helpers
const char* link_color_name(int link_id);
SDL_Color link_color(int link_id);

#endif
