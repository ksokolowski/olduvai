// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Krzysztof Sokołowski
// Pause-menu action semantics.  Exit actions (warp/restart/quit/load) must
// LEAVE pause_open set: the run loop's pause block is the only consumer of
// their outcome flags, so an action that also closes the pause overlay
// strands its flag until the menu is next opened (the "Warp! does nothing
// until the next ESC" bug).  In-place actions (refill) close the overlay
// themselves because they carry no outcome flag.

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "doctest/doctest.h"

#include "presentation/menu/pause_flow.hpp"
#include "presentation/input/replay.hpp"
#include "presentation/level/save_state.hpp"

using namespace olduvai::presentation;

namespace {

struct Rig {
    InputReplay replay;          // default: inactive
    PauseBindings bind;
    GameOptions opts;
    std::optional<SaveState> out_load;
    bool pause_open = true;
    bool abort_to_title = false;
    bool want_quit_program = false;
    bool want_restart = false;
    bool want_load = false;
    bool god_active = false;
    int want_warp = 0;
    ConfirmDialog confirm;
    PauseActionsDeps deps;
    MenuActionTable actions;

    Rig() {
        deps = {/*g=*/nullptr,     &replay,       &bind,       &opts,
                &out_load,         &pause_open,   &abort_to_title,
                &want_quit_program, &want_restart, &want_load,
                &god_active,       &want_warp,    /*display_level=*/1,
                &confirm};
        actions = make_pause_actions(&deps);
    }
};

}  // namespace

TEST_CASE("cheat_warp raises the flag and leaves pause_open for the consumer") {
    Rig r;
    r.bind.mem["cheat.start_level"] = "3";
    r.actions.at("cheat_warp")();
    CHECK(r.want_warp == 3);
    CHECK(r.pause_open);   // the pause block consumes want_warp; closing the
                           // overlay here would strand the flag (the bug)
}

TEST_CASE("cheat_warp ignores an out-of-range level") {
    Rig r;
    r.bind.mem["cheat.start_level"] = "9";
    r.actions.at("cheat_warp")();
    CHECK(r.want_warp == 0);
    CHECK(r.pause_open);
}

TEST_CASE("restart_level uses the same leave-open pattern") {
    Rig r;
    r.actions.at("restart_level")();
    CHECK(r.want_restart);
    CHECK(r.pause_open);
}

TEST_CASE("the quit actions ask first; only Yes raises the flag") {
    for (const char* id : {"quit_title", "quit_desktop"}) {
        Rig r;
        bool& flag = std::string(id) == "quit_title" ? r.abort_to_title
                                                     : r.want_quit_program;
        r.actions.at(id)();
        CHECK(r.confirm.is_open());
        CHECK(r.confirm.is_question());
        CHECK(!flag);                  // nothing happens until answered
        CHECK(!r.confirm.answer_yes());   // opens on No
        CHECK(!flag);
        r.actions.at(id)();
        r.confirm.move(1);             // → Yes
        CHECK(r.confirm.answer_yes());
        CHECK(flag);
    }
}

// ─── enhance.* staging (Style-preset Discard bug) ────────────────────────────
// The Style preset's enhance.* flags must ride the SAME staging session as
// every other editable key: nothing hits play.json before Apply, Discard
// reverts cleanly, and Apply both persists the granular list (without
// clobbering a staged master flag) and adopts the flags into the live
// GameOptions so they take effect in-session.

