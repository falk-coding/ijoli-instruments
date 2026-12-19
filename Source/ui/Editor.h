#pragma once
// Editorn sätter bara ihop delarna. Positioner kommer från Layout.h, utseende från LookAndFeel/Theme.
#include "../plugin/PluginProcessor.h"
#include "Layout.h"
#include "LookAndFeel.h"
#include "ChordPage.h"
#include <memory>
#include <vector>

namespace modell4::ui
{
// Allt ritas i referensstorlek; Panel skalas som helhet.
class Panel : public juce::Component
{
public:
    explicit Panel (Modell4Processor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void tick();

private:
    Modell4Processor& proc;
    juce::Image panelImg, wearImg, logoImg, silkCache;   // silkCache: allt tryck, med ojämnhet
    std::vector<std::unique_ptr<juce::Slider>> sliders;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAtt;
    std::vector<std::unique_ptr<juce::ToggleButton>> toggles;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> toggleAtt;
    juce::String dispLeft, dispRight;
    juce::ToggleButton pageBtn;                 // ACKORD-sidan av/på
    std::unique_ptr<ChordPage> chordPage;
    bool matLed = false;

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
    explicit Editor (Modell4Processor&);
    ~Editor() override;
    void resized() override;
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override { panel.tick(); }
    LookAndFeel lnf;
    Panel panel;
};
} // namespace modell4::ui
