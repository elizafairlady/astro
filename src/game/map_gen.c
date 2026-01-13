#include "map_gen.h"
#include "game.h"
#include <stdlib.h>
#include <time.h>
#include <string.h>

typedef struct { Rect rect; int connections; bool on_critical_path; int parent_index; } RoomMeta;

static void apply_room_to_map(Map* map, Rect room) {
    for (int y = room.y; y < room.y + room.h; y++) {
        for (int x = room.x; x < room.x + room.w; x++) {
            if (x >= 0 && x < map->width && y >= 0 && y < map->height) {
                int idx = y * map->width + x;
                map->tiles[idx].type = TILE_FLOOR; map->tiles[idx].blocks_move = false; map->tiles[idx].blocks_sight = false; map->tiles[idx].link_id = 0;
            }
        }
    }
}

static void h_line(Map* map, int x1, int x2, int y) {
    int s = x1 < x2 ? x1 : x2, e = x1 < x2 ? x2 : x1;
    for (int x = s; x <= e; x++) {
        int idx = y * map->width + x;
        map->tiles[idx].type = TILE_FLOOR; map->tiles[idx].blocks_move = false; map->tiles[idx].blocks_sight = false;
    }
}

static void v_line(Map* map, int y1, int y2, int x) {
    int s = y1 < y2 ? y1 : y2, e = y1 < y2 ? y2 : y1;
    for (int y = s; y <= e; y++) {
        int idx = y * map->width + x;
        map->tiles[idx].type = TILE_FLOOR; map->tiles[idx].blocks_move = false; map->tiles[idx].blocks_sight = false;
    }
}

static void cellular_automata_pass(Map* map) {
    Tile* next = malloc(sizeof(Tile) * map->width * map->height);
    memcpy(next, map->tiles, sizeof(Tile) * map->width * map->height);
    for (int y = 1; y < map->height - 1; y++) {
        for (int x = 1; x < map->width - 1; x++) {
            int count = 0;
            for (int iy = -1; iy <= 1; iy++) for (int ix = -1; ix <= 1; ix++) if ((ix || iy) && map->tiles[(y+iy)*map->width+(x+ix)].type == TILE_WALL) count++;
            int idx = y * map->width + x;
            if (count > 4) { next[idx].type = TILE_WALL; next[idx].blocks_move = true; next[idx].blocks_sight = true; }
            else { next[idx].type = TILE_FLOOR; next[idx].blocks_move = false; next[idx].blocks_sight = false; }
        }
    }
    memcpy(map->tiles, next, sizeof(Tile) * map->width * map->height); free(next);
}

static void spawn_entity(EntityRegistry* reg, int x, int y, EntityType type, int link_id) {
    if (reg->count >= MAX_ENTITIES) return;
    int id = reg->count++; reg->active[id] = true; reg->pos[id] = (Position){x, y, DIR_DOWN};
    reg->render[id].glyph = ' '; reg->mask[id] = COMP_POSITION | COMP_RENDER;
    switch(type) {
        case ET_RAT: reg->render[id] = (Render){'r', {160,82,45,255}}; reg->mask[id] |= COMP_AI | COMP_HEALTH | COMP_ENERGY | COMP_SENSES; reg->health[id] = (Health){10,10,0}; reg->energy[id] = (Energy){0,80}; reg->senses[id] = (Senses){10,15,0}; reg->ai[id].type = ET_RAT; break;
        case ET_POTION: reg->render[id] = (Render){'!', {255,0,255,255}}; reg->mask[id] |= COMP_ITEM; reg->ai[id].type = ET_POTION; break;
        case ET_KEY: 
            reg->render[id] = (Render){'k', game_get_link_color(link_id)}; 
            reg->mask[id] |= COMP_ITEM; 
            reg->ai[id].type = ET_KEY; 
            reg->ai[id].timer = link_id; 
            break;
        case ET_BOULDER: reg->render[id] = (Render){'0', {100,100,100,255}}; reg->mask[id] |= COMP_PUSHABLE; break;
        default: break;
    }
}

