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

void LookAndFeel::drawVectorKnob (juce::Graphics& g, juce::Rectangle<float> r, float pos, bool stepped, int steps)
{
    const auto c = r.getCentre();
    const float R = r.getWidth() * 0.5f;

    // tryckta skalstreck på plåten
    g.setColour (theme::silkDim);
    const int marks = stepped ? juce::jmax (2, steps) : 11;
    for (int i = 0; i < marks; ++i)
    {
        const float a = kRotStart + (kRotEnd - kRotStart) * (float) i / (float) (marks - 1);
        const auto p0 = c.getPointOnCircumference (R * 0.86f, a), p1 = c.getPointOnCircumference (R * 0.98f, a);
        g.drawLine ({ p0, p1 }, (i == 0 || i == marks - 1 || stepped) ? 1.4f : 0.9f);
    }

    // kjol och kropp (matt bakelit, ingen glans)
    const float skirt = R * 0.78f, body = stepped ? R * 0.5f : R * 0.6f;
    g.setColour (theme::knobSkirt);
    g.fillEllipse (c.x - skirt, c.y - skirt, skirt * 2, skirt * 2);
    g.setColour (theme::knobBody.darker (0.3f));
    g.drawEllipse (c.x - skirt, c.y - skirt, skirt * 2, skirt * 2, 1.0f);

    if (stepped)
    {
        // vred med greppvinge
        juce::Path wing;
        wing.addRoundedRectangle (-skirt * 0.32f, -skirt * 0.95f, skirt * 0.64f, skirt * 1.9f, skirt * 0.28f);
        const float a = kRotStart + (kRotEnd - kRotStart) * pos;
        g.setColour (theme::knobBody);
        g.fillPath (wing, juce::AffineTransform::rotation (a).translated (c));
    }
    g.setColour (theme::knobBody);
    g.fillEllipse (c.x - body, c.y - body, body * 2, body * 2);
    g.setColour (juce::Colours::white.withAlpha (0.04f));
    g.drawEllipse (c.x - body + 1, c.y - body + 1, body * 2 - 2, body * 2 - 2, 1.0f);

    // visare (tryckt off-white streck)
    const float a = kRotStart + (kRotEnd - kRotStart) * pos;
    g.setColour (theme::knobMark);
    g.drawLine ({ c.getPointOnCircumference (skirt * 0.25f, a), c.getPointOnCircumference (skirt * 0.92f, a) }, juce::jmax (1.5f, R * 0.07f));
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
    drawVectorKnob (g, r, pos, stepped, steps);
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