namespace {

struct PersistRecorder {
    std::vector<std::pair<std::string, std::string>> writes;
    PersistFn fn;
    PersistRecorder() {
        fn = [this](const std::string& k, const std::string& v) {
            writes.emplace_back(k, v);
        };
    }
    int count(const std::string& k) const {
        int n = 0;
        for (const auto& w : writes) n += w.first == k;
        return n;
    }
    bool has(const std::string& k, const std::string& v) const {
        for (const auto& w : writes)
            if (w.first == k && w.second == v) return true;
        return false;
    }
    // Index of the first write of `k` (=`v` if given), or -1.
    int index_of(const std::string& k, const char* v = nullptr) const {
        for (std::size_t i = 0; i < writes.size(); ++i)
            if (writes[i].first == k && (!v || writes[i].second == v))
                return static_cast<int>(i);
        return -1;
    }
};

// Classic-session baseline, seeded the way configure_pause_bind does.
void seed_classic(PauseBindings& bind) {
    bind.mem["enhanced"] = "false";
    bind.mem["hd_profile"] = "native";
    bind.mem["render_scale"] = "2";
    bind.mem["aspect"] = "keep";
    bind.cur = {false, "native", 2, "auto", "auto"};
}

// Full-HD baseline (the "hd" preset shape).
void seed_hd(PauseBindings& bind) {
    bind.mem["enhanced"] = "true";
    bind.mem["hd_profile"] = "omniscale";
    bind.mem["render_scale"] = "4";
    bind.mem["aspect"] = "widescreen";
    bind.cur = {true, "omniscale", 4, "auto", "auto"};
}

// Flow rig: PauseBindings + make_pause_flow over a minimal two-screen model
// ("options" subtree root + a "pause" screen outside it).
struct FlowRig {
    MenuModel model;
    PauseBindings bind;
    GameOptions opts;
    PersistRecorder rec;
    SettingsSession session;
    ConfirmDialog confirm;
    DisplaySettings reinit_req;
    bool want_reinit = false;
    PauseFlowDeps deps;
    std::optional<SettingsFlow> flow;

    FlowRig() {
        model.screens["options"];
        model.screens["pause"];
        bind.persist = &rec.fn;
        bind.session = &session;
        deps = {/*menu=*/nullptr, &opts, &bind, &reinit_req, &want_reinit};
        flow.emplace(make_pause_flow(model, session, confirm, &deps));
    }
    // Stage `edit` inside the Options subtree, then leave it → confirm opens.
    template <typename Edit>
    void stage_and_exit(Edit edit) {
        flow->track_screen("options");
        edit();
        flow->track_screen("pause");
    }
};

}  // namespace

TEST_CASE("enhance toggle stages instead of persisting immediately") {
    PauseBindings bind;
    SettingsSession session;
    PersistRecorder rec;
    bind.persist = &rec.fn;
    bind.session = &session;
    bind.mem["enhance.hd_text"] = "0";

    bind.set("enhance.hd_text", "1");

    CHECK(rec.writes.empty());   // nothing reaches play.json before Apply
    REQUIRE(session.changes().size() == 1);
    CHECK(session.changes()[0].key == "enhance.hd_text");
    CHECK(session.changes()[0].old_value == "0");
    CHECK(session.changes()[0].new_value == "1");
    CHECK(bind.get("enhance.hd_text") == "1");   // menu row shows the edit
}

TEST_CASE("Style preset fan-out stages everything, writes nothing") {
    PauseBindings bind;
    SettingsSession session;
    PersistRecorder rec;
    bind.persist = &rec.fn;
    bind.session = &session;
    seed_classic(bind);

    bind.set("preset", "hd");

    CHECK(rec.writes.empty());
    // enhanced first (sessions drain in stage order), then hd_profile /
    // render_scale / aspect.  The seven per-feature rows are gone: --enhanced
    // is all-or-nothing, so a preset stages the master and the display keys.
    REQUIRE(session.changes().size() == 4);
    CHECK(session.changes().front().key == "enhanced");
    CHECK(session.changes().front().new_value == "true");
}

TEST_CASE("re-clicking the current style nets out to an empty session") {
    PauseBindings bind;
    SettingsSession session;
    PersistRecorder rec;
    bind.persist = &rec.fn;
    bind.session = &session;
    seed_hd(bind);

    bind.set("preset", "hd");

    CHECK(rec.writes.empty());
    CHECK(session.empty());   // no-op preset click → no confirm dialog
}

TEST_CASE("configure_pause_bind seeds the enhanced master baseline") {
    PauseBindings bind;
    SettingsSession session;
    GameOptions opts;
    opts.enhanced = true;
    ScaledWindow sw;   // null win/ren: SDL_GetWindowFlags(nullptr) is safe
    bool god = false;
    PauseBindWireDeps d{&god, /*audio=*/nullptr, &sw,  &opts, &session,
                        /*display_level=*/1};
    configure_pause_bind(bind, d);
    CHECK(bind.mem["enhanced"] == "true");
}

