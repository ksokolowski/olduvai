// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Krzysztof Sokołowski
#include "enhance/colour_look.hpp"

#include <algorithm>
#include <atomic>
#include <cstddef>

namespace olduvai::enhance {

namespace {

std::atomic<ColourLook> g_look{ColourLook::kOriginal};

std::uint8_t clamped(int v) {
    return static_cast<std::uint8_t>(std::clamp(v, 0, 255));
}

}  // namespace

bool parse_colour_look(const std::string& name, ColourLook& out) {
    if (name == "original") out = ColourLook::kOriginal;
    else if (name == "vivid") out = ColourLook::kVivid;
    else return false;
    return true;
}

void set_colour_look(ColourLook look) { g_look.store(look); }
ColourLook colour_look() { return g_look.load(); }

std::array<std::uint8_t, 3> vivid_rgb(std::array<std::uint8_t, 3> c) {
    constexpr int kSaturation = 13, kSaturationOf = 10;   // x1.3
    constexpr int kContrast = 108, kContrastOf = 100;     // x1.08
    constexpr int kMiddle = 128;
    // Rec. 601 luma: the colour's own light, which saturation moves away from.
    const int light = (299 * c[0] + 587 * c[1] + 114 * c[2]) / 1000;
    for (std::uint8_t& v : c) {
        const int saturated = light + (v - light) * kSaturation / kSaturationOf;
        v = clamped(kMiddle + (saturated - kMiddle) * kContrast / kContrastOf);
    }
    return c;
}

void colour_look_rgba(std::vector<std::uint8_t>& rgba, ColourLook look) {
    if (look != ColourLook::kVivid) return;
    VividMemo memo;
    for (std::size_t i = 0; i + 3 < rgba.size(); i += 4)
        if (rgba[i + 3] != 0) memo.apply(&rgba[i]);
}

}  // namespace olduvai::enhance
