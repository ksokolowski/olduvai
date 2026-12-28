// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Krzysztof Sokołowski
#include <doctest/doctest.h>

#include "core/rng.hpp"
#include "presentation/sequence/transition_geometry.hpp"
#include "systems/frame_runner.hpp"
#include "systems/margin_walkers.hpp"
#include "systems/monster_ai.hpp"
#include "systems/player.hpp"

#include <algorithm>

using olduvai::core::CollisionBitmap;
using olduvai::core::Entity;
using olduvai::core::MonsterState;
using olduvai::systems::MarginMode;
using olduvai::systems::MarginWalker;
using olduvai::systems::MarginWalkers;

namespace {

// Ground under a walker at y 100: its foot probe reads y 130 (probe_si 30).
CollisionBitmap floor_from(int x0, int x1) {
    CollisionBitmap c;
    c.clear();
    for (int x = x0; x <= x1; ++x) c.set_bit(x, 130);
    return c;
}

Entity walker_at(int x) {
    Entity e;
    e.active = true;
    e.visible = true;
    e.x = x;
    e.y = 100;
    e.state = static_cast<int>(MonsterState::HeadingPlayer);
    e.direction = 0;   // right
    return e;
}

MarginWalkers one_walker(MarginMode mode, int x0, int x1, int start) {
    MarginWalkers m;
    m.mode = mode;
    m.right.screen = 3;
    m.right.collision = floor_from(x0, x1);
    m.right.walkers.push_back(MarginWalker{walker_at(start), 0});
    return m;
}

}  // namespace

TEST_CASE("margin walker: walks 4 px every other tick and turns at the ground's end") {
    MarginWalkers m = one_walker(MarginMode::kWalk, 40, 200, 100);
    olduvai::systems::tick_margin_walkers(m, /*frame=*/0, 0);
    CHECK(m.right.walkers[0].e.x == 104);
    olduvai::systems::tick_margin_walkers(m, /*frame=*/1, 0);
    CHECK(m.right.walkers[0].e.x == 104);   // odd tick: sprite only
    bool turned = false;
    int lo = 1000, hi = -1;
    for (int f = 2; f < 400; ++f) {
        const int before = m.right.walkers[0].e.direction;
        olduvai::systems::tick_margin_walkers(m, f, 0);
        turned = turned || m.right.walkers[0].e.direction != before;
        lo = std::min(lo, m.right.walkers[0].e.x);
        hi = std::max(hi, m.right.walkers[0].e.x);
    }
    CHECK(turned);
    CHECK(lo >= 40);         // never off the ground (x 40..200)
    CHECK(hi <= 200);
    CHECK(hi - lo >= 100);   // and it walks the platform, not a corner
}

TEST_CASE("margin walker: Still does not move") {
    MarginWalkers m = one_walker(MarginMode::kStill, 40, 200, 100);
    for (int f = 0; f < 20; ++f) olduvai::systems::tick_margin_walkers(m, f, 0);
    CHECK(m.right.walkers[0].e.x == 100);
}

TEST_CASE("margin walker: holds while time is stopped") {
    olduvai::systems::SystemsState s;
    s.margin = one_walker(MarginMode::kWalk, 40, 200, 100);
    s.teleport_in_ticks = 3;   // the Enhanced arrival stops time
    s.frame_counter = 0;
    olduvai::systems::run_tick(s, olduvai::systems::FrameInputs{}, /*paused=*/false);
    CHECK(s.margin.right.walkers[0].e.x == 100);
    s.teleport_in_ticks = 0;
    s.frame_counter = 0;
    olduvai::systems::run_tick(s, olduvai::systems::FrameInputs{}, /*paused=*/false);
    CHECK(s.margin.right.walkers[0].e.x != 100);
}

TEST_CASE("margin walker: never touches the RNG") {
    MarginWalkers m = one_walker(MarginMode::kWalk, 40, 200, 100);
    const auto before = olduvai::core::global_rng().state();
    for (int f = 0; f < 200; ++f) olduvai::systems::tick_margin_walkers(m, f, 0);
    CHECK(olduvai::core::global_rng().state() == before);
}

namespace {

Entity monster(MonsterState st, int x) {
    Entity e = walker_at(x);
    e.obj_type = olduvai::core::ObjType::RedDino;
    e.state = static_cast<int>(st);
    e.init_x = 150;
    e.init_y = 100;
    return e;
}

olduvai::systems::MarginSide side_with(int x, int y) {
    olduvai::systems::MarginSide s;
    s.screen = 4;
    MarginWalker w{walker_at(x), 0};
    w.e.y = y;
    w.e.direction = 1;
    w.e.facing_left = true;
    w.e.state_counter = 5;
    w.e.sprite = 77;
    s.walkers.push_back(w);
    return s;
}

}  // namespace

