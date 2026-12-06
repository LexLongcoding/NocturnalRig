// Nocturnal Rig - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "PluginEditor.h"
#include "UI/Stone.h"
#include "FactoryPresets.h"

using namespace Theme;

namespace
{
    const juce::Rectangle<int> ampArea   { 110, 102, 1060, 334 };
    const juce::Rectangle<int> pedalArea { 128, 470, 272, 276 };
    const juce::Rectangle<int> gateArea  { 440, 474, 182, 266 };
    const juce::Rectangle<int> cabArea   { 636, 474, 306, 266 };
    const juce::Rectangle<int> lvlArea   { 956, 474, 214, 266 };

    const juce::Colour stone     { 0xff1a1030 };
    const juce::Colour enamel    { 0xff1c9e86 };
    const juce::Colour enamelDk  { 0xff0b4f45 };
    const juce::Colour engrave   { 0xffc9b8f0 };

    void glowText (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Font f, juce::Colour c, juce::Colour glow, juce::Justification j)
    {
        g.setFont (f);
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (glow.withAlpha (0.10f));
            g.drawText (t, r.translated (0, 0).expanded (float (i)), j, false);
        }
        g.setColour (c);
        g.drawText (t, r, j, false);
    }
}

//==============================================================================
ParamSwitch::ParamSwitch (UiContext& c, const char* id, Style s)
    : ctx (c), paramIndex (NocturnalAudioProcessor::paramIndexForId (id)), style (s)
{
    param = c.proc.apvts.getParameter (id);
    getProperties().set (learnProperty, paramIndex);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    shown = isOn();
}

bool ParamSwitch::isOn() const { return param != nullptr && param->getValue() >= 0.5f; }

void ParamSwitch::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showParamMenu (ctx, *this, paramIndex, nullptr); return; }
    if (param == nullptr) return;
    param->beginChangeGesture();
    param->setValueNotifyingHost (isOn() ? 0.0f : 1.0f);
    param->endChangeGesture();
    tick();
}

void ParamSwitch::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const bool on = isOn();
    if (style == Style::Footswitch)
    {
        const auto c = r.getCentre();
        const float d = juce::jmin (r.getWidth(), r.getHeight()) - 6.0f;
        auto ring = juce::Rectangle<float> (d, d).withCentre (c);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillEllipse (ring.translated (0, 3));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff2eefa), ring.getX(), ring.getY(), juce::Colour (0xff5a5468), ring.getRight(), ring.getBottom(), false));
        g.fillEllipse (ring);
        auto cap = ring.reduced (d * 0.18f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff8e88a0), cap.getX(), cap.getY(), juce::Colour (0xffe8e4f2), cap.getRight(), cap.getBottom(), false));
        g.fillEllipse (cap);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawEllipse (cap, 1.0f);
        return;
    }
    // channel switch: a toggle bat between two lamps
    const float lampD = 12.0f;
    auto top = r.removeFromTop (r.getHeight() * 0.5f);
    for (int i = 0; i < 2; ++i)
    {
        auto row = i == 0 ? top : r;
        const bool lit = (i == 1) == on;
        auto lamp = juce::Rectangle<float> (lampD, lampD).withCentre ({ row.getX() + 10.0f, row.getCentreY() });
        if (lit) { g.setColour ((i == 1 ? pink : cyan).withAlpha (0.35f)); g.fillEllipse (lamp.expanded (5)); }
        g.setColour (lit ? (i == 1 ? pink : cyan) : juce::Colour (0xff2b2340));
        g.fillEllipse (lamp);
        g.setColour (engrave);
        g.setFont (display (12.0f).boldened());
        g.drawText (i == 1 ? "LEAD" : "RHYTHM", row.withTrimmedLeft (24.0f), juce::Justification::centredLeft, false);
    }
}

//==============================================================================
AmpHead::AmpHead (UiContext& c) : ctx (c), channel (c, "amp_channel", ParamSwitch::Style::Channel)
{
    for (auto* id : { "rh_pre", "rh_post", "ld_pre", "ld_post", "eq_low", "eq_mid", "eq_high", "pa_res", "pa_pres" })
    {
        auto* k = knobs.add (new Knob (ctx, id, orange, true));
        k->setLabelColour (engrave);
        addAndMakeVisible (k);
    }
    bright = std::make_unique<ParamToggle> (ctx, "rh_bright", "BRIGHT", cyan);
    crunch = std::make_unique<ParamToggle> (ctx, "rh_crunch", "CRUNCH", pink);
    addAndMakeVisible (*bright);
    addAndMakeVisible (*crunch);
    addAndMakeVisible (channel);
    channel.setTooltip ("Channel: RHYTHM (clean to crunch) or LEAD (high gain)");
    knobs[2]->setHelp ("the main gain control of the high-gain channel");
    knobs[7]->setHelp ("low-end thump from the power amp (less negative feedback in the lows)");
    knobs[8]->setHelp ("upper-mid bite from the power amp (less negative feedback in the highs)");
}

void AmpHead::resized()
{
    grille = { 26, 30, getWidth() - 52, 128 };
    faceplate = { 26, 170, getWidth() - 52, 142 };
    groupLabels.clear();
    auto r = faceplate.reduced (16, 0);
    r.removeFromTop (24);
    r.removeFromBottom (8);
    r.removeFromLeft (84);   // input jacks
    const int kw = 72;
    auto place = [&] (int w) { auto a = r.removeFromLeft (w); return a; };
    auto rh = place (kw * 2 + 64);
    groupLabels.push_back ({ "RHYTHM", rh.withY (faceplate.getY() + 4).withHeight (18) });
    knobs[0]->setBounds (rh.removeFromLeft (kw));
    auto tg = rh.removeFromLeft (64).reduced (4, 14);
    bright->setBounds (tg.removeFromTop (tg.getHeight() / 2).reduced (0, 3));
    crunch->setBounds (tg.reduced (0, 3));
    knobs[1]->setBounds (rh.removeFromLeft (kw));
    r.removeFromLeft (16);
    auto ld = place (kw * 2);
    groupLabels.push_back ({ "LEAD", ld.withY (faceplate.getY() + 4).withHeight (18) });
    knobs[2]->setBounds (ld.removeFromLeft (kw));
    knobs[3]->setBounds (ld.removeFromLeft (kw));
    r.removeFromLeft (16);
    auto eq = place (kw * 3);
    groupLabels.push_back ({ "EQUALIZATION", eq.withY (faceplate.getY() + 4).withHeight (18) });
    for (int i = 4; i < 7; ++i) knobs[i]->setBounds (eq.removeFromLeft (kw));
    r.removeFromLeft (16);
    auto pa = place (kw * 2);
    groupLabels.push_back ({ "POWER AMP", pa.withY (faceplate.getY() + 4).withHeight (18) });
    knobs[7]->setBounds (pa.removeFromLeft (kw));
    knobs[8]->setBounds (pa.removeFromLeft (kw));
    r.removeFromLeft (16);
    auto ch = place (100);
    groupLabels.push_back ({ "CHANNEL", ch.withY (faceplate.getY() + 4).withHeight (18) });
    channel.setBounds (ch.withSizeKeepingCentre (100, 60));
    cache = {};
}

