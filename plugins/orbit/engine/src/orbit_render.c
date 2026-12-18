#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>
#include "orbit.h"
#include "orbit_pilot.h"
#include "orbit_menu.h"
#include "orbit_extra_colors.h"

#define LOCK_PIP_TILE 37
#define HORIZONTAL_ICON_TILE 38
#define VERTICAL_ICON_TILE 39
#define PILOT_COMPONENTS 4
#define PILOT_STUN_PALETTE 5
#define ROCK_TILE 41
#define ROCK_VARIANTS 3
#define ROCK_FIRST_SPRITE PILOT_COMPONENTS
#define BEAM_FIRST_SPRITE (ROCK_FIRST_SPRITE + ORBIT_MAX_ROCKS)
#define EMITTER_TILE 53
#define ROCK_ROTATION_TILE 54
#define MARQUEE_COLUMNS 20
#define MARQUEE_MENU_ROW 11
#define MARQUEE_MENU_ROWS 6
#define ARENA_FIRST_TILE 64
#define ARENA_ROWS 17
#define DIRTY_ROW_BYTES ((ORBIT_ARENA_COLUMNS + 7) / 8)
#define LINE_TILES_PER_FRAME 3
#define ARENA_TILE_BANK_ROW 9
#define ARENA_X 0
#define ARENA_Y 1
#define BACKDROP_PALETTE 4
#define WALL_PALETTE 5
#define DIVIDER_PALETTE 6
#define COCKPIT_TILE 160
#define INACTIVE_PALETTE 0
/* Arena attributes cache two bits. Code 7 uses slot 0, leaving 7 for pause. */
#define ACCENT_CODE 7
#define ARENA_ATTR(p) ((p) == ACCENT_CODE ? 0 : (p))

static const uint16_t backgrounds[] = {
    /* Black, dark rails, live magenta, solid cyan. */
    RGB(0, 0, 0), RGB(3, 13, 16), RGB(31, 3, 25), RGB(3, 31, 30),
    RGB(0, 0, 0), RGB(0, 0, 0), RGB(0, 0, 0), RGB(22, 27, 29),
    RGB(0, 0, 0), RGB(0, 0, 0), RGB(0, 0, 0), RGB(31, 7, 24),
    RGB(0, 0, 0), RGB(0, 0, 0), RGB(0, 0, 0), RGB(3, 31, 30),
    RGB(0, 0, 0), RGB(3, 9, 13), RGB(4, 29, 27), RGB(28, 31, 30),
    RGB(0, 0, 0), RGB(0, 0, 0), RGB(0, 0, 0), RGB(7, 13, 15),
    RGB(0, 0, 0), RGB(2, 4, 7), RGB(31, 3, 25), RGB(3, 31, 30),
    /* Pause panel fill, frame, bright corner accent, and text. */
    RGB(1, 3, 7), RGB(3, 17, 21), RGB(3, 31, 30), RGB(24, 28, 31)
};
static const uint16_t field_colors[][4] = {
    {RGB(0, 0, 0), RGB(9, 9, 9), RGB(22, 22, 22), RGB(31, 31, 31)},
    {RGB(1, 1, 4), RGB(6, 4, 10), RGB(31, 10, 27), RGB(5, 26, 31)},
    {RGB(3, 1, 1), RGB(9, 3, 1), RGB(31, 31, 5), RGB(31, 16, 4)},
    {RGB(2, 7, 8), RGB(4, 12, 11), RGB(31, 22, 7), RGB(9, 30, 22)},
    {RGB(1, 1, 4), RGB(6, 8, 13), RGB(31, 14, 4), RGB(3, 29, 31)},
    {RGB(1, 5, 5), RGB(4, 12, 9), RGB(31, 29, 11), RGB(9, 31, 31)},
    {RGB(5, 2, 2), RGB(21, 7, 1), RGB(31, 30, 22), RGB(31, 20, 4)},
    {RGB(6, 3, 3), RGB(17, 8, 4), RGB(31, 31, 31), RGB(31, 29, 13)},
};
static const uint16_t accent_colors[][4] = { EXTRA_ACCENTS };
static const uint16_t backdrop_colors[][4] = {
    {RGB(0, 0, 0), RGB(5, 5, 5), RGB(9, 9, 9), RGB(14, 14, 14)},
    {RGB(1, 1, 4), RGB(2, 2, 6), RGB(5, 4, 9), RGB(9, 7, 14)},
    {RGB(2, 1, 1), RGB(5, 2, 2), RGB(9, 3, 2), RGB(14, 5, 3)},
    {RGB(2, 7, 8), RGB(3, 11, 12), RGB(6, 16, 13), RGB(11, 21, 15)},
    {RGB(1, 1, 4), RGB(2, 3, 6), RGB(4, 5, 8), RGB(7, 8, 12)},
    EXTRA_TERRAIN
};
static const uint16_t actors[][8] = {
    {RGB(0, 0, 0), RGB(7, 7, 7), RGB(18, 18, 18), RGB(31, 31, 31),
     RGB(0, 0, 0), RGB(8, 8, 8), RGB(17, 17, 17), RGB(27, 27, 27)},
    {RGB(0, 0, 0), RGB(7, 4, 16), RGB(13, 16, 31), RGB(27, 31, 31),
     RGB(0, 0, 0), RGB(12, 4, 20), RGB(23, 10, 31), RGB(31, 29, 31)},
    {RGB(0, 0, 0), RGB(14, 7, 1), RGB(31, 23, 4), RGB(31, 31, 30),
     RGB(0, 0, 0), RGB(9, 2, 2), RGB(26, 7, 1), RGB(31, 17, 2)},
    {RGB(0, 0, 0), RGB(2, 8, 5), RGB(9, 25, 11), RGB(29, 31, 17),
     RGB(0, 0, 0), RGB(8, 7, 16), RGB(14, 17, 28), RGB(27, 29, 31)},
    {RGB(0, 0, 0), RGB(8, 10, 19), RGB(30, 6, 12), RGB(31, 30, 26),
     RGB(0, 0, 0), RGB(11, 14, 22), RGB(21, 24, 31), RGB(31, 21, 6)},
    EXTRA_ACTORS
};

static const char *const theme_names[] = {
    "CLASSIC", "ION VEIL", "SOLAR FORGE", "POND", "DEATH STAR RUN",
    "JURASSIC BREAKOUT", "PEPPERONI PANIC", "ROUNDUP"
};

/* Five columns, seven rows, with a transparent eighth row. */
static const uint8_t glyphs[][7] = {
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, {15,16,16,16,16,16,15},
    {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {15,16,16,23,17,17,15}, {17,17,17,31,17,17,17}, {14,4,4,4,4,4,14},
    {7,2,2,2,18,18,12}, {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,25,21,19,19,17}, {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16}, {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4}, {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4}, {17,17,17,21,21,27,17}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31},
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,6,8,16,31},
    {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14}
};

/* Each row lists eight left-to-right palette indices. Index zero is transparent. */
#define PLANE(bit, a, b, c, d, e, f, g, h) \
    ((((a >> bit) & 1) << 7) | (((b >> bit) & 1) << 6) | \
     (((c >> bit) & 1) << 5) | (((d >> bit) & 1) << 4) | \
     (((e >> bit) & 1) << 3) | (((f >> bit) & 1) << 2) | \
     (((g >> bit) & 1) << 1) | ((h >> bit) & 1))
#define PIXELS(a, b, c, d, e, f, g, h) \
    PLANE(0, a, b, c, d, e, f, g, h), PLANE(1, a, b, c, d, e, f, g, h)

