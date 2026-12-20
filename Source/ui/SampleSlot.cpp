#include "SampleSlot.h"

namespace mdl4::ui
{
SampleSlot::SampleSlot (Mdl4Processor& p, int s, float lw) : proc (p), slot (s), loadW (lw)
{
    refresh();
}

void SampleSlot::refresh()
{
    const auto n = proc.getSamples().name (slot);
    if (n != shown) { shown = n; repaint(); }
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
    refresh();
    repaint();
}

void SampleSlot::mouseUp (const juce::MouseEvent& e)
{
    const auto p = e.position;
    if (proc.getSamples().hasSample (slot) && clearArea().contains (p)) { proc.getSamples().clear (slot); refresh(); return; }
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
    // LOAD: tryckknapp med inverterad etikett
    const auto lb = loadArea();
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (lb, 2.0f);
    g.setColour (theme::knobBody.brighter (0.08f));
    g.fillRoundedRectangle (lb.reduced (1.5f), 1.5f);
    const auto lab = lb.reduced (6.0f, 8.0f);
    g.setColour (theme::silkLabel);
    g.fillRect (lab);
    g.setColour (theme::plate);
    g.setFont (theme::labelFont (9.5f));
    g.drawText ("LOAD", lab, juce::Justification::centred, false);

    // display
    const auto d = lcdArea();
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (d.expanded (2.5f), 3.0f);
    g.setColour (theme::dispGlass);
    g.fillRect (d);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRect (d.withHeight (2.0f));
    if (dragOver)
    {
        g.setColour (theme::dispOn.withAlpha (0.8f));
        g.drawRect (d, 1.0f);
    }
    g.setFont (theme::monoFont (11.0f));
    const auto txt = d.reduced (7.0f, 0.0f);
    if (message.isNotEmpty()) { g.setColour (theme::dispOn); g.drawText (message, txt, juce::Justification::centredLeft, true); return; }
    if (shown.isEmpty())
    {
        g.setColour (theme::dispOn.withAlpha (0.45f));
        g.drawText (dragOver ? "DROP TO LOAD" : "NO SAMPLE", txt, juce::Justification::centredLeft, true);
        return;
    }
    g.setColour (theme::dispOn);
    g.drawText (shown.toUpperCase(), txt.withTrimmedRight (18.0f), juce::Justification::centredLeft, true);
    g.drawText (juce::String::fromUTF8 ("\xc3\x97"), clearArea(), juce::Justification::centred, false);
}
} // namespace mdl4::ui
