#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Krzysztof Sokołowski
# Margin enemies, Walk: shown only — invoked by CTest.
#
# In Enhanced widescreen the neighbours' monsters walk in the margins as
# stand-ins (systems/margin_walkers.hpp).  Walk must not change the game: its
# trace equals Still's, with a 120 px margin (the cap) and with none, and
# when Aspect changes mid-level.  It must show: back on screen 1 after
# screen 2, screen 2's dinos walk in the margin; before screen 2 is visited,
# the margin shows none of them (nothing spawns before the player reaches it).
#
# Skips (77) when game data or the binary is absent.
set -eu

GAME_DIR="${OLDUVAI_GAME_DATA:-${1:-$(dirname "$0")/../game_data}}"
BINARY="${2:-$(dirname "$0")/../build/release/olduvai}"
FIX="$(cd "$(dirname "$0")/fixtures" && pwd)"
SKIP=77

if [ ! -f "${GAME_DIR}/FILESA.VGA" ]; then
    echo "margin_walk: SKIP — game data not found at ${GAME_DIR}"; exit ${SKIP}
fi
if [ ! -x "${BINARY}" ]; then
    echo "margin_walk: SKIP — binary not found: ${BINARY}"; exit ${SKIP}
fi

export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-dummy}"
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}"
WORK=$(mktemp -d /tmp/margin_walk.XXXXXX)
trap 'rm -rf "${WORK}"' EXIT

# The run's own environment goes in as an argument ("-" for none): a
# VAR=value before a shell function call can outlive the call in POSIX sh.
run() {   # <name> <margin-enemies> <env> <extra args...>
    name="$1"; mode="$2"; envs="$3"; shift 3
    [ "${envs}" = "-" ] && envs=""
    # shellcheck disable=SC2086
    env ${envs} XDG_CONFIG_HOME="${WORK}/cfg_${name}" timeout 120 "${BINARY}" \
        --no-config --play --level 1 --enhanced --hd-profile mmpx \
        --render-scale 2 --dedither off --transitions classic \
        --music-device off --game-dir "${GAME_DIR}" \
        --margin-enemies "${mode}" "$@" >/dev/null 2>&1 || true
}
# Level 1: right into screen 2, back to screen 1, right again.
ROUTE="${FIX}/margin_back_in.jsonl"
REPLAY="--replay ${ROUTE} --play-frames 450"
FAIL=0
same() {   # <a> <b> <what>
    cmp -s "$1" "$2" || { echo "margin_walk: FAIL — $3"; FAIL=1; }
}

# shellcheck disable=SC2086
run t_still still - --aspect widescreen ${REPLAY} --trace "${WORK}/still.jsonl"
# shellcheck disable=SC2086
run t_walk120 walk OLDUVAI_WS_FORCE_MARGIN=120 --aspect widescreen \
    --window 1120x400 ${REPLAY} --trace "${WORK}/walk120.jsonl"
# shellcheck disable=SC2086
run t_walk0 walk - --aspect widescreen --window 1280x800 ${REPLAY} \
    --trace "${WORK}/walk0.jsonl"
same "${WORK}/still.jsonl" "${WORK}/walk120.jsonl" \
    "Walk with a 120 px margin changed the game"
same "${WORK}/still.jsonl" "${WORK}/walk0.jsonl" \
    "Walk with no margin changed the game"

# Aspect changed in the pause, Widescreen to 4:3 (the held Widescreen, Keep,
# 4:3): the game is the same.  The run ends with the script, so waits cover
# the replay.
MENU="esc down down down enter down down enter down right right esc esc enter esc"
MENU="${MENU}$(i=0; while [ $i -lt 420 ]; do printf ' wait'; i=$((i + 1)); done)"
# shellcheck disable=SC2086
(OLDUVAI_MENU_SCRIPT="${MENU}"; export OLDUVAI_MENU_SCRIPT
 run t_aspect walk - --aspect widescreen --window 1120x400 ${REPLAY} \
     --trace "${WORK}/aspect.jsonl")
same "${WORK}/still.jsonl" "${WORK}/aspect.jsonl" \
    "an Aspect change mid-level changed the game"
grep -q '"aspect": "4:3"' "${WORK}/cfg_t_aspect/olduvai/play.json" 2>/dev/null || {
    echo "margin_walk: FAIL — the pause walk did not change Aspect"; FAIL=1; }

# Back on screen 1 after screen 2 (frame 240): screen 2's dinos walk in the
# right margin, where Still keeps them at their posts.
for m in still walk; do
    run "s_${m}" "${m}" OLDUVAI_WS_FORCE_MARGIN=120 --aspect widescreen \
        --window 1120x400 --replay "${ROUTE}" --play-shot "${WORK}/${m}.png" \
        --play-shot-frame 240
done
if cmp -s "${WORK}/still.png" "${WORK}/walk.png"; then
    echo "margin_walk: FAIL — screen 2's dinos did not walk after a visit"; FAIL=1
fi
# Screen 1 with screen 2 not yet visited: Walk draws what Still does (their
# posts sit beyond a 120 px margin), so none of screen 2's dinos walk into view.
for m in still walk; do
    run "u_${m}" "${m}" OLDUVAI_WS_FORCE_MARGIN=120 --aspect widescreen \
        --window 1120x400 --start-screen 1 --play-shot "${WORK}/u_${m}.png" \
        --play-shot-frame 300
done
same "${WORK}/u_still.png" "${WORK}/u_walk.png" \
    "screen 2's dinos walked in the margin before screen 2 was visited"

[ ${FAIL} -eq 0 ] && echo "margin_walk: OK — the game unchanged, the margins walk"
exit ${FAIL}