static const uint8_t sprite_data[] = {
    /* Three asteroid silhouettes with lit ridges and recessed craters. */
    PIXELS(0,0,0,3,3,2,0,0),
    PIXELS(0,0,3,3,2,2,0,0),
    PIXELS(0,3,2,1,1,2,1,0),
    PIXELS(0,3,2,1,2,3,1,0),
    PIXELS(0,2,2,2,3,2,1,0),
    PIXELS(0,1,2,3,2,1,1,0),
    PIXELS(0,0,1,2,2,1,0,0),
    PIXELS(0,0,0,1,0,0,0,0),

    PIXELS(0,0,3,3,0,0,0,0),
    PIXELS(0,3,2,2,3,2,0,0),
    PIXELS(0,2,3,2,1,3,1,0),
    PIXELS(0,0,2,1,1,2,1,0),
    PIXELS(0,3,2,2,2,3,1,0),
    PIXELS(0,0,2,3,2,1,1,0),
    PIXELS(0,0,0,1,1,1,0,0),
    PIXELS(0,0,0,0,0,0,0,0),

    PIXELS(0,0,0,0,3,0,0,0),
    PIXELS(0,0,3,3,2,2,0,0),
    PIXELS(0,3,3,2,3,1,0,0),
    PIXELS(0,2,1,2,3,2,1,0),
    PIXELS(0,2,1,1,2,2,1,0),
    PIXELS(0,0,2,2,3,1,1,0),
    PIXELS(0,0,3,1,2,1,0,0),
    PIXELS(0,0,0,0,1,0,0,0)
};

#undef PIXELS
#undef PLANE

static const OrbitWall borders[] = {
    {0, ORBIT_TOP, ORBIT_LEFT, ORBIT_RIGHT},
    {0, ORBIT_BOTTOM, ORBIT_LEFT, ORBIT_RIGHT},
    {1, ORBIT_LEFT, ORBIT_TOP, ORBIT_BOTTOM},
    {1, ORBIT_RIGHT, ORBIT_TOP, ORBIT_BOTTOM}
};

static const OrbitWall corner_marks[] = {
    {0, ORBIT_TOP, ORBIT_LEFT, ORBIT_LEFT + 10},
    {0, ORBIT_TOP, ORBIT_RIGHT - 10, ORBIT_RIGHT},
    {0, ORBIT_BOTTOM, ORBIT_LEFT, ORBIT_LEFT + 10},
    {0, ORBIT_BOTTOM, ORBIT_RIGHT - 10, ORBIT_RIGHT},
    {1, ORBIT_LEFT, ORBIT_TOP, ORBIT_TOP + 10},
    {1, ORBIT_RIGHT, ORBIT_TOP, ORBIT_TOP + 10},
    {1, ORBIT_LEFT, ORBIT_BOTTOM - 10, ORBIT_BOTTOM},
    {1, ORBIT_RIGHT, ORBIT_BOTTOM - 10, ORBIT_BOTTOM}
};

static OrbitWall previous_shot;
static uint8_t previous_active;
static uint8_t previous_walls;
static uint8_t wall_columns[DIRTY_ROW_BYTES];
static uint8_t wall_rows[(ARENA_ROWS + 7) / 8];
static uint8_t dirty_tiles[ARENA_ROWS][DIRTY_ROW_BYTES];
static uint8_t first_dirty_row, last_dirty_row;
static uint8_t previous_state;
static uint8_t previous_seconds;
static uint8_t previous_level;
static uint8_t previous_theme;
static uint8_t previous_theme_cursor;
static uint8_t previous_home_choice;
static uint8_t previous_stunned;
static uint8_t previous_pause_choice;
static uint8_t previous_run_choice;
static uint8_t animation_clock;
static uint8_t previous_actor_phase;
static uint8_t previous_actor_count;
static int16_t previous_ship_x, previous_ship_y;
static uint8_t pilot_pose, pilot_flip;
#define tile_data orbit_scratch.tile.pixels
#define terrain_tile orbit_scratch.tile.terrain
static uint8_t arena_palette[ARENA_ROWS][(ORBIT_ARENA_COLUMNS + 3) / 4];

/* The first nine rows fit above the bank-zero font and sprite tiles.
 * The remaining eight rows occupy bank one below the HUD. */
static uint8_t arena_tile(uint8_t x, uint8_t y) {
    if (y < ARENA_TILE_BANK_ROW) return ARENA_FIRST_TILE + y * ORBIT_ARENA_COLUMNS + x;
    return (y - ARENA_TILE_BANK_ROW) * ORBIT_ARENA_COLUMNS + x;
}

static void draw_arena_map(void) {
    uint8_t x, y;
    for (y = 0; y < ARENA_ROWS; ++y) {
        for (x = 0; x < ORBIT_ARENA_COLUMNS; ++x) {
            map_tiles[x] = arena_tile(x, y);
            uint8_t shift = (x & 3u) << 1;
            uint8_t palette = BACKDROP_PALETTE + ((arena_palette[y][x >> 2] >> shift) & 3u);
            map_palette[x] = (y < ARENA_TILE_BANK_ROW ? 0 : 8) | ARENA_ATTR(palette);
        }
        set_bkg_tiles(ARENA_X, y + ARENA_Y, ORBIT_ARENA_COLUMNS, 1, map_tiles);
        set_bkg_attributes(ARENA_X, y + ARENA_Y, ORBIT_ARENA_COLUMNS, 1, map_palette);
    }
}

static uint8_t paint(const OrbitWall *wall, uint8_t x, uint8_t y, uint8_t color) {
    uint8_t start, end, pixel, mask;
    uint8_t along = wall->vertical ? y : x;
    uint8_t across = wall->vertical ? x : y;
    if (wall->fixed < across || wall->fixed > across + 7 ||
        wall->hi < along || wall->lo > along + 7) return 0;
    start = wall->lo <= along ? 0 : wall->lo - along;
    end = wall->hi >= along + 7 ? 7 : wall->hi - along;
    if (wall->vertical) {
        mask = 0x80 >> (wall->fixed - x);
        for (pixel = start; pixel <= end; ++pixel) {
            if (color & 1) tile_data[pixel << 1] |= mask;
            if (color == 3 || (color == 2 && !(pixel & 2))) {
                if (color == 2) tile_data[pixel << 1] &= (uint8_t)~mask;
                tile_data[(pixel << 1) + 1] |= mask;
            }
        }
    } else {
        mask = (0xff >> start) & (0xff << (7 - end));
        pixel = (wall->fixed - y) << 1;
        if (color & 1) tile_data[pixel] |= mask;
        if (color == 3) tile_data[pixel + 1] |= mask;
        if (color == 2) {
            mask &= 0xcc;
            tile_data[pixel] &= (uint8_t)~mask;
            tile_data[pixel + 1] |= mask;
        }
    }
    return 1;
}

static void index_wall(uint8_t index) {
    const OrbitWall *wall = &orbit_walls[index];
    uint8_t group = wall->fixed >> 3;
    uint8_t *axis;
    if (wall->vertical) {
        group -= ARENA_X;
        axis = wall_columns;
    } else {
        group -= ARENA_Y;
        axis = wall_rows;
    }
    axis[group >> 3] |= 1u << (group & 7);
}

