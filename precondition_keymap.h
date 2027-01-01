// Copyright 2021 precondition
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include QMK_KEYBOARD_H

enum layer_names {
    _XYLOCUP,
    _GAMING,
    _SYM,
    _NAV,
    _NAV3,
    _GNAV,
    _BNAV,
    _MOUSE,
#ifdef STENO_ENABLE
    _PLOVER,
#endif
};

// Layer keys
#define NAV MO(_NAV)
#define NAV_TAB LT(_NAV, KC_TAB)
#define GNAV MO(_GNAV)
#define SYM_ENT LT(_SYM, KC_ENT)
#define GAMING TG(_GAMING)
#define BNAV OSL(_BNAV)
#define XYLOCUP TG(_XYLOCUP)

#ifndef MOUSEKEY_ENABLE
// Keep the _MOUSE layer (it also holds non-mouse keys and MAGIC_L relies on
// it) but make its mouse keycodes fall through to the layer below.
// The QMK keycodes enum is already defined by QMK_KEYBOARD_H at this point, so
// these macros only shadow the enum names in the keymap.
#    define MS_UP   KC_TRNS
#    define MS_DOWN KC_TRNS
#    define MS_LEFT KC_TRNS
#    define MS_RGHT KC_TRNS
#    define MS_WHLU KC_TRNS
#    define MS_WHLD KC_TRNS
#    define MS_BTN1 KC_TRNS
#    define MS_BTN2 KC_TRNS
#    define MS_BTN3 KC_TRNS
#endif

#ifdef STENO_ENABLE
#    define PLOVER TG(_PLOVER)
#else
#    define PLOVER KC_TRNS
#endif


// Miscellaneous keyboard shortcuts in direct access
#define UNDO LCTL(KC_Z)
#define REDO LCTL(KC_Y)
#define COMPOSE KC_APP
#define TG_MIC KC_F20 // Default binding for XF86AudioMicMute
/*
 * Paste key options in QMK:
 *
 * C(KC_V)    - Ctrl+V. Works in most GUI apps on Windows and Linux, but fails
 *              in terminal applications.
 *
 * G(KC_V)    - Cmd+V. Standard for macOS GUI apps.
 *
 * S(KC_INS)  - Shift+Insert. The universal winner on Windows and Linux: works in
 *              terminals, and GUI applications. Unsupported on macOS.
 *
 * KC_PASTE   - Basically unusable. Almost no apps support this obscure HID keycode.
 */
#define PASTE S(KC_INS)
// The same for the magic rules, which need a string
#define SS_PASTE SS_LSFT(SS_TAP(X_INS))

// Left-hand home row mods
#define HOME_R LGUI_T(KC_R)
#define HOME_N LALT_T(KC_N)
#define HOME_S LSFT_T(KC_S)
#define HOME_T LCTL_T(KC_T)

// Right-hand home row mods
#define HOMERET RCTL_T(KC_ENTER)
#define HOME_E LT(_NAV3, KC_E)
#define HOME_A LALT_T(KC_A)
#define HOME_I RGUI_T(KC_I)

// French accents
// The other common grave accented letters are custom keycodes
// And the rest of other accented letters are accessed using dead keys
#define E_ACUTE ALGR(KC_E)
#define C_CDILA ALGR(KC_COMMA)

#define TMUX_PREFIX_KEY C(KC_B)

// The tap keycode will get entirely overridden by process_magic_left.
#define MAGIC_L LT(_MOUSE, KC_COPY)

