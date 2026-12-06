// Nocturnal Rig - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <array>

// Every parameter, in one table (same scheme as Bassline YF-21 / X-9). The processor builds
// its APVTS layout from it, the editor its labels, presets and MIDI CC learn store values by ID.
// Amp and pedal knobs run 0..10 like the hardware, so settings read off a real rig carry over.
namespace Params
{
    enum class Unit { Dial, Db, Toggle, Choice };

    struct Spec
    {
        const char* id;
        const char* name;
        const char* knob;
        float min, max, def;
        Unit unit;
        const char* choices;
        bool inPatch;   // false: not part of a preset
    };

    struct Group { const char* prefix; const char* title; };
    constexpr std::array<Group, 11> groups {{
        { "in", "INPUT" }, { "gate", "GATE" }, { "od", "DRIVE" }, { "amp", "AMP" }, { "rh", "RHYTHM" }, { "ld", "LEAD" },
        { "eq", "AMP" }, { "pa", "AMP" }, { "cab", "CAB" }, { "out", "OUTPUT" }, { "tuner", "TUNER" } }};

    constexpr const char* channelChoices = "RHYTHM|LEAD";
    // Bundled cabinet IRs come from Guitarix (GPL-3.0-or-later), see Resources/IRs/CREDITS.md.
    constexpr const char* cabChoices = "4X12|MESA 4X12|HIGH GAIN|2X12|BRIT|MODELLED 4X12|USER IR|OFF";
    constexpr int numCabs = 8;
    constexpr int cabUser = 6, cabOff = 7, cabModelled = 5;

    using U = Unit;
    constexpr Spec specs[] = {
        // ---- input / gate (the gate sits after the pedal, keyed from the guitar, like a Decimator)
        { "in_trim",     "Input Trim",        "INPUT",      -12.0f, 12.0f, 0.0f, U::Db, nullptr, true },
        { "gate_on",     "Noise Gate",        "GATE",       0, 1, 1, U::Toggle, nullptr, true },
        { "gate_thresh", "Gate Threshold",    "THRESHOLD",  -90.0f, -20.0f, -62.0f, U::Db, nullptr, true },

        // ---- Miasma Drive (OD808-style overdrive)
        { "od_on",       "Overdrive On",      "ON",         0, 1, 1, U::Toggle, nullptr, true },
        { "od_drive",    "Overdrive",         "OVERDRIVE",  0, 10, 0.0f, U::Dial, nullptr, true },
        { "od_tone",     "Overdrive Tone",    "TONE",       0, 10, 5.0f, U::Dial, nullptr, true },
        { "od_level",    "Overdrive Level",   "LEVEL",      0, 10, 10.0f, U::Dial, nullptr, true },

        // ---- Raven Amp (6505-style head)
        { "amp_channel", "Channel",           "CHANNEL",    0, 1, 1, U::Choice, channelChoices, true },
        { "rh_pre",      "Rhythm Pre Gain",   "PRE",        0, 10, 5.0f, U::Dial, nullptr, true },
        { "rh_bright",   "Rhythm Bright",     "BRIGHT",     0, 1, 0, U::Toggle, nullptr, true },
        { "rh_crunch",   "Rhythm Crunch",     "CRUNCH",     0, 1, 0, U::Toggle, nullptr, true },
        { "rh_post",     "Rhythm Post Gain",  "POST",       0, 10, 5.0f, U::Dial, nullptr, true },
        { "ld_pre",      "Lead Pre Gain",     "PRE",        0, 10, 5.5f, U::Dial, nullptr, true },
        { "ld_post",     "Lead Post Gain",    "POST",       0, 10, 4.5f, U::Dial, nullptr, true },
        { "eq_low",      "Low",               "LOW",        0, 10, 6.0f, U::Dial, nullptr, true },
        { "eq_mid",      "Mid",               "MID",        0, 10, 5.0f, U::Dial, nullptr, true },
        { "eq_high",     "High",              "HIGH",       0, 10, 6.0f, U::Dial, nullptr, true },
        { "pa_res",      "Resonance",         "RESONANCE",  0, 10, 5.0f, U::Dial, nullptr, true },
        { "pa_pres",     "Presence",          "PRESENCE",   0, 10, 5.0f, U::Dial, nullptr, true },

        // ---- cab + output
        { "cab_type",    "Cabinet",           "CABINET",    0, 7, 0, U::Choice, cabChoices, true },
        { "out_level",   "Output Level",      "OUTPUT",     -24.0f, 12.0f, 0.0f, U::Db, nullptr, true },
        { "tuner_mute",  "Tuner Mute",        "TUNE",       0, 1, 0, U::Toggle, nullptr, false },
    };

    constexpr int numParams = static_cast<int> (sizeof (specs) / sizeof (specs[0]));
}
