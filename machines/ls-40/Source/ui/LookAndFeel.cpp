#include "LookAndFeel.h"

namespace ls40::ui
{
namespace look = ijoli::look;

LookAndFeel::LookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, theme::dispOn);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::BubbleComponent::backgroundColourId, theme::dispGlass);
    setColour (juce::BubbleComponent::outlineColourId, theme::dispOn.withAlpha (0.5f));
    setColour (juce::TooltipWindow::backgroundColourId, theme::dispGlass);
    setColour (juce::TooltipWindow::outlineColourId, theme::dispOn.withAlpha (0.5f));
    setColour (juce::TooltipWindow::textColourId, theme::dispOn);
    // presetlistan: svart glas med bärnstenstext, som displayerna
    setColour (juce::PopupMenu::backgroundColourId, theme::dispGlass);
    setColour (juce::PopupMenu::textColourId, theme::dispOn);
    setColour (juce::PopupMenu::headerTextColourId, theme::dispOn);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, theme::dispOn);
    setColour (juce::PopupMenu::highlightedTextColourId, theme::dispGlass);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider& s)
{
    const auto kind = s.getProperties()[kKindProp].toString();
    const auto side = (float) juce::jmin (w, h);
    const auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).withSizeKeepingCentre (side, side);
    const float a = kRotStart + (kRotEnd - kRotStart) * pos;
    if (kind == "macro")       look::drawMacroKnob (g, r, a, metal, theme::macroKnob);
    else if (kind == "silver") look::drawCollarKnob (g, r, a, metal, true);
    else                       look::drawWingKnob (g, r, a, theme::wingBody, theme::wingFin);
}

void LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool down)
{
    const auto r = b.getLocalBounds().toFloat().withTrimmedTop (kLampTop);
    const bool on = b.getToggleState(), small = r.getHeight() < 40.0f;
    const auto cap = small ? juce::Rectangle<float> (4.0f, 9.0f, 26.0f, 25.0f) : juce::Rectangle<float> (7.0f, 16.0f, 34.0f, 30.0f);
    look::drawKey (g, cap + r.getPosition(), theme::key, on || down, highlighted);
    look::drawLamp (g, { r.getCentreX(), r.getY() + (small ? 2.0f : 7.0f) }, small ? 3.0f : 4.0f, on ? 1.0f : 0.0f);
}

void LookAndFeel::drawTag (juce::Graphics& g, const juce::String& s, juce::Point<float> centre)
{
    const auto f = theme::em (theme::labelFont (10.0f), 10.0f);
    const auto box = juce::Rectangle<float> (juce::GlyphArrangement::getStringWidth (f, s) + 9.0f, 12.0f).withCentre (centre);
    g.setColour (theme::silk.withAlpha (0.9f));
    g.fillRoundedRectangle (box, 1.0f);
    g.setColour (theme::plate);
    g.setFont (f);
    g.drawText (s, box, juce::Justification::centred, false);
}

void LookAndFeel::drawTextKey (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& s, bool down)
{
    look::drawKey (g, r, theme::key, down);
    g.setColour (theme::keyInk);
    g.setFont (theme::em (theme::labelFont (10.0f), 10.0f));
    g.drawText (s, r.translated (0.0f, down ? 0.6f : -0.6f), juce::Justification::centred, false);
}

void LookAndFeel::drawLampKey (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& s, bool on)
{
    look::drawKey (g, r, theme::key, on);
    g.setColour (theme::keyInk.withAlpha (on ? 1.0f : 0.8f));
    g.setFont (theme::em (theme::labelFont (10.0f), 10.0f));
    g.drawText (s, r.withTrimmedLeft (13.0f).translated (0.0f, on ? 0.6f : -0.6f), juce::Justification::centred, false);
    juce::Graphics::ScopedSaveState save (g);
    g.reduceClipRegion (r.getSmallestIntegerContainer());
    look::drawLamp (g, { r.getX() + 11.0f, r.getCentreY() + (on ? 0.6f : 0.0f) }, 3.2f, on ? 1.0f : 0.0f);
}

void LookAndFeel::drawArrow (juce::Graphics& g, juce::Point<float> c, bool right, juce::Colour colour, float size)
{
    const float d = right ? size : -size;
    juce::Path p;
    p.addTriangle (c.x + d, c.y, c.x - d * 0.75f, c.y - size, c.x - d * 0.75f, c.y + size);
    g.setColour (colour);
    g.fillPath (p);
}

void LookAndFeel::drawBubble (juce::Graphics& g, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>& body)
{
    g.setColour (theme::dispGlass);
    g.fillRect (body);
    g.setColour (theme::dispOn.withAlpha (0.5f));
    g.drawRect (body, 1.0f);
}
} // namespace ls40::ui
