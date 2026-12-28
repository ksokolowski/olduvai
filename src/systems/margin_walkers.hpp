// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Krzysztof Sokołowski
// Margin enemies: in Enhanced widescreen the margins show the neighbouring
// screens, and their walking monsters walk there as stand-ins, on their own
// screen's ground.
// Walk only shows them; Live hands them to the game on a side entry.  The
// stand-ins never read or write the game's RNG.
#pragma once

#include <vector>

#include "core/collision_bitmap.hpp"
#include "core/types.hpp"

namespace olduvai::systems {

enum class MarginMode { kStill, kWalk, kLive };

struct MarginWalker {
    core::Entity e;
    int store_index = -1;   // the entity it stands in for, in its screen's list
};

struct MarginSide {
    int screen = -1;                   // -1: no neighbour
    core::CollisionBitmap collision;   // the neighbour's ground
    std::vector<MarginWalker> walkers;
    std::vector<core::Entity> resting;   // choose_resting: drawn, never moved
};

struct MarginWalkers {
    MarginMode mode = MarginMode::kStill;
    MarginSide left, right;
};

// One tick of every stand-in's walk; Still moves nothing.  Called by run_tick
// in a tick where time runs.
void tick_margin_walkers(MarginWalkers& m, int frame, int l3a_phase_counter);

// The stand-ins for a neighbour's stored list: a monster that appeared on an
// earlier visit and was walking, from where it was stored.  One not yet
// appeared gets none: nothing on a screen spawns before the player reaches it.
std::vector<MarginWalker> choose_walkers(const std::vector<core::Entity>& stored,
                                         int l3a_phase_counter);

// A stored monster that walks in the margin (choose_walkers' test).
bool walks_in_margin(const core::Entity& e);

// The monsters a neighbour's margin shows as stored in Walk and Live: ones
// that appeared and do not walk (knocked out, fleeing, spawning), where and as
// the player left them.  Away from the player nothing on that screen runs, so
// this is what a return finds.
std::vector<core::Entity> choose_resting(const std::vector<core::Entity>& stored);

// Live hands over on a side entry only: Live when the stand-ins were built
// and after the bind (a switch to 4:3 or Walk ends it), and not when a death
// respawns the player onto the next screen (no edge is entered).
bool hand_over_applies(MarginMode before, MarginMode after, bool side_entry,
                       bool respawned);

// Live, on a side entry: each stand-in's entity in the entered screen's list
// carries on from it, awake.  `dir` is the pan: 'R' when the player moved
// right (and arrives at the left edge).  The guard keeps the original's
// hidden wait for a stand-in within 40 px of the entry edge or off the
// player's height.  Returns how many were handed over.
int hand_over_walkers(const MarginSide& side, std::vector<core::Entity>& entered,
                      char dir, int py);

}  // namespace olduvai::systems