static void gen_human_outpost(Map* map, EntityRegistry* reg, int depth) {
    RoomMeta rooms[30]; int num = 0, next_lid = 1;
    for (int i = 0; i < 30; i++) {
        int w = 5+rand()%6, h = 5+rand()%6, x = rand()%(map->width-w-2)+1, y = rand()%(map->height-h-2)+1;
        Rect r = {x,y,w,h}; bool hit = false;
        for (int j=0; j<num; j++) if (r.x < rooms[j].rect.x+rooms[j].rect.w && r.x+r.w > rooms[j].rect.x && r.y < rooms[j].rect.y+rooms[j].rect.h && r.y+r.h > rooms[j].rect.y) hit = true;
        if (!hit) {
            apply_room_to_map(map, r); rooms[num].rect = r; rooms[num].connections = 0; rooms[num].parent_index = -1;
            if (num > 0) { 
                int p = rand()%num; rooms[num].parent_index = p; 
                h_line(map, rooms[p].rect.x+rooms[p].rect.w/2, r.x+w/2, rooms[p].rect.y+h/2); 
                v_line(map, rooms[p].rect.y+rooms[p].rect.h/2, r.y+h/2, r.x+w/2); 
                rooms[p].connections++; rooms[num].connections++; 
            }
            else { reg->pos[0].x = x+w/2; reg->pos[0].y = y+h/2; }
            num++;
        }
    }
    
    for (int i = 0; i < num; i++) rooms[i].on_critical_path = false;
    int trace = num - 1;
    while (trace != -1) {
        rooms[trace].on_critical_path = true;
        trace = rooms[trace].parent_index;
    }

    map->tiles[(rooms[num-1].rect.y+rooms[num-1].rect.h/2)*map->width + rooms[num-1].rect.x+rooms[num-1].rect.w/2].type = TILE_STAIRS_DOWN;

    for (int i=1; i<num; i++) {
        // Gated Rooms (Keys/Doors)
        if (rand()%100 < 30) {
            int lid = next_lid++;
            for (int ry=rooms[i].rect.y-1; ry<=rooms[i].rect.y+rooms[i].rect.h; ry++) {
                for (int rx=rooms[i].rect.x-1; rx<=rooms[i].rect.x+rooms[i].rect.w; rx++) {
                    if (rx>=0 && rx<map->width && ry>=0 && ry<map->height) {
                        int idx = ry*map->width+rx;
                        if (map->tiles[idx].type == TILE_FLOOR && (rx<rooms[i].rect.x || rx>=rooms[i].rect.x+rooms[i].rect.w || ry<rooms[i].rect.y || ry>=rooms[i].rect.y+rooms[i].rect.h)) {
                            map->tiles[idx].type = TILE_BLOCKER; map->tiles[idx].blocks_move = true; map->tiles[idx].blocks_sight = true; map->tiles[idx].link_id = lid;
                        }
                    }
                }
            }
            
            int valid_side_rooms[30];
            int valid_count = 0;
            for (int j = 1; j < num; j++) {
                if (!rooms[j].on_critical_path) {
                    valid_side_rooms[valid_count++] = j;
                }
            }

            int key_room = -1;
            if (valid_count > 0) {
                key_room = valid_side_rooms[rand() % valid_count];
            } else {
                key_room = (rooms[i].parent_index == 0) ? i : rooms[i].parent_index;
            }

            int kx = rooms[key_room].rect.x + 1 + (rand() % (rooms[key_room].rect.w - 2));
            int ky = rooms[key_room].rect.y + 1 + (rand() % (rooms[key_room].rect.h - 2));
            spawn_entity(reg, kx, ky, ET_KEY, lid);
        }

        // Pressure Plates and Switches
        if (rand()%100 < 15) {
            int lid = next_lid++;
            int entrance_x = rooms[i].rect.x - 1;
            int entrance_y = rooms[i].rect.y + rooms[i].rect.h/2;
            if (entrance_x >= 0 && entrance_x < map->width && entrance_y >= 0 && entrance_y < map->height) {
                int idx = entrance_y * map->width + entrance_x;
                map->tiles[idx].type = TILE_BLOCKER; map->tiles[idx].blocks_move = true; map->tiles[idx].link_id = lid;
                
                if (rand()%2 == 0) {
                    int px = rooms[i].rect.x + 1; int py = rooms[i].rect.y + 1;
                    map->tiles[py * map->width + px].type = TILE_PRESSURE_PLATE; map->tiles[py * map->width + px].link_id = lid;
                } else {
                    int tx = rooms[i].rect.x - 2; int ty = rooms[i].rect.y + rooms[i].rect.h/2;
                    if (tx >= 0) { map->tiles[ty * map->width + tx].type = TILE_TRIGGER; map->tiles[ty * map->width + tx].link_id = lid; }
                }
            }
        }

        // Boulders
        if (rand()%100 < 20) {
            spawn_entity(reg, rooms[i].rect.x + 2, rooms[i].rect.y + 2, ET_BOULDER, 0);
        }

        spawn_entity(reg, rooms[i].rect.x+1, rooms[i].rect.y+1, ET_RAT, 0);
    }
}

void map_generate(Map* map, EntityRegistry* reg, int depth) {
    for (int i=0; i<map->width*map->height; i++) { map->tiles[i].type = TILE_WALL; map->tiles[i].blocks_move = true; map->tiles[i].blocks_sight = true; map->tiles[i].explored = false; map->tiles[i].visible = false; map->tiles[i].link_id = 0; }
    if (depth <= 2) gen_human_outpost(map, reg, depth);
    else {
        for (int i=0; i<map->width*map->height; i++) if (rand()%100 < 55) map->tiles[i].type = TILE_WALL; else { map->tiles[i].type = TILE_FLOOR; map->tiles[i].blocks_move = false; map->tiles[i].blocks_sight = false; }
        for (int i=0; i<5; i++) cellular_automata_pass(map);
        for (int i=0; i<map->width*map->height; i++) if (map->tiles[i].type == TILE_FLOOR) { reg->pos[0].x = i%map->width; reg->pos[0].y = i/map->width; break; }
    }
    int p_idx = reg->pos[0].y * map->width + reg->pos[0].x;
    map->tiles[p_idx].type = TILE_STAIRS_UP; map->tiles[p_idx].blocks_move = false;
}
