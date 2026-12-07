// Nocturnal Rig - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// Nocturnal Rig DSP, JUCE-free so it can be tested on its own (Tests/dsp_test.cpp).
//
//   guitar -> INPUT trim -> MIASMA DRIVE (OD808-style) -> GATE -> RAVEN AMP preamp
//          -> tone stack -> POST -> power amp (RESONANCE, PRESENCE) -> cab (IR or modelled)
//
// The pedal and amp run oversampled (the plug-in uses 4x); the cab runs at the host rate.
// Signal level convention: 1.0 = 1 volt at the guitar jack, so the pedal's diodes and the
// tubes clip where the real circuits do (0 dBFS from the interface is treated as 1 V).
//
// Models (in brief):
//  - 808: the clipping stage is a non-inverting op-amp with anti-parallel diodes in the
//    feedback loop; only the part above 720 Hz (4.7k + 47 nF) is amplified and clipped,
//    gain (51k + DRIVE 500k)/4.7k, a 51 pF cap rolls the clipped part off. Then the fixed
//    723 Hz low-pass (1k + 220 nF) and the treble-blend TONE stage, then LEVEL.
//  - 65: cascaded 12AX7 stages (static asymmetric triode curve: soft grid-conduction limit,
//    harder cut-off limit, a little 2nd-harmonic curvature), each with its coupling-cap
//    high-pass, cathode-bypass shelf and plate low-pass. The lead channel has the 2 nF
//    coupling into the middle stage that keeps the low end tight, then a cold-biased stage
//    and a cathode follower. The tone stack comes after the gain stages (as on the real amp)
//    and is the exact 3rd-order passive network (Yeh & Smith), bilinear-transformed.
//  - Power amp: push-pull soft clip with supply sag; RESONANCE and PRESENCE act like the
//    reduced negative feedback at the low and high end (a peak near 95 Hz, a shelf at 3 kHz).
namespace rig
{
    constexpr double pi = 3.14159265358979323846;

    inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }
    inline float gainToDb (float g)  { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }
    // audio (log) taper pot: 0..1 -> 0..1, about 10% at the middle
    inline float audioTaper (float p) { p = std::clamp (p, 0.0f, 1.0f); return (std::pow (10.0f, 2.0f * p) - 1.0f) / 99.0f; }

    // ------------------------------------------------------------------ filters
    struct OnePole   // TPT one-pole: lp / hp
    {
        float g = 0.0f, s = 0.0f;
        void set (float fc, float fs) { const float w = std::tan (float (pi) * std::min (fc, fs * 0.45f) / fs); g = w / (1.0f + w); }
        void reset() { s = 0.0f; }
        inline float lp (float x) { const float v = (x - s) * g; const float y = v + s; s = y + v; return y; }
        inline float hp (float x) { return x - lp (x); }
    };

    struct Biquad   // RBJ cookbook, transposed direct form II
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        void reset() { z1 = z2 = 0; }
        inline float process (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
        void setRaw (double B0, double B1, double B2, double A0, double A1, double A2)
        { b0 = float (B0 / A0); b1 = float (B1 / A0); b2 = float (B2 / A0); a1 = float (A1 / A0); a2 = float (A2 / A0); }
        void lowpass (double f, double q, double fs)  { const double w = 2 * pi * std::min (f, fs * 0.45) / fs, c = std::cos (w), al = std::sin (w) / (2 * q); setRaw ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
        void highpass (double f, double q, double fs) { const double w = 2 * pi * std::min (f, fs * 0.45) / fs, c = std::cos (w), al = std::sin (w) / (2 * q); setRaw ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); }
        void peak (double f, double q, double db, double fs)
        { const double A = std::pow (10.0, db / 40), w = 2 * pi * std::min (f, fs * 0.45) / fs, c = std::cos (w), al = std::sin (w) / (2 * q);
          setRaw (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A); }
        void highShelf (double f, double db, double fs)
        { const double A = std::pow (10.0, db / 40), w = 2 * pi * std::min (f, fs * 0.45) / fs, c = std::cos (w), s = std::sin (w), al = s / 2 * std::sqrt (2.0), sq = 2 * std::sqrt (A) * al;
          setRaw (A * ((A + 1) + (A - 1) * c + sq), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sq),
                  (A + 1) - (A - 1) * c + sq, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sq); }
        void lowShelf (double f, double db, double fs)
        { const double A = std::pow (10.0, db / 40), w = 2 * pi * std::min (f, fs * 0.45) / fs, c = std::cos (w), s = std::sin (w), al = s / 2 * std::sqrt (2.0), sq = 2 * std::sqrt (A) * al;
          setRaw (A * ((A + 1) - (A - 1) * c + sq), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sq),
                  (A + 1) + (A - 1) * c + sq, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sq); }
    };

    // Exact passive "FMV" tone stack (treble/mid/bass), Yeh & Smith, DAFx 2006.
    struct ToneStack
    {
        // values close to the 5150 family: slope 39k, 470 pF / 22 nF / 22 nF, 250k / 1M / 25k pots
        double R1 = 250e3, R2 = 1e6, R3 = 25e3, R4 = 39e3, C1 = 470e-12, C2 = 22e-9, C3 = 22e-9;
        double b[4] {}, a[4] {}, z[3] {};
        void reset() { z[0] = z[1] = z[2] = 0; }
        void set (double low, double mid, double high, double fs)   // 0..10 knobs
        {
            const double t = std::clamp (high / 10.0, 0.0, 1.0);
            const double m = std::clamp (mid / 10.0, 0.0, 1.0);
            const double l = std::exp ((std::clamp (low / 10.0, 0.0, 1.0) - 1.0) * 3.4);   // log bass pot
            const double b1 = t*C1*R1 + m*C3*R3 + l*(C1*R2 + C2*R2) + (C1*R3 + C2*R3);
            const double b2 = t*(C1*C2*R1*R4 + C1*C3*R1*R4) - m*m*(C1*C3*R3*R3 + C2*C3*R3*R3)
                            + m*(C1*C3*R1*R3 + C1*C3*R3*R3 + C2*C3*R3*R3)
                            + l*(C1*C2*R1*R2 + C1*C2*R2*R4 + C1*C3*R2*R4)
                            + l*m*(C1*C3*R2*R3 + C2*C3*R2*R3)
                            + (C1*C2*R1*R3 + C1*C2*R3*R4 + C1*C3*R3*R4);
            const double b3 = l*m*(C1*C2*C3*R1*R2*R3 + C1*C2*C3*R2*R3*R4)
                            - m*m*(C1*C2*C3*R1*R3*R3 + C1*C2*C3*R3*R3*R4)
                            + m*(C1*C2*C3*R1*R3*R3 + C1*C2*C3*R3*R3*R4)
                            + t*C1*C2*C3*R1*R3*R4 - t*m*C1*C2*C3*R1*R3*R4
                            + t*l*C1*C2*C3*R1*R2*R4;
            const double a1 = (C1*R1 + C1*R3 + C2*R3 + C2*R4 + C3*R4) + m*C3*R3 + l*(C1*R2 + C2*R2);
            const double a2 = m*(C1*C3*R1*R3 - C2*C3*R3*R4 + C1*C3*R3*R3 + C2*C3*R3*R3)
                            + l*m*(C1*C3*R2*R3 + C2*C3*R2*R3)
                            - m*m*(C1*C3*R3*R3 + C2*C3*R3*R3)
                            + l*(C1*C2*R2*R4 + C1*C2*R1*R2 + C1*C3*R2*R4 + C2*C3*R2*R4)
                            + (C1*C2*R1*R4 + C1*C3*R1*R4 + C1*C2*R3*R4 + C1*C2*R1*R3 + C1*C3*R3*R4 + C2*C3*R3*R4);
            const double a3 = l*m*(C1*C2*C3*R1*R2*R3 + C1*C2*C3*R2*R3*R4)
                            - m*m*(C1*C2*C3*R1*R3*R3 + C1*C2*C3*R3*R3*R4)
                            + m*(C1*C2*C3*R3*R3*R4 + C1*C2*C3*R1*R3*R3 - C1*C2*C3*R1*R3*R4)
                            + l*C1*C2*C3*R1*R2*R4 + C1*C2*C3*R1*R3*R4;
            // bilinear transform, c = 2 fs
            const double c = 2.0 * fs, c2 = c * c, c3 = c2 * c;
            const double B0 = -b1*c - b2*c2 - b3*c3, B1 = -b1*c + b2*c2 + 3*b3*c3, B2 = b1*c + b2*c2 - 3*b3*c3, B3 = b1*c - b2*c2 + b3*c3;
            const double A0 = -1 - a1*c - a2*c2 - a3*c3, A1 = -3 - a1*c + a2*c2 + 3*a3*c3, A2 = -3 + a1*c + a2*c2 - 3*a3*c3, A3 = -1 + a1*c - a2*c2 + a3*c3;
            b[0] = B0 / A0; b[1] = B1 / A0; b[2] = B2 / A0; b[3] = B3 / A0;
            a[0] = 1; a[1] = A1 / A0; a[2] = A2 / A0; a[3] = A3 / A0;
        }
        inline float process (float xf)
        {
            const double x = xf;
            const double y = b[0] * x + z[0];
            z[0] = b[1] * x - a[1] * y + z[1];
            z[1] = b[2] * x - a[2] * y + z[2];
            z[2] = b[3] * x - a[3] * y;
            return float (y);
        }
    };

    // ------------------------------------------------------------------ nonlinear parts
    // 12AX7 common-cathode stage, static curve in grid volts (bias about -1.2 V):
    // positive swing meets grid conduction (soft, ~ +1.1 V), negative swing meets cut-off.
    inline float triode (float x, float cutoff)
    {
        // 2nd-harmonic curvature, only over the stage's working range: an unbounded x + 0.06 x^2 turns
        // round below -8 V and flips big negative swings positive (full-wave rectification).
        const float xq = std::min (std::max (x, -3.0f), 3.0f);
        const float curved = x + 0.06f * xq * xq;
        if (curved >= 0.0f) return 1.1f * std::tanh (curved / 1.1f);
        const float c = std::max (cutoff, 0.2f);
        return -c * std::tanh (-curved / c);
    }

        // Grid blocking: when the grid swings positive it conducts and charges the coupling cap,
    // pushing the bias colder until the cap discharges through the grid leak. Big low notes do
    // this most - the "flub" of an unboosted high-gain amp that a mid-boost pedal in front avoids.
    // Charging through the grid stopper (~4 ms), at most 60 % of the cut-off voltage, so a stage
    // is pushed colder but never parked fully past cut-off.
    struct TubeStage
    {
        float gain = 50.0f;           // midband voltage gain (inverting)
        float cutoff = 2.4f;          // grid volts to cut-off
        OnePole couplingHp, plateLp;
        Biquad cathodeShelf;          // partial cathode bypass: low-shelf cut
        float shift = 0.0f, charge = 0.0f, discharge = 0.0f;
        void setup (float fs, float couplingHz, float plateLpHz, float shelfHz, float shelfDb, float g, float cut)
        {
            couplingHp.set (couplingHz, fs);
            plateLp.set (plateLpHz, fs);
            cathodeShelf.lowShelf (shelfHz, shelfDb, fs);
            gain = g; cutoff = cut;
            charge = 1.0f - std::exp (-1.0f / (0.004f * fs));                       // through grid current + stopper
            discharge = std::exp (-2.0f * float (pi) * couplingHz / fs);              // coupling cap x grid leak
        }
        void reset() { couplingHp.reset(); plateLp.reset(); cathodeShelf.reset(); shift = 0.0f; }
        inline float process (float x)
        {
            float v = cathodeShelf.process (couplingHp.hp (x)) + shift;
            if (v > 0.9f) shift -= (v - 0.9f) * charge;
            shift = std::max (shift * discharge, -0.6f * cutoff);
            return plateLp.lp (-gain * triode (v, cutoff));
        }
    };

    struct Settings
    {
        float inputDb = 0;
        bool gateOn = true; float gateThreshDb = -62;
        bool odOn = true; float odDrive = 0, odTone = 5, odLevel = 10;
        int channel = 1;                     // 0 rhythm, 1 lead
        float rhPre = 5, rhPost = 5; bool rhBright = false, rhCrunch = false;
        float ldPre = 5.5f, ldPost = 4.5f;
        float low = 6, mid = 5, high = 6, resonance = 5, presence = 5;
        bool mute = false;                   // tuner mute
    };

    // ------------------------------------------------------------------ the amp + pedal
    class Rig
    {
    public:
        void prepare (double sampleRateOversampled)
        {
            fs = float (sampleRateOversampled);
            const float sk = 1.0f - std::exp (-1.0f / (0.02f * fs));
            for (auto* sm : { &sIn, &sOdMix, &sOdLevel, &sPre, &sPost, &sMute, &sChan }) sm->k = sk;
            sMute.k = 1.0f - std::exp (-1.0f / (0.004f * fs));   // tuner mute: fast
            primed = false;
            configureStatic();
            reset();
        }

        void reset()
        {
            for (auto* f : { &odInHp, &odClipHp, &odClipLp, &odToneLp, &odOutLp, &gateEnvLp, &brightLp }) f->reset();
            for (auto* t : { &ld1, &ld2, &ld3, &ld4, &rh1, &rh2, &rh3 }) t->reset();
            for (auto* b : { &resPeak, &presShelf, &paHp, &cfLp }) b->reset();
            tone.reset();
            gateEnv = 0; gateGain = 0; gateHold = 0; sag = 0;
        }

        void setSettings (const Settings& ns)
        {
            auto differs = [] (float a, float b) { return std::abs (a - b) > 1.0e-6f; };
            const bool toneChanged = ! primed || differs (ns.low, s.low) || differs (ns.mid, s.mid) || differs (ns.high, s.high);
            const bool paChanged = ! primed || differs (ns.resonance, s.resonance) || differs (ns.presence, s.presence);
            const bool crunchChanged = ! primed || ns.rhCrunch != s.rhCrunch;
            s = ns;
            if (toneChanged) tone.set (s.low, s.mid, s.high, fs);
            if (paChanged)
            {
                resPeak.peak (95.0, 0.9, s.resonance * 1.1, fs);       // up to +11 dB
                presShelf.highShelf (2800.0, s.presence * 0.9, fs);   // up to +9 dB
            }
            if (crunchChanged)   // crunch: V1A cathode fully bypassed (more gain, more lows) + an extra stage
                rh2.setup (fs, 15.0f, 9000.0f, 110.0f, s.rhCrunch ? 0.0f : -6.0f, s.rhCrunch ? 58.0f : 36.0f, 2.4f);

            // pedal
            const float rd = 500e3f * audioTaper (s.odDrive / 10.0f);
            odGain = (51e3f + rd) / 4.7e3f;
            odClipLp.set (float (1.0 / (2 * pi * (51e3 + rd) * 51e-12)), fs);
            const float t = std::clamp (s.odTone / 10.0f, 0.0f, 1.0f);
            odTreble = 0.06f + 1.25f * t * t;   // treble blend of the TONE stage

            sIn.target = dbToGain (s.inputDb);
            sOdMix.target = s.odOn ? 1.0f : 0.0f;
            sOdLevel.target = audioTaper (s.odLevel / 10.0f);          // unity-ish in the bass at full LEVEL
            const float pre = s.channel == 1 ? s.ldPre : s.rhPre;
            sPre.target = 0.004f + audioTaper (pre / 10.0f);
            const float post = s.channel == 1 ? s.ldPost : s.rhPost;
            sPost.target = 0.01f + audioTaper (post / 10.0f);
            sMute.target = s.mute ? 0.0f : 1.0f;
            sChan.target = float (s.channel);
            gateThresh = dbToGain (s.gateThreshDb);
            if (! primed)
            {
                for (auto* sm : { &sIn, &sOdMix, &sOdLevel, &sPre, &sPost, &sMute, &sChan }) sm->value = sm->target;
                primed = true;
            }
        }

        struct Stats { float inPeak = 0, outPeak = 0; bool gateOpen = false; };

        // In place, mono, at the oversampled rate.
        Stats process (float* x, int n)
        {
            Stats st;
            const float cAtt = std::exp (-1.0f / (0.0005f * fs)), cRel = std::exp (-1.0f / (0.06f * fs));
            const float gOpen = std::exp (-1.0f / (0.0007f * fs)), gClose = std::exp (-1.0f / (0.07f * fs));
            const int holdSamples = int (0.04f * fs);
            const float sagA = std::exp (-1.0f / (0.02f * fs)), sagR = std::exp (-1.0f / (0.25f * fs));
            for (int i = 0; i < n; ++i)
            {
                const float in = x[i] * sIn.next();
                st.inPeak = std::max (st.inPeak, std::abs (in));

                // ---- Miasma Drive
                const float odMix = sOdMix.next(), odLvl = sOdLevel.next();
                float v = in;
                {
                    const float buf = odInHp.hp (in);                          // input coupling
                    const float hp = odClipHp.hp (buf);                        // 720 Hz: only this part is amplified
                    const float amp = odClipLp.lp (odGain * hp);
                    constexpr float a = 0.155f;                                // diode knee (1N914 pair in the loop)
                    const float clipped = buf + a * std::asinh (amp / a);
                    const float lp = odToneLp.lp (clipped);                     // fixed 723 Hz
                    const float toned = lp + (clipped - lp) * odTreble;
                    const float out = odOutLp.lp (toned) * odLvl;
                    v = in + (out - in) * odMix;
                }

                // ---- gate (keyed from the guitar, after the pedal)
                if (s.gateOn)
                {
                    const float a = std::abs (in);
                    gateEnv = a > gateEnv ? cAtt * gateEnv + (1 - cAtt) * a : cRel * gateEnv + (1 - cRel) * a;
                    const bool open = gateEnv > gateThresh || (gateHold > 0 && gateEnv > gateThresh * 0.5f);
                    if (gateEnv > gateThresh) gateHold = holdSamples; else if (gateHold > 0) --gateHold;
                    const float target = open ? 1.0f : 0.0f;
                    gateGain = target > gateGain ? gOpen * gateGain + (1 - gOpen) * target : gClose * gateGain + (1 - gClose) * target;
                    v *= gateGain;
                    st.gateOpen = st.gateOpen || open;
                }
                else st.gateOpen = true;

                // ---- Raven Amp preamp
                const float pre = sPre.next();
                const float chan = sChan.next();
                float lead = 0.0f, rhythm = 0.0f;
                if (chan > 0.001f)
                {
                    float y = ld1.process (v);                 // V1: first gain stage
                    y = ld2.process (y * 0.5f * pre);          // pre gain pot -> 2 nF coupling (tight lows)
                    y = ld3.process (y * 0.28f);               // interstage attenuator
                    y = ld4.process (y * 0.22f);               // cold-biased stage
                    y = cfLp.process (std::min (y, 60.0f));    // cathode follower: hard limit on the up-swing
                    lead = y;
                }
                if (chan < 0.999f)
                {
                    float y = rh1.process (v);
                    // bright: a cap across the pre gain pot lets treble past it, most at low settings
                    const float lowPart = brightLp.lp (y);
                    const float brightAmt = s.rhBright ? (1.0f - pre) * 0.85f : 0.0f;
                    y = (y * pre) + (y - lowPart) * brightAmt * 0.6f;
                    y = rh2.process (y * 0.5f);
                    if (s.rhCrunch) y = rh3.process (y * 0.12f);
                    else y = -y * 0.9f;                        // keep the polarity the same either way
                    rhythm = std::min (y, 60.0f) * 1.4f;
                }
                float pa = rhythm + (lead - rhythm) * chan;

                // ---- tone stack (after the gain stages), post gain, power amp
                pa = tone.process (pa * (1.0f / 30.0f)) * 3.2f;
                pa *= sPost.next() * 2.2f;
                pa = paHp.process (pa);
                pa = presShelf.process (resPeak.process (pa));
                const float drive = pa * (1.0f - 0.18f * sag);
                const float a = std::abs (drive);
                const float sat = drive / std::pow (1.0f + std::pow (a, 2.6f), 1.0f / 2.6f);   // push-pull soft clip
                sag = a > sag ? sagA * sag + (1 - sagA) * std::min (a, 2.0f) : sagR * sag + (1 - sagR) * std::min (a, 2.0f);
                float out = sat * 0.5f * sMute.next();
                st.outPeak = std::max (st.outPeak, std::abs (out));
                x[i] = out;
            }
            return st;
        }

        const Settings& settings() const { return s; }

    private:
        struct Smooth { float value = 0, target = 0, k = 0.001f; inline float next() { value += (target - value) * k; return value; } };

        void configureStatic()
        {
            odInHp.set (20.0f, fs);
            odClipHp.set (720.0f, fs);
            odToneLp.set (723.0f, fs);
            odOutLp.set (9000.0f, fs);
            brightLp.set (1200.0f, fs);
            //                coupling  plate LP   shelf  shelf dB  gain  cutoff
            ld1.setup (fs,    10.0f,  12000.0f,  80.0f,  -2.0f,   55.0f, 2.4f);   // V1, near fully bypassed
            ld2.setup (fs,   170.0f,  10000.0f,  90.0f,  -4.0f,   48.0f, 2.4f);   // 2 nF into 470k -> 170 Hz
            ld3.setup (fs,    15.0f,   6500.0f, 130.0f,  -5.0f,   44.0f, 2.2f);
            ld4.setup (fs,    18.0f,   5500.0f, 200.0f,  -6.0f,   34.0f, 1.0f);   // cold: cuts off early
            rh1 = ld1;
            rh2.setup (fs,    15.0f,   9000.0f, 110.0f,  -6.0f,   36.0f, 2.4f);
            rh3.setup (fs,    40.0f,   7000.0f, 150.0f,  -4.0f,   40.0f, 1.6f);
            cfLp.lowpass (9000.0, 0.7, fs);
            paHp.highpass (40.0, 0.7, fs);       // output transformer
        }

        float fs = 192000.0f;
        Settings s;
        bool primed = false;
        Smooth sIn, sOdMix, sOdLevel, sPre, sPost, sMute, sChan;
        OnePole odInHp, odClipHp, odClipLp, odToneLp, odOutLp, gateEnvLp, brightLp;
        float odGain = 10.0f, odTreble = 0.6f;
        float gateEnv = 0, gateGain = 0, gateThresh = 0.001f; int gateHold = 0;
        TubeStage ld1, ld2, ld3, ld4, rh1, rh2, rh3;
        Biquad resPeak, presShelf, paHp, cfLp;
        ToneStack tone;
        float sag = 0;
    };

    // ------------------------------------------------------------------ modelled 4x12 (no IR)
    struct ModelledCab
    {
        Biquad hp, low, scoop, presence, lp1, lp2;
        void prepare (double fs)
        {
            hp.highpass (75.0, 1.1, fs);         // closed-back resonance
            low.peak (115.0, 1.0, 3.5, fs);
            scoop.peak (480.0, 1.0, -4.0, fs);
            presence.peak (2900.0, 1.6, 5.0, fs);// V30-style upper-mid bite
            lp1.lowpass (5600.0, 0.75, fs);
            lp2.lowpass (6800.0, 1.0, fs);
            reset();
        }
        void reset() { for (auto* b : { &hp, &low, &scoop, &presence, &lp1, &lp2 }) b->reset(); }
        inline float process (float x) { return lp2.process (lp1.process (presence.process (scoop.process (low.process (hp.process (x)))))) * 0.19f; }
    };

    // ------------------------------------------------------------------ tuner (YIN)
    class Tuner
    {
    public:
        void prepare (double fs, int decimate = 4)
        {
            rate = fs / decimate; dec = decimate;
            buf.assign (2048, 0.0f); pos = 0; count = 0; acc = 0; accN = 0;
            frame.assign (buf.size(), 0.0f); d.assign (buf.size() / 2 + 2, 0.0f); cm.assign (d.size(), 1.0f);   // no allocation later
            lp1.lowpass (900.0, 0.7, fs); lp2.lowpass (900.0, 0.7, fs);
        }
        // feed host-rate samples; returns true when a new estimate is ready
        bool push (const float* x, int n)
        {
            bool ready = false;
            for (int i = 0; i < n; ++i)
            {
                const float f = lp2.process (lp1.process (x[i]));
                if (++accN >= dec) { buf[size_t (pos)] = f; pos = (pos + 1) % int (buf.size()); accN = 0; if (++count >= 512) { count = 0; analyse(); ready = true; } }
            }
            return ready;
        }
        float frequency() const { return freq; }   // 0 = no pitch
        float level() const { return lvl; }

    private:
        void analyse()
        {
            const int N = int (buf.size()), W = N / 2;
            for (int i = 0; i < N; ++i) frame[size_t (i)] = buf[size_t ((pos + i) % N)];
            float e = 0; for (float v : frame) e = std::max (e, std::abs (v));
            lvl = e;
            if (e < 0.004f) { freq = 0; return; }
            const int minLag = std::max (2, int (rate / 1400.0)), maxLag = std::min (W - 2, int (rate / 25.0));
            std::fill (d.begin(), d.end(), 0.0f);
            for (int tau = 1; tau <= maxLag + 1; ++tau)
            {
                float sum = 0;
                for (int j = 0; j < W; ++j) { const float df = frame[size_t (j)] - frame[size_t (j + tau)]; sum += df * df; }
                d[size_t (tau)] = sum;
            }
            float run = 0; int best = -1;
            std::fill (cm.begin(), cm.end(), 1.0f);
            const int lagEnd = maxLag + 2;
            for (int tau = 1; tau < lagEnd; ++tau) { run += d[size_t (tau)]; cm[size_t (tau)] = run > 0 ? d[size_t (tau)] * tau / run : 1.0f; }
            for (int tau = minLag; tau < lagEnd - 1; ++tau)
                if (cm[size_t (tau)] < 0.15f) { while (tau + 1 < lagEnd - 1 && cm[size_t (tau + 1)] < cm[size_t (tau)]) ++tau; best = tau; break; }
            if (best < 0) { freq = 0; return; }
            const float y0 = cm[size_t (best - 1)], y1 = cm[size_t (best)], y2 = cm[size_t (best + 1)];
            const float den = y0 - 2 * y1 + y2;
            const float shift = std::abs (den) > 1e-9f ? 0.5f * (y0 - y2) / den : 0.0f;
            freq = float (rate / (best + shift));
        }
        double rate = 12000; int dec = 4;
        std::vector<float> buf, frame, d, cm; int pos = 0, count = 0, accN = 0; float acc = 0;
        float freq = 0, lvl = 0;
        Biquad lp1, lp2;
    };

    // note name + cents for a frequency (A4 = 440)
    inline void noteFor (float f, int& midi, float& cents)
    {
        const float n = 69.0f + 12.0f * std::log2 (f / 440.0f);
        midi = int (std::lround (n));
        cents = (n - float (midi)) * 100.0f;
    }
}
