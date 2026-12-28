#!/usr/bin/env bash
# Copyright 2026 precondition
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Builds the firmware of several versions of the keymap and compares their size.
#
# Usage:   tools/compare_size.sh VERSION…
# Example: tools/compare_size.sh HEAD . HEAD+some.patch
#
# See common.sh for the versions. The firmwares stay in /tmp to compare or flash
# them.

source "$(dirname "$0")/common.sh"

[ $# -gt 0 ] || die "Usage: $0 VERSION…"
FLASH_SIZE=$((32 * 1024))
export PATH=$HOME/.local/share/qmk/bin:$PATH

# build NUMBER VERSION
build() {
    # Links to qmk_firmware except for what is specific to this version
    local tree=$OUT/$1 log=$OUT/$1.log entry
    mkdir -p "$tree/keyboards"
    for entry in "$QMK"/*; do
        [ "$(basename "$entry")" = keyboards ] || ln -s "$entry" "$tree/"
    done
    # Without the keymaps, which contain the link to this repository
    rsync -a --exclude=keymaps "$QMK/keyboards/polilla" "$tree/keyboards/"
    checkout "$2" "$tree/keyboards/$KEYBOARD/keymaps/precondition"
    (cd "$tree" && make $KEYBOARD:precondition SKIP_GIT=yes) > "$log" 2>&1 || true
    [ -f "$tree/.build/polilla_rev1_precondition.bin" ] && mv "$tree/.build/polilla_rev1_precondition.bin" "$OUT/$1.bin"
}

number=0
for version in "$@"; do
    number=$((number + 1))
    build $number "$version" &
    # Not too many builds at the same time
    [ $((number % 4)) -ne 0 ] || wait
done
wait

first=
number=0
for version in "$@"; do
    number=$((number + 1))
    if [ ! -f "$OUT/$number.bin" ]; then
        echo "$version: does not build, see $OUT/$number.log"
        continue
    fi
    size=$(stat -c %s "$OUT/$number.bin")
    first=${first:-$size}
    printf '%6d bytes  %+6d  %5d free  %s  %s\n' "$size" $((size - first)) $((FLASH_SIZE - size)) \
        "$(sha256sum "$OUT/$number.bin" | cut -c1-8)" "$version"
done
echo "The hexadecimal column is the checksum: the same one means the same firmware. Files: $OUT"