void AmpHead::tick()
{
    channel.tick();
    const bool lead = channel.isOn();
    for (int i = 0; i < 2; ++i) knobs[i]->setAlpha (lead ? 0.55f : 1.0f);
    for (int i = 2; i < 4; ++i) knobs[i]->setAlpha (lead ? 1.0f : 0.55f);
    bright->setAlpha (lead ? 0.55f : 1.0f);
    crunch->setAlpha (lead ? 0.55f : 1.0f);
}

void AmpHead::paint (juce::Graphics& g)
{
    if (cache.isNull())
    {
        cache = juce::Image (juce::Image::ARGB, getWidth(), getHeight(), true);
        juce::Graphics c (cache);
        const auto body = getLocalBounds().toFloat().withTrimmedTop (10.0f);
        // handle
        c.setColour (juce::Colour (0xff09060f));
        c.fillRoundedRectangle (juce::Rectangle<float> (220, 22).withCentre ({ body.getCentreX(), 12.0f }), 8.0f);
        c.setColour (juce::Colour (0xff2c2240));
        c.drawRoundedRectangle (juce::Rectangle<float> (220, 22).withCentre ({ body.getCentreX(), 12.0f }), 8.0f, 1.5f);
        // shadow + tolex
        c.setColour (juce::Colours::black.withAlpha (0.55f));
        c.fillRoundedRectangle (body.translated (0, 10).expanded (6, 0), 18.0f);
        c.setGradientFill (juce::ColourGradient (juce::Colour (0xff1b1428), 0, body.getY(), juce::Colour (0xff09070f), 0, body.getBottom(), false));
        c.fillRoundedRectangle (body, 16.0f);
        juce::Random rnd (65);
        for (int i = 0; i < 3500; ++i)   // tolex grain
        {
            c.setColour (juce::Colours::white.withAlpha (rnd.nextFloat() * 0.035f));
            c.fillRect (body.getX() + rnd.nextFloat() * body.getWidth(), body.getY() + rnd.nextFloat() * body.getHeight(), 1.5f, 1.5f);
        }
        c.setColour (orange.withAlpha (0.55f));          // piping
        c.drawRoundedRectangle (body.reduced (7.0f), 12.0f, 1.6f);
        // corner caps
        for (auto p : { body.getTopLeft(), body.getTopRight(), body.getBottomLeft(), body.getBottomRight() })
        {
            auto cap = juce::Rectangle<float> (34, 34).withCentre (p).constrainedWithin (body);
            c.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8d2e8), cap.getX(), cap.getY(), juce::Colour (0xff4e4860), cap.getRight(), cap.getBottom(), false));
            c.fillRoundedRectangle (cap, 8.0f);
        }
        // grille cloth
        auto gr = grille.toFloat();
        c.setColour (juce::Colour (0xff1e1236));
        c.fillRoundedRectangle (gr, 6.0f);
        c.saveState();
        c.reduceClipRegion (grille);
        c.setColour (juce::Colour (0xff3b2668).withAlpha (0.55f));
        for (float x = gr.getX() - gr.getHeight(); x < gr.getRight(); x += 9.0f)
        {
            c.drawLine (x, gr.getBottom(), x + gr.getHeight(), gr.getY(), 1.0f);
            c.drawLine (x, gr.getY(), x + gr.getHeight(), gr.getBottom(), 1.0f);
        }
        c.setGradientFill (juce::ColourGradient (cyan.withAlpha (0.18f), gr.getCentreX(), gr.getCentreY(), juce::Colours::transparentBlack, gr.getX(), gr.getY(), true));
        c.fillRect (gr);
        c.restoreState();
        c.setColour (juce::Colour (0xff0a0712));
        c.drawRoundedRectangle (gr, 6.0f, 3.0f);
        // logo plate
        auto logo = gr.withSizeKeepingCentre (460, 96);
        glowText (c, "Raven Amp", logo, metal (66.0f), juce::Colour (0xffe9dcff), cyan, juce::Justification::centred);
        // faceplate
        auto fp = faceplate.toFloat();
        c.setGradientFill (juce::ColourGradient (juce::Colour (0xff2c2642), 0, fp.getY(), juce::Colour (0xff14101f), 0, fp.getBottom(), false));
        c.fillRoundedRectangle (fp, 6.0f);
        c.setColour (juce::Colours::white.withAlpha (0.10f));
        c.drawLine (fp.getX() + 6, fp.getY() + 1, fp.getRight() - 6, fp.getY() + 1, 1.0f);
        for (auto p : { fp.getTopLeft() + juce::Point<float> (10, 10), fp.getTopRight() + juce::Point<float> (-10, 10),
                        fp.getBottomLeft() + juce::Point<float> (10, -10), fp.getBottomRight() + juce::Point<float> (-10, -10) })
        {
            c.setColour (juce::Colour (0xff8c86a0)); c.fillEllipse (juce::Rectangle<float> (7, 7).withCentre (p));
            c.setColour (juce::Colour (0xff2a2438)); c.drawLine (p.x - 2.5f, p.y, p.x + 2.5f, p.y, 1.2f);
        }
        // input jacks (HIGH / LOW)
        for (int i = 0; i < 2; ++i)
        {
            const juce::Point<float> jc { fp.getX() + 34.0f, fp.getY() + 52.0f + float (i) * 50.0f };
            c.setColour (juce::Colour (0xffb8b2c8)); c.fillEllipse (juce::Rectangle<float> (26, 26).withCentre (jc));
            c.setColour (juce::Colour (0xff050308)); c.fillEllipse (juce::Rectangle<float> (12, 12).withCentre (jc));
            c.setColour (engrave); c.setFont (display (10.0f).boldened());
            c.drawText (i == 0 ? "HIGH" : "LOW", juce::Rectangle<float> (60, 12).withCentre (jc + juce::Point<float> (0, -21)), juce::Justification::centred, false);
        }
        c.setColour (engrave); c.setFont (display (10.0f).boldened());
        c.drawText ("INPUT", juce::Rectangle<float> (fp.getX() + 4, fp.getY() + 4, 60, 18), juce::Justification::centred, false);
        // group labels + rules
        for (const auto& [label, rr] : groupLabels)
        {
            c.setColour (engrave);
            c.setFont (display (12.0f).boldened());
            c.drawText (label, rr, juce::Justification::centred, false);
            const int tw = juce::GlyphArrangement::getStringWidthInt (c.getCurrentFont(), label);
            c.setColour (engrave.withAlpha (0.35f));
            const float y = float (rr.getCentreY());
            c.drawLine (float (rr.getX() + 4), y, float (rr.getCentreX() - tw / 2 - 8), y, 1.0f);
            c.drawLine (float (rr.getCentreX() + tw / 2 + 8), y, float (rr.getRight() - 4), y, 1.0f);
        }
        // standby / power + jewel lamp
        const float px = fp.getRight() - 44.0f;
        c.setColour (cyan.withAlpha (0.35f)); c.fillEllipse (juce::Rectangle<float> (30, 30).withCentre ({ px, fp.getY() + 46.0f }));
        c.setColour (cyan); c.fillEllipse (juce::Rectangle<float> (16, 16).withCentre ({ px, fp.getY() + 46.0f }));
        c.setColour (juce::Colours::white.withAlpha (0.7f)); c.fillEllipse (juce::Rectangle<float> (5, 5).withCentre ({ px - 3, fp.getY() + 43.0f }));
        for (int i = 0; i < 2; ++i)
        {
            const juce::Point<float> sc { px - 14.0f + float (i) * 28.0f, fp.getY() + 98.0f };
            c.setColour (juce::Colour (0xff0b0910)); c.fillRoundedRectangle (juce::Rectangle<float> (14, 24).withCentre (sc), 3.0f);
            c.setColour (juce::Colour (0xffd0cadc)); c.fillRoundedRectangle (juce::Rectangle<float> (6, 14).withCentre (sc + juce::Point<float> (0, -5)), 2.0f);
            c.setColour (engrave); c.setFont (display (8.5f).boldened());
            c.drawText (i == 0 ? "STBY" : "POWER", juce::Rectangle<float> (40, 10).withCentre (sc + juce::Point<float> (0, 20)), juce::Justification::centred, false);
        }
    }
    g.drawImageAt (cache, 0, 0);
}

