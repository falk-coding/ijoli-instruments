#pragma once
#include "license/License.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "Presets.h"
#include "Samples.h"
#include "MidiExport.h"
#include "../engine/Engine.h"

class Ls40Processor : public juce::AudioProcessor
{
public:
    Ls40Processor();
    ~Ls40Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "LS-40"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 24.0; }

    int getNumPrograms() override { return ls40::presets::count(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override { return ls40::presets::name (index); }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    ijoli::license::Gate licence { "ls-40" };   // betans slutdatum
    juce::AudioProcessorValueTreeState apvts;

    // Läsbart från UI-tråden (atomiska visningsvärden: nivåer, händelser, tonart).
    const ls40::Engine& getEngine() const noexcept { return engine; }
    ls40::SampleSlots& getSamples() noexcept { return samples; }

    // Egna presets (.ls40 i Dokument/ijoli instruments/LS-40/Presets), inklusive inlästa ljud. Anropas från UI-tråden.
    static constexpr const char* presetExtension = ".ls40";
    static juce::File presetFolder();
    juce::Array<juce::File> userPresets() const;
    bool saveUserPreset (const juce::File&);
    bool loadUserPreset (const juce::File&);
    juce::String getPresetName() const { const juce::ScopedLock sl (nameLock); return presetName; }
    bool isUserPreset() const { const juce::ScopedLock sl (nameLock); return userPreset; }

    // Låten på CHORDS-sidan. songBars 0 = DAW:ens markörer (utan markörer: 128 takter vid export).
    // Talar om för DAW:en att något som inte är en parameter ändrats, så att den frågar om att spara.
    void projectChanged() { updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }
    int getSongBars() const noexcept { return songBars.load(); }
    void setSongBars (int bars);
    bool getSectionMap() const noexcept { return sectionMap.load(); }     // spåret Sections i den dragna låten, av som standard
    void setSectionMap (bool on);
    struct SongRange { double start = 0, end = 0, barPpq = 4, bpm = 120; int sigNum = 4, sigDen = 4; bool fromLocators = false; };
    SongRange songRange() const;
    double playPosition() const noexcept { return hostPlaying.load() ? hostPpq.load() : -1.0; }    // -1 = står still

private:
    ls40::Engine engine;
    ls40::params::Cache cache;
    ls40::SampleSlots samples { engine };
    bool prepared = false;
    // Launchkey/MIDI-styrning: modulationshjulet (CC1) drar makrot mot max; hjulet nere = rattens värde.
    float modWheel = 0.0f;
    float bendSemis = 0.0f;   // pitch-hjulet, ±2 halvtoner
    void applyMidiControls (float base);

    int currentProgram = 0;
    juce::CriticalSection nameLock;
    juce::String presetName;
    bool userPreset = false;
    void setPresetName (const juce::String& n, bool user) { const juce::ScopedLock sl (nameLock); presetName = n; userPreset = user; }

    std::atomic<int> songBars { 0 }, hostSigNum { 4 }, hostSigDen { 4 };
    std::atomic<bool> sectionMap { false };
    std::atomic<bool> hostHasLoop { false }, hostPlaying { false };
    std::atomic<double> hostLoopStart { 0 }, hostLoopEnd { 0 }, hostBpm { 120 }, hostPpq { 0 };

    juce::ValueTree captureState();
    void applyParameters (const juce::ValueTree& state, const juce::StringArray& keep);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Ls40Processor)
};
