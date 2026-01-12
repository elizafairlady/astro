#ifndef WORLD_H
#define WORLD_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    TILE_FLOOR,
    TILE_WALL,
    TILE_CHASM,
    TILE_STAIRS_DOWN
} TileType;

typedef struct {
    TileType type;
    bool explored;
    bool visible;
    bool blocks_move;
    bool blocks_sight;
} Tile;

typedef struct {
    int width;
    int height;
    Tile* tiles;
} Map;

#endif