//==============================================================================
Pedal::Pedal (UiContext& c) : ctx (c), foot (c, "od_on", ParamSwitch::Style::Footswitch)
{
    for (auto* id : { "od_drive", "od_tone", "od_level" })
    {
        auto* k = knobs.add (new Knob (ctx, id, cyan, false));
        k->setLabelColour (juce::Colour (0xff04201b));
        addAndMakeVisible (k);
    }
    knobs[0]->setHelp ("drive 0 + level up = the classic tight boost in front of a high-gain amp");
    addAndMakeVisible (foot);
    foot.setTooltip ("Pedal on / off");
    ledOn = foot.isOn();
}

void Pedal::resized()
{
    const int w = getWidth();
    knobs[0]->setBounds (12, 30, 82, 92);
    knobs[1]->setBounds (w / 2 - 32, 22, 64, 74);
    knobs[2]->setBounds (w - 94, 30, 82, 92);
    foot.setBounds (juce::Rectangle<int> (76, 76).withCentre ({ w / 2, getHeight() - 52 }));
}

void Pedal::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (r.translated (0, 8), 22.0f);
    g.setGradientFill (juce::ColourGradient (enamel, r.getX(), r.getY(), enamelDk, r.getRight(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 22.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.22f), r.getX(), r.getY(), juce::Colours::transparentWhite, r.getX(), r.getY() + 90, false));
    g.fillRoundedRectangle (r.withHeight (90), 22.0f);
    g.setColour (juce::Colour (0xff04201b).withAlpha (0.6f));
    g.drawRoundedRectangle (r, 22.0f, 2.0f);
    // LED
    const juce::Point<float> led { r.getCentreX(), r.getY() + 112.0f };
    if (ledOn) { g.setColour (pink.withAlpha (0.4f)); g.fillEllipse (juce::Rectangle<float> (22, 22).withCentre (led)); }
    g.setColour (ledOn ? pink : juce::Colour (0xff3a1030));
    g.fillEllipse (juce::Rectangle<float> (10, 10).withCentre (led));
    // name plate
    auto plate = juce::Rectangle<float> (r.getX() + 22, r.getY() + 126, r.getWidth() - 44, 54);
    g.setColour (juce::Colour (0xff04201b).withAlpha (0.85f));
    g.fillRoundedRectangle (plate, 6.0f);
    glowText (g, "Miasma", plate.withTrimmedBottom (16).translated (0, 2), metal (30.0f), juce::Colour (0xffe8ddff), cyan, juce::Justification::centred);
    g.setColour (cyan);
    g.setFont (mono (11.0f));
    g.drawText ("D R I V E", plate.withTrimmedTop (36), juce::Justification::centred, false);
}

