#pragma bank 255
#include <gb/gb.h>
#include "orbit.h"

#define SHIP_SPEED 34
#define SHIP_DIAGONAL_SPEED 24
#define SHIP_RADIUS 3
#define STUN_RECOVERY_FRAMES 60
#define CONTACT_DISTANCE (ORBIT_RADIUS * 2)
#define MAX_ROCK_COMPONENT 76
#define BASE_ROCK_SPEED 14
#define SPAWN_INSET 8
#define SPAWN_SHIP_CLEARANCE 18

OrbitRock orbit_rocks[ORBIT_MAX_ROCKS];
uint8_t orbit_rock_count;
int16_t orbit_ship_x, orbit_ship_y;
uint8_t orbit_stun;
static uint8_t recovery_frames;

static uint8_t rock_x[ORBIT_MAX_ROCKS], rock_y[ORBIT_MAX_ROCKS];
static uint16_t random_state;
static uint8_t opening_ready = 1;
static const uint8_t squares[] = {0, 1, 4, 9, 16, 25, 36};

static uint8_t random_byte(void) {
    random_state ^= random_state << 7;
    random_state ^= random_state >> 9;
    random_state ^= random_state << 8;
    return (uint8_t)random_state;
}

static uint8_t distance(uint8_t a, uint8_t b) {
    return a > b ? a - b : b - a;
}

static uint8_t spawn_clear(uint8_t x, uint8_t y, uint8_t count) {
    uint8_t i;
    if (distance(x, orbit_ship_x >> ORBIT_FP_SHIFT) < SPAWN_SHIP_CLEARANCE &&
        distance(y, orbit_ship_y >> ORBIT_FP_SHIFT) < SPAWN_SHIP_CLEARANCE) {
        return 0;
    }
    for (i = 0; i < count; ++i) {
        if (distance(x, rock_x[i]) < 10 && distance(y, rock_y[i]) < 10) {
            return 0;
        }
    }
    return 1;
}

static int16_t heading_velocity(uint8_t heading, uint8_t difficulty) {
    uint8_t easy = (BASE_ROCK_SPEED * heading + 8) >> 4;
    /* Round the scaled component to the nearest 1/32 pixel per tick. */
    return difficulty == ORBIT_HARD ? (easy * 5 + 1) / 2 : easy * 2;
}

static void spawn_rock(uint8_t index, uint8_t difficulty) {
    static const uint8_t headings[][2] = {{16, 0}, {15, 6}, {11, 11}, {6, 15}, {0, 16}};
    OrbitRock *rock = &orbit_rocks[index];
    uint8_t attempt, x, y, heading, signs;

    for (attempt = 0; attempt < 64; ++attempt) {
        x = ORBIT_LEFT + (random_byte() & 127);
        y = ORBIT_TOP + (random_byte() & 127);
        if (x >= ORBIT_LEFT + SPAWN_INSET && x <= ORBIT_RIGHT - SPAWN_INSET &&
            y >= ORBIT_TOP + SPAWN_INSET && y <= ORBIT_BOTTOM - SPAWN_INSET &&
            spawn_clear(x, y, index)) {
            break;
        }
    }
    if (attempt == 64) {
        // A spaced grid guarantees a valid position even after many rejected samples.
        for (attempt = 0; attempt < 100; ++attempt) {
            x = ORBIT_LEFT + SPAWN_INSET + (attempt % 10) * 12;
            y = ORBIT_TOP + SPAWN_INSET + (attempt / 10) * 12;
            if (spawn_clear(x, y, index)) break;
        }
    }
    rock_x[index] = x;
    rock_y[index] = y;
    rock->x = (int16_t)x * ORBIT_FP;
    rock->y = (int16_t)y * ORBIT_FP;
    rock->room = 0;
    signs = random_byte();
    // Use all five first-quadrant headings, then reflect it into any quadrant.
    heading = random_byte() % 5;
    rock->vx = heading_velocity(headings[heading][0], difficulty);
    rock->vy = heading_velocity(headings[heading][1], difficulty);
    if (signs & 1) rock->vx = -rock->vx;
    if (signs & 2) rock->vy = -rock->vy;
}

