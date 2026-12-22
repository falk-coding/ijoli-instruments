#pragma once
// Egen LookAndFeel – ingen standard-JUCE-design. Använder bilder från assets/ när de finns,
// annars en vektorversion i samma stil (med skugga, räfflor och kantreflektion).
#include "Assets.h"
#include "Theme.h"

namespace ls40::ui
{
// Rattens typ sätts som egenskap på slidern: slider.getProperties().set (kKindProp, "small"|"large"|"stepped")
inline constexpr const char* kKindProp = "ls40Kind";
inline constexpr float kRotStart = juce::MathConstants<float>::pi * 1.25f;   // -135°
inline constexpr float kRotEnd   = juce::MathConstants<float>::pi * 2.75f;   // +135°

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>& tip, const juce::Rectangle<float>& body) override;
    juce::Font getSliderPopupFont (juce::Slider&) override { return theme::labelFont (13.0f, false); }
    juce::Font getPopupMenuFont() override { return theme::labelFont (15.0f, false); }
    int getSliderPopupPlacement (juce::Slider&) override { return juce::BubbleComponent::above; }

    // Vektorreserv (används när en PNG saknas).
    static void drawVectorKnob (juce::Graphics&, juce::Rectangle<float> r, float pos, bool stepped, int steps, bool large);
    static void drawLed (juce::Graphics&, juce::Rectangle<float> r, bool on);

private:
    assets::Filmstrip knobSmall, knobLarge, toggleStrip;
};
} // namespace ls40::ui
