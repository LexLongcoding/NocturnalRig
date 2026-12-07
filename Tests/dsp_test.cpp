// Nocturnal Rig - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// DSP-only checks, no JUCE:  g++ -std=c++17 -O2 -ISource Tests/dsp_test.cpp -o dsp_test && ./dsp_test
// A plucked-string "guitar" (Karplus-Strong, about 0.4 V peaks like a hot humbucker) is played
// through the pedal and amp at 4x 48 kHz.

#include "RigEngine.h"
#include <complex>
#include <cstdio>
#include <vector>

namespace
{
    int failures = 0, checks = 0;
    void check (bool ok, const char* what, double v = 0)
    {
        ++checks; if (! ok) ++failures;
        std::printf ("%s  %-60s %.3f\n", ok ? "ok  " : "FAIL", what, v);
    }
    constexpr double base = 48000.0, fs = 192000.0;

    // Karplus-Strong pluck at 'hz', repeating every 'every' seconds (palm-mute style if short)
    std::vector<float> guitar (double seconds, double hz, double every, float peak = 0.4f, unsigned seed = 7)
    {
        std::vector<float> out (size_t (seconds * fs), 0.0f);
        const int period = int (fs / hz);
        std::vector<float> line (static_cast<size_t> (period));
        unsigned r = seed;
        auto rnd = [&] { r = r * 1664525u + 1013904223u; return float ((r >> 9) & 0xffff) / 32768.0f - 1.0f; };
        const size_t step = size_t (every * fs);
        int idx = 0;
        for (size_t i = 0; i < out.size(); ++i)
        {
            if (i % step == 0) for (auto& v : line) v = rnd();
            const int nx = (idx + 1) % period;
            const float y = 0.5f * (line[size_t (idx)] + line[size_t (nx)]) * 0.996f;
            line[size_t (idx)] = y; idx = nx;
            out[i] = y;
        }
        float pk = 0; for (float v : out) pk = std::max (pk, std::abs (v));
        for (auto& v : out) v *= peak / pk;
        return out;
    }

    float rmsDb (const std::vector<float>& v, size_t from = 0)
    {
        double e = 0; for (size_t i = from; i < v.size(); ++i) e += double (v[i]) * v[i];
        return rig::gainToDb (float (std::sqrt (e / double (v.size() - from))));
    }

    // magnitude (dB) of a filter at f, by running a sine through it
    template <typename F> float respDb (F&& process, double f, double rate)
    {
        double peakIn = 0, peakOut = 0;
        const int n = int (rate * 0.25);
        for (int i = 0; i < n; ++i)
        {
            const float x = float (std::sin (2 * rig::pi * f * i / rate));
            const float y = process (x);
            if (i > n / 2) { peakIn = std::max (peakIn, double (std::abs (x))); peakOut = std::max (peakOut, double (std::abs (y))); }
        }
        return rig::gainToDb (float (peakOut / peakIn));
    }

    struct Run { float outRmsDb, outPeak; bool finite; };
    Run play (const rig::Settings& s, const std::vector<float>& in, std::vector<float>* copy = nullptr)
    {
        rig::Rig r; r.prepare (fs); r.setSettings (s);
        std::vector<float> x (in);
        for (size_t o = 0; o < x.size(); o += 256) r.process (x.data() + o, int (std::min<size_t> (256, x.size() - o)));
        bool fin = true; float pk = 0; for (float v : x) { fin = fin && std::isfinite (v); pk = std::max (pk, std::abs (v)); }
        if (copy) *copy = x;
        return { rmsDb (x, size_t (0.2 * fs)), pk, fin };
    }

    // distortion of a 110 Hz sine: harmonic energy relative to the fundamental, dB
    float thdDb (const rig::Settings& s, float volts = 0.2f)
    {
        std::vector<float> x (size_t (fs * 0.6));
        for (size_t i = 0; i < x.size(); ++i) x[i] = volts * float (std::sin (2 * rig::pi * 110.0 * double (i) / fs));
        std::vector<float> y; play (s, x, &y);
        const size_t from = size_t (fs * 0.3), n = size_t (fs * 0.25);   // whole cycles of 110 Hz
        double re = 0, im = 0, tot = 0;
        for (size_t i = from; i < from + n; ++i)
        {
            const double ph = 2 * rig::pi * 110.0 * double (i) / fs;
            re += y[i] * std::cos (ph); im += y[i] * std::sin (ph); tot += double (y[i]) * y[i];
        }
        const double fund = 2.0 * (re * re + im * im) / double (n);
        return rig::gainToDb (float (std::sqrt (std::max (tot - fund, 1e-15) / std::max (fund, 1e-15))));
    }
}

