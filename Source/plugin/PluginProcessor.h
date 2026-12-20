#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "Presets.h"
#include "Samples.h"
#include "../engine/Engine.h"

class Mdl4Processor : public juce::AudioProcessor
{
public:
    Mdl4Processor();
    ~Mdl4Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "mdl4"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    int getNumPrograms() override { return mdl4::presets::count(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override { return mdl4::presets::name (index); }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Läsbart från UI-tråden (atomiska flaggor per MIDI-not).
    const mdl4::Engine& getEngine() const noexcept { return engine; }
    mdl4::SampleSlots& getSamples() noexcept { return samples; }

private:
    mdl4::Engine engine;
    mdl4::params::Cache cache;
    mdl4::SampleSlots samples { engine };
    bool prepared = false;
    // Launchkey/MIDI-styrning: modulationshjulet (CC1) drar makrot mot max; hjulet nere = rattens värde.
    float modWheel = 0.0f;
    void applyMidiControls (float base);

    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Mdl4Processor)
};
