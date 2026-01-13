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
    SCENE_GAME_OVER
} Scene;

typedef enum {
    CMD_NONE,
    CMD_MOVE_UP,
    CMD_MOVE_DOWN,
    CMD_MOVE_LEFT,
    CMD_MOVE_RIGHT,
    CMD_WAIT
} Command;

typedef struct {
    Map map;
    EntityRegistry registry;
    bool is_running;
    uint32_t turn_count;
    int depth;
    Command next_command;
    char messages[MAX_MESSAGES][MSG_LEN];
    Scene current_scene;
} GameState;

void game_init(GameState* state, int width, int height);
void game_free(GameState* state);
void game_update(GameState* state);
void game_move_player(GameState* state, int dx, int dy);
void game_render(GameState* state, Terminal* term);
void game_log(GameState* state, const char* fmt, ...);

#endif
