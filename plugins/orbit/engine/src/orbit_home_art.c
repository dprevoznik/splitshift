#pragma bank 255
#include <gb/cgb.h>
#include "orbit.h"
#include "orbit_marquee.h"

void home_art_load(void) BANKED {
    set_bkg_palette(4, 1, marquee_palette);
    VBK_REG = 1;
    set_bkg_data(MARQUEE_FIRST_TILE, MARQUEE_TILE_COUNT, marquee_tiles);
    VBK_REG = 0;
}

void home_art_rows(uint8_t choice, uint8_t row, uint8_t count) BANKED {
    set_bkg_tiles(0, row, 20, count, &marquee_maps[choice][(uint16_t)row * 20u]);
}
