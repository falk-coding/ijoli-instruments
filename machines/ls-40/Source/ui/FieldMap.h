#pragma once
// Fältkartan i SPACE: lyssnaren i mitten, de fyra lagren som numrerade prickar på sitt avstånd.
// Dra en prick: avståndet från mitten = DISTANCE, vinkeln = PAN. Avlägsna händelser syns som ringar i ytterkanten.
// Välvt glas i mässingsring. Ring, glas och skala ligger i panelens bakgrund, bara prickarna och ringarna ritas om.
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
    void paintStatic (juce::Graphics&);      // anropas när panelens bakgrund byggs
    bool tick();                              // anropas av panelens klocka, true = något ändrades

private:
    Ls40Processor& proc;
    int dragging = -1;
    int lastEvents = 0;
    double now = 0.0;                         // klockans senaste slag (ms)
    struct Flash { float pan; double born; };
    std::vector<Flash> flashes;
    struct Dot { int x = 0, y = 0, lit = -1; bool operator== (const Dot& o) const { return x == o.x && y == o.y && lit == o.lit; } };
    Dot shown[Engine::kLayers];               // senast ritade läge och ljus (avrundat)
    ijoli::look::BrushedDiscs brass;
    juce::Point<float> dotPos (int layer) const;
    float level (int layer) const;            // 0..1
    float glassRadius() const { return (float) juce::jmin (getWidth(), getHeight()) * 0.5f - 6.0f; }
    float scaleRadius() const { return glassRadius() * 0.9f; }   // yttersta ringen = avstånd 1
    float raw (int layer, const char* what) const;
    void setParam (int layer, const char* what, float value);
};
} // namespace ls40::ui
