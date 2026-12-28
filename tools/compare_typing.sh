#!/usr/bin/env bash
# Copyright 2026 precondition
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Presses the same random keys on two versions of the keymap and compares every
# USB report, its time and the keylogs.
#
# Usage:   tools/compare_typing.sh OLD NEW [SEEDS] [EVENTS]
# Example: tools/compare_typing.sh HEAD . 100 20000
#
# See common.sh for the versions.

source "$(dirname "$0")/common.sh"
source "$(dirname "$0")/build_simulator.sh"

[ $# -ge 2 ] || die "Usage: $0 OLD NEW [SEEDS] [EVENTS]"
seeds=${3:-100}
events=${4:-20000}

build_simulator "$1" "$OUT/old"
build_simulator "$2" "$OUT/new"

compare() {
    if cmp -s <("$OUT/old" random "$1" "$events") <("$OUT/new" random "$1" "$events"); then
        echo same
    else
        echo "$1"
    fi
}
export -f compare
export OUT events
results=$(seq "$seeds" | xargs -P "$(($(nproc) / 4 + 1))" -I{} bash -c 'compare {}')

different=$(grep -vc same <<< "$results" || true)
echo "$((seeds - different)) of $seeds seeds are identical ($((seeds * events)) key presses)."
[ "$different" -eq 0 ] && exit

seed=$(grep -v same <<< "$results" | sort -n | head -1)
"$OUT/old" random "$seed" "$events" > "$OUT/old.txt"
"$OUT/new" random "$seed" "$events" > "$OUT/new.txt"
line=$(cmp "$OUT/old.txt" "$OUT/new.txt" | grep -oE '[0-9]+$' || true)
echo "First difference of the seed $seed, after pressing (row,column):"
head -n "$line" "$OUT/old.txt" | grep '^#' | tail -5
(diff "$OUT/old.txt" "$OUT/new.txt" || true) | sed 10q
echo "Everything: diff $OUT/old.txt $OUT/new.txt"
exit 1
