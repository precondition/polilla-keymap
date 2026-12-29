// Copyright 2026 precondition
// SPDX-License-Identifier: GPL-2.0-or-later

// Prints the keylogs on the console. It writes directly with sendchar() because
// uprintf() costs more than 1 kB.
#include "log_key.h"
#include "precondition_keymap.h"
#include "magic_rules.h"
#include "magic_rules_engine.h"
#include "keycode_string.h"
#include "keycodes.h"
#include "sendchar.h"

static void log_string(const char *string) {
    while (*string) {
        sendchar(*string++);
    }
}

static void log_digits(uint32_t number, uint8_t base, int8_t min_digits) {
    if (number >= base || min_digits > 1) {
        log_digits(number / base, base, min_digits - 1);
    }
    sendchar("0123456789ABCDEF"[number % base]);
}

static void log_dec(uint8_t number) {
    log_digits(number, 10, 1);
    sendchar('\t');
}

static void log_hex(uint32_t number, int8_t min_digits) {
    log_string("0x");
    log_digits(number, 16, min_digits);
    sendchar('\t');
}

// Escapes the control characters, which would break the lines, e.g. « \x0A » for
// Enter.
static void log_character(uint8_t character) {
    if (character < ' ' || character > '~') {
        log_string("\\x");
        log_digits(character, 16, 2);
    } else {
        sendchar(character);
    }
}

// Logs the macros of SEND_STRING like XML tags: SS_TAP(X_LEFT) as « <KC_LEFT/> », and
// SS_LSFT("a") as « <KC_LSFT>a</KC_LSFT> ».
static void log_ss_macro(char action, uint16_t keycode) {
    sendchar('<');
    if (action == SS_UP_CODE) {
        sendchar('/');
    }
    log_string(get_keycode_string(keycode));
    if (action == SS_TAP_CODE) {
        sendchar('/');
    }
    sendchar('>');
}

void log_key(const key_log_t *log) {
    log_hex(log->keycode, 4);
    log_dec(log->row);
    log_dec(log->col);
    log_hex(log->layers, 1);
    log_dec(log->pressed);
    log_hex(log->mods, 2);
    log_hex(log->oneshot_mods, 2);
    log_dec(log->tap_count);
    log_dec(log->repeat_count);
    // Do not get both names before printing them: get_keycode_string() always
    // reuses the same buffer, so the log would say « KC_E KC_E » instead of
    // « MAGIC_R KC_E ».
    log_string(get_keycode_string(log->keycode));
    sendchar('\t');
    if (log->summoned_keycode) {
        log_string(get_keycode_string(log->summoned_keycode));
    }
    sendchar('\t');
    const char *text = log->summoned_text;
    if (text) {
        const bool is_placeholder = *text == SEE_LAST_SUMMONED_KEYCODE[0] || *text == HOME_OF_LAST[0] || *text == HOME_OF_PENULTIMATE[0];
        // If a rule types more after the home key, summoned_keycode is not the
        // home key anymore.
        if (is_placeholder && !text[1]) {
            const char character = keycode_to_ascii(log->summoned_keycode);
            if (character) {
                log_character(character);
            } else {
                log_ss_macro(SS_TAP_CODE, log->summoned_keycode);
            }
        } else {
            while (*text) {
                if (*text == SS_QMK_PREFIX) {
                    log_ss_macro(text[1], (uint8_t)text[2]);
                    text += 3;
                } else {
                    log_character(*text++);
                }
            }
        }
    }
    sendchar('\n');
}
