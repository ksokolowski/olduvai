// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Krzysztof Sokołowski
#include "doctest/doctest.h"

#include <cstdint>
#include <vector>

#include "enhance/colour_look.hpp"
#include "enhance/upscale.hpp"

using namespace olduvai::enhance;

TEST_CASE("colour look: parse") {
    ColourLook l = ColourLook::kVivid;
    CHECK(parse_colour_look("original", l));
    CHECK(l == ColourLook::kOriginal);
    CHECK(parse_colour_look("vivid", l));
    CHECK(l == ColourLook::kVivid);
    CHECK_FALSE(parse_colour_look("loud", l));
    CHECK(l == ColourLook::kVivid);
}

TEST_CASE("colour look: vivid moves colour away from grey, keeps grey") {
    // A grey has nothing to saturate; contrast moves it from the middle.
    const auto g = vivid_rgb({128, 128, 128});
    CHECK(g[0] == 128);
    CHECK(g[0] == g[1]);
    CHECK(g[1] == g[2]);
    CHECK(vivid_rgb({200, 200, 200})[0] > 200);
    CHECK(vivid_rgb({40, 40, 40})[0] < 40);
    // A colour's channels spread.
    const auto c = vivid_rgb({180, 120, 60});
    CHECK(c[0] - c[2] > 180 - 60);
    // Black and white stay.
    CHECK(vivid_rgb({0, 0, 0}) == std::array<std::uint8_t, 3>{0, 0, 0});
    CHECK(vivid_rgb({255, 255, 255}) == std::array<std::uint8_t, 3>{255, 255, 255});
}

TEST_CASE("colour look: the RGBA pass keeps transparency and alpha") {
    std::vector<std::uint8_t> px = {180, 120, 60, 255, 180, 120, 60, 0};
    const std::vector<std::uint8_t> before = px;
    colour_look_rgba(px, ColourLook::kOriginal);
    CHECK(px == before);
    colour_look_rgba(px, ColourLook::kVivid);
    const auto c = vivid_rgb({180, 120, 60});
    CHECK(px[0] == c[0]);
    CHECK(px[1] == c[1]);
    CHECK(px[2] == c[2]);
    CHECK(px[3] == 255);
    CHECK(std::vector<std::uint8_t>(px.begin() + 4, px.end()) ==
          std::vector<std::uint8_t>(before.begin() + 4, before.end()));
}

TEST_CASE("colour look: upscale_rgba applies it above scale 1 only") {
    const std::vector<std::uint8_t> px = {180, 120, 60, 255};
    set_colour_look(ColourLook::kVivid);
    const auto x1 = upscale_rgba(px, 1, 1, 1, "native");
    const auto x2 = upscale_rgba(px, 1, 1, 2, "smooth");
    set_colour_look(ColourLook::kOriginal);
    const auto plain = upscale_rgba(px, 1, 1, 2, "smooth");
    CHECK(x1 == px);
    const auto c = vivid_rgb({180, 120, 60});
    REQUIRE(x2.size() == 16);
    CHECK(x2[0] == c[0]);
    CHECK(x2[2] == c[2]);
    CHECK(plain[0] == 180);
}
