// Diode 77 - Transistor Labs. Engine preview panel: the faders, the SOUND page (the per-instrument sound
// parameters for the selected voice, shown in place of the faders), test pads and the About window.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

#include <memory>
#include <vector>

class Diode77Look : public juce::LookAndFeel_V4
{
public:
    Diode77Look();
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end,
                           juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
};

class AboutOverlay : public juce::Component
{
public:
    AboutOverlay();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override { setVisible (false); }
private:
    juce::HyperlinkButton store { "ticcoross.gumroad.com", juce::URL ("https://ticcoross.gumroad.com/") };
    juce::HyperlinkButton mail { "ticcoross@gmail.com", juce::URL ("mailto:ticcoross@gmail.com") };
};

class Diode77Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Diode77Editor (Diode77Processor&);
    ~Diode77Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    Diode77Processor& proc;
    Diode77Look look;

    struct Labeled { std::unique_ptr<juce::Slider> s; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a; juce::String name; };
    std::vector<Labeled> faders, knobs;
    Labeled volume;
    juce::ToggleButton both { "CLAP + CYMBAL" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bothAtt;

    juce::TextButton soundButton { "SOUND" };
    std::vector<std::unique_ptr<juce::TextButton>> voiceTabs;   // SOUND page: which instrument
    int soundVoice = 0;
    std::vector<std::unique_ptr<juce::TextButton>> pads;
    juce::TextButton accentPad { "ACCENT" };
    std::vector<int> lastHits;
    std::vector<float> lamps;
    AboutOverlay about;
    juce::Rectangle<int> logoArea, faderArea, padArea;

    void showPage();
    void timerCallback() override;
    static std::vector<int> knobsOf (int tab);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Diode77Editor)
};
