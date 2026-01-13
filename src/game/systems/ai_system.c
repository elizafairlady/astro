#include "../game.h"
#include <math.h>

typedef void (*AIBehavior)(GameState* state, Entity* actor);

static void entity_move_or_attack(GameState* state, Entity* e, int dx, int dy);

static void ai_rat(GameState* state, Entity* actor) {
    Entity* player = &state->registry.entities[0];
    int dx = player->x - actor->x;
    int dy = player->y - actor->y;
    float dist = sqrtf((float)(dx*dx + dy*dy));

    bool can_see = (dist <= actor->vision_radius) && state->map.tiles[actor->y * state->map.width + actor->x].visible;
    bool can_hear = (dist <= actor->hearing_radius);

    if (can_see || can_hear) {
        actor->hunt_timer = AI_PERSISTENCE;
    } else if (actor->hunt_timer > 0) {
        actor->hunt_timer--;
    }

    if (actor->hunt_timer > 0) {
        int step_x = (dx > 0) ? 1 : (dx < 0 ? -1 : 0);
        int step_y = (dy > 0) ? 1 : (dy < 0 ? -1 : 0);
        entity_move_or_attack(state, actor, step_x, step_y);
    }
}

static void ai_spider(GameState* state, Entity* actor) {
    Entity* player = &state->registry.entities[0];
    int dx = player->x - actor->x;
    int dy = player->y - actor->y;
    float dist = sqrtf((float)(dx*dx + dy*dy));

    bool can_see = (dist <= actor->vision_radius) && state->map.tiles[actor->y * state->map.width + actor->x].visible;
    bool can_hear = (dist <= actor->hearing_radius);

    if (can_see || can_hear) {
        actor->hunt_timer = AI_PERSISTENCE;
    } else if (actor->hunt_timer > 0) {
        actor->hunt_timer--;
    }

    if (actor->hunt_timer > 0) {
        int target_x = player->x;
        int target_y = player->y;
        switch(player->facing) {
            case DIR_UP:    target_y += 1; break;
            case DIR_DOWN:  target_y -= 1; break;
            case DIR_LEFT:  target_x += 1; break;
            case DIR_RIGHT: target_x -= 1; break;
        }
        int sdx = (target_x - actor->x > 0) ? 1 : (target_x - actor->x < 0 ? -1 : 0);
        int sdy = (target_y - actor->y > 0) ? 1 : (target_y - actor->y < 0 ? -1 : 0);
        
        if (actor->x == target_x && actor->y == target_y) {
            entity_move_or_attack(state, actor, player->x - actor->x, player->y - actor->y);
        } else {
            entity_move_or_attack(state, actor, sdx, sdy);
        }
    }
}

static void ai_demon(GameState* state, Entity* actor) {
    Entity* player = &state->registry.entities[0];
    int dx = player->x - actor->x;
    int dy = player->y - actor->y;
    float dist = sqrtf((float)(dx*dx + dy*dy));

    bool can_see = (dist <= actor->vision_radius) && state->map.tiles[actor->y * state->map.width + actor->x].visible;
    if (can_see) {
        actor->hunt_timer = AI_PERSISTENCE;
    } else if (actor->hunt_timer > 0) {
        actor->hunt_timer--;
    }

    if (actor->timer > 0) {
        actor->timer--;
        return;
    }

    if (actor->hunt_timer > 0) {
        if (dist <= 1.5f) {
            entity_move_or_attack(state, actor, (dx > 0 ? 1 : (dx < 0 ? -1 : 0)), (dy > 0 ? 1 : (dy < 0 ? -1 : 0)));
            actor->ai_state = STATE_FLEE;
            actor->timer = 3;
        } else if (actor->ai_state == STATE_FLEE) {
            entity_move_or_attack(state, actor, (dx > 0 ? -1 : (dx < 0 ? 1 : 0)), (dy > 0 ? -1 : (dy < 0 ? 1 : 0)));
            if (actor->timer <= 1) {
                actor->ai_state = STATE_RECOVER;
                actor->timer = 2;
            }
        } else {
            entity_move_or_attack(state, actor, (dx > 0 ? 1 : (dx < 0 ? -1 : 0)), (dy > 0 ? 1 : (dy < 0 ? -1 : 0)));
        }
    }
}

static void ai_imp(GameState* state, Entity* actor) {
    Entity* player = &state->registry.entities[0];
    int dx = player->x - actor->x;
    int dy = player->y - actor->y;
    float dist = sqrtf((float)(dx*dx + dy*dy));

    bool can_see = (dist <= 8.0f) && state->map.tiles[actor->y * state->map.width + actor->x].visible;

    if (can_see) {
        if (state->registry.count < MAX_ENTITIES) {
            Entity* f = &state->registry.entities[state->registry.count++];
            f->active = true;
            f->type = ET_FIREBALL;
            f->components = COMP_POSITION | COMP_RENDER | COMP_PROJECTILE;
            f->x = actor->x; f->y = actor->y;
            f->glyph = '*'; f->color = (SDL_Color){255, 100, 0, 255};
            f->timer = 10;
            game_log(state, "The Imp hurls a fireball!");
        }
    }
}

static AIBehavior ai_table[] = {
    [ET_PLAYER] = NULL,
    [ET_RAT] = ai_rat,
    [ET_SPIDER] = ai_spider,
    [ET_DEMON] = ai_demon,
    [ET_IMP] = ai_imp,
    [ET_BOULDER] = NULL,
    [ET_FIREBALL] = NULL,
    [ET_POTION] = NULL,
    [ET_KEY] = NULL
};

void system_ai_update(GameState* state, Entity* actor) {
    if (ai_table[actor->type]) {
        ai_table[actor->type](state, actor);
    }
}
