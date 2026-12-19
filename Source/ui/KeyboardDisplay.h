#pragma once
// Fysisk klaviatur i två lager: svag varm ton = tonmaterial (det som hålls),
// varmare och nedtryckt = tonen låter just nu.
#include "LookAndFeel.h"
#include <array>
#include <atomic>

namespace blatim::ui
{
class KeyboardDisplay : public juce::Component
{
public:
    using Flags = std::array<std::atomic<bool>, 128>;
    KeyboardDisplay (const Flags& material, const Flags& sounding, int lowNote, int highNote);
    void paint (juce::Graphics&) override;
    // Läser flaggorna; returnerar true om något ändrats (anropas från editorns timer).
    bool poll();

private:
    const Flags& mat;
    const Flags& snd;
    int lo, hi;
    std::array<bool, 128> matNow {}, sndNow {};
};
} // namespace blatim::ui
