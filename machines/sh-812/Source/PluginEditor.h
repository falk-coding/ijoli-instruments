#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "guide/GuidePanel.h"

#include "UiCommon.h"
#include "SeqPanel.h"

class Sh812Editor : public juce::AudioProcessorEditor
{
public:
    explicit Sh812Editor (Sh812Processor&);
    ~Sh812Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // Synthenheten + (utfällbara) sekvenser- och klaviaturenheter, var och en en egen plåt med skruvar i hörnen.
    static constexpr int earW = 0;                          // inga rackfästen (ijoli instruments-panel)
    static constexpr int innerW = 1120;                     // panelens bredd mellan fästena
    static constexpr int baseWidth = innerW + 2 * earW;
    static constexpr int synthH = 542, modH = 118, seqH = 376, keysH = 74, unitGap = 6;
    static constexpr int baseHeight = synthH + unitGap + modH + unitGap + seqH + unitGap + keysH;   // allt utfällt

    // Fäll ut/in sekvenser och klaviatur (sparas i projektet).
    void setPanelsVisible (bool sequencer, bool keyboard, bool modulation);
    int currentBaseHeight() const;
    // Uppdatera GUI:t direkt i stället för att vänta på timern (tester/skärmdumpar).
    void refreshNow() { tick (true); }
    void invalidateBackground() { background.invalidate(); repaint(); }   // något som ritas i bakgrunden bytte plats
    int getBackgroundBuilds() const noexcept { return background.getBuildCount(); }
    ijoli::guide::Panel& getGuide() noexcept { return *guide; }
    void clickLogo() { logoButton->onClick(); }

private:
    bool tick (bool visible);   // true = något ändrades
    void paintBackground (juce::Graphics&, float pixelScale);
    void refreshPresetBox();
    void stepPreset (int delta);
    void rebuildPresetList();
    void savePresetDialog();
    void deletePresetDialog();
    int currentUserIndex() const;   // index i userFiles för laddat eget preset, -1 = inget
    void selectEntry (int entry);    // >= 0 fabriksprogram, < 0 eget preset -(index+1)
    void applyPanelSize (float scale);

    static constexpr int userIdBase = 100000;

    Sh812Processor& processor;
    sh812::ui::LookAndFeel lnf;
    // Visar hjälptexterna (setTooltip) när man hovrar – utan den syns inga tooltips alls.
    juce::TooltipWindow tooltipWindow { this, 700 };
    juce::Label brandHotspot;   // osynlig yta över loggan: tooltip med versionen

    juce::Component content;
    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" };
    juce::TextButton saveButton { "SAVE" };
    juce::TextButton deleteButton { "DELETE" };
    juce::TextButton modToggle { "MOD" }, seqToggle { "SEQ" }, keysToggle { "KEYS" };
    bool showSeq = false, showKeys = false, showMod = false;
    juce::Array<juce::File> userFiles;

    sh812::ui::Section osc1 { "VCO 1", sh812::ui::colours::accent };
    sh812::ui::Section osc2 { "VCO 2", sh812::ui::colours::accent };
    sh812::ui::Section osc3 { "VCO 3", sh812::ui::colours::accent };
    sh812::ui::Section subs { "SUBHARMONICS", sh812::ui::colours::accent };
    sh812::ui::Section mixer { "MIXER", sh812::ui::colours::accent };
    sh812::ui::Section filter { "VCF", sh812::ui::colours::accent2 };
    sh812::ui::Section filterEnv { "FILTER ENV", sh812::ui::colours::accent2 };
    sh812::ui::Section ampEnv { "AMP ENV", sh812::ui::colours::accent };
    sh812::ui::Section lfo { "LFO", sh812::ui::colours::accent2 };
    sh812::ui::Section voice { "VOICE", sh812::ui::colours::accent };
    sh812::ui::Section fx { "EFFECTS", sh812::ui::colours::accent2 };
    sh812::ui::Section output { "OUTPUT", sh812::ui::colours::accent };

    // Utfällbar enhet: LFO 2 och modulationsmatrisen (v2.1).
    sh812::ui::Section lfo2 { "LFO 2", sh812::ui::colours::accent2 };
    sh812::ui::Section mod1 { "MOD 1", sh812::ui::colours::accent2 };
    sh812::ui::Section mod2 { "MOD 2", sh812::ui::colours::accent2 };
    sh812::ui::Section mod3 { "MOD 3", sh812::ui::colours::accent2 };
    sh812::ui::Section mod4 { "MOD 4", sh812::ui::colours::accent2 };
    std::array<sh812::ui::Section*, 5> modSections() { return { &lfo2, &mod1, &mod2, &mod3, &mod4 }; }

    juce::MidiKeyboardComponent keyboard;
    sh812::ui::SeqPanel seqPanel;

    std::unique_ptr<ijoli::guide::Panel> guide;            // hjälpsidan, öppnas med ijoli-loggan
    std::unique_ptr<ijoli::guide::LogoButton> logoButton;
    void buildGuide();
    ijoli::look::BackgroundCache background;
    juce::Image plateTile;
    float plateTileScale = 0.0f;
    std::vector<int> presetOrder;   // poster i visningsordning: >= 0 fabriksprogram, < 0 eget preset -(i+1)
    int lastProgramCounter = -1;
    int lastVoices = -1;
    std::unique_ptr<ijoli::look::Clock> clock;   // sist: stoppas först

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Sh812Editor)
};
