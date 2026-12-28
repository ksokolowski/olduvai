#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Krzysztof Sokołowski
# Margin enemies, Live: the stand-ins carry into play — invoked by CTest.
#
# Level 1, right into screen 2 and back: returning to screen 1, Live hands
# its monsters, awake since the first visit, their stand-ins' places
# (systems/margin_walkers.hpp; where, and the entry guard, are unit-tested).
# Here, over the whole run:
#   - Live's trace equals Walk's until the first return to a visited screen,
#     and differs after it (entering a screen not yet visited hands nothing
#     over: its monsters have not appeared);
#   - the same keys with --margin-enemies live give the same trace again,
#     on a window with no margin too: the window never changes the game;
#   - a replay without the flag ignores a Live setting in play.json.
#
# Skips (77) when game data, the binary or python3 is absent.
set -eu

GAME_DIR="${OLDUVAI_GAME_DATA:-${1:-$(dirname "$0")/../game_data}}"
BINARY="${2:-$(dirname "$0")/../build/release/olduvai}"
FIX="$(cd "$(dirname "$0")/fixtures" && pwd)"
SKIP=77

if [ ! -f "${GAME_DIR}/FILESA.VGA" ]; then
    echo "margin_live: SKIP — game data not found at ${GAME_DIR}"; exit ${SKIP}
fi
if [ ! -x "${BINARY}" ]; then
    echo "margin_live: SKIP — binary not found: ${BINARY}"; exit ${SKIP}
fi
command -v python3 >/dev/null 2>&1 || {
    echo "margin_live: SKIP — python3 not available"; exit ${SKIP}; }

export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-dummy}"
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}"
WORK=$(mktemp -d /tmp/margin_live.XXXXXX)
trap 'rm -rf "${WORK}"' EXIT

trace() {   # <name> <args...>  (each run its own config folder)
    name="$1"; shift
    XDG_CONFIG_HOME="${WORK}/cfg_${name}" timeout 120 "${BINARY}" --play \
        --level 1 --enhanced --hd-profile mmpx --render-scale 2 \
        --aspect widescreen --dedither off --transitions classic \
        --music-device off --game-dir "${GAME_DIR}" \
        --replay "${FIX}/margin_back_in.jsonl" --play-frames 450 \
        --trace "${WORK}/${name}.jsonl" "$@" >/dev/null 2>&1 || true
}
trace walk --no-config --margin-enemies walk --window 1120x400
trace live --no-config --margin-enemies live --window 1120x400
trace live2 --no-config --margin-enemies live --window 1120x400
trace live_nomargin --no-config --margin-enemies live --window 1280x800
mkdir -p "${WORK}/cfg_cfglive/olduvai"
printf '{\n  "margin_enemies": "live"\n}\n' > "${WORK}/cfg_cfglive/olduvai/play.json"
trace cfglive --window 1120x400

FAIL=0
cmp -s "${WORK}/live.jsonl" "${WORK}/live2.jsonl" || {
    echo "margin_live: FAIL — Live replayed differently"; FAIL=1; }
cmp -s "${WORK}/live.jsonl" "${WORK}/live_nomargin.jsonl" || {
    echo "margin_live: FAIL — the window's margin changed a Live game"; FAIL=1; }
cmp -s "${WORK}/walk.jsonl" "${WORK}/cfglive.jsonl" || {
    echo "margin_live: FAIL — a replay took Live from play.json"; FAIL=1; }

python3 - "${WORK}/walk.jsonl" "${WORK}/live.jsonl" <<'PY' || FAIL=1
import json, sys
walk = [json.loads(line) for line in open(sys.argv[1])]
live = [json.loads(line) for line in open(sys.argv[2])]
# The first side entry into a screen already visited: entering one not yet
# visited hands nothing over (its monsters have not appeared).
seen, entry = {walk[0]["screen"]}, None
for i in range(1, len(walk)):
    s = walk[i]["screen"]
    if s != walk[i - 1]["screen"]:
        if s in seen:
            entry = i
            break
        seen.add(s)
if entry is None:
    print("margin_live: FAIL — the route never returned to a visited screen")
    sys.exit(1)
if walk[:entry] != live[:entry]:
    print("margin_live: FAIL — Live changed the game before a return")
    sys.exit(1)
if walk == live:
    print("margin_live: FAIL — Live handed nothing over on the route")
    sys.exit(1)
first = next(i for i, (a, b) in enumerate(zip(walk, live)) if a != b)
print("margin_live: return at frame %d, Live's game differs from frame %d"
      % (entry, first))
PY

# Recording, switched to Live in the pause: the notice that a replay needs
# Live asked for again comes at the next screen, where the switch applies.
MENU="esc down down down enter down down enter"
MENU="${MENU} down down down down down down down right esc esc enter esc"   # Runs is skipped
MENU="${MENU}$(i=0; while [ $i -lt 120 ]; do printf ' wait'; i=$((i + 1)); done)"
( XDG_CONFIG_HOME="${WORK}/cfg_switch" OLDUVAI_MENU_SCRIPT="${MENU}" \
  timeout 120 "${BINARY}" --no-config --play --level 1 --enhanced \
  --hd-profile mmpx --render-scale 2 --aspect widescreen --dedither off \
  --transitions classic --music-device off --game-dir "${GAME_DIR}" \
  --window 1120x400 --margin-enemies walk \
  --replay "${FIX}/margin_back_in.jsonl" \
  --record-inputs "${WORK}/switch_rec.jsonl" \
  >"${WORK}/switch.log" 2>&1 || true )
grep -q '"margin_enemies": "live"' "${WORK}/cfg_switch/olduvai/play.json" \
    2>/dev/null || {
    echo "margin_live: FAIL — the pause walk did not switch to Live"; FAIL=1; }
grep -q "margin enemies: live" "${WORK}/switch.log" || {
    echo "margin_live: FAIL — no replay notice after switching to Live"; FAIL=1; }

[ ${FAIL} -eq 0 ] && echo "margin_live: OK — Live carries over, the same on any window"
exit ${FAIL}
