// Copyright 2026 precondition
// SPDX-License-Identifier: GPL-2.0-or-later

// Runs the keymap on the computer, with the real code of QMK. See type.sh and
// compare_typing.sh.
//
// simulator type KEY…             prints what each key types
// simulator random SEED EVENTS    presses random keys and prints everything
// simulator seq STEP…             +KEY presses, _KEY releases and a number waits
//                                 that many ms. Prints everything.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "quantum.h"
#include "host.h"
#include "host_driver.h"
#include "timer.h"
#include "precondition_keymap.h"

// Not from magic_rules_engine.h, which older commits do not have
extern uint16_t last_summoned_keycode;

void advance_time(uint32_t ms);

// What the platform and the keyboard normally provide
static matrix_row_t pressed_keys[MATRIX_ROWS];
void matrix_init(void) {}
uint8_t matrix_scan(void) { return 1; }
matrix_row_t matrix_get_row(uint8_t row) { return pressed_keys[row]; }
void matrix_print(void) {}
void led_set(uint8_t leds) {}
void bootloader_jump(void) {}
void mcu_reset(void) {}

static bool is_random;
static uint8_t leds;
static report_keyboard_t last_report;

int8_t sendchar(uint8_t c) {
    if (is_random) { putchar(c); }
    return 0;
}

static uint8_t get_leds(void) { return leds; }

static bool has_key(const report_keyboard_t *report, uint8_t key) {
    return memchr(report->keys, key, KEYBOARD_REPORT_KEYS) != NULL;
}

static void print_key(uint8_t mods, uint8_t key) {
    static const char lower[] = "1234567890\n\e\b\t -=[]\\#;'`,./";
    static const char upper[] = "!@#$%^&*()\n\e\b\t _+{}|~:\"~<>?";
    const bool is_shifted = mods & MOD_MASK_SHIFT;
    if (mods & ~MOD_MASK_SHIFT) { printf("<mods %02X>", mods); }
    if (key >= KC_A && key <= KC_Z) {
        putchar(key - KC_A + (is_shifted != ((leds >> 1) & 1) ? 'A' : 'a'));
    } else if (key == KC_SPC) {
        printf(is_shifted ? "⇧␣" : "␣");
    } else if (key == KC_ENT) {
        printf(is_shifted ? "⇧⏎" : "⏎");
    } else if (key == KC_ESC) {
        printf("⎋");
    } else if (key == KC_INS && is_shifted) {
        printf("<paste>");
    } else if (key >= KC_1 && key <= KC_SLSH && key != KC_BSPC && key != KC_TAB) {
        putchar((is_shifted ? upper : lower)[key - KC_1]);
    } else {
        printf("<%s%s>", is_shifted ? "⇧" : "", get_keycode_string(key));
    }
}

static void send_keyboard(report_keyboard_t *report) {
    if (is_random) {
        printf("%u K %02X", timer_read32(), report->mods);
        for (uint8_t i = 0; i < KEYBOARD_REPORT_KEYS; ++i) {
            if (report->keys[i]) { printf(" %02X", report->keys[i]); }
        }
        putchar('\n');
    }
    for (uint8_t i = 0; i < KEYBOARD_REPORT_KEYS; ++i) {
        const uint8_t key = report->keys[i];
        if (key && !has_key(&last_report, key)) {
            if (!is_random) { print_key(report->mods, key); }
            if (key == KC_CAPS) { leds ^= 1 << 1; }
        }
    }
    last_report = *report;
}

static void send_nkro(report_nkro_t *report) {}

static void send_mouse(report_mouse_t *report) {
    if (is_random) {
        printf("%u M %02X %d %d %d %d\n", timer_read32(), report->buttons, report->x, report->y, report->v, report->h);
    }
}

static void send_extra(report_extra_t *report) {
    if (is_random) {
        printf("%u E %u %04X\n", timer_read32(), report->report_id, report->usage);
    } else if (report->usage) {
        printf("<media key %X>", report->usage);
    }
}

static host_driver_t driver = {get_leds, send_keyboard, send_nkro, send_mouse, send_extra};

static void run(uint32_t ms) {
    while (ms--) {
        advance_time(1);
        keyboard_task();
    }
}

static void press(uint8_t position) { pressed_keys[position / MATRIX_COLS] |= 1 << (position % MATRIX_COLS); }
static void release(uint8_t position) { pressed_keys[position / MATRIX_COLS] &= ~(1 << (position % MATRIX_COLS)); }

