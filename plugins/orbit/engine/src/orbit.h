#ifndef ORBIT_H
#define ORBIT_H
#include <stdint.h>
#include <gb/gb.h>
#define ORBIT_LAST_SECTOR 8
#define ORBIT_MAX_ROCKS 12
#define ORBIT_MAX_WALLS 48
#define ORBIT_LEFT 2
#define ORBIT_TOP 9
#define ORBIT_RIGHT 157
#define ORBIT_BOTTOM 142
#define ORBIT_ARENA_COLUMNS ((ORBIT_RIGHT >> 3) - (ORBIT_LEFT >> 3) + 1)
#define ORBIT_FP_SHIFT 5
#define ORBIT_FP (1 << ORBIT_FP_SHIFT)
#define ORBIT_RADIUS 3
#define ORBIT_EASY_STUN_FRAMES 179
#define ORBIT_HARD_STUN_FRAMES 239
/* Physics commits and drawing run sequentially. Share their temporary
 * buffers to leave the CPU stack enough space on the Game Boy. */
typedef union {
    uint8_t counts[ORBIT_MAX_WALLS + 1];
    struct { uint8_t tiles[20], palettes[20]; } row;
    struct { uint8_t pixels[16], terrain[16]; } tile;
    uint8_t hud[32];
} OrbitScratch;
extern OrbitScratch orbit_scratch;
typedef struct { uint8_t left, top, right, bottom; } OrbitRoom;
typedef struct { uint8_t vertical, fixed, lo, hi; } OrbitWall;
typedef struct { int16_t x, y, vx, vy; uint8_t room; } OrbitRock;
typedef struct {
    OrbitWall wall;
    uint8_t active, room, target_lo, target_hi;
} OrbitShot;
extern OrbitRoom orbit_rooms[ORBIT_MAX_WALLS + 1];
extern OrbitWall orbit_walls[ORBIT_MAX_WALLS];
extern uint8_t orbit_wall_count;
extern OrbitShot orbit_shot;
extern OrbitRock orbit_rocks[ORBIT_MAX_ROCKS];
extern uint8_t orbit_rock_count;
extern int16_t orbit_ship_x, orbit_ship_y;
extern uint8_t orbit_stun;
extern uint8_t orbit_recovery_frames;
extern uint8_t orbit_pause_choice;
extern uint8_t orbit_home_choice;
extern uint8_t orbit_guide_scroll;
extern uint8_t orbit_difficulty;
extern uint8_t orbit_run_choice;
extern uint8_t orbit_quick_play;
extern uint8_t orbit_quick_difficulty;
extern uint8_t orbit_sector_choice;
extern uint8_t orbit_restart;
extern uint8_t orbit_theme;
extern uint8_t orbit_theme_choice;
extern uint8_t orbit_theme_unlocked, orbit_first_clear;
extern uint8_t orbit_theme_cursor;
extern uint8_t orbit_new_theme;
extern uint8_t orbit_divider_broken;
extern uint8_t orbit_isolations_this_cut;
/* Times are elapsed simulation hundredths. A zero best means no record. */
extern uint16_t orbit_sector_best[2][ORBIT_LAST_SECTOR];
extern uint8_t orbit_sector_stars[2];
extern uint16_t orbit_clear_time, orbit_clear_previous_best;
extern uint8_t orbit_clear_perfect, orbit_clear_new_best;
extern uint32_t orbit_campaign_time, orbit_campaign_best[2];
extern uint16_t orbit_campaign_stuns;
extern uint8_t orbit_campaign_perfect, orbit_campaign_new_best;
void records_load(void) BANKED;
void records_save(void) BANKED;
void records_campaign_finish(uint8_t difficulty) BANKED;
uint8_t extra_arena_tile(uint8_t theme, uint8_t x, uint8_t y, uint8_t *tile) BANKED;
void theme_arena_tile(uint8_t theme, uint8_t x, uint8_t y, uint8_t *tile) BANKED;
void theme_load_sprites(uint8_t theme) BANKED;
void theme_load_preview(uint8_t theme, uint8_t first_tile) BANKED;
void arena_reset(void) BANKED;
void arena_fire(uint8_t vertical, uint8_t x, uint8_t y) BANKED;
uint8_t arena_tick(void) BANKED; /* Returns 1 when a committed cut clears the level. */
void motion_reset(uint8_t level, uint16_t seed, uint8_t difficulty) BANKED;
uint8_t motion_tick(uint8_t held) BANKED; /* Updates all actors and returns whether ship input was enabled. */
void home_art_load(void) BANKED;
void home_art_rows(uint8_t choice, uint8_t row, uint8_t count) BANKED;
void render_init(void) BANKED;
void render_frame(uint8_t level, uint8_t seconds, uint8_t state) BANKED;
void fx_init(void) BANKED;
void fx_clear(void) BANKED;
void fx_wall_break(uint8_t x, uint8_t y, uint8_t vertical) BANKED;
void fx_ship_stun(uint8_t x, uint8_t y) BANKED;
void fx_frame(void) BANKED;
void fx_room_lock(uint8_t room, uint8_t slot) BANKED;
void title_music_start(void) BANKED;
void title_music_tick(void) BANKED;
void title_music_stop(void) BANKED;
#define ORBIT_READY 0
#define ORBIT_PLAY 1
#define ORBIT_CLEAR 2
#define ORBIT_RETRY 3
#define ORBIT_WIN 4
#define ORBIT_PAUSED 5
#define ORBIT_DIFFICULTY 6
#define ORBIT_THEMES 7
#define ORBIT_GUIDE 8
#define ORBIT_LEVEL_SELECT 9
#define ORBIT_STATS 10
#define ORBIT_RUN_QUICK_PLAY 2
#define ORBIT_PAUSE_CONTINUE 0
#define ORBIT_PAUSE_RESTART 1
#define ORBIT_PAUSE_HOME 2
#define ORBIT_SCREEN_ROWS 18
#define ORBIT_GUIDE_ROWS 32
#define ORBIT_GUIDE_MAX_SCROLL ((ORBIT_GUIDE_ROWS - ORBIT_SCREEN_ROWS) * 8)
#define ORBIT_HOME_PLAY 0
#define ORBIT_HOME_THEMES 1
#define ORBIT_HOME_GUIDE 2
#define ORBIT_CLASSIC 0
#define ORBIT_ION 1
#define ORBIT_SOLAR 2
#define ORBIT_POND 3
#define ORBIT_FORTRESS 4
#define ORBIT_JURASSIC 5
#define ORBIT_PIZZA 6
#define ORBIT_ROUNDUP 7
#define ORBIT_LAST_THEME ORBIT_ROUNDUP
/* Each theme owns a bit. Any first Easy clear earns a non-default theme. */
#define THEME_BIT(t) (1u << (t))
#define DEFAULT_THEMES (THEME_BIT(ORBIT_CLASSIC) | THEME_BIT(ORBIT_ION) | THEME_BIT(ORBIT_SOLAR))
#define THEME_AVAILABLE(t) ((orbit_theme_unlocked & THEME_BIT(t)) != 0)
#define CAMPAIGN_CLEARED (orbit_theme_unlocked != DEFAULT_THEMES)
#define ORBIT_PILOT_FIRST_TILE 184
#define ORBIT_ROCK_TILE 41
#define ORBIT_ROCK_ROTATION_TILE 54
#define ORBIT_EASY 0
#define ORBIT_HARD 1
#endif
