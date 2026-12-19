// seq_test: drives the processor's sequencer without a host and checks the hits.
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/PluginProcessor.h"
static int fails = 0;
#define CHECK(c, ...) do { if (! (c)) { ++fails; std::printf ("FAIL: " __VA_ARGS__); std::printf ("\n"); } } while (0)
int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    Diode77Processor p;
    const double sr = 48000; const int bs = 480;
    p.setPlayConfigDetails (0, 2, sr, bs);
    p.prepareToPlay (sr, bs);
    juce::AudioBuffer<float> buf (2, bs); juce::MidiBuffer midi;
    auto run = [&] (double secs) { for (int i = 0; i < (int) (secs * sr / bs); ++i) { buf.clear(); p.processBlock (buf, midi); } };
    auto hits = [&] (int v) { return p.hitCount[(size_t) v].load(); };
    auto show = [&] { kpr77::SeqDisplay d; p.getDisplay (d); std::printf ("LCD [%s] [%s] len %d hits %08x cursor %d play %d\n", d.line1, d.line2, d.length, d.hits, d.cursor, d.playStep); return d; };

    // WRITE mode, stopped: step-write a beat on A-01
    p.params.getParameter ("modePlay")->setValueNotifyingHost (0.0f);
    run (0.05);
    auto key = [&] (int k) { p.pressKey (k); run (0.02); };
    for (int s = 0; s < 16; ++s)
    {
        if (s % 4 == 0) key (8);          // BD (key 9)
        if (s == 4 || s == 12) key (10);  // SD (key 11)
        if (s % 2 == 0) key (12);         // CH (key 13)
        key (kpr77::KeyStepUp);
    }
    auto d = show();
    CHECK (d.hits == 0x5555u, "closed hat view %08x", d.hits);
    // PLAY mode, START: one bar at 120 BPM = 2 s
    p.params.getParameter ("modePlay")->setValueNotifyingHost (1.0f);
    run (0.05);
    const int bd0 = hits (0), sd0 = hits (1), ch0 = hits (5), mt0 = hits (8);
    p.pressKey (kpr77::KeyStart);
    run (4.0 - 0.001);
    d = show();
    CHECK (hits (0) - bd0 == 8, "BD hits in 2 bars: %d", hits (0) - bd0);
    CHECK (hits (1) - sd0 == 4, "SD hits: %d", hits (1) - sd0);
    CHECK (hits (5) - ch0 == 16, "CH hits: %d", hits (5) - ch0);
    CHECK (hits (8) - mt0 == 0, "no metronome in PLAY: %d", hits (8) - mt0);
    p.pressKey (kpr77::KeyStart); run (0.1);

    // pattern length: FUNC + 2 = 8 steps -> BD on 0 and 4 every 8 steps
    p.params.getParameter ("modePlay")->setValueNotifyingHost (0.0f);
    key (kpr77::KeyFunc); key (1);
    d = show();
    CHECK (d.length == 8, "length %d", d.length);
    // real-time write in WRITE mode: hit LT (key 15) live while running
    const int lt0 = hits (2), mt1 = hits (8);
    p.pressKey (kpr77::KeyStart);
    run (0.26);              // a bit past step 2 at 1/16 = 0.125 s
    p.pressKey (14);
    run (2.0);
    p.pressKey (kpr77::KeyStart); run (0.05);
    CHECK (hits (8) - mt1 >= 4, "metronome in WRITE: %d", hits (8) - mt1);
    const int ltLive = hits (2) - lt0;
    CHECK (ltLive >= 3, "live-written low tom repeats: %d", ltLive);
    key (14);                // view LT track... (toggles at cursor while stopped)
    d = show();
    std::printf ("LT track %08x\n", d.hits);

    // save and load
    juce::MemoryBlock st; p.getStateInformation (st);
    Diode77Processor q; q.setPlayConfigDetails (0, 2, sr, bs); q.prepareToPlay (sr, bs);
    q.setStateInformation (st.getData(), (int) st.getSize());
    q.processBlock (buf, midi);
    kpr77::SeqDisplay e; q.getDisplay (e);
    std::printf ("restored: len %d hits %08x\n", e.length, e.hits);
    CHECK (e.length == 8, "restored length %d", e.length);

    // chain: B-01 empty; chain I = A-01, A-01
    key (kpr77::KeyChain1); key (kpr77::KeyChainWrite); key (kpr77::KeyChainWrite);
    show();
    std::printf (fails ? "%d FAILED\n" : "ALL OK\n", fails);
    return fails;
}
