#include "fov_system.h"

static void compute_fov_recursive(Map* map, int pc_x, int pc_y, int dist, int max_dist, float start_slope, float end_slope, int octant) {
    if (start_slope < end_slope || dist > max_dist) return;
    bool was_opaque = false;
    float new_start = start_slope;
    for (int i = dist; i >= 0; i--) {
        int dx = 0, dy = 0;
        switch(octant) {
            case 0: dx = dist; dy = -i; break; case 1: dx = i; dy = -dist; break;
            case 2: dx = -i; dy = -dist; break; case 3: dx = -dist; dy = -i; break;
            case 4: dx = -dist; dy = i; break; case 5: dx = -i; dy = dist; break;
            case 6: dx = i; dy = dist; break; case 7: dx = dist; dy = i; break;
        }
        int mx = pc_x + dx, my = pc_y + dy;
        if (mx < 0 || mx >= map->width || my < 0 || my >= map->height) continue;
        float l_slope = (float)(i + 0.5f) / (float)(dist - 0.5f), r_slope = (float)(i - 0.5f) / (float)(dist + 0.5f);
        if (start_slope < r_slope) continue;
        if (end_slope > l_slope) break;
        if (dist*dist + i*i <= max_dist*max_dist) {
            map->tiles[my * map->width + mx].visible = map->tiles[my * map->width + mx].explored = true;
        }
        if (was_opaque) {
            if (map->tiles[my * map->width + mx].blocks_sight) new_start = r_slope;
            else { was_opaque = false; start_slope = new_start; }
        } else if (map->tiles[my * map->width + mx].blocks_sight && dist < max_dist) {
            compute_fov_recursive(map, pc_x, pc_y, dist + 1, max_dist, start_slope, l_slope, octant);
            was_opaque = true; new_start = r_slope;
        }
    }
    if (!was_opaque && dist < max_dist) compute_fov_recursive(map, pc_x, pc_y, dist + 1, max_dist, start_slope, end_slope, octant);
}

void system_compute_fov(GameState* state) {
    int p_id = 0;
    for (int i = 0; i < state->map.width * state->map.height; i++) state->map.tiles[i].visible = false;
    state->map.tiles[state->registry.pos[p_id].y * state->map.width + state->registry.pos[p_id].x].visible = true;
    state->map.tiles[state->registry.pos[p_id].y * state->map.width + state->registry.pos[p_id].x].explored = true;
    for (int o = 0; o < 8; o++) compute_fov_recursive(&state->map, state->registry.pos[p_id].x, state->registry.pos[p_id].y, 1, state->registry.senses[p_id].vision, 1.0f, 0.0f, o);
}
