#pragma once
// Pluginlagret, lika för alla maskiner: parametrar, presets, sparat läge, egna presets.
#include "Product.h"
#include "license/License.h"

namespace ijoli::lab
{
class Machine : public juce::AudioProcessor
{
public:
    Machine();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    // Talar om för DAW:en att något som inte är en parameter ändrats, så att den frågar om att spara.
    void projectChanged() { updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return product().name; }
    bool acceptsMidi() const override { return product().isSynth; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    int getNumPrograms() override { return (int) product().presets.size(); }
    int getCurrentProgram() override { return current; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int i) override { return i >= 0 && i < getNumPrograms() ? juce::String (product().presets[(size_t) i].name) : juce::String(); }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::File presetFolder();
    juce::Array<juce::File> userPresets() const;
    bool saveUserPreset (const juce::File&);
    bool loadUserPreset (const juce::File&);
    juce::String getPresetName() const { const juce::ScopedLock sl (nameLock); return presetName; }
    bool isUserPreset() const { const juce::ScopedLock sl (nameLock); return userPreset; }

    Engine& getEngine() noexcept { return *engine; }
    float value (int i) const noexcept { return raw[(size_t) i]->load (std::memory_order_relaxed); }
    std::vector<float> snapshot() const { std::vector<float> v; for (auto* r : raw) v.push_back (r->load()); return v; }

    struct Range { double start = 0, end = 0; Transport t; bool fromLoop = false; };
    Range dragRange() const;          // DAW:ens loop, eller antalet takter i valet "dragBars"

    std::unique_ptr<Engine> engine;
    ijoli::license::Gate licence { product().name };   // betans slutdatum
    juce::AudioProcessorValueTreeState apvts;

private:
    static BusesProperties buses();
    std::vector<std::atomic<float>*> raw;
    std::vector<float> now;
    int current = 0;
    bool bypassed = false;
    juce::CriticalSection nameLock;
    juce::String presetName;
    bool userPreset = false;
    std::atomic<bool> hasLoop { false };
    std::atomic<double> loopStart { 0 }, loopEnd { 0 }, bpm { 120 }, barPpq { 4 };
    void setName (const juce::String& n, bool user) { const juce::ScopedLock sl (nameLock); presetName = n; userPreset = user; }
    juce::ValueTree capture();
    void apply (const juce::ValueTree&, const juce::StringArray& keep);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Machine)
};
} // namespace ijoli::lab
