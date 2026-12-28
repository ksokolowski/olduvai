// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Krzysztof Sokołowski
// Colour look: Enhanced can draw the art more vivid (saturation and contrast
// up) on the picture before it is upscaled (upscale_rgba), after De-dither.
// Classic never upscales, so it is never touched.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace olduvai::enhance {

enum class ColourLook {
    kOriginal,   // the palette as the game sets it
    kVivid,      // saturation x1.3 around each colour's light, contrast x1.08
};

// "original" | "vivid"; false (and `out` untouched) for anything else.
bool parse_colour_look(const std::string& name, ColourLook& out);

// The look upscale_rgba applies, process-wide: original until the app sets it.
void set_colour_look(ColourLook look);
ColourLook colour_look();

// One colour made vivid.
std::array<std::uint8_t, 3> vivid_rgb(std::array<std::uint8_t, 3> c);

// vivid_rgb memoised: the art has few colours, so each is worked out once.
// Direct mapped by a multiplicative hash; a miss only recomputes.  One per
// thread.
class VividMemo {
public:
    void apply(std::uint8_t* rgb) {
        const std::uint32_t key = rgb[0] | static_cast<std::uint32_t>(rgb[1]) << 8 |
                                  static_cast<std::uint32_t>(rgb[2]) << 16;
        Slot& s = slots_[(key * 2654435761U) >> (32 - kBits)];
        if (s.key != key) s = {key, vivid_rgb({rgb[0], rgb[1], rgb[2]})};
        rgb[0] = s.rgb[0];
        rgb[1] = s.rgb[1];
        rgb[2] = s.rgb[2];
    }

private:
    static constexpr int kBits = 8;
    struct Slot {
        std::uint32_t key = ~0U;
        std::array<std::uint8_t, 3> rgb{};
    };
    std::array<Slot, 1U << kBits> slots_{};
};

// The pass on RGBA pixels; transparent pixels are kept.  kOriginal does
// nothing.
void colour_look_rgba(std::vector<std::uint8_t>& rgba, ColourLook look);

}  // namespace olduvai::enhance
