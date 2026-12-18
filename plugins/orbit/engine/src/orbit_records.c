#pragma bank 255
#include "orbit.h"

uint16_t orbit_sector_best[2][ORBIT_LAST_SECTOR];
uint8_t orbit_sector_stars[2];
uint16_t orbit_clear_time, orbit_clear_previous_best;
uint8_t orbit_clear_perfect, orbit_clear_new_best;
uint32_t orbit_campaign_time, orbit_campaign_best[2];
uint16_t orbit_campaign_stuns;
uint8_t orbit_campaign_perfect, orbit_campaign_new_best;

/* Keep the published game's five-byte settings at BFF8 intact. Records
 * occupy a separate block in the same bank, with a versioned signature. */
#define RECORDS ((volatile uint8_t *)0xbfc0u)
#define RECORD_VERSION 1

static uint8_t transfer(uint8_t writing, uint8_t *bytes, uint8_t count, uint8_t offset) {
    while (count--) {
        if (writing) RECORDS[offset] = *bytes;
        else *bytes = RECORDS[offset];
        ++bytes;
        ++offset;
    }
    return offset;
}

static void records_access(uint8_t writing) {
    uint8_t offset;
    *(volatile uint8_t *)0x0000u = 0x0au;
    *(volatile uint8_t *)0x4000u = 3;
    if (writing || (RECORDS[0] == 'S' && RECORDS[1] == 'R' && RECORDS[2] == RECORD_VERSION)) {
        if (writing) RECORDS[0] = 0;
        offset = transfer(writing, (uint8_t *)orbit_sector_best, sizeof orbit_sector_best, 3);
        offset = transfer(writing, orbit_sector_stars, sizeof orbit_sector_stars, offset);
        transfer(writing, (uint8_t *)orbit_campaign_best, sizeof orbit_campaign_best, offset);
        if (writing) {
            RECORDS[2] = RECORD_VERSION;
            RECORDS[1] = 'R';
            RECORDS[0] = 'S';
        }
    }
    *(volatile uint8_t *)0x4000u = 0;
    *(volatile uint8_t *)0x0000u = 0;
}

void records_load(void) BANKED {
    /* Blank and pre-records saves retain the zero-initialized tables. */
    records_access(0);
}

void records_save(void) BANKED {
    records_access(1);
}

void records_campaign_finish(uint8_t difficulty) BANKED {
    uint32_t previous = orbit_campaign_best[difficulty];
    orbit_campaign_new_best = !previous || orbit_campaign_time < previous;
    if (orbit_campaign_new_best) orbit_campaign_best[difficulty] = orbit_campaign_time;
}