//==============================================================================
void SidePanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (r.translated (0, 6), 10.0f);
    {
        // carved stone slab under a violet wash, so the controls stay easy to read
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path shape;
        shape.addRoundedRectangle (r, 10.0f);
        g.reduceClipRegion (shape);
        g.drawImageAt (Stone::slab(), -getX(), -(getY() - 420));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0x8c1f1538), 0, 0, juce::Colour (0xc4100a20), 0, r.getBottom(), false));
        g.fillRect (r);
    }
    g.setColour (accent);
    g.fillRoundedRectangle (r.withHeight (4.0f).reduced (8.0f, 0.0f), 2.0f);
    g.setColour (accent.withAlpha (0.35f));
    g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
    g.setColour (text);
    g.setFont (display (14.0f).boldened());
    g.drawText (title, getLocalBounds().reduced (14, 0).withTrimmedTop (12).withHeight (20), juce::Justification::centredLeft, false);
}

GatePanel::GatePanel (UiContext& c) : SidePanel (c, "NOISE GATE", cyan), on (c, "gate_on", "ON", cyan), thresh (c, "gate_thresh", cyan, true)
{
    addAndMakeVisible (on);
    addAndMakeVisible (thresh);
    thresh.setHelp ("below this level the gate closes (it listens to the guitar, after the pedal)");
}
void GatePanel::resized()
{
    on.setBounds (getWidth() - 62, 12, 50, 24);
    thresh.setBounds (getLocalBounds().withTrimmedTop (50).withTrimmedBottom (56).withSizeKeepingCentre (120, 150));
    lamp = { 0, getHeight() - 46, getWidth(), 30 };
}
void GatePanel::tick()
{
    const bool o = ctx.proc.isGateOpen();
    if (o != open) { open = o; repaint (lamp); }
}
void GatePanel::paint (juce::Graphics& g)
{
    SidePanel::paint (g);
    auto r = lamp.toFloat();
    const juce::Point<float> c { r.getCentreX() - 34.0f, r.getCentreY() };
    if (open) { g.setColour (cyan.withAlpha (0.35f)); g.fillEllipse (juce::Rectangle<float> (22, 22).withCentre (c)); }
    g.setColour (open ? cyan : juce::Colour (0xff3a2f55));
    g.fillEllipse (juce::Rectangle<float> (11, 11).withCentre (c));
    g.setColour (open ? text : dim);
    g.setFont (mono (14.0f));
    g.drawText (open ? "OPEN" : "SHUT", r.withTrimmedLeft (r.getWidth() / 2 - 20), juce::Justification::centredLeft, false);
}

CabPanel::CabPanel (UiContext& c, std::function<void()> onLoadIr) : SidePanel (c, "CABINET", orange), cab (c, "cab_type", orange)
{
    addAndMakeVisible (cab);
    addAndMakeVisible (loadIr);
    loadIr.onClick = std::move (onLoadIr);
    loadIr.setTooltip ("Load your own cabinet impulse response (.wav)");
}
void CabPanel::resized()
{
    auto r = getLocalBounds().reduced (14, 0);
    r.removeFromTop (42);
    auto row = r.removeFromTop (30);
    cab.setBounds (row.removeFromLeft (r.getWidth() - 112));
    row.removeFromLeft (8);
    loadIr.setBounds (row);
    r.removeFromTop (10);
    info = r.removeFromTop (42);
    r.removeFromTop (10);
    picture = r.removeFromTop (r.getHeight() - 12);
}
void CabPanel::tick()
{
    const int c = int (ctx.proc.apvts.getRawParameterValue ("cab_type")->load());
    juce::String s;
    if (c == Params::cabUser) s = ctx.proc.getUserIrName().isNotEmpty() ? ctx.proc.getUserIrName() : juce::String ("NO IR LOADED - CLICK LOAD IR");
    else if (c == Params::cabModelled) s = "BUILT-IN FILTER MODEL, NO IR";
    else if (c == Params::cabOff) s = "CAB OFF - FOR YOUR OWN IR LOADER";
    else s = NocturnalAudioProcessor::irCredit (c);
    if (s != shownInfo) { shownInfo = s; repaint(); }
}
void CabPanel::paint (juce::Graphics& g)
{
    SidePanel::paint (g);
    drawLcd (g, info.toFloat(), orange);
    g.setColour (orange);
    g.setFont (mono (12.0f));
    g.drawFittedText (shownInfo.toUpperCase(), info.reduced (8, 4), juce::Justification::centredLeft, 2, 0.8f);
    // a little 4x12
    auto p = picture.toFloat();
    auto box = p.withSizeKeepingCentre (juce::jmin (p.getWidth(), p.getHeight() * 1.25f), p.getHeight());
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1b1428), 0, box.getY(), juce::Colour (0xff09070f), 0, box.getBottom(), false));
    g.fillRoundedRectangle (box, 8.0f);
    g.setColour (orange.withAlpha (0.45f));
    g.drawRoundedRectangle (box.reduced (4), 6.0f, 1.2f);
    auto grill = box.reduced (12);
    g.setColour (juce::Colour (0xff1e1236));
    g.fillRect (grill);
    const int cabIndex = int (ctx.proc.apvts.getRawParameterValue ("cab_type")->load());
    const bool off = cabIndex == Params::cabOff;
    for (int i = 0; i < 4; ++i)
    {
        auto cell = juce::Rectangle<float> (grill.getX() + float (i % 2) * grill.getWidth() / 2, grill.getY() + float (i / 2) * grill.getHeight() / 2,
                                            grill.getWidth() / 2, grill.getHeight() / 2);
        const float d = juce::jmin (cell.getWidth(), cell.getHeight()) - 8;
        auto cone = juce::Rectangle<float> (d, d).withCentre (cell.getCentre());
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2040), cone.getCentreX(), cone.getCentreY(), juce::Colour (0xff0a0712), cone.getRight(), cone.getBottom(), true));
        g.fillEllipse (cone);
        g.setColour ((off ? dim : cyan).withAlpha (off ? 0.2f : 0.45f));
        g.drawEllipse (cone, 1.0f);
        g.setColour ((off ? dim : cyan).withAlpha (off ? 0.2f : 0.7f));
        g.fillEllipse (cone.withSizeKeepingCentre (d * 0.22f, d * 0.22f));
    }
}

