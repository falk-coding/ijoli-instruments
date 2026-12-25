#pragma once

#include "UiCommon.h"
#include "PluginProcessor.h"
#include "PolyPanel.h"

namespace sh812::ui
{
// Stegrutnät: On, Accent, Tie, Pitch, Prob, Gate × upp till 64 steg, 32 i taget.
class StepGrid : public juce::Component
{
public:
    explicit StepGrid (Sh812Processor& p);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

    // Anropas av klockan. Målar bara om de steg som spelhuvudet lämnar och når. true = det flyttade sig.
    bool updatePlayhead();
    void paintBed (juce::Graphics&) const;   // tråg, släckta steg och radnamn – ritas i bakgrunden

    // Sidan som visas: 0 = steg 1-32, 1 = 33-64. Sida 2 finns bara när någon längd är över 32.
    void setPage (int p) { if (p != page) { page = p; repaint(); } }
    int getPage() const noexcept { return page; }
    bool needsPages() const;
    int playingPage() const;    // -1 = står still

    static constexpr int labelWidth = 58;

private:
    enum Row { rowOn = 0, rowAccent, rowTie, rowPitch, rowProb, rowGate, numRows };

    int stepAt (float x) const;
    int rowAt (float y) const;
    juce::Rectangle<float> cell (int row, int step) const;
    int laneLength (int row) const;
    void applyAt (const juce::MouseEvent& e, bool isDown);

    Sh812Processor& processor;
    int page = 0;
    std::array<int, numRows> playColumns() const;   // kolumnen som spelas per rad på den här sidan, -1 = ingen
    std::array<int, numRows> lastColumns {};
    int dragRow = -1, dragStep = -1, startPitch = 0;
    bool paintValue = true;
};

// En ratt 1-64 för två parametrar: grunden (1-32, gamla projekt) och tillägget (0-32).
class StepsControl : public juce::Component
{
public:
    StepsControl (juce::AudioProcessorValueTreeState& apvts, const char* baseId, const char* extraId, const juce::String& text);
    void resized() override;
    void setSteps (int steps);

private:
    void write (int steps);
    void read();

    juce::RangedAudioParameter& base;
    juce::RangedAudioParameter& extra;
    juce::Label label;
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
    bool writing = false, dragging = false;
    std::unique_ptr<juce::ParameterAttachment> baseAttachment, extraAttachment;
};

// Ytan man drar MIDI-klippet från.
class DragBox : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit DragBox (Sh812Processor& p);

    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    // Räknar ut exportområdet och texten som visas.
    struct Range { double from = 0, to = 16; juce::String label, fileName; bool fromLocators = false; };
    std::function<Range()> getRange;

private:
    Sh812Processor& processor;
    bool dragging = false;
};

class SeqPanel : public juce::Component
{
public:
    explicit SeqPanel (Sh812Processor& p);

    void paintStatic (juce::Graphics&);   // fickor, rubriker och stegtråg – ritas i bakgrunden, i panelens koordinater
    void resized() override;

    // Klockan i editorn. true = något rör sig.
    bool refresh();
    // Kopplar om export-inställningarna efter att ett sparat läge laddats.
    void bindState();

private:
    DragBox::Range computeRange() const;
    void updatePolyVisibility();

    Sh812Processor& processor;
    void refreshMeet();

    std::vector<std::unique_ptr<Control>> controls;
    std::vector<std::unique_ptr<StepsControl>> stepControls;   // Steps, Acc steps, Gate steps
    std::vector<juce::Component*> controlOrder;
    // Meet: raden under rutnätet.
    juce::Label meetLabel, meetInfo;
    juce::Slider meetBars { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> meetAttachment;
    juce::TextButton meetFix;
    juce::TextButton pageA { "1-32" }, pageB { "33-64" };
    int meetSuggestion = 0;
    StepGrid grid;
    PolyPanel poly;
    std::vector<std::unique_ptr<juce::TextButton>> ratioButtons;
    bool polyVisible = false;
    DragBox dragBox;

    juce::ComboBox rangeMode;
    juce::Slider fromBar { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::Slider toBar { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::Label fromLabel, toLabel, rangeInfo, bypassLabel;
    juce::TextButton reenableButton { "Re-enable" }, mapButton { "Section map" };

    // Låt (song): Evolve, Fills, Phrase – gör långa exporter levande.
    std::vector<std::unique_ptr<Control>> songControls;
    juce::Rectangle<int> songArea;
    // Ackordföljd (ijoli::harm): Progression, Scale, Bars.
    std::vector<std::unique_ptr<Control>> chordControls;
    juce::Rectangle<int> chordArea;

    juce::Slider euclidHits { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::Slider euclidRotate { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::Label hitsLabel, rotateLabel;
    juce::TextButton euclidButton { "Euclid" }, initButton { "Init" };

    juce::String lastInfo;
    int lastLaneHash = -1;
    bool lastBypassVisible = false;
};
} // namespace sh812::ui
