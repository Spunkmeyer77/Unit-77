// snapshot: renders the Diode 77 panel (faders page and a SOUND page) to PNGs, for the manual and for checks.
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File dir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    Diode77Processor proc;
    proc.prepareToPlay (48000, 512);
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    auto save = [&] (const char* name)
    {
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        juce::FileOutputStream out (dir.getChildFile (name)); out.setPosition (0); out.truncate();
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    save ("panel_faders.png");
    for (auto* c : ed->getChildren())
        if (auto* b = dynamic_cast<juce::TextButton*> (c))
            if (b->getButtonText() == "SOUND") { b->setToggleState (true, juce::sendNotificationSync); b->triggerClick(); break; }
    for (auto* c : ed->getChildren())
        if (auto* b = dynamic_cast<juce::TextButton*> (c))
            if (b->getButtonText() == "CLAP") { b->triggerClick(); break; }
    save ("panel_sound.png");
    return 0;
}
