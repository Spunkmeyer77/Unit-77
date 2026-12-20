// Diode 77 - Transistor Labs. See PluginProcessor.h.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>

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

namespace
{
const char* const kOutNames[Diode77Processor::kNumOuts] { "BD", "SD", "Low Tom", "High Tom", "Clap", "HH", "Cymbal" };
const char* const kOutIds[Diode77Processor::kNumOuts] { "outBD", "outSD", "outLT", "outHT", "outCP", "outHH", "outCY" };
// voice (BD SD LT HT CP CH OH CY) -> output
constexpr int kVoiceOut[8] { 0, 1, 2, 3, 4, 5, 5, 6 };
}
const char* Diode77Processor::outName (int o) { return kOutNames[o]; }
const char* Diode77Processor::outId (int o)   { return kOutIds[o]; }

// main stereo out + one mono out per drum (the standalone app keeps only the main out)
juce::AudioProcessor::BusesProperties Diode77Processor::makeBuses()
{
    auto buses = BusesProperties().withOutput ("Main", juce::AudioChannelSet::stereo(), true);
    if (juce::PluginHostType::getPluginLoadedAs() != juce::AudioProcessor::wrapperType_Standalone)
        for (auto* name : kOutNames)
            buses = buses.withOutput (name, juce::AudioChannelSet::mono(), true);
    return buses;
}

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
    // MODE: WRITE (write patterns), TRAINING (the keys play the sounds - the default, so a new instance plays at once), PLAY (choose patterns)
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mode", 1 }, "Mode", juce::StringArray { "Write", "Training", "Play" }, 1));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "editSound", 1 }, "Edit Sound", false));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "light", 1 }, "LCD Light", false));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "metronome", 1 }, "Metronome", false));
    for (int o = 0; o < kNumOuts; ++o)
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { kOutIds[o], 1 }, juce::String (kOutNames[o]) + " Own Out", false));
    return l;
}

Diode77Processor::Diode77Processor()
    : AudioProcessor (makeBuses()),
      params (*this, nullptr, "Diode77", layout())
{
    for (int k = 0; k < kpr77::kNumKnobs; ++k) knobParams[(size_t) k] = params.getRawParameterValue (kKnobIds[k]);
    for (int f = 0; f < kpr77::kNumFaders; ++f) faderParams[(size_t) f] = params.getRawParameterValue (kFaderIds[f]);
    volumeParam = params.getRawParameterValue ("volume");
    bothParam = params.getRawParameterValue ("clapAndCymbal");
    modeParam = params.getRawParameterValue ("mode");
    tempoParam = params.getRawParameterValue ("tempo");
    for (int o = 0; o < kNumOuts; ++o) outParams[(size_t) o] = params.getRawParameterValue (kOutIds[o]);
    seq.makeDisplay (display, false);   // the LCD shows A-01 before any audio runs
    activeLock.fill (-1.0f);
    static_assert (kpr77::kLockKnobs == kpr77::kNumKnobs, "lock knobs");
}

bool Diode77Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    for (int b = 1; b < l.outputBuses.size(); ++b)   // each drum output: mono, or switched off by the host
    {
        const auto& set = l.outputBuses.getReference (b);
        if (! set.isDisabled() && set != juce::AudioChannelSet::mono()) return false;
    }
    return l.inputBuses.isEmpty();
}

void Diode77Processor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    seq.setSampleRate (sampleRate);
    pullParams();
}

void Diode77Processor::pullParams()
{
    kpr77::Params p;
    for (int k = 0; k < kpr77::kNumKnobs; ++k)
        p.knob[(size_t) k] = activeLock[(size_t) k] >= 0.0f ? activeLock[(size_t) k] : knobParams[(size_t) k]->load();
    for (int f = 0; f < kpr77::kNumFaders; ++f) p.fader[(size_t) f] = faderParams[(size_t) f]->load();
    p.volume = volumeParam->load();
    p.clapAndCymbal = bothParam->load() > 0.5f;
    current = p;
    engine.setParams (p);
}

void Diode77Processor::pressKey (int key)
{
    const int w = padWrite.load (std::memory_order_relaxed);
    const int next = (w + 1) % kPadQueue;
    if (next == padRead.load (std::memory_order_acquire)) return;   // full
    padQueue[(size_t) w].store (key, std::memory_order_relaxed);
    padWrite.store (next, std::memory_order_release);
}

