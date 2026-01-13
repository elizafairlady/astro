#include "entity.h"
#include "world.h"
#include "../controller/ai_behaviors.h"

int entity_spawn(EntityRegistry* reg, int x, int y, EntityType type, int link_id) {
    if (reg->count >= MAX_ENTITIES) return -1;
    int id = reg->count++;
    reg->active[id] = true;
    reg->pos[id] = (Position){x, y, DIR_DOWN};
    reg->render[id].glyph = ' ';
    reg->mask[id] = COMP_POSITION | COMP_RENDER;
    reg->ai[id].behavior = NULL;
    
    switch(type) {
        case ET_RAT:
            reg->render[id] = (Render){'r', {160,82,45,255}};
            reg->mask[id] |= COMP_AI | COMP_HEALTH | COMP_ENERGY | COMP_SENSES;
            reg->health[id] = (Health){10,10,0};
            reg->energy[id] = (Energy){0,80};
            reg->senses[id] = (Senses){10,15,0};
            reg->ai[id].behavior = ai_rat;
            break;
        case ET_SPIDER:
            reg->render[id] = (Render){'s', {80,80,80,255}};
            reg->mask[id] |= COMP_AI | COMP_HEALTH | COMP_ENERGY | COMP_SENSES;
            reg->health[id] = (Health){8,8,0};
            reg->energy[id] = (Energy){0,120};
            reg->senses[id] = (Senses){8,20,0};
            reg->ai[id].behavior = ai_spider;
            break;
        case ET_DEMON:
            reg->render[id] = (Render){'D', {255,0,0,255}};
            reg->mask[id] |= COMP_AI | COMP_HEALTH | COMP_ENERGY | COMP_SENSES;
            reg->health[id] = (Health){25,25,0};
            reg->energy[id] = (Energy){0,90};
            reg->senses[id] = (Senses){12,10,0};
            reg->ai[id].behavior = ai_demon;
            break;
        case ET_IMP:
            reg->render[id] = (Render){'i', {255,100,0,255}};
            reg->mask[id] |= COMP_AI | COMP_HEALTH | COMP_ENERGY | COMP_SENSES;
            reg->health[id] = (Health){12,12,0};
            reg->energy[id] = (Energy){0,100};
            reg->senses[id] = (Senses){15,8,0};
            reg->ai[id].behavior = ai_imp;
            break;
        case ET_POTION:
            reg->render[id] = (Render){'!', {255,0,255,255}};
            reg->mask[id] |= COMP_ITEM;
            reg->ai[id].type = ET_POTION;
            break;
        case ET_KEY:
            reg->render[id] = (Render){'k', link_color(link_id)};
            reg->mask[id] |= COMP_ITEM;
            reg->ai[id].type = ET_KEY;
            reg->ai[id].timer = link_id; // link_id stored in timer for keys
            break;
        case ET_BOULDER:
            reg->render[id] = (Render){'0', {100,100,100,255}};
            reg->mask[id] |= COMP_PUSHABLE;
            break;
        default:
            break;
    }
    return id;
}

void entity_destroy(EntityRegistry* reg, int id) {
    if (id >= 0 && id < reg->count) {
        reg->active[id] = false;
    }
}
