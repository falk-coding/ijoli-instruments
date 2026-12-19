#include "Editor.h"

namespace blatim::ui
{
using namespace layout;
constexpr const PanelLayout& L = kLayout;

namespace
{
    float diameter (Kind k) { return k == Kind::Large ? L.knobLarge : (k == Kind::Stepped ? L.knobStepped : L.knobSmall); }
    const char* kindName (Kind k) { return k == Kind::Large ? "large" : (k == Kind::Stepped ? "stepped" : "small"); }
}

Panel::Panel (BlatimProcessor& p)
    : proc (p),
      keyboard (p.getEngine().material, p.getEngine().sounding, L.keyboardLow, L.keyboardHigh)
{
    panelImg = assets::image ("panel_bg.png");
    wearImg = assets::image ("wear_overlay.png");

    for (const auto& k : L.knobs)
    {
        auto s = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
        s->getProperties().set (kKindProp, kindName (k.kind));
        s->setRotaryParameters (kRotStart, kRotEnd, true);
        s->setPopupDisplayEnabled (true, false, this);
        s->setVelocityBasedMode (false);
        s->setMouseDragSensitivity (220);
        s->setDoubleClickReturnValue (true, 0.0); // ersätts av attachment-standardvärdet nedan
        addAndMakeVisible (*s);
        sliderAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, k.param, *s));
        if (auto* prm = proc.apvts.getParameter (k.param))
            s->setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
        sliders.push_back (std::move (s));
    }
    for (const auto& t : L.toggles)
    {
        auto b = std::make_unique<juce::ToggleButton>();
        b->setTitle (juce::String::fromUTF8 (t.label));
        addAndMakeVisible (*b);
        toggleAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, t.param, *b));
        toggles.push_back (std::move (b));
    }
    addAndMakeVisible (keyboard);
    setSize ((int) L.refW, (int) L.refH);
}

void Panel::resized()
{
    for (size_t i = 0; i < L.knobs.size(); ++i)
    {
        const auto& k = L.knobs[i];
        const float d = diameter (k.kind);
        sliders[i]->setBounds (juce::Rectangle<float> (k.cx - d * 0.5f, k.cy - d * 0.5f, d, d).toNearestInt());
    }
    for (size_t i = 0; i < L.toggles.size(); ++i)
        toggles[i]->setBounds (juce::Rectangle<float> (L.toggles[i].x, L.toggles[i].y, L.toggleSize, L.toggleSize).toNearestInt());
    keyboard.setBounds (juce::Rectangle<float> (L.keyboard.x, L.keyboard.y, L.keyboard.w, L.keyboard.h).toNearestInt());
}

void Panel::tick()
{
    if (keyboard.poll()) keyboard.repaint();
    bool any = false;
    for (const auto& f : proc.getEngine().material) any |= f.load (std::memory_order_relaxed);
    if (any != matLed) { matLed = any; repaint (juce::Rectangle<float> (L.midiLedX - 10, L.midiLedY - 10, 20, 20).toNearestInt()); }
}

void Panel::paintPlate (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    if (panelImg.isValid()) { g.drawImage (panelImg, r, juce::RectanglePlacement::stretchToFit); paintWear (g); return; }

    g.fillAll (theme::plate);
    // fasad kant och skruvar
    g.setColour (theme::plateEdge);
    g.drawRect (r.reduced (1.0f), 2.0f);
    g.setColour (theme::plateDark);
    g.drawRect (r, 1.0f);
    for (auto p : { juce::Point<float> (10, 10), { r.getRight() - 10, 10 }, { 10, r.getBottom() - 10 }, { r.getRight() - 10, r.getBottom() - 10 } })
    {
        g.setColour (theme::screw);
        g.fillEllipse (p.x - 5, p.y - 5, 10, 10);
        g.setColour (theme::plateDark);
        g.drawLine (p.x - 3.5f, p.y + 2.0f, p.x + 3.5f, p.y - 2.0f, 1.4f);
    }
    paintWear (g);
}

