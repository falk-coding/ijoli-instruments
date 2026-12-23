#pragma once
// Ljudlucka: bärnstensdisplay med filnamnet överst, LOAD-knapp under. Dra en ljudfil hit eller klicka LOAD.
// Pulsluckan har dessutom en liten SAMPLE-knapp med LED (parametern pulseSrc) bredvid LOAD.
#include "../plugin/PluginProcessor.h"
#include "LookAndFeel.h"

namespace mdl4::ui
{
class SampleSlot : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    SampleSlot (Mdl4Processor&, int slot, float loadWidth, float lcdHeight, const char* sourceParam = nullptr);
    ~SampleSlot() override;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }
    void filesDropped (const juce::StringArray& files, int, int) override;
    bool refresh();                          // anropas av panelens klocka, true = något ändrades
    juce::Rectangle<float> glass() const { return lcdArea().withTrimmedTop (2.5f).reduced (2.5f, 0.0f).withHeight (lcdH - 2.0f); }   // displayens glas

private:
    Mdl4Processor& proc;
    int slot;
    float loadW, lcdH;
    bool dragOver = false, srcOn = false;
    std::unique_ptr<juce::ParameterAttachment> srcAtt;
    juce::String shown, message;
    std::unique_ptr<juce::FileChooser> chooser;
    void timerCallback() override { stopTimer(); message.clear(); repaint(); }
    void loadFile (const juce::File&);
    juce::Rectangle<float> lcdArea() const   { return getLocalBounds().toFloat().withHeight (lcdH); }
    juce::Rectangle<float> rowArea() const   { return getLocalBounds().toFloat().withTrimmedTop (lcdH + 8.0f); }
    juce::Rectangle<float> loadArea() const  { return rowArea().withWidth (loadW); }
    juce::Rectangle<float> srcArea() const   { return rowArea().withTrimmedLeft (loadW + 6.0f); }
    juce::Rectangle<float> clearArea() const { auto r = lcdArea(); return r.withTrimmedLeft (r.getWidth() - 18.0f); }
};
} // namespace mdl4::ui
