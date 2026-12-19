// Diode 77 sound engine - Transistor Labs
// The KPR-77's eight voices, each a circuit simulated sample by sample from its netlist (engine/netlists,
// calibrated against a real KPR-77), behind the calls the plug-in makes: triggers, panel levels and the
// per-instrument sound parameters. No JUCE in here, so it can be tested on its own (tools/engine_render.cpp).
#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <random>
#include <vector>

namespace tr808::circuit { class Circuit; }
namespace tr808 { class Decimator; }

namespace kpr77
{
// The instruments, in the order of the KPR-77's instrument outputs.
enum Voice : int { BD = 0, SD, LT, HT, CP, CH, OH, CY, MT, kNumVoices };   // MT = metronome click

// Sound parameters. Knobs are 0..1 with 0.5 = the calibrated KPR-77; levels are the panel faders (0..1).
enum Knob : int
{
    BdTune, BdDecay, BdAttack,
    SdTune, SdDecay, SdSnappy, SdSnappyDecay,
    LtTune, LtDecay, LtBend,
    HtTune, HtDecay, HtBend,
    CpTone, CpDecay, CpReverb, CpReverbDecay,
    ChDecay, ChTone,
    OhDecay, OhTone,
    CyHitDecay, CyRingDecay, CyTone,
    AccentAmount,
    MetalTune,
    kNumKnobs
};

enum Fader : int { FMetronome, FAccent, FBD, FSD, FHH, FCymClp, FTom, kNumFaders };

struct Params
{
    std::array<float, kNumKnobs> knob;
    std::array<float, kNumFaders> fader;
    float volume = 0.8f;
    bool clapAndCymbal = false;   // false: like the KPR-77, the CYM/CLPS slot plays one or the other
    Params() { knob.fill (0.5f); fader.fill (0.8f); }
};

class Engine
{
public:
    Engine();
    ~Engine();

    void prepare (double sampleRate);
    void setParams (const Params& p);            // any thread before render; applied at the next render
    void trigger (Voice v, bool accent);         // sequencer step or MIDI note (velocity >= 100 accents)
    // mix: main stereo-less mix; outs (may be null): one buffer per voice for the separate outputs,
    // a voice whose sepOut flag is set leaves the main mix.
    void render (float* mix, float* const* outs, int numSamples);
    void setSeparate (Voice v, bool on) { sepOut[(size_t) v] = on; }

private:
    struct VoiceState;
    std::array<std::unique_ptr<VoiceState>, kNumVoices> voices;
    std::array<bool, kNumVoices> sepOut {};
    Params want, applied;
    bool paramsDirty = true;
    double hostRate = 48000, rate = 192000;   // the circuits run at `rate` = hostRate * factor
    int factor = 4;
    float tailNorm = 4.119f;
    std::mt19937 rng { 77 };
    std::normal_distribution<float> gauss { 0.0f, 1.0f };
    double metalPhase[6] {};
    std::array<std::vector<float>, 6> metalBuf;
    std::vector<float> tmp;

    void applyParams();
    void runVoice (VoiceState& v, float* out, int numSamples);
    float voiceGain (Voice v) const;
};
} // namespace kpr77
