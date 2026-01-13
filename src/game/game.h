#ifndef GAME_H
#define GAME_H

#include "world.h"
#include "entity.h"
#include "../core/terminal.h"

#define MAX_MESSAGES 5
#define MSG_LEN 80

typedef enum {
    SCENE_START,
    SCENE_PLAYING,
    SCENE_INVENTORY,
    SCENE_GAME_OVER
} Scene;

typedef enum {
    CMD_NONE,
    CMD_MOVE_UP,
    CMD_MOVE_DOWN,
    CMD_MOVE_LEFT,
    CMD_MOVE_RIGHT,
    CMD_WAIT,
    CMD_STAIRS_UP,
    CMD_STAIRS_DOWN,
    CMD_INVENTORY,
    CMD_USE,
    CMD_DROP
} Command;

typedef struct {
    Map map;
    EntityRegistry registry;
    bool is_running;
    uint32_t turn_count;
    int depth;
    int inventory_cursor;
    Command next_command;
    char messages[MAX_MESSAGES][MSG_LEN];
    Scene current_scene;
} GameState;

// Core Lifecycle
void game_init(GameState* state, int width, int height);
void game_free(GameState* state);
void game_update(GameState* state);
void game_render(GameState* state, Terminal* term);

// Systems
void game_log(GameState* state, const char* fmt, ...);
void game_compute_fov(GameState* state);

#endif