TEST_CASE("choose_walkers: only a monster that has appeared and walks; none for one not yet appeared") {
    Entity dormant = monster(MonsterState::Reset, 60);   // level 7's, asleep
    dormant.obj_type = olduvai::core::ObjType::MonsterL7A;
    std::vector<Entity> stored{monster(MonsterState::Reset, 60),
                               monster(MonsterState::HeadingPlayer, 210),
                               monster(MonsterState::Ko, 90),
                               monster(MonsterState::RunningAway, 90),
                               monster(MonsterState::Dead, 90),
                               dormant};
    stored[1].direction = 1;
    const auto w = olduvai::systems::choose_walkers(stored, 0);
    REQUIRE(w.size() == 1);
    CHECK(w[0].store_index == 1);
    CHECK(w[0].e.x == 210);   // where it was stored
    CHECK(w[0].e.direction == 1);
}

TEST_CASE("hand_over: a walker in the open carries over awake") {
    std::vector<Entity> entered{monster(MonsterState::HeadingPlayer, 150)};
    const int n = olduvai::systems::hand_over_walkers(side_with(140, 100), entered, 'R', 100);
    CHECK(n == 1);
    CHECK(entered[0].x == 140);
    CHECK(entered[0].visible);
    CHECK(entered[0].state == static_cast<int>(MonsterState::HeadingPlayer));
    CHECK(entered[0].direction == 1);
    CHECK(entered[0].facing_left);
    CHECK(entered[0].state_counter == 5);
    CHECK(entered[0].sprite == 77);
}

TEST_CASE("hand_over: one within 40 px of the entry edge stays hidden") {
    std::vector<Entity> right{monster(MonsterState::HeadingPlayer, 150)};
    CHECK(olduvai::systems::hand_over_walkers(side_with(59, 100), right, 'R', 100) == 0);
    CHECK(right[0].x == 150);
    CHECK(olduvai::systems::hand_over_walkers(side_with(60, 100), right, 'R', 100) == 1);
    std::vector<Entity> left{monster(MonsterState::HeadingPlayer, 150)};
    CHECK(olduvai::systems::hand_over_walkers(side_with(236, 100), left, 'L', 100) == 0);
    CHECK(olduvai::systems::hand_over_walkers(side_with(235, 100), left, 'L', 100) == 1);
}

TEST_CASE("hand_over: one off the player's height stays hidden") {
    std::vector<Entity> entered{monster(MonsterState::HeadingPlayer, 150)};
    CHECK(olduvai::systems::hand_over_walkers(side_with(140, 40), entered, 'R', 100) == 0);
    CHECK(entered[0].x == 150);
}

TEST_CASE("hand_over: an entity without a walker is untouched") {
    std::vector<Entity> entered{monster(MonsterState::HeadingPlayer, 150),
                                monster(MonsterState::Ko, 90)};
    const Entity ko_before = entered[1];
    olduvai::systems::hand_over_walkers(side_with(140, 100), entered, 'R', 100);
    CHECK(entered[1].x == ko_before.x);
    CHECK(entered[1].state == ko_before.state);
}

TEST_CASE("side_entry: a ±1 surface pan only") {
    using olduvai::presentation::side_entry;
    using olduvai::presentation::TransitionKind;
    CHECK(side_entry(3, 4, false, false, TransitionKind::kPan));
    CHECK(side_entry(4, 3, false, false, TransitionKind::kPan));
    CHECK_FALSE(side_entry(3, 5, false, false, TransitionKind::kPan));     // not adjacent
    CHECK_FALSE(side_entry(3, 103, true, false, TransitionKind::kPan));    // into a cave
    CHECK_FALSE(side_entry(103, 3, false, false, TransitionKind::kFadePair));
    CHECK_FALSE(side_entry(3, 4, false, true, TransitionKind::kPan));      // secret
    CHECK_FALSE(side_entry(3, 4, false, false, TransitionKind::kFadePair)); // a warp
}

TEST_CASE("hand_over_applies: Live before and after a side entry that is no respawn") {
    using olduvai::systems::hand_over_applies;
    CHECK(hand_over_applies(MarginMode::kLive, MarginMode::kLive, true, false));
    CHECK_FALSE(hand_over_applies(MarginMode::kLive, MarginMode::kLive, true, true));    // a death respawn
    CHECK_FALSE(hand_over_applies(MarginMode::kLive, MarginMode::kStill, true, false));  // switched to 4:3
    CHECK_FALSE(hand_over_applies(MarginMode::kLive, MarginMode::kWalk, true, false));
    CHECK_FALSE(hand_over_applies(MarginMode::kWalk, MarginMode::kLive, true, false));
    CHECK_FALSE(hand_over_applies(MarginMode::kLive, MarginMode::kLive, false, false));  // a cave or warp
}