void motion_reset(uint8_t level, uint16_t seed, uint8_t difficulty) BANKED {
    uint8_t i;
    if (level >= ORBIT_MAX_ROCKS) level = ORBIT_MAX_ROCKS - 1;
    orbit_rock_count = level + 1;
    orbit_ship_x = (ORBIT_LEFT + ORBIT_RIGHT) * (ORBIT_FP / 2);
    orbit_ship_y = (ORBIT_TOP + ORBIT_BOTTOM) * (ORBIT_FP / 2);
    orbit_stun = 0;
    recovery_frames = 0;
    random_state = seed ? seed : 1;
    for (i = 0; i < orbit_rock_count; ++i) spawn_rock(i, difficulty);
    if (opening_ready && level == 1 && difficulty == ORBIT_EASY) {
        /* The title also seeds the simulation. On the first live attempt, place
         * the two rocks diagonally apart so either button teaches a clean cut. */
        orbit_rocks[0].x = 48 * ORBIT_FP;
        orbit_rocks[0].y = 47 * ORBIT_FP;
        orbit_rocks[0].vx = 22;
        orbit_rocks[0].vy = 16;
        orbit_rocks[1].x = 111 * ORBIT_FP;
        orbit_rocks[1].y = 109 * ORBIT_FP;
        orbit_rocks[1].vx = -22;
        orbit_rocks[1].vy = -16;
    }
}

static int16_t bounce(int16_t position, int16_t *velocity, int16_t low, uint16_t span) {
    int16_t offset;
    if (!span) return low;
    offset = position - low + *velocity;
    // A narrow room can contain more than one reflection in a single frame.
    while ((uint16_t)offset > span) {
        offset = (offset < 0) ? -offset : (int16_t)(2u * span - offset);
        *velocity = -*velocity;
    }
    return low + offset;
}

static int16_t cap_component(int16_t component) {
    if (component > MAX_ROCK_COMPONENT) return MAX_ROCK_COMPONENT;
    if (component < -MAX_ROCK_COMPONENT) return -MAX_ROCK_COMPONENT;
    return component;
}

static void bounce_pair(OrbitRock *a, OrbitRock *b, int8_t dx, int8_t dy,
                        uint8_t abs_x, uint8_t abs_y) {
    int16_t delta_x = a->vx - b->vx;
    int16_t delta_y = a->vy - b->vy;
    int16_t impulse;

    // Approximate the contact normal by an axis or diagonal. Exchanging
    // normal velocities gives an equal-mass bounce without division by distance.
    if (abs_x > 2 * abs_y || (abs_x == 0 && abs_y == 0)) {
        if (dx >= 0 ? delta_x <= 0 : delta_x >= 0) return;
        delta_y = 0;
    } else if (abs_y > 2 * abs_x) {
        if (dy >= 0 ? delta_y <= 0 : delta_y >= 0) return;
        delta_x = 0;
    } else {
        impulse = (dx < 0 ? -delta_x : delta_x) + (dy < 0 ? -delta_y : delta_y);
        if (impulse <= 0) return;
        impulse >>= 1;
        delta_x = dx < 0 ? -impulse : impulse;
        delta_y = dy < 0 ? -impulse : impulse;
    }
    /* If exchanging just the normal component would stop either asteroid,
     * exchange their whole trajectories so both leave the contact moving. */
    if ((a->vx == delta_x && a->vy == delta_y) ||
        (b->vx == -delta_x && b->vy == -delta_y)) {
        delta_x = a->vx - b->vx;
        delta_y = a->vy - b->vy;
    }
    a->vx = cap_component(a->vx - delta_x);
    a->vy = cap_component(a->vy - delta_y);
    b->vx = cap_component(b->vx + delta_x);
    b->vy = cap_component(b->vy + delta_y);
}