static void redraw_tile(uint8_t x, uint8_t y) {
    uint8_t index;
    uint8_t growing = 0, has_divider;
    uint8_t palette = DIVIDER_PALETTE;
    uint8_t tile_x = x << 3;
    uint8_t tile_y = y << 3;
    memset(tile_data, 0, sizeof(tile_data));
    if (orbit_shot.active) growing = paint(&orbit_shot.wall, tile_x, tile_y, 2);
    has_divider = growing;
    uint8_t column = x - ARENA_X, row = y - ARENA_Y;
    if ((wall_columns[column >> 3] & (1u << (column & 7))) ||
        (wall_rows[row >> 3] & (1u << (row & 7)))) {
        const OrbitWall *wall = orbit_walls;
        for (index = 0; index < orbit_wall_count; ++index, ++wall) {
            uint8_t fixed = wall->vertical ? x : y;
            if ((wall->fixed >> 3) == fixed) {
                has_divider |= paint(wall, tile_x, tile_y, 3);
            }
        }
    }
    /* The pizza crust and checkered liner supply their own edge artwork. */
    if (orbit_theme != ORBIT_PIZZA &&
        (x == ARENA_X || x == ARENA_X + ORBIT_ARENA_COLUMNS - 1 ||
         y == ARENA_Y || y == ARENA_Y + ARENA_ROWS - 1)) {
        for (index = 0; index != 4; ++index) {
            has_divider |= paint(&borders[index], tile_x, tile_y, 1);
        }
        if ((x == ARENA_X || x == ARENA_X + ORBIT_ARENA_COLUMNS - 1) &&
            (y <= ARENA_Y + 1 || y >= ARENA_Y + ARENA_ROWS - 2)) {
            for (index = 0; index != 8; ++index) {
                has_divider |= paint(&corner_marks[index], tile_x, tile_y, 3);
            }
        } else if ((x <= ARENA_X + 1 || x >= ARENA_X + ORBIT_ARENA_COLUMNS - 2) &&
                   (y == ARENA_Y || y == ARENA_Y + ARENA_ROWS - 1)) {
            for (index = 0; index != 4; ++index) {
                has_divider |= paint(&corner_marks[index], tile_x, tile_y, 3);
            }
        }
    }
    if (orbit_theme != ORBIT_CLASSIC) {
        if (has_divider) {
            if (orbit_theme >= ORBIT_JURASSIC) extra_arena_tile(orbit_theme, column, row, terrain_tile);
            else theme_arena_tile(orbit_theme, column, row, terrain_tile);
            if (!growing) palette = WALL_PALETTE;
            for (index = 0; index < 16; index += 2) {
                uint8_t low = terrain_tile[index], high = terrain_tile[index + 1];
                uint8_t free_pixels = (uint8_t)~(tile_data[index] | tile_data[index + 1]);
                if (growing) {
                    tile_data[index] |= (low | high) & free_pixels;
                } else {
                    /* Keep the first two shades and fold the lightest into shade 2. */
                    tile_data[index] |= low & (uint8_t)~high & free_pixels;
                    tile_data[index + 1] |= high & free_pixels;
                }
            }
        } else if (orbit_theme >= ORBIT_JURASSIC) {
            palette = extra_arena_tile(orbit_theme, column, row, tile_data) ? ACCENT_CODE : BACKDROP_PALETTE;
        } else {
            theme_arena_tile(orbit_theme, column, row, tile_data);
            palette = BACKDROP_PALETTE;
        }
    }
    uint8_t shift = (column & 3u) << 1;
    uint8_t *entry = &arena_palette[row][column >> 2];
    uint8_t mask = 3u << shift;
    uint8_t bits = (palette - BACKDROP_PALETTE) << shift;
    if ((*entry & mask) != bits) {
        uint8_t attr = ARENA_ATTR(palette) | (y >= ARENA_Y + ARENA_TILE_BANK_ROW ? 8 : 0);
        *entry = (*entry & (uint8_t)~mask) | bits;
        /* The result text owns those map entries until the next arena. */
        if (!(y == 9 && previous_state == ORBIT_CLEAR && x >= 4 && x <= 15) &&
            !(y == 9 && previous_state == ORBIT_RETRY && x >= 6 && x <= 12)) {
            set_bkg_attributes(x, y, 1, 1, &attr);
        }
    }
    x -= ARENA_X;
    y -= ARENA_Y;
    VBK_REG = y >= ARENA_TILE_BANK_ROW;
    set_bkg_data(arena_tile(x, y), 1, tile_data);
    VBK_REG = 0;
}

static uint8_t redraw_span(uint8_t vertical, uint8_t fixed, uint8_t lo, uint8_t hi) {
    uint8_t along = lo >> 3;
    uint8_t end = hi >> 3;
    fixed >>= 3;
    for (; along <= end; ++along) {
        if (vertical) redraw_tile(fixed, along);
        else redraw_tile(along, fixed);
    }
    return end - (lo >> 3) + 1;
}

static void plot_growing_point(const OrbitWall *wall, uint8_t along) {
    uint8_t x = wall->vertical ? wall->fixed : along;
    uint8_t y = wall->vertical ? along : wall->fixed;
    uint8_t row = (y >> 3) - ARENA_Y;
    uint8_t tile = arena_tile((x >> 3) - ARENA_X, row);
    uint8_t mask = 0x80u >> (x & 7u);
    uint8_t *planes = (uint8_t *)0x8000u + ((uint16_t)tile << 4) + ((y & 7u) << 1);
    uint8_t pixels[2];
    VBK_REG = row >= ARENA_TILE_BANK_ROW;
    pixels[1] = get_vram_byte(planes + 1);
    /* A settled wall takes priority where the beam reaches an existing edge. */
    if (!(pixels[1] & mask)) {
        pixels[0] = get_vram_byte(planes) & (uint8_t)~mask;
        pixels[1] |= mask;
        set_data(planes, pixels, sizeof(pixels));
    }
    VBK_REG = 0;
}

static uint8_t grow_end(const OrbitWall *wall, uint8_t before, uint8_t after) {
    uint8_t old_tile = before >> 3;
    uint8_t new_tile = after >> 3;
    uint8_t lo = after < before ? after : before + 1u;
    uint8_t hi = after < before ? before - 1u : after;
    uint8_t along;
    for (along = lo; along <= hi; ++along) {
        if ((along >> 3) == old_tile && !(along & 2u)) plot_growing_point(wall, along);
    }
    if (old_tile == new_tile) return 0;
    if (wall->vertical) redraw_tile(wall->fixed >> 3, new_tile);
    else redraw_tile(new_tile, wall->fixed >> 3);
    return 1;
}

static void queue_line_tiles(const OrbitWall *wall) {
    uint8_t along, x, y;
    uint8_t fixed = wall->fixed >> 3;
    uint8_t end = wall->hi >> 3;
    for (along = wall->lo >> 3; along <= end; ++along) {
        x = (wall->vertical ? fixed : along) - ARENA_X;
        y = (wall->vertical ? along : fixed) - ARENA_Y;
        dirty_tiles[y][x >> 3] |= 1u << (x & 7u);
        if (y < first_dirty_row) first_dirty_row = y;
        if (y > last_dirty_row) last_dirty_row = y;
    }
}

static void redraw_queued_tiles(uint8_t budget) {
    while (budget && first_dirty_row <= last_dirty_row) {
        uint8_t group = 0;
        uint8_t *row = dirty_tiles[first_dirty_row];
        while (group < DIRTY_ROW_BYTES && !row[group]) ++group;
        if (group == DIRTY_ROW_BYTES) {
            ++first_dirty_row;
        } else {
            uint8_t available = row[group];
            uint8_t bit = 0;
            while (!(available & 1u)) {
                ++bit;
                available >>= 1;
            }
            row[group] &= (uint8_t)~(1u << bit);
            redraw_tile(ARENA_X + (group << 3) + bit, ARENA_Y + first_dirty_row);
            --budget;
        }
    }
}