void Diode77Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    pullParams();
    const int n = buffer.getNumSamples();
    const double sr = getSampleRate();
    const int modeIndex = juce::roundToInt (modeParam->load());
    const bool write = modeIndex == 0;
    seq.train = modeIndex == 1;

    // the host's position and tempo, or the TEMPO knob's when the host is stopped
    double bpm = tempoParam->load();
    bool hostRuns = false; double ppq = 0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            hostRuns = pos->getIsPlaying();
            if (hostRuns) if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) ppq = *q;
        }
    const double bps = bpm / 60.0 / sr;
    if (hostRuns) beatPhase.store (ppq - std::floor (ppq));
    else { freePhase += n * bps; freePhase -= std::floor (freePhase); beatPhase.store (freePhase); }
    hostBpm.store (bpm);
    hostPlaying.store (hostRuns);

    int nev = 0;
    {
        const juce::SpinLock::ScopedLockType lock (seqLock);
        // panel keys first, then the sequencer's steps in this block
        for (int r = padRead.load (std::memory_order_relaxed); r != padWrite.load (std::memory_order_acquire); r = (r + 1) % kPadQueue)
        {
            seq.key (padQueue[(size_t) r].load (std::memory_order_relaxed), write, events, nev);
            padRead.store ((r + 1) % kPadQueue, std::memory_order_release);
        }
        // the metronome clicks in WRITE mode only when the METRO button is on
        seq.process (ppq, bps, n, hostRuns, write && params.getRawParameterValue ("metronome")->load() > 0.5f, events, nev);
        if (seq.clapAndCymbalToggled)
        {
            seq.clapAndCymbalToggled = false;
            const bool both = bothParam->load() < 0.5f;
            if (auto* prm = params.getParameter ("clapAndCymbal")) prm->setValueNotifyingHost (both ? 1.0f : 0.0f);
            seq.message ("CY+CP", both ? "BOTH" : "SHARED");
            pullParams();
        }
        const juce::SpinLock::ScopedTryLockType dl (displayLock);
        if (dl.isLocked()) seq.makeDisplay (display, write);
    }
    // MIDI notes join the list at their sample positions
    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        if (! msg.isNoteOn()) continue;
        midiCount.fetch_add (1);
        const int v = noteToVoice (msg.getNoteNumber());
        if (v < 0 || nev >= kpr77::Sequencer::kMaxEvents) continue;
        events[(size_t) nev++] = { juce::jlimit (0, n, m.samplePosition), v, msg.getVelocity() >= 100 };
    }
    std::stable_sort (events.begin(), events.begin() + nev, [] (const auto& a, const auto& b) { return a.offset < b.offset; });

    // the drum outputs that are switched on (OWN OUT) and that the host has: those drums leave the main mix
    const int numCh = buffer.getNumChannels();
    for (int ch = 1; ch < numCh; ++ch) buffer.clear (ch, 0, n);
    float* outCh[kNumOuts] {};
    for (int o = 0; o < kNumOuts; ++o)
        if (outParams[(size_t) o]->load() > 0.5f)
            if (auto* bus = getBus (false, o + 1))
                if (bus->isEnabled() && bus->getNumberOfChannels() > 0)
                {
                    const int ch = getChannelIndexInProcessBlockBuffer (false, o + 1, 0);
                    if (ch > 0 && ch < numCh) outCh[o] = buffer.getWritePointer (ch);
                }
    for (int v = 0; v < 8; ++v) engine.setSeparate ((kpr77::Voice) v, outCh[kVoiceOut[v]] != nullptr);
    engine.setSeparate (kpr77::MT, false);
    float* voiceOut[kpr77::kNumVoices] {};
    auto renderTo = [&] (int from, int count)
    {
        bool any = false;
        for (int v = 0; v < 8; ++v)
        {
            voiceOut[v] = (v != kpr77::OH && outCh[kVoiceOut[v]] != nullptr) ? outCh[kVoiceOut[v]] + from : nullptr;   // OH plays through the CH circuit
            any = any || voiceOut[v] != nullptr;
        }
        engine.render (buffer.getWritePointer (0) + from, any ? voiceOut : nullptr, count);
    };
    float* left = buffer.getWritePointer (0);
    juce::ignoreUnused (left);
    int pos = 0;
    for (int e = 0; e < nev; ++e)
    {
        const auto& ev = events[(size_t) e];
        if (ev.knob >= 0) { pendingLock[(size_t) ev.knob] = ev.value; pendingSet[(size_t) ev.knob] = true; continue; }
        const int at = juce::jlimit (0, n, ev.offset);
        if (at > pos) { renderTo (pos, at - pos); pos = at; }
        // this hit plays with its step's locks; a hit without them goes back to the knobs
        if (ev.voice < kpr77::MT)
        {
            static constexpr int first[8] { 0, 3, 7, 10, 13, 17, 19, 21 }, count[8] { 3, 4, 3, 3, 4, 2, 2, 3 };
            bool changed = false;
            auto apply = [&] (int k)
            {
                const float v = pendingSet[(size_t) k] ? pendingLock[(size_t) k] : -1.0f;
                if (v != activeLock[(size_t) k]) { activeLock[(size_t) k] = v; changed = true; }
                pendingSet[(size_t) k] = false;
            };
            for (int k = first[ev.voice]; k < first[ev.voice] + count[ev.voice]; ++k) apply (k);
            apply (kpr77::AccentAmount); apply (kpr77::MetalTune);
            if (changed) pullParams();
        }
        engine.trigger ((kpr77::Voice) ev.voice, ev.accent);
        hitCount[(size_t) ev.voice].fetch_add (1);
    }
    pendingSet.fill (false);
    if (n > pos) renderTo (pos, n - pos);
    if (auto* mainBus = getBus (false, 0))   // main: the mono mix on both sides
        if (mainBus->getNumberOfChannels() > 1 && numCh > 1)
            buffer.copyFrom (1, 0, buffer, 0, 0, n);
    midi.clear();
}

juce::AudioProcessorEditor* Diode77Processor::createEditor() { return new Diode77Editor (*this); }

void Diode77Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = params.copyState();
    juce::MemoryBlock pat;
    { const juce::SpinLock::ScopedLockType lock (seqLock); pat = seq.save(); }
    state.setProperty ("patterns", pat.toBase64Encoding(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void Diode77Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (params.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            juce::MemoryBlock pat;
            if (pat.fromBase64Encoding (state.getProperty ("patterns").toString()))
            {
                const juce::SpinLock::ScopedLockType lock (seqLock);
                seq.load (pat.getData(), pat.getSize());
            }
            state.removeProperty ("patterns", nullptr);
            params.replaceState (state);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Diode77Processor(); }
