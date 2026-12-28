# Copyright 2026 precondition
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Shared by the other scripts of this folder.
#
# A VERSION of the keymap is one of:
#   .                     the working tree
#   HEAD, main, 74aaed0…  a commit
#   HEAD+a.patch+b.patch  any of the above with patches on top
#
# Everything gets written in a new directory of /tmp. The keymap and qmk_firmware
# do not change.

set -euo pipefail

REPO=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
QMK=${QMK_HOME:-$HOME/qmk_firmware}
KEYBOARD=polilla/rev1
OUT=$(mktemp -d "${TMPDIR:-/tmp}/polilla-tools.XXXXXX")

die() {
    echo "$*" >&2
    exit 1
}

# checkout VERSION DIRECTORY
checkout() {
    local base=${1%%+*} patches=() patch
    # The keymap is a symbolic link in qmk_firmware: never write through a copy of it.
    [ ! -e "$2" ] && [ ! -L "$2" ] || die "$2 already exists"
    [[ $(realpath -m "$2") == "$(realpath "$OUT")"/* ]] || die "$2 is not in $OUT"
    mkdir -p "$2"
    if [ "$base" = . ]; then
        git -C "$REPO" ls-files -z --cached --others --exclude-standard -- ':!tools' ':!*.patch' \
            | (cd "$REPO" && xargs -0 cp --parents -t "$2")
    else
        git -C "$REPO" archive "$base" | tar -x -C "$2"
    fi
    [ "$base" = "$1" ] || IFS=+ read -r -a patches <<< "${1#*+}"
    for patch in "${patches[@]}"; do
        [ -f "$patch" ] || patch=$REPO/$patch
        patch=$(realpath "$patch")
        # Without a repository, git apply works on plain directories.
        (cd "$2" && GIT_CEILING_DIRECTORIES=$OUT git apply "$patch") || die "Cannot apply $patch"
    done
}
