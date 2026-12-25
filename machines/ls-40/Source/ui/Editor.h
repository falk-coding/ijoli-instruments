#pragma once
// Editorn sätter bara ihop delarna. Positioner kommer från Layout.h, utseende från LookAndFeel/Theme.
#include "../plugin/PluginProcessor.h"
#include "Layout.h"
#include "LookAndFeel.h"
#include "ChordPage.h"
#include "PresetBar.h"
#include "guide/GuidePanel.h"
#include "SampleSlot.h"
#include "FieldMap.h"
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
    ~Panel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool tick (bool visible);                 // true = något ändrades
    void windowResized() { background.windowResized(); chordPage->windowResized(); }
    int getBackgroundBuilds() const { return background.getBuildCount(); }
    void showChords (bool);

private:
    Ls40Processor& proc;
    ijoli::look::BackgroundCache background;     // plåt, fickor, tryck, skalor och skuggor – ritas bara om när storleken ändras
    juce::Image logoImg;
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

    juce::ToggleButton pageBtn;                 // ACKORD-sidan av/på
    std::unique_ptr<ChordPage> chordPage;
    std::unique_ptr<PresetBar> presetBar;
    std::unique_ptr<ijoli::guide::Panel> guide;            // hjälpsidan, öppnas med loggan
    std::unique_ptr<ijoli::guide::LogoButton> logoBtn;
    std::vector<std::unique_ptr<LayerSlot>> slots;
    std::unique_ptr<FieldMap> fieldMap;
    std::array<bool, 4> sigLed {};
    bool runLed = false;

    bool pageOpen() const;
    void pageChanged();
    void paintBackground (juce::Graphics&, float pixelScale);
    void paintModules (juce::Graphics&, float pixelScale);
    void paintPrint (juce::Graphics&);
    void paintDisplay (juce::Graphics&);
};

class Editor : public juce::AudioProcessorEditor
{
public:
    explicit Editor (Ls40Processor&);
    ~Editor() override;
    void resized() override;
    void paint (juce::Graphics&) override;
    void refreshNow() { panel.tick (true); }                       // för testerna
    int getBackgroundBuilds() const { return panel.getBackgroundBuilds(); }
    void showChords (bool on) { panel.showChords (on); }

private:
    LookAndFeel lnf;
    Panel panel;
    std::unique_ptr<ijoli::look::Clock> clock;    // sist: stoppas först
};
} // namespace ls40::ui
