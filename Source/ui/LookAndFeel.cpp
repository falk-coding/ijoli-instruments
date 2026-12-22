#include "LookAndFeel.h"

namespace mdl4::ui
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
    // presetlistan: svart glas med bärnstenstext, som displayerna
    setColour (juce::PopupMenu::backgroundColourId, theme::dispGlass);
    setColour (juce::PopupMenu::textColourId, theme::dispOn);
    setColour (juce::PopupMenu::headerTextColourId, theme::dispOn);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, theme::dispOn);
    setColour (juce::PopupMenu::highlightedTextColourId, theme::dispGlass);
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

    if (large)
    {
        // makroratt: räfflad svart bakelit med fläns och aluminiumtopp (som 5210E)
        const float rf = R * 0.8f, rb = R * 0.68f, rc = rb * 0.78f, wall = R * 0.12f;
        juce::Path fl;
        fl.addEllipse (c.x - rf, c.y - rf, rf * 2, rf * 2);
        juce::DropShadow (juce::Colours::black.withAlpha (0.85f), juce::roundToInt (R * 0.14f), { 0, juce::roundToInt (R * 0.09f) }).drawForPath (g, fl);
        g.setColour (juce::Colour (0xff0a0908));
        g.fillEllipse (c.x - rf, c.y - rf + wall * 0.5f, rf * 2, rf * 2);
        g.setColour (juce::Colour (0xff1a1815));
        g.fillPath (fl);
        juce::Path body;
        for (int k = 0; k <= 360; ++k)
        {
            const float t = juce::MathConstants<float>::twoPi * (float) k / 360.0f;
            const float rr = rb * (1.0f - 0.15f * std::pow (std::abs (std::cos (10.0f * (t - a) * 0.5f)), 6.0f));
            const auto p = c.getPointOnCircumference (rr, t);
            if (k == 0) body.startNewSubPath (p); else body.lineTo (p);
        }
        body.closeSubPath();
        g.setColour (juce::Colour (0xff0c0b0a));
        for (float dy = wall; dy > 0.0f; dy -= 1.0f) g.fillPath (body, juce::AffineTransform::translation (0, dy));
        g.setColour (juce::Colour (0xff2a2723));
        g.fillPath (body);
        const auto capR = juce::Rectangle<float> (c.x - rc, c.y - rc, rc * 2, rc * 2);
        juce::ColourGradient al (juce::Colour (0xffd2cdc4), capR.getX(), capR.getY(), juce::Colour (0xff8c877e), capR.getRight(), capR.getBottom(), false);
        al.addColour (0.35, juce::Colour (0xff9e998f));
        al.addColour (0.6, juce::Colour (0xffcfcac1));
        g.setGradientFill (al);
        g.fillEllipse (capR);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawEllipse (capR, 1.0f);
        g.setColour (theme::knobMark);
        g.drawLine ({ c.getPointOnCircumference (rc * 1.04f, a), c.getPointOnCircumference (rf * 0.97f, a) }, juce::jmax (1.5f, R * 0.06f));
        return;
    }

    // vingvred: rund bas med upphöjd, avsmalnande vinge och vit visarlinje
    const auto baseCol = theme::knobBody;
    const auto finCol = theme::knobFin;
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
    g.drawLine ({ p0, p1 }, juce::jmax (1.4f, R * 0.09f));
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
    // svart infattning; släckt = nästan svart lins, tänd = tydlig bärnsten med ljus lins (ingen glow)
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.fillEllipse (r.expanded (1.5f));
    g.setColour (on ? theme::ledOn : theme::ledOff);
    g.fillEllipse (r);
    const float w = r.getWidth();
    if (on)
    {
        g.setColour (theme::ledOn.brighter (0.2f));
        g.fillEllipse (r.reduced (w * 0.15f));
        g.setColour (juce::Colour (0xfffcd696));
        g.fillEllipse (r.getX() + w * 0.24f, r.getY() + w * 0.18f, w * 0.31f, w * 0.3f);
    }
    else
    {
        g.setColour (juce::Colours::white.withAlpha (0.09f));
        g.fillEllipse (r.getX() + w * 0.26f, r.getY() + w * 0.2f, w * 0.24f, w * 0.22f);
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
    g.setColour (juce::Colours::black.withAlpha (0.8f));                        // hålet i plåten
    g.fillRoundedRectangle (key, 2.0f);
    if (on || down)
    {
        // nedtryckt: djupt försänkt, mörk yta, skugga i överkant
        const auto face = key.reduced (3.5f).withTrimmedTop (1.0f);
        g.setColour (theme::knobBody.darker (0.2f));
        g.fillRoundedRectangle (face, 1.5f);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRect (face.withHeight (2.5f));
    }
    else
    {
        // uppe: ljusare yta med ljus överkant och synlig sida
        const auto face = key.reduced (1.2f).withTrimmedBottom (2.2f);
        g.setColour (theme::knobBody.darker (0.3f));
        g.fillRoundedRectangle (face.translated (0.0f, 1.6f), 1.5f);
        g.setColour (theme::knobFin.brighter (0.25f));
        g.fillRoundedRectangle (face, 1.5f);
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.fillRect (face.reduced (2.0f, 0.0f).withHeight (1.0f).translated (0.0f, 1.0f));
    }
}

void LookAndFeel::drawBubble (juce::Graphics& g, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>& body)
{
    g.setColour (theme::plateDark);
    g.fillRect (body);
    g.setColour (theme::silkDim);
    g.drawRect (body, 1.0f);
}
} // namespace mdl4::ui
