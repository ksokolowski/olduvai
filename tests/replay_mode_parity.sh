#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Krzysztof Sokołowski
# A replay plays the same game in Classic and Enhanced — invoked by CTest.
#
# Enhanced adds ticks in which game time stops (the level-start arrival, the
# teleport clouds, the cave emerge: enhanced_fx_stops_time).  A replay feeds
# its inputs by the ticks that ran, so those ticks take none of them: the
# Classic-recorded full clear of level 1 must play out in Enhanced too.
# Enhanced's trace, its stopped ticks dropped (the frame counter holds on
# them), must equal Classic's row for row, the frame number aside.
#
# Skips (77) when game data, the binary or python3 is absent.
set -eu

GAME_DIR="${OLDUVAI_GAME_DATA:-${1:-$(dirname "$0")/../game_data}}"
BINARY="${2:-$(dirname "$0")/../build/release/olduvai}"
FIX="$(cd "$(dirname "$0")/fixtures" && pwd)"
SKIP=77

if [ ! -f "${GAME_DIR}/FILESA.VGA" ]; then
    echo "replay_mode_parity: SKIP — game data not found at ${GAME_DIR}"
    exit ${SKIP}
fi
if [ ! -x "${BINARY}" ]; then
    echo "replay_mode_parity: SKIP — binary not found: ${BINARY}"
    exit ${SKIP}
fi
command -v python3 >/dev/null 2>&1 || {
    echo "replay_mode_parity: SKIP — python3 not available"; exit ${SKIP}; }

export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-dummy}"
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}"

WORK=$(mktemp -d /tmp/replay_mode_parity.XXXXXX)
trap 'rm -rf "${WORK}"' EXIT

run() {   # <trace> <extra args...>
    out="$1"; shift
    OLDUVAI_UNTHROTTLED=1 XDG_CONFIG_HOME="${WORK}/cfg" timeout 300 \
        "${BINARY}" --no-config --play --level 1 --transitions classic \
        --replay "${FIX}/l1_full_clear.jsonl" --music-device off \
        --game-dir "${GAME_DIR}" --trace "${out}" "$@" >/dev/null 2>&1 || true
}
run "${WORK}/classic.jsonl"
run "${WORK}/enhanced.jsonl" --enhanced --hd-profile mmpx --render-scale 2

python3 - "${WORK}/classic.jsonl" "${WORK}/enhanced.jsonl" <<'EOF'
import json, sys

def load(path):
    return [json.loads(line) for line in open(path)]

cls = load(sys.argv[1])
enh = load(sys.argv[2])
# A stopped tick holds the frame counter; a tick that ran moves it (Classic's
# moves on every row).  The level starts with the counter at 1.
ran = [r for i, r in enumerate(enh)
       if r["frame_counter"] != (enh[i - 1]["frame_counter"] if i else 1)]
keys = [k for k in cls[0] if k != "frame"]
signs = 0
for i, (c, e) in enumerate(zip(cls, ran)):
    diff = {k: (c[k], e[k]) for k in keys if c[k] != e[k]}
    # The cave sign's tick: Classic teleports at once; Enhanced's player
    # stands at the sign (no walk either) while the departure clouds play,
    # and arrives during the stopped ticks after it.
    prev = cls[i - 1] if i else c
    if diff and prev["cave_flag"] and not c["cave_flag"] and e["cave_flag"] \
            and (e["screen"], e["player_x"], e["player_y"]) == \
                (prev["screen"], prev["player_x"], prev["player_y"]):
        signs += 1
        continue
    if diff:
        print("replay_mode_parity: FAIL — tick %d (classic frame %d, enhanced "
              "frame %d) differs: %s" % (i, c["frame"], e["frame"], diff))
        sys.exit(1)
if len(ran) != len(cls):
    print("replay_mode_parity: FAIL — classic ran %d ticks, enhanced %d "
          "(%d rows)" % (len(cls), len(ran), len(enh)))
    sys.exit(1)
if signs == 0:
    print("replay_mode_parity: FAIL — the full clear passed no cave sign")
    sys.exit(1)
print("replay_mode_parity: OK — %d ticks alike (%d cave-sign departures); "
      "enhanced added %d stopped" % (len(cls), signs, len(enh) - len(ran)))
EOF
