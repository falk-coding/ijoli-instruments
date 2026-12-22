#pragma once
// ACKORD-sidan: välj tonart och läge, dra ut ackord eller progressioner som MIDI-klipp
// (varje ton utskriven) till DAW:ens sequencer, eller spara som .mid.
#include "../plugin/PluginProcessor.h"
#include "../music/Theory.h"
#include "LookAndFeel.h"
#include <memory>

namespace ls40::ui
{
class ChordPage : public juce::Component
{
public:
    ChordPage (Ls40Processor&, juce::Image panelImage);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void refresh();              // anropas av panelens timer: markörer, tempo och låtform kan ändras utifrån

private:
    Ls40Processor& proc;
    juce::Image panelImg;
    // det som sparas/dras: 0..6 = ackord, 7..15 = fabriksföljder, 16 = egen följd, 17 = hela låten
    static constexpr int kProg = 7, kOwn = kProg + falk::harm::numProgressions, kSong = kOwn + 1, kProgTiles = falk::harm::numProgressions + 1;
    int selected = 0;
    juce::String seen;           // senast ritade värden utifrån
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
    void save();

    int prog() const;                         // vald följd i låten (0..kProgTiles-1, sista = egen)
    void setProg (int i);
    std::vector<int> own() const;             // egen följd (skalsteg)
    void setOwn (const std::vector<int>&);
    std::vector<int> degrees (int progIndex) const;
    int barsPerChord() const;
    int form() const;
    void stepForm (int dir);
    void stepLength (int dir);
    void stepBars (int dir);
    juce::MidiFile makeFile (int tile, juce::String& name) const;
    juce::Rectangle<float> clearArea() const;
    void paintSong (juce::Graphics&);

    void paintInset (juce::Graphics&, juce::Rectangle<float>) const;
    void paintSelector (juce::Graphics&, juce::Rectangle<float>, const juce::String& label, const juce::String& value) const;
    void paintMiniKeys (juce::Graphics&, juce::Rectangle<float>, const std::vector<int>& notes) const;
};
} // namespace ls40::ui
