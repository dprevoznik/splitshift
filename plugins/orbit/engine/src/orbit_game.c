#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "orbit.h"
#include "orbit_audio.h"

#define LEVEL_FRAMES 3584u
#define RESULT_FRAMES 72u
#define CLEAR_FRAMES 150u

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
uint8_t orbit_theme_unlocked = DEFAULT_THEMES;
uint8_t orbit_first_clear;
uint8_t orbit_theme_cursor;
uint8_t orbit_new_theme;

/* Splitshift uses the tail of the final MBC5 RAM bank for its settings. */
#define THEME_SAVE ((volatile uint8_t *)0xbff8u)
#define THEME_SAVE_VERSION 3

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
            if ((unlocked & DEFAULT_THEMES) == DEFAULT_THEMES) orbit_theme_unlocked = unlocked;
        } else if (version == 2 || version == 1) {
            /* Version 2 recorded the highest campaign reward, not the theme played.
             * Keep earned rewards. Version 1 only recorded sector milestones. */
            if (version == 2 && (unlocked == ORBIT_POND || unlocked == ORBIT_FORTRESS)) {
                orbit_theme_unlocked |= THEME_BIT(ORBIT_POND);
                if (unlocked == ORBIT_FORTRESS) orbit_theme_unlocked |= THEME_BIT(ORBIT_FORTRESS);
            }
            migrate = 1;
        }
        if ((migrate || version == THEME_SAVE_VERSION) &&
            choice <= ORBIT_LAST_THEME && THEME_AVAILABLE(choice)) orbit_theme_choice = choice;
    }
    theme_save_close();
    if (migrate) save_theme_progress();
}

static void reward_campaign(void) {
    static const uint8_t easy_rewards[] = {
        ORBIT_POND, ORBIT_JURASSIC, ORBIT_ROUNDUP, ORBIT_PIZZA
    };
    uint8_t reward;
    if (orbit_difficulty == ORBIT_EASY && orbit_theme <= ORBIT_POND) {
        reward = easy_rewards[orbit_theme];
    } else if (orbit_difficulty == ORBIT_HARD) {
        reward = ORBIT_FORTRESS;
    } else return;
    if (THEME_AVAILABLE(reward)) return;
    orbit_first_clear = !CAMPAIGN_CLEARED;
    orbit_new_theme = reward;
    orbit_theme_unlocked |= THEME_BIT(reward);
    save_theme_progress();
}

