// Diode 77 - Transistor Labs. The KPR-77-style sequencer: 48 patterns (groups A, B, C x 16), each up to 32 steps
// with its own step resolution, real-time and step writing, erase, two chains, tom flam and the clap + cymbal
// function. It runs on the audio thread; the panel sends key presses through a queue and reads a display snapshot.
#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <cstdint>

namespace kpr77
{
constexpr int kSeqInstruments = 8;   // BD SD LT HT CP CH OH CY (same order as Voice)
constexpr int kPatterns = 48, kChainLen = 64, kMaxSteps = 32;

struct Pattern
{
    uint8_t length = 16, res = 0;                // res: 0..3 = 4, 6, 8, 12 steps per beat
    std::array<uint32_t, kSeqInstruments> inst {};
    uint32_t accent = 0;
};

struct Chain { uint8_t count = 0; std::array<uint8_t, kChainLen> pat {}; };

// the panel keys, in the editor's order
enum Key : int
{
    KeyNum1 = 0,            // 0..15: keys 1-16
    KeyFunc = 16, KeyA, KeyB, KeyC, KeyChain1, KeyChain2, KeyBasic, KeyChainWrite, KeyStepDown, KeyStepUp, KeyDC, KeyDS, KeyStart,
    kNumKeys
};

// what the panel shows (copied out under a lock)
struct SeqDisplay
{
    int length = 16, cursor = -1, playStep = -1;
    uint32_t hits = 0, accent = 0;
    char line1[16] {}, line2[16] {};
    bool write = false, chain = false, accentArmed = false, funcArmed = false, eraseArmed = false, running = false, basicView = true;
    int keyVoice = -1;       // the voice a key press just chose (EDIT SOUND follows it)
};

class Sequencer
{
public:
    static constexpr int kMaxEvents = 256;
    struct Event { int offset; int voice; bool accent; };

    // called once per block from the audio thread
    void setSampleRate (double sr) { sampleRate = sr; }
    void key (int k, bool writeMode, std::array<Event, kMaxEvents>& ev, int& nev);
    // fills ev with the hits inside this block. beat: position in beats at the block start; beatsPerSample > 0.
    void process (double beat, double beatsPerSample, int numSamples, bool hostRunning, bool writeMode,
                  std::array<Event, kMaxEvents>& ev, int& nev);
    void makeDisplay (SeqDisplay& d, bool writeMode);

    bool clapAndCymbalToggled = false;   // FUNC + 15 asks the processor to flip the parameter
    bool tomFlam = false;
    void message (const char* a, const char* b);   // a two-line LCD message for a moment

    // state (patterns, chains, flam) for saving with the song
    juce::MemoryBlock save() const;
    void load (const void* data, size_t size);

private:
    std::array<Pattern, kPatterns> patterns {};
    std::array<Chain, 2> chains {};
    double sampleRate = 44100;

    int group = 0, number = 0;       // selected pattern = group * 16 + number
    int queued = -1;                 // pattern to switch to at the end of the current one
    int chainSel = -1;               // -1 = basic patterns, 0/1 = chain I/II
    int chainPos = 0;
    int playing = 0;                 // the pattern being played
    int counter = 0;                 // next step of the playing pattern
    int playStep = -1;
    long long lastGlobal = -1;       // the last step boundary fired
    int lastRes = -1;
    bool running = false, internalRun = false, wasRunning = false;
    double internalBeat = 0;
    long long lastBeat = -1;

    int viewVoice = -1;              // -1 = BASIC VIEW (all instruments)
    int cursor = 0;
    bool accentArmed = false, funcArmed = false, eraseArmed = false;
    int keyVoice = -1;
    int flamPending[2] = { -1, -1 };  // samples to the second tom hit (LT, HT)

    char msg1[16] {}, msg2[16] {};
    int msgSamples = 0;

    int selected() const { return group * 16 + number; }
    double curFrac = 0;              // how far into the playing step (for real-time writing)
    int skipStep = -1; uint32_t skipMask = 0;   // hits just played live, not to repeat on that step
    void startPattern (int p) { playing = p; counter = 0; }
    void onWrap();
    void fireStep (int offset, std::array<Event, kMaxEvents>& ev, int& nev);
    static int stepsPerBeat (int res) { static const int r[4] { 4, 6, 8, 12 }; return r[res & 3]; }
};
} // namespace kpr77