// Only append to this enum: the numbers must never change because the keylogs
// refer to them. Keycodes that are not used anymore stay as placeholders.
// The numbers are the same as on my Dactyl Manuform.
enum custom_keycodes {
    ARROW_R = SAFE_RANGE,
    // g navigation to move through screen lines in Vim
    G_NAV_START,
    G_DOWN = G_NAV_START,
    G_UP,
    G_HOME,
    G_END,
    G_NAV_END = G_END,
    // « French quotation marks »
    GUILL_R,
    GUILL_L,
    UPDIR, // unused
    // French grave accented letters
    E_GRAVE,
    A_GRAVE,
    COUTLN, // unused
    REPEAT, // unused, see QK_REP
    // "Opening brace"
    // Macro for
    // {<enter>
    O_BRACE,
    C_BRACE, // unused
    CAPS_WORD_LOCK, // unused
    // "Opening Bracket-Quote"
    // Macro for
    // ["
    O_BRQOT, // unused
    // "Closing Bracket-Quote"
    // Macro for
    // "]
    C_BRQOT, // unused
    QK_VERS, // unused
    TMUX_START,
    // tmux window navigation
    B_CREAT = TMUX_START,
    B_PREV,
    B_NEXT,
    // tmux pane navigation
    B_VERT,
    B_HORIZ,
    B_UP,
    B_LEFT,
    B_DOWN,
    B_RIGHT,
    // tmux copy mode and paste buffer
    B_PASTE,
    B_CPY_M,
    // tmux zoom
    B_ZOOM,
    // tmux close pane
    B_CLOSE,
    TMUX_END = B_CLOSE,
    // Useful dead keys for French
    //  Dead circumflex
    //  The same as KC_CIRCUMFLEX on US intl but setting it as a separate
    //  keycode helps to exclude it from `post_process_record_user`.
    DED_CIR,
    //  Dead Umlaut
    //  The same as KC_DOUBLE_QUOTE on US intl but setting it as a separate
    //  keycode helps to exclude it from `post_process_record_user`.
    DED_UML,
    // Toggle `is_windows` dynamically at run time.
    // It has the number of BDED_ON on the Dactyl Manuform.
    WIN_TOG,
    WIN_OFF, // only on the Dactyl Manuform, as BDED_OF
    // Right magic key.
    MAGIC_R,
    // Quoted paste.
    // Especially useful to paste Windows-style backslash file paths in a MSYS
    // terminal.
    QOTPAST,
    // Leader key but not quite, hence the intentional typo.
    // Literally just KC_LALT but without all the special handling that OSL &
    // co. do with modifier keys when on Windows as use for the Alt leader key
    // sequences in apps like Word.  Compose key (menu) on Linux.
    // Shift inverts the meaning.
    LAEDER,
    // Like QK_REP but repeats the last two keys (with their mods), e.g.
    // « ↓␣ » or « ⇧⇥⏎ ».
    REP2,
    // Alternates between ( and ).
    PARENS,
};


bool caps_word_on;

// History of the last keys remembered by QMK's repeat key feature, with their
// mods, sorted from most recent to least recent:
// prev_records[0] = last key
// prev_records[1] = penultimate key
// prev_records[2] = antepenultimate key
// Keys that QMK does not remember (mods, layer keys, one-shot keys, …) do not
// enter the history. QK_REP presses enter it with the QK_REP keycode.
#define PREV_KEYS_WINDOW_LENGTH 3
extern keyrecord_t prev_records[PREV_KEYS_WINDOW_LENGTH];
extern uint8_t prev_mods[PREV_KEYS_WINDOW_LENGTH];

// Shorthands for prev_records[i].keycode and prev_records[i].event.key.
uint16_t prev_keycode(uint8_t i);
keypos_t prev_keypos(uint8_t i);

// Tap a key that is a dead key on Windows, followed by a space in that case.
void tap_dead_key(uint16_t keycode);

// Whether the keyboard is plugged into a Windows computer, with the US Intl.
// layout and its dead keys on the base layer, rather than into a Linux one, with US
// Intl. with AltGr dead keys. On Windows:
// - a space follows the dead keys like « ' » to type them as is;
// - `, ^ and ¨ on the vowels use these dead keys instead of the AltGr ones;
// - LAEDER is Alt instead of Compose;
// - the key presses are not logged.
bool is_windows;

// Used to extract the basic tapping keycode from a dual-role key.
// Example: GET_TAP_KC(MT(MOD_RSFT, KC_E)) == KC_E
#define GET_TAP_KC(dual_role_key) ((dual_role_key) & 0xFF)
