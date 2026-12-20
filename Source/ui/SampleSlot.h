#pragma once
// Ljudlucka: LOAD-knapp + liten bärnstensdisplay med filnamnet. Dra en ljudfil hit eller klicka LOAD.
#include "../plugin/PluginProcessor.h"
#include "LookAndFeel.h"

namespace mdl4::ui
{
class SampleSlot : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    SampleSlot (Mdl4Processor&, int slot, float loadWidth);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }
    void filesDropped (const juce::StringArray& files, int, int) override;
    void refresh();                          // anropas av panelens timer

private:
    Mdl4Processor& proc;
    int slot;
    float loadW;
    bool dragOver = false;
    juce::String shown, message;
    std::unique_ptr<juce::FileChooser> chooser;
    void timerCallback() override { stopTimer(); message.clear(); repaint(); }
    void loadFile (const juce::File&);
    juce::Rectangle<float> loadArea() const { return getLocalBounds().toFloat().withWidth (loadW); }
    juce::Rectangle<float> lcdArea() const  { return getLocalBounds().toFloat().withTrimmedLeft (loadW + 6.0f); }
    juce::Rectangle<float> clearArea() const { auto r = lcdArea(); return r.withTrimmedLeft (r.getWidth() - 22.0f); }
};
} // namespace mdl4::ui
