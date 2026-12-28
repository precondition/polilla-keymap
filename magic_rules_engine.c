// Copyright 2026 precondition
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H
#include <string.h>
#include "precondition_keymap.h"
#include "magic_rules.h"
#include "magic_rules_engine.h"
#include "get_closest_home_keypos.c"

// The characters typed by the keycodes from KC_1 to KC_SLASH: a pair for each key,
// without and with Shift. In the order of the keycodes: the position gives the
// keycode. The letters are not in it because they are computed. \0 is for the keys
// that have no other character with Shift, and for KC_NONUS_HASH, which US keyboards
// do not have.
static const char ascii_shift_pairs[] = "1!2@3#4$5%6^7&8*9(0)\n\0\e\0\b\0\t\0  -_=+[{]}\\|\0\0;:'\"`~,<.>/?";

#define SYMBOL_LENGTH 3 // bytes

uint16_t last_summoned_keycode;
const char *last_summoned_text = "";

// Types a key as if it had been tapped, including the keys that tap_code16()
// does not support, e.g. OS_RSFT.
static void summon_key(uint16_t keycode) {
    if (keycode == KC_QUOTE || keycode == KC_DOUBLE_QUOTE || keycode == KC_GRAVE) {
        tap_dead_key(keycode);
    } else if (keycode <= QK_MODS_MAX) {
        tap_code16(keycode);
    } else {
        const action_t action = action_for_keycode(keycode);
        keyrecord_t record = {.event.pressed = true, .tap.count = 1};
        process_action(&record, action);
        record.event.pressed = false;
        process_action(&record, action);
    }
}

static uint16_t get_same_finger_home_key(uint8_t i) {
    const keypos_t home_keypos = get_closest_home_keypos(prev_keypos(i));
    const uint16_t home_keycode = keymap_key_to_keycode(layer_switch_get_layer(home_keypos), home_keypos);
    return IS_QK_MOD_TAP(home_keycode) ? GET_TAP_KC(home_keycode) : home_keycode;
}

static uint16_t ascii_to_keycode(char character) {
    if (character >= 'a' && character <= 'z') { return character - 'a' + KC_A; }
    if (character >= 'A' && character <= 'Z') {
        const uint16_t letter = character - 'A' + KC_A;
        // Caps word uses Caps Lock, which Shift would invert.
        return caps_word_on ? letter : S(letter);
    }
    for (uint8_t i = 0; i < sizeof(ascii_shift_pairs); ++i) {
        if (ascii_shift_pairs[i] == character) {
            const uint16_t key = KC_1 + i / 2;
            return i % 2 ? S(key) : key;
        }
    }
    return KC_NO;
}

char keycode_to_ascii(uint16_t keycode) {
    if (IS_QK_MOD_TAP(keycode) || IS_QK_LAYER_TAP(keycode)) {
        keycode = GET_TAP_KC(keycode);
    }
    const bool is_shifted = keycode & QK_LSFT;
    keycode &= ~QK_LSFT;
    if (KC_A <= keycode && keycode <= KC_Z) {
        return keycode - KC_A + (is_shifted ? 'A' : 'a');
    }
    if (KC_1 <= keycode && keycode <= KC_SLASH) {
        return ascii_shift_pairs[(keycode - KC_1) * 2 + is_shifted];
    }
    return '\0';
}

// The preceding text is built from the end to the start because the last key
// comes first in the history. These return the new start of the text.
static char *prepend(char *typed, const char *text, uint8_t length) {
    return memcpy(typed - length, text, length);
}

static char *prepend_key(char *typed, uint16_t keycode) {
    for (uint8_t i = 0; i < ARRAY_SIZE(magic_symbols); ++i) {
        if (magic_symbols[i].keycode == keycode) {
            return prepend(typed, magic_symbols[i].symbol, SYMBOL_LENGTH);
        }
    }

    // \0 does not match any rule, so it hides the keys before this one.
    *--typed = keycode_to_ascii(keycode);
    return typed;
}

#define MAX_SUMMONED_TEXT_LENGTH 16 // bytes to remember, enough for the rules to match

static char *prepend_last_summoned_text(char *typed) {
    const char *text = last_summoned_text;
    if (*text == SEE_LAST_SUMMONED_KEYCODE[0]) {
        return prepend_key(typed, last_summoned_keycode);
    }
    if (*text == HOME_OF_LAST[0] || *text == HOME_OF_PENULTIMATE[0]) {
        ++text;
        if (!*text) {
            return prepend_key(typed, last_summoned_keycode);
        }
    }
    const uint8_t length = strlen(text);
    const uint8_t remembered = MIN(length, MAX_SUMMONED_TEXT_LENGTH);
    return prepend(typed, text + length - remembered, remembered);
}

