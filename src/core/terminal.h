#ifndef TERMINAL_H
#define TERMINAL_H

#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t glyph;
    SDL_Color fg;
    SDL_Color bg;
} RenderCell;

typedef struct {
    SDL_Window* window;
    SDL_Renderer* renderer;
    SDL_Texture* tileset;
    
    int tile_width;
    int tile_height;
    int width_in_tiles;
    int height_in_tiles;

    RenderCell* grid;
} Terminal;

bool terminal_init(Terminal* term, const char* title, int screen_w, int screen_h, const char* tileset_path, int tile_w, int tile_h);
void terminal_close(Terminal* term);

void terminal_clear(Terminal* term);
void terminal_put(Terminal* term, int x, int y, uint16_t glyph, SDL_Color fg, SDL_Color bg);
void terminal_render(Terminal* term);

#endif