static void redraw_arena(void) {
    uint8_t x, y;
    memset(wall_columns, 0, sizeof(wall_columns));
    memset(wall_rows, 0, sizeof(wall_rows));
    for (x = 0; x < orbit_wall_count; ++x) index_wall(x);
    memset(dirty_tiles, 0, sizeof(dirty_tiles));
    first_dirty_row = ARENA_ROWS;
    last_dirty_row = 0;
    for (y = ARENA_Y; y < ARENA_Y + ARENA_ROWS; ++y) {
        for (x = ARENA_X; x < ARENA_X + ORBIT_ARENA_COLUMNS; ++x) redraw_tile(x, y);
    }
}

static void update_lines(void) {
    uint8_t drawn = 0;
    uint8_t budget = orbit_rock_count >= 8 && orbit_theme != ORBIT_CLASSIC
                     ? 2u : LINE_TILES_PER_FRAME;
    if (orbit_restart || orbit_wall_count < previous_walls) {
        orbit_restart = 0;
        DISPLAY_OFF;
        redraw_arena();
        DISPLAY_ON;
    } else if (orbit_wall_count > previous_walls) {
        while (previous_walls < orbit_wall_count) {
            index_wall(previous_walls);
            queue_line_tiles(&orbit_walls[previous_walls++]);
        }
    } else if (orbit_shot.active) {
        const OrbitWall *wall = &orbit_shot.wall;
        if (!previous_active || wall->fixed != previous_shot.fixed ||
            wall->vertical != previous_shot.vertical) {
            if (previous_active) queue_line_tiles(&previous_shot);
            drawn = redraw_span(wall->vertical, wall->fixed, wall->lo, wall->hi);
        } else {
            if (wall->lo != previous_shot.lo) drawn += grow_end(wall, previous_shot.lo, wall->lo);
            if (wall->hi != previous_shot.hi) drawn += grow_end(wall, previous_shot.hi, wall->hi);
        }
    } else if (previous_active) {
        queue_line_tiles(&previous_shot);
    }
    /* A completed or broken beam can span twenty tiles. Flush it in slices
     * so the next movement and collision update can stay on schedule. */
    if (drawn < budget) redraw_queued_tiles(budget - drawn);
    previous_active = orbit_shot.active;
    previous_shot = orbit_shot.wall;
    previous_walls = orbit_wall_count;
}

static void clear_screen_map(uint8_t rows) {
    uint8_t row;
    memset(map_tiles, 0, sizeof(map_tiles));
    memset(map_palette, 0, sizeof(map_palette));
    for (row = 0; row < rows; ++row) {
        set_bkg_tiles(0, row, 20, 1, map_tiles);
        set_bkg_attributes(0, row, 20, 1, map_palette);
    }
}

static void draw_title(void) {
    uint8_t row;
    DISPLAY_OFF;
    SCY_REG = 0;
    home_art_load();
    home_art_rows(orbit_home_choice, 0, ORBIT_SCREEN_ROWS);
    memset(map_palette, S_BANK | BACKDROP_PALETTE, MARQUEE_COLUMNS);
    for (row = 0; row < ORBIT_SCREEN_ROWS; ++row) {
        set_bkg_attributes(0, row, MARQUEE_COLUMNS, 1, map_palette);
    }
    previous_home_choice = orbit_home_choice;
    DISPLAY_ON;
}

static void set_theme_palette(uint8_t theme) {
    const uint16_t *field = field_colors[theme];
    const uint16_t *shade = backdrop_colors[theme];
    uint16_t wall[] = {shade[0], shade[1], shade[2], field[3]};
    uint16_t divider[] = {shade[0], shade[1], field[2], field[3]};
    uint16_t ui[] = {0, 0, 0, 0};
    if (theme == ORBIT_CLASSIC) divider[1] = field[1];
    if (theme == ORBIT_ROUNDUP) divider[1] = shade[2];
    if (theme == ORBIT_PIZZA) {
        wall[3] = divider[3] = RGB(12, 2, 1);
        divider[1] = shade[2];
        divider[2] = RGB(1, 6, 9);
    }
    set_bkg_palette(WALL_PALETTE, 1, wall);
    set_bkg_palette(DIVIDER_PALETTE, 1, divider);
    ui[3] = RGB(7, 13, 15);
    set_bkg_palette(INACTIVE_PALETTE, 1, ui);
    ui[3] = RGB(22, 27, 29);
    set_bkg_palette(1, 1, ui);
    ui[3] = field[2];
    set_bkg_palette(2, 1, ui);
    ui[3] = field[3];
    set_bkg_palette(3, 1, ui);
    ui[1] = field[1];
    ui[2] = field[3];
    ui[3] = RGB(31, 31, 31);
    set_bkg_palette(4, 1, ui);
    set_sprite_palette(0, 2, actors[theme]);
    ui[3] = field[2];
    set_sprite_palette(2, 1, ui);
}

static void draw_home_selection(void) {
    if (previous_home_choice == orbit_home_choice) return;
    home_art_rows(orbit_home_choice, MARQUEE_MENU_ROW, MARQUEE_MENU_ROWS);
    previous_home_choice = orbit_home_choice;
}

static void draw_guide(void) {
    uint8_t icon, palette = 3;
    DISPLAY_OFF;
    SCY_REG = 0;
    clear_screen_map(ORBIT_GUIDE_ROWS);
    center_text(1, "HOW TO PLAY", 3);
    center_text(3, "UP DOWN TO SCROLL", 1);
    center_text(4, "B BACK", 1);

    center_text(6, "CLEAR THE SECTOR", 3);
    center_text(7, "ONE HAZARD PER BOX", 1);
    center_text(8, "BEFORE TIME IS UP", 1);
    center_text(10, "D PAD TO MOVE", 1);

    center_text(12, "MAKE A CUT", 3);
    write_text(3, 13, "A  HORIZONTAL", 1);
    icon = HORIZONTAL_ICON_TILE;
    set_bkg_tiles(17, 13, 1, 1, &icon);
    set_bkg_attributes(17, 13, 1, 1, &palette);
    write_text(3, 14, "B  VERTICAL", 1);
    icon = VERTICAL_ICON_TILE;
    set_bkg_tiles(17, 14, 1, 1, &icon);
    set_bkg_attributes(17, 14, 1, 1, &palette);
    center_text(15, "CUTS GROW BOTH WAYS", 1);
    center_text(16, "UNTIL THEY HIT WALLS", 1);
    center_text(17, "HAZARDS BREAK CUTS", 1);

    center_text(19, "SHIP HITS", 3);
    center_text(20, "EASY STUN  3 SECONDS", 1);
    center_text(21, "HARD STUN  4 SECONDS", 1);
    center_text(22, "THEN 1 SECOND SAFE", 1);
    center_text(23, "TO MOVE AND FIRE", 1);

    center_text(25, "HARD MODE", 3);
    center_text(26, "ROCKS AND BOTH CUTS", 1);
    center_text(27, "GO 25 PERCENT FASTER", 1);
    center_text(28, "IN ALL 8 SECTORS", 1);
    center_text(30, "B BACK", 3);
    DISPLAY_ON;
}

