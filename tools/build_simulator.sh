# Copyright 2026 precondition
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Sourced by type.sh and compare_typing.sh.

# build_simulator VERSION PROGRAM
build_simulator() {
    local keymap=$2.keymap generated=$OUT/generated source sources=() flags=()
    checkout "$1" "$keymap"

    if [ ! -d "$generated" ]; then
        mkdir "$generated"
        (cd "$QMK" && qmk generate-config-h -q -kb $KEYBOARD -o "$generated/info_config.h" \
            && qmk generate-keyboard-h -q -kb $KEYBOARD -o "$generated/default_keyboard.h")
    fi

    # Older commits have magic_thumb_keys.c or no log_key.c.
    for source in magic_rules_engine magic_thumb_keys log_key; do
        [ -f "$keymap/$source.c" ] && sources+=("$keymap/$source.c")
    done
    # The keymap may bring its own version.
    if [ -f "$keymap/nvm_eeconfig.c" ]; then
        sources+=("$keymap/nvm_eeconfig.c")
    else
        sources+=(quantum/nvm/eeprom/nvm_eeconfig.c)
    fi
    for source in CONSOLE COMBO KEYCODE_STRING KEY_OVERRIDE MOUSEKEY REPEAT_KEY EXTRAKEY SEND_STRING; do
        flags+=("-D${source}_ENABLE")
    done
    # Older commits have other names for these.
    grep -qw is_windows "$keymap/precondition_keymap.h" \
        || flags+=(-Dis_windows=base_dead_keys -DWIN_TOG=BDED_TOG)
    # STM32_HCLK is for matrix_output_unselect_delay(), which nothing calls here.
    (cd "$QMK" && gcc -std=gnu11 -O1 -w -fcommon -fshort-enums -fshort-wchar -funsigned-char -fno-builtin-printf \
        "${flags[@]}" -DMOUSE_ENABLE -DMOUSE_SHARED_EP -DSHARED_EP_ENABLE -DSTM32_HCLK=48000000 \
        -DNVM_DRIVER_EEPROM -DEEPROM_ENABLE -DEEPROM_TEST_HARNESS \
        -DPRINTF_SUPPORT_DECIMAL_SPECIFIERS=0 -DPRINTF_SUPPORT_EXPONENTIAL_SPECIFIERS=0 \
        "-DQMK_KEYBOARD_H=\"$generated/default_keyboard.h\"" \
        "-DKEYMAP_C=\"$keymap/keymap.c\"" "-DINTROSPECTION_KEYMAP_C=\"$keymap/combos.c\"" \
        -include "$generated/info_config.h" -include "$keymap/config.h" \
        -I"$keymap" -I"$generated" -I. -Itmk_core -Itmk_core/protocol -Iplatforms -Iplatforms/test \
        -Iquantum -Iquantum/{keymap_extras,process_keycode,sequencer,nvm,nvm/eeprom,logging,send_string} \
        -Idrivers -Idrivers/eeprom -Ilib/printf/src -Ilib/printf/src/printf -Ikeyboards/$KEYBOARD \
        quantum/{keymap_introspection,quantum,bitwise,led,action,action_layer,action_tapping,action_util}.c \
        quantum/{eeconfig,keyboard,keymap_common,keycode_config,sync_timer,mousekey,repeat_key,keycode_string}.c \
        quantum/logging/{debug,sendchar,print}.c quantum/send_string/send_string.c \
        quantum/process_keycode/process_{default_layer,oneshot,quantum,combo,key_override,repeat_key}.c \
        tmk_core/protocol/{host,report,usb_device_state,usb_util}.c platforms/{suspend,timer,synchronization_util}.c \
        platforms/test/{timer,eeprom,platform}.c lib/printf/src/printf/printf.c \
        "${sources[@]}" "$REPO/tools/simulator.c" -o "$2") \
        || die "The simulator does not build for $1"
}
