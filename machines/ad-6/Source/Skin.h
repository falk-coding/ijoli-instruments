#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "look/Hardware.h"

// Skin: AD-6 som provbänk i askgrå hammarlack med svart tryck. Material, ljus och rattar kommer från look/Hardware.h
// (gemensam för Falk Instruments-familjen); här finns färgerna, typsnitten och kopplingen till JUCE.
namespace ad6::ui
{
namespace colours
{
    inline const juce::Colour metal        { 0xff9da39f };   // askgrå plåt (sval, lite grönblå – östeuropeisk instrumentlack)
    inline const juce::Colour metalDark    { 0xff8b918d };
    inline const juce::Colour engraveDark  { 0xff3c403e };
    inline const juce::Colour engraveLight { 0xffc3c8c4 };
    inline const juce::Colour text         { 0xff191c1b };   // svart tryck
    inline const juce::Colour dimText      { 0xff2f3432 };
    inline const juce::Colour keyText      { 0xffebe5d4 };   // ljus text på svarta knappar och mörka menyer
    inline const juce::Colour blackPlastic { 0xff1f1c19 };   // svart plast (rattar, knappar)
    inline const juce::Colour hairline     { 0xff262a28 };   // tryckta ramar
    inline const juce::Colour lampRed      { 0xffd67c26 };   // LED tänd (varm bärnsten)
    inline const juce::Colour lampRedOff   { 0xff281d15 };
    inline const juce::Colour lampAmber    { 0xffe0943c };
    inline const juce::Colour lampAmberOff { 0xff281d15 };
    inline const juce::Colour dispGlass    { 0xff160f0a };   // displayens mörka glas
    inline const juce::Colour dispOn       { 0xffe0943c };   // bärnstenstext i displayer

    // Namn som resten av GUI-koden använder.
    inline const juce::Colour background = metalDark;
    inline const juce::Colour panel      = metal;
    inline const juce::Colour panelEdge  = engraveLight;
    inline const juce::Colour accent     = lampRed;
    inline const juce::Colour accent2    = lampAmber;
    inline const juce::Colour knobCap    { 0xffcfcabd };   // ljus topp på Level och Volume
}

inline const falk::look::Material hammer { colours::metal, colours::text, juce::Colour (0xff3a3530), colours::keyText };

// Typsnitt som riktiga paneler: etiketter i smal grotesk (TeX Gyre Heros Cn), rubriker i Heros Bold,
// produktnamnet i Michroma (Eurostile-stil), monospace bara i displayer.
juce::Font panelFont (float height, bool bold = true);
juce::Font headFont (float height);
juce::Font brandFont (float height);
juce::Font monoFont (float height);
juce::Image logoMark();

// Produktnamnet (Michroma) med undertitel spärrad till samma bredd, längst upp till vänster. Returnerar bredden.
float drawBrandHeader (juce::Graphics&, juce::Rectangle<float> area, const juce::String& product, const juce::String& subtitle);
// Falk-monogrammet längst upp till höger (h = höjd).
void drawLogo (juce::Graphics&, juce::Point<float> topRight, float h);
// Det av barnen som står still ritas i bakgrunden: rattarnas skala och skugga, och ljuset runt displayerna.
void drawStaticParts (juce::Graphics&, juce::Component& root, juce::Component& parent, const juce::Component* skip);

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    void drawLabel (juce::Graphics&, juce::Label&) override;
};

// En ratt eller en väljare med namn under.
class Control : public juce::Component
{
public:
    Control (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId, const juce::String& label,
             juce::Colour colour, bool isChoice);

    void resized() override;
    void setKnobSize (int px) { knobSize = px; resized(); }   // 0 = så stor som får plats

private:
    int knobSize = 0;
    juce::Label label;
    std::unique_ptr<juce::Slider> slider;
    std::unique_ptr<juce::ComboBox> combo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAttachment;
};
} // namespace ad6::ui