static void draw_theme_selection(void) {
    uint8_t cursor = orbit_theme_cursor;
    uint8_t row, x;
    uint8_t available = THEME_AVAILABLE(cursor);
    if (cursor == previous_theme_cursor) return;
    previous_theme_cursor = cursor;

    DISPLAY_OFF;
    clear_screen_map(ORBIT_SCREEN_ROWS);
    set_theme_palette(cursor);
    center_text(1, "THEMES", 1);
    center_text(3, theme_names[cursor], 3);
    HIDE_SPRITES;
    if (cursor >= ORBIT_JURASSIC) {
        /* The tile thumbnail and the live sprite cels use separate VRAM ranges. */
        static const uint8_t positions[] = {62, 64, 100, 61, 68, 89};
        theme_load_sprites(cursor);
        for (x = 0; x < 40; ++x) move_sprite(x, 0, 0);
        for (x = 0; x < PILOT_COMPONENTS; ++x) {
            set_sprite_tile(x, ORBIT_PILOT_FIRST_TILE + x);
            set_sprite_prop(x, S_BANK);
            move_sprite(x, 89 + ((x & 1) << 3), 80 + ((x & 2) << 2));
        }
        for (x = 0; x < 3; ++x) {
            set_sprite_tile(ROCK_FIRST_SPRITE + x, ROCK_TILE + x);
            set_sprite_prop(ROCK_FIRST_SPRITE + x, 1);
            move_sprite(ROCK_FIRST_SPRITE + x, positions[2*x], positions[2*x+1]);
        }
        SHOW_SPRITES;
    } else {
        set_bkg_palette(DIVIDER_PALETTE, 1, field_colors[cursor]);
    }
    theme_load_preview(cursor, 0);
    for (row = 0; row < 6; ++row) {
        for (x = 0; x < 8; ++x) {
            map_tiles[x] = (row << 3) + x;
            map_palette[x] = 8 | (cursor >= ORBIT_JURASSIC ? WALL_PALETTE : DIVIDER_PALETTE);
        }
        set_bkg_tiles(6, 5 + row, 8, 1, map_tiles);
        set_bkg_attributes(6, 5 + row, 8, 1, map_palette);
    }
    for (x = 0; x <= ORBIT_LAST_THEME; ++x) {
        uint8_t tile = x == cursor ? PAUSE_CURSOR_TILE : LOCK_PIP_TILE;
        uint8_t color = x == cursor ? 3 : (THEME_AVAILABLE(x) ? 1 : INACTIVE_PALETTE);
        set_bkg_tiles(6 + x, 12, 1, 1, &tile);
        set_bkg_attributes(6 + x, 12, 1, 1, &color);
    }
    if (!available) {
        static const char *const requirements[] = {
            "EASY IN CLASSIC", "HARD IN ANY THEME", "EASY IN ION VEIL",
            "EASY IN POND", "EASY IN SOLAR FORGE"
        };
        center_text(14, requirements[cursor - ORBIT_POND], 2);
    } else if (cursor == orbit_theme_choice) {
        center_text(14, "ACTIVE", 1);
    }
    center_text(16, available ? "A EQUIP  B BACK" : "LOCKED   B BACK", 1);
    write_text(1, 12, "LEFT", 1);
    write_text(15, 12, "RIGHT", 1);
    DISPLAY_ON;
}

static void draw_menu_frame(void) {
    uint8_t row;
    for (row = 0; row < PAUSE_PANEL_ROWS; ++row) {
        uint8_t edge = row == 0 || row + 1 == PAUSE_PANEL_ROWS;
        uint8_t mirror_y = row + 1 == PAUSE_PANEL_ROWS ? S_FLIPY : 0;
        memset(map_tiles, edge ? PAUSE_RAIL_TILE : 0, PAUSE_PANEL_COLUMNS);
        memset(map_palette, PAUSE_PALETTE | mirror_y, PAUSE_PANEL_COLUMNS);
        map_tiles[0] = map_tiles[PAUSE_PANEL_COLUMNS - 1] = edge ? PAUSE_CORNER_TILE : PAUSE_SIDE_TILE;
        map_palette[PAUSE_PANEL_COLUMNS - 1] |= S_FLIPX;
        set_bkg_tiles(PAUSE_PANEL_X, PAUSE_PANEL_Y + row, PAUSE_PANEL_COLUMNS, 1, map_tiles);
        set_bkg_attributes(PAUSE_PANEL_X, PAUSE_PANEL_Y + row, PAUSE_PANEL_COLUMNS, 1, map_palette);
    }
}

static void draw_pause_selection(void) {
    static const char labels[][13] = {" CONTINUE   ", " RESTART    ", " HOME SCREEN"};
    char text[13];
    uint8_t row;
    if (orbit_pause_choice == previous_pause_choice) return;
    previous_pause_choice = orbit_pause_choice;
    for (row = ORBIT_PAUSE_CONTINUE; row <= ORBIT_PAUSE_HOME; ++row) {
        uint8_t selected = row == orbit_pause_choice;
        memcpy(text, labels[row], sizeof(text));
        if (selected) text[0] = '>';
        write_text(4, 7 + 2 * row, text, selected ? 3 : PAUSE_PALETTE);
    }
}

static void draw_difficulty_selection(void) {
    uint8_t easy = orbit_run_choice == ORBIT_EASY;
    uint8_t hard = orbit_run_choice == ORBIT_HARD;
    uint8_t open = CAMPAIGN_CLEARED;
    if (orbit_run_choice == previous_run_choice) return;
    previous_run_choice = orbit_run_choice;

    if (easy) {
        write_text(4, 7, ">EASY       ", 3);
    } else {
        write_text(4, 7, " EASY       ", PAUSE_PALETTE);
    }
    if (open) {
        if (hard) write_text(4, 8, ">HARD       ", 3);
        else write_text(4, 8, " HARD       ", PAUSE_PALETTE);
        if (easy || hard) write_text(4, 9, " QUICK PLAY ", PAUSE_PALETTE);
        else write_text(4, 9, ">QUICK PLAY ", 3);
    } else {
        if (hard) write_text(4, 8, ">HARD LOCK  ", 2);
        else write_text(4, 8, " HARD LOCK  ", PAUSE_PALETTE);
    }
    write_text(4, 11, easy ? "  STANDARD  " : hard ? (open ? " 25% FASTER " : " CLEAR EASY ") : " BEST TIMES ",
               PAUSE_PALETTE);
    write_text(4, 13, hard && !open ? "      B BACK" : "A OK  B BACK", PAUSE_PALETTE);
    center_text(16, hard && open && !THEME_AVAILABLE(ORBIT_FORTRESS)
                    ? "CLEAR FOR A THEME" : "                 ", 1);
}

static void draw_overlay(uint8_t state) {
    switch (state) {
        case ORBIT_READY:
            set_theme_palette(orbit_theme);
            draw_title();
            break;
        case ORBIT_GUIDE:
            draw_guide();
            break;
        case ORBIT_PAUSED:
            draw_menu_frame();
            write_text(7, 5, "PAUSED", PAUSE_PALETTE);
            write_text(4, 13, "A OK  B BACK", PAUSE_PALETTE);
            break;
        case ORBIT_DIFFICULTY:
            clear_screen_map(ORBIT_SCREEN_ROWS);
            draw_menu_frame();
            center_text(5, "PLAY", 3);
            break;
        case ORBIT_LEVEL_SELECT:
            clear_screen_map(ORBIT_SCREEN_ROWS);
            draw_menu_frame();
            center_text(5, "QUICK PLAY", 3);
            center_text(13, "A GO  B BACK", PAUSE_PALETTE);
            break;
        case ORBIT_RETRY: write_text(6, 9, "TIME UP", 2); break;
        case ORBIT_CLEAR:
        case ORBIT_WIN:
            HIDE_SPRITES;
            draw_menu_frame();
            draw_results(state);
            break;
    }
}

