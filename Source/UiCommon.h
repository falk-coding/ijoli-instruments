#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_utils/juce_audio_utils.h>

// Skin: Falk Instruments-familjen (samma rattar, knappar, LED:er och typsnitt som mdl4 och LS-40).
// SH-812: grånad, varmgrå plåt (åldrad lack), off-white tryck, svarta visarrattar, bärnstens-LED, svart display.
namespace sh812::ui
{
namespace colours
{
    inline const juce::Colour metal        { 0xff6e6a63 };   // grånad plåt
    inline const juce::Colour metalDark    { 0xff55524c };
    inline const juce::Colour engraveDark  { 0xff2d2b28 };
    inline const juce::Colour engraveLight { 0xff8e8a82 };
    inline const juce::Colour text         { 0xffebe5d4 };   // off-white tryck
    inline const juce::Colour dimText      { 0xffcdc6b3 };
    inline const juce::Colour blackPlastic { 0xff1f1c19 };   // svart plast (rattar, knappar)
    inline const juce::Colour hairline     { 0xffd9d2bf };   // tryckta ramar
    inline const juce::Colour lampRed      { 0xffd67c26 };   // LED tänd (varm bärnsten, ingen glow)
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
    inline const juce::Colour knobBody   { 0xff1f1c19 };
}

// Typsnitt som riktiga paneler: etiketter i smal grotesk (TeX Gyre Heros Cn), rubriker i Heros Bold,
// produktnamnet i Michroma (Eurostile-stil), monospace bara i displayer.
juce::Font panelFont (float height, bool bold = true);
juce::Font headFont (float height);
juce::Font brandFont (float height);
juce::Font monoFont (float height);
juce::Image logoMark();

// Graverad ram: mörk linje upptill/vänster, ljus nedtill/höger (nedsänkt i plåten).
void drawEngravedBox (juce::Graphics&, juce::Rectangle<float> r, float alpha = 1.0f);
// Stjärnskruv/spårskruv.
void drawScrew (juce::Graphics&, juce::Point<float> centre, float radius, float slotAngle);
// LED i svart infattning: släckt nästan svart, tänd bärnsten med ljus lins (ingen glow).
void drawLamp (juce::Graphics&, juce::Rectangle<float> r, juce::Colour lit, juce::Colour off, bool on, float alpha = 1.0f);
// Sektionsram: tryckt ram med rubriken centrerad i överkanten (— VCO 1 —).
// note = kort text i bärnsten längst till höger (t.ex. röster i bruk).
void drawSectionFrame (juce::Graphics&, juce::Rectangle<float> r, const juce::String& title, const juce::String& note = {});
// Produktnamnet (Michroma) med undertitel spärrad till samma bredd, längst upp till vänster. Returnerar bredden.
float drawBrandHeader (juce::Graphics&, juce::Rectangle<float> area, const juce::String& product, const juce::String& subtitle);
// Falk-monogrammet längst upp till höger (h = höjd).
void drawLogo (juce::Graphics&, juce::Point<float> topRight, float h);
// Matt, fläckig och lite sliten plåttextur (genereras en gång).
juce::Image makePanelTexture (int width, int height);
// Fint korn som läggs svagt över allt (ojämnt tryck) – ARGB.
juce::Image makeGrimeOverlay (int width, int height);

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

private:
    juce::Label label;
    std::unique_ptr<juce::Slider> slider;
    std::unique_ptr<juce::ComboBox> combo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAttachment;
};

// Titel skrivs "SVENSKA|English" (engelskan visas inom parentes).
class Section : public juce::Component
{
public:
    // title är UTF-8 (å, ä, ö).
    Section (const char* titleUtf8, juce::Colour colour);

    void add (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId, const juce::String& label,
              bool isChoice = false);
    void paint (juce::Graphics&) override;
    void resized() override;
    void setHeaderNote (const juce::String& n) { if (n != note) { note = n; repaint(); } }
    // Rattarna från och med index `first` ramas in som en grupp med en liten rubrik (t.ex. undertonen).
    void setGroup (int first, const juce::String& caption) { groupFirst = first; groupCaption = caption; repaint(); }

private:
    int groupFirst = -1;
    juce::String groupCaption;
    juce::String title, note;
    juce::Colour colour;
    std::vector<std::unique_ptr<Control>> controls;
};
} // namespace sh812::ui
