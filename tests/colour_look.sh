#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Krzysztof Sokołowski
# The colour look reaches the picture, and only Enhanced's — invoked by CTest.
#
# A composed level 1 frame must differ between --colour original and vivid
# in Enhanced, where vivid is the default, and be byte for byte the same in
# Classic, which never upscales.
#
# Skips (77) when game data or the binary is absent.
set -eu

GAME_DIR="${OLDUVAI_GAME_DATA:-${1:-$(dirname "$0")/../game_data}}"
BINARY="${2:-$(dirname "$0")/../build/release/olduvai}"
SKIP=77

if [ ! -f "${GAME_DIR}/FILESA.VGA" ]; then
    echo "colour_look: SKIP — game data not found at ${GAME_DIR}"
    exit ${SKIP}
fi
if [ ! -x "${BINARY}" ]; then
    echo "colour_look: SKIP — binary not found: ${BINARY}"
    exit ${SKIP}
fi

export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-dummy}"
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}"

WORK=$(mktemp -d /tmp/colour_look.XXXXXX)
trap 'rm -rf "${WORK}"' EXIT

shot() {   # <name> <args...>
    name="$1"; shift
    XDG_CONFIG_HOME="${WORK}/cfg" timeout 60 "${BINARY}" --no-config --play \
        --level 1 --music-device off --game-dir "${GAME_DIR}" \
        --play-shot "${WORK}/${name}.png" --play-shot-frame 30 "$@" \
        >/dev/null 2>&1
    [ -s "${WORK}/${name}.png" ] || { echo "colour_look: FAIL — no shot ${name}"; exit 1; }
}
ENH="--enhanced --hd-profile mmpx --render-scale 2"
# shellcheck disable=SC2086
shot e_orig ${ENH} --colour original
# shellcheck disable=SC2086
shot e_default ${ENH}
# shellcheck disable=SC2086
shot e_vivid ${ENH} --colour vivid
shot c_orig --profile dos --colour original
shot c_vivid --profile dos --colour vivid

FAIL=0
cmp -s "${WORK}/e_orig.png" "${WORK}/e_vivid.png" && {
    echo "colour_look: FAIL — vivid drew the same Enhanced picture as original"; FAIL=1; }
cmp -s "${WORK}/e_vivid.png" "${WORK}/e_default.png" || {
    echo "colour_look: FAIL — the default is not vivid"; FAIL=1; }
cmp -s "${WORK}/c_orig.png" "${WORK}/c_vivid.png" || {
    echo "colour_look: FAIL — Classic changed with the setting"; FAIL=1; }
[ ${FAIL} -eq 0 ] && echo "colour_look: OK — vivid in Enhanced by default, Classic unchanged"
exit ${FAIL}