// Returns the position on the base layer of a key like « s », « ; », « MAGIC_L »
// or « 4,7 » (row,column).
static uint8_t find_key(const char *name) {
    static const struct { const char *name; uint16_t keycode; } names[] = {
        {"MAGIC_L", MAGIC_L}, {"MAGIC_R", MAGIC_R}, {"REP", QK_REP}, {"SHIFT", OS_RSFT}, {"SPACE", KC_SPC},
        {"ENTER", KC_ENT}, {"ESC", KC_ESC}, {"TAB", KC_TAB}, {"BSPC", KC_BSPC}, {"LAEDER", LAEDER},
        {"SYM", OSL(_SYM)}, {"WIN_TOG", WIN_TOG}, {"é", E_ACUTE}, {"è", E_GRAVE}, {"ç", C_CDILA}, {"'", KC_QUOT}, {".", KC_DOT},
        {"-", KC_MINS}, {"/", KC_SLSH}, {":", KC_COLN},
    };
    unsigned row, col;
    if (sscanf(name, "%u,%u", &row, &col) == 2 && row < MATRIX_ROWS && col < MATRIX_COLS) {
        return row * MATRIX_COLS + col;
    }
    uint16_t wanted = KC_NO;
    if (!name[1] && name[0] >= 'a' && name[0] <= 'z') { wanted = name[0] - 'a' + KC_A; }
    for (uint8_t i = 0; i < ARRAY_SIZE(names); ++i) {
        if (strcmp(name, names[i].name) == 0) { wanted = names[i].keycode; }
    }
    for (uint8_t position = 0; wanted && position < MATRIX_ROWS * MATRIX_COLS; ++position) {
        const uint16_t keycode = keymap_key_to_keycode(0, (keypos_t){.row = position / MATRIX_COLS, .col = position % MATRIX_COLS});
        const bool is_tap_hold = IS_QK_MOD_TAP(keycode) || IS_QK_LAYER_TAP(keycode);
        if (keycode == wanted || (is_tap_hold && (keycode & 0xFF) == wanted)) { return position; }
    }
    fprintf(stderr, "« %s » is not on the base layer. Use its row,column.\n", name);
    exit(1);
}

static void type(int count, char **keys) {
    for (int i = 0; i < count; ++i) {
        printf("%-10s ", keys[i]);
        // « t+u » holds T, which is Ctrl on the home row, while tapping U.
        char *key = strchr(keys[i], '+');
        int held = -1;
        if (key && key != keys[i] && key[1]) {
            *key++ = '\0';
            held = find_key(keys[i]);
            press(held);
            run(TAPPING_TERM + 50);
        } else {
            key = keys[i];
        }
        const uint8_t position = find_key(key);
        press(position);
        run(40);
        release(position);
        run(60);
        if (held >= 0) {
            release(held);
            run(60);
        }
        putchar('\n');
    }
}

static void sequence(int count, char **steps) {
    for (int i = 0; i < count; ++i) {
        const char *step = steps[i];
        if (step[0] == '+') {
            press(find_key(step + 1));
        } else if (step[0] == '_') {
            release(find_key(step + 1));
        } else {
            run(atoi(step));
        }
    }
    run(500);
}

static uint32_t seed;
static uint32_t random_below(uint32_t limit) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed % limit;
}

// Mostly letters, with a lot of magic, repeat, Shift and layer keys
static uint8_t pick_key(void) {
#define POSITION(row, col) ((row) * MATRIX_COLS + (col))
    static const uint8_t thumbs[] = {POSITION(4, 2), POSITION(4, 3), POSITION(4, 8), POSITION(4, 9)};
    const uint32_t percent = random_below(100);
    if (percent < 28) { return random_below(2) ? POSITION(4, 4) : POSITION(4, 7); }
    if (percent < 40) { return thumbs[random_below(ARRAY_SIZE(thumbs))]; }
    if (percent < 45) { return POSITION(2, 0); }
    if (percent < 48) { return POSITION(2, 8); }
    if (percent < 90) { return POSITION(1 + random_below(3), random_below(MATRIX_COLS)); }
    if (percent < 91) { return POSITION(4, 0); }
    return random_below(MATRIX_ROWS * MATRIX_COLS);
}

static void type_randomly(uint32_t events) {
    int held = -1;
    for (uint32_t i = 0; i < events; ++i) {
        const uint8_t position = pick_key();
        if (position == held) { continue; }
        press(position);
        printf("# %u press %u,%u\n", i, position / MATRIX_COLS, position % MATRIX_COLS);
        run(1 + random_below(40));
        if (held >= 0) {
            release(held);
            held = -1;
            run(1 + random_below(30));
        }
        if (random_below(100) < 12) { run(180 + random_below(100)); } // hold it
        if (random_below(100) < 25) {
            held = position; // roll over the next key
        } else {
            release(position);
            run(1 + random_below(60));
        }
        if (random_below(100) < 4) { run(random_below(900)); }
        printf("= %lX %04X %u\n", (unsigned long)layer_state, last_summoned_keycode, is_windows);
    }
}

int main(int argc, char **argv) {
    const bool is_sequence = argc > 2 && strcmp(argv[1], "seq") == 0;
    is_random = argc == 4 && strcmp(argv[1], "random") == 0;
    if (!is_random && !is_sequence && (argc < 3 || strcmp(argv[1], "type") != 0)) {
        fprintf(stderr, "Usage: %s type KEY… | random SEED EVENTS | seq STEP…\n", argv[0]);
        return 1;
    }
    timer_init();
    keyboard_setup();
    keyboard_init();
    host_set_driver(&driver);
    run(1000);
    if (is_sequence) {
        is_random = true; // print every report
        sequence(argc - 2, argv + 2);
    } else if (is_random) {
        seed = atoi(argv[2]) * 2654435761u + 1;
        type_randomly(atoi(argv[3]));
    } else {
        type(argc - 2, argv + 2);
    }
}
