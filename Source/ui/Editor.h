#pragma once
// Editorn sätter bara ihop delarna. Positioner kommer från Layout.h, utseende från LookAndFeel/Theme.
#include "../plugin/PluginProcessor.h"
#include "Layout.h"
#include "LookAndFeel.h"
#include "SampleSlot.h"
#include "FieldMap.h"
#include "ChordPage.h"
#include "PresetBar.h"
#include "../guide/GuidePanel.h"
#include <array>
#include <memory>
#include <vector>

namespace ls40::ui
{
// Allt ritas i referensstorlek; Panel skalas som helhet.
class Panel : public juce::Component
{
public:
    explicit Panel (Ls40Processor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void tick();

private:
    Ls40Processor& proc;
    juce::Image panelImg, wearImg, logoImg, silkCache;   // silkCache: allt tryck, med ojämnhet
    std::vector<std::unique_ptr<juce::Slider>> sliders;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAtt;
    std::vector<std::unique_ptr<juce::ToggleButton>> toggles;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> toggleAtt;
    juce::String dispLeft, dispRight;
    // Display: visar parametern du vrider på (namn + värde) en stund, annars tonerna som spelas.
    std::vector<float> lastParamVals;
    int shownParam = -1;
    juce::uint32 shownAt = 0;
    bool paramReadout (juce::String& left, juce::String& right);

    std::vector<std::unique_ptr<LayerSlot>> slots;
    std::unique_ptr<FieldMap> fieldMap;
    juce::ToggleButton pageBtn;                 // CHORDS-sidan av/på
    std::unique_ptr<ChordPage> chordPage;
    std::unique_ptr<PresetBar> presetBar;
    std::unique_ptr<falk::guide::Panel> guide;            // hjälpsidan, öppnas med loggan
    std::unique_ptr<falk::guide::LogoButton> logoBtn;
    std::array<bool, 4> sigLed {};
    bool runLed = false;

    void paintPlate (juce::Graphics&);
    void paintWear (juce::Graphics&);
    void paintInsets (juce::Graphics&);
    void paintDisplay (juce::Graphics&);
    void paintSilkscreen (juce::Graphics&);
    void buildSilk();
};

class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (Ls40Processor&);
    ~Editor() override;
    void resized() override;
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override { panel.tick(); }
    LookAndFeel lnf;
    Panel panel;
};
} // namespace ls40::ui
