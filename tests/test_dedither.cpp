// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Krzysztof Sokołowski
#include <doctest/doctest.h>

#include "enhance/dedither.hpp"
#include "enhance/upscale.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

using olduvai::enhance::Dedither;

namespace {

constexpr std::array<std::uint8_t, 3> kRed{200, 0, 0};
constexpr std::array<std::uint8_t, 3> kBlue{0, 0, 200};
constexpr std::array<std::uint8_t, 3> kMid{100, 0, 100};   // their mean, rounded

struct Picture {
    int w, h;
    std::vector<std::uint8_t> px;
    Picture(int w_, int h_) : w(w_), h(h_), px(static_cast<std::size_t>(w_ * h_) * 4, 255) {}
    void set(int x, int y, std::array<std::uint8_t, 3> c) {
        std::uint8_t* p = &px[static_cast<std::size_t>(y * w + x) * 4];
        p[0] = c[0]; p[1] = c[1]; p[2] = c[2];
    }
    std::array<std::uint8_t, 3> at(int x, int y) const {
        const std::uint8_t* p = &px[static_cast<std::size_t>(y * w + x) * 4];
        return {p[0], p[1], p[2]};
    }
};

// A 9x9 checkerboard of red and blue, its left three columns solid blue.
Picture checker_with_edge() {
    Picture p(9, 9);
    for (int y = 0; y < 9; ++y)
        for (int x = 0; x < 9; ++x)
            p.set(x, y, x < 3 ? kBlue : ((x + y) % 2 ? kRed : kBlue));
    return p;
}

}  // namespace

TEST_CASE("dedither: the names a setting takes") {
    Dedither d = Dedither::kOff;
    CHECK(olduvai::enhance::parse_dedither("strict", d));
    CHECK(d == Dedither::kStrict);
    CHECK(olduvai::enhance::parse_dedither("loose", d));
    CHECK(d == Dedither::kLoose);
    CHECK(olduvai::enhance::parse_dedither("off", d));
    CHECK(d == Dedither::kOff);
    CHECK_FALSE(olduvai::enhance::parse_dedither("smooth", d));
}

TEST_CASE("dedither: strict takes a checkerboard's inside, loose its edge too") {
    Picture strict = checker_with_edge();
    olduvai::enhance::dedither_rgba(strict.px, strict.w, strict.h, Dedither::kStrict);
    CHECK(strict.at(5, 4) == kMid);    // inside: all four beside it the other colour
    CHECK(strict.at(3, 4) == kRed);    // the edge beside the solid block: kept
    CHECK(strict.at(1, 4) == kBlue);   // the solid block: kept

    Picture loose = checker_with_edge();
    olduvai::enhance::dedither_rgba(loose.px, loose.w, loose.h, Dedither::kLoose);
    CHECK(loose.at(5, 4) == kMid);
    CHECK(loose.at(3, 4) == kMid);     // all four beside it blue, two corners red
    CHECK(loose.at(1, 4) == kBlue);

    Picture off = checker_with_edge();
    olduvai::enhance::dedither_rgba(off.px, off.w, off.h, Dedither::kOff);
    CHECK(off.px == checker_with_edge().px);
}

TEST_CASE("dedither: alternating rows are smoothed, a single line is not") {
    Picture rows(7, 9);
    for (int y = 0; y < 9; ++y)
        for (int x = 0; x < 7; ++x) rows.set(x, y, y % 2 ? kRed : kBlue);
    olduvai::enhance::dedither_rgba(rows.px, rows.w, rows.h, Dedither::kStrict);
    CHECK(rows.at(3, 4) == kMid);

    Picture line(7, 9);   // blue, one red row through the middle
    for (int y = 0; y < 9; ++y)
        for (int x = 0; x < 7; ++x) line.set(x, y, y == 4 ? kRed : kBlue);
    olduvai::enhance::dedither_rgba(line.px, line.w, line.h, Dedither::kLoose);
    CHECK(line.at(3, 4) == kRed);
    CHECK(line.at(3, 3) == kBlue);
}

TEST_CASE("dedither: transparent pixels are left alone and match nothing") {
    Picture p = checker_with_edge();
    p.px[static_cast<std::size_t>(4 * p.w + 5) * 4 + 3] = 0;   // (5,4) transparent
    olduvai::enhance::dedither_rgba(p.px, p.w, p.h, Dedither::kStrict);
    CHECK(p.at(5, 4) == kRed);    // its colour kept
    CHECK(p.at(4, 4) == kBlue);   // a neighbour of the hole is no checkerboard
}

TEST_CASE("dedither: upscale_rgba applies the process-wide mode before scaling") {
    const Picture p = checker_with_edge();
    olduvai::enhance::set_dedither(Dedither::kOff);
    const auto plain = olduvai::enhance::upscale_rgba(p.px, p.w, p.h, 2, "retro");
    olduvai::enhance::set_dedither(Dedither::kStrict);
    const auto smoothed = olduvai::enhance::upscale_rgba(p.px, p.w, p.h, 2, "retro");
    olduvai::enhance::set_dedither(Dedither::kOff);
    CHECK(plain != smoothed);
    const std::size_t i = static_cast<std::size_t>((8 * 18) + 10) * 4;   // (5,4) at x2
    CHECK(smoothed[i] == kMid[0]);
    CHECK(smoothed[i + 2] == kMid[2]);
    // Scale 1 is Classic's: never touched.
    olduvai::enhance::set_dedither(Dedither::kStrict);
    CHECK(olduvai::enhance::upscale_rgba(p.px, p.w, p.h, 1, "retro") == p.px);
    olduvai::enhance::set_dedither(Dedither::kOff);
}
