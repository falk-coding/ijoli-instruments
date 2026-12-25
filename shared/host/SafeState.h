#pragma once
// Läser sparade lägen och presetfiler. JUCE:s XML-läsare kan läsa utanför minnet när filen är avhuggen mitt i ett citattecken,
// så vi kontrollerar först att varje tagg är hel. Parametrar med "nan" eller "inf" faller tillbaka på standardvärdet.
#include <juce_audio_processors/juce_audio_processors.h>

namespace ijoli::host
{
inline bool wholeXml (const juce::String& t)
{
    bool tag = false, any = false; juce::juce_wchar quote = 0;
    for (auto p = t.getCharPointer(); ! p.isEmpty();)
    {
        const auto c = p.getAndAdvance();
        if (quote != 0)      { if (c == quote) quote = 0; }
        else if (! tag)      { if (c == '<') tag = any = true; }
        else if (c == '"' || c == '\'') quote = c;
        else if (c == '>')   tag = false;
        else if (c == '<')   return false;
    }
    return any && ! tag;
}
inline void dropBrokenNumbers (juce::XmlElement& e)
{
    if (e.hasTagName ("PARAM") && e.hasAttribute ("value"))
        if (! std::isfinite (e.getDoubleAttribute ("value")) || std::abs (e.getDoubleAttribute ("value")) > 1.0e30) e.removeAttribute ("value");
    for (auto* c : e.getChildIterator()) dropBrokenNumbers (*c);
}
inline std::unique_ptr<juce::XmlElement> readXml (const juce::String& t)
{
    if (! wholeXml (t)) return {};
    auto x = juce::parseXML (t);
    if (x != nullptr) dropBrokenNumbers (*x);
    return x;
}
inline std::unique_ptr<juce::XmlElement> readXml (const juce::File& f)
{
    if (! f.existsAsFile() || f.getSize() > 256 * 1024 * 1024) return {};
    return readXml (f.loadFileAsString());
}
// Samma format som AudioProcessor::copyXmlToBinary: märke, längd, text.
inline std::unique_ptr<juce::XmlElement> readState (const void* data, int size)
{
    if (data == nullptr || size <= 8 || juce::ByteOrder::littleEndianInt (data) != 0x21324356) return {};
    const auto* c = static_cast<const char*> (data);
    const auto length = (int) juce::ByteOrder::littleEndianInt (c + 4);
    return length <= 0 ? nullptr : readXml (juce::String::fromUTF8 (c + 8, juce::jmin (size - 8, length)));
}
} // namespace ijoli::host
