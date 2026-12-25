#include "SampleSlot.h"

namespace ls40::ui
{
LayerSlot::LayerSlot (Ls40Processor& p, int l, float lh, float lw, float aw)
    : proc (p), layer (l), lcdH (lh), loadW (lw), arrowW (aw)
{
    if (auto* prm = proc.apvts.getParameter (params::layerId (layer, "src")))
    {
        srcAtt = std::make_unique<juce::ParameterAttachment> (*prm, [this] (float v) { src = juce::roundToInt (v); repaint(); });
        srcAtt->sendInitialUpdate();
    }
    if (auto* prm = proc.apvts.getParameter (params::layerId (layer, "on")))
    {
        onAtt = std::make_unique<juce::ParameterAttachment> (*prm, [this] (float v) { on = v > 0.5f; repaint(); });
        onAtt->sendInitialUpdate();
    }
    refresh();
}

LayerSlot::~LayerSlot() = default;

bool LayerSlot::refresh()
{
    const auto n = proc.getSamples().name (layer);
    if (n == userName) return false;
    userName = n;
    repaint();
    return true;
}

juce::String LayerSlot::shownName() const
{
    if (src < sounds::kCount) return sounds::name (src);
    return userName.isNotEmpty() ? userName.toUpperCase() : juce::String ("NO SAMPLE");
}

void LayerSlot::step (int dir)
{
    if (srcAtt == nullptr) return;
    const int n = Engine::kUserSrc + 1;
    srcAtt->setValueAsCompleteGesture ((float) (((src + dir) % n + n) % n));
}

bool LayerSlot::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg")) return true;
    return false;
}

void LayerSlot::filesDropped (const juce::StringArray& files, int, int)
{
    dragOver = false;
    for (const auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg")) { loadFile (juce::File (f)); break; }
    repaint();
}

void LayerSlot::loadFile (const juce::File& f)
{
    juce::String err;
    if (! proc.getSamples().load (layer, f, err)) { message = err.toUpperCase(); startTimer (2500); }
    else if (srcAtt != nullptr) srcAtt->setValueAsCompleteGesture ((float) Engine::kUserSrc);   // eget ljud väljs direkt
    proc.projectChanged();
    refresh();
    repaint();
}

void LayerSlot::mouseUp (const juce::MouseEvent& e)
{
    const auto p = e.position;
    if (prevArea().contains (p)) { step (-1); return; }
    if (nextArea().contains (p)) { step (1); return; }
    if (onArea().contains (p) && onAtt != nullptr) { onAtt->setValueAsCompleteGesture (on ? 0.0f : 1.0f); return; }
    if (src == Engine::kUserSrc && proc.getSamples().hasSample (layer) && clearArea().contains (p)) { proc.getSamples().clear (layer); proc.projectChanged(); refresh(); return; }
    if (loadArea().contains (p) || (src == Engine::kUserSrc && lcdArea().contains (p)))
    {
        chooser = std::make_unique<juce::FileChooser> ("Load sample", juce::File::getSpecialLocation (juce::File::userMusicDirectory), SampleSlots::wildcard());
        juce::Component::SafePointer<LayerSlot> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [safe] (const juce::FileChooser& fc)
                              {
                                  if (safe != nullptr && fc.getResult().existsAsFile()) safe->loadFile (fc.getResult());
                              });
    }
}

void LayerSlot::paint (juce::Graphics& g)
{
    for (bool right : { false, true })
    {
        const auto a = (right ? nextArea() : prevArea()).withTrimmedTop (1.0f);
        ijoli::look::drawKey (g, a, theme::key, false);
        LookAndFeel::drawArrow (g, a.getCentre().translated (0.0f, -0.8f), right, theme::keyInk, 4.0f);
    }

    const auto d = glass();
    ijoli::look::drawGlass (g, d, true);
    if (dragOver) { g.setColour (theme::dispOn.withAlpha (0.8f)); g.drawRect (d, 1.0f); }
    g.setFont (theme::em (theme::monoFont (10.5f), 10.5f));
    const auto txt = d.reduced (7.0f, 0.0f);
    if (message.isNotEmpty()) ijoli::look::drawAmberText (g, message, txt, juce::Justification::centredLeft);
    else if (dragOver)        ijoli::look::drawAmberText (g, "DROP TO LOAD", txt, juce::Justification::centredLeft, 0.7f);
    else
    {
        const bool userLoaded = src == Engine::kUserSrc && userName.isNotEmpty();
        ijoli::look::drawAmberText (g, shownName(), txt.withTrimmedRight (userLoaded ? 12.0f : 0.0f), juce::Justification::centredLeft,
                                   src == Engine::kUserSrc && ! userLoaded ? 0.55f : 1.0f);
        if (userLoaded) ijoli::look::drawAmberText (g, juce::String::fromUTF8 ("\xc3\x97"), clearArea(), juce::Justification::centred);
    }

    LookAndFeel::drawTextKey (g, loadArea(), "LOAD", false);
    LookAndFeel::drawLampKey (g, onArea(), "ON", on);          // nedtryckt och tänd när lagret är på
}
} // namespace ls40::ui
