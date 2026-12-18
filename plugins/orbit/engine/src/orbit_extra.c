#pragma bank 255
#include <string.h>
#include "orbit.h"
#include "orbit_extra_data.h"

/* The high map bit selects the accent palette for the entire 8x8 tile. */
uint8_t extra_arena_tile(uint8_t theme, uint8_t x, uint8_t y, uint8_t *tile) BANKED {
    const uint8_t *entry = &theme_backdrop_maps[theme - ORBIT_JURASSIC][((y * ORBIT_ARENA_COLUMNS + x) << 1)];
    uint16_t index = entry[0] | ((uint16_t)(entry[1] & 0x7fu) << 8);
    memcpy(tile, theme_backdrop_tiles[index], 16);
    return entry[1] >> 7;
}
