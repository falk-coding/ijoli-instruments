#pragma once

#include "license/License.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "Pattern.h"
#include "Kits.h"
#include "Rumble.h"
#include "SampleLayer.h"

class Ad6Processor : public juce::AudioProcessor
{
public:
    Ad6Processor();
    ~Ad6Processor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "AD-6"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override { return (int) ad6::getKits().size(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    ijoli::license::Gate licence { "ad-6" };   // betans slutdatum
    juce::AudioProcessorValueTreeState apvts;

    //==============================================================================
    // Det mönster (A–D) som är valt – det som visas och redigeras i rutnätet.
    int getSelectedSlot() const noexcept { return juce::jlimit (0, ad6::seq::numSlots - 1, (int) params.patSel->load()); }
    ad6::seq::Pattern& getPattern() noexcept { return bank.slot[(size_t) getSelectedSlot()]; }
    ad6::seq::PatternBank& getBank() noexcept { return bank; }

    // Egna kit: ljud, mönster A–D, kedja och samples i en fil (.ad6kit). Utgångsvalen följer inte med.
    static inline const juce::String userKitExtension { ".ad6kit" };
    static juce::File getUserKitFolder();
    static void setUserKitFolder (const juce::File& folder);   // för tester
    static juce::Array<juce::File> getUserKitFiles();
    juce::File saveUserKit (const juce::String& name);
    bool loadUserKit (const juce::File& file);
    juce::String getUserKitName() const { return userKitName; }
    void forgetUserKit() { userKitName = {}; ++programChangeCounter; }
    ad6::seq::Settings currentSettings() const;
    // Bumpas när kit eller sparat läge laddas, så att GUI:t kan rita om mönstret.
    std::atomic<int> programChangeCounter { 0 };
    // Nytt frö till slumpen (probability/humanize): samma mönster, ny variant.
    void reroll();

    // Spela ett ljud direkt (GUI: klick på namnet). Trådsäkert – körs i nästa block.
    void audition (int voice, float velocity = 0.9f);

    struct HostInfo
    {
        bool hasLoop = false;
        double loopStart = 0, loopEnd = 0;
        int timeSigNum = 4, timeSigDen = 4;
        double bpm = 120;
    };
    HostInfo getHostInfo() const;

    // Spelhuvudet i PPQ (< 0 = står still) och när varje ljud senast slog (för lamporna).
    double getCurrentPpq() const noexcept { return currentPpq.load(); }
    uint32_t getHitCounter (int voice) const noexcept { return hitCounter[(size_t) voice].load(); }

    // MIDI-fil för [fromPpq, toPpq) med ljuden i voiceMask (ett spår per ljud). Returnerar en temporär fil.
    juce::File writeMidiExport (double fromPpq, double toPpq, uint32_t voiceMask, const juce::String& fileName, bool oneTrack = false) const;
    std::atomic<bool> sectionMap { false };   // spåret Sections när låten dras som flera spår, av som standard
    // Efter dragning: sekvensern slutar spela de ljuden (annars låter det dubbelt när klippet spelar).
    void voicesExported (uint32_t voiceMask);

    // Sample-lager (meddelandetråden). Ladda/ta bort byter atomärt – ljudtråden allokerar eller väntar aldrig.
    bool loadSample (int voice, const juce::File& file, juce::String& error);
    void clearSample (int voice);
    ad6::SamplePtr getSample (int voice) const;
    // Bumpas när ett sample laddas/tas bort (GUI:t ritar om).
    std::atomic<int> sampleChangeCounter { 0 };
    // Frigör utbytta sample när ljudtråden garanterat släppt dem (anropas från GUI-timern och vid byte).
    void collectGarbage();

    // MIDI First: sekvensern vilar för att spåret har ett klipp som spelar samma ljud.
    bool isMidiFirst() const noexcept { return params.midiFirst->load() > 0.5f; }
    bool isResting() const noexcept { return resting.load() && params.midiFirst->load() > 0.5f; }

private:
    std::atomic<bool> resting { false };
    bool clipHeard = false;    // klippet har hörts sedan uppspelningen startade
    bool passedClip = false;   // uppspelningen har varit där klippet låg
    double restFrom = 0.0;     // takten där klippet börjar
    static BusesProperties makeBuses();
    void triggerVoice (int voice, float velocity, const ad6::seq::LockSet& locks);
    ad6::seq::LockSet locksForMidi (int voice, double ppq);
    juce::ValueTree samplesToTree() const;
    void samplesFromTree (const juce::ValueTree& tree);
    void installSample (int voice, ad6::SamplePtr data);

    ad6::ParamPointers params;
    std::array<ad6::dsp::DrumVoice, ad6::dsp::numVoices> voices;
    ad6::seq::PatternBank bank;
    juce::String userKitName;
    std::array<ad6::seq::LockSet, ad6::dsp::numVoices> activeLocks {};   // låsen från ljudets senaste slag
    ad6::dsp::Rumble rumble;
    int currentProgram = 0;
    std::vector<ad6::seq::Hit> hits, lookup;

    struct Event { int sample; int voice; float velocity; ad6::seq::LockSet locks {}; };
    std::vector<Event> events;

    double sampleRate = 44100.0;
    bool hostWasPlaying = false;
    float modWheel = 0.0f, modWheelSmoothed = 0.0f;   // MIDI CC1: tar in rumble ovanpå RUMBLE-ratten
    double expectedNextPpq = 0;
    juce::SmoothedValue<float> masterGain;

    std::atomic<double> currentPpq { -1.0 };
    std::array<std::atomic<uint32_t>, ad6::dsp::numVoices> hitCounter {};
    std::array<std::atomic<float>, ad6::dsp::numVoices> pendingAudition {};

    // Samples: ägs av meddelandetråden (under sampleLock); ljudtråden läser bara råpekarna.
    mutable juce::CriticalSection sampleLock;
    std::array<ad6::SamplePtr, ad6::dsp::numVoices> samples;
    std::array<std::atomic<const ad6::dsp::SampleBuffer*>, ad6::dsp::numVoices> liveSamples {};
    struct Retired { ad6::SamplePtr data; uint64_t stamp; };
    std::vector<Retired> retired;
    std::atomic<uint64_t> blocksDone { 0 };

    std::atomic<bool> hostHasLoop { false };
    std::atomic<double> hostLoopStart { 0 }, hostLoopEnd { 0 }, hostBpm { 120 };
    std::atomic<int> hostTsNum { 4 }, hostTsDen { 4 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Ad6Processor)
};
