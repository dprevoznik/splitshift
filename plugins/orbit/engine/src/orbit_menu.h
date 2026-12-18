#ifndef ORBIT_MENU_H
#define ORBIT_MENU_H
#include "orbit.h"
#include <string.h>

#define FONT_A 1
#define FONT_DIGIT 27
#define PAUSE_RAIL_TILE 44
#define PAUSE_SIDE_TILE 45
#define PAUSE_CORNER_TILE 46
#define PAUSE_CURSOR_TILE 47
#define PAUSE_PANEL_X 3
#define PAUSE_PANEL_Y 4
#define PAUSE_PANEL_COLUMNS 14
#define PAUSE_PANEL_ROWS 11
#define PAUSE_PALETTE 7

void draw_results(uint8_t state) BANKED;
void draw_level_selection(void) BANKED;
void reset_level_selection(void) BANKED;

/* Each bank reads its local strings and stages one row at a time. */
#define map_tiles orbit_scratch.row.tiles
#define map_palette orbit_scratch.row.palettes
static void write_text(uint8_t x, uint8_t y, const char *message, uint8_t palette) {
    uint8_t n = 0;
    char character;
    while ((character = *message++)) {
        uint8_t tile = 0;
        if (character >= 'A' && character <= 'Z') tile = FONT_A + character - 'A';
        if (character >= '0' && character <= '9') tile = FONT_DIGIT + character - '0';
        if (character == '%') tile = 48;
        if (character == '*') tile = 49;
        if (character == '.') tile = 50;
        if (character == ':') tile = 51;
        if (character == '-') tile = 52;
        if (character == '>') tile = PAUSE_CURSOR_TILE;
        map_tiles[n] = tile;
        map_palette[n++] = palette;
    }
    set_bkg_tiles(x, y, n, 1, map_tiles);
    set_bkg_attributes(x, y, n, 1, map_palette);
}

static void center_text(uint8_t y, const char *message, uint8_t palette) {
    write_text((20 - strlen(message)) >> 1, y, message, palette);
}

#endif
