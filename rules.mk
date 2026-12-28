# Copyright 2021 precondition
# SPDX-License-Identifier: GPL-2.0-or-later

COMBO_ENABLE = yes
MOUSEKEY_ENABLE = yes
NKRO_ENABLE = no
TAP_DANCE_ENABLE = no
STENO_ENABLE = no
KEY_OVERRIDE_ENABLE = yes
REPEAT_KEY_ENABLE = yes
CONSOLE_ENABLE = yes
KEYCODE_STRING_ENABLE = yes

# Space savings
LTO_ENABLE = yes
EEPROM_DRIVER = transient
BOOTMAGIC_ENABLE = no
COMMAND_ENABLE = no
GRAVE_ESC_ENABLE = no
KEY_LOCK_ENABLE = no
MAGIC_ENABLE = no
SPACE_CADET_ENABLE = no

CFLAGS += -save-temps=obj

# Show the flash and RAM usage: QMK only does it on AVR.
EXTRALDFLAGS += -Wl,--print-memory-usage

# Load the necessary external C files if and only if
# the associated config option has been enabled
ifeq ($(strip $(COMBO_ENABLE)), yes)
	INTROSPECTION_KEYMAP_C += combos.c
endif

SRC += magic_rules_engine.c

ifeq ($(strip $(CONSOLE_ENABLE)), yes)
	SRC += key_log.c
endif

# Fail the build if the firmware grows into the flash pages of the emulated
# EEPROM (see eeprom_size_guard.ld).
ifneq ($(strip $(EEPROM_DRIVER)), transient)
	EXTRALDFLAGS += $(KEYMAP_PATH)/eeprom_size_guard.ld
endif

# Update the diagrams of keymap.c before compiling it, then the image of its main
# layers. The '-' ignores the errors, for instance when keymapviz is not installed.
# The '|' avoids recompiling everything each time.
.PHONY: keymap-diagrams
keymap-diagrams:
	-keymapviz -k polilla -t fancy -r $(KEYMAP_PATH)/keymap.c -c $(KEYMAP_PATH)/visualization/keymapviz/keymapviz.ini > /dev/null
	-$(KEYMAP_PATH)/tools/draw_keymap.py > /dev/null
generated-files: | keymap-diagrams
