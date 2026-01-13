#include "terminal.h"
#include <SDL2/SDL_image.h>
#include <stdio.h>
#include <stdlib.h>

bool terminal_init(Terminal* term, const char* title, int screen_w, int screen_h, const char* tileset_path, int tile_w, int tile_h) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return false;
    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) return false;

    term->window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, screen_w, screen_h, SDL_WINDOW_SHOWN);
    if (!term->window) return false;

    term->renderer = SDL_CreateRenderer(term->window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!term->renderer) return false;

    // Enable alpha blending for the renderer
    SDL_SetRenderDrawBlendMode(term->renderer, SDL_BLENDMODE_BLEND);

    SDL_Surface* surface = IMG_Load(tileset_path);
    if (!surface) {
        fprintf(stderr, "Terminal Error: Could not load tileset %s\n", tileset_path);
        return false;
    }
    
    // Set magenta (255, 0, 255) as the transparency color key
    SDL_SetColorKey(surface, SDL_TRUE, SDL_MapRGB(surface->format, 255, 0, 255));
    
    term->tileset = SDL_CreateTextureFromSurface(term->renderer, surface);
    SDL_FreeSurface(surface);

    term->tile_width = tile_w;
    term->tile_height = tile_h;
    term->width_in_tiles = screen_w / tile_w;
    term->height_in_tiles = screen_h / tile_h;

    term->grid = malloc(sizeof(RenderCell) * term->width_in_tiles * term->height_in_tiles);
    
    terminal_clear(term);

    return true;
}

void terminal_clear(Terminal* term) {
    SDL_Color black = {0, 0, 0, 255};
    for (int i = 0; i < term->width_in_tiles * term->height_in_tiles; i++) {
        term->grid[i].glyph = ' ';
        term->grid[i].fg = black;
        term->grid[i].bg = black;
    }
}

void terminal_put(Terminal* term, int x, int y, uint16_t glyph, SDL_Color fg, SDL_Color bg) {
    if (x < 0 || x >= term->width_in_tiles || y < 0 || y >= term->height_in_tiles) return;
    int index = y * term->width_in_tiles + x;
    term->grid[index].glyph = glyph;
    term->grid[index].fg = fg;
    term->grid[index].bg = bg;
}

void terminal_render(Terminal* term) {
    SDL_SetRenderDrawColor(term->renderer, 0, 0, 0, 255);
    SDL_RenderClear(term->renderer);

    for (int y = 0; y < term->height_in_tiles; y++) {
        for (int x = 0; x < term->width_in_tiles; x++) {
            RenderCell cell = term->grid[y * term->width_in_tiles + x];
            
            SDL_Rect src = {
                (cell.glyph % 16) * term->tile_width,
                (cell.glyph / 16) * term->tile_height,
                term->tile_width,
                term->tile_height
            };
            SDL_Rect dst = {
                x * term->tile_width,
                y * term->tile_height,
                term->tile_width,
                term->tile_height
            };

            // Draw Background
            SDL_SetRenderDrawColor(term->renderer, cell.bg.r, cell.bg.g, cell.bg.b, cell.bg.a);
            SDL_RenderFillRect(term->renderer, &dst);

            // Draw Glyph
            SDL_SetTextureColorMod(term->tileset, cell.fg.r, cell.fg.g, cell.fg.b);
            SDL_RenderCopy(term->renderer, term->tileset, &src, &dst);
        }
    }

    SDL_RenderPresent(term->renderer);
}

void terminal_close(Terminal* term) {
    free(term->grid);
    SDL_DestroyTexture(term->tileset);
    SDL_DestroyRenderer(term->renderer);
    SDL_DestroyWindow(term->window);
    IMG_Quit();
    SDL_Quit();
}