static void set_status_palette(uint8_t theme) {
    const uint16_t *field = field_colors[theme];
    uint16_t panel[] = {
        RGB(2, 3, 7), RGB(7, 9, 15), RGB(14, 16, 24), RGB(28, 30, 31),
        RGB(2, 3, 7), RGB(7, 9, 15), RGB(14, 16, 24), field[2],
        RGB(2, 3, 7), RGB(7, 9, 15), RGB(14, 16, 24), field[3]
    };
    if (theme == ORBIT_CLASSIC) {
        panel[0] = panel[4] = panel[8] = RGB(3, 3, 3);
        panel[1] = panel[5] = panel[9] = RGB(9, 9, 9);
        panel[2] = panel[6] = panel[10] = RGB(17, 17, 17);
        panel[3] = RGB(30, 30, 30);
    }
    panel[7] = RGB(31, 7, 7);
    set_bkg_palette(1, 3, panel);
}

#define COCKPIT_BATCH 2
#define cockpit_tiles orbit_scratch.hud
static uint8_t cockpit_left;

static void cockpit_pixel(uint8_t x, uint8_t y, uint8_t ink) {
    uint8_t mask;
    uint8_t *line;
    x -= cockpit_left;
    if (x >= COCKPIT_BATCH * 8) return;
    mask = 0x80u >> (x & 7u);
    line = &cockpit_tiles[((x & 0xf8u) << 1) + (y << 1)];
    if (ink & 1u) line[0] |= mask;
    if (ink & 2u) line[1] |= mask;
}

static void cockpit_panel(uint8_t left, uint8_t right) {
    uint8_t tile, y;
    for (tile = 0; tile < COCKPIT_BATCH; ++tile) {
        uint8_t x = cockpit_left + (tile << 3);
        if (x < right && x + 7 > left) {
            uint8_t mask = 0xff;
            if (left >= x) mask &= 0xffu >> (left - x + 1);
            if (right <= x + 7) mask &= 0xffu << (8 - (right - x));
            cockpit_tiles[(tile << 4) + 1] |= mask;
            cockpit_tiles[(tile << 4) + 14] |= mask;
        }
    }
    if (left >= cockpit_left && left < cockpit_left + COCKPIT_BATCH * 8) {
        for (y = 1; y < 7; ++y) cockpit_pixel(left, y, 2);
    }
    if (right >= cockpit_left && right < cockpit_left + COCKPIT_BATCH * 8) {
        for (y = 1; y < 7; ++y) cockpit_pixel(right, y, 1);
    }
}

static void cockpit_text(uint8_t x, const char *message) {
    static const uint8_t lines[] = {0, 1, 3, 5, 6};
    /* The sampled font rows omit the crossbar of the full-size 4. */
    static const uint8_t small_four[] = {18, 18, 31, 2, 2};
    uint8_t y, px, bits, glyph;
    while (*message && x < cockpit_left + COCKPIT_BATCH * 8) {
        char character = *message++;
        if (character == ':') {
            cockpit_pixel(x + 1, 2, 3);
            cockpit_pixel(x + 1, 4, 3);
            x += 3;
            continue;
        }
        if (character == ' ') {
            x += 4;
            continue;
        }
        if (x + 4 < cockpit_left) {
            x += 6;
            continue;
        }
        glyph = character >= 'A' ? character - 'A' : 26 + character - '0';
        for (y = 0; y < 5; ++y) {
            bits = character == '4' ? small_four[y] : glyphs[glyph][lines[y]];
            for (px = 0; px < 5; ++px) {
                if (bits & (0x10u >> px)) cockpit_pixel(x + px, y + 2, 3);
            }
        }
        x += 6;
    }
}

static uint8_t pilot_status(void) {
    if (orbit_stun > 180) return 4;
    if (orbit_stun > 120) return 3;
    if (orbit_stun > 60) return 2;
    if (orbit_stun) return 1;
    return orbit_recovery_frames ? 5 : 0;
}

static void draw_status(uint8_t level, uint8_t seconds, uint8_t stunned) {
    static uint8_t previous_pulse;
    uint8_t pulse = seconds == 1 && (animation_clock & 8);
    char countdown[] = "STUN 0";
    uint8_t tile;
    uint8_t initial = previous_level == 255;
    uint8_t tens = seconds / 10u;
    char sector[] = "SECTOR 00";
    char time[] = "0:00";
    if (previous_level == level && previous_seconds == seconds && previous_stunned == stunned && pulse == previous_pulse) return;
    sector[7] += level / 10;
    sector[8] += level % 10;
    time[0] += seconds == 60;
    if (seconds < 60) {
        time[2] += tens;
        time[3] += seconds - tens * 10u;
    }
    for (tile = 0; tile < 20; tile += COCKPIT_BATCH) {
        if (tile < 8 && previous_level == level) continue;
        if (!initial) {
            if (tile >= 8 && tile < 14 && previous_stunned == stunned) continue;
            if (tile == 14) continue; /* Only the static frame crosses this batch. */
            if (tile == 16 && previous_seconds / 10u == tens) continue;
            if (tile == 18 && previous_seconds == seconds) continue;
        }
        memset(cockpit_tiles, 0, sizeof(cockpit_tiles));
        cockpit_left = tile * 8;
        if (tile < 8) {
            cockpit_panel(0, 63);
            cockpit_text(5, sector);
        } else {
            if (tile < 16) {
                cockpit_panel(64, 119);
                if (stunned == 5) cockpit_text(80, "SAFE");
                else if (stunned) {
                    countdown[5] = '0' + stunned;
                    cockpit_text(74, countdown);
                }
            }
            if (tile >= 14) {
                cockpit_panel(120, 159);
                cockpit_text(130, time);
            }
        }
        VBK_REG = 1;
        set_bkg_data(COCKPIT_TILE + tile, COCKPIT_BATCH, cockpit_tiles);
        VBK_REG = 0;
    }
    if (initial) {
        for (tile = 0; tile < 20; ++tile) map_tiles[tile] = COCKPIT_TILE + tile;
        set_bkg_tiles(0, 0, 20, 1, map_tiles);
    }
    if (initial || pulse != previous_pulse || previous_stunned != stunned || (previous_seconds <= 10) != (seconds <= 10)) {
        for (tile = 0; tile < 20; ++tile) {
            uint8_t palette = 1;
            if (tile >= 8 && tile < 15) palette = stunned && stunned != 5 ? 2 : 3;
            if (tile >= 15 && seconds <= 10 && !pulse) palette = 2;
            map_palette[tile] = S_BANK | palette;
        }
        set_bkg_attributes(0, 0, 20, 1, map_palette);
    }
    previous_level = level;
    previous_seconds = seconds;
    previous_stunned = stunned;
    previous_pulse = pulse;
}

