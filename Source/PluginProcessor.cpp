// Nocturnal Rig - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
    struct IrData { const char* data; int size; float trim; const char* credit; };
    // Bundled cab IRs (Guitarix, GPL-3.0-or-later). trim: level match between cabs (Tests/plugin_tests.cpp).
    IrData irFor (int cab)
    {
        switch (cab)
        {
            case 0: return { BinaryData::Guitarix4x12_wav, BinaryData::Guitarix4x12_wavSize, 1.0f, "4x12 - Guitarix (GPL)" };
            case 1: return { BinaryData::GuitarixMesa4x12_wav, BinaryData::GuitarixMesa4x12_wavSize, 1.0f, "Mesa 4x12 - Guitarix (GPL)" };
            case 2: return { BinaryData::GuitarixHighGain_wav, BinaryData::GuitarixHighGain_wavSize, 1.0f, "High Gain - Guitarix (GPL)" };
            case 3: return { BinaryData::Guitarix2x12_wav, BinaryData::Guitarix2x12_wavSize, 1.17f, "2x12 - Guitarix (GPL)" };
            case 4: return { BinaryData::GuitarixMarshall_wav, BinaryData::GuitarixMarshall_wavSize, 1.12f, "Brit 4x12 - Guitarix (GPL)" };
            default: return { nullptr, 0, 1.0f, "" };
        }
    }

    juce::AudioParameterFloatAttributes attrs (Params::Unit u)
    {
        auto a = juce::AudioParameterFloatAttributes();
        if (u == Params::Unit::Db)
            return a.withLabel ("dB")
                .withStringFromValueFunction ([] (float v, int) { return (v > 0 ? "+" : "") + juce::String (v, 1) + " dB"; })
                .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue(); });
        return a.withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1); })
                .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue(); });
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout NocturnalAudioProcessor::createLayout()
{
    using U = Params::Unit;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& s : Params::specs)
    {
        const juce::ParameterID pid { s.id, 1 };
        if (s.unit == U::Toggle)
            layout.add (std::make_unique<juce::AudioParameterBool> (pid, s.name, s.def >= 0.5f));
        else if (s.unit == U::Choice)
            layout.add (std::make_unique<juce::AudioParameterChoice> (pid, s.name, juce::StringArray::fromTokens (s.choices, "|", ""), int (s.def)));
        else
            layout.add (std::make_unique<juce::AudioParameterFloat> (pid, s.name, juce::NormalisableRange<float> (s.min, s.max), s.def, attrs (s.unit)));
    }
    return layout;
}

int NocturnalAudioProcessor::paramIndexForId (const juce::String& id)
{
    for (int i = 0; i < Params::numParams; ++i)
        if (id == Params::specs[i].id) return i;
    return -1;
}

NocturnalAudioProcessor::NocturnalAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::mono(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "NOCTURNAL_RIG", createLayout())
{
    for (int i = 0; i < Params::numParams; ++i)
    {
        raw[size_t (i)] = apvts.getRawParameterValue (Params::specs[i].id);
        paramList[size_t (i)] = apvts.getParameter (Params::specs[i].id);
    }
    for (auto& c : ccToParam) c.store (-1);
    auto f = [] (const char* id) { const int i = paramIndexForId (id); jassert (i >= 0); return i; };
    ix = { f ("in_trim"), f ("gate_on"), f ("gate_thresh"), f ("od_on"), f ("od_drive"), f ("od_tone"), f ("od_level"),
           f ("amp_channel"), f ("rh_pre"), f ("rh_bright"), f ("rh_crunch"), f ("rh_post"), f ("ld_pre"), f ("ld_post"),
           f ("eq_low"), f ("eq_mid"), f ("eq_high"), f ("pa_res"), f ("pa_pres"), f ("cab_type"), f ("out_level"), f ("tuner_mute") };

    presets.getIrPath = [this] { return userIrPath; };
    presets.setIrPath = [this] (const juce::String& p) { if (juce::File (p).existsAsFile()) { userIrPath = p; loadedCab.store (-1); triggerAsyncUpdate(); } };
}

NocturnalAudioProcessor::~NocturnalAudioProcessor() { cancelPendingUpdate(); }

bool NocturnalAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    const bool inOk = in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
    const bool outOk = out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
    return inOk && outOk;
}

void NocturnalAudioProcessor::prepareToPlay (double sr, int block)
{
    sampleRateHz = sr;
    maxBlock = juce::jmax (64, block);
    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (1, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    oversampler->initProcessing (size_t (maxBlock));
    oversampler->reset();
    setLatencySamples (juce::roundToInt (oversampler->getLatencyInSamples()));
    mono.setSize (1, maxBlock, false, true, true);
    engine.prepare (sr * osFactor);
    engine.setSettings (currentSettings());
    modelledCab.prepare (sr);
    tuner.prepare (sr);
    convolution.prepare ({ sr, juce::uint32 (maxBlock), 1 });
    convolution.reset();
    outGain.reset (sr, 0.03);
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pv (ix.out)));
    loadedCab.store (-1);
    wantedCab.store (int (pv (ix.cab)));
    if (juce::MessageManager::getInstanceWithoutCreating() != nullptr && juce::MessageManager::getInstance()->isThisTheMessageThread())
        handleAsyncUpdate();
    else
        triggerAsyncUpdate();
}

