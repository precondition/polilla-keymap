// Copyright 2026 precondition
// SPDX-License-Identifier: GPL-2.0-or-later

// Prints the keylogs on the console. It writes directly with sendchar() because
// uprintf() costs more than 1 kB.
#include "key_log.h"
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

void log_key(const key_log_t *log) {
    log_hex(log->keycode, 4);
    log_dec(log->row);
    log_dec(log->col);
    log_hex(log->layers, 1);
    log_dec(log->pressed);
    log_hex(log->mods, 2);
    log_hex(log->oneshot_mods, 2);
    log_dec(log->tap_count);
    // Do not get both names before printing them: get_keycode_string() always
    // reuses the same buffer, so the log would say « KC_E KC_E » instead of
    // « MAGIC_R KC_E ».
    log_string(get_keycode_string(log->keycode));
    sendchar('\t');
    log_string(log->summoned_keycode ? get_keycode_string(log->summoned_keycode) : "KC_NO");
    sendchar('\n');
}
