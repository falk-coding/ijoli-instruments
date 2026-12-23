#pragma once

#include "UiCommon.h"
#include "PluginProcessor.h"

// Polyrytm-läget: fyra spår som slår N gånger per cykel (eller delar Rate-klockan).
// Ringarna visar var slagen ligger och var rytmerna möts.
namespace sh812::ui
{
juce::Colour polyLaneColour (int lane);

class PolyRings : public juce::Component
{
public:
    explicit PolyRings (Sh812Processor& p) : processor (p) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;

private:
    Sh812Processor& processor;
};

// Spårets tonhöjdssteg (1–8). Dra upp/ner = halvtoner, dubbelklick = 0.
class LaneSteps : public juce::Component, public juce::SettableTooltipClient
{
public:
    LaneSteps (Sh812Processor& p, int laneIndex);

    void paint (juce::Graphics&) override;
    void refresh();   // målar om bara när spelhuvudet byter steg
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    int cellAt (float x) const;
    int playIndex() const;
    int lastPlay = -1;
    juce::Rectangle<float> cell (int i) const;

    Sh812Processor& processor;
    const int lane;
    int dragCell = -1, startPitch = 0;
};

class PolyPanel : public juce::Component
{
public:
    explicit PolyPanel (Sh812Processor& p);
    ~PolyPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool refresh();   // klockan i editorn, true = något rör sig

    // Snabbval. Sätter spårens parametrar (tonhöjdsstegen lämnas orörda).
    struct LaneSetup { bool on; int type, pulses, hits, pitch; };
    void applySetup (std::initializer_list<LaneSetup> lanes);
    void resetAll();

private:
    struct Row
    {
        juce::TextButton on;
        juce::ComboBox type;
        juce::Slider pulses { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
        juce::Slider hits { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
        juce::Slider pitch { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
        juce::Slider steps { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
        std::unique_ptr<LaneSteps> notes;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onA;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> typeA;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> pulsesA, hitsA, pitchA, stepsA;
    };

    void setParam (const char* id, float value);

    Sh812Processor& processor;
    PolyRings rings;
    std::array<Row, seq::polyLanes> rows;
    juce::Rectangle<int> headerArea;
    std::array<int, 7> columnX {}, columnW {};
    double lastPpq = -2.0;
};
} // namespace sh812::ui
