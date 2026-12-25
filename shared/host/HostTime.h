#pragma once
// Tiden från DAW:en, tvättad. Alla maskiner läser den härifrån, så att ett trasigt värde (NaN, tempo noll, taktart 0/0)
// aldrig når sekvensrarna eller ekona. Det som inte går att lita på räknas som "vet inte", precis som när DAW:en låter bli att svara.
#include <juce_audio_processors/juce_audio_processors.h>

namespace ijoli::host
{
inline juce::Optional<juce::AudioPlayHead::PositionInfo> position (juce::AudioPlayHead& ph)
{
    auto p = ph.getPosition();
    if (! p.hasValue()) return p;
    const auto sane = [] (double x) { return std::isfinite (x) && std::abs (x) <= 1.0e7; };       // tio miljoner taktslag = veckor av musik
    if (const auto b = p->getBpm(); b.hasValue())
        p->setBpm (std::isfinite (*b) && *b > 0.0 ? juce::Optional<double> (juce::jlimit (1.0, 999.0, *b)) : juce::nullopt);   // Ableton: 20–999, Reaper: från 1
    if (const auto x = p->getPpqPosition(); x.hasValue() && ! sane (*x)) p->setPpqPosition (juce::nullopt);
    if (const auto s = p->getTimeSignature(); s.hasValue() && (s->numerator < 1 || s->denominator < 1 || s->numerator > 256 || s->denominator > 256)) p->setTimeSignature (juce::nullopt);
    if (const auto l = p->getLoopPoints(); l.hasValue() && ! (sane (l->ppqStart) && sane (l->ppqEnd))) p->setLoopPoints (juce::nullopt);
    return p;
}
} // namespace ijoli::host