TEST_CASE("configure_pause_bind: a live Aspect edit writes the setting only") {
    PauseBindings bind;
    SettingsSession session;
    GameOptions opts;
    opts.aspect = "keep";
    ScaledWindow sw;
    bool god = false;
    configure_pause_bind(bind, {&god, /*audio=*/nullptr, &sw, &opts, &session,
                                /*display_level=*/1});
    REQUIRE(bind.apply_aspect);
    bind.apply_aspect("4:3");
    CHECK(opts.aspect == "4:3");   // the presentation follows it per present
}

TEST_CASE("pause Apply persists the granular list once without master clobber") {
    FlowRig r;
    seed_classic(r.bind);

    r.stage_and_exit([&] { r.bind.set("preset", "hd"); });
    REQUIRE(r.flow->confirm_open());
    r.flow->handle_key(SettingsFlow::Key::kAccept);   // Apply is pre-selected

    // The master flag persists.  There is no granular list any more —
    // --enhanced is all-or-nothing, so nothing writes an "enhance" key.
    CHECK(r.rec.has("enhanced", "true"));
    CHECK(!r.rec.has("enhanced", "false"));
    CHECK(r.rec.count("enhance") == 0);
    // In-session adoption: smooth-motion follows the umbrella.
    CHECK(r.opts.enhance.smooth_motion);
    // Classic→HD crosses the scale boundary → reinit rides the master flag.
    CHECK(r.want_reinit);
    CHECK(r.reinit_req.enhanced);
}

TEST_CASE("pause Discard reverts the preset fan-out and writes nothing") {
    FlowRig r;
    seed_classic(r.bind);

    r.stage_and_exit([&] { r.bind.set("preset", "hd"); });
    REQUIRE(r.flow->confirm_open());
    r.flow->handle_key(SettingsFlow::Key::kNext);     // move to Discard
    r.flow->handle_key(SettingsFlow::Key::kAccept);

    CHECK(r.rec.writes.empty());   // play.json untouched — THE Discard bug
    CHECK(r.session.empty());
    CHECK(r.bind.get("enhanced") == "false");
    CHECK(r.bind.get("hd_profile") == "native");
    CHECK(!r.opts.enhance.smooth_motion);
    CHECK(!r.want_reinit);
}

// ── cheat.god scope (the level-boundary bug) ────────────────────────────────
// `bind.god` points at run_platform_level's PER-LEVEL `god_active` local, so a
// toggle used to die at the next level boundary: the next level re-derives
// god_active from GameOptions::god and silently reverted to whatever --god
// said.  The setter must write the SESSION flag too, so the cheat is both live
// and sticky (and so the boss arenas, whose lives seed reads GameOptions::god,
// see it as well).
TEST_CASE("cheat.god toggle writes BOTH the live local and the session flag") {
    Rig r;
    r.bind.god = &r.god_active;
    r.bind.god_session = &r.opts.god;
    REQUIRE_FALSE(r.god_active);
    REQUIRE_FALSE(r.opts.god);

    r.bind.set("cheat.god", "1");
    CHECK(r.god_active);    // live: this level's loop reacts immediately
    CHECK(r.opts.god);      // sticky: the next level re-derives from this

    r.bind.set("cheat.god", "0");
    CHECK_FALSE(r.god_active);
    CHECK_FALSE(r.opts.god);   // turning it OFF must stick too
}

TEST_CASE("cheat.god reads back the live flag") {
    Rig r;
    r.bind.god = &r.god_active;
    r.bind.god_session = &r.opts.god;
    CHECK(r.bind.get("cheat.god") == "0");
    r.god_active = true;
    CHECK(r.bind.get("cheat.god") == "1");
}

// ── the shared live preview (StagingBindings) ───────────────────────────────
TEST_CASE("same-scale hd_profile and aspect preview live; Discard restores") {
    PauseBindings bind;
    SettingsSession session;
    bind.session = &session;
    seed_hd(bind);
    std::string live_profile = "omniscale";
    std::string aspect = "widescreen";
    bind.live_hd_profile = &live_profile;
    bind.apply_aspect = [&aspect](const std::string& v) { aspect = v; };

    bind.set("hd_profile", "mmpx");   // scale 4 either way: Live
    bind.set("aspect", "4:3");
    CHECK(live_profile == "mmpx");
    CHECK(aspect == "4:3");

    for (const auto& ch : session.changes()) bind.revert(ch);
    CHECK(live_profile == "omniscale");
    CHECK(aspect == "widescreen");
    CHECK(bind.get("hd_profile") == "omniscale");
}

