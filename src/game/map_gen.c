#include "map_gen.h"
#include <stdlib.h>
#include <time.h>
#include <string.h>

typedef struct {
    Rect rect;
    int connections;
    bool on_critical_path;
    int parent_index;
} RoomMeta;

static void apply_room_to_map(Map* map, Rect room) {
    for (int y = room.y; y < room.y + room.h; y++) {
        for (int x = room.x; x < room.x + room.w; x++) {
            if (x >= 0 && x < map->width && y >= 0 && y < map->height) {
                int index = y * map->width + x;
                map->tiles[index].type = TILE_FLOOR;
                map->tiles[index].blocks_move = false;
                map->tiles[index].blocks_sight = false;
                map->tiles[index].link_id = 0;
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
            map->tiles[index].link_id = 0;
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
            map->tiles[index].link_id = 0;
        }
    }
}

static int count_wall_neighbors(Map* map, int x, int y) {
    int count = 0;
    for (int iy = -1; iy <= 1; iy++) {
        for (int ix = -1; ix <= 1; ix++) {
            if (ix == 0 && iy == 0) continue;
            int nx = x + ix;
            int ny = y + iy;
            if (nx < 0 || nx >= map->width || ny < 0 || ny >= map->height) {
                count++;
            } else if (map->tiles[ny * map->width + nx].type == TILE_WALL) {
                count++;
            }
        }
    }
    return count;
}

static void cellular_automata_pass(Map* map) {
    Tile* next_tiles = malloc(sizeof(Tile) * map->width * map->height);
    memcpy(next_tiles, map->tiles, sizeof(Tile) * map->width * map->height);

    for (int y = 1; y < map->height - 1; y++) {
        for (int x = 1; x < map->width - 1; x++) {
            int neighbors = count_wall_neighbors(map, x, y);
            int idx = y * map->width + x;
            if (neighbors > 4) {
                next_tiles[idx].type = TILE_WALL;
                next_tiles[idx].blocks_move = true;
                next_tiles[idx].blocks_sight = true;
            } else {
                next_tiles[idx].type = TILE_FLOOR;
                next_tiles[idx].blocks_move = false;
                next_tiles[idx].blocks_sight = false;
            }
        }
    }
    memcpy(map->tiles, next_tiles, sizeof(Tile) * map->width * map->height);
    free(next_tiles);
}

static void spawn_monsters(Map* map, EntityRegistry* registry, int x, int y, int depth) {
    if (registry->count >= MAX_ENTITIES) return;
    
    Entity* m = &registry->entities[registry->count++];
    m->active = true;
    m->x = x;
    m->y = y;
    m->energy = 0;
    m->speed = 80 + (depth * 2);
    m->hp = 10 + depth;
    m->max_hp = 10 + depth;
    m->facing = DIR_DOWN;
    m->timer = 0;
    m->ai_state = STATE_IDLE;

    int roll = rand() % 100;
    if (depth >= 3 && roll < 20) {
        m->type = ET_DEMON;
        m->glyph = 'D';
        m->color = (SDL_Color){255, 0, 0, 255};
        m->speed = 140;
        m->vision_radius = 12;
        m->components = COMP_POSITION | COMP_RENDER | COMP_AI | COMP_HEALTH;
    } else if (depth >= 3 && roll < 40) {
        m->type = ET_IMP;
        m->glyph = 'i';
        m->color = (SDL_Color){255, 150, 0, 255};
        m->speed = 90;
        m->vision_radius = 15;
        m->components = COMP_POSITION | COMP_RENDER | COMP_AI | COMP_HEALTH;
    } else if (roll < 70) {
        m->type = ET_RAT;
        m->glyph = 'r';
        m->color = (SDL_Color){160, 82, 45, 255};
        m->vision_radius = 10; 
        m->hearing_radius = 15;
        m->components = COMP_POSITION | COMP_RENDER | COMP_AI | COMP_HEALTH;
    } else {
        m->type = ET_SPIDER;
        m->glyph = 's';
        m->color = (SDL_Color){128, 0, 128, 255};
        m->vision_radius = 20;
        m->hearing_radius = 2;
        m->components = COMP_POSITION | COMP_RENDER | COMP_AI | COMP_HEALTH;
    }
}

static SDL_Color get_link_color(int link_id) {
    switch (link_id) {
        case 1: return (SDL_Color){255, 50, 50, 255};   // Red
        case 2: return (SDL_Color){50, 100, 255, 255};  // Blue
        case 3: return (SDL_Color){50, 255, 50, 255};   // Green
        case 4: return (SDL_Color){255, 255, 50, 255};  // Yellow
        case 5: return (SDL_Color){255, 50, 255, 255};  // Magenta
        case 6: return (SDL_Color){50, 255, 255, 255};  // Cyan
        default: return (SDL_Color){200, 200, 200, 255};
    }
}

static void spawn_item(EntityRegistry* registry, int x, int y, EntityType type, int link_id) {
    if (registry->count >= MAX_ENTITIES) return;
    Entity* item = &registry->entities[registry->count++];
    item->active = true;
    item->type = type;
    item->x = x; item->y = y;
    item->timer = link_id; // Use timer to store link_id for keys
    
    if (type == ET_POTION) {
        item->components = COMP_POSITION | COMP_RENDER | COMP_ITEM;
        item->glyph = '!';
        item->color = (SDL_Color){255, 0, 255, 255};
    } else if (type == ET_KEY) {
        item->components = COMP_POSITION | COMP_RENDER | COMP_ITEM;
        item->glyph = 'k';
        item->color = get_link_color(link_id);
    } else if (type == ET_BOULDER) {
        item->components = COMP_POSITION | COMP_RENDER | COMP_PUSHABLE;
        item->glyph = '0';
        item->color = (SDL_Color){100, 100, 100, 255};
    }
}

static void gen_human_outpost(Map* map, EntityRegistry* registry, int depth) {
    RoomMeta rooms[30];
    int num_rooms = 0;
    int next_link_id = 1;

    for (int i = 0; i < 30; i++) {
        int w = 5 + rand() % 6;
        int h = 5 + rand() % 6;
        int x = rand() % (map->width - w - 2) + 1;
        int y = rand() % (map->height - h - 2) + 1;

        Rect new_rect = {x, y, w, h};
        bool intersects = false;
        for (int j = 0; j < num_rooms; j++) {
            if (new_rect.x < rooms[j].rect.x + rooms[j].rect.w &&
                new_rect.x + new_rect.w > rooms[j].rect.x &&
                new_rect.y < rooms[j].rect.y + rooms[j].rect.h &&
                new_rect.y + new_rect.h > rooms[j].rect.y) {
                intersects = true;
                break;
            }
        }

        if (!intersects) {
            apply_room_to_map(map, new_rect);
            rooms[num_rooms].rect = new_rect;
            rooms[num_rooms].connections = 0;
            rooms[num_rooms].on_critical_path = false;
            rooms[num_rooms].parent_index = -1;

            if (num_rooms > 0) {
                int prev = rand() % num_rooms;
                rooms[num_rooms].parent_index = prev;
                int x1 = rooms[prev].rect.x + rooms[prev].rect.w / 2;
                int y1 = rooms[prev].rect.y + rooms[prev].rect.h / 2;
                int x2 = rooms[num_rooms].rect.x + rooms[num_rooms].rect.w / 2;
                int y2 = rooms[num_rooms].rect.y + rooms[num_rooms].rect.h / 2;

                if (rand() % 2 == 0) {
                    h_line(map, x1, x2, y1);
                    v_line(map, y1, y2, x2);
                } else {
                    v_line(map, y1, y2, x1);
                    h_line(map, x1, x2, y2);
                }
                rooms[prev].connections++;
                rooms[num_rooms].connections++;
            } else {
                for (int p = 0; p < registry->count; p++) {
                    if (registry->entities[p].active && (registry->entities[p].components & COMP_PLAYER)) {
                        registry->entities[p].x = x + w / 2;
                        registry->entities[p].y = y + h / 2;
                    }
                }
            }
            num_rooms++;
        }
    }

    int end_room_idx = num_rooms - 1;
    int curr = end_room_idx;
    while (curr != -1) {
        rooms[curr].on_critical_path = true;
        curr = rooms[curr].parent_index;
    }

    int side_rooms[30];
    int side_room_count = 0;
    for (int i = 1; i < num_rooms - 1; i++) {
        if (!rooms[i].on_critical_path) {
            side_rooms[side_room_count++] = i;
        }
    }
    for (int i = 0; i < side_room_count; i++) {
        int target = rand() % side_room_count;
        int temp = side_rooms[i];
        side_rooms[i] = side_rooms[target];
        side_rooms[target] = temp;
    }

    int sx = rooms[end_room_idx].rect.x + rooms[end_room_idx].rect.w / 2;
    int sy = rooms[end_room_idx].rect.y + rooms[end_room_idx].rect.h / 2;
    map->tiles[sy * map->width + sx].type = TILE_STAIRS_DOWN;
    map->tiles[sy * map->width + sx].blocks_move = false;

    int current_side_room_ptr = 0;

    for (int i = 1; i < num_rooms; i++) {
        if (rooms[i].on_critical_path && rand() % 100 < 50 && next_link_id <= 6 && current_side_room_ptr < side_room_count) {
            int lid = next_link_id++;
            bool placed_blocker = false;

            for (int ry = rooms[i].rect.y - 1; ry <= rooms[i].rect.y + rooms[i].rect.h; ry++) {
                for (int rx = rooms[i].rect.x - 1; rx <= rooms[i].rect.x + rooms[i].rect.w; rx++) {
                    if (rx < 0 || rx >= map->width || ry < 0 || ry >= map->height) continue;
                    bool is_inside = (rx >= rooms[i].rect.x && rx < rooms[i].rect.x + rooms[i].rect.w &&
                                      ry >= rooms[i].rect.y && ry < rooms[i].rect.y + rooms[i].rect.h);
                    if (!is_inside && map->tiles[ry * map->width + rx].type == TILE_FLOOR) {
                        map->tiles[ry * map->width + rx].type = TILE_BLOCKER;
                        map->tiles[ry * map->width + rx].blocks_move = true;
                        map->tiles[ry * map->width + rx].blocks_sight = true;
                        map->tiles[ry * map->width + rx].link_id = lid;
                        placed_blocker = true;
                    }
                }
            }

            if (placed_blocker) {
                int r_idx = side_rooms[current_side_room_ptr++];
                int tx = rooms[r_idx].rect.x + 1 + rand() % (rooms[r_idx].rect.w - 2);
                int ty = rooms[r_idx].rect.y + 1 + rand() % (rooms[r_idx].rect.h - 2);
                
                if (rand() % 2 == 0) {
                    spawn_item(registry, tx, ty, ET_KEY, lid);
                } else {
                    map->tiles[ty * map->width + tx].type = TILE_PRESSURE_PLATE;
                    map->tiles[ty * map->width + tx].link_id = lid;
                    
                    int b_room_idx = (current_side_room_ptr < side_room_count) ? side_rooms[current_side_room_ptr++] : r_idx;
                    int bx = 0, by = 0;
                    bool found_clearance = false;
                    for (int tries = 0; tries < 20; tries++) {
                        bx = rooms[b_room_idx].rect.x + 2 + rand() % (rooms[b_room_idx].rect.w - 4);
                        by = rooms[b_room_idx].rect.y + 2 + rand() % (rooms[b_room_idx].rect.h - 4);
                        bool clear = true;
                        for (int cy = -1; cy <= 1; cy++) {
                            for (int cx = -1; cx <= 1; cx++) {
                                if (map->tiles[(by+cy)*map->width + (bx+cx)].type != TILE_FLOOR) clear = false;
                            }
                        }
                        if (clear) { found_clearance = true; break; }
                    }
                    if (found_clearance) spawn_item(registry, bx, by, ET_BOULDER, 0);
                }
            }
        }
        
        spawn_monsters(map, registry, rooms[i].rect.x + 1, rooms[i].rect.y + 1, depth);
        if (rand() % 100 < 15) {
            spawn_item(registry, rooms[i].rect.x + 2, rooms[i].rect.y + 2, ET_POTION, 0);
        }
    }
}

static void gen_asteroid_caves(Map* map, EntityRegistry* registry, int depth) {
    for (int i = 0; i < map->width * map->height; i++) {
        if (rand() % 100 < 55) {
            map->tiles[i].type = TILE_WALL;
            map->tiles[i].blocks_move = true;
            map->tiles[i].blocks_sight = true;
        } else {
            map->tiles[i].type = TILE_FLOOR;
            map->tiles[i].blocks_move = false;
            map->tiles[i].blocks_sight = false;
        }
        map->tiles[i].link_id = 0;
    }

    for (int i = 0; i < 5; i++) cellular_automata_pass(map);

    bool player_placed = false;
    for (int y = 2; y < map->height - 2 && !player_placed; y++) {
        for (int x = 2; x < map->width - 2; x++) {
            if (map->tiles[y * map->width + x].type == TILE_FLOOR) {
                for (int p = 0; p < registry->count; p++) {
                    if (registry->entities[p].active && (registry->entities[p].components & COMP_PLAYER)) {
                        registry->entities[p].x = x;
                        registry->entities[p].y = y;
                        player_placed = true;
                        break;
                    }
                }
                break;
            }
        }
    }

    bool stairs_placed = false;
    for (int y = map->height - 3; y > 2 && !stairs_placed; y--) {
        for (int x = map->width - 3; x > 2; x--) {
            if (map->tiles[y * map->width + x].type == TILE_FLOOR) {
                map->tiles[y * map->width + x].type = TILE_STAIRS_DOWN;
                map->tiles[y * map->width + x].blocks_move = false;
                stairs_placed = true;
                break;
            }
        }
    }

    for (int i = 0; i < 20; i++) {
        int rx = rand() % map->width;
        int ry = rand() % map->height;
        if (map->tiles[ry * map->width + rx].type == TILE_FLOOR) {
            spawn_monsters(map, registry, rx, ry, depth);
            if (rand() % 100 < 10) spawn_item(registry, rx, ry, ET_POTION, 0);
        }
    }
}

static void carve_thick_line(Map* map, int x1, int y1, int x2, int y2) {
    int x_start = x1 < x2 ? x1 : x2;
    int x_end = x1 < x2 ? x2 : x1;
    int y_start = y1 < y2 ? y1 : y2;
    int y_end = y1 < y2 ? y2 : y1;

    for (int y = y_start; y <= y_end; y++) {
        for (int x = x_start; x <= x_end; x++) {
            for (int iy = 0; iy < 2; iy++) {
                for (int ix = 0; ix < 2; ix++) {
                    int nx = x + ix;
                    int ny = y + iy;
                    if (nx >= 1 && nx < map->width - 1 && ny >= 1 && ny < map->height - 1) {
                        int idx = ny * map->width + nx;
                        map->tiles[idx].type = TILE_FLOOR;
                        map->tiles[idx].blocks_move = false;
                        map->tiles[idx].blocks_sight = false;
                        map->tiles[idx].link_id = 0;
                    }
                }
            }
        }
    }
}

static void gen_maze_outpost(Map* map, EntityRegistry* registry, int depth) {
    int grid_size = 10;
    int grid_w = map->width / grid_size;
    int grid_h = map->height / grid_size;
    
    Rect rooms[100];
    int num_rooms = 0;
    int next_link_id = 1;

    for (int gy = 0; gy < grid_h; gy++) {
        for (int gx = 0; gx < grid_w; gx++) {
            if (rand() % 100 < 60) {
                int w = 5 + rand() % 4;
                int h = 5 + rand() % 4;
                int x = gx * grid_size + 1 + rand() % (grid_size - w - 1);
                int y = gy * grid_size + 1 + rand() % (grid_size - h - 1);
                
                Rect r = {x, y, w, h};
                apply_room_to_map(map, r);
                rooms[num_rooms++] = r;

                if (num_rooms == 1) {
                    for (int p = 0; p < registry->count; p++) {
                        if (registry->entities[p].active && (registry->entities[p].components & COMP_PLAYER)) {
                            registry->entities[p].x = x + w / 2;
                            registry->entities[p].y = y + h / 2;
                        }
                    }
                } else if (rand() % 100 < 30) {
                    spawn_monsters(map, registry, x + w / 2, y + h / 2, depth);
                    if (rand() % 100 < 20) spawn_item(registry, x + w / 2, y + h / 2, ET_POTION, 0);
                }
            }
        }
    }

    // Recursive Backtracking to connect the grid cells
    bool* visited = calloc(num_rooms, sizeof(bool));
    int* stack = malloc(num_rooms * sizeof(int));
    int top = 0;

    if (num_rooms > 0) {
        stack[top++] = 0;
        visited[0] = true;

        while (top > 0) {
            int curr = stack[top - 1];
            int neighbors[100];
            int n_count = 0;

            for (int i = 0; i < num_rooms; i++) {
                if (visited[i]) continue;
                int dx = abs(rooms[i].x / grid_size - rooms[curr].x / grid_size);
                int dy = abs(rooms[i].y / grid_size - rooms[curr].y / grid_size);
                if ((dx == 1 && dy == 0) || (dx == 0 && dy == 1)) {
                    neighbors[n_count++] = i;
                }
            }

            if (n_count > 0) {
                int next = neighbors[rand() % n_count];
                carve_thick_line(map, rooms[curr].x + 2, rooms[curr].y + 2, rooms[next].x + 2, rooms[next].y + 2);
                visited[next] = true;
                stack[top++] = next;
            } else {
                top--;
            }
        }
    }

    int sx = rooms[num_rooms-1].x + rooms[num_rooms-1].w / 2;
    int sy = rooms[num_rooms-1].y + rooms[num_rooms-1].h / 2;
    map->tiles[sy * map->width + sx].type = TILE_STAIRS_DOWN;
    map->tiles[sy * map->width + sx].blocks_move = false;

    free(visited);
    free(stack);
}

void map_generate(Map* map, EntityRegistry* registry, int depth) {
    srand(time(NULL) + depth);

    for (int i = 0; i < map->width * map->height; i++) {
        map->tiles[i].type = TILE_WALL;
        map->tiles[i].blocks_move = true;
        map->tiles[i].blocks_sight = true;
        map->tiles[i].explored = false;
        map->tiles[i].visible = false;
        map->tiles[i].link_id = 0;
        map->tiles[i].timer = 0;
    }

    if (depth <= 2) {
        gen_human_outpost(map, registry, depth);
    } else if (depth <= 5) {
        gen_asteroid_caves(map, registry, depth);
        for (int i = 0; i < 3; i++) {
            int w = 6, h = 6;
            int x = 5 + rand() % (map->width - 15);
            int y = 5 + rand() % (map->height - 15);
            apply_room_to_map(map, (Rect){x, y, w, h});
            int conn_x = x + w/2;
            int conn_y = y + h/2;
            map->tiles[conn_y * map->width + conn_x].type = TILE_FLOOR;
            map->tiles[conn_y * map->width + conn_x].blocks_move = false;
        }
    } else {
        gen_maze_outpost(map, registry, depth);
    }

    for (int i = 0; i < registry->count; i++) {
        if (registry->entities[i].active && (registry->entities[i].components & COMP_PLAYER)) {
            int idx = registry->entities[i].y * map->width + registry->entities[i].x;
            map->tiles[idx].type = TILE_STAIRS_UP;
            map->tiles[idx].blocks_move = false;
            map->tiles[idx].blocks_sight = false;
            break;
        }
    }
}