// Returns the start of the text.
static const char *build_preceding_text(char *typed) {
    bool has_summoned_text = false;
    for (uint8_t i = 0; i < PREV_KEYS_WINDOW_LENGTH; ++i) {
        const uint16_t keycode = prev_keycode(i);
        const bool is_magic = keycode == MAGIC_L || keycode == MAGIC_R;
        const bool is_shortcut = prev_mods[i] & ~(MOD_MASK_SHIFT | MOD_BIT(KC_RALT));
        // Only what the last magic key summoned is known.
        if ((i > 0 && is_shortcut) || (is_magic && has_summoned_text)) {
            break;
        }

        if (i == 0 || !is_magic) {
            // Shift would hide the other keys, e.g. QK_REP, from magic_symbols.
            const bool is_shifted_basic = IS_QK_BASIC(keycode) && prev_mods[i] & MOD_MASK_SHIFT;
            typed = prepend_key(typed, is_shifted_basic ? S(keycode) : keycode);
        }
        if (is_magic) {
            typed = prepend_last_summoned_text(typed);
            has_summoned_text = true;
        }
    }
    return typed;
}

// Whether the first character of the pattern, or one of its ANY_OF, matches.
// Moves to the next one.
static bool match_character(const char **pattern, char typed) {
    // The rules are in lowercase.
    if (typed >= 'A' && typed <= 'Z') { typed += 'a' - 'A'; }
    const char *c = *pattern;
    bool is_same = false;
    if (*c == ANY_OF_START[0]) {
        while (*++c != ANY_OF_END[0]) {
            is_same |= *c == typed;
        }
    } else {
        is_same = *c == typed;
    }
    *pattern = c + 1;
    return is_same;
}

// Whether the preceding text ends with this pattern.
static bool is_match(const char *pattern, const char *typed, const char *typed_end) {
    for (; typed < typed_end; ++typed) {
        const char *next = pattern;
        const char *c = typed;
        while (*next && c < typed_end && match_character(&next, *c)) {
            ++c;
        }
        if (!*next && c == typed_end) {
            return true;
        }
    }
    return false;
}

static const char *find_summoned_text(const char *rules, uint16_t size) {
    const char *const rules_end = rules + size - 1; // without the final \0 of C
    // The summoned text and one symbol per key
    char typed[MAX_SUMMONED_TEXT_LENGTH + PREV_KEYS_WINDOW_LENGTH * SYMBOL_LENGTH];
    char *const typed_end = typed + sizeof(typed);
    const char *const typed_start = build_preceding_text(typed_end);

    const char *rule = rules;
    while (rule < rules_end) {
        const char *summoned = rule + strlen(rule) + 1;
        if (is_match(rule, typed_start, typed_end)) {
            return summoned;
        }
        rule = summoned + strlen(summoned) + 1;
    }
    return HOME_OF_LAST;
}

void summon(uint16_t keycode) {
    summon_key(keycode);
    last_summoned_keycode = keycode;
    last_summoned_text = SEE_LAST_SUMMONED_KEYCODE;
}

// Like send_string(), but it handles the home keys and `base_dead_keys`, and
// updates last_summoned_keycode and last_summoned_text.
void process_magic_key(uint16_t magic_keycode) {
    const char *text = magic_keycode == MAGIC_L
        ? find_summoned_text(magic_left_rules, sizeof(magic_left_rules))
        : find_summoned_text(magic_right_rules, sizeof(magic_right_rules));
    const char *const summoned_text = text;

    const bool is_home_of_last = *text == HOME_OF_LAST[0];
    if (is_home_of_last || *text == HOME_OF_PENULTIMATE[0]) {
        ++text;
        summon(get_same_finger_home_key(is_home_of_last ? 0 : 1));
    }
    while (*text) {
        const char character = *text++;
        if (character != SS_QMK_PREFIX) {
            summon(ascii_to_keycode(character));
            continue;
        }
        const char action = *text++;
        const uint8_t keycode = *text++;
        if (action == SS_TAP_CODE) {
            summon(keycode);
        } else if (action == SS_DOWN_CODE) {
            // Weak mods do not release the Shift that I may be holding.
            register_weak_mods(MOD_BIT(keycode));
        } else {
            unregister_weak_mods(MOD_BIT(keycode));
        }
    }
    // Last, because summon() changes it.
    last_summoned_text = summoned_text;
}
