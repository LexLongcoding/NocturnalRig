// Nocturnal Rig - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "RigEngine.h"
#include "Parameters.h"
#include "PresetManager.h"
#include <array>
#include <atomic>

class NocturnalAudioProcessor : public juce::AudioProcessor,
                               private juce::AsyncUpdater
{
public:
    NocturnalAudioProcessor();
    ~NocturnalAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Nocturnal Rig"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Nocturnal Rig"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets { apvts };
    static int paramIndexForId (const juce::String&);
    rig::Settings currentSettings() const;

    // ---- cab IR (message thread)
    bool loadUserIr (const juce::File&);          // also selects CABINET = USER IR
    juce::String getUserIrPath() const { return userIrPath; }
    juce::String getUserIrName() const { return juce::File (userIrPath).getFileNameWithoutExtension(); }
    static juce::String irCredit (int cab);

    // ---- metering / tuner (audio thread writes)
    float getInMeter() const  { return inMeter.load (std::memory_order_relaxed); }
    float getOutMeter() const { return outMeter.load (std::memory_order_relaxed); }
    bool  isGateOpen() const  { return gateOpen.load (std::memory_order_relaxed); }
    float getTunerHz() const  { return tunerHz.load (std::memory_order_relaxed); }

    // ---- MIDI CC learn (same as Bassline YF-21 / X-9)
    void armCcLearn (int p)          { learnCcParam.store (p); }
    int  getArmedCcParam() const     { return learnCcParam.load(); }
    int  getCcLearnCount() const     { return ccLearnCount.load(); }
    int  getLastLearnedCc() const    { return lastLearnedCc.load(); }
    int  ccForParam (int p) const;
    void clearCcForParam (int p);
    void clearAllCcs();

    float uiScale = 0.85f;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float pv (int i) const { return raw[static_cast<size_t> (i)]->load(); }
    void processChunk (juce::AudioBuffer<float>&, int start, int n);
    void handleController (int cc, int value);
    void handleAsyncUpdate() override;            // loads the selected IR off the audio thread
    void loadCabIr (int cab);
    juce::String ccMapToString() const;
    void ccMapFromString (const juce::String&);

    static constexpr int numCcs = 120;
    std::array<std::atomic<float>*, static_cast<size_t> (Params::numParams)> raw {};
    std::array<juce::RangedAudioParameter*, static_cast<size_t> (Params::numParams)> paramList {};
    struct Ix
    {
        int inTrim, gateOn, gateThresh, odOn, odDrive, odTone, odLevel, channel, rhPre, rhBright, rhCrunch, rhPost,
            ldPre, ldPost, low, mid, high, res, pres, cab, out, tunerMute;
    } ix {};

    rig::Rig engine;
    rig::ModelledCab modelledCab;
    rig::Tuner tuner;
    juce::dsp::Convolution convolution;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::AudioBuffer<float> mono;
    juce::SmoothedValue<float> outGain;
    static constexpr int osFactor = 4;
    int maxBlock = 512;
    double sampleRateHz = 48000.0;
    std::atomic<int> loadedCab { -1 }, wantedCab { 0 };
    std::atomic<float> cabTrim { 1.0f };
    juce::String userIrPath;

    std::atomic<float> inMeter { 0 }, outMeter { 0 }, tunerHz { 0 };
    std::atomic<bool> gateOpen { false };
    std::atomic<int> learnCcParam { -1 }, ccLearnCount { 0 }, lastLearnedCc { -1 };
    std::array<std::atomic<int>, numCcs> ccToParam;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NocturnalAudioProcessor)
};