static void draw_pilot(uint8_t visible, uint8_t moving) {
    uint8_t tile, prop, component, mirror, thrust = 0;
    uint8_t x = (uint8_t)(orbit_ship_x >> ORBIT_FP_SHIFT);
    uint8_t y = (uint8_t)(orbit_ship_y >> ORBIT_FP_SHIFT) + 8;
    int16_t dx = orbit_ship_x - previous_ship_x;
    int16_t dy = orbit_ship_y - previous_ship_y;

    if (moving && (dx || dy)) {
        thrust = (animation_clock & 3) != 0;
        if (orbit_theme >= ORBIT_JURASSIC) {
            pilot_pose = 0;
            if (dx && orbit_theme != ORBIT_PIZZA) pilot_flip = dx > 0 ? S_FLIPX : 0;
        } else if (dx && dy) {
            pilot_pose = 0;
            pilot_flip = (dx < 0 ? S_FLIPX : 0) | (dy > 0 ? S_FLIPY : 0);
        } else if (dy) {
            pilot_pose = 8;
            pilot_flip = dy > 0 ? S_FLIPY : 0;
        } else {
            pilot_pose = 16;
            pilot_flip = dx < 0 ? S_FLIPX : 0;
        }
    }
    previous_ship_x = orbit_ship_x;
    previous_ship_y = orbit_ship_y;

    if (!visible) {
        for (component = 0; component < PILOT_COMPONENTS; ++component) {
            move_sprite(component, 0, 0);
        }
        return;
    }

    /* Pond uses the alternate frame for eyelids, independent of motion. */
    if (orbit_theme == ORBIT_POND) {
        thrust = (animation_clock & 127u) >= 122u;
        pilot_flip = 0;
    }
    tile = ORBIT_PILOT_FIRST_TILE + pilot_pose + (thrust ? 4u : 0u);
    prop = S_BANK | pilot_flip;
    if (orbit_stun) {
        if (orbit_stun & 8) prop |= PILOT_STUN_PALETTE;
    } else if (orbit_recovery_frames) {
        prop |= 3;
    }
    /* Hardware flips each tile independently, so mirror the quadrant order too. */
    mirror = ((pilot_flip & S_FLIPX) ? 1u : 0u) | ((pilot_flip & S_FLIPY) ? 2u : 0u);
    for (component = 0; component < PILOT_COMPONENTS; ++component) {
        set_sprite_tile(component, tile + (component ^ mirror));
        set_sprite_prop(component, prop);
        move_sprite(component, x + ((component & 1u) ? 8u : 0u),
                    y + ((component & 2u) ? 8u : 0u));
    }
}

static void animate_rocks(uint8_t step) {
    volatile OAM_item_t *sprite = &shadow_OAM[ROCK_FIRST_SPRITE];
    uint8_t index, variant = 0;
    uint8_t flap = orbit_theme == ORBIT_FORTRESS;
    for (index = 0; index < orbit_rock_count; ++index, ++sprite) {
        uint8_t phase = ((step + index) >> 1) & 3;
        if (index & 1) phase = -phase & 3;
        if (orbit_theme == ORBIT_POND || orbit_theme >= ORBIT_JURASSIC) {
            /* Wings move high, level, low, level around a stationary body. */
            phase = (step + index) & 3u;
            sprite->tile = ROCK_TILE + (phase == 3 ? 1 : phase);
        } else if (flap) {
            uint8_t frame = variant + phase;
            if (frame >= ROCK_VARIANTS) frame -= ROCK_VARIANTS;
            sprite->tile = ROCK_TILE + frame;
        } else {
            sprite->tile = phase ? ROCK_ROTATION_TILE + (phase - 1) * ROCK_VARIANTS + variant
                                 : ROCK_TILE + variant;
        }
        if (++variant == ROCK_VARIANTS) variant = 0;
    }
}

static void draw_actors(uint8_t visible, uint8_t moving) {
    volatile OAM_item_t *sprite = &shadow_OAM[ROCK_FIRST_SPRITE];
    const OrbitRock *rock = orbit_rocks;
    uint8_t index, count = visible ? orbit_rock_count : 0;
    uint8_t step;
    if (moving) ++animation_clock;
    draw_pilot(visible, moving);
    step = orbit_theme == ORBIT_POND ? animation_clock >> 2 : animation_clock >> 3;
    if (count && (previous_actor_phase != step || previous_actor_count != count)) {
        animate_rocks(step);
        previous_actor_phase = step;
        previous_actor_count = count;
    }
    for (index = 0; index < count; ++index, ++sprite, ++rock) {
        if (orbit_theme == ORBIT_JURASSIC || orbit_theme == ORBIT_ROUNDUP)
            sprite->prop = 1 | (rock->vx < 0 ? S_FLIPX : 0);
        sprite->x = (rock->x >> ORBIT_FP_SHIFT) + 4;
        sprite->y = (rock->y >> ORBIT_FP_SHIFT) + 12;
    }
    for (; index < ORBIT_MAX_ROCKS; ++index, ++sprite) sprite->y = 0;
}

static void draw_emitters(uint8_t visible) {
    const OrbitWall *wall = &orbit_shot.wall;
    if (visible && orbit_shot.active) {
        if (wall->vertical) {
            move_sprite(BEAM_FIRST_SPRITE, wall->fixed + 5, wall->lo + 13);
            move_sprite(BEAM_FIRST_SPRITE + 1, wall->fixed + 5, wall->hi + 13);
        } else {
            move_sprite(BEAM_FIRST_SPRITE, wall->lo + 5, wall->fixed + 13);
            move_sprite(BEAM_FIRST_SPRITE + 1, wall->hi + 5, wall->fixed + 13);
        }
    } else {
        move_sprite(BEAM_FIRST_SPRITE, 0, 0);
        move_sprite(BEAM_FIRST_SPRITE + 1, 0, 0);
    }
}

static void load_sprite_animation(void) {
    uint8_t pixels[16], rotated[16];
    uint8_t rock, phase, x, y;
    for (rock = 0; rock < ROCK_VARIANTS; ++rock) {
        get_sprite_data(ROCK_TILE + rock, 1, pixels);
        for (phase = 0; phase < 3; ++phase) {
            memset(rotated, 0, sizeof(rotated));
            for (y = 0; y < 8; ++y) {
                uint8_t target_bit = 1u << y;
                for (x = 0; x < 8; ++x) {
                    uint8_t source_bit = 0x80u >> x;
                    if (pixels[y << 1] & source_bit) rotated[x << 1] |= target_bit;
                    if (pixels[(y << 1) + 1] & source_bit) rotated[(x << 1) + 1] |= target_bit;
                }
            }
            set_sprite_data(ROCK_ROTATION_TILE + phase * ROCK_VARIANTS + rock, 1, rotated);
            memcpy(pixels, rotated, 16);
        }
    }
}

static void load_ui_tiles(void) {
    static const uint8_t emitter[] = {
        0,0, 0,0, 0x10,0x10, 0x38,0x38, 0x10,0x10, 0,0, 0,0, 0,0
    };
    static const uint8_t sidebar[] = {
        0,0, 0,0, 0x18,0x18, 0x3c,0x3c, 0x18,0x18, 0,0, 0,0, 0,0,
        0,0, 0,0, 0x42,0x42, 0xff,0xff, 0x42,0x42, 0,0, 0,0, 0,0,
        0x10,0x10, 0x38,0x38, 0x10,0x10, 0x10,0x10, 0x10,0x10, 0x38,0x38, 0x10,0x10, 0,0
    };
    static const uint8_t pause_tiles[] = {
        /* Top rail, left rail, and upper-left corner. */
        0,0, 0xff,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0,
        0x40,0, 0x40,0, 0x40,0, 0x40,0, 0x40,0, 0x40,0, 0x40,0, 0x40,0,
        0,0, 0x0f,0x3f, 0,0x40, 0,0x40, 0,0x40, 0,0x40, 0x40,0, 0x40,0,
        /* Selection cursor. */
        0,0, 0,0, 0x20,0x20, 0x30,0x30, 0x38,0x38, 0x30,0x30, 0x20,0x20, 0,0
    };
    static const uint8_t symbols[][7] = {
        {25,26,2,4,8,11,19}, {4,4,31,14,14,17,0},
        {0,0,0,0,0,6,6}, {0,4,4,0,4,4,0}, {0,0,0,14,0,0,0}
    };
    uint8_t i, row;
    for (i = 0; i < 5; ++i) {
        memset(tile_data, 0, sizeof(tile_data));
        for (row = 0; row < 7; ++row) {
            tile_data[row * 2] = tile_data[row * 2 + 1] = symbols[i][row] << 1;
        }
        set_bkg_data(48 + i, 1, tile_data);
    }
    set_bkg_data(LOCK_PIP_TILE, 3, sidebar);
    set_bkg_data(PAUSE_RAIL_TILE, 4, pause_tiles);
    set_sprite_data(EMITTER_TILE, 1, emitter);
}

