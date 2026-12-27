// Copyright 2021 precondition
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H
#include "precondition_keymap.h"
#ifdef CONSOLE_ENABLE
#include "key_log.h"
#endif

enum combo_events {
    BV_Z,
    KB_GRAVE,
    NL_NL,
    OA_OA,
};

const uint16_t PROGMEM B_V_COMBO[]        = {KC_B,     KC_V,    COMBO_END};
const uint16_t PROGMEM K_B_COMBO[]        = {KC_K,     KC_B,    COMBO_END};
const uint16_t PROGMEM N_L_COMBO[]        = {HOME_N,   KC_L,    COMBO_END};
const uint16_t PROGMEM O_A_COMBO[]        = {KC_O,     HOME_A,  COMBO_END};

combo_t key_combos[] = {
    [BV_Z]            = COMBO(B_V_COMBO, KC_Z),
    [KB_GRAVE]        = COMBO(K_B_COMBO, KC_GRAVE),
    [NL_NL]           = COMBO_ACTION(N_L_COMBO),
    [OA_OA]           = COMBO_ACTION(O_A_COMBO),
};

void process_combo_event(uint16_t combo_index, bool pressed) {
    switch (combo_index) {
        case NL_NL:
            if (pressed) {
                tap_code(KC_N);
                tap_code(KC_L);
            }
            break;
        case OA_OA:
            if (pressed) {
                tap_code(KC_O);
                tap_code(KC_A);
            }
            break;
    }

#ifdef CONSOLE_ENABLE
    if (!base_dead_keys) {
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