int main()
{
    // ---- tone stack: classic mid scoop, knobs do what they say
    {
        auto resp = [] (double lo, double mi, double hi, double f)
        {
            rig::ToneStack t; t.set (lo, mi, hi, base);
            return respDb ([&] (float x) { return t.process (x); }, f, base);
        };
        const float l = resp (5, 5, 5, 100), m = resp (5, 5, 5, 500), h = resp (5, 5, 5, 4000);
        std::printf ("tone stack @5/5/5: 100 Hz %.1f  500 Hz %.1f  4 kHz %.1f dB\n", l, m, h);
        check (m < l && m < h, "tone stack scoops the mids at noon", (l + h) / 2 - m);
        check (resp (10, 5, 5, 80) > resp (0, 5, 5, 80) + 4, "LOW knob raises the bass", resp (10, 5, 5, 80) - resp (0, 5, 5, 80));
        check (resp (5, 10, 5, 600) > resp (5, 0, 5, 600) + 4, "MID knob raises the mids", resp (5, 10, 5, 600) - resp (5, 0, 5, 600));
        check (resp (5, 5, 10, 5000) > resp (5, 5, 0, 5000) + 6, "HIGH knob raises the treble", resp (5, 5, 10, 5000) - resp (5, 5, 0, 5000));
    }

    const auto chug = guitar (3.0, 61.7, 0.125, 0.4f);   // drop-B palm-mute 16ths
    const auto open = guitar (3.0, 82.4, 1.0, 0.4f);     // ringing low E

    // ---- 808 as a boost: drive 0, level 10 -> cuts the lows, lifts the mids (measured on the pedal alone: amp clean-ish)
    {
        rig::Settings s; s.channel = 0; s.rhPre = 0.0f; s.gateOn = false; s.rhPost = 5;
        s.low = 5; s.mid = 5; s.high = 5; s.resonance = 0; s.presence = 0;
        s.odOn = false;
        auto run = [&] (double f)
        {
            rig::Rig r; r.prepare (fs); r.setSettings (s);
            return respDb ([&] (float x) { float v = x * 0.05f; r.process (&v, 1); return v; }, f, fs);
        };
        const float off80 = run (80), off1k = run (1000);
        s.odOn = true; s.odDrive = 0; s.odLevel = 10; s.odTone = 5;
        const float on80 = run (80), on1k = run (1000);
        std::printf ("Miasma Drive boost: 80 Hz %+.1f dB, 1 kHz %+.1f dB\n", on80 - off80, on1k - off1k);
        check (on1k - off1k > (on80 - off80) + 3, "Miasma Drive boost tightens: more gain at 1 kHz than at 80 Hz", (on1k - off1k) - (on80 - off80));
    }

    // ---- every channel / setting stays finite and in a sane level range
    {
        rig::Settings s;
        const auto r = play (s, chug);
        std::printf ("default (lead, Miasma Drive boost): out %.1f dBFS rms, peak %.2f\n", r.outRmsDb, r.outPeak);
        check (r.finite && r.outPeak <= 1.0f && r.outRmsDb > -30 && r.outRmsDb < -6, "lead + boost: level sensible (dBFS rms)", r.outRmsDb);
        s.channel = 0; s.rhPre = 3; const auto c = play (s, open);
        check (c.finite && c.outRmsDb > -40, "rhythm clean-ish: finite and audible", c.outRmsDb);
        s.rhCrunch = true; s.rhBright = true; const auto cr = play (s, open);
        check (cr.finite, "rhythm crunch + bright: finite", cr.outRmsDb);
        rig::Settings x; x.ldPre = 10; x.ldPost = 10; x.odDrive = 10; x.low = 10; x.mid = 10; x.high = 10; x.resonance = 10; x.presence = 10; x.inputDb = 12;
        const auto e = play (x, chug);
        check (e.finite && e.outPeak <= 1.0f, "everything at 10: finite and under 0 dBFS", e.outPeak);
    }

    // ---- gain structure: lead > crunch > rhythm, and PRE raises the distortion
    {
        rig::Settings s; s.odOn = false; s.gateOn = false;
        s.channel = 0; s.rhPre = 3; const float clean = thdDb (s);
        // compare channels on a quiet 20 mV note (a loud one squares every channel off)
        s.channel = 0; s.rhPre = 6; const float rq = thdDb (s, 0.02f);
        s.rhCrunch = true; const float cq = thdDb (s, 0.02f);
        s.channel = 1; s.ldPre = 6; const float lq = thdDb (s, 0.02f);
        std::printf ("distortion of a quiet 110 Hz sine (harmonics vs fundamental): rhythm %.1f  crunch %.1f  lead %.1f dB\n", rq, cq, lq);
        check (lq > cq && cq > rq, "gain order: lead > crunch > rhythm", lq - rq);
        check (clean < -10, "rhythm at PRE 3 is fairly clean (THD dB)", clean);
        s.ldPre = 1; const float lo = thdDb (s); s.ldPre = 8; const float hi = thdDb (s);
        check (hi > lo + 3, "lead PRE raises the distortion", hi - lo);
    }

    // ---- low end with / without the boost (printed, not checked)
    {
        std::vector<float> a, b;
        rig::Settings s; s.gateOn = false;
        s.odOn = false; play (s, chug, &a);
        s.odOn = true; play (s, chug, &b);
        auto lowRatio = [] (const std::vector<float>& v)
        {
            rig::Biquad lp; lp.lowpass (120, 0.7, fs);
            double e = 0, l = 0; for (float x : v) { e += x * x; const float y = lp.process (x); l += y * y; } return rig::gainToDb (float (std::sqrt (l / e)));
        };
        // information only: the amp's 2 nF coupling already removes most lows before the clipping stages
        std::printf ("low (<120 Hz) share of output: no boost %.1f dB, boost %.1f dB\n", lowRatio (a), lowRatio (b));
    }

    // ---- gate: silence between notes stays silent, notes pass
    {
        std::vector<float> in (size_t (2.0 * fs), 0.0f);
        unsigned r = 3; for (auto& v : in) { r = r * 1664525u + 1013904223u; v = (float ((r >> 9) & 0xffff) / 32768.0f - 1.0f) * 0.0003f; }   // -70 dB hiss
        const auto note = guitar (0.5, 82.4, 1.0, 0.4f);
        for (size_t i = 0; i < note.size(); ++i) in[i] += note[i];
        rig::Settings s; std::vector<float> out; play (s, in, &out);
        const float tail = rmsDb (std::vector<float> (out.begin() + long (1.4 * fs), out.end()));
        const float head = rmsDb (std::vector<float> (out.begin() + long (0.05 * fs), out.begin() + long (0.3 * fs)));
        s.gateOn = false; std::vector<float> open2; play (s, in, &open2);
        const float tailOpen = rmsDb (std::vector<float> (open2.begin() + long (1.4 * fs), open2.end()));
        std::printf ("gate: note %.1f dB, hiss tail %.1f dB (gate off: %.1f dB)\n", head, tail, tailOpen);
        check (tail < tailOpen - 30 && head > -30, "gate silences the hiss between notes, keeps the note", tailOpen - tail);
    }

    // ---- tuner: E2, A2, low B and a sharp G3
    {
        for (double f : { 82.41, 110.0, 61.74, 197.0 })
        {
            rig::Tuner t; t.prepare (base);
            std::vector<float> x (size_t (base * 0.6));
            for (size_t i = 0; i < x.size(); ++i)
                x[i] = 0.3f * float (std::sin (2 * rig::pi * f * i / base) + 0.5 * std::sin (4 * rig::pi * f * i / base) + 0.3 * std::sin (6 * rig::pi * f * i / base));
            t.push (x.data(), int (x.size()));
            int midi; float cents; rig::noteFor (t.frequency(), midi, cents);
            int midiT; float centsT; rig::noteFor (float (f), midiT, centsT);
            char label[80]; std::snprintf (label, sizeof label, "tuner reads %.2f Hz (cents error)", f);
            check (midi == midiT && std::abs (cents - centsT) < 3.0f, label, cents - centsT);
        }
    }


    // ---- no octave-up "doubling": the lead channel must not rectify mid / high notes
    {
        const float osr = 192000.0f;
        for (double f0 : { 329.63, 659.26, 1318.5 })
        {
            rig::Rig rg; rg.prepare (osr);
            rig::Settings st; st.gateOn = false; st.channel = 1; st.ldPre = 9.0f; st.odOn = true; st.odDrive = 3.0f;
            rg.setSettings (st);
            std::vector<float> x (static_cast<size_t> (osr * 0.5f));
            for (size_t i = 0; i < x.size(); ++i) x[i] = float (0.4 * std::sin (2 * rig::pi * f0 * double (i) / osr));
            rg.process (x.data(), int (x.size()));
            auto harm = [&] (int k)
            {
                const size_t start = x.size() / 3, m = x.size() - start; std::complex<double> acc = 0;
                for (size_t i = 0; i < m; ++i)
                    acc += double (x[start + i]) * (0.5 - 0.5 * std::cos (2 * rig::pi * double (i) / double (m))) * std::polar (1.0, -2 * rig::pi * k * f0 * double (i) / osr);
                return std::abs (acc);
            };
            const double h2 = 20 * std::log10 (harm (2) / harm (1));
            char label[96]; std::snprintf (label, sizeof label, "lead PRE 9 at %.0f Hz: octave (H2) well below the note (dB)", f0);
            check (h2 < -6.0, label, h2);
        }
    }

    std::printf ("\n%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