rig::Settings NocturnalAudioProcessor::currentSettings() const
{
    rig::Settings s;
    s.inputDb = pv (ix.inTrim);
    s.gateOn = pv (ix.gateOn) >= 0.5f; s.gateThreshDb = pv (ix.gateThresh);
    s.odOn = pv (ix.odOn) >= 0.5f; s.odDrive = pv (ix.odDrive); s.odTone = pv (ix.odTone); s.odLevel = pv (ix.odLevel);
    s.channel = pv (ix.channel) >= 0.5f ? 1 : 0;
    s.rhPre = pv (ix.rhPre); s.rhBright = pv (ix.rhBright) >= 0.5f; s.rhCrunch = pv (ix.rhCrunch) >= 0.5f; s.rhPost = pv (ix.rhPost);
    s.ldPre = pv (ix.ldPre); s.ldPost = pv (ix.ldPost);
    s.low = pv (ix.low); s.mid = pv (ix.mid); s.high = pv (ix.high); s.resonance = pv (ix.res); s.presence = pv (ix.pres);
    s.mute = pv (ix.tunerMute) >= 0.5f;
    return s;
}

// ---- cabinet IR loading (message thread)
juce::String NocturnalAudioProcessor::irCredit (int cab) { return irFor (cab).credit; }

void NocturnalAudioProcessor::loadCabIr (int cab)
{
    if (cab == Params::cabUser)
    {
        const juce::File f (userIrPath);
        if (f.existsAsFile())
        {
            convolution.loadImpulseResponse (f, juce::dsp::Convolution::Stereo::no, juce::dsp::Convolution::Trim::yes,
                                             size_t (sampleRateHz * 2.0), juce::dsp::Convolution::Normalise::yes);
            cabTrim.store (1.0f);
        }
    }
    else if (auto ir = irFor (cab); ir.data != nullptr)
    {
        convolution.loadImpulseResponse (ir.data, size_t (ir.size), juce::dsp::Convolution::Stereo::no,
                                         juce::dsp::Convolution::Trim::yes, 0, juce::dsp::Convolution::Normalise::yes);
        cabTrim.store (ir.trim);
    }
    loadedCab.store (cab);
}

void NocturnalAudioProcessor::handleAsyncUpdate()
{
    const int want = wantedCab.load();
    if (want != loadedCab.load()) loadCabIr (want);
}

bool NocturnalAudioProcessor::loadUserIr (const juce::File& f)
{
    if (! f.existsAsFile()) return false;
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (f));
    if (reader == nullptr || reader->lengthInSamples < 8) return false;
    userIrPath = f.getFullPathName();
    loadedCab.store (-1);
    if (auto* p = apvts.getParameter ("cab_type"))
        p->setValueNotifyingHost (p->convertTo0to1 (float (Params::cabUser)));
    wantedCab.store (Params::cabUser);
    handleAsyncUpdate();
    return true;
}

// ---- audio
void NocturnalAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isController()) handleController (m.getControllerNumber(), m.getControllerValue());
    }
    midi.clear();

    const int cab = int (pv (ix.cab));
    if (cab != wantedCab.load()) { wantedCab.store (cab); triggerAsyncUpdate(); }

    const int total = buffer.getNumSamples();
    for (int start = 0; start < total; start += maxBlock)
        processChunk (buffer, start, juce::jmin (maxBlock, total - start));
}

