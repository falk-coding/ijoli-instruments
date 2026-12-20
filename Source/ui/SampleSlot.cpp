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

void LayerSlot::refresh()
{
    const auto n = proc.getSamples().name (layer);
    if (n != userName) { userName = n; repaint(); }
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
    refresh();
    repaint();
}

void LayerSlot::mouseUp (const juce::MouseEvent& e)
{
    const auto p = e.position;
    if (prevArea().contains (p)) { step (-1); return; }
    if (nextArea().contains (p)) { step (1); return; }
    if (onArea().contains (p) && onAtt != nullptr) { onAtt->setValueAsCompleteGesture (on ? 0.0f : 1.0f); return; }
    if (src == Engine::kUserSrc && proc.getSamples().hasSample (layer) && clearArea().contains (p)) { proc.getSamples().clear (layer); refresh(); return; }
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

void LayerSlot::paintKey (juce::Graphics& g, juce::Rectangle<float> r, bool down)
{
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.fillRoundedRectangle (r, 2.0f);
    const auto face = down ? r.reduced (2.5f).withTrimmedTop (1.0f) : r.reduced (1.5f);
    g.setColour (down ? theme::knobBody : theme::knobBody.brighter (0.14f));
    g.fillRoundedRectangle (face, 1.5f);
    g.setColour (down ? juce::Colours::black.withAlpha (0.5f) : juce::Colours::white.withAlpha (0.1f));
    g.fillRect (face.withHeight (1.5f).reduced (2.0f, 0.0f));
}

void LayerSlot::paint (juce::Graphics& g)
{
    // pilar
    for (int k = 0; k < 2; ++k)
    {
        const auto a = k == 0 ? prevArea() : nextArea();
        paintKey (g, a, false);
        juce::Path tri;
        const auto c = a.getCentre();
        if (k == 0) tri.addTriangle (c.x + 3.0f, c.y - 4.5f, c.x + 3.0f, c.y + 4.5f, c.x - 4.0f, c.y);
        else        tri.addTriangle (c.x - 3.0f, c.y - 4.5f, c.x - 3.0f, c.y + 4.5f, c.x + 4.0f, c.y);
        g.setColour (theme::plate);
        g.fillPath (tri);
    }

    // display
    const auto d = lcdArea();
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (d.expanded (2.5f), 3.0f);
    g.setColour (theme::dispGlass);
    g.fillRect (d);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRect (d.withHeight (2.0f));
    if (dragOver) { g.setColour (theme::dispOn.withAlpha (0.8f)); g.drawRect (d, 1.0f); }
    g.setFont (theme::monoFont (10.5f));
    const auto txt = d.reduced (6.0f, 0.0f);
    if (message.isNotEmpty()) { g.setColour (theme::dispOn); g.drawText (message, txt, juce::Justification::centredLeft, true); }
    else if (dragOver) { g.setColour (theme::dispOn.withAlpha (0.6f)); g.drawText ("DROP TO LOAD", txt, juce::Justification::centredLeft, true); }
    else
    {
        const bool userLoaded = src == Engine::kUserSrc && userName.isNotEmpty();
        g.setColour (src == Engine::kUserSrc && ! userLoaded ? theme::dispOn.withAlpha (0.45f) : theme::dispOn);
        g.drawText (shownName(), txt.withTrimmedRight (userLoaded ? 12.0f : 0.0f), juce::Justification::centredLeft, true);
        if (userLoaded) g.drawText (juce::String::fromUTF8 ("\xc3\x97"), clearArea(), juce::Justification::centred, false);
    }

    // LOAD
    const auto lb = loadArea();
    paintKey (g, lb, false);
    const auto lab = lb.reduced (6.0f, 7.0f);
    g.setColour (theme::plate);
    g.fillRect (lab);
    g.setColour (theme::silk);
    g.setFont (theme::labelFont (9.5f));
    g.drawText ("LOAD", lab, juce::Justification::centred, false);

    // ON: låsande knapp – nedtryckt + tänd LED när lagret spelar
    const auto ob = onArea();
    paintKey (g, ob, on);
    LookAndFeel::drawLed (g, juce::Rectangle<float> (ob.getX() + 9.0f, ob.getCentreY() - 3.5f, 7.0f, 7.0f).translated (0.0f, on ? 0.5f : 0.0f), on);
    g.setColour (on ? theme::plate : theme::plate.withAlpha (0.6f));
    g.setFont (theme::labelFont (9.5f));
    g.drawText ("ON", ob.withTrimmedLeft (18.0f).translated (0.0f, on ? 0.5f : 0.0f), juce::Justification::centred, false);
}
} // namespace ls40::ui
