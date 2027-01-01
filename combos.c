// Copyright 2021 precondition
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H
#include "precondition_keymap.h"
#include "magic_rules_engine.h"
#ifdef CONSOLE_ENABLE
#include "log_key.h"
#endif

enum combo_events {
    PT_Z,
    SC_SC,
    KB_GRAVE,
    NL_NL,
    OA_OA,
};

const uint16_t PROGMEM P_T_COMBO[]        = {KC_P,     HOME_T,  COMBO_END};
// S first: the key logs list the keys of a combo in the order of its array.
const uint16_t PROGMEM S_C_COMBO[]        = {HOME_S,   KC_C,    COMBO_END};
const uint16_t PROGMEM K_B_COMBO[]        = {KC_K,     KC_B,    COMBO_END};
const uint16_t PROGMEM N_L_COMBO[]        = {HOME_N,   KC_L,    COMBO_END};
const uint16_t PROGMEM O_A_COMBO[]        = {KC_O,     HOME_A,  COMBO_END};

combo_t key_combos[] = {
    [PT_Z]            = COMBO(P_T_COMBO, KC_Z),
    [SC_SC]           = COMBO_ACTION(S_C_COMBO),
    [KB_GRAVE]        = COMBO(K_B_COMBO, KC_GRAVE),
    [NL_NL]           = COMBO_ACTION(N_L_COMBO),
    [OA_OA]           = COMBO_ACTION(O_A_COMBO),
};

// Summons a key like the adaptive swaps do. QMK does not remember the keys of a
// COMBO_ACTION, so this also adds the key to the history for the magic and repeat keys.
// The position is the one of the key in the matrix.
// QMK includes this file after keymap.c, where push_prev_key() is.
static void summon_combo_key(uint16_t keycode, uint8_t row, uint8_t col) {
    // Same mods as what QMK remembers. Before summon(), which uses up the one-shot mods.
    const uint8_t mods = get_mods() | get_weak_mods() | get_oneshot_mods();
    summon(keycode);
    keyrecord_t record = {.event = MAKE_KEYEVENT(row, col, true), .keycode = keycode};
    set_last_record(keycode, &record);
    set_last_mods(mods);
    push_prev_key(&record, keycode, mods);
}

void process_combo_event(uint16_t combo_index, bool pressed) {
    switch (combo_index) {
        case SC_SC:
            if (pressed) {
                summon_combo_key(KC_S, 2, 3);
                summon_combo_key(KC_C, 1, 3);
            }
            break;
        case NL_NL:
            if (pressed) {
                summon_combo_key(KC_N, 2, 2);
                summon_combo_key(KC_L, 1, 2);
            }
            break;
        case OA_OA:
            if (pressed) {
                summon_combo_key(KC_O, 1, 9);
                summon_combo_key(KC_A, 2, 9);
            }
            break;
    }

#ifdef CONSOLE_ENABLE
    if (!is_windows) {
        for (const uint16_t *key = key_combos[combo_index].keys; pgm_read_word(key) != COMBO_END; ++key) {
            log_key(&(key_log_t){
                .keycode      = pgm_read_word(key),
                .row          = 254,
                .col          = 254,
                .layers       = layer_state|default_layer_state,
                .pressed      = pressed,
                .mods         = get_mods(),
                .oneshot_mods = get_oneshot_mods(),
            });
        }
    }
#endif
};
