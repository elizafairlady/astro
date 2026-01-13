#ifndef AI_BEHAVIORS_H
#define AI_BEHAVIORS_H

struct GameState;

// AI behavior callbacks
void ai_rat(struct GameState* state, int id);
void ai_spider(struct GameState* state, int id);
void ai_demon(struct GameState* state, int id);
void ai_imp(struct GameState* state, int id);

#endif
