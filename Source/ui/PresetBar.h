#pragma once
// Presetraden i topplisten: pilar + display. Klick på namnet öppnar listan (fabrik per kategori, egna, spara, ta bort).
#include "../plugin/PluginProcessor.h"
#include "LookAndFeel.h"

namespace mdl4::ui
{
class PresetBar : public juce::Component
{
public:
    explicit PresetBar (Mdl4Processor& p) : proc (p) { setTitle ("Preset"); }
    bool refresh();                                     // anropas av panelens klocka, true = något ändrades
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    Mdl4Processor& proc;
    juce::String shown, message;
    juce::uint32 messageUntil = 0;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<float> arrow (bool right) const;
    void step (int dir);
    void openMenu();
    void saveDialog();
    void say (const juce::String&);
};
} // namespace mdl4::ui
