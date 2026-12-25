#pragma once

#include "PluginProcessor.h"
#include "guide/GuidePanel.h"
#include "Skin.h"

namespace ad6::ui
{
// Exportområdet (DAW:ns markörer eller Från/Till takt).
struct ExportRange { double from = 0, to = 16; juce::String label, barsText; };

// En ljudremsa: rubrik (klick = provlyssna), lampa som blinkar vid slag, rattar i två kolumner.
// Flikarna Analog/Sample växlar mellan den analoga motorns rattar och sample-lagret (dra in en ljudfil).
class VoiceStrip : public juce::Component, public juce::SettableTooltipClient, public juce::FileDragAndDropTarget
{
public:
    VoiceStrip (Ad6Processor& p, int voiceIndex);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    bool refresh();   // true = något rör sig

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }
    void filesDropped (const juce::StringArray& files, int, int) override;

    void showSamplePage (bool sample);
    bool isSamplePageShown() const noexcept { return samplePage; }

private:
    void loadFile (const juce::File&);
    void browse();
    void showMenu();
    juce::Point<float> lampCentre() const { return { (float) getWidth() - 15.0f, 20.0f }; }
    void drawSampleBox (juce::Graphics&, juce::Rectangle<float>);
    float param (const char* suffix) const;

    Ad6Processor& processor;
    const int voice;
    std::vector<std::unique_ptr<Control>> controls, sampleControls, sharedControls;
    juce::TextButton analogTab { "Analog" }, sampleTab { "Sample" };
    bool samplePage = false, dragOver = false;
    juce::Rectangle<int> sampleBox, removeBox;
    int lastSampleChange = -1;
    float lastStart = -1.0f, lastDecay = -1.0f, lastBlend = -1.0f;
    ad6::SamplePtr shownSample;
    std::unique_ptr<juce::FileChooser> chooser;
    uint32_t lastHits = 0;
    float flash = 0.0f;
};

// Dragruta: drar en MIDI-fil till DAW:n. voice = ett ljud, clip = alla ljud i ett klipp, tracks = ett spår per ljud.
class MidiDragSource : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum class Kind { voice, clip, tracks };
    MidiDragSource (Ad6Processor& p, uint32_t voiceMask, Kind);
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<ExportRange()> getRange;

private:
    Ad6Processor& processor;
    const uint32_t mask;
    const Kind kind;
    bool dragging = false;
};

// Vad man redigerar när man drar på ett slag i rutnätet.
enum class EditMode { velocity = 0, probability, ratchet, nudge, cond, lock };

// Rutnätet: ett spår per ljud, 32 steg. Klick = på/av, dra på ett slag = värdet i valt läge,
// dubbelklick = tillbaka till standard.
class StepGrid : public juce::Component
{
public:
    explicit StepGrid (Ad6Processor& p);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    bool refresh();   // true = något ändrades. Under spelning målas bara de steg om som spelhuvudet lämnar och når.
    static void paintBed (juce::Graphics&, juce::Rectangle<float> grid);   // tråget med släckta steg, ritas i bakgrunden

    EditMode mode = EditMode::velocity;
    int lockParam = 0;                 // seq::Lock – vilken ratt läget Lock redigerar
    juce::Rectangle<float> cell (int voice, int step) const;
    int rowHeight() const { return getHeight() / ad6::dsp::numVoices; }

private:
    std::array<int, ad6::dsp::numVoices> playSteps() const;   // -1 = inget spelhuvud
    int stepAt (float x) const;
    juce::RangedAudioParameter* lockTarget (int voice) const;   // ratten som låset ersätter
    float lockNorm (int voice, int step) const;                 // 0..1, rattens värde om steget inte är låst
    juce::String readout() const;                               // värdet som visas medan man drar
    Ad6Processor& processor;
    int dragVoice = -1, dragStep = -1, lastPaintStep = -1;
    bool paintValue = true, wasOn = false, valueDrag = false;
    float startValue = 0.8f;
    std::array<int, ad6::dsp::numVoices> lastPlay {};
    int lastHash = 0, lastProgram = -1;
};

