#pragma once
// Beskrivningen av en maskin: parametrar, presets, panel och ljudmotor. Allt gemensamt (sparat läge, presets,
// panel, hjälpsida, tester) byggs ur den här beskrivningen, så att varje ny maskin bara är en fil plus texter.
#include <juce_audio_processors/juce_audio_processors.h>
#include "../../Source/look/Hardware.h"
#include <array>
#include <atomic>
#include <functional>
#include <memory>
#include <vector>

namespace falk::lab
{
using Choices = std::vector<const char*>;

struct Param
{
    const char* id; const char* name; const char* label;
    float min, max, def;
    float centre = 0.0f;                 // 0 = linjär, annars värdet mitt på ratten
    const char* unit = "%";              // "%" (0..1), "Hz", "s", "ms", "dB", "st", "x", "#" = heltal
    Choices choices {};                  // val i stället för ratt
};

enum class Kind { knob, big, silver, choice, lamp, strip, custom };
struct Item { const char* id; Kind kind = Kind::knob; float weight = 1.0f; };
struct Module
{
    const char* title; juce::Rectangle<float> area; int frame;       // 1 = grund ficka, 2 = djupare, 3 = påskruvad platta
    std::vector<std::vector<Item>> rows;
};

struct Preset { const char* name; std::vector<std::pair<const char*, float>> values; };

struct Transport { bool playing = false; double ppq = 0, bpm = 120, barPpq = 4, arrStart = 0, arrEnd = 0; };

class Machine;

// Ljudmotorn. v = parametervärden i samma ordning som Product::params.
struct Engine
{
    virtual ~Engine() = default;
    virtual void prepare (double sampleRate) = 0;
    virtual void process (float* L, float* R, int n, const juce::MidiBuffer&, const Transport&, const float* v) = 0;
    virtual void sync (const float*) {}                              // vänta in bakgrundsarbete (vid export)
    virtual void saveExtra (juce::ValueTree&) {}                     // t.ex. repliker och inlästa ljud
    virtual void loadExtra (const juce::ValueTree&) {}
    virtual juce::String readout() { return {}; }                    // displayens vila
    virtual juce::String readoutRight() { return {}; }
    virtual bool canDrag() const { return false; }
    virtual juce::MidiFile exportMidi (const float*, double /*from*/, double /*to*/, const Transport&) { return {}; }
    std::array<std::atomic<float>, 24> view {};                      // visningsvärden till panelen
};

// Rad med steg (mönster) eller lampor (mätare).
struct Strip { const char* id; int viewIndex; int steps = -1, hits = -1, rotate = -1, enabled = -1; };

enum class Knob { wing, skirt, collar };

struct Product
{
    const char* name; const char* subtitle; const char* version; const char* treeType; const char* extension;
    bool isSynth;
    float width, height;
    look::Texture texture; look::Material lacquer, bolted; look::Texture boltedTexture; bool brushed;
    Knob knob; juce::Colour wingBody, wingFin; look::MacroColours macro; bool darkScrews;
    std::vector<Param> params;
    std::vector<Preset> presets;
    std::vector<Module> modules;
    std::vector<Strip> strips;
    juce::StringArray keepOnPreset;                                  // hör till projektet, inte till ljudet
    std::function<std::unique_ptr<Engine>()> makeEngine;
    std::function<std::unique_ptr<juce::Component> (Machine&, const char* id)> makeCustom;   // egna delar av panelen
    int indexOf (juce::StringRef id) const { for (size_t i = 0; i < params.size(); ++i) if (id == juce::StringRef (params[i].id)) return (int) i; return -1; }
};

const Product& product();                                            // definieras av varje maskin

// Egna delar av panelen kan uppdateras av klockan. true = något ändrades.
struct Ticking { virtual ~Ticking() = default; virtual bool tick() = 0; virtual void paintStatic (juce::Graphics&) {} };
} // namespace falk::lab
