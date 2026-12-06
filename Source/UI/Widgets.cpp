// Nocturnal Rig - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Widgets.h"

using namespace Theme;

juce::String groupTitleFor (const juce::String& paramId)
{
    const auto prefix = paramId.upToFirstOccurrenceOf ("_", false, false);
    for (const auto& g : Params::groups)
        if (prefix == g.prefix)
            return g.title;
    return prefix.toUpperCase();
}

juce::String paramTitle (int paramIndex)
{
    if (paramIndex < 0 || paramIndex >= Params::numParams) return {};
    const auto& s = Params::specs[paramIndex];
    return groupTitleFor (s.id) + " " + s.knob;
}

void showParamMenu (UiContext& ctx, juce::Component& target, int paramIndex, std::function<void()> reset)
{
    const int cc = ctx.proc.ccForParam (paramIndex);
    juce::PopupMenu m;
    m.addSectionHeader (Params::specs[paramIndex].name);
    m.addItem (1, "Learn MIDI CC...");
    m.addItem (2, cc >= 0 ? "Clear MIDI CC (CC " + juce::String (cc) + ")" : juce::String ("Clear MIDI CC"), cc >= 0);
    if (reset) m.addItem (3, "Reset to default");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&target),
                     [&ctx, paramIndex, reset, safe = juce::Component::SafePointer<juce::Component> (&target)] (int r)
                     {
                         if (safe == nullptr) return;
                         if (r == 1 && ctx.armKnobLearn) ctx.armKnobLearn (paramIndex);
                         if (r == 2) ctx.proc.clearCcForParam (paramIndex);
                         if (r == 3 && reset) reset();
                     });
}

//==============================================================================
Knob::Knob (UiContext& c, const char* paramId, juce::Colour accent, bool large)
    : ctx (c), paramIndex (NocturnalAudioProcessor::paramIndexForId (paramId)), isLarge (large)
{
    jassert (paramIndex >= 0);
    const auto& spec = Params::specs[paramIndex];
    label = spec.knob;
    getProperties().set (learnProperty, paramIndex);

    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setTooltip (spec.name);
    slider.setMouseDragSensitivity (large ? 320 : 220);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (ctx.proc.apvts, spec.id, slider);
    slider.setDoubleClickReturnValue (true, spec.def);
    slider.onDragStart   = [this] { reportValue(); };
    slider.onValueChange = [this] { if (slider.isMouseButtonDown()) reportValue(); };
    slider.addMouseListener (this, false);
    addAndMakeVisible (slider);
}

Knob::~Knob() { slider.removeMouseListener (this); }

void Knob::reportValue()
{
    if (ctx.setLcd == nullptr) return;
    if (auto* p = ctx.proc.apvts.getParameter (Params::specs[paramIndex].id))
        ctx.setLcd (paramTitle (paramIndex) + "  " + p->getCurrentValueAsText(), cyan);
}

void Knob::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        showParamMenu (ctx, slider, paramIndex, [safe = juce::Component::SafePointer<Knob> (this)]
                       { if (safe) safe->slider.setValue (Params::specs[safe->paramIndex].def, juce::sendNotificationSync); });
}

void Knob::resized()
{
    auto r = getLocalBounds();
    r.removeFromBottom (isLarge ? 22 : 15);
    const int size = juce::jmin (r.getWidth(), r.getHeight());
    slider.setBounds (r.withSizeKeepingCentre (size, size));
}

void Knob::paint (juce::Graphics& g)
{
    g.setColour (labelColour);
    g.setFont (isLarge ? display (12.0f).boldened() : mono (10.0f));
    g.drawFittedText (label, getLocalBounds().removeFromBottom (isLarge ? 20 : 14), juce::Justification::centred, 1, 0.55f);
}

//==============================================================================
ParamToggle::ParamToggle (UiContext& c, const char* paramId, const juce::String& t, juce::Colour accent)
    : juce::TextButton (t), ctx (c), paramIndex (NocturnalAudioProcessor::paramIndexForId (paramId))
{
    jassert (paramIndex >= 0);
    getProperties().set (learnProperty, paramIndex);
    setClickingTogglesState (true);
    setColour (juce::TextButton::buttonOnColourId, accent);
    setTooltip (Params::specs[paramIndex].name);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (ctx.proc.apvts, paramId, *this);
}

void ParamToggle::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showParamMenu (ctx, *this, paramIndex, {}); return; }
    juce::TextButton::mouseDown (e);
}

ParamCombo::ParamCombo (UiContext& c, const char* paramId, juce::Colour accent)
    : ctx (c), paramIndex (NocturnalAudioProcessor::paramIndexForId (paramId))
{
    jassert (paramIndex >= 0);
    getProperties().set (learnProperty, paramIndex);
    const auto& spec = Params::specs[paramIndex];
    addItemList (juce::StringArray::fromTokens (spec.choices, "|", ""), 1);
    setColour (juce::ComboBox::outlineColourId, accent);
    setColour (juce::ComboBox::arrowColourId, accent);
    setTooltip (Params::specs[paramIndex].name);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (ctx.proc.apvts, paramId, *this);
}

void ParamCombo::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showParamMenu (ctx, *this, paramIndex, {}); return; }
    juce::ComboBox::mouseDown (e);
}

