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

    const float skirt = R * (large ? 0.66f : 0.64f);
    const float flange = R * 0.8f;
    const float wallH = R * (large ? 0.1f : 0.08f);
    juce::Path chassis;
    chassis.addEllipse (c.x - flange, c.y - flange + wallH * 0.5f, flange * 2, flange * 2);
    // skugga under chassit (förskjuten nedåt = höjd)
    juce::DropShadow (juce::Colours::black.withAlpha (0.8f), juce::roundToInt (R * 0.2f), { 0, juce::roundToInt (R * 0.14f) }).drawForPath (g, chassis);

    // krage / fläns vid basen
    const auto fl = juce::Rectangle<float> (c.x - flange, c.y - flange, flange * 2, flange * 2);
    if (large)
    {
        g.setGradientFill (juce::ColourGradient (theme::metalHi.darker (0.15f), fl.getX(), fl.getY(), theme::metalLo.darker (0.3f), fl.getRight(), fl.getBottom(), false));
        g.fillEllipse (fl);
        g.setColour (juce::Colours::black.withAlpha (0.12f));
        for (float rr = skirt + 1.0f; rr < flange; rr += 1.5f) g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 0.5f);
    }
    else
    {
        g.setColour (theme::knobBody.darker (0.5f));
        g.fillEllipse (fl);
    }
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (fl, 1.0f);
    juce::Path flRim;
    flRim.addCentredArc (c.x, c.y, flange - 0.6f, flange - 0.6f, 0.0f, -2.3f, -0.1f, true);
    g.setColour (juce::Colours::white.withAlpha (large ? 0.22f : 0.08f));
    g.strokePath (flRim, juce::PathStrokeType (1.0f));

    // sidovägg: kjolen sedd lite uppifrån
    g.setColour (juce::Colours::black);
    g.fillEllipse (c.x - skirt, c.y - skirt + wallH, skirt * 2, skirt * 2);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRect (c.x - skirt, c.y, skirt * 2, wallH);
    chassis.clear();
    chassis.addEllipse (c.x - skirt, c.y - skirt, skirt * 2, skirt * 2);

    // kjol med räfflor
    g.setColour (theme::knobSkirt);
    g.fillPath (chassis);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    const int ribs = large ? 48 : 32;
    const float inner = skirt * (large ? 0.8f : 0.74f);
    for (int i = 0; i < ribs; ++i)
    {
        const float ra = a + juce::MathConstants<float>::twoPi * (float) i / (float) ribs;
        g.drawLine ({ c.getPointOnCircumference (inner, ra), c.getPointOnCircumference (skirt * 0.97f, ra) }, 0.9f);
    }
    // svag kantreflektion uppe till vänster
    juce::Path rim;
    rim.addCentredArc (c.x, c.y, skirt - 0.8f, skirt - 0.8f, 0.0f, -2.2f, -0.2f, true);
    g.setColour (juce::Colours::white.withAlpha (0.13f));
    g.strokePath (rim, juce::PathStrokeType (1.2f));

    if (stepped)
    {
        juce::Path wing;
        wing.addRoundedRectangle (-skirt * 0.3f, -skirt * 0.96f, skirt * 0.6f, skirt * 1.92f, skirt * 0.26f);
        g.setColour (theme::knobBody);
        g.fillPath (wing, juce::AffineTransform::rotation (a).translated (c));
    }

    // topp: bakelit (små) eller borstad metallkåpa (stora)
    const float top = large ? skirt * 0.62f : skirt * 0.7f;
    const auto topR = juce::Rectangle<float> (c.x - top, c.y - top, top * 2, top * 2);
    if (large)
    {
        g.setGradientFill (juce::ColourGradient (theme::metalHi, c.x - top, c.y - top, theme::metalLo, c.x + top, c.y + top, false));
        g.fillEllipse (topR);
        g.setColour (juce::Colours::black.withAlpha (0.08f));
        for (float rr = top * 0.15f; rr < top; rr += 2.0f) g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 0.6f);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawEllipse (topR, 1.2f);
    }
    else
    {
        g.setGradientFill (juce::ColourGradient (theme::knobBody.brighter (0.12f), c.x, c.y - top, theme::knobBody.darker (0.2f), c.x, c.y + top, false));
        g.fillEllipse (topR);
        juce::Path hi;
        hi.addCentredArc (c.x, c.y, top - 0.8f, top - 0.8f, 0.0f, -2.0f, -0.4f, true);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.strokePath (hi, juce::PathStrokeType (1.0f));
    }

    // vit markeringsprick på kjolens kant
    {
        const auto dp = c.getPointOnCircumference (skirt * 0.86f, a);
        g.setColour (theme::knobMark);
        g.fillEllipse (dp.x - R * 0.045f, dp.y - R * 0.045f, R * 0.09f, R * 0.09f);
    }
    // visare
    if (large)
    {
        g.setColour (juce::Colours::black.withAlpha (0.75f));
        g.drawLine ({ c.getPointOnCircumference (top * 0.2f, a), c.getPointOnCircumference (top * 0.92f, a) }, 2.0f);
        g.setColour (theme::knobMark);
        g.drawLine ({ c.getPointOnCircumference (top * 1.04f, a), c.getPointOnCircumference (skirt * 0.95f, a) }, 2.6f);
    }
    else
    {
        g.setColour (theme::knobMark);
        g.drawLine ({ c.getPointOnCircumference (skirt * 0.22f, a), c.getPointOnCircumference (skirt * 0.92f, a) }, juce::jmax (1.5f, R * 0.07f));
    }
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
