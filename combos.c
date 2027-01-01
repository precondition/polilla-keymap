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
    NL_L,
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
    // The N comes after the next key, see is_n_waiting in keymap.c. Not a COMBO_ACTION,
    // which would type L before a mod-tap that is still held, e.g. the A of « along ».
    [NL_L]            = COMBO(N_L_COMBO, KC_L),
    [OA_OA]           = COMBO_ACTION(O_A_COMBO),
};

void process_combo_event(uint16_t combo_index, bool pressed) {
    switch (combo_index) {
        case SC_SC:
            if (pressed) {
                summon_combo_key(KC_S, 2, 3);
                summon_combo_key(KC_C, 1, 3);
            }
            break;
        case OA_OA:
            if (pressed) {
                summon_combo_key(KC_O, 1, 9);
                summon_combo_key(KC_A, 2, 9);
                // « loan »
                if (is_n_waiting) {
                    is_n_waiting = false;
                    type_waiting_n();
                }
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
