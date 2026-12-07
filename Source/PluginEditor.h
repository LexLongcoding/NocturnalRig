// Nocturnal Rig - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "UI/Theme.h"
#include "UI/Widgets.h"
#include "UI/Stone.h"

// One scene on a fixed 1280x760 canvas (scaled to the window): a night cathedral, the
// RAVEN AMP head in the middle, the MIASMA DRIVE on the floor, and the GATE, CAB and
// LEVELS panels beside it. Header: logo, preset LCD (click for save / load / import /
// export), tuner, MIDI LEARN.

// Clickable switch bound to a 2-way parameter (channel, pedal footswitch, tuner mute).
class ParamSwitch : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum class Style { Channel, Footswitch };
    ParamSwitch (UiContext&, const char* paramId, Style);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    bool isOn() const;
    void tick() { const bool on = isOn(); if (on != shown) { shown = on; repaint(); } }

private:
    UiContext& ctx;
    const int paramIndex;
    Style style;
    juce::RangedAudioParameter* param = nullptr;
    bool shown = false;
};

class AmpHead : public juce::Component
{
public:
    explicit AmpHead (UiContext&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void tick();

private:
    UiContext& ctx;
    juce::OwnedArray<Knob> knobs;
    std::unique_ptr<ParamToggle> bright, crunch;
    ParamSwitch channel;
    juce::Image cache;
    juce::Rectangle<int> faceplate, grille;
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> groupLabels;
};

class Pedal : public juce::Component
{
public:
    explicit Pedal (UiContext&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void tick() { foot.tick(); if (foot.isOn() != ledOn) { ledOn = foot.isOn(); repaint(); } }

private:
    UiContext& ctx;
    juce::OwnedArray<Knob> knobs;
    ParamSwitch foot;
    bool ledOn = true;
};

class SidePanel : public juce::Component
{
public:
    SidePanel (UiContext& c, juce::String t, juce::Colour a) : ctx (c), title (std::move (t)), accent (a) {}
    void paint (juce::Graphics&) override;
    virtual void tick() {}

protected:
    UiContext& ctx;
    juce::String title;
    juce::Colour accent;
    juce::SharedResourcePointer<Stone::Slab> slab;
};

class GatePanel : public SidePanel
{
public:
    explicit GatePanel (UiContext&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void tick() override;

private:
    ParamToggle on;
    Knob thresh;
    bool open = false;
    juce::Rectangle<int> lamp;
};

class CabPanel : public SidePanel
{
public:
    CabPanel (UiContext&, std::function<void()> onLoadIr);
    void paint (juce::Graphics&) override;
    void resized() override;
    void tick() override;

private:
    ParamCombo cab;
    juce::TextButton loadIr { "LOAD IR..." };
    juce::Rectangle<int> info, picture;
    juce::String shownInfo;
};

class LevelsPanel : public SidePanel
{
public:
    explicit LevelsPanel (UiContext&);
    void resized() override;
    void tick() override { inMeter.setLevel (ctx.proc.getInMeter()); outMeter.setLevel (ctx.proc.getOutMeter()); }

private:
    Knob in, out;
    LevelMeter inMeter, outMeter;
};

class TunerDisplay : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit TunerDisplay (UiContext&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void tick();

private:
    UiContext& ctx;
    float hz = 0, shownHz = -1, smoothCents = 0;
    bool muted = false;
};

class NocturnalAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit NocturnalAudioProcessorEditor (NocturnalAudioProcessor&);
    ~NocturnalAudioProcessorEditor() override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void setLearnMode (bool);

private:
    class Canvas : public juce::Component
    {
    public:
        void paint (juce::Graphics&) override;
    private:
        juce::Image background;
    };

    void timerCallback() override;
    void armKnobLearn (int);
    void setLcd (const juce::String& t, juce::Colour c = Theme::cyan) { lcd.showMessage (t, c, ctx.learnMode && c == Theme::learn ? -1 : 2500); }
    void updatePresetText();
    void showPresetMenu();
    void saveAsDialog();
    void saveTo (const juce::String&);
    void confirmDelete();
    void importPreset();
    void exportPreset();
    void chooseIr();

    NocturnalAudioProcessor& proc;
    Theme::FontKeeper fonts;
    Theme::LookAndFeel lnf;
    UiContext ctx;

    Canvas canvas;
    LcdDisplay lcd { Theme::orange };
    juce::ArrowButton prevPreset { "prev", 0.5f, Theme::orange }, nextPreset { "next", 0.0f, Theme::orange };
    juce::TextButton saveButton { "SAVE" }, loadButton { "LOAD" }, learnButton { "MIDI LEARN" };
    TunerDisplay tunerDisplay;
    AmpHead amp;
    Pedal pedal;
    GatePanel gate;
    CabPanel cabPanel;
    LevelsPanel levels;
    LearnOverlay overlay;
    juce::TooltipWindow tooltips { this, 700 };
    std::unique_ptr<juce::FileChooser> chooser;
    int seenCcLearnCount = 0, tickCount = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NocturnalAudioProcessorEditor)
};
