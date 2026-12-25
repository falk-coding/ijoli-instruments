// Skärmdump av pluginets riktiga fönster (JUCE-rendering) – för granskning i CI.
// Kör: <Shot> --test (tester av pluginlagret) eller <Shot> <fil.png> [--page] [--2x] [not1 not2 ...]   (spelar noterna en stund så att displayen visar dem)
#include "stress/Stress.h"
#include "../Source/plugin/PluginProcessor.h"
#include "PluginTest.h"
#include <iostream>
#include "../Source/ui/Editor.h"
#include "guide/GuidePanel.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    ijoli::license::useTestClock();
    if (ijoli::stress::wanted()) return ijoli::stress::run<Ls40Processor>();
    if (argc < 2) { std::cerr << "ange filnamn" << std::endl; return 1; }
    if (juce::String (argv[1]) == "--test") return plugintest::run();
    const auto file = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]);

    std::unique_ptr<juce::AudioProcessor> proc (createPluginFilter());
    proc->setPlayConfigDetails (0, 2, 48000.0, 512);
    proc->prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> buf (proc->getTotalNumOutputChannels(), 512);
    juce::MidiBuffer midi;
    proc->setCurrentProgram (0);
    bool page = false, help = false;
    float scale = 1.0f;
    for (int i = 2; i < argc; ++i) if (juce::String (argv[i]) == "--2x") scale = 2.0f;
    juce::String ask;
    for (int i = 2; i < argc; ++i) if (juce::String (argv[i]).startsWith ("--help")) { help = true; ask = juce::String::fromUTF8 (argv[i]).fromFirstOccurrenceOf ("=", false, false); }
    for (int i = 2; i < argc; ++i) if (juce::String (argv[i]) == "--page") page = true;
    for (int i = 2; i < argc; ++i) if (argv[i][0] != '-') midi.addEvent (juce::MidiMessage::noteOn (1, juce::String (argv[i]).getIntValue(), (juce::uint8) 100), 0);
    for (int b = 0; b < 200; ++b) { proc->processBlock (buf, midi); midi.clear(); }

    std::unique_ptr<juce::AudioProcessorEditor> ed (proc->createEditor());
    ed->setVisible (true);
    if (help)
    {
        std::function<void (juce::Component*)> openHelp = [&] (juce::Component* c)
        {
            if (auto* b = dynamic_cast<ijoli::guide::LogoButton*> (c)) b->onClick();
            if (auto* p = dynamic_cast<ijoli::guide::Panel*> (c)) if (ask.isNotEmpty()) p->setQuestion (ask);
            for (auto* k : c->getChildren()) openHelp (k);
        };
        openHelp (ed.get());
    }
    if (page)
    {
        auto& p = dynamic_cast<Ls40Processor&> (*proc);
        auto* form = p.apvts.getParameter ("arrForm");
        form->setValueNotifyingHost (form->convertTo0to1 (1.0f));
        dynamic_cast<ls40::ui::Editor&> (*ed).showChords (true);
    }
    for (int i = 0; i < 20; ++i) { juce::MessageManager::getInstance()->runDispatchLoopUntil (20); proc->processBlock (buf, midi); }
    dynamic_cast<ls40::ui::Editor&> (*ed).refreshNow();
    const auto image = ed->createComponentSnapshot (ed->getLocalBounds(), true, scale);
    file.deleteFile();
    juce::FileOutputStream out (file);
    juce::PNGImageFormat png;
    if (! (out.openedOk() && png.writeImageToStream (image, out))) { std::cerr << "kunde inte spara" << std::endl; return 1; }
    std::cout << "Skärmdump: " << file.getFullPathName() << " " << image.getWidth() << "x" << image.getHeight() << std::endl;
    ed.reset();
    proc->releaseResources();
    return 0;
}
