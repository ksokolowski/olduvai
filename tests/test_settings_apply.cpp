// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Krzysztof Sokołowski
#include "presentation/menu/settings_apply.hpp"
#include "presentation/menu/settings_seed.hpp"
#include "presentation/menu/profile_table.hpp"

#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

using namespace olduvai::presentation;

// NDEBUG-proof check macro: prints failing line + description, returns 1.
#define REQUIRE(cond) \
    do { \
        if (!(cond)) { \
            std::fprintf(stderr, "FAIL: %s  (line %d)\n", #cond, __LINE__); \
            return 1; \
        } \
    } while (0)

int main() {
    // Baseline: enhanced session at smooth/scale 2 (hd_scale 2), MT-32 audio.
    const DisplaySettings cur{/*enhanced=*/true, "smooth", 2, "mt32-builtin", "opl",
                              "strict", "original"};

    // Volumes + fullscreen are always live.
    REQUIRE(classify_change("music_volume", "50", cur) == ApplyTier::Live);
    REQUIRE(classify_change("sfx_volume", "80", cur) == ApplyTier::Live);
    REQUIRE(classify_change("fullscreen", "1", cur) == ApplyTier::Live);

    // Aspect only calls SDL_RenderSetLogicalSize — no window/audio rebuild → live.
    REQUIRE(classify_change("aspect", "stretch", cur) == ApplyTier::Live);
    REQUIRE(classify_change("aspect", "4:3", cur) == ApplyTier::Live);
    REQUIRE(classify_change("aspect", "keep", cur) == ApplyTier::Live);

    // hd_profile among same-scale non-native profiles → live.
    REQUIRE(classify_change("hd_profile", "xbrf", cur) == ApplyTier::Live);
    REQUIRE(classify_change("hd_profile", "omniscale", cur) == ApplyTier::Live);

    // hd_profile crossing to native (hd_scale 2 -> 1) → reinit (window resize).
    REQUIRE(classify_change("hd_profile", "native", cur) == ApplyTier::Reinit);

    // render_scale change while enhanced (hd_scale 2 -> 4) → reinit.
    REQUIRE(classify_change("render_scale", "4", cur) == ApplyTier::Reinit);

    // De-dither changes every upscaled picture → reinit (no kept one stays).
    REQUIRE(classify_change("dedither", "loose", cur) == ApplyTier::Reinit);
    REQUIRE(classify_change("dedither", "strict", cur) == ApplyTier::PersistOnly);
    // So does the colour look.
    REQUIRE(classify_change("colour", "vivid", cur) == ApplyTier::Reinit);
    REQUIRE(classify_change("colour", "original", cur) == ApplyTier::PersistOnly);
    // Margin enemies: written through, read at the next screen bind.
    REQUIRE(classify_change("margin_enemies", "live", cur) == ApplyTier::Live);

    // Audio device / backend change → reinit (audio rebuild).
    REQUIRE(classify_change("music_device", "gm-builtin", cur) == ApplyTier::Reinit);
    REQUIRE(classify_change("sfx_backend", "sb-dac", cur) == ApplyTier::Reinit);

    // No-op: same value → PersistOnly (nothing to rebuild).
    REQUIRE(classify_change("music_device", "mt32-builtin", cur) == ApplyTier::PersistOnly);
    REQUIRE(classify_change("render_scale", "2", cur) == ApplyTier::PersistOnly);

    // Non-enhanced session: hd_scale is always 1, so render_scale / hd_profile
    // never alter the live window → PersistOnly.
    const DisplaySettings dos{/*enhanced=*/false, "native", 2, "opl", "opl", "strict", "original"};
    REQUIRE(classify_change("render_scale", "4", dos) == ApplyTier::PersistOnly);
    REQUIRE(classify_change("hd_profile", "smooth", dos) == ApplyTier::PersistOnly);
    REQUIRE(classify_change("dedither", "off", dos) == ApplyTier::PersistOnly);
    REQUIRE(classify_change("colour", "vivid", dos) == ApplyTier::PersistOnly);

    // hd_scale_for spot checks.
    REQUIRE(hd_scale_for(true, "smooth", 2) == 2);
    REQUIRE(hd_scale_for(true, "smooth", 4) == 4);
    // Scale 3 is reachable, not silently rounded to 2.  On a 1280x720 panel it
    // is the closest fit (1068x600, a 1.2x stretch) where 2 is a soft 1.8x
    // stretch and 4 renders 1424x800 only to shrink it.
    REQUIRE(hd_scale_for(true, "smooth", 3) == 3);
    // Out of range still clamps rather than propagating nonsense.
    REQUIRE(hd_scale_for(true, "smooth", 1) == 2);
    REQUIRE(hd_scale_for(true, "smooth", 9) == 4);
    // Past 4 only the scalers that take the factor: xBRF and OmniScale to 6
    // (a desktop 4K screen), the 2x-based ones stay at 4.
    REQUIRE(hd_scale_for(true, "xbrf", 6) == 6);
    REQUIRE(hd_scale_for(true, "omniscale", 5) == 5);
    REQUIRE(hd_scale_for(true, "omniscale", 9) == 6);
    REQUIRE(hd_scale_for(true, "mmpx", 6) == 4);
    REQUIRE(hd_scale_for(true, "native", 4) == 1);
    REQUIRE(hd_scale_for(false, "smooth", 4) == 1);

    std::puts("settings_apply: OK");

    // ── apply_preset: fan-out order + values ──
    struct Rec : MenuBindings {
        std::vector<std::pair<std::string, std::string>> calls;
        // apply_preset READS the current aspect (it must not clobber a
        // deliberate 4:3/stretch), so get() has to answer honestly — a stub
        // returning {} would make that case pass without testing anything.
        std::map<std::string, std::string> mem;
        std::string get(const std::string& k) override {
            auto it = mem.find(k);
            return it == mem.end() ? std::string{} : it->second;
        }
        void set(const std::string& k, const std::string& v) override {
            calls.emplace_back(k, v);
            mem[k] = v;
        }
    } rec;
    auto has = [&rec](const char* k, const char* v) {
        for (const auto& [kk, vv] : rec.calls)
            if (kk == k && vv == v) return true;
        return false;
    };
    apply_preset(rec, "hd");
    // "enhanced" MUST be first: sessions drain in stage order and the hd-key
    // rebuild reads the master flag.
    REQUIRE(!rec.calls.empty());
    REQUIRE(rec.calls.front().first == "enhanced");
    REQUIRE(rec.calls.front().second == "true");
    REQUIRE(has("hd_profile", "omniscale"));
    REQUIRE(has("render_scale", "4"));
    REQUIRE(has("aspect", "widescreen"));

    // Style sets the MODE.  A deliberate aspect chosen in Video is a display
    // setting and must survive a Style change — this is what the separate
    // hd-43 preset used to express, now expressed by not clobbering it.
    rec.calls.clear();
    rec.mem["aspect"] = "4:3";
    apply_preset(rec, "hd");
    REQUIRE(!has("aspect", "widescreen"));
    // ...but coming from classic ("keep") it still lands on widescreen.
    rec.calls.clear();
    rec.mem["aspect"] = "keep";
    apply_preset(rec, "hd");
    REQUIRE(has("aspect", "widescreen"));

    rec.calls.clear();
    apply_preset(rec, "dos");
    REQUIRE(rec.calls.front().first == "enhanced");
    REQUIRE(rec.calls.front().second == "false");
    REQUIRE(has("aspect", "keep"));
    // dos deliberately leaves hd_profile/render_scale untouched: the master
    // flag alone forces compose scale 1 (hd_scale_for); not staging them
    // avoids spurious Reinit noise in the confirm dialog.
    REQUIRE(!has("hd_profile", "omniscale"));

    // Every value the hd preset stages is the table's, and an unknown family
    // resolves in desktop rather than failing.
    {
        rec.calls.clear();
        rec.mem.clear();
        apply_preset(rec, "hd");
        const ProfileDef* hd = find_profile("hd");
        REQUIRE(hd != nullptr);
        for (std::size_t i = 0; i < hd->pin_count; ++i)
            REQUIRE(has(hd->pins[i].key, hd->pins[i].value));
        rec.calls.clear();
        rec.mem.clear();
        rec.mem["profile_family"] = "no-such-family";
        apply_preset(rec, "hd");
        REQUIRE(has("hd_profile", "omniscale"));
        // Classic stages exactly the master flag and aspect, nothing else.
        rec.calls.clear();
        apply_preset(rec, "dos");
        REQUIRE(rec.calls.size() == 2);
        REQUIRE(rec.calls.front().first == "enhanced");
        REQUIRE(has("aspect", "keep"));
    }

    // Handheld family: Enhanced stages hd-handheld's pins, smooth keys
    // included — never the desktop's omniscale x4.
    {
        rec.calls.clear();
        rec.mem.clear();
        rec.mem["profile_family"] = "handheld";
        apply_preset(rec, "hd");
        REQUIRE(has("hd_profile", "xbrf"));
        REQUIRE(has("render_scale", "3"));
        REQUIRE(has("smooth_subframes", "2"));
        REQUIRE(has("smooth_vsync", "off"));
        REQUIRE(!has("hd_profile", "omniscale"));
        // Classic in the handheld family is still just master flag + aspect.
        rec.calls.clear();
        apply_preset(rec, "dos");
        REQUIRE(rec.calls.size() == 2);
    }
    // The smooth keys are live: the persist hook folds them into the pacing
    // config, and the enhanced flip they ride with rebuilds the frame loop.
    REQUIRE(classify_change("smooth_subframes", "2", cur) == ApplyTier::Live);
    REQUIRE(classify_change("smooth_vsync", "off", cur) == ApplyTier::Live);

    // ── classify: enhanced master crossing = Reinit ──
    const DisplaySettings classic2{false, "omniscale", 4, "auto", "auto"};
    REQUIRE(classify_change("enhanced", "true", classic2) == ApplyTier::Reinit);
    REQUIRE(classify_change("enhanced", "false", classic2) ==
            ApplyTier::PersistOnly);
    const DisplaySettings hd2{true, "omniscale", 4, "auto", "auto"};
    REQUIRE(classify_change("enhanced", "false", hd2) == ApplyTier::Reinit);

    // ── classify_change_in_set: the Style preset's keys cross the
    // classic<->HD boundary TOGETHER even when no single key does (the
    // fresh-classic first-run scenario: enhanced=false + native profile).
    const DisplaySettings fresh{false, "native", 2, "auto", "auto", "strict", "original"};
    const std::vector<std::pair<std::string, std::string>> hd_set = {
        {"enhanced", "true"}, {"hd_profile", "omniscale"},
        {"render_scale", "4"}};
    // Per-key against the same baseline: every display key is PersistOnly…
    REQUIRE(classify_change("enhanced", "true", fresh) ==
            ApplyTier::PersistOnly);
    REQUIRE(classify_change("hd_profile", "omniscale", fresh) ==
            ApplyTier::PersistOnly);
    // …but as a SET each classifies Reinit.
    REQUIRE(classify_change_in_set("enhanced", "true", fresh, hd_set) ==
            ApplyTier::Reinit);
    REQUIRE(classify_change_in_set("hd_profile", "omniscale", fresh, hd_set) ==
            ApplyTier::Reinit);
    REQUIRE(classify_change_in_set("render_scale", "4", fresh, hd_set) ==
            ApplyTier::Reinit);
    // Non-display keys keep their per-key classification inside a set.
    REQUIRE(classify_change_in_set("aspect", "widescreen", fresh, hd_set) ==
            ApplyTier::Live);
    // A set that does NOT cross the boundary falls back to per-key tiers
    // (same-scale profile swap stays Live).
    const std::vector<std::pair<std::string, std::string>> swap_set = {
        {"hd_profile", "xbrf"}};
    REQUIRE(classify_change_in_set("hd_profile", "xbrf", hd2, swap_set) ==
            ApplyTier::Live);
    // Empty set degenerates to classify_change exactly.
    REQUIRE(classify_change_in_set("enhanced", "true", classic2, {}) ==
            ApplyTier::Reinit);

    // seed_settings_mem: the shared Options-baseline seeding (CC3 phase 4,
    // slice 2).  A minimal bind carrying every field the template writes.
    //
    // This comment used to say "the mem/cur field shape is enough — the
    // template only touches those two members", and that stopped being true
    // on 2026-09-07 when the widescreen Aspect gate added a field (now
    // aspect_shape).
    // seed_settings_mem is a TEMPLATE with a duck-typed contract, so the
    // requirement is invisible until something instantiates it with a type
    // that does not satisfy it — which is this fake, and which is why the
    // list below is worth keeping literal rather than "and so on".
    {
        struct FakeBind {
            std::map<std::string, std::string> mem;
            DisplaySettings cur;
            std::string aspect_shape;
        };

        // Empty-string runtime values read as their display defaults.
        FakeBind b;
        SettingsSeed s;   // all defaults: classic, hd_profile "", aspect ""
        seed_settings_mem(b, s);
        REQUIRE(b.cur.enhanced == false);
        REQUIRE(b.cur.hd_profile == "native");
        REQUIRE(b.mem["hd_profile"] == "native");
        REQUIRE(b.mem["aspect"] == "keep");
        REQUIRE(b.mem["enhanced"] == "false");
        REQUIRE(b.mem["preset"] == "dos");
        REQUIRE(b.mem["fullscreen"] == "0");
        REQUIRE(b.mem["music_volume"] == "100");
        REQUIRE(b.mem["sfx_volume"] == "100");
        REQUIRE(b.mem["profile_family"].empty());   // unset -> resolves desktop
        FakeBind bh;
        SettingsSeed sh;
        sh.profile_family = "handheld";
        seed_settings_mem(bh, sh);
        REQUIRE(bh.mem["profile_family"] == "handheld");

        // Enhanced widescreen session: preset derives to "hd", flags map 1:1.
        FakeBind b2;
        SettingsSeed s2;
        s2.enhanced = true;
        s2.hd_profile = "smooth";
        s2.render_scale = 2;
        s2.music_device = "mt32-builtin";
        s2.sfx_backend = "opl";
        s2.aspect = "widescreen";
        s2.fullscreen = true;
        s2.flags.smooth_motion = true;
        seed_settings_mem(b2, s2);
        REQUIRE(b2.cur.enhanced == true);
        REQUIRE(b2.cur.hd_profile == "smooth");
        REQUIRE(b2.cur.render_scale == 2);
        REQUIRE(b2.cur.music_device == "mt32-builtin");
        REQUIRE(b2.cur.sfx_backend == "opl");
        REQUIRE(b2.mem["render_scale"] == "2");
        REQUIRE(b2.mem["aspect"] == "widescreen");
        REQUIRE(b2.mem["preset"] == "hd");
        REQUIRE(b2.mem["fullscreen"] == "1");

        // Enhanced at 4:3 is still the "hd" row: aspect is a Video setting,
        // not a mode, so it no longer changes which Style row is selected.
        FakeBind b3;
        SettingsSeed s3;
        s3.enhanced = true;
        s3.aspect = "4:3";
        seed_settings_mem(b3, s3);
        REQUIRE(b3.mem["preset"] == "hd");
    }

    // set_display_key: the one key -> DisplaySettings field mapping.
    {
        DisplaySettings d;
        REQUIRE(set_display_key(d, "enhanced", "true") && d.enhanced);
        REQUIRE(set_display_key(d, "enhanced", "0") && !d.enhanced);
        REQUIRE(set_display_key(d, "render_scale", "3") && d.render_scale == 3);
        REQUIRE(set_display_key(d, "render_scale", "x") && d.render_scale == 3);
        REQUIRE(set_display_key(d, "hd_profile", "mmpx") &&
                d.hd_profile == "mmpx");
        REQUIRE(set_display_key(d, "music_device", "opl") &&
                d.music_device == "opl");
        REQUIRE(set_display_key(d, "sfx_backend", "sb-dac") &&
                d.sfx_backend == "sb-dac");
        REQUIRE(!set_display_key(d, "aspect", "4:3"));
        REQUIRE(!set_display_key(d, "music_volume", "5"));
    }

    return 0;
}
