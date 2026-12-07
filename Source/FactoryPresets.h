// Nocturnal Rig - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <utility>
#include <vector>

// Built-in presets. Each lists only what differs from the defaults (knobs 0..10 like the
// hardware, dB for trims, choices/toggles as numbers). out_level trims make the presets about
// equally loud (checked in Tests/dsp_test.cpp). Clock positions -> 0..10: 7 o'clock = 0,
// noon = 5, 5 o'clock = 10.
//   amp_channel: 0 RHYTHM 1 LEAD
//   cab_type: 0 4X12, 1 MESA 4X12, 2 HIGH GAIN, 3 2X12, 4 BRIT, 5 MODELLED 4X12, 6 USER IR, 7 OFF
//
// Where the settings come from (all public posts; real rigs, guitars and rooms vary):
//  - DAHLIA RHYTHM: 5150/6505 settings posted for "metal in the style of ... the black dahlia
//    murder" (Harmony Central 5150/6505 settings thread): Lead Pre 5.5, Post 4.5, Low 8, Mid 5,
//    High 5.5, Res 8, Pres 8; with the usual ODMiasma Drive boost (drive 0, tone noon, level full)
//    that the band's guitarists are documented using, a gate, and Mesa 4x12 cabs as in
//    photos of their rigs.
//  - DAHLIA NOCTURNAL: song-tone guides for the 2007 "Nocturnal" era (OD808 -> ISP Decimator
//    -> 5150/6505): Gain 9, Bass 6, Mid 4.5, Treble 7, Presence 6.5, Volume 7.5.
//  - CLASSIC BOOSTED: a published OD808 + 6505+ capture: OD808 drive 0, tone 10, level 10;
//    Pre 6, Bass 6, Mid 3, High 5, Post 3, Res 6, Pres 8.
//  - DOWNTUNED TIGHT: Gearspace 6505 thread: Low max, Mid ~4, High 3.5, Post 3, Res max,
//    Pres 4, TS drive off, tone 11 o'clock, level max.
//  - BRUTAL DEATH: Peavey forum 6505+ advice: Pre 5-8, Low 6-7, Mid 3, High 5-6, Post 2-3,
//    Res 6, Pres 3-5.
//  - DRIVE PUSHED: Ultimate Metal OD808 thread: Pre 6, Bass 7, Mid 6.5, Treble 4, Post 2.5,
//    Res 6.5, Pres 5, 808 drive 10 o'clock, tone 8-9 o'clock, level 10 o'clock.
namespace FactoryPresets
{
    struct Value
    {
        const char* id;
        float value;
        Value (const char* i, double v) : id (i), value (static_cast<float> (v)) {}
    };
    struct Preset { const char* name; std::vector<Value> values; };

    inline const std::vector<Preset>& all()
    {
        static const std::vector<Preset> presets {
            { "INIT", {} },

            { "DAHLIA RHYTHM", {
                { "od_on", 1 }, { "od_drive", 0.0 }, { "od_tone", 5.0 }, { "od_level", 10.0 },
                { "amp_channel", 1 }, { "ld_pre", 5.5 }, { "ld_post", 4.5 },
                { "eq_low", 8.0 }, { "eq_mid", 5.0 }, { "eq_high", 5.5 }, { "pa_res", 8.0 }, { "pa_pres", 8.0 },
                { "gate_on", 1 }, { "gate_thresh", -60.0 }, { "cab_type", 1 }, { "out_level", -1.0 } } },

            { "DAHLIA NOCTURNAL", {
                { "od_on", 1 }, { "od_drive", 0.0 }, { "od_tone", 5.0 }, { "od_level", 10.0 },
                { "amp_channel", 1 }, { "ld_pre", 9.0 }, { "ld_post", 7.5 },
                { "eq_low", 6.0 }, { "eq_mid", 4.5 }, { "eq_high", 7.0 }, { "pa_res", 5.0 }, { "pa_pres", 6.5 },
                { "gate_on", 1 }, { "gate_thresh", -56.0 }, { "cab_type", 1 }, { "out_level", -6.5 } } },

            { "CLASSIC BOOSTED", {
                { "od_drive", 0.0 }, { "od_tone", 10.0 }, { "od_level", 10.0 },
                { "ld_pre", 6.0 }, { "ld_post", 3.0 }, { "eq_low", 6.0 }, { "eq_mid", 3.0 }, { "eq_high", 5.0 },
                { "pa_res", 6.0 }, { "pa_pres", 8.0 }, { "out_level", 4.5 } } },

            { "DOWNTUNED TIGHT", {
                { "od_drive", 0.0 }, { "od_tone", 4.0 }, { "od_level", 10.0 },
                { "ld_pre", 5.0 }, { "ld_post", 3.0 }, { "eq_low", 10.0 }, { "eq_mid", 4.0 }, { "eq_high", 3.5 },
                { "pa_res", 10.0 }, { "pa_pres", 4.0 }, { "out_level", 8.0 } } },

            { "BRUTAL DEATH", {
                { "od_drive", 0.0 }, { "od_tone", 5.0 }, { "od_level", 10.0 },
                { "ld_pre", 7.0 }, { "ld_post", 2.5 }, { "eq_low", 6.5 }, { "eq_mid", 3.0 }, { "eq_high", 5.5 },
                { "pa_res", 6.0 }, { "pa_pres", 4.0 }, { "gate_thresh", -54.0 }, { "out_level", 8.5 } } },

            { "DRIVE PUSHED", {
                { "od_drive", 3.0 }, { "od_tone", 1.5 }, { "od_level", 3.0 },
                { "ld_pre", 6.0 }, { "ld_post", 2.5 }, { "eq_low", 7.0 }, { "eq_mid", 6.5 }, { "eq_high", 4.0 },
                { "pa_res", 6.5 }, { "pa_pres", 5.0 }, { "out_level", 10.5 } } },

            { "MELODEATH LEAD", {
                { "od_drive", 1.0 }, { "od_tone", 6.0 }, { "od_level", 10.0 },
                { "ld_pre", 6.5 }, { "ld_post", 5.0 }, { "eq_low", 6.0 }, { "eq_mid", 6.5 }, { "eq_high", 6.0 },
                { "pa_res", 5.0 }, { "pa_pres", 6.0 }, { "gate_thresh", -70.0 }, { "out_level", -2.0 } } },

            { "UNBOOSTED LEAD", {
                { "od_on", 0 }, { "ld_pre", 7.0 }, { "ld_post", 4.0 }, { "eq_low", 6.0 }, { "eq_mid", 5.0 }, { "eq_high", 6.0 },
                { "pa_res", 6.0 }, { "pa_pres", 6.0 }, { "out_level", 1.0 } } },

            { "RHYTHM CRUNCH", {
                { "od_on", 0 }, { "amp_channel", 0 }, { "rh_pre", 6.0 }, { "rh_crunch", 1 }, { "rh_post", 5.0 },
                { "eq_low", 5.5 }, { "eq_mid", 6.0 }, { "eq_high", 6.0 }, { "pa_res", 4.0 }, { "pa_pres", 5.0 }, { "out_level", -5.0 } } },

            { "RHYTHM CLEAN", {
                { "od_on", 0 }, { "gate_on", 0 }, { "amp_channel", 0 }, { "rh_pre", 2.5 }, { "rh_bright", 1 }, { "rh_post", 6.0 },
                { "eq_low", 5.0 }, { "eq_mid", 6.0 }, { "eq_high", 6.0 }, { "pa_res", 3.0 }, { "pa_pres", 4.0 }, { "cab_type", 3 }, { "out_level", -4.5 } } },
        };
        return presets;
    }
}