void render_init(void) BANKED {
    uint8_t index, row;
    DISPLAY_OFF;
    LCDC_REG = LCDCF_BG8000;
    SCX_REG = 0;
    SCY_REG = 0;
    VBK_REG = 0;
    set_bkg_palette(0, 8, backgrounds);
    static const uint16_t stun_palette[] = {
        RGB(0, 0, 0), RGB(15, 3, 19), RGB(30, 5, 23), RGB(31, 26, 25)
    };
    set_theme_palette(orbit_theme);
    static const uint16_t safe_palette[] = {
        RGB(0, 0, 0), RGB(31, 31, 31), RGB(2, 22, 26), RGB(29, 31, 31)
    };
    set_sprite_palette(3, 1, safe_palette);
    set_sprite_palette(PILOT_STUN_PALETTE, 1, stun_palette);
    memset(tile_data, 0, sizeof(tile_data));
    set_bkg_data(0, 1, tile_data);
    for (index = 0; index < sizeof(glyphs) / sizeof(*glyphs); ++index) {
        for (row = 0; row < 7; ++row) {
            tile_data[row << 1] = glyphs[index][row] << 1;
            tile_data[(row << 1) + 1] = tile_data[row << 1];
        }
        set_bkg_data(FONT_A + index, 1, tile_data);
    }
    for (index = 0; index < 40; ++index) move_sprite(index, 0, 0);
    for (index = 0; index < ORBIT_MAX_ROCKS; ++index) {
        set_sprite_tile(index + ROCK_FIRST_SPRITE, ROCK_TILE + index % ROCK_VARIANTS);
        set_sprite_prop(index + ROCK_FIRST_SPRITE, 1);
    }
    load_ui_tiles();
    set_sprite_tile(BEAM_FIRST_SPRITE, EMITTER_TILE);
    set_sprite_tile(BEAM_FIRST_SPRITE + 1, EMITTER_TILE);
    set_sprite_prop(BEAM_FIRST_SPRITE, 2);
    set_sprite_prop(BEAM_FIRST_SPRITE + 1, 2);
    clear_screen_map(ORBIT_SCREEN_ROWS);
    previous_state = 255;
    previous_level = 255;
    previous_theme = 255;
    previous_seconds = 255;
    previous_stunned = 255;
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
}

void render_frame(uint8_t level, uint8_t seconds, uint8_t state) BANKED {
    if ((state == ORBIT_WIN && !orbit_quick_play) || state == ORBIT_STATS) {
        if (previous_state != state) {
            HIDE_SPRITES;
            DISPLAY_OFF;
            clear_screen_map(ORBIT_SCREEN_ROWS);
            set_bkg_palette(0, 4, backgrounds);
            draw_results(state);
            DISPLAY_ON;
            previous_state = state;
        }
        return;
    }
    if (state == ORBIT_THEMES) {
        if (previous_state != state) {
            HIDE_SPRITES;
            previous_theme_cursor = 255;
        }
        draw_theme_selection();
        previous_state = state;
        return;
    }
    if (previous_state != state) {
        /* The title and theme previews share VRAM with parts of the arena. */
        if (state == ORBIT_PLAY &&
            (previous_state == ORBIT_DIFFICULTY || previous_state == ORBIT_LEVEL_SELECT ||
             previous_theme != orbit_theme)) {
            DISPLAY_OFF;
            clear_screen_map(ORBIT_SCREEN_ROWS);
            set_theme_palette(orbit_theme);
            set_bkg_palette(BACKDROP_PALETTE, 1, backdrop_colors[orbit_theme]);
            if (orbit_theme >= ORBIT_JURASSIC)
                set_bkg_palette(0, 1, accent_colors[orbit_theme - ORBIT_JURASSIC]);
            for (uint8_t i = 0; i < ORBIT_MAX_ROCKS; ++i) set_sprite_prop(i + ROCK_FIRST_SPRITE, 1);
            set_status_palette(orbit_theme);
            if (orbit_theme == ORBIT_CLASSIC) {
                VBK_REG = 1;
                set_sprite_data(ORBIT_PILOT_FIRST_TILE, ORBIT_PILOT_TILE_COUNT, pilot_tiles);
                VBK_REG = 0;
                set_sprite_data(ROCK_TILE, ROCK_VARIANTS, sprite_data);
            } else {
                theme_load_sprites(orbit_theme);
            }
            load_sprite_animation();
            draw_arena_map();
            redraw_arena();
            previous_walls = orbit_wall_count;
            previous_active = orbit_shot.active;
            previous_theme = orbit_theme;
            previous_level = 255;
            previous_seconds = 255;
            previous_stunned = 255;
            pilot_pose = orbit_theme == ORBIT_CLASSIC ? 0 : 8;
            pilot_flip = 0;
            previous_actor_phase = 255;
            draw_status(level, seconds, pilot_status());
            DISPLAY_ON;
        }
        if (state == ORBIT_PAUSED) {
            HIDE_SPRITES;
            previous_pause_choice = 255;
        } else if (state == ORBIT_READY || state == ORBIT_GUIDE) {
            HIDE_SPRITES;
        } else if (state == ORBIT_DIFFICULTY) {
            HIDE_SPRITES;
            previous_run_choice = 255;
        } else if (state == ORBIT_LEVEL_SELECT) {
            HIDE_SPRITES;
            reset_level_selection();
        } else if (state != ORBIT_READY) {
            SHOW_SPRITES;
            if (previous_state != ORBIT_PLAY && previous_state != 255 &&
                previous_state != ORBIT_DIFFICULTY && previous_state != ORBIT_LEVEL_SELECT) {
                draw_arena_map();
            }
        }
        if (state == ORBIT_WIN || state == ORBIT_CLEAR) {
            /* Finish only the last divider before putting the results on top. */
            update_lines();
            redraw_queued_tiles(255);
        }
        draw_overlay(state);
        previous_state = state;
    }
    if (state == ORBIT_PAUSED) {
        draw_pause_selection();
        return;
    }
    if (state == ORBIT_DIFFICULTY) {
        draw_difficulty_selection();
        return;
    }
    if (state == ORBIT_LEVEL_SELECT) {
        draw_level_selection();
        return;
    }
    if (state == ORBIT_READY) {
        draw_home_selection();
        return;
    }
    if (state == ORBIT_GUIDE) {
        SCY_REG = orbit_guide_scroll;
        return;
    }
    draw_status(level, seconds, state == ORBIT_PLAY ? pilot_status() : 0);
    if (state == ORBIT_WIN || state == ORBIT_CLEAR) return;
    update_lines();
    draw_actors(state == ORBIT_PLAY || state == ORBIT_CLEAR || state == ORBIT_RETRY, state == ORBIT_PLAY);
    draw_emitters(state == ORBIT_PLAY);
}
