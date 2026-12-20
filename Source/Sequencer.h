// Diode 77 - Transistor Labs. The KPR-77-style sequencer: 48 patterns (groups A, B, C x 16), each up to 32 steps
// with its own step resolution; real-time and step writing, erase, CMBN (adjacent patterns played in a loop),
// six songs (groups A, B, C x CHAIN I / II) of up to 64 bars with a repeat section (||: :||, x1-9), Fine or D.S.
// at the end, BAR SELECT, D.C. and D.S.; tom flam and the clap + cymbal function. It runs on the audio thread;
// the panel sends key presses through a queue and reads a display snapshot.
#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <cstdint>

namespace kpr77
{
constexpr int kSeqInstruments = 8;   // BD SD LT HT CP CH OH CY (same order as Voice)
constexpr int kPatterns = 48, kChainLen = 64, kMaxSteps = 32, kSongs = 6;
constexpr int kLockKnobs = 26;      // the sound knobs (Knob in KprEngine.h)
constexpr uint8_t kNoLock = 255;    // lock values 0..254 = knob 0..1

struct Pattern
{
    uint8_t length = 16, res = 0;                // res: 0..3 = 4, 6, 8, 12 steps per beat
    std::array<uint32_t, kSeqInstruments> inst {};
    uint32_t accent = 0;
    std::array<std::array<uint8_t, kLockKnobs>, kMaxSteps> locks;   // parameter locks per step
    Pattern() { for (auto& st : locks) st.fill (kNoLock); }
};

struct Chain   // a song
{
    uint8_t count = 0;                           // bars
    std::array<uint8_t, kChainLen> pat {};
    int8_t repStart = -1, repEnd = -1;           // bars (0-based) of the repeat section
    uint8_t repCount = 1;                        // extra passes of the section (1-9)
    bool fine = false;                           // at the end: stop (Fine) or go back (D.S.)
    bool closed = false;                         // the last bar was written (FUNC SET + 16)
};

// the panel keys, in the editor's order
enum Key : int
{
    KeyNum1 = 0,            // 0..15: keys 1-16
    KeyFunc = 16, KeyA, KeyB, KeyC, KeyChain1, KeyChain2, KeyBasic, KeyChainWrite, KeyStepDown, KeyStepUp, KeyDC, KeyDS, KeyStart,
    KeyLock,                // the LOCK button: parameter-lock mode on / off (WRITE mode)
    kNumKeys,
    KeyAudition = 100,      // 100 + voice: play the sound only (EDIT SOUND)
    KeySetLock = 0x10000,   // + knob << 8 + value (0..254, 255 = remove): lock a knob on the step
    KeyViewLock = 0x20000   // + knob: the LCD shows that knob's locks
};

// what the panel shows (copied out under a lock)
struct SeqDisplay
{
    int length = 16, cursor = -1, playStep = -1;
    uint32_t hits = 0, accent = 0;
    char line1[16] {}, line2[16] {};
    bool write = false, chain = false, cmbn = false, accentArmed = false, funcArmed = false, eraseArmed = false,
         basicArmed = false, barSelect = false, running = false, basicView = true;
    int keyVoice = -1;       // the voice a key press just chose (EDIT SOUND follows it)
    bool train = false;      // MODE at TRAINING
    bool lockMode = false;   // parameter locks: the bars show the lock values of lockKnob
    bool lockLive = false;   // LOCK LIVE: while running, knob turns lock the playing step
    int lockKnob = 0, lockStep = -1;
    std::array<float, kMaxSteps> lane {};            // < 0 = no lock
    std::array<uint8_t, kLockKnobs> stepLocks {};    // the locks of lockStep (the cursor step)
    std::array<uint8_t, kLockKnobs> playLocks {};    // the locks of the step playing now (all kNoLock when stopped)
};

class Sequencer
{
public:
    static constexpr int kMaxEvents = 1024;
    // a hit, or (knob >= 0) a parameter lock for the hits that follow at the same offset
    struct Event { int offset; int voice; bool accent; int knob = -1; float value = 0; };

    void setSampleRate (double sr) { sampleRate = sr; }
    void key (int k, bool writeMode, std::array<Event, kMaxEvents>& ev, int& nev);
    // fills ev with the hits inside this block. beat: position in beats at the block start; beatsPerSample > 0.
    void process (double beat, double beatsPerSample, int numSamples, bool hostRunning, bool writeMode,
                  std::array<Event, kMaxEvents>& ev, int& nev);
    void makeDisplay (SeqDisplay& d, bool writeMode);
    void message (const char* a, const char* b);   // a two-line LCD message for a moment

    bool clapAndCymbalToggled = false;   // FUNC + 15 asks the processor to flip the parameter
    bool tomFlam = false;
    bool train = false;                  // MODE at TRAINING: keys 1-16 play their sounds, nothing is written or chosen

    // state (patterns, songs, flam) for saving with the song
    juce::MemoryBlock save() const;
    void load (const void* data, size_t size);

private:
    std::array<Pattern, kPatterns> patterns {};
    std::array<Chain, kSongs> chains {};
    double sampleRate = 44100;

    int group = 0, number = 0;       // selected pattern = group * 16 + number
    int queued = -1;                 // pattern to switch to at the end of the current one
    int songSel = -1;                // -1 = basic patterns, else the song (group * 2 + chain)
    int songPos = 0, repLeft = 0, barSel = 0;
    bool pendingStart = false, pendingDC = false, pendingDS = false, songDone = false;
    int cmbnFirst = -1, cmbnLast = -1, cmbnPick = -1;   // CMBN range, and the first key of a new one
    int playing = 0;                 // the pattern being played
    int counter = 0;                 // next step of the playing pattern
    int playStep = -1;
    long long lastGlobal = -1;
    int lastRes = -1;
    bool running = false, internalRun = false, wasRunning = false, lastClockHost = false;
    double internalBeat = 0;
    long long lastBeat = -1;

    int viewVoice = -1;              // -1 = BASIC VIEW (all instruments)
    int cursor = 0;
    bool accentArmed = false, funcArmed = false, eraseArmed = false, basicArmed = false, barSelArmed = false, finalArmed = false;
    int lockMode = 0;        // 0 off, 1 LOCK STEP (the cursor step), 2 LOCK LIVE (the playing step while running)
    int lockKnob = 0;
    void cycleLock();
    int barDigits = 1;
    int keyVoice = -1;
    int flamPending[2] = { -1, -1 };  // samples to the second tom hit (LT, HT)

    char msg1[16] {}, msg2[16] {};
    int msgSamples = 0;
    double curFrac = 0;              // how far into the playing step (for real-time writing)
    int skipStep = -1; uint32_t skipMask = 0;   // hits just played live, not to repeat on that step

    int selected() const { return group * 16 + number; }
    bool inSong() const { return songSel >= 0; }
    bool songHasBars() const { return songSel >= 0 && chains[(size_t) songSel].count > 0; }
    void startPattern (int p) { playing = p; counter = 0; }
    void resetToStart();
    void advanceSong();
    void onWrap();
    void fireStep (int offset, std::array<Event, kMaxEvents>& ev, int& nev);
    static int stepsPerBeat (int res) { static const int r[4] { 4, 6, 8, 12 }; return r[res & 3]; }
};
} // namespace kpr77