void Panel::paintWear (juce::Graphics& g)
{
    if (wearImg.isValid()) g.drawImage (wearImg, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
}

void Panel::paintSilkscreen (juce::Graphics& g)
{
    g.setColour (theme::silk);
    g.setFont (theme::silkFont (30.0f));
    g.drawText ("blatim", juce::Rectangle<float> (L.logoX, L.logoY, 160, 34), juce::Justification::centredLeft, false);
    g.setColour (theme::silkDim);
    g.setFont (theme::silkFont (11.0f, false));
    g.drawText ("falk elektro  /  generativ ambient", juce::Rectangle<float> (L.logoX + 2, L.logoY + 34, 300, 14), juce::Justification::centredLeft, false);

    // tonmaterial-LED
    LookAndFeel::drawLed (g, { L.midiLedX - 4.5f, L.midiLedY - 4.5f, 9, 9 }, matLed);
    g.setColour (theme::silkDim);
    g.setFont (theme::silkFont (10.0f));
    g.drawText ("MIDI", juce::Rectangle<float> (L.midiLedX + 9, L.midiLedY - 7, 40, 14), juce::Justification::centredLeft, false);

    // sektioner: tunn tryckt ram med rubrik i ett avbrott
    for (const auto& s : L.sections)
    {
        const auto box = juce::Rectangle<float> (s.x, s.y, s.w, s.h);
        g.setFont (theme::silkFont (12.0f));
        const float tw = juce::GlyphArrangement::getStringWidth (theme::silkFont (12.0f), juce::String::fromUTF8 (s.label)) + 10.0f;
        g.setColour (theme::silkDim.withAlpha (0.55f));
        juce::Path frame;
        frame.startNewSubPath (box.getX() + 12 + tw, box.getY());
        frame.lineTo (box.getRight(), box.getY());
        frame.lineTo (box.getRight(), box.getBottom());
        frame.lineTo (box.getX(), box.getBottom());
        frame.lineTo (box.getX(), box.getY());
        frame.lineTo (box.getX() + 8, box.getY());
        g.strokePath (frame, juce::PathStrokeType (0.9f));
        g.setColour (theme::silk);
        g.drawText (juce::String::fromUTF8 (s.label), juce::Rectangle<float> (box.getX() + 12, box.getY() - 8, tw, 16), juce::Justification::centredLeft, false);
    }

    // rattetiketter
    g.setFont (theme::silkFont (10.5f));
    for (const auto& k : L.knobs)
    {
        const float d = diameter (k.kind);
        g.setColour (theme::silk);
        g.drawText (juce::String::fromUTF8 (k.label), juce::Rectangle<float> (k.cx - 50, k.cy + d * 0.5f + L.labelGap - 6, 100, 13), juce::Justification::centred, false);
    }
    for (const auto& t : L.toggles)
        g.drawText (juce::String::fromUTF8 (t.label), juce::Rectangle<float> (t.x - 26, t.y + L.toggleSize + 3, L.toggleSize + 52, 13), juce::Justification::centred, false);

    // lägen runt stegade vred
    g.setFont (theme::silkFont (9.0f, false));
    for (const auto& t : L.ticks)
    {
        auto* prm = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (t.param));
        if (prm == nullptr) continue;
        const auto names = prm->choices;
        const float R = L.knobStepped * 0.5f + 11.0f;
        for (int i = 0; i < names.size(); ++i)
        {
            const float a = kRotStart + (kRotEnd - kRotStart) * (float) i / (float) juce::jmax (1, names.size() - 1);
            const auto p = juce::Point<float> (t.cx, t.cy).getPointOnCircumference (R, a);
            g.setColour (theme::silkDim);
            g.drawText (names[i].toUpperCase(), juce::Rectangle<float> (p.x - 22, p.y - 6, 44, 12), juce::Justification::centred, false);
        }
    }
}

void Panel::paint (juce::Graphics& g)
{
    paintPlate (g);
    paintSilkscreen (g);
}

Editor::Editor (BlatimProcessor& p) : juce::AudioProcessorEditor (p), panel (p)
{
    setLookAndFeel (&lnf);
    panel.setLookAndFeel (&lnf);
    addAndMakeVisible (panel);
    setResizable (true, true);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) L.refW / (double) L.refH);
    setResizeLimits ((int) (L.refW * 0.7f), (int) (L.refH * 0.7f), (int) (L.refW * 1.8f), (int) (L.refH * 1.8f));
    setSize ((int) L.refW, (int) L.refH);
    startTimerHz (25);
}

Editor::~Editor()
{
    stopTimer();
    panel.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void Editor::paint (juce::Graphics& g) { g.fillAll (theme::plateDark); }

void Editor::resized()
{
    const float s = (float) getWidth() / L.refW;
    panel.setTransform (juce::AffineTransform::scale (s));
    panel.setBounds (0, 0, (int) L.refW, (int) L.refH);
}
} // namespace blatim::ui
