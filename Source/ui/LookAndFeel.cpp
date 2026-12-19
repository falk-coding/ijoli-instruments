#include "LookAndFeel.h"

namespace blatim::ui
{
LookAndFeel::LookAndFeel()
{
    knobSmall = assets::filmstrip ("knob_small_strip.png");
    knobLarge = assets::filmstrip ("knob_large_strip.png");
    toggleStrip = assets::filmstrip ("switch_toggle_strip.png");

    setColour (juce::Slider::textBoxTextColourId, theme::silk);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::BubbleComponent::backgroundColourId, theme::plateDark);
    setColour (juce::BubbleComponent::outlineColourId, theme::silkDim);
    setColour (juce::TooltipWindow::textColourId, theme::silk);
}

void LookAndFeel::drawVectorKnob (juce::Graphics& g, juce::Rectangle<float> r, float pos, bool stepped, int steps, bool large)
{
    const auto c = r.getCentre();
    const float R = r.getWidth() * 0.5f;
    const float a = kRotStart + (kRotEnd - kRotStart) * pos;

    // tryckta skalstreck på plåten
    g.setColour (theme::silkDim);
    const int marks = stepped ? juce::jmax (2, steps) : (large ? 21 : 11);
    for (int i = 0; i < marks; ++i)
    {
        const float m = kRotStart + (kRotEnd - kRotStart) * (float) i / (float) (marks - 1);
        const bool major = stepped || ! large || i % 2 == 0;
        const auto p0 = c.getPointOnCircumference (R * (major ? 0.88f : 0.92f), m), p1 = c.getPointOnCircumference (R * 0.995f, m);
        g.drawLine ({ p0, p1 }, major ? 1.3f : 0.8f);
    }

    // vingvred: rund bas med upphöjd, avsmalnande vinge och vit visarlinje (makro = röd)
    const auto baseCol = large ? theme::knobRed : theme::knobBody;
    const auto finCol = large ? theme::knobRedFin : theme::knobFin;
    const float rb = R * 0.7f, wall = R * 0.09f, fwall = R * 0.08f;
    juce::Path base;
    base.addEllipse (c.x - rb, c.y - rb, rb * 2, rb * 2);
    juce::DropShadow (juce::Colours::black.withAlpha (0.8f), juce::roundToInt (R * 0.16f), { 0, juce::roundToInt (R * 0.12f) }).drawForPath (g, base);
    g.setColour (baseCol.darker (1.2f));                                       // sidovägg
    g.fillEllipse (c.x - rb, c.y - rb + wall, rb * 2, rb * 2);
    g.fillRect (c.x - rb, c.y, rb * 2, wall);
    g.setGradientFill (juce::ColourGradient (baseCol.brighter (0.15f), c.x - rb * 0.4f, c.y - rb * 0.6f, baseCol.darker (0.25f), c.x + rb * 0.5f, c.y + rb, true));
    g.fillPath (base);
    juce::Path rim;
    rim.addCentredArc (c.x, c.y, rb - 0.8f, rb - 0.8f, 0.0f, -2.1f, -0.3f, true);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.strokePath (rim, juce::PathStrokeType (1.0f));


    const float L0 = rb * 0.96f, L1 = rb * 0.82f, wf = rb * 0.12f, wb = rb * 0.27f;
    juce::Path fin;
    fin.startNewSubPath (-wf, -L0); fin.lineTo (wf, -L0); fin.lineTo (wb, L1 * 0.7f);
    fin.lineTo (wb * 0.75f, L1); fin.lineTo (-wb * 0.75f, L1); fin.lineTo (-wb, L1 * 0.7f); fin.closeSubPath();
    const auto xf = juce::AffineTransform::rotation (a).translated (c);
    g.setColour (finCol.darker (1.0f));                                         // vingens sida
    g.fillPath (fin, xf.translated (0, fwall));
    for (float dy = 1.0f; dy < fwall; dy += 1.0f) g.fillPath (fin, xf.translated (0, dy));
    g.setColour (finCol);
    g.fillPath (fin, xf);

    // vit visarlinje längs åsen och ner över kanten vid spetsen
    const auto p0 = c.getPointOnCircumference (rb * 0.15f, a), p1 = c.getPointOnCircumference (L0 * 0.98f, a);
    g.setColour (theme::knobMark);
    g.drawLine ({ p0, p1 }, juce::jmax (1.4f, R * (large ? 0.07f : 0.09f)));
    g.drawLine (p1.x, p1.y, p1.x, p1.y + fwall, juce::jmax (1.4f, R * 0.07f));
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider& s)
{
    const auto kind = s.getProperties()[kKindProp].toString();
    const auto side = (float) juce::jmin (w, h);
    const auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).withSizeKeepingCentre (side, side);
    const bool stepped = kind == "stepped";
    const auto& strip = kind == "large" ? knobLarge : knobSmall;
    if (strip.frames() > 0) { strip.draw (g, r, pos); return; }
    const int steps = stepped ? juce::roundToInt ((s.getMaximum() - s.getMinimum()) / juce::jmax (1e-6, s.getInterval())) + 1 : 0;
    drawVectorKnob (g, r, pos, stepped, steps, kind == "large");
}

void LookAndFeel::drawLed (juce::Graphics& g, juce::Rectangle<float> r, bool on)
{
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (r.expanded (1.0f));
    g.setColour (on ? theme::ledOn : theme::ledOff);
    g.fillEllipse (r);
    if (on)
    {
        g.setColour (theme::ledOn.brighter (0.35f));
        g.fillEllipse (r.reduced (r.getWidth() * 0.3f).translated (-r.getWidth() * 0.08f, -r.getHeight() * 0.08f));
    }
}

void LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool down)
{
    const auto r = b.getLocalBounds().toFloat();
    const bool on = b.getToggleState();
    if (toggleStrip.frames() >= 2) { toggleStrip.draw (g, r, on ? 1.0f : 0.0f); return; }

    // reserv: fyrkantig tryckknapp med LED ovanför
    const float led = r.getWidth() * 0.18f;
    drawLed (g, { r.getCentreX() - led * 0.5f, r.getY() + 3.0f, led, led }, on);
    auto key = r.withTrimmedTop (led + 9.0f).reduced (r.getWidth() * 0.14f, 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (key, 2.0f);
    g.setColour (down ? theme::knobSkirt : theme::knobBody.brighter (0.08f));
    g.fillRoundedRectangle (key.reduced (1.5f), 1.5f);
}

void LookAndFeel::drawBubble (juce::Graphics& g, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>& body)
{
    g.setColour (theme::plateDark);
    g.fillRect (body);
    g.setColour (theme::silkDim);
    g.drawRect (body, 1.0f);
}
} // namespace blatim::ui
