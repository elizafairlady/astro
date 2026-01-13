#include "world.h"

#define NUM_COLORS 16

static const char* color_names[NUM_COLORS] = {
    "Red", "Blue", "Green", "Yellow", "Magenta", "Cyan",
    "Orange", "Purple", "Pink", "Lime", "Lavender", "Gold",
    "Seafoam", "Brick", "Violet", "Forest"
};

static SDL_Color color_values[NUM_COLORS] = {
    {255, 50, 50, 255},    // 1: Red
    {50, 100, 255, 255},   // 2: Blue
    {50, 255, 50, 255},    // 3: Green
    {255, 255, 50, 255},   // 4: Yellow
    {255, 50, 255, 255},   // 5: Magenta
    {50, 255, 255, 255},   // 6: Cyan
    {255, 128, 0, 255},    // 7: Orange
    {128, 0, 255, 255},    // 8: Purple
    {255, 128, 128, 255},  // 9: Pink
    {128, 255, 128, 255},  // 10: Lime
    {128, 128, 255, 255},  // 11: Lavender
    {255, 200, 100, 255},  // 12: Gold
    {100, 200, 150, 255},  // 13: Seafoam
    {200, 100, 100, 255},  // 14: Brick
    {150, 100, 200, 255},  // 15: Violet
    {100, 150, 100, 255},  // 16: Forest
};

const char* link_color_name(int link_id) {
    if (link_id >= 1 && link_id <= NUM_COLORS) return color_names[link_id - 1];
    return "Gray";
}

SDL_Color link_color(int link_id) {
    if (link_id >= 1 && link_id <= NUM_COLORS) return color_values[link_id - 1];
    return (SDL_Color){200, 200, 200, 255};
}
