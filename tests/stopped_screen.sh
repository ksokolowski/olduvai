#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Krzysztof Sokołowski
# Game files that are all there but damaged: the game must stop with an error
# code and say why, naming the game files, and on a frontend launch with no
# message box (SDL_VIDEODRIVER=dummy fails it, as kmsdrm does) draw it on
# screen.  It used to exit 0 with one stderr line, so from a handheld's Ports
# menu nothing happened.  OLDUVAI_NOFILES_SHOT saves the page instead of
# waiting for a button.  Skips (77) without the game files.
set -eu
GAME_DIR="${OLDUVAI_GAME_DATA:-${1:-$(dirname "$0")/../game_data}}"
BIN="${2:?usage: stopped_screen.sh <game dir> <olduvai binary>}"
[ -f "$GAME_DIR/FILESA.CUR" ] || { echo "stopped_screen: SKIP, no game files"; exit 77; }
# Windows: ctest's shared console makes this a terminal launch, and a real
# frontend launch there always has the native box; check the exit and stderr.
page=1
case "$(uname -s 2>/dev/null)" in MINGW*|MSYS*|CYGWIN*) page=0 ;; esac
T=$(mktemp -d "${TMPDIR:-/tmp}/stopped.XXXXXX"); trap 'rm -rf "$T"' EXIT
mkdir -p "$T/game" "$T/cfg"
for f in FILESA.CUR FILESB.CUR FILESA.VGA FILESB.VGA; do cp "$GAME_DIR/$f" "$T/game/"; done
if [ -f "$GAME_DIR/HISTORIK.EXE" ]; then cp "$GAME_DIR/HISTORIK.EXE" "$T/game/"
else cp "$GAME_DIR/PREH.SQZ" "$T/game/"; fi
# FILESA.CUR's first 256 bytes inverted: present, the right size, unreadable.
python3 -c '
import sys
p = sys.argv[1]
b = bytearray(open(p, "rb").read())
for i in range(256): b[i] ^= 0xFF
open(p, "wb").write(b)' "$T/game/FILESA.CUR"

play() {
    XDG_CONFIG_HOME="$T/cfg" HOME="$T" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
    OLDUVAI_FIRSTRUN_PRESET=dos OLDUVAI_NOFILES_SHOT="$T/shot.bmp" \
        "$BIN" --game-dir "$T/game" --play --level 1 --play-frames 50 "$@"
}
fail=0
rc=0; play </dev/null >"$T/out.log" 2>"$T/err.log" || rc=$?
[ "$rc" -eq 1 ] || { echo "FAIL: exited $rc, not 1"; fail=1; }
grep -q "cannot read the game files" "$T/err.log" || { echo "FAIL: stderr does not name the game files"; fail=1; }
if [ "$page" -eq 0 ]; then
    :
elif [ ! -s "$T/shot.bmp" ]; then
    echo "FAIL: no page was drawn"; fail=1
else
    distinct=$(od -An -v -tu1 "$T/shot.bmp" | tr -s ' ' '\n' | sort -u | wc -l)
    [ "$distinct" -gt 64 ] || { echo "FAIL: the page is blank ($distinct values)"; fail=1; }
fi
# The same files as they are still play.
cp "$GAME_DIR/FILESA.CUR" "$T/game/"
rm -f "$T/shot.bmp"
rc=0; play </dev/null >"$T/out.log" 2>"$T/err.log" || rc=$?
[ "$rc" -eq 0 ] || { echo "FAIL: the undamaged files exited $rc"; fail=1; }
[ ! -e "$T/shot.bmp" ] || { echo "FAIL: a page was drawn for a run that played"; fail=1; }

[ "$fail" -eq 0 ] && echo "stopped_screen: OK"
exit "$fail"
