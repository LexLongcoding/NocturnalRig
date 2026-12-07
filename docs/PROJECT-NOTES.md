# Nocturnal Rig - project notes

Last updated 2026-12-06, version 0.1.2. AGPL-3.0-or-later, copyright LexLongcoding.
Sister projects: Bassline YF-21, X-9 Bass Synth Compressor, Decu6000 (shared widget, preset and MIDI-learn code).

## What it is
Mono-in guitar amp sim (VST3 + Standalone, Windows + Linux, JUCE 8.0.4): Miasma Drive (OD808-style) -> noise gate ->
Raven Amp (5150/6505-style head) -> cab (5 Guitarix IRs, modelled cab, user IR, off) -> output. Mono/stereo in, mono/stereo out.

## Decisions
- Names: no band / manufacturer names in the product or UI (trademarks); "inspired by" + disclaimer in docs.
  Two presets are named DAHLIA RHYTHM / DAHLIA NOCTURNAL and documented as "in the style of".
- DSP is JUCE-free (`Source/RigEngine.h`); pedal + gate + amp run at 4x (JUCE polyphase IIR, 4 samples latency);
  cab = juce::dsp::Convolution (zero latency, normalised IRs) at host rate, +13 dB makeup, per-cab trims.
- Level convention: 1.0 = 1 V at the guitar jack. Default output ~ -18 dBFS RMS with a 0.4 V-peak pluck.
- Tubes: static asymmetric triode curve + coupling HP + cathode shelf + plate LP per stage, plus grid blocking
  (bias shift when the grid conducts, discharging with the coupling RC). Lead: V1 -> PRE -> 2 nF (170 Hz) stage ->
  attenuator -> stage -> cold stage -> cathode follower limit. Rhythm: V1 -> PRE (+BRIGHT) -> V1A (CRUNCH = bypass cap
  + extra stage). Tone stack: exact FMV (Yeh & Smith) with 250k/1M/25k, 39k slope, 470p/22n/22n, bilinear.
- Power amp: RESONANCE = +11 dB peak at 95 Hz, PRESENCE = +9 dB shelf at 2.8 kHz, soft clip x/(1+|x|^2.6)^(1/2.6), sag.
- 808: HP 720 Hz into gain (51k + 500k audio taper)/4.7k, LP from 51 pF, asinh diode knee 0.155, + dry; 723 Hz LP +
  treble blend (TONE); LEVEL audio taper.
- Gate: keyed from input (after trim), applied after the pedal; attack 0.5 ms env, open 0.7 ms, close 70 ms, hold 40 ms.
- Tuner: YIN on 4x-decimated input, buffers preallocated (no audio-thread allocation).
- Output safety soft clip above 0.8 (never > 1.0).
- Presets: PresetManager from X-9 + import/export to any file + user-IR path stored in the preset.
- Factory preset sources are listed in `Source/FactoryPresets.h`; out_level trims level-match them (tests: +-2 dB).

## Tests
`Tests/dsp_test.cpp` (17 checks, no JUCE), `NocturnalTests` (31 checks incl. demo WAV + screenshots), `NocturnalHostTest`.

## Ideas / not done
- No real-guitar listening yet (synthetic Karplus-Strong plucks only) - tune gain staging with a real DI.
- Possible: per-stage component-level (WDF) preamp, power-amp/speaker impedance interaction, stereo doubling, mic
  position for the modelled cab, a pedal input buffer/impedance interaction.

## Scene art (Source/UI/Stone.cpp)
- Everything is procedural and drawn once into the cached background: hand-cut masonry (warped running bond,
  inked joints, bevels, pits, cracks) on the towers, torch pillars and the panel slabs; a Voronoi cobblestone
  floor in true perspective (horizon y 380), lit by the torches and the storm glow, 2x2 supersampled.
- Torches: outer inked flame (4 S-curved tongues), middle and white-hot core layers, licks, a loose tongue,
  embers, an iron bowl with a fire-lit rim. No pixels are taken from the reference artwork.

## 0.1.1 fix: octave-up "doubling" on the lead channel
- `triode()` used `x + 0.06 x^2` unbounded; below about -8 V on the grid the square term won and big negative
  swings came out positive (full-wave rectification), so the cascaded lead stages produced an octave above
  every mid/high note (H2 up to +25 dB over the fundamental). The square term now only acts over +-3 V.
- Grid blocking was also too strong (1.5 ms charge, shift up to -4 V, parking the cold stage past cut-off):
  now 4 ms and at most 60 % of the stage's cut-off.
- Regression check in dsp_test: lead PRE 9 + drive, H2 must stay 6 dB under the fundamental at 330/659/1318 Hz.
- Preset output trims re-matched (all within 0.3 dB of INIT).

## 0.1.2 fix: host hang on close (Windows / Cubase)
- The panel stone slab was a function-local static juce::Image. In JUCE 8 on Windows images are Direct2D
  objects; a static one is only freed at DLL unload, after JUCE's graphics shutdown, which can hang the host.
  Now a juce::SharedResourcePointer<Stone::Slab> held by each panel: it is freed when the last editor closes.
- Procedural images are generated as SoftwareImageType (CPU) images. Rule: no static juce::Image, Typeface,
  or other graphics objects anywhere in the plugin.
