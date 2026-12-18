#pragma bank 255
#include <string.h>
#include "orbit.h"

#define SHOT_GROWTH 2
#define ROOM_SPLIT_SPAN (4 * ORBIT_RADIUS + 2)

OrbitScratch orbit_scratch;
OrbitRoom orbit_rooms[ORBIT_MAX_WALLS + 1];
OrbitWall orbit_walls[ORBIT_MAX_WALLS];
uint8_t orbit_wall_count;
uint8_t orbit_divider_broken, orbit_isolations_this_cut;
OrbitShot orbit_shot;
static uint8_t growth_half_pixel;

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
    growth_half_pixel = 0;
    orbit_shot.active = 1;
    orbit_shot.room = target;
    orbit_shot.wall.vertical = vertical;
    orbit_shot.wall.fixed = fixed;
    orbit_shot.wall.lo = origin;
    orbit_shot.wall.hi = origin;
    orbit_shot.target_lo = vertical ? room->top : room->left;
    orbit_shot.target_hi = vertical ? room->bottom : room->right;
}

static uint8_t room_can_split(const OrbitRoom *room, uint8_t rock_count) {
    return rock_count < 2 ||
        room->right - room->left >= ROOM_SPLIT_SPAN ||
        room->bottom - room->top >= ROOM_SPLIT_SPAN;
}

static uint8_t shot_commits(void) {
    uint8_t *room_counts = orbit_scratch.counts;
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

    memset(room_counts, 0, new_index + 1u);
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
        if (room_counts[old_index] == 1) {
            ++orbit_isolations_this_cut;
            fx_room_lock(old_index, 0);
        }
        if (room_counts[new_index] == 1) {
            ++orbit_isolations_this_cut;
            fx_room_lock(new_index, 1);
        }
    }
    return occupied_rooms == orbit_rock_count;
}

uint8_t arena_tick(void) BANKED {
    const int16_t radius = ORBIT_RADIUS * ORBIT_FP;
    const OrbitRock *rock = orbit_rocks;
    uint8_t index;
    int16_t fixed_min, lo, hi;
    OrbitWall *wall = &orbit_shot.wall;

    uint8_t growth = SHOT_GROWTH;
    if (!orbit_shot.active) return 0;
    if (orbit_difficulty == ORBIT_HARD) {
        /* Each tip advances 2.5 pixels per tick, in whole-pixel steps. */
        growth += growth_half_pixel;
        growth_half_pixel ^= 1;
    }

    if (wall->lo - orbit_shot.target_lo <= growth) {
        wall->lo = orbit_shot.target_lo;
    } else {
        wall->lo -= growth;
    }
    if (orbit_shot.target_hi - wall->hi <= growth) {
        wall->hi = orbit_shot.target_hi;
    } else {
        wall->hi += growth;
    }

    fixed_min = (int16_t)wall->fixed * ORBIT_FP - radius;
    lo = (int16_t)wall->lo * ORBIT_FP;
    hi = (int16_t)wall->hi * ORBIT_FP;
    for (index = 0; index < orbit_rock_count; ++index, ++rock) {
        int16_t across, along, endpoint_distance;
        uint16_t offset;
        uint8_t impact;
        if (rock->room != orbit_shot.room) continue;
        across = wall->vertical ? rock->x : rock->y;
        offset = (uint16_t)(across - fixed_min);
        if (offset > 2u * radius) continue;
        along = wall->vertical ? rock->y : rock->x;
        if (along < lo || along > hi) {
            int16_t distance = (int16_t)offset - radius;
            endpoint_distance = along < lo ? lo - along : along - hi;
            if (endpoint_distance > radius ||
                distance * distance + endpoint_distance * endpoint_distance > radius * radius) continue;
        }
        if (along < lo) impact = wall->lo;
        else if (along > hi) impact = wall->hi;
        else impact = (uint8_t)(along >> ORBIT_FP_SHIFT);
        orbit_divider_broken = 1;
        fx_wall_break(wall->vertical ? wall->fixed : impact,
                      wall->vertical ? impact : wall->fixed, wall->vertical);
        orbit_shot.active = 0;
        return 0;
    }

    if (wall->lo != orbit_shot.target_lo || wall->hi != orbit_shot.target_hi) return 0;

    orbit_shot.active = 0;
    return shot_commits();
}
