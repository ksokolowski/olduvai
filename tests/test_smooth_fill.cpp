// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Krzysztof Sokołowski
// smooth_fill_tick's return value: true tells TickPacer::end_tick to skip its
// sleep, so it may only be true when the vsync fill consumed the tick.
#include "doctest/doctest.h"

#include <SDL.h>

#include "presentation/render/smooth_config.hpp"
#include "presentation/render/smooth_present.hpp"

using namespace olduvai::presentation;

namespace {
// Set an explicit sub-frame count for one scope (the config key's path).
struct ExplicitSubframes {
    int saved;
    explicit ExplicitSubframes(int n) : saved(smooth_present_config().subframes) {
        smooth_present_config().subframes = n;
    }
    ~ExplicitSubframes() { smooth_present_config().subframes = saved; }
};
}  // namespace

TEST_CASE("smooth_fill_tick: stopping on the sub-frame cap is not a paced tick") {
    const ExplicitSubframes cap(2);
    SmoothPacer p{/*vsync=*/true, /*discrete_n=*/2, /*frame_ms=*/1000, -1.0, -1.0};
    int calls = 0;
    const bool paced = smooth_fill_tick(p, [&](float, int) { ++calls; });
    CHECK(calls == 2);
    CHECK_FALSE(paced);   // 1000 ms budget unmet: the caller must still wait
}

TEST_CASE("smooth_fill_tick: a met budget is a paced tick") {
    const ExplicitSubframes cap(2);
    SmoothPacer p{/*vsync=*/true, /*discrete_n=*/2, /*frame_ms=*/1, -1.0, -1.0};
    int calls = 0;
    const bool paced =
        smooth_fill_tick(p, [&](float, int) { ++calls; SDL_Delay(3); });
    CHECK(calls == 1);
    CHECK(paced);
}

// Time outside the fill (the logic step) counts against the tick: the fill
// counted from its own start, and the A13's 11 ms logic step ran it at 15 Hz.
// Read from the deadline, not from pictures drawn between sleeps: a busy
// machine sleeps longer than asked.
TEST_CASE("smooth_fill_tick: time outside the fill counts against the tick") {
    SmoothPacer p{/*vsync=*/true, /*discrete_n=*/4, /*frame_ms=*/20000, -1.0, -1.0};
    double due = 0.0;
    const auto see_due = [&](float, int) {
        due = p.deadline_ms;
        p.deadline_ms = 0.0;   // ends the tick at once
    };
    // The last tick was due 10 s ago: this one is due a frame after that.
    const double last = pacer_now_ms() - 10000.0;
    p.deadline_ms = last;
    CHECK(smooth_fill_tick(p, see_due));
    CHECK(due == last + 20000.0);

    // Due longer ago than a frame, after a pause: a whole frame from now.
    const double now = pacer_now_ms();
    p.deadline_ms = now - 20001.0;
    CHECK(smooth_fill_tick(p, see_due));
    CHECK(due >= now + 20000.0);
}

TEST_CASE("placed_alpha: where the last present returned, on the deadlines' timeline") {
    // A 60 Hz panel, 55 ms ticks on deadlines 55 and 110, presents returning
    // a refresh apart; each picture a quarter refresh ahead of the return.
    const double r = 1000.0 / 60.0;
    const double q = r / 4;
    CHECK(placed_alpha(50.0, 40.0, 0.0, 2 * r, r, 55.0) ==
          doctest::Approx((2 * r + q) / 55.0));
    // The last picture of tick 0 (after the return at 3r, before 55) and the
    // first of tick 1 (after the return at 4r, past it) step by a refresh, as
    // every other picture does.
    const float last = placed_alpha(3 * r, 40.0, 0.0, 3 * r, r, 55.0);
    const float first = placed_alpha(78.0, 78.0, 55.0, 4 * r, r, 55.0);
    CHECK(1.0 + static_cast<double>(first) - static_cast<double>(last) ==
          doctest::Approx(r / 55.0));
    // The fill's own start, which the logic step delays, moves nothing.
    CHECK(placed_alpha(90.0, 90.0, 55.0, 4 * r, r, 55.0) == first);
    // A return just past the deadline still shows a quarter refresh of the
    // move; one just before it is held at the tick's places by under that.
    CHECK(placed_alpha(56.0, 56.0, 55.0, 55.0, r, 55.0) ==
          doctest::Approx(q / 55.0));
    CHECK(placed_alpha(54.0, 40.0, 0.0, 54.0, r, 55.0) == 1.0f);
    // No present within the last tick (the first tick, or after a menu):
    // from when the fill begins.
    CHECK(placed_alpha(107.0, 107.0, 107.0, -1.0, r, 55.0) == 0.0f);
    CHECK(placed_alpha(120.0, 107.0, 107.0, 10.0, r, 55.0) ==
          doctest::Approx(13.0 / 55.0));
}
