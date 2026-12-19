// Diode 77 - Transistor Labs. Engine preview: the KPR-77 voices played from MIDI notes.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/KprEngine.h"
#include "Sequencer.h"

#include <array>
#include <atomic>

class Diode77Processor : public juce::AudioProcessor
{
public:
    Diode77Processor();
    ~Diode77Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState params;

    // the panel's keys (kpr77::Key), handled by the sequencer at the start of the next block
    void pressKey (int key);
    // what the LCD and keys show
    void getDisplay (kpr77::SeqDisplay& d) { const juce::SpinLock::ScopedLockType l (displayLock); d = display; }
    // hits per voice and MIDI notes received (the panel's LCD and record LED follow them)
    std::array<std::atomic<int>, kpr77::kNumVoices> hitCount {};
    std::atomic<int> midiCount { 0 };
    std::atomic<double> beatPhase { 0.0 }, hostBpm { 120.0 };
    std::atomic<bool> hostPlaying { false };

    static const char* knobId (int k);
    static float knobDefault (int k);
    static const char* knobName (int k);
    static const char* faderId (int f);
    static const char* faderName (int f);
    // the separate outputs: one mono output per drum (CH and OH share HH), each switched on with its OWN OUT
    static constexpr int kNumOuts = 7;
    static const char* outName (int o);
    static const char* outId (int o);

private:
    kpr77::Engine engine;
    std::array<std::atomic<float>*, kpr77::kNumKnobs> knobParams {};
    std::array<std::atomic<float>*, kpr77::kNumFaders> faderParams {};
    std::atomic<float>* volumeParam = nullptr;
    std::atomic<float>* bothParam = nullptr;

    static constexpr int kPadQueue = 64;
    std::array<std::atomic<int>, kPadQueue> padQueue {};
    std::atomic<int> padWrite { 0 }, padRead { 0 };
    double freePhase = 0;
    kpr77::Sequencer seq;
    juce::SpinLock seqLock, displayLock;
    kpr77::SeqDisplay display;
    std::array<kpr77::Sequencer::Event, kpr77::Sequencer::kMaxEvents> events {};
    std::atomic<float>* modeParam = nullptr;
    std::atomic<float>* tempoParam = nullptr;
    // parameter locks in force: the value a knob plays with until its instrument's next hit (< 0 = the knob's own)
    std::array<float, kpr77::kNumKnobs> activeLock {}, pendingLock {};
    std::array<bool, kpr77::kNumKnobs> pendingSet {};
    kpr77::Params current;

    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    static BusesProperties makeBuses();
    std::array<std::atomic<float>*, kNumOuts> outParams {};
    void pullParams();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Diode77Processor)
};
