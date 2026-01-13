#include "map_gen.h"
#include <stdlib.h>
#include <time.h>

static void apply_room_to_map(Map* map, Rect room) {
    for (int y = room.y; y < room.y + room.h; y++) {
        for (int x = room.x; x < room.x + room.w; x++) {
            if (x >= 0 && x < map->width && y >= 0 && y < map->height) {
                int index = y * map->width + x;
                map->tiles[index].type = TILE_FLOOR;
                map->tiles[index].blocks_move = false;
                map->tiles[index].blocks_sight = false;
            }
        }
    }
}

static void h_line(Map* map, int x1, int x2, int y) {
    int start = x1 < x2 ? x1 : x2;
    int end = x1 < x2 ? x2 : x1;
    for (int x = start; x <= end; x++) {
        if (x >= 0 && x < map->width && y >= 0 && y < map->height) {
            int index = y * map->width + x;
            map->tiles[index].type = TILE_FLOOR;
            map->tiles[index].blocks_move = false;
            map->tiles[index].blocks_sight = false;
        }
    }
}

static void v_line(Map* map, int y1, int y2, int x) {
    int start = y1 < y2 ? y1 : y2;
    int end = y1 < y2 ? y2 : y1;
    for (int y = start; y <= end; y++) {
        if (x >= 0 && x < map->width && y >= 0 && y < map->height) {
            int index = y * map->width + x;
            map->tiles[index].type = TILE_FLOOR;
            map->tiles[index].blocks_move = false;
            map->tiles[index].blocks_sight = false;
        }
    }
}

void map_generate(Map* map, EntityRegistry* registry) {
    srand(time(NULL));

    // Fill with walls
    for (int i = 0; i < map->width * map->height; i++) {
        map->tiles[i].type = TILE_WALL;
        map->tiles[i].blocks_move = true;
        map->tiles[i].blocks_sight = true;
        map->tiles[i].explored = false;
        map->tiles[i].visible = false;
    }

    Rect rooms[30];
    int num_rooms = 0;
    int max_rooms = 30;
    int min_size = 6;
    int max_size = 12;

    for (int i = 0; i < max_rooms; i++) {
        int w = min_size + rand() % (max_size - min_size + 1);
        int h = min_size + rand() % (max_size - min_size + 1);
        
        // Ensure rooms have at least a 1-tile border from the map edge
        int x = rand() % (map->width - w - 2) + 1;
        int y = rand() % (map->height - h - 2) + 1;

        Rect new_room = {x, y, w, h};
        bool intersects = false;
        for (int j = 0; j < num_rooms; j++) {
            if (new_room.x < rooms[j].x + rooms[j].w &&
                new_room.x + new_room.w > rooms[j].x &&
                new_room.y < rooms[j].y + rooms[j].h &&
                new_room.y + new_room.h > rooms[j].y) {
                intersects = true;
                break;
            }
        }

        if (!intersects) {
            apply_room_to_map(map, new_room);

            if (num_rooms > 0) {
                int prev_x = rooms[num_rooms - 1].x + rooms[num_rooms - 1].w / 2;
                int prev_y = rooms[num_rooms - 1].y + rooms[num_rooms - 1].h / 2;
                int curr_x = new_room.x + new_room.w / 2;
                int curr_y = new_room.y + new_room.h / 2;

                if (rand() % 2 == 0) {
                    h_line(map, prev_x, curr_x, prev_y);
                    v_line(map, prev_y, curr_y, curr_x);
                } else {
                    v_line(map, prev_y, curr_y, prev_x);
                    h_line(map, prev_x, curr_x, curr_y);
                }

                // Spawn monsters in rooms (except the first one)
                if (registry->count < MAX_ENTITIES) {
                    int monster_chance = rand() % 100;
                    if (monster_chance < 40) {
                        Entity* m = &registry->entities[registry->count++];
                        m->active = true;
                        m->x = new_room.x + rand() % new_room.w;
                        m->y = new_room.y + rand() % new_room.h;
                        m->energy = 0;
                        m->speed = 80;
                        m->hp = 10;
                        m->max_hp = 10;
                        m->facing = DIR_DOWN;
                        m->components = COMP_POSITION | COMP_RENDER | COMP_AI | COMP_HEALTH;

                        if (rand() % 2 == 0) {
                            m->type = ET_RAT;
                            m->glyph = 'r';
                            m->color = (SDL_Color){160, 82, 45, 255}; // Brown
                            m->vision_radius = 10; 
                            m->hearing_radius = 15;
                        } else {
                            m->type = ET_SPIDER;
                            m->glyph = 's';
                            m->color = (SDL_Color){128, 0, 128, 255}; // Purple
                            m->vision_radius = 20;
                            m->hearing_radius = 2;
                        }
                    }
                }
            }

            rooms[num_rooms++] = new_room;
        }
    }

    // Place player in the first room if it exists
    if (num_rooms > 0) {
        for (int i = 0; i < registry->count; i++) {
            if (registry->entities[i].active && (registry->entities[i].components & COMP_PLAYER)) {
                registry->entities[i].x = rooms[0].x + rooms[0].w / 2;
                registry->entities[i].y = rooms[0].y + rooms[0].h / 2;
                break;
            }
        }
    }
}
