#pragma once
// Egen LookAndFeel – ingen standard-JUCE-design. Allt ritas i kod med look/Hardware.h.
// Det som står still (skala, skugga, text) ritas i panelens bakgrund, bara själva rattkroppen och knapparna här.
#include "Assets.h"
#include "Theme.h"

namespace ls40::ui
{
// Rattens typ sätts som egenskap på slidern: slider.getProperties().set (kKindProp, "wing"|"macro"|"silver")
inline constexpr const char* kKindProp = "ls40Kind";
inline constexpr float kRotStart = juce::MathConstants<float>::pi * 1.25f;   // -135°
inline constexpr float kRotEnd   = juce::MathConstants<float>::pi * 2.75f;   // +135°
inline constexpr float kLampTop  = 8.0f;    // så mycket högre är knapparnas yta än måttet i Layout.h (plats för lampans ljusgård)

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

    // Delar som panelen, sidorna och luckorna också använder.
    static void drawTag (juce::Graphics&, const juce::String&, juce::Point<float> centre);               // inverterad etikett under en knapp
    static void drawTextKey (juce::Graphics&, juce::Rectangle<float>, const juce::String&, bool down);   // knapp med tryckt text
    static void drawLampKey (juce::Graphics&, juce::Rectangle<float>, const juce::String&, bool on);     // låsande knapp med lampa
    static void drawArrow (juce::Graphics&, juce::Point<float> tip, bool right, juce::Colour, float size = 3.0f);

private:
    ijoli::look::BrushedDiscs metal;
};
} // namespace ls40::ui