LevelsPanel::LevelsPanel (UiContext& c) : SidePanel (c, "LEVELS", pink), in (c, "in_trim", pink, true), out (c, "out_level", pink, true)
{
    for (auto* comp : std::initializer_list<juce::Component*> { &in, &out, &inMeter, &outMeter }) addAndMakeVisible (comp);
    in.setHelp ("match your guitar / interface: hot pickups or a hot interface, turn it down");
}
void LevelsPanel::resized()
{
    auto r = getLocalBounds().reduced (14, 0);
    r.removeFromTop (44);
    r.removeFromBottom (16);
    auto left = r.removeFromLeft (r.getWidth() / 2);
    inMeter.setBounds (left.removeFromRight (10));
    in.setBounds (left.reduced (2, 20));
    outMeter.setBounds (r.removeFromRight (10));
    out.setBounds (r.reduced (2, 20));
}

//==============================================================================
TunerDisplay::TunerDisplay (UiContext& c) : ctx (c)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setTooltip ("Tuner (always on). Click to mute the output while you tune.");
}
void TunerDisplay::mouseDown (const juce::MouseEvent&)
{
    if (auto* p = ctx.proc.apvts.getParameter ("tuner_mute"))
        p->setValueNotifyingHost (p->getValue() >= 0.5f ? 0.0f : 1.0f);
}
void TunerDisplay::tick()
{
    const float f = ctx.proc.getTunerHz();
    const bool m = ctx.proc.apvts.getRawParameterValue ("tuner_mute")->load() >= 0.5f;
    if (f > 0)
    {
        int midi; float cents; rig::noteFor (f, midi, cents);
        smoothCents += (cents - smoothCents) * 0.35f;
    }
    if (std::abs (f - shownHz) > 0.05f || m != muted) { hz = f; shownHz = f; muted = m; repaint(); }
}
void TunerDisplay::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    drawLcd (g, r, muted ? pink : cyan);
    auto inner = r.reduced (8, 4);
    if (hz <= 0)
    {
        g.setColour (dim);
        g.setFont (mono (13.0f));
        g.drawText (muted ? "MUTED - PLAY A STRING" : "TUNER - PLAY A STRING", inner, juce::Justification::centred, false);
        return;
    }
    int midi; float cents; rig::noteFor (hz, midi, cents);
    const bool inTune = std::abs (smoothCents) < 3.0f;
    const juce::String name = juce::MidiMessage::getMidiNoteName (midi, true, false, 3);
    g.setColour (inTune ? cyan : text);
    g.setFont (mono (26.0f));
    g.drawText (name, inner.removeFromLeft (44), juce::Justification::centred, false);
    auto bar = inner.reduced (4, 0);
    auto scale = bar.removeFromTop (bar.getHeight() * 0.62f).reduced (0, 6);
    g.setColour (dim.withAlpha (0.5f));
    for (int i = -5; i <= 5; ++i)
    {
        const float x = scale.getX() + scale.getWidth() * (0.5f + float (i) * 0.1f);
        g.fillRect (x, scale.getY() + (i == 0 ? 0.0f : 4.0f), 1.0f, scale.getHeight() - (i == 0 ? 0.0f : 8.0f));
    }
    const float nx = scale.getX() + scale.getWidth() * (0.5f + juce::jlimit (-50.0f, 50.0f, smoothCents) / 100.0f);
    g.setColour (inTune ? cyan : (smoothCents < 0 ? pink : orange));
    g.fillRoundedRectangle (nx - 2.5f, scale.getY() - 2, 5.0f, scale.getHeight() + 4, 2.0f);
    g.setColour (muted ? pink : dim);
    g.setFont (mono (10.0f));
    g.drawText (juce::String (smoothCents >= 0 ? "+" : "") + juce::String (smoothCents, 0) + " CENTS  " + juce::String (hz, 1) + " HZ" + (muted ? "  MUTED" : ""),
                bar, juce::Justification::centred, false);
}

