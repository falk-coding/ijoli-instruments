#pragma once
// ACKORD-sidan: välj tonart och läge, dra ut ackord eller progressioner som MIDI-klipp
// (varje ton utskriven) till DAW:ens sequencer, eller spara som .mid.
#include "../plugin/PluginProcessor.h"
#include "../music/Theory.h"
#include "LookAndFeel.h"
#include <memory>

namespace modell4::ui
{
class ChordPage : public juce::Component
{
public:
    ChordPage (Modell4Processor&, juce::Image panelImage);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

private:
    Modell4Processor& proc;
    juce::Image panelImg;
    int selected = 0;            // 0..6 = ackord, 7..10 = progression
    bool dragStarted = false;
    std::unique_ptr<juce::FileChooser> chooser;

    int key() const;
    int mode() const;
    void setKey (int k);
    void setMode (int m);

    juce::Rectangle<float> chordTile (int i) const;
    juce::Rectangle<float> progTile (int i) const;
    juce::Rectangle<float> local (float x, float y, float w, float h) const;
    int hitTile (juce::Point<float> p) const;
    std::vector<std::vector<int>> tileChords (int tile, int& barsEach, juce::String& name) const;
    void save();

    void paintInset (juce::Graphics&, juce::Rectangle<float>) const;
    void paintSelector (juce::Graphics&, juce::Rectangle<float>, const juce::String& label, const juce::String& value) const;
    void paintMiniKeys (juce::Graphics&, juce::Rectangle<float>, const std::vector<int>& notes) const;
};
} // namespace modell4::ui
