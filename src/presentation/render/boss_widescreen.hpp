// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Krzysztof Sokołowski
#pragma once
#include <cstdint>
#include <vector>

namespace olduvai::presentation {

inline constexpr int kBossHudStrip = 9;  // top HUD-strip rows (RING.PC1)

// Widescreen margin (px each side) for the boss arena.  force_env non-null ->
// clamp(atoi,0,120); else derive from the render-output aspect, capped at 120.
int boss_ws_margin(int out_w, int out_h, const char* force_env);

// Where the wide arena draws an L2 small dino whose game x is `x` (its left
// edge) and whose sprite is `sprite_w` wide, with `margin` px each side.  The
// game starts them at 360 / -40 and drops them at 400 / -100, so a margin
// over 40 px showed them pop in and vanish mid-margin.  Past the classic
// edges, where the player cannot reach them (the boss pushes the player back
// from x 120; from x 6 a dino at x > -30 can hit or be hit), the drawn x is
// stretched so a dino at 360 or -40 is just past the margin's outer edge.
// The game's x is unchanged; margin 0 or a narrow margin draws x as is.
float l2_dino_wide_x(float x, float sprite_w, int margin);

// Surgical HUD-pixel inpaint: copy of `bg` (RGBA w*h) with the bright HUD pixels
// in rows 0..strip-1 (all channels > 180, 1-px dilated) replaced by the pixel at
// row+strip of the same column.  Real (non-HUD) scene pixels are untouched.
std::vector<std::uint8_t> make_clean_boss_bg(const std::vector<std::uint8_t>& bg,
                                             int w = 320, int h = 200,
                                             int strip = kBossHudStrip);

}  // namespace olduvai::presentation
