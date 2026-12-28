// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Krzysztof Sokołowski
// The Margin enemies mode a level runs with (systems/margin_walkers.hpp).
// The setting acts only in Enhanced with Aspect widescreen, read from the
// configuration and never from the window's actual margin, so a Live game
// does not depend on the screen's shape.  A replay or trace keeps Still
// unless --margin-enemies was on the command line: its file names no setting.
#pragma once

#include <string>

#include "systems/margin_walkers.hpp"

namespace olduvai::presentation {

template <class Opts>
systems::MarginMode effective_margin_mode(const Opts& o) {
    if (!o.enhanced || o.aspect != "widescreen") return systems::MarginMode::kStill;
    if ((!o.replay.empty() || !o.trace.empty()) && !o.margin_enemies_from_cli)
        return systems::MarginMode::kStill;
    if (o.margin_enemies == "live") return systems::MarginMode::kLive;
    if (o.margin_enemies == "walk") return systems::MarginMode::kWalk;
    return systems::MarginMode::kStill;
}

}  // namespace olduvai::presentation
