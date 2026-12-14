#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>
#include "orbit.h"
#include "orbit_title.h"
#include "orbit_pilot.h"

#define FONT_A 1
#define FONT_DIGIT 27
#define LOCK_PIP_TILE 37
#define HORIZONTAL_ICON_TILE 38
#define VERTICAL_ICON_TILE 39
#define PILOT_FIRST_TILE 80
#define PILOT_COMPONENTS 4
#define PILOT_STUN_PALETTE 5
#define ROCK_TILE 41
#define ROCK_VARIANTS 3
#define ROCK_FIRST_SPRITE PILOT_COMPONENTS
#define BEAM_FIRST_SPRITE (ROCK_FIRST_SPRITE + ORBIT_MAX_ROCKS)
#define PAUSE_RAIL_TILE 44
#define PAUSE_SIDE_TILE 45
#define PAUSE_CORNER_TILE 46
#define PAUSE_CURSOR_TILE 47
#define TIMER_TILE 48
#define EMITTER_TILE 53
#define ROCK_ROTATION_TILE 54
#define TITLE_FIRST_TILE 80
#define ARENA_FIRST_TILE 64
#define ARENA_COLUMNS 16
#define ARENA_ROWS 17
#define ARENA_TILE_BANK_ROW 12
#define ARENA_X 2
#define ARENA_Y 1
#define PAUSE_PANEL_X 3
#define PAUSE_PANEL_Y 4
#define PAUSE_PANEL_COLUMNS 14
#define PAUSE_PANEL_ROWS 11
#define PAUSE_PALETTE 7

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
static const uint16_t sector_rails[][4] = {
    {RGB(0, 0, 0), RGB(3, 13, 16), RGB(31, 3, 25), RGB(3, 31, 30)},
    {RGB(0, 0, 0), RGB(4, 13, 8), RGB(31, 3, 25), RGB(13, 31, 9)},
    {RGB(0, 0, 0), RGB(15, 8, 3), RGB(31, 3, 25), RGB(31, 22, 7)}
};
static const uint16_t sector_interiors[][4] = {
    {RGB(0, 0, 0), RGB(2, 4, 7), RGB(31, 3, 25), RGB(3, 31, 30)},
    {RGB(0, 0, 0), RGB(2, 6, 4), RGB(31, 3, 25), RGB(13, 31, 9)},
    {RGB(0, 0, 0), RGB(6, 4, 2), RGB(31, 3, 25), RGB(31, 22, 7)}
};
static const uint16_t objects[] = {
    /* Cobalt underside, teal glazing, and an ivory hull. */
    RGB(0, 0, 0), RGB(4, 9, 15), RGB(2, 26, 29), RGB(31, 31, 26),
    /* Rock crevices, body, and sunlit facets. */
    RGB(0, 0, 0), RGB(15, 6, 7), RGB(26, 15, 11), RGB(31, 26, 17),
    RGB(0, 0, 0), RGB(12, 2, 15), RGB(31, 4, 24), RGB(31, 28, 30)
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
    PIXELS(0,0,0,3,3,0,0,0),
    PIXELS(0,0,3,3,2,2,0,0),
    PIXELS(0,3,2,1,1,2,1,0),
    PIXELS(0,3,2,1,2,3,1,0),
    PIXELS(0,2,2,2,3,2,1,0),
    PIXELS(0,1,2,3,2,1,1,0),
    PIXELS(0,0,1,2,1,1,0,0),
    PIXELS(0,0,0,1,0,0,0,0),

    PIXELS(0,0,3,3,0,0,0,0),
    PIXELS(0,3,2,2,3,2,0,0),
    PIXELS(0,2,3,2,1,3,1,0),
    PIXELS(0,3,2,1,1,2,1,0),
    PIXELS(0,2,2,2,2,3,1,0),
    PIXELS(0,0,2,3,2,1,0,0),
    PIXELS(0,0,0,1,1,1,0,0),
    PIXELS(0,0,0,0,0,0,0,0),

    PIXELS(0,0,0,0,3,0,0,0),
    PIXELS(0,0,3,3,2,2,0,0),
    PIXELS(0,3,3,2,3,1,0,0),
    PIXELS(0,2,1,2,3,2,1,0),
    PIXELS(0,2,1,1,2,2,1,0),
    PIXELS(0,0,2,2,3,1,1,0),
    PIXELS(0,0,0,1,2,1,0,0),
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
static uint8_t previous_state;
static uint8_t previous_seconds;
static uint8_t previous_level;
static uint8_t previous_locked;
static uint8_t previous_targets;
static uint8_t previous_sector;
static uint8_t lock_wall_count;
static uint8_t previous_stunned;
static uint8_t previous_pause_choice;
static uint8_t previous_difficulty;
static uint8_t animation_clock;
static int16_t previous_ship_x, previous_ship_y;
static uint8_t pilot_pose, pilot_flip;
static uint8_t tile_data[16];
static uint8_t map_tiles[20];
static uint8_t map_palette[20];

/* The top twelve arena tile rows occupy bank zero above the font and sprites.
 * The final five occupy bank one. Each tile can be redrawn pixel by pixel. */
static uint8_t arena_tile(uint8_t x, uint8_t y) {
    if (y < ARENA_TILE_BANK_ROW) return ARENA_FIRST_TILE + (y << 4) + x;
    return ((y - ARENA_TILE_BANK_ROW) << 4) + x;
}

static void draw_arena_map(void) {
    uint8_t x, y;
    for (y = 0; y < ARENA_ROWS; ++y) {
        for (x = 0; x < ARENA_COLUMNS; ++x) {
            map_tiles[x] = arena_tile(x, y);
            uint8_t interior = x && x + 1 < ARENA_COLUMNS && y && y + 1 < ARENA_ROWS;
            map_palette[x] = (y < ARENA_TILE_BANK_ROW ? 0 : 8) | (interior ? 6 : 0);
        }
        set_bkg_tiles(ARENA_X, y + ARENA_Y, ARENA_COLUMNS, 1, map_tiles);
        set_bkg_attributes(ARENA_X, y + ARENA_Y, ARENA_COLUMNS, 1, map_palette);
    }
}

static void write_text(uint8_t x, uint8_t y, const char *message, uint8_t palette) {
    uint8_t n = 0;
    char character;
    while ((character = *message++)) {
        uint8_t tile = 0;
        if (character >= 'A' && character <= 'Z') tile = FONT_A + character - 'A';
        if (character >= '0' && character <= '9') tile = FONT_DIGIT + character - '0';
        if (character == '>') tile = PAUSE_CURSOR_TILE;
        map_tiles[n] = tile;
        map_palette[n++] = palette;
    }
    set_bkg_tiles(x, y, n, 1, map_tiles);
    set_bkg_attributes(x, y, n, 1, map_palette);
}

static void paint(const OrbitWall *wall, uint8_t x, uint8_t y, uint8_t color) {
    uint8_t start, end, pixel, mask;
    uint8_t along = wall->vertical ? y : x;
    uint8_t across = wall->vertical ? x : y;
    if (wall->fixed < across || wall->fixed > across + 7 ||
        wall->hi < along || wall->lo > along + 7) return;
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
}

static void paint_star(uint8_t x, uint8_t y) {
    uint8_t hash;
    if (x <= ARENA_X || x >= ARENA_X + ARENA_COLUMNS - 1 ||
        y <= ARENA_Y || y >= ARENA_Y + ARENA_ROWS - 1) return;
    hash = (uint8_t)(x * 67u) ^ (uint8_t)(y * 101u);
    hash ^= hash >> 3;
    if ((hash & 7u) == 0) {
        uint8_t row = (hash >> 3) & 7u;
        uint8_t point = 0x80u >> ((hash >> 5) ^ (y & 7u));
        tile_data[row << 1] = point;
    }
}

static void redraw_tile(uint8_t x, uint8_t y) {
    uint8_t index;
    uint8_t tile_x = x << 3;
    uint8_t tile_y = y << 3;
    memset(tile_data, 0, sizeof(tile_data));
    paint_star(x, y);
    if (orbit_shot.active) paint(&orbit_shot.wall, tile_x, tile_y, 2);
    for (index = 0; index < orbit_wall_count; ++index) {
        paint(&orbit_walls[index], tile_x, tile_y, 3);
    }
    if (x == ARENA_X || x == ARENA_X + ARENA_COLUMNS - 1 ||
        y == ARENA_Y || y == ARENA_Y + ARENA_ROWS - 1) {
        for (index = 0; index != 4; ++index) paint(&borders[index], tile_x, tile_y, 1);
        if ((x == ARENA_X || x == ARENA_X + ARENA_COLUMNS - 1) &&
            (y <= ARENA_Y + 1 || y >= ARENA_Y + ARENA_ROWS - 2)) {
            for (index = 0; index != 8; ++index) paint(&corner_marks[index], tile_x, tile_y, 3);
        } else if ((x <= ARENA_X + 1 || x >= ARENA_X + ARENA_COLUMNS - 2) &&
                   (y == ARENA_Y || y == ARENA_Y + ARENA_ROWS - 1)) {
            for (index = 0; index != 4; ++index) paint(&corner_marks[index], tile_x, tile_y, 3);
        }
    }
    x -= ARENA_X;
    y -= ARENA_Y;
    VBK_REG = y >= ARENA_TILE_BANK_ROW;
    set_bkg_data(arena_tile(x, y), 1, tile_data);
    VBK_REG = 0;
}

static void redraw_span(uint8_t vertical, uint8_t fixed, uint8_t lo, uint8_t hi) {
    uint8_t along;
    fixed >>= 3;
    hi >>= 3;
    for (along = lo >> 3; along <= hi; ++along) {
        if (vertical) redraw_tile(fixed, along);
        else redraw_tile(along, fixed);
    }
}

static void redraw_arena(void) {
    uint8_t x, y;
    for (y = ARENA_Y; y < ARENA_Y + ARENA_ROWS; ++y) {
        for (x = ARENA_X; x < ARENA_X + ARENA_COLUMNS; ++x) redraw_tile(x, y);
    }
}

static void update_lines(void) {
    if (orbit_wall_count < previous_walls) {
        DISPLAY_OFF;
        redraw_arena();
        DISPLAY_ON;
    } else if (orbit_wall_count > previous_walls) {
        const OrbitWall *wall = &orbit_walls[orbit_wall_count - 1];
        redraw_span(wall->vertical, wall->fixed, wall->lo, wall->hi);
    } else if (orbit_shot.active) {
        const OrbitWall *wall = &orbit_shot.wall;
        if (!previous_active || wall->fixed != previous_shot.fixed ||
            wall->vertical != previous_shot.vertical) {
            if (previous_active) {
                redraw_span(previous_shot.vertical, previous_shot.fixed,
                            previous_shot.lo, previous_shot.hi);
            }
            redraw_span(wall->vertical, wall->fixed, wall->lo, wall->hi);
        } else {
            if (wall->lo != previous_shot.lo) {
                redraw_span(wall->vertical, wall->fixed, wall->lo, previous_shot.lo);
            }
            if (wall->hi != previous_shot.hi) {
                redraw_span(wall->vertical, wall->fixed, previous_shot.hi, wall->hi);
            }
        }
    } else if (previous_active) {
        redraw_span(previous_shot.vertical, previous_shot.fixed, previous_shot.lo, previous_shot.hi);
    }
    previous_active = orbit_shot.active;
    previous_shot = orbit_shot.wall;
    previous_walls = orbit_wall_count;
}

static void clear_screen_map(void) {
    uint8_t row;
    memset(map_tiles, 0, sizeof(map_tiles));
    memset(map_palette, 0, sizeof(map_palette));
    for (row = 0; row < 18; ++row) {
        set_bkg_tiles(0, row, 20, 1, map_tiles);
        set_bkg_attributes(0, row, 20, 1, map_palette);
    }
}

static void draw_title(void) {
    uint8_t row;
    DISPLAY_OFF;
    VBK_REG = 1;
    set_bkg_data(TITLE_FIRST_TILE, TITLE_TILE_COUNT, title_tiles);
    VBK_REG = 0;
    clear_screen_map();
    memset(map_palette, 8 | 4, ARENA_COLUMNS);
    for (row = 0; row < 15; ++row) {
        set_bkg_tiles(2, row + 1, ARENA_COLUMNS, 1, &title_map[row << 4]);
        set_bkg_attributes(2, row + 1, ARENA_COLUMNS, 1, map_palette);
    }
    write_text(3, 17, "A HORIZ B VERT", 1);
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
    if (orbit_pause_choice == previous_pause_choice) return;
    previous_pause_choice = orbit_pause_choice;
    if (orbit_pause_choice == 0) {
        write_text(4, 8, ">CONTINUE   ", 3);
        write_text(4, 10, " HOME SCREEN", PAUSE_PALETTE);
    } else {
        write_text(4, 8, " CONTINUE   ", PAUSE_PALETTE);
        write_text(4, 10, ">HOME SCREEN", 3);
    }
}

static void draw_difficulty_selection(void) {
    static const char names[][12] = {
        "EASY       ", "MEDIUM     ", "HARD       "
    };
    static const char *const captions[] = {
        " MORE ROCKS ", "SPEED BUILDS", "FASTEST RAMP"
    };
    char label[13];
    uint8_t row;
    if (orbit_difficulty == previous_difficulty) return;
    previous_difficulty = orbit_difficulty;
    for (row = ORBIT_EASY; row <= ORBIT_HARD; ++row) {
        uint8_t selected = row == orbit_difficulty;
        label[0] = selected ? '>' : ' ';
        memcpy(label + 1, names[row], sizeof(names[0]));
        write_text(4, 7 + row, label, selected ? 3 : PAUSE_PALETTE);
    }
    write_text(4, 11, captions[orbit_difficulty], PAUSE_PALETTE);
}

static void draw_overlay(uint8_t state) {
    switch (state) {
        case ORBIT_READY: draw_title(); break;
        case ORBIT_PAUSED:
            draw_menu_frame();
            write_text(7, 6, "PAUSED", PAUSE_PALETTE);
            write_text(4, 12, "A OK  B BACK", PAUSE_PALETTE);
            break;
        case ORBIT_DIFFICULTY:
            clear_screen_map();
            draw_menu_frame();
            write_text(5, 5, "DIFFICULTY", 3);
            write_text(4, 13, "A OK  B BACK", PAUSE_PALETTE);
            break;
        case ORBIT_CLEAR: write_text(4, 9, "SECTOR CLEAR", 3); break;
        case ORBIT_RETRY: write_text(6, 9, "TIME UP", 2); break;
        case ORBIT_WIN:
            write_text(4, 7, "FIELD SECURE", 3);
            write_text(4, 11, "PRESS START", 1);
            break;
    }
}

static void draw_controls(void) {
    uint8_t tile;
    uint8_t palette = 3;
    write_text(18, 5, "A", 1);
    tile = HORIZONTAL_ICON_TILE;
    set_bkg_tiles(18, 6, 1, 1, &tile);
    set_bkg_attributes(18, 6, 1, 1, &palette);
    write_text(18, 10, "B", 1);
    tile = VERTICAL_ICON_TILE;
    set_bkg_tiles(18, 11, 1, 1, &tile);
    set_bkg_attributes(18, 11, 1, 1, &palette);
}

static void draw_containment(uint8_t level) {
    uint8_t i, j, locked = 0;
    uint8_t targets = orbit_rock_count;
    uint8_t sector = level > 7 ? 2 : level > 3 ? 1 : 0;
    if (sector != previous_sector) {
        set_bkg_palette(0, 1, sector_rails[sector]);
        set_bkg_palette(6, 1, sector_interiors[sector]);
        previous_sector = sector;
    }
    if (lock_wall_count == orbit_wall_count && previous_targets == targets) return;
    lock_wall_count = orbit_wall_count;
    for (i = 0; i < targets; ++i) {
        for (j = 0; j < targets; ++j) {
            if (i != j && orbit_rocks[i].room == orbit_rocks[j].room) break;
        }
        if (j == targets) ++locked;
    }
    if (locked == previous_locked && targets == previous_targets) return;
    previous_locked = locked;
    previous_targets = targets;
    for (i = 0; i < ORBIT_MAX_ROCKS; ++i) {
        uint8_t tile = i < targets ? LOCK_PIP_TILE : 0;
        uint8_t palette = i < locked ? 3 : 5;
        set_bkg_tiles(1, i + 3, 1, 1, &tile);
        set_bkg_attributes(1, i + 3, 1, 1, &palette);
    }
}

static void draw_status(uint8_t level, uint8_t seconds, uint8_t stunned) {
    char level_text[] = "LV 00";
    char time_text[] = "00 SEC";
    if (previous_level != level) {
        level_text[3] += level / 10;
        level_text[4] += level % 10;
        write_text(2, 0, level_text, 1);
    }
    if (previous_seconds != seconds) {
        time_text[0] += seconds / 10;
        time_text[1] += seconds % 10;
        write_text(12, 0, time_text, seconds <= 10 ? 2 : 1);
    }
    if (stunned) {
        if (previous_stunned != stunned) write_text(8, 0, "STUN", 2);
    } else if (previous_stunned || previous_seconds != seconds) {
        uint8_t index, units = ((uint8_t)(seconds << 2) + 14u) / 15u;
        for (index = 0; index < 4; ++index) {
            uint8_t filled = units > 4 ? 4 : units;
            map_tiles[index] = TIMER_TILE + filled;
            map_palette[index] = seconds <= 10 ? 2 : 3;
            units -= filled;
        }
        set_bkg_tiles(8, 0, 4, 1, map_tiles);
        set_bkg_attributes(8, 0, 4, 1, map_palette);
    }
    previous_level = level;
    previous_seconds = seconds;
    previous_stunned = stunned;
}

static void draw_pilot(uint8_t visible, uint8_t moving) {
    uint8_t tile, prop, component, mirror, thrust = 0;
    uint8_t x = (uint8_t)(orbit_ship_x >> ORBIT_FP_SHIFT);
    uint8_t y = (uint8_t)(orbit_ship_y >> ORBIT_FP_SHIFT) + 8;
    int16_t dx = orbit_ship_x - previous_ship_x;
    int16_t dy = orbit_ship_y - previous_ship_y;

    if (moving && (dx || dy)) {
        thrust = (animation_clock & 3) != 0;
        if (dx && dy) {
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

    if (!visible || (orbit_stun && !(orbit_stun & 8))) {
        for (component = 0; component < PILOT_COMPONENTS; ++component) {
            move_sprite(component, 0, 0);
        }
        return;
    }

    tile = PILOT_FIRST_TILE + pilot_pose + (thrust ? 4u : 0u);
    prop = S_BANK | pilot_flip | (orbit_stun ? PILOT_STUN_PALETTE : 0);
    /* Hardware flips each tile independently, so mirror the quadrant order too. */
    mirror = ((pilot_flip & S_FLIPX) ? 1u : 0u) | ((pilot_flip & S_FLIPY) ? 2u : 0u);
    for (component = 0; component < PILOT_COMPONENTS; ++component) {
        set_sprite_tile(component, tile + (component ^ mirror));
        set_sprite_prop(component, prop);
        move_sprite(component, x + ((component & 1u) ? 8u : 0u),
                    y + ((component & 2u) ? 8u : 0u));
    }
}

static void draw_actors(uint8_t visible, uint8_t moving) {
    uint8_t index;
    uint8_t phase, variant, tile;
    if (moving) ++animation_clock;
    draw_pilot(visible, moving);
    for (index = 0; index < ORBIT_MAX_ROCKS; ++index) {
        if (visible && index < orbit_rock_count) {
            variant = index % ROCK_VARIANTS;
            phase = ((animation_clock + (index << 3)) >> 4) & 3;
            if (index & 1) phase = (4 - phase) & 3;
            tile = phase == 0 ? ROCK_TILE + variant :
                ROCK_ROTATION_TILE + (phase - 1) * ROCK_VARIANTS + variant;
            set_sprite_tile(index + ROCK_FIRST_SPRITE, tile);
            move_sprite(index + ROCK_FIRST_SPRITE,
                        (orbit_rocks[index].x >> ORBIT_FP_SHIFT) + 4,
                        (orbit_rocks[index].y >> ORBIT_FP_SHIFT) + 12);
        } else {
            move_sprite(index + ROCK_FIRST_SPRITE, 0, 0);
        }
    }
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
        memcpy(pixels, &sprite_data[rock << 4], 16);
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
    uint8_t filled;
    for (filled = 0; filled <= 4; ++filled) {
        uint8_t mask = filled ? (0xff << (8 - (filled << 1))) & 0xaa : 0;
        memset(tile_data, 0, sizeof(tile_data));
        tile_data[6] = tile_data[7] = mask;
        tile_data[8] = tile_data[9] = mask;
        set_bkg_data(TIMER_TILE + filled, 1, tile_data);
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
    set_sprite_palette(0, 3, objects);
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
    set_sprite_data(ROCK_TILE, ROCK_VARIANTS, sprite_data);
    load_sprite_animation();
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
    clear_screen_map();
    draw_arena_map();
    redraw_arena();
    previous_state = 255;
    previous_level = 255;
    previous_sector = 255;
    previous_targets = 255;
    lock_wall_count = 255;
    previous_seconds = 255;
    previous_stunned = 255;
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
}

void render_frame(uint8_t level, uint8_t seconds, uint8_t state) BANKED {
    if (previous_state != state) {
        /* Restore map entries covered by a status message before resuming. */
        if (state == ORBIT_PLAY && (previous_state == ORBIT_READY || previous_state == ORBIT_DIFFICULTY)) {
            clear_screen_map();
            /* The title and pilot use the same bank-one tile slots. */
            VBK_REG = 1;
            set_sprite_data(PILOT_FIRST_TILE, ORBIT_PILOT_TILE_COUNT, pilot_tiles);
            VBK_REG = 0;
            draw_controls();
            previous_level = 255;
            previous_targets = 255;
            previous_seconds = 255;
            previous_stunned = 255;
        }
        if (state == ORBIT_PAUSED) {
            HIDE_SPRITES;
            previous_pause_choice = 255;
        } else if (state == ORBIT_DIFFICULTY) {
            HIDE_SPRITES;
            previous_difficulty = 255;
        } else if (state != ORBIT_READY) {
            SHOW_SPRITES;
            if (previous_state != ORBIT_PLAY && previous_state != 255) draw_arena_map();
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
    if (state != ORBIT_READY) {
        draw_status(level, seconds, orbit_stun != 0 && state == ORBIT_PLAY);
        draw_containment(level);
    }
    update_lines();
    draw_actors(state == ORBIT_PLAY || state == ORBIT_CLEAR || state == ORBIT_RETRY, state == ORBIT_PLAY);
    draw_emitters(state == ORBIT_PLAY);
}