//==============================================================================
void NocturnalAudioProcessorEditor::Canvas::paint (juce::Graphics& g)
{
    if (background.isNull())
    {
        background = juce::Image (juce::Image::RGB, designWidth, designHeight, true);
        juce::Graphics c (background);
        const float W = float (designWidth), H = float (designHeight);
        // sky
        c.setGradientFill (juce::ColourGradient (juce::Colour (0xff06031a), 0, 0, juce::Colour (0xff190d3c), 0, 420, false));
        c.fillRect (0.0f, 0.0f, W, 440.0f);
        // the teal-green storm glow behind the head
        juce::ColourGradient glow (juce::Colour (0xff6ff7d4).withAlpha (0.75f), 640, 250, juce::Colours::transparentBlack, 640 + 600, 250, true);
        glow.addColour (0.18, juce::Colour (0xff3fd8b8).withAlpha (0.55f));
        glow.addColour (0.45, juce::Colour (0xff1f6f78).withAlpha (0.28f));
        c.setGradientFill (glow);
        c.fillRect (0.0f, 0.0f, W, 460.0f);
        // swirl rings + lightning
        c.setColour (juce::Colour (0xff9dffe3).withAlpha (0.08f));
        for (int i = 1; i < 9; ++i) c.drawEllipse (juce::Rectangle<float> (180.0f + float (i) * 110.0f, 70.0f + float (i) * 34.0f).withCentre ({ 640, 250 }), 1.6f);
        juce::Random rnd (13);
        for (int b = 0; b < 9; ++b)
        {
            juce::Path bolt;
            float x = 640, y = 250, ang = rnd.nextFloat() * juce::MathConstants<float>::twoPi;
            bolt.startNewSubPath (x, y);
            for (int s = 0; s < 9; ++s)
            {
                ang += (rnd.nextFloat() - 0.5f) * 0.9f;
                x += std::cos (ang) * (40 + rnd.nextFloat() * 30);
                y += std::sin (ang) * (20 + rnd.nextFloat() * 18);
                bolt.lineTo (x, y);
            }
            c.setColour (juce::Colour (0xffd9fff4).withAlpha (0.22f));
            c.strokePath (bolt, juce::PathStrokeType (1.3f));
        }
        // stars
        for (int i = 0; i < 90; ++i)
        {
            c.setColour (juce::Colours::white.withAlpha (0.2f + rnd.nextFloat() * 0.6f));
            const float sz = 1.0f + rnd.nextFloat() * 1.4f;
            c.fillEllipse (rnd.nextFloat() * W, rnd.nextFloat() * 300.0f, sz, sz);
        }
        // cathedral towers at both sides
        auto tower = [&] (float x0, float w, bool mirror)
        {
            juce::Path p;
            const float top = 60.0f;
            p.startNewSubPath (x0, 470);
            p.lineTo (x0, top + 120);
            p.lineTo (x0 + w * 0.2f, top + 70);
            p.lineTo (x0 + w * 0.35f, top - 20);   // spire
            p.lineTo (x0 + w * 0.5f, top + 70);
            p.lineTo (x0 + w * 0.65f, top + 30);
            p.lineTo (x0 + w * 0.8f, top + 110);
            p.lineTo (x0 + w, top + 150);
            p.lineTo (x0 + w, 470);
            p.closeSubPath();
            if (mirror) p.applyTransform (juce::AffineTransform::scale (-1.0f, 1.0f, x0 + w * 0.5f, 0.0f));
            {
                juce::Graphics::ScopedSaveState ss (c);
                c.reduceClipRegion (p);
                const auto bounds = p.getBounds().getSmallestIntegerContainer();
                c.drawImageAt (Stone::masonry (bounds.getWidth() + 2, bounds.getHeight() + 2, mirror ? 31u : 29u, 30.0f, 17.0f,
                                               juce::Colour (0xff46336e), 1.0f), bounds.getX(), bounds.getY());
                // moonlight from the storm on the inner face, darkness towards the ground
                juce::ColourGradient lit (juce::Colours::black.withAlpha (0.55f), mirror ? x0 + w : x0, 0,
                                          juce::Colour (0xff4ff2cf).withAlpha (0.16f), mirror ? x0 : x0 + w, 0, false);
                c.setGradientFill (lit);
                c.fillPath (p);
                c.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a1458).withAlpha (0.25f), 0, top, juce::Colours::black.withAlpha (0.6f), 0, 470, false));
                c.fillPath (p);
            }
            c.setColour (juce::Colour (0xff05030b));
            c.strokePath (p, juce::PathStrokeType (2.2f));
            c.setColour (juce::Colour (0xffb98cff).withAlpha (0.35f));
            c.strokePath (p, juce::PathStrokeType (1.0f));
            for (int k = 0; k < 3; ++k)   // glowing lancet windows
            {
                const float wx = x0 + w * (0.22f + 0.24f * float (k)), wy = 230.0f + float (k % 2) * 60.0f;
                juce::Path win;
                win.startNewSubPath (wx, wy + 60); win.lineTo (wx, wy + 14); win.quadraticTo (wx + 7, wy, wx + 14, wy + 14); win.lineTo (wx + 14, wy + 60); win.closeSubPath();
                c.setColour (juce::Colour (0xffc48cff).withAlpha (0.25f)); c.fillPath (win, juce::AffineTransform::scale (1.6f, 1.15f, wx + 7, wy + 30));
                c.setColour (juce::Colour (0xffe6c9ff).withAlpha (0.85f)); c.fillPath (win);
            }
        };
        tower (0, 112, false);
        tower (W - 112, 112, true);
        // floor: cobblestones in perspective, lit by the storm and the two torches
        const float torchX[] = { 58.0f, W - 58.0f };
        {
            juce::Array<juce::Point<float>> lights;
            lights.add ({ torchX[0], 500.0f });
            lights.add ({ torchX[1], 500.0f });
            c.drawImageAt (Stone::cobbleFloor (designWidth, designHeight - 440, 440, 640.0f, 380.0f, lights, { 640.0f, 430.0f }), 0, 440);
            c.setGradientFill (juce::ColourGradient (juce::Colour (0xff0a0614).withAlpha (0.9f), 0, 440, juce::Colours::transparentBlack, 0, 452, false));
            c.fillRect (0.0f, 440.0f, W, 12.0f);
            c.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, 0, 600, juce::Colours::black.withAlpha (0.55f), 0, H, false));
            c.fillRect (0.0f, 600.0f, W, H - 600.0f);
        }
        // purple-fire torches on stone pillars
        Stone::drawTorch (c, torchX[0], 600.0f, H, 0.94f, 7u);
        Stone::drawTorch (c, torchX[1], 600.0f, H, 0.94f, 19u);
        // bats
        for (auto p : { juce::Point<float> (240, 58), juce::Point<float> (300, 82), juce::Point<float> (1010, 66), juce::Point<float> (1060, 90) })
        {
            juce::Path bat;
            bat.startNewSubPath (p.x - 12, p.y); bat.quadraticTo (p.x - 6, p.y - 7, p.x - 2, p.y - 1); bat.lineTo (p.x, p.y - 4);
            bat.lineTo (p.x + 2, p.y - 1); bat.quadraticTo (p.x + 6, p.y - 7, p.x + 12, p.y); bat.quadraticTo (p.x + 4, p.y - 1, p.x, p.y + 3);
            bat.quadraticTo (p.x - 4, p.y - 1, p.x - 12, p.y); bat.closeSubPath();
            c.setColour (juce::Colour (0xff05030b)); c.fillPath (bat);
        }
        // header band
        c.setGradientFill (juce::ColourGradient (juce::Colour (0xe0060310), 0, 0, juce::Colour (0x00060310), 0, 96, false));
        c.fillRect (0.0f, 0.0f, W, 96.0f);
        glowText (c, "Nocturnal Rig", juce::Rectangle<float> (26, 8, 420, 60), metal (52.0f), juce::Colour (0xffeadfff), juce::Colour (0xffc48cff), juce::Justification::centredLeft);
        c.setColour (cyan.withAlpha (0.85f));
        c.setFont (mono (11.5f));
        c.drawText ("MIASMA DRIVE  >  GATE  >  RAVEN AMP  >  4X12", juce::Rectangle<float> (30, 66, 420, 16), juce::Justification::centredLeft, false);
    }
    g.drawImageAt (background, 0, 0);
}

