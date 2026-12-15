#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "orbit.h"

#define LEVEL_FRAMES 3584u
#define RESULT_FRAMES 72u
#define GAME_AUDIO_OUTPUTS 0x11u

uint8_t orbit_pause_choice;
uint8_t orbit_home_choice;
uint8_t orbit_guide_scroll;
uint8_t orbit_difficulty = ORBIT_EASY;
uint8_t orbit_run_choice;
uint8_t orbit_quick_play;
uint8_t orbit_quick_difficulty = ORBIT_EASY;
uint8_t orbit_sector_choice = 1;
uint8_t orbit_restart;
uint8_t orbit_theme;
uint8_t orbit_theme_choice = ORBIT_CLASSIC;
uint8_t orbit_theme_unlocked = ORBIT_SOLAR;
uint8_t orbit_theme_cursor;
uint8_t orbit_new_theme;

/* Splitshift uses the tail of the final MBC5 RAM bank for its settings. */
#define THEME_SAVE ((volatile uint8_t *)0xbff8u)
#define THEME_SAVE_VERSION 2

static void theme_save_open(void) {
    *(volatile uint8_t *)0x0000u = 0x0au;
    *(volatile uint8_t *)0x4000u = 3;
}

static void theme_save_close(void) {
    *(volatile uint8_t *)0x4000u = 0;
    *(volatile uint8_t *)0x0000u = 0;
}

static void save_theme_progress(void) {
    theme_save_open();
    THEME_SAVE[3] = orbit_theme_unlocked;
    THEME_SAVE[4] = orbit_theme_choice;
    THEME_SAVE[2] = THEME_SAVE_VERSION;
    THEME_SAVE[1] = 'S';
    THEME_SAVE[0] = 'S';
    theme_save_close();
}

static void load_theme_progress(void) {
    uint8_t migrate = 0;
    theme_save_open();
    if (THEME_SAVE[0] == 'S' && THEME_SAVE[1] == 'S') {
        uint8_t version = THEME_SAVE[2];
        uint8_t unlocked = THEME_SAVE[3];
        uint8_t choice = THEME_SAVE[4];
        if (version == THEME_SAVE_VERSION) {
            if (unlocked >= ORBIT_SOLAR && unlocked <= ORBIT_FORTRESS) {
                orbit_theme_unlocked = unlocked;
            }
            if (choice <= orbit_theme_unlocked) orbit_theme_choice = choice;
        } else if (version == 1) {
            /* Old sector milestones did not record a completed run. */
            if (choice <= ORBIT_SOLAR) orbit_theme_choice = choice;
            migrate = 1;
        }
    }
    theme_save_close();
    if (migrate) save_theme_progress();
}

static void theme_input(uint8_t pressed) {
    uint8_t direction = pressed & (J_LEFT | J_RIGHT);
    if (direction == J_LEFT && orbit_theme_cursor > ORBIT_CLASSIC) {
        --orbit_theme_cursor;
    } else if (direction == J_RIGHT && orbit_theme_cursor < ORBIT_FORTRESS) {
        ++orbit_theme_cursor;
    }
}

static uint16_t seed = 0x70c5u;
static uint16_t frames_left;
static uint16_t second_clock;
static uint8_t seconds;
static uint8_t level = 1;
static uint8_t state = ORBIT_READY;
static uint8_t result_frames;
static uint8_t paused_from;
static volatile uint8_t vblank_count;

static void count_vblank(void) NONBANKED {
    ++vblank_count;
}

static void play_tone(uint8_t sweep, uint8_t envelope, uint16_t frequency) {
    NR10_REG = sweep;
    NR11_REG = 0x82u;
    NR12_REG = envelope;
    NR13_REG = (uint8_t)frequency;
    NR14_REG = 0xc0u | (uint8_t)(frequency >> 8);
}

static void start_level(void) {
    arena_reset();
    orbit_theme = orbit_theme_choice;
    orbit_new_theme = 0;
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
    orbit_quick_play = 0;
    orbit_home_choice = ORBIT_HOME_PLAY;
    orbit_theme = orbit_theme_choice;
    state = ORBIT_READY;
    title_music_start();
}

