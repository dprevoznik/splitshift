#pragma bank 255
#include <gb/gb.h>
#include "orbit.h"
#include "orbit_audio.h"

#define FRAMES_PER_STEP 9u
#define TITLE_AUDIO_OUTPUTS 0xf7u
#define GAME_AUDIO_OUTPUTS 0xbbu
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

/* Pulse 1 handles action sweeps, noise handles breaks and pulse 2 carries
 * cues. A menu cue briefly borrows the title echo without moving the beat. */
static uint8_t menu_frames, paused, isolation_index, pending_chimes;
static uint8_t phrase_length, phrase_step, note_wait, record_pending;

static void reset_cues(void) {
    menu_frames = paused = isolation_index = pending_chimes = 0;
    phrase_length = phrase_step = note_wait = record_pending = 0;
}

static void mute_channels(void) {
    NR12_REG = 0;
    NR22_REG = 0;
    NR32_REG = 0;
    NR42_REG = 0;
}

void title_music_start(void) BANKED {
    uint8_t i;
    reset_cues();
    NR51_REG = 0;
    mute_channels();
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

    if (notes->echo && !menu_frames) {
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
    mute_channels();
    NR10_REG = 0;
    NR30_REG = 0;
    NR51_REG = GAME_AUDIO_OUTPUTS;
}

/* The last cut can isolate two rooms. Even with both chimes and the
 * record tag the sector phrase finishes inside the 72-frame result. */
static const uint16_t chimes[ORBIT_MAX_ROCKS] = {
    1547, 1602, 1649, 1714, 1750, 1798, 1825, 1849, 1881, 1899, 1923, 1936
};

typedef struct {
    uint16_t pitch;
    uint8_t frames;
} CueNote;

/* Starline's opening C-F-G-A figure, extended through the turnaround
 * for a campaign win. */
static const CueNote victory[] = {
    {1798, 6}, {1860, 6}, {1881, 4}, {1899, 12},
    {1798, 6}, {1849, 6}, {1881, 5}, {1936, 10},
    {1923, 5}, {1899, 5}, {1881, 5}, {1860, 16}
};
#define SECTOR_NOTES 4u
#define CAMPAIGN_NOTES (sizeof(victory) / sizeof(*victory))
static const CueNote record_tag[] = {
    {1860, 3}, {1899, 3}, {1923, 3}, {1954, 10}
};

static void cue(uint16_t pitch, uint8_t envelope) {
    NR21_REG = 0x40u;
    NR22_REG = envelope;
    NR23_REG = (uint8_t)pitch;
    NR24_REG = 0x80u | (uint8_t)(pitch >> 8);
}

static void sweep(uint16_t pitch, uint8_t rate, uint8_t envelope, uint8_t length) {
    NR10_REG = rate;
    NR11_REG = 0x80u | length;
    NR12_REG = envelope;
    NR13_REG = (uint8_t)pitch;
    NR14_REG = 0xc0u | (uint8_t)(pitch >> 8);
}

void audio_reset(void) BANKED {
    reset_cues();
    mute_channels();
    NR51_REG = GAME_AUDIO_OUTPUTS;
}

void audio_pause(void) BANKED {
    paused = 1;
    menu_frames = 0;
    mute_channels();
}

void audio_resume(void) BANKED {
    paused = 0;
}

void audio_play(OrbitSound sound) BANKED {
    switch (sound) {
    case ORBIT_SFX_MENU_TICK:
        menu_frames = 3;
        cue(1849, 0x31u);
        break;
    case ORBIT_SFX_CONFIRM:
        menu_frames = 10;
        cue(1798, 0x51u);
        break;
    case ORBIT_SFX_FIRE:
        sweep(1810, 0x1cu, 0x71u, 34);
        break;
    case ORBIT_SFX_BREAK:
        /* A soft wash of long-mode noise for Pond. The other themes
         * get a shorter, brighter burst of metallic short-mode noise. */
        NR41_REG = 20;
        NR42_REG = orbit_theme == ORBIT_POND ? 0x53u : 0x82u;
        NR43_REG = orbit_theme == ORBIT_POND ? 0x44u : 0x2bu;
        NR44_REG = 0xc0u;
        break;
    case ORBIT_SFX_STUN:
        sweep(1680, 0x3bu, 0x93u, 1);
        break;
    case ORBIT_SFX_RECOVER:
    case ORBIT_SFX_COUNTDOWN:
        if (!note_wait && !pending_chimes && !menu_frames)
            cue(sound == ORBIT_SFX_RECOVER ? 1936 : 1825, 0x41u);
        break;
    case ORBIT_SFX_ISOLATE:
        ++pending_chimes;
        menu_frames = 0;
        break;
    case ORBIT_SFX_SECTOR_CLEAR:
    case ORBIT_SFX_CAMPAIGN_CLEAR:
        phrase_length = sound == ORBIT_SFX_SECTOR_CLEAR ? SECTOR_NOTES : CAMPAIGN_NOTES;
        phrase_step = 0;
        break;
    case ORBIT_SFX_RECORD:
        record_pending = 1;
        break;
    }
}

void audio_tick(void) BANKED {
    const CueNote *note;
    if (menu_frames) {
        if (--menu_frames == 6) cue(1860, 0x52u);
    }
    if (paused || (note_wait && --note_wait)) return;
    if (pending_chimes) {
        --pending_chimes;
        cue(chimes[isolation_index], 0x82u);
        if (isolation_index < ORBIT_MAX_ROCKS - 1u) ++isolation_index;
        note_wait = 6;
        return;
    }
    if (phrase_step < phrase_length) {
        note = &victory[phrase_step++];
    } else if (record_pending) {
        note = &record_tag[phrase_step++ - phrase_length];
        if (phrase_step - phrase_length == sizeof(record_tag) / sizeof(*record_tag)) {
            record_pending = 0;
        }
    } else {
        return;
    }
    cue(note->pitch, 0x83u);
    note_wait = note->frames;
}
