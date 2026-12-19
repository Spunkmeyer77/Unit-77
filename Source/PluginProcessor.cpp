// Diode 77 - Transistor Labs. See PluginProcessor.h.
#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
const char* const kKnobIds[kpr77::kNumKnobs] = {
    "bdTune", "bdDecay", "bdAttack",
    "sdTune", "sdDecay", "sdSnappy", "sdSnappyDecay",
    "ltTune", "ltDecay", "ltBend",
    "htTune", "htDecay", "htBend",
    "cpTone", "cpDecay", "cpReverb", "cpReverbDecay",
    "chDecay", "chTone",
    "ohDecay", "ohTone",
    "cyHitDecay", "cyRingDecay", "cyTone",
    "accentAmount", "metalTune" };
const char* const kKnobNames[kpr77::kNumKnobs] = {
    "BD Tune", "BD Decay", "BD Attack",
    "SD Tune", "SD Decay", "SD Snappy", "SD Snappy Decay",
    "LT Tune", "LT Decay", "LT Bend",
    "HT Tune", "HT Decay", "HT Bend",
    "Clap Tone", "Clap Decay", "Clap Reverb", "Clap Reverb Decay",
    "CH Decay", "CH Tone",
    "OH Decay", "OH Tone",
    "Cym Hit Decay", "Cym Ring Decay", "Cym Tone",
    "Accent Amount", "Metal Tune" };
const char* const kFaderIds[kpr77::kNumFaders] = { "lvlMetronome", "lvlAccent", "lvlBD", "lvlSD", "lvlHH", "lvlCymClp", "lvlTom" };
const char* const kFaderNames[kpr77::kNumFaders] = { "Metronome", "Accent", "BD", "SD", "HH", "Cym/Clps", "Tom" };

// MIDI note -> voice (General MIDI drum map), -1 = not mapped
int noteToVoice (int n)
{
    switch (n)
    {
        case 35: case 36:                     return kpr77::BD;
        case 38: case 40:                     return kpr77::SD;
        case 41: case 43: case 45:            return kpr77::LT;
        case 47: case 48: case 50:            return kpr77::HT;
        case 39:                              return kpr77::CP;
        case 42: case 44:                     return kpr77::CH;
        case 46:                              return kpr77::OH;
        case 49: case 51: case 52: case 55: case 57: return kpr77::CY;
        case 33: case 37:                     return kpr77::MT;
        default:                              return -1;
    }
}
} // namespace

const char* Diode77Processor::knobId (int k)    { return kKnobIds[k]; }
// default knob positions: the calibrated sound is 0.5, except where the user chose another default
float Diode77Processor::knobDefault (int k)      { return k == kpr77::SdSnappy ? 0.833f : 0.5f; }
const char* Diode77Processor::knobName (int k)  { return kKnobNames[k]; }
const char* Diode77Processor::faderId (int f)   { return kFaderIds[f]; }
const char* Diode77Processor::faderName (int f) { return kFaderNames[f]; }

juce::AudioProcessorValueTreeState::ParameterLayout Diode77Processor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int f = 0; f < kpr77::kNumFaders; ++f)
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { kFaderIds[f], 1 }, kFaderNames[f],
                                                            juce::NormalisableRange<float> (0.0f, 1.0f), 0.8f));
    for (int k = 0; k < kpr77::kNumKnobs; ++k)
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { kKnobIds[k], 1 }, kKnobNames[k],
                                                            juce::NormalisableRange<float> (0.0f, 1.0f), knobDefault (k)));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "volume", 1 }, "Volume",
                                                        juce::NormalisableRange<float> (0.0f, 1.0f), 0.8f));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "clapAndCymbal", 1 }, "Clap + Cymbal", false));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "tempo", 1 }, "Tempo",
                                                        juce::NormalisableRange<float> (40.0f, 250.0f, 0.1f), 120.0f));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "modePlay", 1 }, "Mode Play", true));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "editSound", 1 }, "Edit Sound", false));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "light", 1 }, "LCD Light", false));
    return l;
}

