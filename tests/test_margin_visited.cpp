// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Krzysztof Sokołowski
// Margin enemies show a neighbour's monsters in Walk and Live only once its
// screen has been visited, including a monster the level data starts awake
// (walking from the screen's entry), which used to walk in the margin from
// the level's first frame: display level 5's brown bears (screens 1 to 4).
//
// Data-gated: exits 77 (CTest SKIP_RETURN_CODE) when game data is absent.
// Game dir: $OLDUVAI_GAME_DATA, falling back to the repo-local game_data.

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <initializer_list>

#include "presentation/level/level_setup.hpp"
#include "presentation/level/level_state.hpp"
#include "systems/margin_walkers.hpp"

namespace fs = std::filesystem;
using olduvai::presentation::bind_screen;
using olduvai::presentation::load_level;
using olduvai::presentation::Loaded;
using olduvai::systems::MarginMode;

namespace {

int fails = 0;
void check(bool ok, const char* what, int line) {
    if (ok) return;
    std::fprintf(stderr, "FAIL line %d: %s\n", line, what);
    ++fails;
}
#define CHECK(c) check((c), #c, __LINE__)

bool starts_awake(const Loaded& g, int key) {
    const auto it = g.store.find(key);
    if (it == g.store.end()) return false;
    return std::any_of(it->second.begin(), it->second.end(),
                       olduvai::systems::walks_in_margin);
}

bool shows_none(const olduvai::systems::MarginSide& s) {
    return s.walkers.empty() && s.resting.empty();
}

// internal level `level` from `start`: its next screen's awake monster stays
// out of the margin until that screen is visited, then walks there.
void check_level(const fs::path& dir, int level, int start, MarginMode mode) {
    Loaded g;
    g.margin_mode_of = [mode] { return mode; };
    if (!load_level(dir, g, level, start)) {
        std::fprintf(stderr, "FAIL: level %d did not load\n", level);
        ++fails;
        return;
    }
    const int next = start + 1;
    CHECK(starts_awake(g, next));   // the case this test is about
    CHECK(g.state.margin.right.screen == next);
    CHECK(shows_none(g.state.margin.right));   // not yet visited
    bind_screen(g, next);
    bind_screen(g, start);
    CHECK(!g.state.margin.right.walkers.empty());   // visited: it walks there
}

}  // namespace

int main() {
    fs::path dir;
    if (const char* env = std::getenv("OLDUVAI_GAME_DATA")) dir = env;
    else dir = fs::path(OLDUVAI_SOURCE_DIR) / "game_data";
    if (!fs::exists(dir / "FILESA.VGA")) {
        std::printf("margin_visited: SKIP — game data not found at %s\n",
                    dir.string().c_str());
        return 77;
    }
    for (const MarginMode mode : {MarginMode::kWalk, MarginMode::kLive}) {
        check_level(dir, 3, 0, mode);   // display level 5: screen 1's bear
        check_level(dir, 3, 2, mode);   // and screen 3's
    }
    if (fails == 0) std::puts("margin_visited: OK");
    return fails == 0 ? 0 : 1;
}
