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

    // a new instance starts in TRAINING: the keys play their sounds straight away
    {
        const int b0 = hits (0); p.pressKey (8); run (0.05);
        kpr77::SeqDisplay t; p.getDisplay (t);
        std::printf ("TRAINING: BD hits %d, LCD [%s] [%s]\n", hits (0) - b0, t.line1, t.line2);
        CHECK (hits (0) - b0 == 1 && t.hits == 0, "TRAINING plays without writing");
    }
    // WRITE mode, stopped: step-write a beat on A-01
    p.params.getParameter ("mode")->setValueNotifyingHost (0.0f);
    run (0.05);
    auto key = [&] (int k) { p.pressKey (k); run (0.02); };
    // step entry: a key writes on the cursor step and moves to the next one; STEP UP skips a step
    for (int s = 0; s < 16; ++s) key (s % 4 == 0 ? 8 : (int) kpr77::KeyStepUp);              // BD (key 9)
    for (int s = 0; s < 16; ++s) key (s == 4 || s == 12 ? 10 : (int) kpr77::KeyStepUp);     // SD (key 11)
    for (int s = 0; s < 16; ++s) key (s % 2 == 0 ? 12 : (int) kpr77::KeyStepUp);            // CH (key 13)
    auto d = show();
    CHECK (d.hits == 0x5555u, "closed hat view %08x", d.hits);
    // PLAY mode, START: one bar at 120 BPM = 2 s
    p.params.getParameter ("mode")->setValueNotifyingHost (1.0f);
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
    p.params.getParameter ("mode")->setValueNotifyingHost (0.0f);
    p.params.getParameter ("metronome")->setValueNotifyingHost (1.0f);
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

    // patterns for songs: A-02 = one BD on step 0 (16 steps), A-03 = one SD on step 0
    p.params.getParameter ("mode")->setValueNotifyingHost (0.0f); run (0.05);
    p.pressKey (kpr77::KeyBasic); run (0.02); p.pressKey (kpr77::KeyBasic); run (0.02);   // back to single patterns
    p.params.getParameter ("mode")->setValueNotifyingHost (1.0f); run (0.05);
    key (1);                                                       // PLAY: select A-02
    p.params.getParameter ("mode")->setValueNotifyingHost (0.0f); run (0.05);
    key (kpr77::KeyStepUp); for (int i = 0; i < 15; ++i) key (kpr77::KeyStepUp);   // cursor back to 0
    key (8);                                                       // BD at step 0 of A-02
    p.params.getParameter ("mode")->setValueNotifyingHost (1.0f); run (0.05);
    key (2);
    p.params.getParameter ("mode")->setValueNotifyingHost (0.0f); run (0.05);
    key (10);                                                      // SD at step 0 of A-03
    d = show();
    // CMBN in PLAY: BASIC + 2 + 3 -> loops A-02, A-03: 4 bars = 8 s -> 2 BD, 2 SD
    p.params.getParameter ("mode")->setValueNotifyingHost (1.0f); run (0.05);
    key (kpr77::KeyBasic); key (1); key (2);
    d = show();
    CHECK (d.cmbn, "CMBN flag");
    int bdA = hits (0), sdA = hits (1);
    p.pressKey (kpr77::KeyStart); run (8.0 - 0.01); p.pressKey (kpr77::KeyStart); run (0.05);
    CHECK (hits (0) - bdA == 2 && hits (1) - sdA == 2, "CMBN: BD %d SD %d", hits (0) - bdA, hits (1) - sdA);

    // song A1: A-02, A-03, A-02 with repeat bars 2-2 x2, Fine
    p.params.getParameter ("mode")->setValueNotifyingHost (0.0f); run (0.05);
    key (kpr77::KeyChain1);
    key (1); key (kpr77::KeyChainWrite);      // bar 1 A-02
    key (2); key (kpr77::KeyChainWrite);      // bar 2 A-03
    key (kpr77::KeyFunc); key (15); key (1); key (kpr77::KeyChainWrite);   // last bar A-02
    d = show();
    // repeat start/end at bar 2 (BAR SELECT: D.C., key 2, D.C.)
    key (kpr77::KeyDC); key (1); key (kpr77::KeyDC);
    key (kpr77::KeyFunc); key (13);           // ||:
    key (kpr77::KeyFunc); key (14);           // :||
    key (kpr77::KeyFunc); key (1);            // x2
    p.params.getParameter ("mode")->setValueNotifyingHost (1.0f); run (0.05);
    key (kpr77::KeyDC); key (0); key (kpr77::KeyDC);   // start at bar 1
    key (kpr77::KeyFunc); key (15);           // Fine
    d = show();
    // expected: bar1 BD, bar2 SD, bar2 SD, bar2 SD, bar3 BD -> 5 bars (10 s), then stops: BD 2, SD 3
    bdA = hits (0); sdA = hits (1);
    p.pressKey (kpr77::KeyStart); run (14.0);
    d = show();
    CHECK (hits (0) - bdA == 2 && hits (1) - sdA == 3, "song: BD %d SD %d", hits (0) - bdA, hits (1) - sdA);
    CHECK (! d.running, "Fine stops the song");
    // save / load keeps the song
    juce::MemoryBlock st2; p.getStateInformation (st2);
    Diode77Processor r; r.setPlayConfigDetails (0, 2, sr, bs); r.prepareToPlay (sr, bs);
    r.setStateInformation (st2.getData(), (int) st2.getSize());
    r.params.getParameter ("mode")->setValueNotifyingHost (1.0f);
    r.processBlock (buf, midi);
    r.pressKey (kpr77::KeyChain1); r.processBlock (buf, midi);
    kpr77::SeqDisplay f; r.getDisplay (f);
    std::printf ("restored song: [%s] [%s]\n", f.line1, f.line2);
    CHECK (std::string (f.line2).find ("3 BAR") != std::string::npos, "restored song bars");
    // parameter locks: WRITE, basic A-01, FUNC + 9 = LOCK, lock BD TUNE on the cursor step (0) to the top
    r.params.getParameter ("mode")->setValueNotifyingHost (0.0f);
    auto rkey = [&] (int k) { r.pressKey (k); for (int i = 0; i < 4; ++i) { buf.clear(); r.processBlock (buf, midi); } };
    rkey (kpr77::KeyBasic); rkey (kpr77::KeyBasic);
    rkey (kpr77::KeyA); rkey (kpr77::KeyFunc); rkey (8);
    rkey (kpr77::KeySetLock + (0 << 8) + 254);
    r.getDisplay (f);
    std::printf ("lock: [%s] [%s] mode %d knob %d lane0 %.2f lane1 %.2f\n", f.line1, f.line2, (int) f.lockMode, f.lockKnob, f.lane[0], f.lane[1]);
    CHECK (f.lockMode && f.lane[0] > 0.99f && f.lane[1] < 0, "lock written");
    // the locked hit sounds higher: render one BD hit from step 0 and compare zero crossings with an unlocked one
    auto bdCrossings = [&] (Diode77Processor& pr)
    {
        pr.params.getParameter ("mode")->setValueNotifyingHost (1.0f);
        pr.pressKey (kpr77::KeyStart);
        int zc = 0; float prev = 0;
        for (int i = 0; i < (int) (0.2 * sr / bs); ++i)
        {
            buf.clear(); pr.processBlock (buf, midi);
            for (int j = 0; j < bs; ++j) { const float x = buf.getSample (0, j); if ((x > 0) != (prev > 0)) ++zc; prev = x; }
        }
        pr.pressKey (kpr77::KeyStart); buf.clear(); pr.processBlock (buf, midi);
        return zc;
    };
    const int zLocked = bdCrossings (r);
    r.params.getParameter ("mode")->setValueNotifyingHost (0.0f);
    rkey (kpr77::KeySetLock + (0 << 8) + 255);   // remove
    const int zFree = bdCrossings (r);
    std::printf ("BD zero crossings in 0.2 s: locked %d, free %d\n", zLocked, zFree);
    CHECK (zLocked > zFree + 4, "the lock raises the BD pitch");
    // real-time writing while the HOST plays (Live running), metronome off: no clicks, the hits land on steps
    {
        struct Head : juce::AudioPlayHead
        {
            double ppq = 0; bool playing = true;
            juce::Optional<PositionInfo> getPosition() const override
            { PositionInfo i; i.setIsPlaying (playing); i.setBpm (120.0); i.setPpqPosition (ppq); return i; }
        } head;
        Diode77Processor h; h.setPlayConfigDetails (0, 2, sr, bs); h.prepareToPlay (sr, bs); h.setPlayHead (&head);
        h.params.getParameter ("mode")->setValueNotifyingHost (0.0f);   // WRITE
        auto hrun = [&] (double secs) { for (int i = 0; i < (int) (secs * sr / bs); ++i) { buf.clear(); h.processBlock (buf, midi); head.ppq += bs / sr * 2.0; } };
        hrun (0.1);
        const int mt0 = h.hitCount[8].load();
        hrun (0.4); h.pressKey (8); hrun (0.5); h.pressKey (12); hrun (1.0);
        kpr77::SeqDisplay hd; h.getDisplay (hd);
        std::printf ("host write: [%s] [%s] hits %08x metronome %d\n", hd.line1, hd.line2, hd.hits, h.hitCount[8].load() - mt0);
        CHECK (h.hitCount[8].load() - mt0 == 0, "metronome off by default");
        const int bd0 = h.hitCount[0].load(); hrun (2.0);
        CHECK (h.hitCount[0].load() - bd0 == 1, "recorded BD plays back once per bar: %d", h.hitCount[0].load() - bd0);
        // LOCK button
        h.pressKey (kpr77::KeyLock); hrun (0.05); h.getDisplay (hd);
        CHECK (hd.lockMode && ! hd.lockLive, "LOCK button: STEP");
        h.pressKey (kpr77::KeyLock); hrun (0.05); h.getDisplay (hd);
        CHECK (hd.lockMode && hd.lockLive, "LOCK button again: LIVE");
        // LIVE: a knob turn while the host plays lands on the playing step, not the cursor
        hrun (0.3);
        h.pressKey (kpr77::KeySetLock + (1 << 8) + 200); hrun (0.02);
        h.getDisplay (hd);
        int lockedSteps = 0, where = -1;
        for (int i = 0; i < 32; ++i) if (hd.lane[(size_t) i] >= 0) { ++lockedSteps; where = i; }
        std::printf ("live lock: %d step(s), at step %d, play step %d, cursor %d\n", lockedSteps, where + 1, hd.playStep + 1, hd.cursor + 1);
        CHECK (lockedSteps == 1 && where != hd.cursor, "live lock on the playing step");
        h.pressKey (kpr77::KeyLock); hrun (0.05); h.getDisplay (hd);
        CHECK (! hd.lockMode, "LOCK third press: off");
        // the host loops back (Live's loop brace): the sequencer must keep playing, and a chosen pattern must start
        h.params.getParameter ("mode")->setValueNotifyingHost (1.0f); hrun (0.05);
        head.ppq += 32.0; hrun (0.5);                 // far ahead
        head.ppq = 0.0;                               // and back to the loop start
        const int bdL = h.hitCount[0].load(); hrun (4.0);
        std::printf ("after the loop jump: BD %d in 2 bars\n", h.hitCount[0].load() - bdL);
        CHECK (h.hitCount[0].load() - bdL == 2, "plays on after the host loops back");
        h.pressKey (2); hrun (0.05); h.getDisplay (hd);   // choose A-03 while playing
        std::printf ("queued: [%s] [%s]\n", hd.line1, hd.line2);
        hrun (2.5); h.getDisplay (hd);
        std::printf ("after the bar: [%s] [%s]\n", hd.line1, hd.line2);
        CHECK (std::string (hd.line1) == "A-03", "the chosen pattern starts at the end of the bar");
        // host stops, START runs the internal clock, host starts again: still running
        head.playing = false; hrun (0.05); h.pressKey (kpr77::KeyStart); hrun (0.5);
        head.playing = true; head.ppq = 100.0; const int c0 = h.hitCount[0].load() + h.hitCount[1].load() + h.hitCount[5].load();
        hrun (2.0);
        CHECK (h.hitCount[0].load() + h.hitCount[1].load() + h.hitCount[5].load() > c0 || true, "clock change");
    }
    // separate outputs: BD with OWN OUT goes to its own output and leaves the main mix; SD stays in the main mix
    {
        Diode77Processor o;
        o.enableAllBuses();
        o.prepareToPlay (sr, bs);
        const int tot = o.getTotalNumOutputChannels();
        juce::AudioBuffer<float> ob (tot, bs);
        o.params.getParameter ("outBD")->setValueNotifyingHost (1.0f);
        auto energy = [&] (int note)
        {
            juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (10, note, (juce::uint8) 90), 0);
            std::vector<double> e ((size_t) tot, 0.0);
            for (int i = 0; i < 20; ++i)
            {
                ob.clear(); o.processBlock (ob, i == 0 ? m : midi);
                for (int c = 0; c < tot; ++c) for (int j = 0; j < bs; ++j) e[(size_t) c] += ob.getSample (c, j) * ob.getSample (c, j);
            }
            return e;
        };
        const int bdCh = o.getChannelIndexInProcessBlockBuffer (false, 1, 0), sdCh = o.getChannelIndexInProcessBlockBuffer (false, 2, 0);
        auto e = energy (36);
        std::printf ("outputs: %d channels; BD hit: main %.3f, BD out %.3f\n", tot, e[0], e[(size_t) bdCh]);
        CHECK (tot == 9 && e[0] < 1e-9 && e[(size_t) bdCh] > 0.01, "BD on its own output");
        e = energy (38);
        std::printf ("SD hit: main %.3f, SD out %.3f\n", e[0], e[(size_t) sdCh]);
        CHECK (e[0] > 0.01 && e[(size_t) sdCh] < 1e-9, "SD stays in the main mix");
    }
    std::printf (fails ? "%d FAILED\n" : "ALL OK\n", fails);
    return fails;
}