Diode77Processor::Diode77Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "Diode77", layout())
{
    for (int k = 0; k < kpr77::kNumKnobs; ++k) knobParams[(size_t) k] = params.getRawParameterValue (kKnobIds[k]);
    for (int f = 0; f < kpr77::kNumFaders; ++f) faderParams[(size_t) f] = params.getRawParameterValue (kFaderIds[f]);
    volumeParam = params.getRawParameterValue ("volume");
    bothParam = params.getRawParameterValue ("clapAndCymbal");
}

bool Diode77Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void Diode77Processor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    pullParams();
}

void Diode77Processor::pullParams()
{
    kpr77::Params p;
    for (int k = 0; k < kpr77::kNumKnobs; ++k) p.knob[(size_t) k] = knobParams[(size_t) k]->load();
    for (int f = 0; f < kpr77::kNumFaders; ++f) p.fader[(size_t) f] = faderParams[(size_t) f]->load();
    p.volume = volumeParam->load();
    p.clapAndCymbal = bothParam->load() > 0.5f;
    engine.setParams (p);
}

void Diode77Processor::padHit (kpr77::Voice v, bool accent)
{
    const int w = padWrite.load (std::memory_order_relaxed);
    const int next = (w + 1) % kPadQueue;
    if (next == padRead.load (std::memory_order_acquire)) return;   // full
    padQueue[(size_t) w].store ((int) v | (accent ? 0x100 : 0), std::memory_order_relaxed);
    padWrite.store (next, std::memory_order_release);
}

void Diode77Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    pullParams();
    const int n = buffer.getNumSamples();

    // the beat, for the tempo LED: the host's when it plays, else the TEMPO knob's
    double bpm = params.getRawParameterValue ("tempo")->load();
    bool hostRuns = false; double ppq = 0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            hostRuns = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition()) ppq = *q;
        }
    if (hostRuns) beatPhase.store (ppq - std::floor (ppq));
    else { freePhase += n / getSampleRate() * bpm / 60.0; freePhase -= std::floor (freePhase); beatPhase.store (freePhase); }
    hostBpm.store (bpm);
    hostPlaying.store (hostRuns);

    // panel pads first, then the MIDI notes at their sample positions
    for (int r = padRead.load (std::memory_order_relaxed); r != padWrite.load (std::memory_order_acquire); r = (r + 1) % kPadQueue)
    {
        const int e = padQueue[(size_t) r].load (std::memory_order_relaxed);
        engine.trigger ((kpr77::Voice) (e & 0xff), (e & 0x100) != 0);
        hitCount[(size_t) (e & 0xff)].fetch_add (1);
        padRead.store ((r + 1) % kPadQueue, std::memory_order_release);
    }

    float* left = buffer.getWritePointer (0);
    int pos = 0;
    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        if (! msg.isNoteOn()) continue;
        midiCount.fetch_add (1);
        const int v = noteToVoice (msg.getNoteNumber());
        if (v < 0) continue;
        const int at = juce::jlimit (0, n, m.samplePosition);
        if (at > pos) { engine.render (left + pos, nullptr, at - pos); pos = at; }
        engine.trigger ((kpr77::Voice) v, msg.getVelocity() >= 100);
        hitCount[(size_t) v].fetch_add (1);
    }
    if (n > pos) engine.render (left + pos, nullptr, n - pos);
    for (int ch = 1; ch < buffer.getNumChannels(); ++ch)
        buffer.copyFrom (ch, 0, buffer, 0, 0, n);
    midi.clear();
}

juce::AudioProcessorEditor* Diode77Processor::createEditor() { return new Diode77Editor (*this); }

void Diode77Processor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = params.copyState().createXml()) copyXmlToBinary (*xml, destData);
}

void Diode77Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (params.state.getType()))
            params.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Diode77Processor(); }
