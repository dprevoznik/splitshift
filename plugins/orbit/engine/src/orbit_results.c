#pragma bank 255
#include "orbit_menu.h"

static uint8_t last_sector, last_mode;

void reset_level_selection(void) BANKED {
    last_sector = 0;
    last_mode = 255;
}

static void digits(char *out, uint16_t value, uint8_t width) {
    while (width) {
        out[--width] = '0' + value % 10;
        value /= 10;
    }
}

static void sector_time(uint8_t row, const char *label, uint16_t time) {
    char value[] = "--.--";
    if (time) {
        digits(value, time / 100, 2);
        digits(value + 3, time % 100, 2);
    }
    write_text(4, row, label, PAUSE_PALETTE);
    write_text(11, row, value, PAUSE_PALETTE);
}

void draw_level_selection(void) BANKED {
    uint8_t index;
    char label[] = " 1 ";
    uint8_t mode = orbit_quick_difficulty;
    if (last_mode == mode && last_sector == orbit_sector_choice) return;
    last_mode = mode;
    last_sector = orbit_sector_choice;
    if (mode == ORBIT_HARD) center_text(12, "SELECT  HARD", 3);
    else center_text(12, "SELECT  EASY", PAUSE_PALETTE);
    for (index = 0; index < ORBIT_LAST_SECTOR; ++index) {
        uint8_t selected = index + 1 == last_sector;
        uint8_t x = 4 + (index & 3) * 3;
        uint8_t y = 7 + (index >> 2) * 2;
        label[0] = selected ? '>' : ' ';
        label[1] = '1' + index;
        label[2] = (orbit_sector_stars[mode] & (1u << index)) ? '*' : ' ';
        if (selected) {
            write_text(x, y, label, 3);
        } else {
            write_text(x, y, label, PAUSE_PALETTE);
        }
    }
    sector_time(11, "BEST", orbit_sector_best[mode][last_sector - 1]);
}

static void run_time(uint8_t row, const char *label, uint32_t time) {
    char value[] = "00:00.00";
    uint32_t seconds = time / 100;
    if (seconds >= 6000) {
        digits(value, seconds / 3600, 2);
        value[5] = ':';
        digits(value + 3, seconds / 60 % 60, 2);
        digits(value + 6, seconds % 60, 2);
    } else {
        digits(value, seconds / 60, 2);
        digits(value + 3, seconds % 60, 2);
        digits(value + 6, time % 100, 2);
    }
    if (label) {
        write_text(3, row, label, 1);
        write_text(9, row, value, 3);
    } else {
        center_text(row, value, 1);
    }
}

void draw_results(uint8_t state) BANKED {
    char stuns[] = "00000";
    uint8_t i;
    char perfect[] = "0";
    if (state == ORBIT_CLEAR || orbit_quick_play) {
        center_text(5, "SECTOR CLEAR", 3);
        sector_time(7, "TIME", orbit_clear_time);
        sector_time(8, "BEST", orbit_clear_previous_best);
        if (orbit_clear_new_best) center_text(9, "NEW BEST", 3);
        if (orbit_clear_perfect) center_text(10, "* PERFECT *", 3);
        if (orbit_quick_play) {
            center_text(12, "A PLAY AGAIN", PAUSE_PALETTE);
            center_text(13, "B SECTORS", PAUSE_PALETTE);
        } else {
            center_text(12, "A CONTINUE", PAUSE_PALETTE);
        }
        return;
    }
    if (state == ORBIT_WIN) {
        center_text(3, orbit_difficulty == ORBIT_EASY ? "EASY CLEAR" : "HARD CLEAR", 3);
        run_time(6, 0, orbit_campaign_time);
        if (orbit_campaign_new_best) center_text(7, "NEW BEST", 3);
        if (orbit_new_theme) {
            static const char *const rewards[] = {
                "POND", "DEATH STAR RUN", "JURASSIC BREAKOUT", "PEPPERONI PANIC", "ROUNDUP"
            };
            center_text(9, "THEME UNLOCKED", 1);
            center_text(10, rewards[orbit_new_theme - ORBIT_POND], 3);
            if (orbit_first_clear) center_text(12, "HARD AND QUICK PLAY", 1);
        }
        center_text(14, "SELECT  STATS", 1);
        center_text(16, "START   MENU ", 1);
        return;
    }
    center_text(2, "RUN STATS", 3);
    run_time(5, "TIME", orbit_campaign_time);
    run_time(7, "BEST", orbit_campaign_best[orbit_difficulty]);
    digits(stuns, orbit_campaign_stuns, 5);
    for (i = 0; i < 4 && stuns[i] == '0'; ++i) stuns[i] = ' ';
    perfect[0] += orbit_campaign_perfect;
    write_text(3, 9, "STUNS", 1);
    write_text(12, 9, stuns, 3);
    write_text(3, 11, "PERFECT", 1);
    write_text(16, 11, perfect, 3);
    center_text(15, "B BACK", 1);
}
