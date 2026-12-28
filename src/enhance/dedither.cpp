// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Krzysztof Sokołowski
#include "enhance/dedither.hpp"

#include <algorithm>
#include <atomic>
#include <cstddef>

#include "enhance/colour_look.hpp"
#include "enhance/parallel_rows.hpp"

namespace olduvai::enhance {

namespace {

std::atomic<Dedither> g_mode{Dedither::kOff};

// The colour a dithered pixel alternates with, or 0 when it is not one.
// `at(dx, dy)` reads the word beside it.
template <typename At>
std::uint32_t dithered_with(std::uint32_t c, const At& at, Dedither mode) {
    const std::uint32_t l = at(-1, 0), r = at(1, 0), u = at(0, -1), d = at(0, 1);
    if (l == c && r == c && u == c && d == c) return 0;
    const int corners = (at(-1, -1) == c) + (at(1, 1) == c) + (at(1, -1) == c) +
                        (at(-1, 1) == c);
    // A checkerboard: the four beside it one other colour, the corners its own.
    if (l != 0 && l != c && l == r && l == u && l == d && corners == 4) return l;
    // Rows or columns alternating, confirmed two on, so a single line between
    // two of another colour is not taken.
    if (u != 0 && u != c && u == d && l == c && r == c && at(0, -2) == c &&
        at(0, 2) == c)
        return u;
    if (l != 0 && l != c && l == r && u == c && d == c && at(-2, 0) == c &&
        at(2, 0) == c)
        return l;
    if (mode != Dedither::kLoose) return 0;
    // A checkerboard's edge: three of the four beside it one other colour,
    // two corners its own.
    for (const std::uint32_t o : {l, r, u, d}) {
        if (o == 0 || o == c) continue;
        if ((l == o) + (r == o) + (u == o) + (d == o) >= 3 && corners >= 2) return o;
    }
    return 0;
}

}  // namespace

bool parse_dedither(const std::string& name, Dedither& out) {
    if (name == "off") out = Dedither::kOff;
    else if (name == "strict") out = Dedither::kStrict;
    else if (name == "loose") out = Dedither::kLoose;
    else return false;
    return true;
}

void set_dedither(Dedither mode) { g_mode.store(mode, std::memory_order_relaxed); }

Dedither dedither() { return g_mode.load(std::memory_order_relaxed); }

void dedither_look_rgba(const std::vector<std::uint8_t>& src,
                        std::vector<std::uint8_t>& out, int width, int height,
                        Dedither mode, ColourLook look) {
    out = src;
    if ((mode == Dedither::kOff && look != ColourLook::kVivid) || width <= 0 ||
        height <= 0)
        return;
    // One dispatch: each band reads only `src` and writes only its rows of
    // `out`, so any split gives the serial bytes (parallel_rows.hpp).
    parallel_rows(height, [&](int y0, int y1) {
        // The band's rows and two either side as words, transparent and
        // outside the image as 0, with a border of two: no read is
        // bounds-checked.
        constexpr int kPad = 2;
        const std::ptrdiff_t w = width + 2 * kPad;
        std::vector<std::uint32_t> words(static_cast<std::size_t>(w) *
                                             static_cast<std::size_t>(y1 - y0 + 2 * kPad),
                                         0);
        for (int y = std::max(0, y0 - kPad); y < std::min(height, y1 + kPad); ++y) {
            const std::uint8_t* p = &src[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) * 4];
            std::uint32_t* row = &words[static_cast<std::size_t>((y - y0 + kPad) * w + kPad)];
            for (int x = 0; x < width; ++x, p += 4)
                if (p[3] != 0)
                    row[x] = 0xff000000U | p[0] | static_cast<std::uint32_t>(p[1]) << 8 |
                             static_cast<std::uint32_t>(p[2]) << 16;
        }
        VividMemo memo;
        for (int y = y0; y < y1; ++y) {
            const std::ptrdiff_t row = (y - y0 + kPad) * w + kPad;
            std::uint8_t* q = &out[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) * 4];
            for (int x = 0; x < width; ++x, q += 4) {
                const std::ptrdiff_t i = row + x;
                const std::uint32_t c = words[static_cast<std::size_t>(i)];
                if (c == 0) continue;
                if (mode != Dedither::kOff) {
                    const auto at = [&](int dx, int dy) {
                        return words[static_cast<std::size_t>(i + dy * w + dx)];
                    };
                    if (const std::uint32_t other = dithered_with(c, at, mode); other != 0) {
                        for (int k = 0; k < 3; ++k)
                            q[k] = static_cast<std::uint8_t>(
                                (((c >> (8 * k)) & 0xffU) + ((other >> (8 * k)) & 0xffU) + 1) / 2);
                    }
                }
                if (look == ColourLook::kVivid) memo.apply(q);
            }
        }
    });
}

void dedither_rgba(std::vector<std::uint8_t>& rgba, int width, int height,
                   Dedither mode) {
    std::vector<std::uint8_t> out;
    dedither_look_rgba(rgba, out, width, height, mode, ColourLook::kOriginal);
    rgba.swap(out);
}

}  // namespace olduvai::enhance
