#pragma bank 255
#include <gb/gb.h>
#include "orbit.h"

#define FRAMES_PER_STEP 9u
#define TITLE_AUDIO_OUTPUTS 0xf7u
#define GAME_AUDIO_OUTPUTS 0x11u
#define HOLD 1u

typedef struct {
    uint16_t lead, echo, bass;
} TitleStep;

/* Starline. Four bars of pulse melody, quiet answering notes and wave bass.
 * Pitch values are hardware periods. Zero rests and HOLD sustains a note. */
static const TitleStep starline[][16] = {
    { /* F */
        {1798, 0, 1673}, {HOLD, 0, HOLD}, {0, 1860, HOLD}, {1860, 0, 0},
        {HOLD, 0, 0}, {HOLD, 0, 0}, {1881, 1881, 1673}, {0, 0, HOLD},
        {1899, 0, 1673}, {HOLD, 0, HOLD}, {HOLD, 1860, HOLD}, {HOLD, 0, 0},
        {0, 0, 1673}, {1881, 0, HOLD}, {HOLD, 1881, 0}, {0, 0, 0},
    },
    { /* C/E */
        {1798, 0, 1650}, {HOLD, 0, HOLD}, {0, 1936, HOLD}, {1849, 0, 0},
        {HOLD, 0, 0}, {HOLD, 0, 0}, {1881, 1798, 1650}, {0, 0, HOLD},
        {1936, 0, 1650}, {HOLD, 0, HOLD}, {HOLD, 1936, HOLD}, {HOLD, 0, 0},
        {0, 0, 1650}, {1923, 0, HOLD}, {HOLD, 1798, 0}, {0, 0, 0},
    },
    { /* Dm */
        {1798, 0, 1602}, {HOLD, 0, HOLD}, {0, 1825, HOLD}, {1860, 0, 0},
        {HOLD, 0, 0}, {HOLD, 0, 0}, {1881, 1899, 1602}, {0, 0, HOLD},
        {1899, 0, 1602}, {HOLD, 0, HOLD}, {HOLD, 1825, HOLD}, {0, 0, 0},
        {0, 0, 1602}, {1860, 0, HOLD}, {HOLD, 1899, 0}, {0, 0, 0},
    },
    { /* Bb */
        {1825, 0, 1486}, {HOLD, 0, HOLD}, {HOLD, 1860, HOLD}, {0, 0, 0},
        {1860, 0, 0}, {HOLD, 0, 0}, {HOLD, 1923, 1486}, {0, 0, HOLD},
        {1923, 0, 1486}, {HOLD, 0, HOLD}, {0, 1860, HOLD}, {1899, 0, 0},
        {HOLD, 0, 1486}, {0, 0, HOLD}, {1881, 1923, 0}, {HOLD, 0, 0},
    },
};

static const uint8_t bass_wave[] = {
    0x89, 0xbc, 0xde, 0xff, 0xfe, 0xed, 0xcb, 0x98,
    0x76, 0x54, 0x32, 0x10, 0x01, 0x12, 0x34, 0x67
};

static uint8_t frame_countdown, bar, step;

static void mute_title_channels(void) {
    NR12_REG = 0;
    NR22_REG = 0;
    NR32_REG = 0;
    NR42_REG = 0;
}

void title_music_start(void) BANKED {
    uint8_t i;
    NR51_REG = 0;
    mute_title_channels();
    NR10_REG = 0;
    NR30_REG = 0;
    for (i = 0; i < sizeof(bass_wave); ++i) AUD3WAVE[i] = bass_wave[i];
    NR30_REG = 0x80u;
    frame_countdown = bar = step = 0;
    NR51_REG = TITLE_AUDIO_OUTPUTS;
}

void title_music_tick(void) BANKED {
    const TitleStep *notes;
    if (frame_countdown) {
        --frame_countdown;
        return;
    }
    frame_countdown = FRAMES_PER_STEP - 1u;
    notes = &starline[bar][step];

    if (!notes->lead) {
        NR12_REG = 0;
    } else if (notes->lead != HOLD) {
        NR11_REG = 0x80u;
        NR12_REG = 0x76u;
        NR13_REG = (uint8_t)notes->lead;
        NR14_REG = 0x80u | (uint8_t)(notes->lead >> 8);
    }

    if (notes->echo) {
        NR21_REG = 0x40u;
        NR22_REG = 0x43u;
        NR23_REG = (uint8_t)notes->echo;
        NR24_REG = 0x80u | (uint8_t)(notes->echo >> 8);
    }

    if (!notes->bass) {
        NR32_REG = 0;
    } else if (notes->bass != HOLD) {
        NR32_REG = 0x60u;
        NR33_REG = (uint8_t)notes->bass;
        NR34_REG = 0x80u | (uint8_t)(notes->bass >> 8);
    }

    if (step == 0 || step == 8u) {
        NR41_REG = 58u;
        NR42_REG = 0x42u;
        NR43_REG = 0x6bu;
        NR44_REG = 0xc0u;
    }

    if (++step == 16u) {
        step = 0;
        if (++bar == sizeof(starline) / sizeof(*starline)) bar = 0;
    }
}

void title_music_stop(void) BANKED {
    NR51_REG = 0;
    mute_title_channels();
    NR10_REG = 0;
    NR30_REG = 0;
    NR51_REG = GAME_AUDIO_OUTPUTS;
}
