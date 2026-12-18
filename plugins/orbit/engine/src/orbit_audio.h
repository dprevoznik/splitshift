#ifndef ORBIT_AUDIO_H
#define ORBIT_AUDIO_H

#include <gb/gb.h>

typedef enum {
    ORBIT_SFX_MENU_TICK,
    ORBIT_SFX_CONFIRM,
    ORBIT_SFX_FIRE,
    ORBIT_SFX_BREAK,
    ORBIT_SFX_STUN,
    ORBIT_SFX_RECOVER,
    ORBIT_SFX_COUNTDOWN,
    ORBIT_SFX_ISOLATE,
    ORBIT_SFX_SECTOR_CLEAR,
    ORBIT_SFX_CAMPAIGN_CLEAR,
    ORBIT_SFX_RECORD
} OrbitSound;

void audio_play(OrbitSound sound) BANKED;
void audio_reset(void) BANKED;
void audio_pause(void) BANKED;
void audio_resume(void) BANKED;
void audio_tick(void) BANKED;

#endif
