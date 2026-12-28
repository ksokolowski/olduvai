// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Krzysztof Sokołowski
// Smooth-motion pacing: fixed 18 Hz logic (EXE-faithful), each tick filled
// with interpolated render frames.
//   * vsync: frames at a continuous alpha (placed_alpha), paced by the
//     panel, smooth at any refresh; each tick's deadline is a frame after the
//     last one's, so logic averages 18 Hz (60 Hz = 3.3 refreshes a tick).
//   * fallback (vsync refused): `discrete_n` evenly spaced sub-frames with
//     SDL_Delay.
// The caller's render_at(alpha, sub) interpolates, composes, presents and
// restores; this owns the schedule and pacing.

#pragma once

#include <SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "presentation/pacing.hpp"   // unthrottled, pace_delay
#include "presentation/render/smooth_config.hpp"

namespace olduvai::presentation {

// Sub-frames per tick for the discrete fallback (and the density hint): from
// the refresh rate, clamped [4,5] (5 x ~9.6 ms worst HD compose fits the 55 ms
// tick).  smooth_subframes / OLDUVAI_SMOOTH_SUBFRAMES override (env > config >
// derived).
inline int smooth_subframe_count(SDL_Window* win) {
    int refresh_hz = 60;
    SDL_DisplayMode dm;
    const int di = win != nullptr ? SDL_GetWindowDisplayIndex(win) : 0;
    if (di >= 0 && SDL_GetCurrentDisplayMode(di, &dm) == 0 &&
        dm.refresh_rate > 0) {
        refresh_hz = dm.refresh_rate;
    }
    const int derived =
        std::clamp(static_cast<int>(std::lround(refresh_hz / 18.0)), 4, 5);
    return resolve_subframe_count(std::getenv("OLDUVAI_SMOOTH_SUBFRAMES"),
                                  smooth_present_config().subframes, derived);
}

// Was the count asked for (a ceiling) or derived (a hint)?  Capping the derived
// default on a 144 Hz panel cost fps 126 -> 87, 1% low 56 -> 29, jitter 1.45 ->
// 6.00 ms for 2.6% game speed.  Both fill loops use this one definition.
inline bool smooth_subframes_explicit() {
    const SmoothPresentConfig& c = smooth_present_config();
    const bool dropped = c.vsync_off &&
                         std::getenv("OLDUVAI_NO_VSYNC") == nullptr &&
                         is_kmsdrm(SDL_GetCurrentVideoDriver());
    return resolve_subframes_explicit(std::getenv("OLDUVAI_SMOOTH_SUBFRAMES"),
                                      c.subframes, dropped);
}

// Request runtime vsync for the smooth fill; true if the driver accepted it
// (SDL >= 2.0.18).  smooth_vsync=off or OLDUVAI_NO_VSYNC forces the fallback;
// the config knob is ignored under kmsdrm (resolve_vsync_off), and the count
// pinned with it caps nothing there, with a log line.
inline bool smooth_try_enable_vsync(SDL_Renderer* ren, bool smooth) {
    // Timedemo: no vsync, which would pace the presents at the display's rate.
    if (!smooth || ren == nullptr || unthrottled()) return false;
    const char* env = std::getenv("OLDUVAI_NO_VSYNC");
    const char* driver = SDL_GetCurrentVideoDriver();
    const bool config_off = smooth_present_config().vsync_off;
    if (resolve_vsync_off(env, config_off, driver)) return false;
    if (config_off && env == nullptr) {
        static bool told = false;
        if (!told) {
            std::fprintf(stderr, "smooth: smooth_vsync=off ignored under "
                                 "kmsdrm (it would mean async page flips, "
                                 "which this driver rejects); vsync on, "
                                 "smooth_subframes a hint\n");
            told = true;
        }
    }
    return SDL_RenderSetVSync(ren, 1) == 0;
}

// Per-loop pacing state.  `deadline_ms` persists across ticks (declare it
// outside the frame loop, once per render loop).
struct SmoothPacer {
    bool vsync = false;
    int discrete_n = 4;
    Uint32 frame_ms = 1000 / 18;
    double deadline_ms = -1.0;      // the vsync fill's tick ends here
    double last_return_ms = -1.0;   // the vsync fill's last present, returned
};

// The vsync fill's alpha for a picture begun at `now_ms` in a tick that spans
// [start_ms, start_ms + frame_ms) on the deadline chain, its fill begun at
// `tick_ms`.  A present waits for the flip before it, so presents return a
// refresh apart and the picture drawn after one is seen a fixed time later:
// placing it where the last present returned, on the deadlines' timeline,
// steps every picture by a refresh, across ticks too.  Placed from the fill's
// own start, which the logic step delays and jitters, a third of the A13's
// ticks began with a short step.  A quarter refresh ahead, so a tick's first
// picture shows its move (from the deadline itself it was sometimes at 0 and
// a move from standstill was seen a refresh later, 3 ms on average); the last
// picture before a deadline is then held at 1 by at most that quarter.  No
// present in the last tick (the first, or after a menu): from `now_ms`.
inline float placed_alpha(double now_ms, double tick_ms, double start_ms,
                          double last_return_ms, double refresh_ms,
                          double frame_ms) {
    const bool follows = last_return_ms >= 0.0 &&
                         tick_ms - last_return_ms < frame_ms;
    const double t = follows ? last_return_ms + refresh_ms / 4 - start_ms
                             : now_ms - tick_ms;
    return static_cast<float>(std::clamp(t / frame_ms, 0.0, 1.0));
}

// The window's display refresh, read once; 60 Hz where unknown.
inline double display_refresh_ms() {
    static const double ms = [] {
        SDL_DisplayMode dm;
        return SDL_GetCurrentDisplayMode(0, &dm) == 0 && dm.refresh_rate > 0
                   ? 1000.0 / dm.refresh_rate
                   : 1000.0 / 60.0;
    }();
    return ms;
}

inline double pacer_now_ms() {
    return static_cast<double>(SDL_GetPerformanceCounter()) * 1000.0 /
           static_cast<double>(SDL_GetPerformanceFrequency());
}

// Fill one logic tick with interpolated frames; render_at(alpha, sub) is
// called 1..N times.  True if the vsync fill consumed the tick: the caller
// must then skip its own delay.
template <class RenderAt>
inline bool smooth_fill_tick(SmoothPacer& p, RenderAt&& render_at) {
    // Timedemo: the discrete sub-frames, unpaced (the vsync fill is timed).
    if (p.vsync && !unthrottled()) {
        const double tick_ms = pacer_now_ms();
        // A frame after the last tick's deadline, not after this fill began:
        // the time outside the fill (the logic step, 11 ms on the A13, which
        // ran the game at 15 Hz) and a picture's overshoot are repaid.  A
        // pause or a capped tick starts afresh.
        if (p.deadline_ms < 0.0 || tick_ms - p.deadline_ms > p.frame_ms)
            p.deadline_ms = tick_ms;
        p.deadline_ms += p.frame_ms;
        int sub = 0;
        while (true) {
            ++sub;
            render_at(placed_alpha(pacer_now_ms(), tick_ms,
                                   p.deadline_ms - p.frame_ms,
                                   p.last_return_ms, display_refresh_ms(),
                                   p.frame_ms),
                      sub);
            p.last_return_ms = pacer_now_ms();
            if (p.last_return_ms >= p.deadline_ms) return true;
            // Stopping early on the sub-frame cap leaves time, and the caller
            // must sleep it (else the game runs fast: 20.52 Hz measured).
            if ((smooth_subframes_explicit() && sub >= p.discrete_n) ||
                sub >= 64) {
                p.deadline_ms = -1.0;
                return false;
            }
        }
    }
    for (int sub = 1; sub <= p.discrete_n; ++sub) {
        const Uint32 st = SDL_GetTicks();
        float alpha = static_cast<float>(sub) / static_cast<float>(p.discrete_n);
        if (alpha > 1.0f) alpha = 1.0f;
        render_at(alpha, sub);
        const Uint32 sub_ms = p.frame_ms / static_cast<Uint32>(p.discrete_n);
        const Uint32 spent = SDL_GetTicks() - st;
        if (sub < p.discrete_n && spent < sub_ms) pace_delay(sub_ms - spent);
    }
    return false;
}

}  // namespace olduvai::presentation
