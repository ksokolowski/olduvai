// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Krzysztof Sokołowski
#include "systems/margin_walkers.hpp"

#include <cstddef>

#include "systems/monster_ai.hpp"   // walk_stand_in, at_player_level
#include "systems/sprite_ids.hpp"   // is_monster

namespace olduvai::systems {

void tick_margin_walkers(MarginWalkers& m, int frame, int l3a_phase_counter) {
    if (m.mode == MarginMode::kStill) return;
    for (MarginSide* side : {&m.left, &m.right}) {
        for (MarginWalker& w : side->walkers)
            walk_stand_in(w.e, frame, &side->collision, l3a_phase_counter);
        // A knocked-out one swaps its two KO frames as tick_ko does (the
        // counter's parity, which steps on even ticks); its timer is not run.
        if (frame & 1) continue;
        for (core::Entity& e : side->resting)
            if (e.state == static_cast<int>(core::MonsterState::Ko) &&
                e.ko_spr > 0)
                e.sprite = e.sprite == e.ko_spr ? e.ko_spr + 1 : e.ko_spr;
    }
}

namespace {

// Entry hides a stand-in this close to the edge the player arrives at.
constexpr int kEntryGuard = 40;
// The walk's range (tick_heading_player keeps x in 20..275).
constexpr int kWalkLo = 20, kWalkHi = 275;

}  // namespace

bool walks_in_margin(const core::Entity& e) {
    return e.active && is_monster(e.obj_type) &&
           e.state == static_cast<int>(core::MonsterState::HeadingPlayer);
}

std::vector<core::Entity> choose_resting(const std::vector<core::Entity>& stored) {
    std::vector<core::Entity> out;
    for (const core::Entity& e : stored) {
        if (!e.active || !e.visible || !is_monster(e.obj_type)) continue;
        const auto st = static_cast<core::MonsterState>(e.state);
        // A level 7 sleeper is visible only once its screen has run: on a
        // screen not yet visited it shows nothing, as every monster there.
        if (st == core::MonsterState::Ko || st == core::MonsterState::RunningAway ||
            st == core::MonsterState::Spawn || is_l7_asleep(e))
            out.push_back(e);
    }
    return out;
}

bool hand_over_applies(MarginMode before, MarginMode after, bool side_entry,
                       bool respawned) {
    return before == MarginMode::kLive && after == MarginMode::kLive &&
           side_entry && !respawned;
}

std::vector<MarginWalker> choose_walkers(const std::vector<core::Entity>& stored,
                                         int l3a_phase_counter) {
    std::vector<MarginWalker> out;
    for (std::size_t i = 0; i < stored.size(); ++i) {
        const core::Entity& s = stored[i];
        if (!walks_in_margin(s)) continue;
        MarginWalker w{s, static_cast<int>(i)};
        w.e.visible = true;
        stand_in_sprite(w.e, l3a_phase_counter);
        out.push_back(w);
    }
    return out;
}

int hand_over_walkers(const MarginSide& side, std::vector<core::Entity>& entered,
                      char dir, int py) {
    int n = 0;
    for (const MarginWalker& w : side.walkers) {
        if (w.store_index < 0 ||
            w.store_index >= static_cast<int>(entered.size()))
            continue;
        if (dir == 'R' && w.e.x < kWalkLo + kEntryGuard) continue;
        if (dir == 'L' && w.e.x > kWalkHi - kEntryGuard) continue;
        if (!at_player_level(w.e.y, py)) continue;
        core::Entity& e = entered[static_cast<std::size_t>(w.store_index)];
        if (!walks_in_margin(e)) continue;
        e.x = w.e.x;
        e.direction = w.e.direction;
        e.facing_left = w.e.facing_left;
        e.state_counter = w.e.state_counter;
        e.sprite = w.e.sprite;
        e.visible = true;
        e.state = static_cast<int>(core::MonsterState::HeadingPlayer);
        ++n;
    }
    return n;
}

}  // namespace olduvai::systems
