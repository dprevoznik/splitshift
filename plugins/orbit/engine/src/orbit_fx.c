#pragma bank 255
#include <gb/cgb.h>
#include "orbit.h"

#define SHATTER_SPRITE 20
#define STUN_SPRITE 23
#define LOCK_FIRST_SPRITE 26
#define LOCK_TILE 250
#define LOCK_PALETTE 4
#define LOCK_FRAMES 26
#define FLASH_FIRST_SPRITE 30
#define FLASH_FRAMES 10
#define FX_FIRST_TILE 246
#define SHATTER_PALETTE 6
#define RIPPLE_TILE 253
#define STUN_PALETTE 7
#define SHATTER_FRAMES 12
#define STUN_FX_FRAMES 16

typedef struct {
    uint8_t x, y;
    uint8_t remaining;
} Burst;

static Burst shatter, stun;
static uint8_t flash_frames, committed_walls;
static uint8_t shatter_vertical;
static uint8_t lock_frames[2];
static OrbitRoom lock_room[2];

static const uint16_t fx_palettes[] = {
    RGB(0, 0, 0), RGB(18, 3, 10), RGB(31, 8, 21), RGB(31, 28, 30),
    RGB(0, 0, 0), RGB(16, 7, 2), RGB(31, 17, 4), RGB(31, 31, 20)
};

/* 8x8 tiles centered on the impact point. Each row stores the two bitplanes. */
static const uint8_t fx_tiles[] = {
    /* White flash with magenta falloff. */
    0,0, 0,8, 8,8, 0x14,0x3e, 8,8, 0,8, 0,0, 0,0,
    /* Fresh spark. */
    0,0, 0,0, 0,8, 8,0x1c, 0,8, 0,0, 0,0, 0,0,
    /* Fading ember. */
    0,0, 0,0, 0,0, 8,0, 0,0, 0,0, 0,0, 0,0,
    /* Short, jagged arc. */
    0,0, 0,0, 0x10,0x10, 8,0x18, 0x10,0x18, 0,0x10, 0,0, 0,0
};

/* Two widening water rings and a falling drop. Reuse the shatter OAM slots. */
static const uint8_t pond_tiles[] = {
    0,0, 0,0, 0,0, 0,0x18, 0x24,0x24, 0,0x18, 0,0, 0,0,
    0,0, 0,0, 0x3c,0, 0,0x42, 0x81,0, 0,0x42, 0x3c,0, 0,0,
    0,0, 0,0, 0,8, 8,0x18, 0,0x18, 0,0, 0,0, 0,0
};

static const int8_t orbit_x[] = {9,8,6,3,0,-3,-6,-8,-9,-8,-6,-3,0,3,6,8};
static const int8_t orbit_y[] = {0,3,6,8,9,8,6,3,0,-3,-6,-8,-9,-8,-6,-3};

static void draw_mote(uint8_t slot, uint8_t tile, int16_t x, int16_t y) {
    if (x < ORBIT_LEFT || x > ORBIT_RIGHT || y < ORBIT_TOP || y > ORBIT_BOTTOM) {
        move_sprite(slot, 0, 0);
        return;
    }
    set_sprite_tile(slot, tile);
    move_sprite(slot, (uint8_t)x + 4, (uint8_t)y + 13);
}

static void hide_burst(uint8_t first) {
    move_sprite(first, 0, 0);
    move_sprite(first + 1, 0, 0);
    move_sprite(first + 2, 0, 0);
}

void fx_init(void) BANKED {
    static const uint8_t lock_tile[] = {
        0,0, 0x7c,0x7c, 0x40,0x40, 0x40,0x40,
        0x40,0x40, 0x40,0x40, 0,0, 0,0
    };
    static const uint16_t lock_palette[] = {
        RGB(0, 0, 0), RGB(7, 15, 16), RGB(16, 25, 25), RGB(26, 31, 31)
    };
    uint8_t index;
    VBK_REG = 1;
    set_sprite_data(RIPPLE_TILE, 3, pond_tiles);
    set_sprite_data(FX_FIRST_TILE, 4, fx_tiles);
    set_sprite_data(LOCK_TILE, 1, lock_tile);
    VBK_REG = 0;
    set_sprite_palette(LOCK_PALETTE, 1, lock_palette);
    set_sprite_palette(SHATTER_PALETTE, 2, fx_palettes);
    for (index = 0; index < 3; ++index) {
        set_sprite_prop(SHATTER_SPRITE + index, S_BANK | SHATTER_PALETTE);
        set_sprite_prop(STUN_SPRITE + index, S_BANK | STUN_PALETTE);
    }
    for (index = 0; index < 4; ++index) {
        uint8_t flip = (index & 1) ? S_FLIPX | S_FLIPY : 0;
        set_sprite_prop(LOCK_FIRST_SPRITE + index, S_BANK | LOCK_PALETTE | flip);
    }
    set_sprite_prop(FLASH_FIRST_SPRITE, S_BANK | LOCK_PALETTE);
    set_sprite_prop(FLASH_FIRST_SPRITE + 1, S_BANK | LOCK_PALETTE);
    fx_clear();
}

void fx_clear(void) BANKED {
    uint8_t index;
    committed_walls = flash_frames = 0;
    move_sprite(FLASH_FIRST_SPRITE, 0, 0);
    move_sprite(FLASH_FIRST_SPRITE + 1, 0, 0);
    lock_frames[0] = lock_frames[1] = 0;
    for (index = 0; index < 4; ++index) move_sprite(LOCK_FIRST_SPRITE + index, 0, 0);
    shatter.remaining = 0;
    stun.remaining = 0;
    hide_burst(SHATTER_SPRITE);
    hide_burst(STUN_SPRITE);
}