//==============================================================================
NocturnalAudioProcessorEditor::NocturnalAudioProcessorEditor (NocturnalAudioProcessor& p)
    : AudioProcessorEditor (p), proc (p), ctx (p), tunerDisplay (ctx), amp (ctx), pedal (ctx), gate (ctx),
      cabPanel (ctx, [this] { chooseIr(); }), levels (ctx), overlay (ctx, canvas)
{
    setLookAndFeel (&lnf);
    setWantsKeyboardFocus (true);
    ctx.setLcd = [this] (const juce::String& t, juce::Colour c) { setLcd (t, c); };
    ctx.armKnobLearn = [this] (int i) { armKnobLearn (i); };

    addAndMakeVisible (canvas);
    canvas.setBounds (0, 0, designWidth, designHeight);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &lcd, &prevPreset, &nextPreset, &saveButton, &loadButton, &learnButton,
                                                                         &tunerDisplay, &amp, &pedal, &gate, &cabPanel, &levels })
        canvas.addAndMakeVisible (c);
    canvas.addChildComponent (overlay);

    lcd.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    lcd.onClick = [this] { showPresetMenu(); };
    prevPreset.onClick = [this] { proc.presets.loadNext (-1); updatePresetText(); lcd.clearMessage(); };
    nextPreset.onClick = [this] { proc.presets.loadNext (+1); updatePresetText(); lcd.clearMessage(); };
    saveButton.onClick = [this] { saveAsDialog(); };
    loadButton.onClick = [this] { importPreset(); };
    saveButton.setTooltip ("Save the current settings as a preset");
    loadButton.setTooltip ("Load a preset file (.nocturnal) from anywhere");
    learnButton.setClickingTogglesState (true);
    learnButton.setColour (juce::TextButton::buttonOnColourId, learn);
    learnButton.onClick = [this] { setLearnMode (learnButton.getToggleState()); };
    overlay.onArmed = [this] (int i) { setLcd ("LEARN: MOVE A KNOB OR FADER FOR " + paramTitle (i), learn); };
    overlay.onCancelled = [this] { setLcd ("LEARN: CLICK A CONTROL  //  ESC TO EXIT", learn); };

    updatePresetText();
    seenCcLearnCount = proc.getCcLearnCount();
    const float scale = juce::jlimit (0.5f, 1.5f, proc.uiScale);
    setResizable (true, true);
    setResizeLimits (designWidth / 2, designHeight / 2, designWidth * 3 / 2, designHeight * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio (double (designWidth) / designHeight);
    setSize (juce::roundToInt (designWidth * scale), juce::roundToInt (designHeight * scale));
    startTimerHz (30);
}

NocturnalAudioProcessorEditor::~NocturnalAudioProcessorEditor()
{
    proc.armCcLearn (-1);
    setLookAndFeel (nullptr);
}

void NocturnalAudioProcessorEditor::resized()
{
    if (getWidth() <= 0) return;
    const float scale = float (getWidth()) / float (designWidth);
    canvas.setTransform (juce::AffineTransform::scale (scale));
    proc.uiScale = scale;
    prevPreset.setBounds (470, 33, 24, 24);
    lcd.setBounds (498, 26, 330, 38);
    nextPreset.setBounds (832, 33, 24, 24);
    saveButton.setBounds (866, 28, 62, 34);
    loadButton.setBounds (934, 28, 62, 34);
    tunerDisplay.setBounds (1008, 22, 168, 46);
    learnButton.setBounds (1184, 28, 84, 34);
    amp.setBounds (ampArea);
    pedal.setBounds (pedalArea);
    gate.setBounds (gateArea);
    cabPanel.setBounds (cabArea);
    levels.setBounds (lvlArea);
    overlay.setBounds (0, 90, designWidth, designHeight - 90);
}

void NocturnalAudioProcessorEditor::timerCallback()
{
    updatePresetText();
    lcd.tick();
    tunerDisplay.tick();
    amp.tick();
    pedal.tick();
    gate.tick();
    cabPanel.tick();
    levels.tick();
    bool learnChanged = false;
    if (const int n = proc.getCcLearnCount(); n != seenCcLearnCount)
    {
        seenCcLearnCount = n; learnChanged = true;
        const int cc = proc.getLastLearnedCc();
        for (int i = 0; i < Params::numParams; ++i)
            if (proc.ccForParam (i) == cc) setLcd (paramTitle (i) + " <- CC " + juce::String (cc), learn);
    }
    if (overlay.isVisible() && (learnChanged || ++tickCount % 3 == 0)) overlay.repaint();
}

void NocturnalAudioProcessorEditor::setLearnMode (bool on)
{
    ctx.learnMode = on;
    learnButton.setToggleState (on, juce::dontSendNotification);
    proc.armCcLearn (-1);
    overlay.setVisible (on);
    overlay.toFront (false);
    if (on) setLcd ("LEARN: CLICK A CONTROL  //  ESC TO EXIT", learn); else lcd.clearMessage();
}

void NocturnalAudioProcessorEditor::armKnobLearn (int i)
{
    proc.armCcLearn (i);
    setLcd ("LEARN: MOVE A KNOB OR FADER FOR " + paramTitle (i) + "  //  ESC CANCELS", learn);
}

bool NocturnalAudioProcessorEditor::keyPressed (const juce::KeyPress& k)
{
    if (k != juce::KeyPress::escapeKey) return false;
    if (proc.getArmedCcParam() >= 0) { proc.armCcLearn (-1); setLcd ("LEARN: CANCELLED", learn); return true; }
    if (ctx.learnMode) { setLearnMode (false); return true; }
    return false;
}

//==============================================================================
void NocturnalAudioProcessorEditor::updatePresetText()
{
    auto& pm = proc.presets;
    const int n = pm.getDisplayNumber();
    lcd.setText ((n > 0 ? juce::String (n).paddedLeft ('0', 2) : juce::String ("--")) + " // " + pm.getCurrentName() + (pm.isModified() ? " *" : ""));
}