TEST_CASE("a scale-changing hd_profile stages without a live swap") {
    PauseBindings bind;
    SettingsSession session;
    bind.session = &session;
    seed_classic(bind);
    std::string live_profile = "native";
    bind.live_hd_profile = &live_profile;

    bind.set("hd_profile", "omniscale");   // x1 -> x2: Reinit
    CHECK(live_profile == "native");
    CHECK(session.changes().size() == 1);
}

TEST_CASE("no live targets (boss): preview and revert only touch mem") {
    PauseBindings bind;
    SettingsSession session;
    bind.session = &session;
    seed_hd(bind);

    bind.set("hd_profile", "mmpx");
    bind.set("aspect", "4:3");
    for (const auto& ch : session.changes()) bind.revert(ch);
    CHECK(bind.get("hd_profile") == "omniscale");
    CHECK(bind.get("aspect") == "widescreen");
}

TEST_CASE("the Widescreen row is a view of aspect that returns to the shape") {
    PauseBindings bind;
    SettingsSession session;
    bind.session = &session;
    seed_hd(bind);
    bind.mem["aspect"] = "4:3";
    bind.aspect_shape = "4:3";
    MenuItem aspect_row;
    aspect_row.key = "aspect";
    aspect_row.values = {"keep", "4:3", "stretch", "widescreen"};
    MenuItem wide_row;
    wide_row.key = "widescreen";
    wide_row.values = {"off", "on", "enhanced_only"};

    // Aspect never offers widescreen; the Widescreen row does, with HD on.
    CHECK(bind.allowed_values(aspect_row) ==
          std::vector<std::string>{"keep", "4:3", "stretch"});
    CHECK(bind.get("widescreen") == "off");
    CHECK(bind.allowed_values(wide_row) == std::vector<std::string>{"off", "on"});

    bind.set("widescreen", "on");
    CHECK(bind.get("aspect") == "widescreen");
    CHECK(bind.get("widescreen") == "on");
    bind.set("widescreen", "off");
    CHECK(bind.get("aspect") == "4:3");   // the shape it left

    // A shape picked on the Aspect row turns Widescreen off and is the one
    // it returns to next time.
    bind.set("widescreen", "on");
    bind.set("aspect", "stretch");
    CHECK(bind.get("widescreen") == "off");
    bind.set("widescreen", "on");
    bind.set("widescreen", "off");
    CHECK(bind.get("aspect") == "stretch");
    // Every change staged as aspect, never as widescreen.
    for (const auto& ch : session.changes()) CHECK(ch.key == "aspect");

    // Classic: nothing to turn on, unless it is held.
    seed_classic(bind);
    CHECK(bind.get("widescreen") == "enhanced_only");   // a label, not a pick
    CHECK(bind.allowed_values(wide_row).empty());
    bind.mem["aspect"] = "widescreen";
    CHECK(bind.get("widescreen") == "on");
    CHECK(bind.allowed_values(wide_row) == std::vector<std::string>{"off", "on"});
}

TEST_CASE("rebind: the adopted pipeline and baseline, live values kept") {
    PauseBindings bind;
    SettingsSession session;
    bind.session = &session;
    seed_hd(bind);
    bind.mem["music_volume"] = "95";   // previewed live, never re-seeded
    DisplaySettings applied = bind.cur;
    applied.render_scale = bind.cur.render_scale == 2 ? 4 : 2;
    applied.enhanced = true;
    applied.hd_profile.clear();
    auto* const win = reinterpret_cast<SDL_Window*>(0x1);   // never used
    bind.rebind(/*a=*/nullptr, win, applied);
    CHECK(bind.win == win);
    CHECK(bind.enhanced);
    CHECK(bind.cur.render_scale == applied.render_scale);
    CHECK(bind.cur.hd_profile == "native");
    CHECK(bind.mem["music_volume"] == "95");
    // The applied scale is the baseline: choosing it again changes nothing.
    CHECK(classify_change("render_scale",
                          std::to_string(applied.render_scale), bind.cur) ==
          ApplyTier::PersistOnly);
}
