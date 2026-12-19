// snapshot: renders the Diode 77 panel (faders page, then EDIT SOUND on the clap with the LCD light on) to PNGs.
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
    ed->setSize (2544, 992);
    auto pump = [] { for (int i = 0; i < 6; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (40); };
    auto save = [&] (const char* name)
    {
        pump();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::FileOutputStream out (dir.getChildFile (name)); out.setPosition (0); out.truncate();
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    save ("panel_faders.png");
    proc.params.getParameter ("editSound")->setValueNotifyingHost (1.0f);
    proc.params.getParameter ("light")->setValueNotifyingHost (1.0f);
    pump();
    for (auto* c : ed->getChildren())   // key 4 = CLAP
        if (auto* b = dynamic_cast<PanelKey*> (c))
            if (b->getName() == "4") { b->triggerClick(); break; }
    save ("panel_sound.png");
    return 0;
}