static void pause_game(void) {
    paused_from = state;
    orbit_pause_choice = ORBIT_PAUSE_CONTINUE;
    state = ORBIT_PAUSED;
    NR51_REG = 0;
}

static void pause_input(uint8_t pressed) {
    if (pressed & (J_START | J_B)) {
        state = paused_from;
        NR51_REG = GAME_AUDIO_OUTPUTS;
    } else if (pressed & J_A) {
        if (orbit_pause_choice == ORBIT_PAUSE_HOME) {
            show_title();
        } else {
            NR51_REG = GAME_AUDIO_OUTPUTS;
            if (orbit_pause_choice == ORBIT_PAUSE_RESTART) {
                orbit_restart = 1;
                start_level();
            } else {
                state = paused_from;
            }
        }
    } else if ((pressed & J_UP) && orbit_pause_choice > ORBIT_PAUSE_CONTINUE) {
        --orbit_pause_choice;
    } else if ((pressed & J_DOWN) && orbit_pause_choice < ORBIT_PAUSE_HOME) {
        ++orbit_pause_choice;
    }
}

static void open_difficulty(void) {
    orbit_run_choice = orbit_difficulty;
    state = ORBIT_DIFFICULTY;
}

static void open_themes(void) {
    orbit_theme_cursor = orbit_theme_choice;
    state = ORBIT_THEMES;
}

static void home_input(uint8_t pressed) {
    if ((pressed & J_UP) && orbit_home_choice > ORBIT_HOME_PLAY) --orbit_home_choice;
    if ((pressed & J_DOWN) && orbit_home_choice < ORBIT_HOME_GUIDE) ++orbit_home_choice;
    if (pressed & J_START) {
        open_difficulty();
    } else if (pressed & J_SELECT) {
        open_themes();
    } else if (pressed & J_A) {
        if (orbit_home_choice == ORBIT_HOME_PLAY) open_difficulty();
        else if (orbit_home_choice == ORBIT_HOME_THEMES) open_themes();
        else {
            orbit_guide_scroll = 0;
            state = ORBIT_GUIDE;
        }
    }
}

static void difficulty_input(uint8_t pressed) {
    uint8_t campaign_cleared = orbit_theme_unlocked >= ORBIT_POND;
    uint8_t last_choice = campaign_cleared ? ORBIT_RUN_QUICK_PLAY : ORBIT_HARD;
    if (pressed & J_B) {
        state = ORBIT_READY;
    } else if (pressed & (J_A | J_START)) {
        if (orbit_run_choice == ORBIT_RUN_QUICK_PLAY) {
            state = ORBIT_LEVEL_SELECT;
        } else if (orbit_run_choice == ORBIT_EASY || campaign_cleared) {
            orbit_difficulty = orbit_run_choice;
            orbit_quick_play = 0;
            level = 1;
            title_music_stop();
            start_level();
        }
    } else if ((pressed & J_UP) && orbit_run_choice > ORBIT_EASY) {
        --orbit_run_choice;
    } else if ((pressed & J_DOWN) && orbit_run_choice < last_choice) {
        ++orbit_run_choice;
    }
}

static void level_select_input(uint8_t pressed) {
    if (pressed & J_B) {
        state = ORBIT_DIFFICULTY;
    } else if (pressed & (J_A | J_START)) {
        orbit_quick_play = 1;
        orbit_difficulty = orbit_quick_difficulty;
        level = orbit_sector_choice;
        title_music_stop();
        start_level();
    } else if (pressed & J_SELECT) {
        orbit_quick_difficulty = orbit_quick_difficulty == ORBIT_EASY ? ORBIT_HARD : ORBIT_EASY;
    } else if ((pressed & J_LEFT) && orbit_sector_choice > 1) {
        --orbit_sector_choice;
    } else if ((pressed & J_RIGHT) && orbit_sector_choice < ORBIT_LAST_SECTOR) {
        ++orbit_sector_choice;
    } else if ((pressed & J_UP) && orbit_sector_choice > 4) {
        orbit_sector_choice -= 4;
    } else if ((pressed & J_DOWN) && orbit_sector_choice <= ORBIT_LAST_SECTOR - 4) {
        orbit_sector_choice += 4;
    }
}

