#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "Pattern.h"

// Fabrikskit: ljudinställningar + mönster. Nya kit läggs ALLTID sist (programnumren sparas i projekt).
namespace ad6
{
struct Kit
{
    juce::String name, category;
    std::vector<std::pair<juce::String, float>> values;         // parameter-ID -> värde (riktiga enheter)
    std::array<juce::String, dsp::numVoices> steps {};          // se seq::Pattern::setVoiceFromString, tomt = tyst
    uint32_t seed = 1;
    // v1.1: variationer (B–D). Tomt ljud i en variation = samma som i A. "~" = tyst i variationen.
    std::array<std::array<juce::String, dsp::numVoices>, seq::numSlots - 1> variation {};
    juce::String chain;             // "AAAB", tomt = bara A
    int chainBars = 1;
    struct StepLock { int slot, voice, step, lock; float value; };   // slot 0..3, step från 0
    std::vector<StepLock> locks;
};

const std::vector<Kit>& getKits();

// Sätter alla parametrar till standard (utom Out = användarens utgångsval), sedan kitets värden och mönster.
void applyKit (juce::AudioProcessorValueTreeState& apvts, const Kit& kit, seq::PatternBank& bank);
} // namespace ad6
