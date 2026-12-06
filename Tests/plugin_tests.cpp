// Nocturnal Rig - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Plugin-level tests: every preset, every bundled cab, user IR loading, tuner mute, preset
// import / export, state round trip, MIDI CC learn, mono/stereo, and editor screenshots.
// Usage: NocturnalTests <output folder>

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "FactoryPresets.h"
#include <cstdio>

namespace
{
    int failures = 0, checks = 0;
    void check (bool ok, const juce::String& what)
    {
        ++checks; if (! ok) ++failures;
        std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8());
    }
    constexpr double fs = 48000.0;
    constexpr int block = 256;

    // plucked palm-mute 16ths on low B (Karplus-Strong), ~0.4 V peaks
    struct Guitar
    {
        std::vector<float> line; int idx = 0; long n = 0; unsigned r = 7; double hz = 61.74;
        float next()
        {
            const int period = int (fs / hz);
            if (line.empty()) line.resize (size_t (period));
            if (n % long (fs * 0.125) == 0) for (auto& v : line) { r = r * 1664525u + 1013904223u; v = float ((r >> 9) & 0xffff) / 32768.0f - 1.0f; }
            ++n;
            const int nx = (idx + 1) % period;
            const float y = 0.5f * (line[size_t (idx)] + line[size_t (nx)]) * 0.995f;
            line[size_t (idx)] = y; idx = nx;
            return y * 0.4f;
        }
    };

    struct Stats { double rmsDb = -200; float peak = 0; bool finite = true; };
    Stats render (NocturnalAudioProcessor& p, double seconds, int outCh = 2, bool skipFirst = true)
    {
        juce::AudioBuffer<float> buf (juce::jmax (1, outCh), block);
        juce::MidiBuffer midi;
        Guitar g;
        Stats s; double e = 0; long n = 0;
        const int blocks = int (seconds * fs / block);
        for (int b = 0; b < blocks; ++b)
        {
            buf.clear();
            for (int i = 0; i < block; ++i) buf.setSample (0, i, g.next());
            p.processBlock (buf, midi);
            if (skipFirst && b < blocks / 4) continue;
            for (int i = 0; i < block; ++i)
            {
                const float y = buf.getSample (outCh - 1, i);
                s.finite = s.finite && std::isfinite (y);
                s.peak = juce::jmax (s.peak, std::abs (y)); e += double (y) * y; ++n;
            }
        }
        s.rmsDb = 10.0 * std::log10 (std::max (e / double (std::max (n, 1L)), 1e-20));
        return s;
    }

    std::unique_ptr<NocturnalAudioProcessor> make (int inCh = 1, int outCh = 2)
    {
        auto p = std::make_unique<NocturnalAudioProcessor>();
        auto layout = p->getBusesLayout();
        layout.inputBuses.getReference (0) = juce::AudioChannelSet::canonicalChannelSet (inCh);
        layout.outputBuses.getReference (0) = juce::AudioChannelSet::canonicalChannelSet (outCh);
        p->setBusesLayout (layout);
        p->prepareToPlay (fs, block);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (200);   // let the IR load
        return p;
    }
    void setParam (NocturnalAudioProcessor& p, const char* id, float v)
    {
        auto* prm = p.apvts.getParameter (id);
        prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    }
    void pump (int ms = 300) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }

    void snapshot (juce::Component& c, const juce::File& f)
    {
        auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File outDir = argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) : juce::File::getCurrentWorkingDirectory();
    outDir.createDirectory();

    // ---- basics
    {
        auto p = make();
        const auto s = render (*p, 2.0);
        check (s.finite && s.peak > 0.01f && s.peak <= 1.0f, "default rig renders (rms " + juce::String (s.rmsDb, 1) + " dBFS, peak " + juce::String (s.peak, 2) + ")");
        check (p->getLatencySamples() >= 0 && p->getLatencySamples() <= 8, "latency " + juce::String (p->getLatencySamples()) + " samples (< 0.2 ms)");
    }

    // ---- every preset: finite, under 0 dBFS, level-matched within +-2 dB of INIT
    {
        auto p = make();
        const auto& all = FactoryPresets::all();
        p->presets.refresh();
        double ref = 0;
        for (int i = 0; i < int (all.size()); ++i)
        {
            p->presets.load (i);
            pump (150);
            const auto s = render (*p, 2.0);
            if (i == 0) ref = s.rmsDb;
            const bool ok = s.finite && s.peak <= 1.0f && std::abs (s.rmsDb - ref) < 2.0;
            check (ok, juce::String ("preset ") + all[size_t (i)].name + ": " + juce::String (s.rmsDb, 1) + " dBFS rms (" +
                       juce::String (s.rmsDb - ref, 1) + " vs INIT), peak " + juce::String (s.peak, 2));
        }
    }

    // ---- every cabinet loads and makes sound; the bundled IRs are level-matched
    {
        auto p = make();
        const auto names = juce::StringArray::fromTokens (Params::cabChoices, "|", "");
        double ref = 0;
        for (int c = 0; c < Params::numCabs; ++c)
        {
            if (c == Params::cabUser) continue;
            setParam (*p, "cab_type", float (c));
            render (*p, 0.05); pump (300);
            const auto s = render (*p, 1.5);
            if (c == 0) ref = s.rmsDb;
            const bool matched = std::abs (s.rmsDb - ref) < 1.5;
            check (s.finite && s.peak > 0.005f && s.peak <= 1.0f && matched,
                   "cab " + names[c] + ": " + juce::String (s.rmsDb, 1) + " dBFS (" + juce::String (s.rmsDb - ref, 1) + ")");
        }
    }

    // ---- user IR: write a short IR file, load it, save it in a preset
    juce::File irFile = outDir.getChildFile ("test_ir.wav");
    {
        juce::AudioBuffer<float> ir (1, 480);
        ir.clear();
        for (int i = 0; i < 480; ++i) ir.setSample (0, i, float (std::exp (-i / 60.0) * std::sin (i * 0.3)));
        irFile.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (irFile), fs, 1, 24, {}, 0));
        w->writeFromAudioSampleBuffer (ir, 0, 480);
        w.reset();
        auto p = make();
        const bool loaded = p->loadUserIr (irFile);
        pump (400);
        const auto s = render (*p, 1.0);
        check (loaded && int (p->apvts.getRawParameterValue ("cab_type")->load()) == Params::cabUser && s.finite && s.peak > 0.001f,
               "user IR loads and plays (" + p->getUserIrName() + ")");
        const auto exported = outDir.getChildFile ("test_preset.nocturnal");
        setParam (*p, "ld_pre", 7.3f);
        check (p->presets.exportToFile (exported), "preset exports to a file");
        auto q = make();
        check (q->presets.importFromFile (exported) && std::abs (q->apvts.getRawParameterValue ("ld_pre")->load() - 7.3f) < 0.01f
                   && q->getUserIrPath() == irFile.getFullPathName(),
               "preset imports from a file, with its IR path");
    }

    // ---- tuner + mute
    {
        auto p = make();
        juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi;
        double ph = 0;
        for (int b = 0; b < 200; ++b)
        {
            for (int i = 0; i < block; ++i) { buf.setSample (0, i, 0.3f * float (std::sin (ph))); ph += 2 * juce::MathConstants<double>::pi * 110.0 / fs; }
            p->processBlock (buf, midi);
        }
        check (std::abs (p->getTunerHz() - 110.0f) < 0.3f, "tuner reads A2 = " + juce::String (p->getTunerHz(), 2) + " Hz");
        setParam (*p, "tuner_mute", 1.0f);
        const auto s = render (*p, 0.5);
        check (s.peak < 1e-4f, "TUNE mute silences the output");
    }

    // ---- layouts
    {
        auto st = make (2, 2); check (render (*st, 0.5).finite, "stereo in / stereo out");
        auto mo = make (1, 1); check (render (*mo, 0.5, 1).finite, "mono in / mono out");
    }

    // ---- CC learn + state round trip
    {
        auto p = make();
        const int idx = NocturnalAudioProcessor::paramIndexForId ("ld_pre");
        p->armCcLearn (idx);
        juce::AudioBuffer<float> buf (2, block); buf.clear();
        juce::MidiBuffer midi; midi.addEvent (juce::MidiMessage::controllerEvent (1, 20, 127), 0);
        p->processBlock (buf, midi);
        check (p->ccForParam (idx) == 20 && p->apvts.getRawParameterValue ("ld_pre")->load() > 9.9f, "CC 20 learned for LEAD PRE");
        p->presets.load (1);
        setParam (*p, "eq_mid", 3.3f);
        juce::MemoryBlock mb; p->getStateInformation (mb);
        auto q = make(); q->setStateInformation (mb.getData(), int (mb.getSize()));
        check (std::abs (q->apvts.getRawParameterValue ("eq_mid")->load() - 3.3f) < 0.01f && q->ccForParam (idx) == 20
                   && q->presets.getCurrentName() == p->presets.getCurrentName() && q->presets.isModified(),
               "state round trip (params, CC map, preset name + modified)");
    }

    // ---- demo: a melodeath-style riff through DAHLIA RHYTHM, written as a WAV
    {
        auto p = make();
        p->presets.refresh(); p->presets.load (1); pump (300);
        const double len = 8.0;
        juce::AudioBuffer<float> out (2, int (len * fs)); out.clear();
        // riff: low-B gallop, then a tremolo-picked line (E minor-ish), Karplus-Strong strings
        struct Str { std::vector<float> line; int idx = 0; float amp = 0; };
        Str st; unsigned r = 11;
        auto pluck = [&] (double hz, float a) { st.line.assign (size_t (fs / hz), 0.0f); for (auto& v : st.line) { r = r * 1664525u + 1013904223u; v = float ((r >> 9) & 0xffff) / 32768.0f - 1.0f; } st.idx = 0; st.amp = a; };
        const double sixteenth = 60.0 / 190.0 / 4.0;
        const double lineNotes[] = { 246.9, 261.6, 293.7, 329.6, 293.7, 261.6, 246.9, 220.0 };
        juce::AudioBuffer<float> blockBuf (2, block); juce::MidiBuffer midi;
        int written = 0, step = -1; double tNext = 0;
        while (written < out.getNumSamples())
        {
            for (int i = 0; i < block; ++i)
            {
                const double t = double (written + i) / fs;
                if (t >= tNext)
                {
                    ++step; tNext += sixteenth;
                    if (t < 4.0) { const int ph = step % 4; if (ph != 1) pluck (61.74, ph == 0 ? 0.45f : 0.35f); }   // gallop
                    else pluck (lineNotes[(step / 2) % 8], 0.3f);                                                // tremolo line
                }
                float y = 0;
                if (! st.line.empty())
                {
                    const int n = int (st.line.size()), nx = (st.idx + 1) % n;
                    y = 0.5f * (st.line[size_t (st.idx)] + st.line[size_t (nx)]) * (t < 4.0 ? 0.985f : 0.997f);
                    st.line[size_t (st.idx)] = y; st.idx = nx;
                }
                blockBuf.setSample (0, i, y * st.amp);
                blockBuf.setSample (1, i, 0.0f);
            }
            p->processBlock (blockBuf, midi);
            const int nCopy = juce::jmin (block, out.getNumSamples() - written);
            for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, written, blockBuf, ch, 0, nCopy);
            written += nCopy;
        }
        const auto f = outDir.getChildFile ("demo_dahlia_rhythm.wav");
        f.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), fs, 2, 24, {}, 0));
        const bool ok = w != nullptr && w->writeFromAudioSampleBuffer (out, 0, out.getNumSamples());
        w.reset();
        check (ok && f.getSize() > 100000 && out.getMagnitude (0, out.getNumSamples()) <= 1.0f, "demo riff rendered: " + f.getFileName());
    }

    // ---- editor screenshots
    {
        auto p = make();
        p->uiScale = 1.0f;
        p->presets.refresh();
        p->presets.load (1);   // DAHLIA RHYTHM
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
        ed->setVisible (true);
        for (int i = 0; i < 30; ++i) { render (*p, 0.08, 2, false); pump (35); }
        snapshot (*ed, outDir.getChildFile ("editor.png"));
        check (ed->getWidth() == Theme::designWidth, "editor screenshot (" + juce::String (ed->getWidth()) + "x" + juce::String (ed->getHeight()) + ")");
        if (auto* e = dynamic_cast<NocturnalAudioProcessorEditor*> (ed.get()))
        {
            e->setLearnMode (true); pump (100);
            snapshot (*ed, outDir.getChildFile ("learn_mode.png"));
            e->setLearnMode (false);
        }
        setParam (*p, "amp_channel", 0.0f); setParam (*p, "od_on", 0.0f); setParam (*p, "rh_crunch", 1.0f);
        for (int i = 0; i < 10; ++i) { render (*p, 0.05, 2, false); pump (35); }
        snapshot (*ed, outDir.getChildFile ("editor_rhythm.png"));
        ed.reset();
    }

    std::printf ("\n%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
