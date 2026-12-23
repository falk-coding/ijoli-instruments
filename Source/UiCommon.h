#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "look/Hardware.h"

// Skin: SH-812 i varmgrå pulverlack med off-white, graverat tryck och svarta cylindrar i aluminiumkrage.
// Material, ljus och rattar kommer från look/Hardware.h (gemensam för Falk Instruments-familjen);
// här finns färgerna, typsnitten och kopplingen till JUCE.
namespace sh812::ui
{
namespace colours
{
    inline const juce::Colour metal        { 0xff6b6760 };   // varmgrå pulverlack
    inline const juce::Colour metalDark    { 0xff55524c };
    inline const juce::Colour engraveDark  { 0xff2d2b28 };
    inline const juce::Colour engraveLight { 0xff8e8a82 };
    inline const juce::Colour text         { 0xffefe9d8 };   // off-white tryck
    inline const juce::Colour dimText      { 0xffcdc6b3 };
    inline const juce::Colour blackPlastic { 0xff1f1c19 };   // svart plast (rattar, knappar)
    inline const juce::Colour hairline     { 0xffd9d2bf };   // tryckta ramar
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
    inline const juce::Colour keyText    { 0xffefe8d6 };
}

inline const falk::look::Material powder { colours::metal, colours::text, juce::Colour (0xff35312c), colours::keyText,
                                           0.1f, 0.2f, 0.26f, 0.26f, 0.55f };

// Typsnitt som riktiga paneler: etiketter i smal grotesk (TeX Gyre Heros Cn), rubriker i Heros Bold,
// produktnamnet i Michroma (Eurostile-stil), monospace bara i displayer.
juce::Font panelFont (float height, bool bold = true);
juce::Font headFont (float height);
juce::Font brandFont (float height);
juce::Font monoFont (float height);
juce::Image logoMark();

// Modulens ficka i plåten med graverad rubrik uppe till vänster. depth = hur djupt den är fräst.
void drawModule (juce::Graphics&, juce::Rectangle<float> r, const juce::String& title, float depth = 0.07f, float lit = 0.14f);
// Produktnamnet (Michroma) med undertitel spärrad till samma bredd, längst upp till vänster. Returnerar bredden.
float drawBrandHeader (juce::Graphics&, juce::Rectangle<float> area, const juce::String& product, const juce::String& subtitle);
// Falk-monogrammet längst upp till höger (h = höjd).
void drawLogo (juce::Graphics&, juce::Point<float> topRight, float h);
// Det av barnen som står still ritas i bakgrunden: rattarnas skala och skugga, ljuset runt displayerna och modulernas fickor.
void drawStaticParts (juce::Graphics&, juce::Component& root, juce::Component& parent, const juce::Component* skip);
// Något som ritas i bakgrunden bytte plats eller syns/döljs.
void invalidateBackground (juce::Component&);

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

private:
    falk::look::BrushedDiscs metal;
};

// En ratt eller en väljare med namn under.
class Control : public juce::Component
{
public:
    Control (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId, const juce::String& label,
             juce::Colour colour, bool isChoice);

    void resized() override;
    int knobLimit = 1000;

private:
    juce::Label label;
    std::unique_ptr<juce::Slider> slider;
    std::unique_ptr<juce::ComboBox> combo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAttachment;
};

// En modul: ficka i plåten med rubriken inuti och en rad kontroller.
class Section : public juce::Component
{
public:
    // title är UTF-8 (å, ä, ö).
    Section (const char* titleUtf8, juce::Colour colour);

    void add (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId, const juce::String& label,
              bool isChoice = false);
    void paint (juce::Graphics&) override;         // bara noteringen, resten ligger i bakgrunden
    void paintStatic (juce::Graphics&);
    void setDepth (float d) { depth = d; }
    void resized() override;
    void setHeaderNote (const juce::String& n) { if (n != note) { note = n; repaint(); } }
    // Rattarna från och med index `first` får en egen, djupare ficka med en liten rubrik (t.ex. undertonen).
    void setKnobLimit (int size);                                     // mindre rattar = mer luft i täta rader
    void setPairs() { pairs = true; }                                 // kontrollerna hör ihop två och två

private:
    bool pairs = false;
    float depth = 0.07f;
    juce::String title, note;
    juce::Colour colour;
    std::vector<std::unique_ptr<Control>> controls;
};
} // namespace sh812::ui
