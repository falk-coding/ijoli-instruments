#pragma once
// Lagerlucka: bärnstensdisplay med källans namn och pilar (◀ ▶ byter inbyggt ljud) överst,
// under den LOAD (eget ljud) och ON (lagret av/på, med LED). Dra en ljudfil hit för att ladda den.
#include "../plugin/PluginProcessor.h"
#include "LookAndFeel.h"

namespace ls40::ui
{
class LayerSlot : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    LayerSlot (Ls40Processor&, int layer, float lcdHeight, float loadWidth, float arrowWidth);
    ~LayerSlot() override;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }
    void filesDropped (const juce::StringArray& files, int, int) override;
    bool refresh();                          // anropas av panelens klocka, true = något ändrades
    juce::Rectangle<float> glass() const { return lcdArea().withTrimmedTop (2.0f).withHeight (lcdH - 3.0f); }   // displayens glas

private:
    Ls40Processor& proc;
    int layer;
    float lcdH, loadW, arrowW;
    bool dragOver = false, on = true;
    int src = 0;
    juce::String userName, message;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::ParameterAttachment> srcAtt, onAtt;
    void timerCallback() override { stopTimer(); message.clear(); repaint(); }
    void loadFile (const juce::File&);
    void step (int dir);
    juce::String shownName() const;

    juce::Rectangle<float> lcdRow() const    { return getLocalBounds().toFloat().withHeight (lcdH); }
    juce::Rectangle<float> prevArea() const  { return lcdRow().withWidth (arrowW); }
    juce::Rectangle<float> nextArea() const  { return lcdRow().withTrimmedLeft (lcdRow().getWidth() - arrowW); }
    juce::Rectangle<float> lcdArea() const   { return lcdRow().reduced (arrowW + 4.0f, 0.0f); }
    juce::Rectangle<float> clearArea() const { auto r = lcdArea(); return r.withTrimmedLeft (r.getWidth() - 16.0f); }
    juce::Rectangle<float> rowArea() const   { return getLocalBounds().toFloat().withTrimmedTop (lcdH + 8.0f); }
    juce::Rectangle<float> loadArea() const  { return rowArea().withWidth (loadW); }
    juce::Rectangle<float> onArea() const    { return rowArea().withTrimmedLeft (loadW + 6.0f); }
};
} // namespace ls40::ui
