#include "SampleSlot.h"

namespace mdl4::ui
{
SampleSlot::SampleSlot (Mdl4Processor& p, int s, float lw, float lh, const char* sourceParam)
    : proc (p), slot (s), loadW (lw), lcdH (lh)
{
    if (sourceParam != nullptr)
        if (auto* prm = proc.apvts.getParameter (sourceParam))
        {
            srcAtt = std::make_unique<juce::ParameterAttachment> (*prm, [this] (float v) { srcOn = v > 0.5f; repaint(); });
            srcAtt->sendInitialUpdate();
        }
    refresh();
}

SampleSlot::~SampleSlot() = default;

bool SampleSlot::refresh()
{
    const auto n = proc.getSamples().name (slot);
    if (n == shown) return false;
    shown = n;
    repaint();
    return true;
}

bool SampleSlot::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg")) return true;
    return false;
}

void SampleSlot::filesDropped (const juce::StringArray& files, int, int)
{
    dragOver = false;
    for (const auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg")) { loadFile (juce::File (f)); break; }
    repaint();
}

void SampleSlot::loadFile (const juce::File& f)
{
    juce::String err;
    if (! proc.getSamples().load (slot, f, err)) { message = err.toUpperCase(); startTimer (2500); }
    else proc.projectChanged();
    refresh();
    repaint();
}

void SampleSlot::mouseUp (const juce::MouseEvent& e)
{
    const auto p = e.position;
    if (srcAtt != nullptr && srcArea().contains (p)) { srcAtt->setValueAsCompleteGesture (srcOn ? 0.0f : 1.0f); return; }
    if (proc.getSamples().hasSample (slot) && clearArea().contains (p)) { proc.getSamples().clear (slot); proc.projectChanged(); refresh(); return; }
    if (loadArea().contains (p) || lcdArea().contains (p))
    {
        chooser = std::make_unique<juce::FileChooser> ("Load sample", juce::File::getSpecialLocation (juce::File::userMusicDirectory), mdl4::SampleSlots::wildcard());
        juce::Component::SafePointer<SampleSlot> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [safe] (const juce::FileChooser& fc)
                              {
                                  if (safe != nullptr && fc.getResult().existsAsFile()) safe->loadFile (fc.getResult());
                              });
    }
}

void SampleSlot::paint (juce::Graphics& g)
{
    LookAndFeel::drawTextKey (g, loadArea().withTrimmedTop (1.0f), "LOAD", false);
    if (srcAtt != nullptr)
        LookAndFeel::drawLampKey (g, srcArea().withTrimmedTop (1.0f), "SAMPLE", srcOn);      // tänd när pulsen spelar ditt ljud
    else
    {
        g.setColour (theme::silk);
        g.setFont (theme::em (theme::labelFont (9.5f, false), 9.5f));
        g.drawText ("OR DROP FILE", srcArea(), juce::Justification::centred, false);
    }

    const auto d = glass();
    ijoli::look::drawGlass (g, d, false);
    if (dragOver)
    {
        g.setColour (theme::dispOn.withAlpha (0.8f));
        g.drawRect (d, 1.0f);
    }
    g.setFont (theme::em (theme::monoFont (11.0f), 10.5f));
    const auto txt = d.reduced (7.0f, 0.0f);
    if (message.isNotEmpty()) ijoli::look::drawAmberText (g, message, txt, juce::Justification::centredLeft);
    else if (shown.isEmpty()) ijoli::look::drawAmberText (g, dragOver ? "DROP TO LOAD" : "NO SAMPLE", txt, juce::Justification::centredLeft, 0.55f);
    else
    {
        ijoli::look::drawAmberText (g, shown.toUpperCase(), txt.withTrimmedRight (12.0f), juce::Justification::centredLeft);
        ijoli::look::drawAmberText (g, juce::String::fromUTF8 ("\xc3\x97"), clearArea(), juce::Justification::centred);
    }
}
} // namespace mdl4::ui