static void move_rocks(void) {
    uint8_t i, j, room_index = 0xffu;
    uint8_t count = orbit_rock_count;
    int16_t left = 0, top = 0;
    uint16_t width = 0, height = 0;
    OrbitRock *rock = orbit_rocks;

    for (i = 0; i < count; ++i, ++rock) {
        if (rock->room != room_index) {
            const OrbitRoom *room = &orbit_rooms[rock->room];
            room_index = rock->room;
            left = (room->left + ORBIT_RADIUS) * ORBIT_FP;
            top = (room->top + ORBIT_RADIUS) * ORBIT_FP;
            width = (room->right - room->left - CONTACT_DISTANCE) * ORBIT_FP;
            height = (room->bottom - room->top - CONTACT_DISTANCE) * ORBIT_FP;
        }
        rock->x = bounce(rock->x, &rock->vx, left, width);
        rock->y = bounce(rock->y, &rock->vy, top, height);
        rock_x[i] = rock->x >> ORBIT_FP_SHIFT;
        rock_y[i] = rock->y >> ORBIT_FP_SHIFT;
    }
    rock = orbit_rocks;
    for (i = 0; i + 1 < count; ++i, ++rock) {
        uint8_t x = rock_x[i] - CONTACT_DISTANCE;
        uint8_t y = rock_y[i] - CONTACT_DISTANCE;
        const uint8_t *next_x = &rock_x[i + 1];
        for (j = i + 1; j < count; ++j) {
            uint8_t near_x = *next_x++ - x;
            uint8_t near_y;
            OrbitRock *other;
            int8_t dx, dy;
            uint8_t abs_x, abs_y;
            /* The arena spans fewer than 256 - CONTACT_DISTANCE pixels on
             * either axis, so wraparound cannot produce a false contact. */
            if (near_x > CONTACT_DISTANCE * 2) continue;
            near_y = rock_y[j] - y;
            if (near_y > CONTACT_DISTANCE * 2) continue;
            other = &orbit_rocks[j];
            if (rock->room != other->room) continue;
            dx = near_x - CONTACT_DISTANCE;
            dy = near_y - CONTACT_DISTANCE;
            abs_x = dx < 0 ? -dx : dx;
            abs_y = dy < 0 ? -dy : dy;
            if (squares[abs_x] + squares[abs_y] <= CONTACT_DISTANCE * CONTACT_DISTANCE) {
                bounce_pair(rock, other, dx, dy, abs_x, abs_y);
            }
        }
    }
}

static uint8_t ship_contact(void) {
    const uint8_t radius = SHIP_RADIUS + ORBIT_RADIUS;
    const uint8_t x = (orbit_ship_x >> ORBIT_FP_SHIFT) - radius;
    const uint8_t y = (orbit_ship_y >> ORBIT_FP_SHIFT) - radius;
    uint8_t i;
    for (i = 0; i < orbit_rock_count; ++i) {
        uint8_t near_x = rock_x[i] - x;
        uint8_t near_y, dx, dy;
        if (near_x > 2u * radius) continue;
        near_y = rock_y[i] - y;
        if (near_y > 2u * radius) continue;
        dx = near_x < radius ? radius - near_x : near_x - radius;
        dy = near_y < radius ? radius - near_y : near_y - radius;
        if (squares[dx] + squares[dy] <= radius * radius) {
            orbit_stun = orbit_difficulty == ORBIT_HARD ? ORBIT_HARD_STUN_FRAMES : ORBIT_EASY_STUN_FRAMES;
            recovery_frames = STUN_RECOVERY_FRAMES;
            return 1;
        }
    }
    return 0;
}

uint8_t motion_tick(uint8_t held) BANKED {
    int8_t dx, dy, speed;
    uint8_t recovering;
    opening_ready = 0;
    move_rocks();
    if (orbit_stun && --orbit_stun) return 0;
    recovering = recovery_frames;
    if (recovering) --recovery_frames;
    else if (ship_contact()) return 0;

    dx = (held & J_RIGHT ? 1 : 0) - (held & J_LEFT ? 1 : 0);
    dy = (held & J_DOWN ? 1 : 0) - (held & J_UP ? 1 : 0);
    if (!dx && !dy) return 1;
    speed = dx && dy ? SHIP_DIAGONAL_SPEED : SHIP_SPEED;
    if (dx) {
        orbit_ship_x += dx < 0 ? -speed : speed;
        if (orbit_ship_x < (ORBIT_LEFT + SHIP_RADIUS) * ORBIT_FP) {
            orbit_ship_x = (ORBIT_LEFT + SHIP_RADIUS) * ORBIT_FP;
        }
        if (orbit_ship_x > (ORBIT_RIGHT - SHIP_RADIUS) * ORBIT_FP) {
            orbit_ship_x = (ORBIT_RIGHT - SHIP_RADIUS) * ORBIT_FP;
        }
    }
    if (dy) {
        orbit_ship_y += dy < 0 ? -speed : speed;
        if (orbit_ship_y < (ORBIT_TOP + SHIP_RADIUS) * ORBIT_FP) {
            orbit_ship_y = (ORBIT_TOP + SHIP_RADIUS) * ORBIT_FP;
        }
        if (orbit_ship_y > (ORBIT_BOTTOM - SHIP_RADIUS) * ORBIT_FP) {
            orbit_ship_y = (ORBIT_BOTTOM - SHIP_RADIUS) * ORBIT_FP;
        }
    }
    return recovering || !ship_contact();
}