void NocturnalAudioProcessor::processChunk (juce::AudioBuffer<float>& buffer, int start, int n)
{
    engine.setSettings (currentSettings());
    const int inCh = getTotalNumInputChannels(), outCh = getTotalNumOutputChannels();
    float* x = mono.getWritePointer (0);
    if (inCh > 0) juce::FloatVectorOperations::copy (x, buffer.getReadPointer (0, start), n);
    else juce::FloatVectorOperations::clear (x, n);

    if (tuner.push (x, n)) tunerHz.store (tuner.frequency(), std::memory_order_relaxed);

    juce::dsp::AudioBlock<float> block (mono.getArrayOfWritePointers(), 1, size_t (n));
    auto up = oversampler->processSamplesUp (block);
    const auto st = engine.process (up.getChannelPointer (0), int (up.getNumSamples()));
    oversampler->processSamplesDown (block);

    const int cab = int (pv (ix.cab));
    constexpr float cabMakeup = 4.5f;   // ~ +13 dB: normalised IRs come out quiet
    if (cab == Params::cabModelled)
        for (int i = 0; i < n; ++i) x[i] = modelledCab.process (x[i]) * cabMakeup;
    else if (cab != Params::cabOff && loadedCab.load() >= 0 && loadedCab.load() != Params::cabModelled)
    {
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        convolution.process (ctx);
        juce::FloatVectorOperations::multiply (x, cabTrim.load() * cabMakeup, n);
    }

    outGain.setTargetValue (juce::Decibels::decibelsToGain (pv (ix.out)));
    float pk = 0;
    for (int i = 0; i < n; ++i)
    {
        float y = x[i] * outGain.getNextValue();
        const float a = std::abs (y);
        if (a > 0.8f) y = std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f), y);   // safety: never over 0 dBFS
        x[i] = y;
        pk = juce::jmax (pk, a);
    }

    for (int ch = 0; ch < outCh; ++ch) juce::FloatVectorOperations::copy (buffer.getWritePointer (ch, start), x, n);
    for (int ch = outCh; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, start, n);

    inMeter.store (juce::jmax (st.inPeak, inMeter.load (std::memory_order_relaxed) * 0.9f), std::memory_order_relaxed);
    outMeter.store (juce::jmax (pk, outMeter.load (std::memory_order_relaxed) * 0.9f), std::memory_order_relaxed);
    gateOpen.store (st.gateOpen, std::memory_order_relaxed);
}

// ---- MIDI CC learn
void NocturnalAudioProcessor::handleController (int cc, int value)
{
    if (cc < 0 || cc >= numCcs) return;
    const int armed = learnCcParam.exchange (-1);
    if (armed >= 0 && armed < Params::numParams)
    {
        for (auto& c : ccToParam) if (c.load() == armed) c.store (-1);
        ccToParam[size_t (cc)].store (armed);
        lastLearnedCc.store (cc);
        ccLearnCount.fetch_add (1);
    }
    const int idx = ccToParam[size_t (cc)].load();
    if (idx >= 0 && idx < Params::numParams) paramList[size_t (idx)]->setValueNotifyingHost (float (value) / 127.0f);
}
int NocturnalAudioProcessor::ccForParam (int p) const { for (int cc = 0; cc < numCcs; ++cc) if (ccToParam[size_t (cc)].load() == p) return cc; return -1; }
void NocturnalAudioProcessor::clearCcForParam (int p) { for (auto& c : ccToParam) if (c.load() == p) c.store (-1); }
void NocturnalAudioProcessor::clearAllCcs() { for (auto& c : ccToParam) c.store (-1); }

juce::String NocturnalAudioProcessor::ccMapToString() const
{
    juce::StringArray items;
    for (int cc = 0; cc < numCcs; ++cc)
        if (const int i = ccToParam[size_t (cc)].load(); i >= 0 && i < Params::numParams) items.add (juce::String (cc) + "=" + Params::specs[i].id);
    return items.joinIntoString (",");
}
void NocturnalAudioProcessor::ccMapFromString (const juce::String& t)
{
    clearAllCcs();
    for (const auto& item : juce::StringArray::fromTokens (t, ",", ""))
    {
        const int cc = item.upToFirstOccurrenceOf ("=", false, false).getIntValue();
        const int i = paramIndexForId (item.fromFirstOccurrenceOf ("=", false, false));
        if (item.containsChar ('=') && cc >= 0 && cc < numCcs && i >= 0) ccToParam[size_t (cc)].store (i);
    }
}

// ---- state
juce::AudioProcessorEditor* NocturnalAudioProcessor::createEditor() { return new NocturnalAudioProcessorEditor (*this); }

void NocturnalAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    juce::ValueTree extra ("NocturnalExtra");
    extra.setProperty ("ccMap", ccMapToString(), nullptr);
    extra.setProperty ("uiScale", uiScale, nullptr);
    extra.setProperty ("presetName", presets.getCurrentName(), nullptr);
    extra.setProperty ("presetModified", presets.isModified(), nullptr);
    extra.setProperty ("irPath", userIrPath, nullptr);
    state.removeChild (state.getChildWithName ("NocturnalExtra"), nullptr);
    state.appendChild (extra, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void NocturnalAudioProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto state = juce::ValueTree::fromXml (*xml);
    const auto extra = state.getChildWithName ("NocturnalExtra");
    state.removeChild (extra, nullptr);
    apvts.replaceState (state);
    if (extra.isValid())
    {
        ccMapFromString (extra.getProperty ("ccMap").toString());
        uiScale = juce::jlimit (0.5f, 1.5f, float (extra.getProperty ("uiScale", 0.85f)));
        presets.restoreSession (extra.getProperty ("presetName").toString(), bool (extra.getProperty ("presetModified", false)));
        userIrPath = extra.getProperty ("irPath").toString();
    }
    loadedCab.store (-1);
    wantedCab.store (int (pv (ix.cab)));
    triggerAsyncUpdate();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NocturnalAudioProcessor(); }
