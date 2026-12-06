// Nocturnal Rig - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Same look as Bassline YF-21 and Decu6000: deep violet panels, orange / pink / cyan
// accents, display type for titles and a terminal mono for labels and the LCDs.
namespace Theme
{
    // From the night-cathedral palette: deep violet stone, purple, teal-green moonlight.
    const juce::Colour bg      { 0xff0c0819 };
    const juce::Colour panel   { 0xff1d1338 };
    const juce::Colour panelLo { 0xff140d29 };
    const juce::Colour text    { 0xffe4d9ff };
    const juce::Colour dim     { 0xff9585c2 };
    const juce::Colour orange  { 0xffc48cff };   // lavender (primary accent)
    const juce::Colour pink    { 0xffe050ff };   // violet-magenta
    const juce::Colour cyan    { 0xff4ff2cf };   // teal glow
    const juce::Colour mint    { 0xff9dffd8 };
    const juce::Colour lcdBg   { 0xff07040f };
    const juce::Colour learn   { 0xffffe14d };   // MIDI learn highlight

    // Fixed design canvas; the editor scales it to the window size.
    constexpr int designWidth  = 1280;
    constexpr int designHeight = 760;

    struct Typefaces
    {
        Typefaces();   // loads the embedded fonts (Theme.cpp)
        juce::Typeface::Ptr bold, black, mono, metal;
    };
    // Hold one of these (the editor does) to keep the embedded fonts loaded.
    using FontKeeper = juce::SharedResourcePointer<Typefaces>;

    juce::Font display (float height, bool black = false);   // engraved labels (Cinzel)
    juce::Font metal (float height);                          // logo (Metal Mania)
    juce::Font mono (float height);                           // labels, LCD (Share Tech Mono)

    // Knob body as drawn in the mockup. Used by the LookAndFeel and by placeholder knobs.
    void drawKnob (juce::Graphics&, juce::Rectangle<float> area, float angleRadians,
                   juce::Colour accent, bool enabled);

    // Rounded panel with a coloured top bar and a title, as in Decu6000's strips.
    void drawPanel (juce::Graphics&, juce::Rectangle<int> area, const juce::String& title,
                    juce::Colour accent, juce::Colour accent2);
    // LCD-style inset (dark, cyan outline)
    void drawLcd (juce::Graphics&, juce::Rectangle<float> area, juce::Colour outline);
    // Section label with a hairline to the right ("SEQUENCER // 16 STEP ---------")
    void drawSectionLabel (juce::Graphics&, juce::Rectangle<int> r, const juce::String& t, juce::Colour c, juce::Colour line);

    class LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        LookAndFeel();
        void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                               float startAngle, float endAngle, juce::Slider&) override;
        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
        void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
        juce::Font getTextButtonFont (juce::TextButton&, int) override;
        void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
        juce::Font getComboBoxFont (juce::ComboBox&) override;
        juce::Font getPopupMenuFont() override;
        void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    };
}