void fx_wall_break(uint8_t x, uint8_t y, uint8_t vertical) BANKED {
    uint8_t slot;
    uint8_t palette = orbit_theme == ORBIT_POND ? LOCK_PALETTE : SHATTER_PALETTE;
    for (slot = 0; slot < 3; ++slot) set_sprite_prop(SHATTER_SPRITE + slot, S_BANK | palette);
    shatter.x = x;
    shatter.y = y;
    shatter.remaining = SHATTER_FRAMES;
    shatter_vertical = vertical;
}

void fx_ship_stun(uint8_t x, uint8_t y) BANKED {
    stun.x = x;
    stun.y = y;
    stun.remaining = STUN_FX_FRAMES;
}

static void draw_shatter(void) {
    uint8_t age = SHATTER_FRAMES - shatter.remaining;
    int8_t spread = (int8_t)(age + 2);
    int8_t lift = (int8_t)((age >> 1) + 2);
    int8_t dx = shatter_vertical ? lift : spread;
    int8_t dy = shatter_vertical ? spread : lift;
    uint8_t tile = FX_FIRST_TILE + (age < 7 ? 1 : 2);

    if (orbit_theme == ORBIT_POND) {
        static const int8_t height[] = {0, 3, 5, 6, 7, 7, 6, 5, 3, 0, 0, 0};
        int16_t y = (int16_t)shatter.y - height[age];
        tile = age < 9 ? RIPPLE_TILE + 2 : RIPPLE_TILE;
        draw_mote(SHATTER_SPRITE, RIPPLE_TILE + (age >= 4), shatter.x, shatter.y);
        draw_mote(SHATTER_SPRITE + 1, tile, (int16_t)shatter.x + lift, y);
        draw_mote(SHATTER_SPRITE + 2, tile, (int16_t)shatter.x - lift, y);
        if (--shatter.remaining == 0) hide_burst(SHATTER_SPRITE);
        return;
    }
    if (age < 3) {
        draw_mote(SHATTER_SPRITE, FX_FIRST_TILE, shatter.x, shatter.y);
    } else {
        move_sprite(SHATTER_SPRITE, 0, 0);
    }
    draw_mote(SHATTER_SPRITE + 1, tile, (int16_t)shatter.x + dx, (int16_t)shatter.y - dy);
    draw_mote(SHATTER_SPRITE + 2, tile, (int16_t)shatter.x - dx, (int16_t)shatter.y + dy);
    if (--shatter.remaining == 0) hide_burst(SHATTER_SPRITE);
}

static void draw_stun(void) {
    uint8_t age = STUN_FX_FRAMES - stun.remaining;
    uint8_t tile = FX_FIRST_TILE + (age < 8 ? 3 : 2);
    uint8_t index, phase = age;

    for (index = 0; index < 3; ++index) {
        draw_mote(STUN_SPRITE + index, tile,
            (int16_t)stun.x + orbit_x[phase], (int16_t)stun.y + orbit_y[phase]);
        phase = (phase + 5) & 15;
    }
    if (--stun.remaining == 0) hide_burst(STUN_SPRITE);
}

void fx_room_lock(uint8_t room, uint8_t slot) BANKED {
    lock_room[slot] = orbit_rooms[room];
    lock_frames[slot] = LOCK_FRAMES;
}

static void draw_lock(uint8_t index) {
    const OrbitRoom *room = &lock_room[index];
    uint8_t slot = LOCK_FIRST_SPRITE + (index << 1);
    uint8_t remaining = --lock_frames[index];
    if (remaining > 17 || (remaining && remaining < 13)) {
        draw_mote(slot, LOCK_TILE, room->left + 4, room->top + 4);
        draw_mote(slot + 1, LOCK_TILE, room->right - 4, room->bottom - 4);
    } else {
        move_sprite(slot, 0, 0);
        move_sprite(slot + 1, 0, 0);
    }
}

/* A pair of glints sweeps inward along the newest solid divider. */
static void draw_flash(void) {
    const OrbitWall *wall = &orbit_walls[committed_walls - 1];
    uint8_t distance = ((uint16_t)(wall->hi - wall->lo) * (FLASH_FRAMES - flash_frames)) / (2 * FLASH_FRAMES);
    uint8_t low = wall->lo + distance;
    uint8_t high = wall->hi - distance;
    if (--flash_frames == 0) {
        move_sprite(FLASH_FIRST_SPRITE, 0, 0);
        move_sprite(FLASH_FIRST_SPRITE + 1, 0, 0);
    } else if (wall->vertical) {
        draw_mote(FLASH_FIRST_SPRITE, FX_FIRST_TILE, wall->fixed, low);
        draw_mote(FLASH_FIRST_SPRITE + 1, FX_FIRST_TILE, wall->fixed, high);
    } else {
        draw_mote(FLASH_FIRST_SPRITE, FX_FIRST_TILE, low, wall->fixed);
        draw_mote(FLASH_FIRST_SPRITE + 1, FX_FIRST_TILE, high, wall->fixed);
    }
}

void fx_frame(void) BANKED {
    if (orbit_wall_count > committed_walls) {
        committed_walls = orbit_wall_count;
        flash_frames = FLASH_FRAMES;
    }
    if (flash_frames) draw_flash();
    if (shatter.remaining) draw_shatter();
    if (stun.remaining) draw_stun();
    if (lock_frames[0]) draw_lock(0);
    if (lock_frames[1]) draw_lock(1);
}
