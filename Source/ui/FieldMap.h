#pragma once
// Fältkartan i SPACE: lyssnaren i mitten, de fyra lagren som numrerade prickar på sitt avstånd.
// Dra en prick: avståndet från mitten = DISTANCE, vinkeln = PAN. Avlägsna händelser syns som ringar i ytterkanten.
#include "../plugin/PluginProcessor.h"
#include "LookAndFeel.h"

namespace ls40::ui
{
class FieldMap : public juce::Component
{
public:
    explicit FieldMap (Ls40Processor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void tick();                              // anropas av panelens timer

private:
    Ls40Processor& proc;
    int dragging = -1;
    int lastEvents = 0;
    struct Flash { float pan; double born; };
    std::vector<Flash> flashes;
    juce::Point<float> dotPos (int layer) const;
    float raw (int layer, const char* what) const;
    void setParam (int layer, const char* what, float value);
};
} // namespace ls40::ui
