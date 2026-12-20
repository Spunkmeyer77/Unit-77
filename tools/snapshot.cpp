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
    ed->setSize (2544, 1017);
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
    // the slide, frame by frame (fader area only)
    for (int f = 0; f < 16; ++f)
    {
        juce::MessageManager::getInstance()->runDispatchLoopUntil (25);
        auto img = ed->createComponentSnapshot ({ 1420, 80, 800, 300 }, true, 1.0f);
        juce::FileOutputStream out (dir.getChildFile ("slide_" + juce::String (f).paddedLeft ('0', 2) + ".png")); out.setPosition (0); out.truncate();
        juce::PNGImageFormat().writeImageToStream (img, out);
    }
    pump();
    for (auto* c : ed->getChildren())   // key 4 = CLAP
        if (auto* b = dynamic_cast<PanelKey*> (c))
            if (b->getName() == "4") { b->triggerClick(); break; }
    save ("panel_sound.png");
    for (auto* c : ed->getChildren()) if (auto* b = dynamic_cast<PanelKey*> (c)) if (b->getName() == "13") { b->triggerClick(); break; }
    save ("panel_sound_hh.png");
    for (auto* c : ed->getChildren()) if (auto* b = dynamic_cast<PanelKey*> (c)) if (b->getName() == "3") { b->triggerClick(); break; }
    save ("panel_sound_cy.png");
    // LOCK mode on A-01: a BD on every 4th step, BD TUNE locked on four steps
    juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi;
    auto block = [&] { for (int i = 0; i < 3; ++i) { buf.clear(); proc.processBlock (buf, midi); } };
    proc.params.getParameter ("editSound")->setValueNotifyingHost (0.0f);
    proc.params.getParameter ("modePlay")->setValueNotifyingHost (0.0f); block();
    for (int st = 0; st < 16; ++st) { if (st % 4 == 0) { proc.pressKey (8); block(); } proc.pressKey (kpr77::KeyStepUp); block(); }
    proc.pressKey (kpr77::KeyFunc); block(); proc.pressKey (8); block();
    const int vals[4] { 60, 140, 200, 254 };
    for (int st = 0; st < 16; ++st)
    {
        if (st % 4 == 0) { proc.pressKey (kpr77::KeySetLock + (0 << 8) + vals[st / 4]); block(); }
        proc.pressKey (kpr77::KeyStepUp); block();
    }
    for (int st = 0; st < 12; ++st) { proc.pressKey (kpr77::KeyStepUp); block(); }
    pump();
    for (auto* c : ed->getChildren())   // key 9 = BD page
        if (auto* b = dynamic_cast<PanelKey*> (c))
            if (b->getName() == "9") { b->triggerClick(); break; }
    pump(); block(); pump(); block();
    proc.pressKey (kpr77::KeySetLock + (0 << 8) + 225); block(); pump(); block();   // and a lock on the cursor step
    save ("panel_lock.png");
    return 0;
}
