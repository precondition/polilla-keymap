// Copyright 2026 precondition
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "action_layer.h"

// A line of the keylogs.
typedef struct {
    layer_state_t layers;
    uint16_t      keycode;
    uint16_t      summoned_keycode;
    const char   *summoned_text; // see last_summoned_text, or NULL
    uint8_t       row;
    uint8_t       col;
    uint8_t       pressed;
    uint8_t       mods;
    uint8_t       oneshot_mods;
    uint8_t       tap_count;
    uint8_t       repeat_count; // how many times in a row QK_REP typed this key
} key_log_t;
void log_key(const key_log_t *log);
