#include "Samples.h"

namespace mdl4
{
SampleSlots::SampleSlots (Engine& e) : engine (e)
{
    formats.registerBasicFormats();
}

void SampleSlots::publish (int slot)
{
    const SampleBuf* p = slots[slot].current.get();
    if (slot == field) engine.setFieldSample (p); else engine.setPulseSample (p);
}

// Motorn kan fortfarande läsa det gamla ljudet. Det frigörs först när den bytt på riktigt, hur snabbt bytena än kommer.
void SampleSlots::retire (std::unique_ptr<SampleBuf> old)
{
    const auto now = engine.sampleChecks();
    if (old != nullptr) retired.push_back ({ std::move (old), now });
    retired.erase (std::remove_if (retired.begin(), retired.end(), [now] (const auto& r) { return now - r.second >= 2u && now != r.second; }), retired.end());
}

bool SampleSlots::decode (int slot, const juce::String& name, juce::MemoryBlock data, juce::String& error)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (std::make_unique<juce::MemoryInputStream> (data, false)));
    if (reader == nullptr) { error = "Unsupported audio file"; return false; }
    const auto total = (int) juce::jmin<juce::int64> (reader->lengthInSamples, (juce::int64) (kMaxSeconds * reader->sampleRate));
    if (total < 16) { error = "The file is empty"; return false; }

    juce::AudioBuffer<float> tmp ((int) juce::jmin (2u, reader->numChannels), total);
    reader->read (&tmp, 0, total, 0, true, tmp.getNumChannels() > 1);

    auto buf = std::make_unique<SampleBuf>();
    buf->rate = (float) reader->sampleRate;
    buf->l.assign (tmp.getReadPointer (0), tmp.getReadPointer (0) + total);
    if (tmp.getNumChannels() > 1) buf->r.assign (tmp.getReadPointer (1), tmp.getReadPointer (1) + total);

    for (auto* c : { &buf->l, &buf->r })   // trasiga flyttalsfiler: NaN skulle fastna i filtren
        for (auto& v : *c) if (! std::isfinite (v)) v = 0.0f;

    // normalisera försiktigt så att svaga inspelningar hörs (max +12 dB, topp -1 dBFS)
    float peak = 0.0f;
    for (float v : buf->l) peak = juce::jmax (peak, std::abs (v));
    for (float v : buf->r) peak = juce::jmax (peak, std::abs (v));
    if (peak > 1.0e-6f)
    {
        const float g = juce::jmin (4.0f, 0.89f / peak);
        for (auto& v : buf->l) v *= g;
        for (auto& v : buf->r) v *= g;
    }

    auto& s = slots[slot];
    auto old = std::move (s.current);
    s.current = std::move (buf);
    s.name = name;
    s.fileData = std::move (data);
    publish (slot);
    retire (std::move (old));
    return true;
}

bool SampleSlots::load (int slot, const juce::File& file, juce::String& error)
{
    if (slot < 0 || slot >= numSlots) return false;
    if (! file.existsAsFile()) { error = "File not found"; return false; }
    if (file.getSize() > kMaxFileBytes) { error = "File is too large (max 40 MB)"; return false; }
    juce::MemoryBlock data;
    if (! file.loadFileAsData (data)) { error = "Could not read the file"; return false; }
    return decode (slot, file.getFileName(), std::move (data), error);
}

void SampleSlots::clear (int slot)
{
    if (slot < 0 || slot >= numSlots) return;
    auto& s = slots[slot];
    auto old = std::move (s.current);
    s.name = {};
    s.fileData.reset();
    publish (slot);
    retire (std::move (old));
}

juce::ValueTree SampleSlots::toState() const
{
    juce::ValueTree t ("Samples");
    static const char* keys[] = { "field", "pulse" };
    for (int i = 0; i < numSlots; ++i)
    {
        if (slots[i].current == nullptr) continue;
        juce::ValueTree c (keys[i]);
        c.setProperty ("name", slots[i].name, nullptr);
        c.setProperty ("data", slots[i].fileData.toBase64Encoding(), nullptr);
        t.appendChild (c, nullptr);
    }
    return t;
}

void SampleSlots::fromState (const juce::ValueTree& t)
{
    static const char* keys[] = { "field", "pulse" };
    for (int i = 0; i < numSlots; ++i)
    {
        const auto c = t.getChildWithName (keys[i]);
        if (! c.isValid()) { if (slots[i].current != nullptr) clear (i); continue; }
        juce::MemoryBlock data;
        if (data.fromBase64Encoding (c.getProperty ("data").toString()))
        {
            juce::String err;
            if (decode (i, c.getProperty ("name").toString(), std::move (data), err)) continue;
        }
        clear (i);     // skadat ljud i projektet: tom lucka, inte förra projektets ljud
    }
}
} // namespace mdl4
