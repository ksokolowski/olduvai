// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Krzysztof Sokołowski
// Baseline seeding of an Options bindings instance (`cur` + the mem map)
// from the runtime values, shared by the three Options menus.  SDL-free: the
// caller reads the fullscreen flag.

#pragma once

#include <string>

#include "presentation/enhance_flags.hpp"
#include "presentation/play_config.hpp"     // play_defaults
#include "presentation/menu/settings_apply.hpp"  // DisplaySettings

namespace olduvai::presentation {

// Snapshot of the runtime values the Options screens open onto.
struct SettingsSeed {
    bool enhanced = false;
    std::string hd_profile;       // "" reads as "native"
    int render_scale = 0;
    std::string music_device;
    std::string sfx_backend;
    std::string aspect;           // "" reads as the default
    bool fullscreen = false;      // caller reads the SDL window flag
    EnhanceFlags flags;
    std::string profile_family;   // "" resolves as desktop (apply_preset)
    std::string output_filter;    // "" reads as the default
    std::string dedither;         // "" reads as the default
    std::string colour;           // "" reads as the default
    std::string margin_enemies;   // "" reads as the default
};

// A seed value, or the engine default when it was never set.
inline const std::string& or_default(const std::string& v, const std::string& d) {
    return v.empty() ? d : v;
}

// The seed of the runtime options (a template, as display_settings_of).
template <class Opts>
SettingsSeed settings_seed_of(const Opts& o, const EnhanceFlags& flags,
                              bool fullscreen) {
    return {o.enhanced,     o.hd_profile, o.render_scale, o.music_device,
            o.sfx_backend,  o.aspect,     fullscreen,     flags,
            o.profile_family, o.output_filter, o.dedither, o.colour,
            o.margin_enemies};
}

template <class Bind>
void seed_settings_mem(Bind& b, const SettingsSeed& s) {
    const PlayConfig& d = play_defaults();
    b.cur = {s.enhanced,
             s.hd_profile.empty() ? "native" : s.hd_profile,
             s.render_scale, s.music_device, s.sfx_backend,
             or_default(s.dedither, d.dedither), or_default(s.colour, d.colour)};
    b.mem["music_device"] = s.music_device;
    b.mem["sfx_backend"] = s.sfx_backend;
    // Read by apply_preset: the Style preset resolves in this family.
    b.mem["profile_family"] = s.profile_family;
    b.mem["hd_profile"] = s.hd_profile.empty() ? "native" : s.hd_profile;
    b.mem["render_scale"] = std::to_string(s.render_scale);
    b.mem["aspect"] = or_default(s.aspect, d.aspect);
    b.mem["output_filter"] = or_default(s.output_filter, d.output_filter);
    b.mem["dedither"] = or_default(s.dedither, d.dedither);
    b.mem["colour"] = or_default(s.colour, d.colour);
    b.mem["margin_enemies"] = or_default(s.margin_enemies, d.margin_enemies);
    // The shape Widescreen returns to when turned off.
    if (b.mem["aspect"] != "widescreen") b.aspect_shape = b.mem["aspect"];
    // Master-flag baseline: lets a preset click that matches the current
    // style net out of the staging diff (and marks the master as genuinely
    // staged when it does change).
    b.mem["enhanced"] = s.enhanced ? "true" : "false";
    // Preset row display seed — derived, not stored: exact HD shapes label
    // as such, anything else shows Classic.
    b.mem["preset"] =
        !s.enhanced ? "dos" : "hd";
    b.mem["fullscreen"] = s.fullscreen ? "1" : "0";
    b.mem["music_volume"] = "100";
    b.mem["sfx_volume"] = "100";
}

}  // namespace olduvai::presentation