//==============================================================================
void LcdDisplay::setText (const juce::String& t)
{
    if (t != text) { text = t; if (! showingMessage()) repaint(); }
}

void LcdDisplay::showMessage (const juce::String& t, juce::Colour c, int holdMs)
{
    message = t;
    messageColour = c;
    persistent = holdMs < 0;
    messageUntil = juce::Time::getMillisecondCounter() + static_cast<juce::uint32> (juce::jmax (0, holdMs));
    repaint();
}

void LcdDisplay::clearMessage() { message.clear(); persistent = false; repaint(); }

bool LcdDisplay::showingMessage() const
{
    return message.isNotEmpty() && (persistent || juce::Time::getMillisecondCounter() < messageUntil);
}

void LcdDisplay::tick()
{
    if (message.isNotEmpty() && ! showingMessage())
        clearMessage();
}

void LcdDisplay::paint (juce::Graphics& g)
{
    drawLcd (g, getLocalBounds().toFloat(), colour);
    const bool msg = showingMessage();
    g.setColour (msg ? messageColour : colour);
    g.setFont (mono (13.0f));
    g.drawFittedText ((msg ? message : text).toUpperCase(), getLocalBounds().reduced (12, 0).withTrimmedRight (onClick ? 12 : 0),
                      juce::Justification::centredLeft, 1, 0.8f);
    if (! msg && onClick)
    {
        juce::Path arrow;
        const float ax = static_cast<float> (getWidth()) - 14.0f, ay = static_cast<float> (getHeight()) * 0.5f;
        arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
        g.setColour (colour.withAlpha (0.6f));
        g.fillPath (arrow);
    }
}

//==============================================================================
void LevelMeter::setLevel (float peak)
{
    const float db = juce::Decibels::gainToDecibels (peak, -60.0f);
    const float target = juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
    const float next = juce::jmax (target, level * 0.86f);
    if (std::abs (next - level) > 0.002f) { level = next; repaint(); }
}

void LevelMeter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    juce::ColourGradient grad (cyan, 0.0f, r.getBottom(), pink, 0.0f, r.getY(), false);
    grad.addColour (0.75, orange);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 2.0f);
    g.setColour (bg);
    g.fillRect (r.withHeight (r.getHeight() * (1.0f - level)));
}

//==============================================================================
LearnOverlay::LearnOverlay (UiContext& c, juce::Component& r) : ctx (c), root (r) {}

std::vector<std::pair<int, juce::Rectangle<int>>> LearnOverlay::targets()
{
    std::vector<std::pair<int, juce::Rectangle<int>>> out;
    std::function<void (juce::Component&)> walk = [&] (juce::Component& c)
    {
        for (auto* child : c.getChildren())
        {
            if (child == this || ! child->isVisible()) continue;
            if (child->getProperties().contains (learnProperty))
                out.emplace_back (static_cast<int> (child->getProperties()[learnProperty]),
                                  getLocalArea (child, child->getLocalBounds()));
            else
                walk (*child);
        }
    };
    walk (root);
    return out;
}

void LearnOverlay::paint (juce::Graphics& g)
{
    g.fillAll (bg.withAlpha (0.45f));
    const int armed = ctx.proc.getArmedCcParam();
    for (const auto& [param, r] : targets())
    {
        const bool isArmed = param == armed;
        const int cc = ctx.proc.ccForParam (param);
        const bool mapped = cc >= 0;
        const auto rf = r.toFloat().reduced (1.0f);
        if (isArmed)
        {
            g.setColour (learn.withAlpha (0.28f));
            g.fillRoundedRectangle (rf, 4.0f);
        }
        g.setColour (learn.withAlpha (isArmed ? 1.0f : (mapped ? 0.85f : 0.4f)));
        g.drawRoundedRectangle (rf, 4.0f, isArmed ? 2.5f : 1.2f);

        const juce::String badge = isArmed ? "MOVE CC" : (mapped ? "CC " + juce::String (cc) : juce::String ("--"));
        g.setFont (mono (10.0f));
        const int bw = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), badge) + 8;
        auto br = juce::Rectangle<int> (r.getRight() - bw - 2, r.getY() + 2, bw, 13).toFloat();
        g.setColour (mapped || isArmed ? learn : panelLo);
        g.fillRoundedRectangle (br, 3.0f);
        g.setColour (mapped || isArmed ? bg : dim);
        g.drawText (badge, br.toNearestInt(), juce::Justification::centred, false);
    }
}

void LearnOverlay::mouseDown (const juce::MouseEvent& e)
{
    // smallest target under the mouse (a toggle inside a panel beats the panel)
    int best = -1, bestArea = 1 << 30;
    for (const auto& [param, r] : targets())
        if (r.contains (e.getPosition()) && r.getWidth() * r.getHeight() < bestArea)
        {
            best = param;
            bestArea = r.getWidth() * r.getHeight();
        }

    if (best >= 0 && e.mods.isPopupMenu())
        ctx.proc.clearCcForParam (best);
    else if (best >= 0 && ctx.proc.getArmedCcParam() != best)
    {
        ctx.proc.armCcLearn (best);
        if (onArmed) onArmed (best);
    }
    else
    {
        ctx.proc.armCcLearn (-1);
        if (onCancelled) onCancelled();
    }
    repaint();
}