void splitshift_run(void) BANKED {
    uint8_t previous = 0;
    uint8_t processed_frame;
    uint8_t held, pressed, can_fire;
    uint8_t ship_x, ship_y;
    uint8_t was_stunned, was_firing, prior_walls, cleared;
    cpu_fast();
    NR52_REG = 0x80u;
    NR50_REG = 0x55u;
    NR51_REG = GAME_AUDIO_OUTPUTS;
    arena_reset();
    motion_reset(level, seed, orbit_difficulty);
    load_theme_progress();
    orbit_theme = orbit_theme_choice;
    render_init();
    fx_init();
    title_music_start();
    add_VBL(count_vblank);
    processed_frame = vblank_count;

    while (1) {
        uint8_t prior_state = state;
        uint8_t now = vblank_count;
        if (processed_frame == now) {
            vsync();
            now = vblank_count;
        }
        /* A redraw that crosses VBlank must not force us to wait for another
         * one before advancing play. Keep at most two updates of backlog. */
        if ((uint8_t)(now - processed_frame) > 2u) processed_frame = now - 2u;
        ++processed_frame;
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
        } else if (state == ORBIT_READY) {
            home_input(pressed);
        } else if (state == ORBIT_WIN) {
            if (orbit_quick_play) {
                if (pressed & J_B) show_title();
                else if (pressed & (J_A | J_START)) {
                    state = ORBIT_LEVEL_SELECT;
                    title_music_start();
                }
            } else if (pressed & J_START) {
                show_title();
                open_difficulty();
                if (orbit_new_theme == ORBIT_POND) orbit_run_choice = ORBIT_HARD;
            }
        } else if (state == ORBIT_GUIDE) {
            uint8_t direction = held & (J_UP | J_DOWN);
            if (pressed & (J_B | J_START)) {
                state = ORBIT_READY;
            } else if (direction == J_DOWN && orbit_guide_scroll < ORBIT_GUIDE_MAX_SCROLL) {
                ++orbit_guide_scroll;
            } else if (direction == J_UP && orbit_guide_scroll > 0) {
                --orbit_guide_scroll;
            }
        } else if (state == ORBIT_THEMES) {
            theme_input(pressed);
            if (pressed & (J_B | J_SELECT)) state = ORBIT_READY;
            else if ((pressed & (J_A | J_START)) &&
                     orbit_theme_cursor <= orbit_theme_unlocked) {
                orbit_theme_choice = orbit_theme_cursor;
                orbit_theme = orbit_theme_choice;
                save_theme_progress();
                state = ORBIT_READY;
            }
        } else if (state == ORBIT_DIFFICULTY) {
            difficulty_input(pressed);
        } else if (state == ORBIT_LEVEL_SELECT) {
            level_select_input(pressed);
        } else if (state == ORBIT_PLAY) {
            was_stunned = orbit_stun;
            can_fire = motion_tick(held);
            if (orbit_stun > was_stunned) {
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
                if (orbit_quick_play) {
                    show_result(ORBIT_WIN);
                } else if (level == ORBIT_LAST_SECTOR) {
                    uint8_t reward = ORBIT_POND;
                    if (orbit_difficulty == ORBIT_HARD && orbit_theme == ORBIT_POND) {
                        reward = ORBIT_FORTRESS;
                    }
                    if (reward > orbit_theme_unlocked) {
                        orbit_new_theme = orbit_theme_unlocked = reward;
                        save_theme_progress();
                    }
                    show_result(ORBIT_WIN);
                } else {
                    show_result(ORBIT_CLEAR);
                }
            } else if (--frames_left == 0) {
                show_result(ORBIT_RETRY);
            }
        } else if (--result_frames == 0) {
            if (state == ORBIT_CLEAR) ++level;
            start_level();
        }
        if (state == ORBIT_READY || state == ORBIT_DIFFICULTY ||
            state == ORBIT_THEMES || state == ORBIT_GUIDE || state == ORBIT_LEVEL_SELECT) title_music_tick();
        render_frame(level, seconds, state);
        if (state != ORBIT_PAUSED) fx_frame();
        if (state != ORBIT_PLAY || prior_state != ORBIT_PLAY) processed_frame = vblank_count;
    }
}
