// Skärmdump av pluginets riktiga fönster (JUCE-rendering) – för granskning i CI.
// Kör: <Shot> <fil.png> [not1 not2 ...]   (spelar noterna en stund så att displayen visar dem)
#include "../Source/plugin/PluginProcessor.h"
#include <iostream>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc < 2) { std::cerr << "ange filnamn" << std::endl; return 1; }
    const auto file = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]);

    std::unique_ptr<juce::AudioProcessor> proc (createPluginFilter());
    proc->setPlayConfigDetails (0, 2, 48000.0, 512);
    proc->prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> buf (proc->getTotalNumOutputChannels(), 512);
    juce::MidiBuffer midi;
    for (int i = 2; i < argc; ++i) midi.addEvent (juce::MidiMessage::noteOn (1, juce::String (argv[i]).getIntValue(), (juce::uint8) 100), 0);
    for (int b = 0; b < 200; ++b) { proc->processBlock (buf, midi); midi.clear(); }

    std::unique_ptr<juce::AudioProcessorEditor> ed (proc->createEditor());
    ed->setVisible (true);
    for (int i = 0; i < 20; ++i) { juce::MessageManager::getInstance()->runDispatchLoopUntil (20); proc->processBlock (buf, midi); }
    const auto image = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    file.deleteFile();
    juce::FileOutputStream out (file);
    juce::PNGImageFormat png;
    if (! (out.openedOk() && png.writeImageToStream (image, out))) { std::cerr << "kunde inte spara" << std::endl; return 1; }
    std::cout << "Skärmdump: " << file.getFullPathName() << " " << image.getWidth() << "x" << image.getHeight() << std::endl;
    ed.reset();
    proc->releaseResources();
    return 0;
}
