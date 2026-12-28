// Copyright 2026 precondition
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <stdint.h>

// The last key summoned by a magic key, an adaptive key or an adaptive swap.
extern uint16_t last_summoned_keycode;

// The whole summoned text, written like in the magic rules, or
// SEE_LAST_SUMMONED_KEYCODE.
extern const char *last_summoned_text;

// The value of last_summoned_text when a single key was summoned without any rule,
// e.g. by an adaptive swap. It must differ from the codes of magic_rules.h.
#define SEE_LAST_SUMMONED_KEYCODE "\4"

// The ASCII character that a key types on a US keyboard, or \0.
char keycode_to_ascii(uint16_t keycode);

// Types what the magic rules say after the preceding text.
void process_magic_key(uint16_t magic_keycode);

// Types a key and remembers it for the magic rules and the logs.
void summon(uint16_t keycode);
