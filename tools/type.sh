#!/usr/bin/env bash
# Copyright 2026 precondition
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Shows what keys type without flashing the keyboard.
#
# Usage:   tools/type.sh [-v VERSION] KEY…
# Example: tools/type.sh s MAGIC_L MAGIC_R
#          tools/type.sh -v HEAD+some.patch g MAGIC_L MAGIC_R
#
# The keys are those of the base layer: letters, SPACE, SHIFT, REP… or their
# row,column. HELD+KEY holds the first one, e.g. t+u is Ctrl+U. See common.sh for the versions. The default is the working tree.

source "$(dirname "$0")/common.sh"
source "$(dirname "$0")/build_simulator.sh"

version=.
if [ "${1:-}" = -v ]; then
    version=${2:?}
    shift 2
fi
[ $# -gt 0 ] || die "Usage: $0 [-v VERSION] KEY…"

build_simulator "$version" "$OUT/simulator"
"$OUT/simulator" type "$@"