static void theme_input(uint8_t pressed) {
    uint8_t direction = pressed & (J_LEFT | J_RIGHT);
    if (direction == J_LEFT && orbit_theme_cursor > ORBIT_CLASSIC) {
        --orbit_theme_cursor;
    } else if (direction == J_RIGHT && orbit_theme_cursor < ORBIT_LAST_THEME) {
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

/* Each simulated frame adds 100000 / 59727 hundredths. Carry the
 * remainder across attempts for a campaign, rounding only the total. */
static uint16_t campaign_fraction;
static uint8_t attempt_perfect;

static void campaign_tick(void) {
    if (campaign_fraction >= 19454u) {
        campaign_fraction -= 19454u;
        orbit_campaign_time += 2u;
    } else {
        campaign_fraction += 40273u;
        ++orbit_campaign_time;
    }
}

static void record_clear(void) {
    uint8_t index = level - 1u;
    uint8_t bit = 1u << index;
    /* second_clock is the remainder after this frame's countdown tick. */
    orbit_clear_time = (60u - seconds) * 100u +
        (uint16_t)(((uint32_t)second_clock * 100u + 29863u) / 59727u);
    orbit_clear_previous_best = orbit_sector_best[orbit_difficulty][index];
    orbit_clear_new_best = !orbit_clear_previous_best || orbit_clear_time < orbit_clear_previous_best;
    if (orbit_clear_new_best) orbit_sector_best[orbit_difficulty][index] = orbit_clear_time;
    orbit_clear_perfect = attempt_perfect;
    if (attempt_perfect) orbit_sector_stars[orbit_difficulty] |= bit;
    if (!orbit_quick_play) {
        if (attempt_perfect) ++orbit_campaign_perfect;
        if (level == ORBIT_LAST_SECTOR) records_campaign_finish(orbit_difficulty);
    }
    records_save();
}

static void start_level(void) {
    audio_reset();
    attempt_perfect = 1;
    orbit_divider_broken = orbit_isolations_this_cut = 0;
    arena_reset();
    orbit_theme = orbit_theme_choice;
    orbit_new_theme = orbit_first_clear = 0;
    motion_reset(level, seed, orbit_difficulty);
    frames_left = LEVEL_FRAMES;
    second_clock = 0;
    seconds = 60u;
    state = ORBIT_PLAY;
    fx_clear();
}

static void show_result(uint8_t next_state) {
    state = next_state;
    result_frames = next_state == ORBIT_CLEAR ? CLEAR_FRAMES : RESULT_FRAMES;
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
    audio_pause();
}

static void pause_input(uint8_t pressed) {
    if (pressed & (J_START | J_B)) {
        state = paused_from;
        audio_resume();
    } else if (pressed & J_A) {
        if (orbit_pause_choice == ORBIT_PAUSE_HOME) {
            show_title();
        } else {
            audio_resume();
            if (orbit_pause_choice == ORBIT_PAUSE_RESTART) {
                /* A paused result may be replayed before advancing. */
                if (paused_from == ORBIT_CLEAR && orbit_clear_perfect) --orbit_campaign_perfect;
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
    uint8_t campaign_cleared = CAMPAIGN_CLEARED;
    uint8_t last_choice = campaign_cleared ? ORBIT_RUN_QUICK_PLAY : ORBIT_HARD;
    if (pressed & J_B) {
        state = ORBIT_READY;
    } else if (pressed & (J_A | J_START)) {
        if (orbit_run_choice == ORBIT_RUN_QUICK_PLAY) {
            state = ORBIT_LEVEL_SELECT;
        } else if (orbit_run_choice == ORBIT_EASY || campaign_cleared) {
            orbit_difficulty = orbit_run_choice;
            orbit_quick_play = 0;
            orbit_campaign_time = 0;
            campaign_fraction = 29863u;
            orbit_campaign_stuns = 0;
            orbit_campaign_perfect = orbit_campaign_new_best = 0;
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
    uint8_t was_stunned, was_firing, cleared, was_recovering;
    cpu_fast();
    NR52_REG = 0x80u;
    NR50_REG = 0x55u;
    arena_reset();
    motion_reset(level, seed, orbit_difficulty);
    load_theme_progress();
    records_load();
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
        } else if (state == ORBIT_WIN || state == ORBIT_STATS) {
            if (orbit_quick_play) {
                if (pressed & J_A) {
                    start_level();
                } else if (pressed & (J_B | J_START)) {
                    state = ORBIT_LEVEL_SELECT;
                    title_music_start();
                }
            } else if (pressed & J_START) {
                show_title();
                open_difficulty();
                if (orbit_first_clear) orbit_run_choice = ORBIT_HARD;
            } else if (pressed & J_SELECT) {
                state = state == ORBIT_WIN ? ORBIT_STATS : ORBIT_WIN;
            } else if (pressed & J_B) {
                state = ORBIT_WIN;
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
                     THEME_AVAILABLE(orbit_theme_cursor)) {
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
            if (!orbit_quick_play) campaign_tick();
            was_stunned = orbit_stun;
            was_recovering = orbit_recovery_frames;
            can_fire = motion_tick(held);
            if (was_recovering && !orbit_recovery_frames) audio_play(ORBIT_SFX_RECOVER);
            if (orbit_stun > was_stunned) {
                attempt_perfect = 0;
                if (!orbit_quick_play) ++orbit_campaign_stuns;
                audio_play(ORBIT_SFX_STUN);
                fx_ship_stun((uint8_t)(orbit_ship_x / ORBIT_FP), (uint8_t)(orbit_ship_y / ORBIT_FP));
            }
            if (can_fire && (pressed & (J_A | J_B))) {
                ship_x = (uint8_t)(orbit_ship_x / ORBIT_FP);
                ship_y = (uint8_t)(orbit_ship_y / ORBIT_FP);
                was_firing = orbit_shot.active;
                arena_fire((pressed & J_A) ? 0 : 1, ship_x, ship_y);
                if (!was_firing && orbit_shot.active) audio_play(ORBIT_SFX_FIRE);
            }
            /* A Game Boy frame runs at approximately 59.727 Hz. */
            second_clock += 1000u;
            if (second_clock >= 59727u && seconds != 0) {
                second_clock -= 59727u;
                --seconds;
                if (seconds && seconds <= 5) audio_play(ORBIT_SFX_COUNTDOWN);
            }
            orbit_divider_broken = orbit_isolations_this_cut = 0;
            cleared = arena_tick();
            if (orbit_divider_broken) {
                attempt_perfect = 0;
                audio_play(ORBIT_SFX_BREAK);
            }
            if (orbit_isolations_this_cut) audio_play(ORBIT_SFX_ISOLATE);
            if (orbit_isolations_this_cut == 2) audio_play(ORBIT_SFX_ISOLATE);
            if (cleared) {
                record_clear();
                if (!orbit_quick_play && level == ORBIT_LAST_SECTOR) {
                    audio_play(ORBIT_SFX_CAMPAIGN_CLEAR);
                    if (orbit_campaign_new_best) audio_play(ORBIT_SFX_RECORD);
                } else {
                    audio_play(ORBIT_SFX_SECTOR_CLEAR);
                    if (orbit_clear_new_best) audio_play(ORBIT_SFX_RECORD);
                }
                if (orbit_quick_play) {
                    show_result(ORBIT_WIN);
                } else if (level == ORBIT_LAST_SECTOR) {
                    reward_campaign();
                    show_result(ORBIT_WIN);
                } else {
                    show_result(ORBIT_CLEAR);
                }
            } else if (--frames_left == 0) {
                show_result(ORBIT_RETRY);
            }
        } else if ((state == ORBIT_CLEAR && (pressed & J_A)) || --result_frames == 0) {
            if (state == ORBIT_CLEAR) ++level;
            start_level();
        }
        if (state == ORBIT_READY || state == ORBIT_DIFFICULTY ||
            state == ORBIT_THEMES || state == ORBIT_GUIDE || state == ORBIT_LEVEL_SELECT) title_music_tick();
        if (prior_state != ORBIT_PLAY && pressed) {
            if (pressed & (J_A | J_B | J_START | J_SELECT)) audio_play(ORBIT_SFX_CONFIRM);
            else if (prior_state != ORBIT_GUIDE) audio_play(ORBIT_SFX_MENU_TICK);
        }
        audio_tick();
        render_frame(level, seconds, state);
        if (state != ORBIT_PAUSED) fx_frame();
        if (state != ORBIT_PLAY || prior_state != ORBIT_PLAY) processed_frame = vblank_count;
    }
}
