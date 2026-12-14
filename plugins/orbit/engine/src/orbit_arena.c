#pragma bank 255
#include "orbit.h"

#define SHOT_GROWTH 2
#define ROOM_SPLIT_SPAN (4 * ORBIT_RADIUS + 2)

OrbitRoom orbit_rooms[ORBIT_MAX_WALLS + 1];
OrbitWall orbit_walls[ORBIT_MAX_WALLS];
uint8_t orbit_wall_count;
OrbitShot orbit_shot;

void arena_reset(void) BANKED {
    orbit_rooms[0].left = ORBIT_LEFT;
    orbit_rooms[0].top = ORBIT_TOP;
    orbit_rooms[0].right = ORBIT_RIGHT;
    orbit_rooms[0].bottom = ORBIT_BOTTOM;
    orbit_wall_count = 0;
    orbit_shot.active = 0;
}

void arena_fire(uint8_t vertical, uint8_t x, uint8_t y) BANKED {
    uint8_t index;
    uint8_t target = 0xffu;
    uint8_t fixed = vertical ? x : y;
    uint8_t origin = vertical ? y : x;
    uint8_t lo, hi, near_edge, far_edge;
    const OrbitRoom *room;

    if (orbit_shot.active || orbit_wall_count == ORBIT_MAX_WALLS) return;

    for (index = 0; index <= orbit_wall_count; ++index) {
        room = &orbit_rooms[index];
        near_edge = vertical ? room->left : room->top;
        far_edge = vertical ? room->right : room->bottom;
        if (fixed <= near_edge || fixed >= far_edge) continue;

        lo = vertical ? room->top : room->left;
        hi = vertical ? room->bottom : room->right;
        if (origin < lo || origin > hi) continue;
        target = index;
        /* At a shared edge, prefer the room on the positive side. */
        if (origin < hi) break;
    }
    if (target == 0xffu) return;

    room = &orbit_rooms[target];
    orbit_shot.active = 1;
    orbit_shot.room = target;
    orbit_shot.wall.vertical = vertical;
    orbit_shot.wall.fixed = fixed;
    orbit_shot.wall.lo = origin;
    orbit_shot.wall.hi = origin;
    orbit_shot.target_lo = vertical ? room->top : room->left;
    orbit_shot.target_hi = vertical ? room->bottom : room->right;
}

static uint8_t shot_hits_rock(const OrbitRock *rock, const OrbitWall *wall) {
    const int16_t radius = ORBIT_RADIUS * ORBIT_FP;
    int16_t along = wall->vertical ? rock->y : rock->x;
    int16_t across = wall->vertical ? rock->x : rock->y;
    int16_t distance = across - ((int16_t)wall->fixed * ORBIT_FP);
    int16_t lo = (int16_t)wall->lo * ORBIT_FP;
    int16_t hi = (int16_t)wall->hi * ORBIT_FP;
    int16_t endpoint_distance;

    if (distance < -radius || distance > radius) return 0;
    if (along >= lo && along <= hi) return 1;

    endpoint_distance = along < lo ? lo - along : along - hi;
    if (endpoint_distance > radius) return 0;
    return distance * distance + endpoint_distance * endpoint_distance <= radius * radius;
}

static uint8_t room_can_split(const OrbitRoom *room, uint8_t rock_count) {
    return rock_count < 2 ||
        room->right - room->left >= ROOM_SPLIT_SPAN ||
        room->bottom - room->top >= ROOM_SPLIT_SPAN;
}

static uint8_t shot_commits(void) {
    static uint8_t room_counts[ORBIT_MAX_WALLS + 1];
    const OrbitWall *wall = &orbit_shot.wall;
    uint8_t old_index = orbit_shot.room;
    uint8_t new_index = orbit_wall_count + 1;
    OrbitRoom low_room = orbit_rooms[old_index];
    OrbitRoom high_room = low_room;
    int16_t cut = (int16_t)wall->fixed * ORBIT_FP;
    uint8_t next_rooms[ORBIT_MAX_ROCKS];
    uint8_t index, occupied_rooms = 0;

    if (wall->vertical) {
        low_room.right = wall->fixed;
        high_room.left = wall->fixed;
    } else {
        low_room.bottom = wall->fixed;
        high_room.top = wall->fixed;
    }

    for (index = 0; index <= new_index; ++index) room_counts[index] = 0;
    for (index = 0; index < orbit_rock_count; ++index) {
        const OrbitRock *rock = &orbit_rocks[index];
        uint8_t room = rock->room;
        int16_t coordinate = wall->vertical ? rock->x : rock->y;
        if (room == old_index && coordinate > cut) room = new_index;
        next_rooms[index] = room;
        if (++room_counts[room] == 1) ++occupied_rooms;
    }

    /* Leave enough wall slots to put each remaining rock in its own room. */
    if (ORBIT_MAX_WALLS - new_index < orbit_rock_count - occupied_rooms) return 0;
    if (!room_can_split(&low_room, room_counts[old_index]) ||
        !room_can_split(&high_room, room_counts[new_index])) return 0;

    orbit_rooms[old_index] = low_room;
    orbit_rooms[new_index] = high_room;
    orbit_walls[orbit_wall_count++] = *wall;
    for (index = 0; index < orbit_rock_count; ++index) orbit_rocks[index].room = next_rooms[index];

    if (room_counts[old_index] && room_counts[new_index]) {
        if (room_counts[old_index] == 1) fx_room_lock(old_index, 0);
        if (room_counts[new_index] == 1) fx_room_lock(new_index, 1);
    }
    return occupied_rooms == orbit_rock_count;
}

uint8_t arena_tick(void) BANKED {
    uint8_t index;
    OrbitWall *wall = &orbit_shot.wall;

    if (!orbit_shot.active) return 0;

    if (wall->lo - orbit_shot.target_lo <= SHOT_GROWTH) {
        wall->lo = orbit_shot.target_lo;
    } else {
        wall->lo -= SHOT_GROWTH;
    }
    if (orbit_shot.target_hi - wall->hi <= SHOT_GROWTH) {
        wall->hi = orbit_shot.target_hi;
    } else {
        wall->hi += SHOT_GROWTH;
    }

    for (index = 0; index < orbit_rock_count; ++index) {
        const OrbitRock *rock = &orbit_rocks[index];
        if (rock->room == orbit_shot.room && shot_hits_rock(rock, wall)) {
            uint8_t along = (uint8_t)((wall->vertical ? rock->y : rock->x) / ORBIT_FP);
            if (along < wall->lo) along = wall->lo;
            if (along > wall->hi) along = wall->hi;
            fx_wall_break(wall->vertical ? wall->fixed : along,
                wall->vertical ? along : wall->fixed, wall->vertical);
            orbit_shot.active = 0;
            return 0;
        }
    }

    if (wall->lo != orbit_shot.target_lo || wall->hi != orbit_shot.target_hi) return 0;

    orbit_shot.active = 0;
    return shot_commits();
}