class SeqPanel : public juce::Component
{
public:
    explicit SeqPanel (Ad6Processor& p);
    void paintStatic (juce::Graphics&);   // ramar, tryck och stegtråg – ritas i bakgrunden, i panelens koordinater
    void resized() override;
    bool refresh();
    ExportRange computeRange() const;
    void setMode (EditMode m) { modeButtons[(size_t) m].setToggleState (true, juce::sendNotificationSync); }

private:
    struct Row
    {
        juce::TextButton seq, mute { "M" };
        juce::Slider len { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> seqA, muteA;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lenA;
        std::unique_ptr<MidiDragSource> drag;
    };

    Ad6Processor& processor;
    std::array<Row, ad6::dsp::numVoices> rows;
    StepGrid grid;
    MidiDragSource dragAll, dragTracks;
    juce::ComboBox rangeMode;
    juce::Slider fromBar { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::Slider toBar { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::Label fromLabel, toLabel;
    juce::TextButton allOn { "Seq on" }, clearButton { "Clear" }, rerollButton { "Reroll" };
    juce::TextButton midiFirst { "MIDI first" }, mapButton { "Section map" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> midiFirstA;
    bool lastResting = false;
    juce::ComboBox kitBox;
    juce::TextButton prevKit { "<" }, nextKit { ">" };
    std::array<juce::TextButton, 6> modeButtons;
    std::array<juce::TextButton, ad6::seq::numSlots> slotButtons;
    juce::TextButton chainButton;
    juce::ComboBox lockBox;
    juce::Array<juce::File> userKits;
    std::vector<int> kitOrder;           // bläddringsordning: fabrikskit >= 0, egna kit = -(index + 1)
    void rebuildKitList();
    void showCurrentKit();
    void bindRange();
    int currentUserKit() const;
    void stepKit (int delta);
    void kitChosen (int id);
    void saveKitDialog();
    void deleteKitDialog();
    void showChainMenu();
    void editChainDialog();
    void refreshSlots();
    std::vector<std::unique_ptr<Control>> grooveControls, songControls;
    juce::Rectangle<int> songArea;
    juce::String lastLabel;
    int lastProgram = -1;
};
} // namespace ad6::ui

class Ad6Editor : public juce::AudioProcessorEditor
{
public:
    explicit Ad6Editor (Ad6Processor&);
    ~Ad6Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void refreshNow() { tick (true); }
    void invalidateBackground() { background.invalidate(); repaint(); }   // något som ritas i bakgrunden bytte plats
    int getBackgroundBuilds() const noexcept { return background.getBuildCount(); }
    ijoli::guide::Panel& getGuide() noexcept { return *guide; }
    void clickLogo() { logoButton->onClick(); }
    ad6::ui::SeqPanel& getSeqPanel() noexcept { return seqPanel; }
    void showSamplePages (bool sample) { for (auto& s : strips) s->showSamplePage (sample); }

    static constexpr int earW = 0, innerW = 1120, baseWidth = innerW + 2 * earW;   // inga rackfästen (ijoli instruments-panel)
    static constexpr int voicesH = 452, seqH = 378, unitGap = 6;
    static constexpr int baseHeight = voicesH + unitGap + seqH;

private:
    bool tick (bool visible);
    void paintBackground (juce::Graphics&, float pixelScale);

    Ad6Processor& processor;
    ad6::ui::LookAndFeel lnf;
    juce::TooltipWindow tooltipWindow { this, 700 };
    juce::Label brandHotspot;   // osynlig yta över loggan: tooltip med versionen
    juce::Component content;
    std::vector<std::unique_ptr<ad6::ui::VoiceStrip>> strips;
    std::vector<std::unique_ptr<ad6::ui::Control>> globals, rumbleControls;
    juce::Rectangle<int> rumbleArea;
    ad6::ui::SeqPanel seqPanel;
    std::unique_ptr<ijoli::guide::Panel> guide;            // hjälpsidan, öppnas med ijoli-loggan
    std::unique_ptr<ijoli::guide::LogoButton> logoButton;
    void buildGuide();
    ijoli::look::BackgroundCache background;
    juce::Image plateTile;
    float plateTileScale = 0.0f;
    std::unique_ptr<ijoli::look::Clock> clock;   // sist: stoppas först

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Ad6Editor)
};
