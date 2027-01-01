# Polilla keymap

My QMK keymap for the [Polilla](https://github.com/elagil/polilla), a 60-key faux-split keyboard. It is made for typing English, French and code, and relies on magic keys.

[![My Polilla typing « Polilla keyboard », with the base, SYM and NAV layers](visualization/typing_Polilla_keyboard.webp)](visualization/base_SYM_NAV_layers.svg)

Base layer in white, `SYM` in orange, `NAV` in blue, and what the keys do when held in gray. The orange letters come from the repeat key and a magic key.

## Layers

The diagrams of all the layers are in [`keymap.c`](keymap.c).

| Layer     | Access                  | Content                              |
| --------- | ----------------------- | ------------------------------------ |
| `XYLOCUP` | default                 | letters                              |
| `SYM`     | `OSL SYM`               | symbols and digits                   |
| `NAV`     | `OSL NAV`               | arrows, one-shot mods, volume        |
| `NAV3`    | hold `E`                | numpad and arrows (experimental)    |
| `GNAV`    | hold `GNAV` in `NAV`    | Vim `g` display lines motions        |
| `BNAV`    | `BNAV`                  | tmux                                 |
| `MOUSE`   | hold `MAGIC_L`          | mouse, clipboard                     |
| `GAMING`  | `GAMING` in `NAV`       | QWERTY                               |
| `PLOVER`  | `PLOVER` in `SYM`       | steno, needs `STENO_ENABLE = yes`    |

## Features

- **XYLOCUP**: deranged-looking alpha layout optimized for my real typing habits, not Alice in Wonderland and monkeytype en200.
- **Magic keys**: what `MAGIC_L` and `MAGIC_R` type depends on the previous keys, e.g. <kbd>S</kbd> <kbd>MAGIC_L</kbd> → « sc » or <kbd>B</kbd> <kbd>E</kbd> <kbd>MAGIC_L</kbd> → « between ». The rules are in [`magic_rules.h`](magic_rules.h).
- **Adaptive keys**: some keys change after certain letters to make some bigrams more comfortable to type, e.g. <kbd>C</kbd> <kbd>P</kbd> → « ck ».
- **Repeat keys**: `QK_REP` repeats the last key and `REP2` the last two.
- **Caps word**: more lightweight hand-rolled implementation based on caps lock instead of weak shifts ; double tap the one-shot Shift to activate.
- **[Home row mods](https://precondition.github.io/home-row-mods)**

## Computer setup

`WIN_TOG` switches between Windows (default) and Linux. The layout must be:

- Windows: US International
- Linux: US International with AltGr dead keys

`«` and `»` need the Menu key to be the Compose key.

## Required features

New features and fixes take a very long time to get merged into QMK so, meanwhile, I cherry-pick pending pull requests on top of `develop` in my own fork to use them. Below is the list of PRs that are required for this keymap to work properly:

1. [Fix OSL clearing key being released twice](https://github.com/qmk/qmk_firmware/pull/26323) by @94xhn: Used to keep the key logs clean. Without it, the key pressed after tapping a one-shot layer key such as `OSL SYM` is logged with two releases for a single press. It also lets that key be held instead of being released as soon as it is pressed.
2. [Fix weak mods to clear properly when key presses are delayed by tap-hold handling](https://github.com/qmk/qmk_firmware/pull/26625) by @getreuer: Used to roll symbols while holding `OSL SYM`. Without it, the Shift of a symbol can leak onto the next one, e.g. « != » comes out as « !+ ».

## Build

Clone or link this repository as `keyboards/polilla/rev1/keymaps/precondition` in `qmk_firmware`, then:

```sh
qmk compile -kb polilla/rev1 -km precondition
```

This also redraws the [image of the layers](visualization/base_SYM_NAV_layers.svg) and, if `keymapviz` is installed, updates the diagrams in `keymap.c`.

> [!WARNING]
> In Linux mode, the keyboard logs every key press to the QMK console. Set `CONSOLE_ENABLE = no` in [`rules.mk`](rules.mk) to remove the key logger.

## Tools

The shell scripts need `qmk_firmware` in `~/qmk_firmware` or `$QMK_HOME`.

- [`tools/type.sh`](tools/type.sh): show what keys type without flashing, e.g. `tools/type.sh b e MAGIC_L`
- [`tools/compare_typing.sh`](tools/compare_typing.sh): compare the output of two versions on random key presses
- [`tools/compare_rolls.py`](tools/compare_rolls.py): compare what rolled keys type with two versions of QMK
- [`tools/compare_size.sh`](tools/compare_size.sh): compare the firmware size of several versions
- [`tools/draw_keymap.py`](tools/draw_keymap.py): draw the [still image](visualization/base_SYM_NAV_layers.svg) of the keymap, which compiling also does
- [`tools/animate_typing.py`](tools/animate_typing.py): make the animation above, or type something else, e.g. `tools/animate_typing.py -o between.webp b e MAGIC_L`

## License

[GPL 2.0](LICENSE) or later
