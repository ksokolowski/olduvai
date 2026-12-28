// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Krzysztof Sokołowski
// De-dither: Enhanced turns the art's checkerboard and alternating-line
// dither into the mean of its two colours, on the picture before it is
// upscaled (upscale_rgba), so a scaler sees a tone instead of a pattern.
// Classic never upscales, so it is never touched.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "enhance/colour_look.hpp"

namespace olduvai::enhance {

enum class Dedither {
    kOff,      // the art as drawn
    kStrict,   // checkerboards and alternating rows or columns
    kLoose,    // strict, and a checkerboard's edge
};

// "off" | "strict" | "loose"; false (and `out` untouched) for anything else.
bool parse_dedither(const std::string& name, Dedither& out);

// The mode upscale_rgba applies, process-wide: off until the app sets it.
void set_dedither(Dedither mode);
Dedither dedither();

// The pass on RGBA pixels: a dithered pixel becomes the mean of its colour
// and the one it alternates with.  Transparent pixels are kept and match
// nothing.
void dedither_rgba(std::vector<std::uint8_t>& rgba, int width, int height,
                   Dedither mode);

// De-dither then the colour look in one pass from `src` into `out`, split
// across the upscalers' pool: what upscale_rgba runs before a scaler.  The
// same bytes as dedither_rgba followed by colour_look_rgba.
void dedither_look_rgba(const std::vector<std::uint8_t>& src,
                        std::vector<std::uint8_t>& out, int width, int height,
                        Dedither mode, ColourLook look);

}  // namespace olduvai::enhance
