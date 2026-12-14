#pragma bank 255
#include <gb/gb.h>
#include "orbit.h"

#define FRAMES_PER_STEP 5u
#define TITLE_AUDIO_OUTPUTS 0xffu
#define GAME_AUDIO_OUTPUTS 0x11u

/*
 * Splitshift title cue. Eight measures at about 179 BPM, with a swept
 * quarter-note kick, offbeat wave bass, syncopated rave stabs and a high
 * arpeggio that answers the lead in the second half of the loop.
 */
enum LeadNote {
    REST, HOLD, C5, D5, Eb5, F5, G5, Ab5, Bb5, B5,
    C6, D6, Eb6, F6, G6, Ab6, Bb6
};
enum BassNote { LOW_C, LOW_Ab, LOW_Eb, LOW_Bb, LOW_F, LOW_G };

static const uint16_t lead_pitch[] = {
    0, 0, 1798, 1825, 1837, 1860, 1881, 1890, 1907, 1915,
    1923, 1936, 1942, 1954, 1964, 1969, 1978
};
static const uint16_t bass_pitch[][2] = {
    {1046,1547}, {1417,1732}, {1205,1627},
    {1486,1767}, {1297,1673}, {1379,1714}
};
static const uint8_t bass_line[] = {
    LOW_C, LOW_Ab, LOW_Eb, LOW_Bb, LOW_F, LOW_Ab, LOW_G, LOW_G
};
static const uint8_t lead[][16] = {
    {REST,C5,REST,C5, Eb5,HOLD,REST,G5, REST,C5,REST,Bb5, G5,HOLD,Eb5,REST},
    {REST,C5,REST,C5, Ab5,HOLD,REST,Eb5, REST,Ab5,REST,G5, Eb5,HOLD,D5,REST},
    {REST,Eb5,REST,Eb5, G5,HOLD,REST,Bb5, REST,G5,REST,Eb5, F5,HOLD,G5,REST},
    {REST,D5,REST,D5, F5,HOLD,REST,Bb5, REST,F5,REST,D5, C5,REST,D5,F5},
    {REST,F5,Ab5,C6, F6,REST,C6,Ab5, REST,F5,Ab5,C6, G6,REST,F6,REST},
    {REST,Ab5,C6,Eb6, Ab6,REST,Eb6,C6, REST,Ab5,C6,G6, Eb6,REST,C6,REST},
    {REST,G5,D6,G6, Bb6,REST,G6,D6, REST,G5,B5,D6, F6,REST,D6,REST},
    {REST,G5,B5,D6, G6,REST,F6,D6, REST,B5,G5,F5, D5,REST,B5,REST}
};

/* A bright saw-shaped wave, with a softened turn to keep the bass behind
 * the kick. Two volume and length settings articulate the low/high notes. */
static const uint8_t bass_wave[] = {
    0x13,0x57,0x9b,0xdf,0xff,0xee,0xdd,0xcc,
    0xbb,0xaa,0x99,0x88,0x77,0x66,0x44,0x21
};

static uint8_t frame_countdown;
static uint8_t step;
static uint8_t bar;

static void play_kick(void) {
    const uint16_t pitch = 1424u;
    NR10_REG = 0x1bu;
    NR11_REG = 0x2au;
    NR12_REG = 0xd2u;
    NR13_REG = (uint8_t)pitch;
    NR14_REG = 0xc0u | (uint8_t)(pitch >> 8);
}

static void play_lead(uint8_t note) {
    uint16_t pitch;
    if (note == HOLD) return;
    if (note == REST) {
        NR22_REG = 0;
        return;
    }
    pitch = lead_pitch[note];
    if (note >= C6) {
        /* Thin, fast-decaying pulses sound like an answer from a second voice. */
        NR21_REG = 0x00u;
        NR22_REG = 0x71u;
    } else {
        NR21_REG = 0x80u;
        NR22_REG = 0x92u;
    }
    NR23_REG = (uint8_t)pitch;
    NR24_REG = 0x80u | (uint8_t)(pitch >> 8);
}

static void play_bass(uint16_t pitch, uint8_t pickup) {
    NR31_REG = pickup ? 240u : 223u;
    NR32_REG = pickup ? 0x60u : 0x40u;
    NR33_REG = (uint8_t)pitch;
    NR34_REG = 0xc0u | (uint8_t)(pitch >> 8);
}

static void play_noise(uint8_t position) {
    if (position == 4 || position == 12) {
        NR41_REG = 46u;
        NR42_REG = 0x82u;
        NR43_REG = 0x33u;
    } else if ((position & 3u) == 2) {
        NR41_REG = 54u;
        NR42_REG = 0x51u;
        NR43_REG = 0x12u;
    } else if (position == 15) {
        NR41_REG = 59u;
        NR42_REG = 0x31u;
        NR43_REG = 0x22u;
    } else {
        return;
    }
    NR44_REG = 0xc0u;
}

void title_music_start(void) BANKED {
    uint8_t index;
    NR51_REG = 0;
    NR12_REG = 0;
    NR22_REG = 0;
    NR30_REG = 0;
    NR42_REG = 0;
    for (index = 0; index < sizeof(bass_wave); ++index) {
        AUD3WAVE[index] = bass_wave[index];
    }
    NR30_REG = 0x80u;
    frame_countdown = 0;
    bar = 0;
    step = 0;
    NR51_REG = TITLE_AUDIO_OUTPUTS;
}

void title_music_tick(void) BANKED {
    uint8_t beat;
    if (frame_countdown) {
        --frame_countdown;
        return;
    }
    frame_countdown = FRAMES_PER_STEP - 1u;
    beat = step & 3u;
    if (!beat) play_kick();
    play_lead(lead[bar][step]);
    if (beat == 2) {
        play_bass(bass_pitch[bass_line[bar]][0], 0);
    } else if ((step & 7u) == 7u) {
        play_bass(bass_pitch[bass_line[bar]][1], 1);
    }
    play_noise(step);
    if (++step == 16u) {
        step = 0;
        if (++bar == sizeof(bass_line)) bar = 0;
    }
}

void title_music_stop(void) BANKED {
    NR51_REG = 0;
    NR12_REG = 0;
    NR10_REG = 0;
    NR22_REG = 0;
    NR30_REG = 0;
    NR42_REG = 0;
    NR51_REG = GAME_AUDIO_OUTPUTS;
}
