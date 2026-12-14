#pragma bank 255
#include <string.h>
#include "orbit.h"
#include "orbit_backdrop_data.h"

void theme_arena_tile(uint8_t theme, uint8_t x, uint8_t y, uint8_t *tile) BANKED {
    const uint8_t *entry = &theme_backdrop_maps[theme - 1][((y * ORBIT_ARENA_COLUMNS + x) << 1)];
    uint16_t index = entry[0] | ((uint16_t)entry[1] << 8);
    memcpy(tile, theme_backdrop_tiles[index], 16);
}
