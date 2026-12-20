#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "Presets.h"
#include "Samples.h"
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

    juce::AudioProcessorValueTreeState apvts;

    // Läsbart från UI-tråden (atomiska visningsvärden: nivåer, händelser, tonart).
    const ls40::Engine& getEngine() const noexcept { return engine; }
    ls40::SampleSlots& getSamples() noexcept { return samples; }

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

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Ls40Processor)
};