TEST_CASE("walks_in_margin: a monster that has appeared and walks; not one waiting to appear, knocked out or spawning") {
    using olduvai::systems::walks_in_margin;
    CHECK(walks_in_margin(monster(MonsterState::HeadingPlayer, 60)));
    CHECK_FALSE(walks_in_margin(monster(MonsterState::Reset, 60)));
    CHECK_FALSE(walks_in_margin(monster(MonsterState::Ko, 60)));
    CHECK_FALSE(walks_in_margin(monster(MonsterState::Spawn, 60)));
    CHECK_FALSE(walks_in_margin(monster(MonsterState::Dead, 60)));
}

TEST_CASE("choose_resting: one knocked out, fleeing or spawning shows as stored; none walking, not yet appeared, hidden or gone") {
    Entity ko = monster(MonsterState::Ko, 90);
    ko.y = 120;
    ko.sprite = 41;   // its KO pose
    ko.facing_left = true;
    Entity hidden = monster(MonsterState::Dead, 90);
    hidden.visible = false;
    std::vector<Entity> stored{monster(MonsterState::Reset, 60),
                               monster(MonsterState::HeadingPlayer, 210),
                               ko,
                               monster(MonsterState::RunningAway, 30),
                               monster(MonsterState::Spawn, 70),
                               hidden};
    stored[0].visible = true;
    const auto r = olduvai::systems::choose_resting(stored);
    REQUIRE(r.size() == 3);
    CHECK(r[0].x == 90);        // where it was knocked out, not its post (150)
    CHECK(r[0].y == 120);
    CHECK(r[0].sprite == 41);
    CHECK(r[0].facing_left);
    CHECK(r[0].state == static_cast<int>(MonsterState::Ko));
    CHECK(r[1].x == 30);
    CHECK(r[2].x == 70);
}

TEST_CASE("choose_resting: a level 7 sleeper on a visited screen lies at its post; none on a screen not yet visited") {
    Entity asleep = monster(MonsterState::Reset, 150);   // its screen has run
    asleep.obj_type = olduvai::core::ObjType::MonsterL7A;
    olduvai::systems::lay_l7_asleep(asleep);
    Entity unvisited = monster(MonsterState::Reset, 150);   // spawned, never run
    unvisited.obj_type = olduvai::core::ObjType::MonsterL7A;
    unvisited.visible = false;
    Entity awake = monster(MonsterState::HeadingPlayer, 200);   // woken: walks
    awake.obj_type = olduvai::core::ObjType::MonsterL7A;
    const auto r = olduvai::systems::choose_resting({asleep, unvisited, awake});
    REQUIRE(r.size() == 1);
    CHECK(r[0].x == 150);
    CHECK(r[0].y == 100);
    CHECK(r[0].sprite == asleep.sprite);
    CHECK(olduvai::systems::is_l7_asleep(r[0]));
    // Still draws a sleeper at its post lying, as lay_l7_asleep leaves it.
    Entity post = unvisited;
    olduvai::systems::lay_l7_asleep(post);
    CHECK(post.visible);
    CHECK(post.sprite == asleep.sprite);
    CHECK(post.sprite != unvisited.spr_num);   // not the walking pose
}

TEST_CASE("margin resting: a knocked-out monster swaps its two KO frames every other tick; nothing moves") {
    MarginWalkers m;
    m.mode = MarginMode::kWalk;
    Entity ko = monster(MonsterState::Ko, 90);
    ko.ko_spr = 40;
    ko.sprite = 40;
    ko.ko_counter = 30;
    m.right.resting.push_back(ko);
    olduvai::systems::tick_margin_walkers(m, /*frame=*/0, 0);
    CHECK(m.right.resting[0].sprite == 41);
    olduvai::systems::tick_margin_walkers(m, /*frame=*/1, 0);
    CHECK(m.right.resting[0].sprite == 41);   // odd tick: held
    olduvai::systems::tick_margin_walkers(m, /*frame=*/2, 0);
    CHECK(m.right.resting[0].sprite == 40);
    CHECK(m.right.resting[0].x == 90);
    CHECK(m.right.resting[0].ko_counter == 30);   // the stored timer stays
    m.mode = MarginMode::kStill;
    olduvai::systems::tick_margin_walkers(m, /*frame=*/4, 0);
    CHECK(m.right.resting[0].sprite == 40);
}

TEST_CASE("margin walker: takes the L3A phase the screen's monsters see this tick (advanced first)") {
    olduvai::systems::SystemsState s;
    s.margin = one_walker(MarginMode::kWalk, 40, 200, 100);
    Entity& w = s.margin.right.walkers[0].e;
    w.spr_num = 20;
    w.alt_spr_num = 50;   // the L3A alternate, shown while the phase is <= 16
    s.l3a_phase_counter = 16;
    s.frame_counter = 0;  // even: the phase steps to 17 before monsters move
    olduvai::systems::run_tick(s, olduvai::systems::FrameInputs{}, /*paused=*/false);
    REQUIRE(s.l3a_phase_counter == 17);
    CHECK(s.margin.right.walkers[0].e.sprite >= 20);
    CHECK(s.margin.right.walkers[0].e.sprite <= 21);
}