void NocturnalAudioProcessorEditor::showPresetMenu()
{
    auto& pm = proc.presets;
    pm.refresh();
    const auto& entries = pm.getEntries();
    enum { saveId = 1, saveAsId, deleteId, importId, exportId, folderId, loadBase = 1000 };
    juce::PopupMenu m;
    m.addSectionHeader ("FACTORY");
    for (int i = 0; i < int (entries.size()); ++i)
        if (entries[size_t (i)].factory) m.addItem (loadBase + i, entries[size_t (i)].name, true, i == pm.getCurrentIndex());
    m.addSectionHeader ("USER");
    if (int (entries.size()) == pm.getNumFactory()) m.addItem (-1, "(no user presets yet - use SAVE)", false);
    for (int i = 0; i < int (entries.size()); ++i)
        if (! entries[size_t (i)].factory) m.addItem (loadBase + i, entries[size_t (i)].name, true, i == pm.getCurrentIndex());
    m.addSeparator();
    m.addItem (saveId, "Save \"" + pm.getCurrentName() + "\"", pm.isCurrentUserPatch());
    m.addItem (saveAsId, "Save As...");
    m.addItem (deleteId, "Delete \"" + pm.getCurrentName() + "\"...", pm.isCurrentUserPatch());
    m.addSeparator();
    m.addItem (importId, "Load preset file...");
    m.addItem (exportId, "Export preset file...");
    m.addItem (folderId, "Open preset folder");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&lcd),
                     [safe = juce::Component::SafePointer<NocturnalAudioProcessorEditor> (this)] (int r)
                     {
                         if (safe == nullptr || r == 0) return;
                         auto& p = safe->proc.presets;
                         if (r >= loadBase) { if (! p.load (r - loadBase)) safe->setLcd ("COULDN'T READ THAT PRESET FILE", pink); else safe->lcd.clearMessage(); }
                         else if (r == saveId) safe->saveTo (p.getCurrentName());
                         else if (r == saveAsId) safe->saveAsDialog();
                         else if (r == deleteId) safe->confirmDelete();
                         else if (r == importId) safe->importPreset();
                         else if (r == exportId) safe->exportPreset();
                         else if (r == folderId) { const auto f = PresetManager::getUserFolder(); f.createDirectory(); f.startAsProcess(); }
                         safe->updatePresetText();
                     });
}

void NocturnalAudioProcessorEditor::saveAsDialog()
{
    auto* w = new juce::AlertWindow ("SAVE PRESET", "Name for this preset:", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", proc.presets.isCurrentUserPatch() ? proc.presets.getCurrentName() : juce::String ("MY RIG"));
    w->addButton ("SAVE", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create (
        [safe = juce::Component::SafePointer<NocturnalAudioProcessorEditor> (this), w] (int result)
        {
            if (safe == nullptr || result != 1) return;
            const auto name = PresetManager::sanitiseName (w->getTextEditorContents ("name"));
            if (name.isEmpty()) { safe->setLcd ("PRESET NAME CAN'T BE EMPTY", pink); return; }
            if (safe->proc.presets.userPatchExists (name) && name != safe->proc.presets.getCurrentName())
            {
                juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::QuestionIcon)
                                                  .withTitle ("REPLACE PRESET?").withMessage ("\"" + name + "\" already exists. Replace it?")
                                                  .withButton ("REPLACE").withButton ("CANCEL").withAssociatedComponent (safe.getComponent()),
                                              [safe, name] (int r) { if (safe != nullptr && r == 1) safe->saveTo (name); });
                return;
            }
            safe->saveTo (name);
        }), true);
}

void NocturnalAudioProcessorEditor::saveTo (const juce::String& name)
{
    if (proc.presets.saveUser (name)) setLcd ("SAVED: " + PresetManager::sanitiseName (name), orange);
    else setLcd ("COULDN'T SAVE - CHECK THE PRESET FOLDER", pink);
    updatePresetText();
}

void NocturnalAudioProcessorEditor::confirmDelete()
{
    const auto name = proc.presets.getCurrentName();
    juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::WarningIcon).withTitle ("DELETE PRESET?")
                                      .withMessage ("Delete \"" + name + "\"? The current settings stay loaded.").withButton ("DELETE").withButton ("CANCEL")
                                      .withAssociatedComponent (this),
                                  [safe = juce::Component::SafePointer<NocturnalAudioProcessorEditor> (this), name] (int r)
                                  {
                                      if (safe == nullptr || r != 1) return;
                                      if (safe->proc.presets.deleteUser (safe->proc.presets.getCurrentIndex())) safe->setLcd ("DELETED: " + name, orange);
                                      safe->updatePresetText();
                                  });
}

void NocturnalAudioProcessorEditor::importPreset()
{
    chooser = std::make_unique<juce::FileChooser> ("Load a Nocturnal Rig preset", PresetManager::getUserFolder(), "*.nocturnal");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe = juce::Component::SafePointer<NocturnalAudioProcessorEditor> (this)] (const juce::FileChooser& fc)
                          {
                              if (safe == nullptr || fc.getResult() == juce::File()) return;
                              if (safe->proc.presets.importFromFile (fc.getResult())) safe->setLcd ("LOADED: " + fc.getResult().getFileNameWithoutExtension().toUpperCase(), orange);
                              else safe->setLcd ("NOT A NOCTURNAL RIG PRESET", pink);
                              safe->updatePresetText();
                          });
}

void NocturnalAudioProcessorEditor::exportPreset()
{
    const auto start = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (proc.presets.getCurrentName() + ".nocturnal");
    chooser = std::make_unique<juce::FileChooser> ("Export preset", start, "*.nocturnal");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe = juce::Component::SafePointer<NocturnalAudioProcessorEditor> (this)] (const juce::FileChooser& fc)
                          {
                              if (safe == nullptr || fc.getResult() == juce::File()) return;
                              if (safe->proc.presets.exportToFile (fc.getResult())) safe->setLcd ("EXPORTED: " + fc.getResult().getFileName().toUpperCase(), orange);
                              else safe->setLcd ("COULDN'T WRITE THAT FILE", pink);
                          });
}

void NocturnalAudioProcessorEditor::chooseIr()
{
    chooser = std::make_unique<juce::FileChooser> ("Load a cabinet impulse response", juce::File (proc.getUserIrPath()), "*.wav;*.aif;*.aiff");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe = juce::Component::SafePointer<NocturnalAudioProcessorEditor> (this)] (const juce::FileChooser& fc)
                          {
                              if (safe == nullptr || fc.getResult() == juce::File()) return;
                              if (safe->proc.loadUserIr (fc.getResult())) safe->setLcd ("IR: " + fc.getResult().getFileNameWithoutExtension().toUpperCase(), orange);
                              else safe->setLcd ("COULDN'T READ THAT IR FILE", pink);
                          });
}
