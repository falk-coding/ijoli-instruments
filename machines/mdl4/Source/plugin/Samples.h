#pragma once
// Ljudluckorna FIELD och PULSE: läser in ljudfiler, ger motorn buffertarna och bäddar in
// originalfilen i projektets state så att projektet fungerar även om filen flyttas.
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_data_structures/juce_data_structures.h>
#include "../engine/Engine.h"
#include <memory>

namespace mdl4
{
class SampleSlots
{
public:
    enum Slot { field = 0, pulse = 1, numSlots = 2 };
    static constexpr double kMaxSeconds = 60.0;          // längre ljud kortas
    static constexpr juce::int64 kMaxFileBytes = 40 * 1024 * 1024;

    explicit SampleSlots (Engine& e);

    // Anropas från UI-tråden.
    bool load (int slot, const juce::File& file, juce::String& error);
    void clear (int slot);
    juce::String name (int slot) const { return slots[slot].name; }
    bool hasSample (int slot) const { return slots[slot].current != nullptr; }
    static juce::String wildcard() { return "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg"; }

    // Spara/ladda i pluginets state.
    juce::ValueTree toState() const;
    void fromState (const juce::ValueTree&);

private:
    struct Entry
    {
        juce::String name;
        juce::MemoryBlock fileData;               // originalfilen (inbäddas i projektet)
        std::unique_ptr<SampleBuf> current;
    };
    Engine& engine;
    juce::AudioFormatManager formats;
    Entry slots[numSlots];
    std::vector<std::pair<std::unique_ptr<SampleBuf>, uint32_t>> retired;     // bytta ljud och när de byttes
    void retire (std::unique_ptr<SampleBuf>);

    bool decode (int slot, const juce::String& name, juce::MemoryBlock data, juce::String& error);
    void publish (int slot);
};
} // namespace mdl4
