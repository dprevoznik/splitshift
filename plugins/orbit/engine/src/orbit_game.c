#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "orbit.h"

#define LEVEL_FRAMES 3584u
#define RESULT_FRAMES 72u
#define GAME_AUDIO_OUTPUTS 0x11u

uint8_t orbit_pause_choice;
uint8_t orbit_difficulty = ORBIT_MEDIUM;

static uint16_t seed = 0x70c5u;
static uint16_t frames_left;
static uint16_t second_clock;
static uint8_t seconds;
static uint8_t level = 1;
static uint8_t state = ORBIT_READY;
static uint8_t result_frames;
static uint8_t paused_from;
static uint8_t difficulty_before_select;

static void play_tone(uint8_t sweep, uint8_t envelope, uint16_t frequency) {
    NR10_REG = sweep;
    NR11_REG = 0x82u;
    NR12_REG = envelope;
    NR13_REG = (uint8_t)frequency;
    NR14_REG = 0xc0u | (uint8_t)(frequency >> 8);
}

static void start_level(void) {
    arena_reset();
    motion_reset(level, seed, orbit_difficulty);
    frames_left = LEVEL_FRAMES;
    second_clock = 0;
    seconds = 60u;
    state = ORBIT_PLAY;
    fx_clear();
}

static void show_result(uint8_t next_state) {
    state = next_state;
    result_frames = RESULT_FRAMES;
}

static void show_title(void) {
    arena_reset();
    fx_clear();
    level = 1;
    state = ORBIT_READY;
    title_music_start();
}

static void pause_game(void) {
    paused_from = state;
    orbit_pause_choice = 0;
    state = ORBIT_PAUSED;
    NR51_REG = 0;
}

static void pause_input(uint8_t pressed) {
    if (pressed & (J_START | J_B)) {
        state = paused_from;
        NR51_REG = GAME_AUDIO_OUTPUTS;
    } else if (pressed & J_A) {
        if (orbit_pause_choice) {
            show_title();
        } else {
            state = paused_from;
            NR51_REG = GAME_AUDIO_OUTPUTS;
        }
    } else if (pressed & J_UP) {
        orbit_pause_choice = 0;
    } else if (pressed & J_DOWN) {
        orbit_pause_choice = 1;
    }
}

static void difficulty_input(uint8_t pressed) {
    if (pressed & J_B) {
        orbit_difficulty = difficulty_before_select;
        state = ORBIT_READY;
    } else if (pressed & (J_A | J_START)) {
        title_music_stop();
        start_level();
    } else if ((pressed & J_UP) && orbit_difficulty > ORBIT_EASY) {
        --orbit_difficulty;
    } else if ((pressed & J_DOWN) && orbit_difficulty < ORBIT_HARD) {
        ++orbit_difficulty;
    }
}

void splitshift_run(void) BANKED {
    uint8_t previous = 0;
    uint8_t held, pressed, can_fire;
    uint8_t ship_x, ship_y;
    uint8_t was_stunned, was_firing, prior_walls, cleared;
    cpu_fast();
    NR52_REG = 0x80u;
    NR50_REG = 0x55u;
    NR51_REG = GAME_AUDIO_OUTPUTS;
    arena_reset();
    motion_reset(level, seed, orbit_difficulty);
    render_init();
    fx_init();
    title_music_start();

    while (1) {
        vsync();
        held = joypad();
        pressed = held & ~previous;
        previous = held;

        /* Mix in the user's timing and keep advancing across attempts. */
        if (state != ORBIT_PAUSED) {
            seed = (seed << 1) ^ ((seed & 0x8000u) ? 0x1021u : 0u);
        }
        if (state == ORBIT_PAUSED) {
            pause_input(pressed);
        } else if ((pressed & J_START) && (state == ORBIT_PLAY || state == ORBIT_CLEAR || state == ORBIT_RETRY)) {
            pause_game();
        } else if (state == ORBIT_READY || state == ORBIT_WIN) {
            if (pressed & J_START) {
                if (state == ORBIT_WIN) show_title();
                difficulty_before_select = orbit_difficulty;
                state = ORBIT_DIFFICULTY;
            }
        } else if (state == ORBIT_DIFFICULTY) {
            difficulty_input(pressed);
        } else if (state == ORBIT_PLAY) {
            was_stunned = orbit_stun;
            can_fire = motion_tick(held);
            if (orbit_stun == ORBIT_STUN_FRAMES && orbit_stun != was_stunned) {
                play_tone(0x2bu, 0x82u, 1570u);
                fx_ship_stun((uint8_t)(orbit_ship_x / ORBIT_FP), (uint8_t)(orbit_ship_y / ORBIT_FP));
            }
            if (can_fire && (pressed & (J_A | J_B))) {
                ship_x = (uint8_t)(orbit_ship_x / ORBIT_FP);
                ship_y = (uint8_t)(orbit_ship_y / ORBIT_FP);
                was_firing = orbit_shot.active;
                arena_fire((pressed & J_A) ? 0 : 1, ship_x, ship_y);
                if (!was_firing && orbit_shot.active) play_tone(0x19u, 0x52u, 1730u);
            }
            /* A Game Boy frame runs at approximately 59.727 Hz. */
            second_clock += 1000u;
            if (second_clock >= 59727u && seconds != 0) {
                second_clock -= 59727u;
                --seconds;
            }
            was_firing = orbit_shot.active;
            prior_walls = orbit_wall_count;
            cleared = arena_tick();
            if (orbit_wall_count != prior_walls) {
                play_tone(0x13u, 0x72u, cleared ? 1880u : 1820u);
            } else if (was_firing && !orbit_shot.active) {
                play_tone(0x2bu, 0x62u, 1680u);
            }
            if (cleared) {
                show_result(level + 1u == ORBIT_MAX_ROCKS ? ORBIT_WIN : ORBIT_CLEAR);
            } else if (--frames_left == 0) {
                show_result(ORBIT_RETRY);
            }
        } else if (--result_frames == 0) {
            if (state == ORBIT_CLEAR) ++level;
            start_level();
        }
        if (state == ORBIT_READY || state == ORBIT_DIFFICULTY) title_music_tick();
        render_frame(level, seconds, state);
        if (state != ORBIT_PAUSED) fx_frame();
    }
}
