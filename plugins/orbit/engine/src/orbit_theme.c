#pragma bank 255
#include "orbit.h"
#include "orbit_theme_data.h"

void theme_load_sprites(uint8_t theme) BANKED {
    VBK_REG = 1;
    set_sprite_data(ORBIT_PILOT_FIRST_TILE, 24, theme_pilots[theme - 1]);
    VBK_REG = 0;
    set_sprite_data(ORBIT_ROCK_TILE, 3, theme_hazards[theme - 1]);
}

void theme_load_preview(uint8_t theme, uint8_t first_tile) BANKED {
    VBK_REG = 1;
    set_bkg_data(first_tile, 48, theme_previews[theme]);
    VBK_REG = 0;
}
