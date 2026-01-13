#ifndef WORLD_H
#define WORLD_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    TILE_FLOOR,
    TILE_WALL,
    TILE_CHASM,
    TILE_STAIRS_DOWN,
    TILE_STAIRS_UP,
    TILE_BLOCKER, // Generic: Door, Forcefield, Gate
    TILE_TRIGGER  // Generic: Key, Lever, Terminal
} TileType;

typedef struct {
    TileType type;
    bool explored;
    bool visible;
    bool blocks_move;
    bool blocks_sight;
    int link_id; // 0 if none, matches Blocker to Trigger
} Tile;

typedef struct {
    int width;
    int height;
    Tile* tiles;
} Map;

#endif
