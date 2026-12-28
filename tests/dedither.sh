#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Krzysztof Sokołowski
# De-dither reaches the picture, and only Enhanced's — invoked by CTest.
#
# Level 3's rock walls are checkerboard dither throughout.  A composed frame
# there must differ between --dedither off, strict and loose in Enhanced, and
# be byte for byte the same in Classic, which never upscales.
#
# Skips (77) when game data or the binary is absent.
set -eu

GAME_DIR="${OLDUVAI_GAME_DATA:-${1:-$(dirname "$0")/../game_data}}"
BINARY="${2:-$(dirname "$0")/../build/release/olduvai}"
SKIP=77

if [ ! -f "${GAME_DIR}/FILESA.VGA" ]; then
    echo "dedither: SKIP — game data not found at ${GAME_DIR}"
    exit ${SKIP}
fi
if [ ! -x "${BINARY}" ]; then
    echo "dedither: SKIP — binary not found: ${BINARY}"
    exit ${SKIP}
fi

export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-dummy}"
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}"

WORK=$(mktemp -d /tmp/dedither.XXXXXX)
trap 'rm -rf "${WORK}"' EXIT

shot() {   # <name> <args...>
    name="$1"; shift
    XDG_CONFIG_HOME="${WORK}/cfg" timeout 60 "${BINARY}" --no-config --play \
        --level 3 --music-device off --game-dir "${GAME_DIR}" \
        --play-shot "${WORK}/${name}.png" --play-shot-frame 30 "$@" \
        >/dev/null 2>&1
    [ -s "${WORK}/${name}.png" ] || { echo "dedither: FAIL — no shot ${name}"; exit 1; }
}
ENH="--enhanced --hd-profile mmpx --render-scale 2"
# shellcheck disable=SC2086
shot e_off ${ENH} --dedither off
# shellcheck disable=SC2086
shot e_strict ${ENH} --dedither strict
# shellcheck disable=SC2086
shot e_loose ${ENH} --dedither loose
shot c_off --profile dos --dedither off
shot c_loose --profile dos --dedither loose

FAIL=0
cmp -s "${WORK}/e_off.png" "${WORK}/e_strict.png" && {
    echo "dedither: FAIL — strict drew the same Enhanced picture as off"; FAIL=1; }
cmp -s "${WORK}/e_strict.png" "${WORK}/e_loose.png" && {
    echo "dedither: FAIL — loose drew the same Enhanced picture as strict"; FAIL=1; }
cmp -s "${WORK}/c_off.png" "${WORK}/c_loose.png" || {
    echo "dedither: FAIL — Classic changed with the setting"; FAIL=1; }
[ ${FAIL} -eq 0 ] && echo "dedither: OK — three Enhanced pictures, Classic unchanged"
exit ${FAIL}
