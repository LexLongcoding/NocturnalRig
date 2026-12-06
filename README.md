# Nocturnal Rig
A guitar amp sim for melodic death metal: an OD808-style overdrive into a 5150/6505-style high-gain head and a
4x12 cabinet (JUCE, VST3 + Standalone, Windows + Linux). Free and open source - see [License](#license).

**[User manual (PDF)](docs/NocturnalRig-User-Manual.pdf)** - installing, every control, presets, IRs, tips and troubleshooting.

![Nocturnal Rig](docs/images/editor.png)

## The rig
**MIASMA DRIVE** (pedal) -> **NOISE GATE** -> **RAVEN AMP** (head) -> **CABINET**

- **Miasma Drive**: modelled on the OD808 / Tube Screamer circuit - only the part of the signal above 720 Hz is
  amplified and soft-clipped by diodes in the op-amp's feedback loop, then the 723 Hz tone network and LEVEL.
  OVERDRIVE 0 + LEVEL 10 is the classic tight boost in front of a high-gain amp. Footswitch on / off.
- **Noise gate**: listens to the guitar, closes after the pedal (like a Decimator in front of the amp).
- **Raven Amp**: the two-channel head, every front-panel control of the hardware:
  RHYTHM PRE, BRIGHT, CRUNCH, POST; LEAD PRE, POST; LOW, MID, HIGH; RESONANCE, PRESENCE; channel switch.
  Cascaded 12AX7 stages (with grid blocking, the low-end "flub" a boost pedal tightens), the tight 2 nF coupling
  into a middle stage of the lead channel, a cold-biased stage, the exact passive tone stack after the gain stages,
  and a 6L6 power amp with sag where RESONANCE and PRESENCE act like the real negative-feedback controls.
- **Cabinet**: five bundled IRs (4x12, Mesa 4x12, High Gain, 2x12, Brit - from Guitarix, GPL), a built-in filter
  model, **LOAD IR...** for your own impulse response (.wav/.aif), or OFF for an external IR loader.
- **Tuner** in the header (click it to mute while you tune), input / output meters, an output safety clip at 0 dBFS.
- **Latency**: 4 samples (< 0.1 ms) of oversampling + zero-latency convolution. With a 64-128 sample buffer
  you can monitor through it live.
- **Presets**: 11 factory presets, level-matched; SAVE / LOAD buttons, and the preset LCD menu (save, save as,
  delete, load and export preset files). A preset using your own IR remembers its path.
- **MIDI learn** on every control (MIDI LEARN, or right-click a control).

Knobs run 0-10 like the hardware, so settings you read off a real rig (or a forum post) carry straight over.

## Presets
| Preset | Where the settings come from |
|---|---|
| INIT | defaults |
| DAHLIA RHYTHM | 5150/6505 settings posted for "metal in the style of ... the black dahlia murder": Lead Pre 5.5, Post 4.5, Low 8, Mid 5, High 5.5, Res 8, Pres 8; plus the ODMiasma Drive boost (drive 0, tone noon, level full) the band's guitarists are documented using, a gate and a Mesa 4x12 |
| DAHLIA NOCTURNAL | song-tone guides for the 2007 *Nocturnal* era (OD808 -> Decimator -> 5150/6505): Gain 9, Bass 6, Mid 4.5, Treble 7, Presence 6.5, Volume 7.5 |
| CLASSIC BOOSTED | a published OD808 + 6505+ capture: 808 drive 0, tone 10, level 10; Pre 6, Bass 6, Mid 3, High 5, Post 3, Res 6, Pres 8 |
| DOWNTUNED TIGHT | 6505 settings for down-tuned metal: Low max, Mid ~4, High 3.5, Post 3, Res max, Pres 4; TS drive off, level max |
| BRUTAL DEATH | 6505+ death-metal advice: Pre 7, Low 6.5, Mid 3, High 5.5, Post 2.5, Res 6, Pres 4 |
| DRIVE PUSHED | the Miasma Drive used as an overdrive, not just a boost (drive 10 o'clock) into a mid-heavy lead channel |
| MELODEATH LEAD | more mids and a touch of Miasma Drive for solos |
| UNBOOSTED LEAD | the lead channel on its own, for comparison |
| RHYTHM CRUNCH / RHYTHM CLEAN | the rhythm channel with and without CRUNCH |

Real guitars, pickups and interfaces differ - use INPUT to match your level, then adjust to taste.
The band presets are a starting point "in the style of", not a copy of any record (those also depend on the guitar,
mics, room and mix).

## Getting builds
Push this folder (with its hidden `.github` folder) to GitHub: the **Actions** tab builds Windows and Linux downloads
(VST3 + Standalone + manual) in about 10 minutes. To publish a release: Actions -> *Build Nocturnal Rig* ->
*Run workflow*, enter a version like `v0.1.0`.

Build yourself: CMake 3.22+, a C++17 compiler; JUCE 8.0.4 is fetched automatically.

    cmake -B build -DCMAKE_BUILD_TYPE=Release        # Windows: cmake -B build -A x64
    cmake --build build --config Release

Linux packages: `build-essential cmake git libasound2-dev libjack-jackd2-dev libfreetype6-dev libfontconfig1-dev
libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libgl1-mesa-dev`.

### Tests
- `Tests/dsp_test.cpp` (no JUCE): tone stack, 808 voicing, gain structure, gate, tuner, extreme settings.
  `g++ -std=c++17 -O2 -ISource Tests/dsp_test.cpp -o dsp_test && ./dsp_test`
- `-DGR_BUILD_TESTS=ON` builds `NocturnalTests` (every preset and cab level-matched, user IR, preset import/export,
  tuner mute, layouts, MIDI learn, state, a demo riff WAV and editor screenshots) and `NocturnalHostTest` (loads the
  built .vst3 like a DAW).

### User manual
`python3 docs/manual/make_manual.py` (needs `pip install reportlab pillow`) rebuilds the PDF from `Parameters.h`
and `FactoryPresets.h`.

## License
Nocturnal Rig is free software: GNU Affero General Public License v3.0 or later (see `LICENSE`). JUCE is used under
its AGPLv3 option; the bundled cabinet IRs are from Guitarix (GPL-3.0-or-later); fonts are SIL OFL. See
`THIRD-PARTY-NOTICES.md`.

Not affiliated with or endorsed by Maxon, Peavey, The Black Dahlia Murder or anyone else named here; names are
trademarks of their owners, used only to describe the gear and tones that inspired the plugin.
