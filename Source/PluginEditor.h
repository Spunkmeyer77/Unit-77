// Diode 77 - Transistor Labs. The photorealistic panel: knobs, faders, keys and slide switches drawn from photos,
// the LCD (Lcd.h), the two LEDs, the LIGHT button, EDIT SOUND (the fader area shows the instrument's sound knobs)
// and the About window behind the logo. Everything scales with the window.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "Lcd.h"

#include <array>
#include <memory>
#include <vector>

struct PanelImages
{
    juce::Image panel, knob, fader, keyUp, keyDown, startUp, startDown, switchNub, buttonBlack;
    juce::Typeface::Ptr inter, serif, symbols;
    PanelImages();
};

class KnobSlider : public juce::Slider
{
public:
    explicit KnobSlider (const PanelImages& im) : img (im) { setSliderStyle (RotaryVerticalDrag); setTextBoxStyle (NoTextBox, true, 0, 0); }
    void paint (juce::Graphics&) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (onDoubleClick) onDoubleClick(); else juce::Slider::mouseDoubleClick (e); }
    std::function<void()> onDoubleClick;   // LOCK mode: removes the step's lock
    float lockArc = -1.0f;                 // EDIT SOUND: the lock of the step playing now (< 0 = none), shown as an arc
    bool locked = false;                   // LOCK mode: this step has a lock on the knob
    float fixedValue = -1.0f;              // LOCK mode: the knob is drawn here (its normal setting) and never turns;
                                           // the lock value (getValue) is shown by an orange arc and pointer
private:
    const PanelImages& img;
};

class FaderSlider : public juce::Slider
{
public:
    explicit FaderSlider (const PanelImages& im) : img (im) { setSliderStyle (LinearVertical); setTextBoxStyle (NoTextBox, true, 0, 0); }
    void paint (juce::Graphics&) override;
    float travelTop = 0, travelBottom = 0;   // the cap's centre range in this component
private:
    const PanelImages& img;
};

class PanelKey : public juce::Button
{
public:
    PanelKey (const PanelImages& im, const juce::String& label, bool orange, int cornerNumber, bool cornerMark, bool serif)
        : juce::Button (label), img (im), text (label), isOrange (orange), corner (cornerNumber), mark (cornerMark), useSerif (serif) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
    bool latched = false;   // drawn pressed (an armed ACCENT key)
private:
    const PanelImages& img;
    juce::String text;
    bool isOrange; int corner; bool mark, useSerif;
};

class SlideSwitch : public juce::ToggleButton
{
public:
    void paintButton (juce::Graphics&, bool, bool) override;
    const juce::Image* nub = nullptr;      // the cream nub (photo)
};

// MODE: a three-position slide switch (WRITE / TRAINING / PLAY) on the "mode" parameter
class ModeSwitch : public juce::Component
{
public:
    ModeSwitch (juce::RangedAudioParameter& p, const juce::Image& nubImage);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { setFrom (e); }
    void mouseDrag (const juce::MouseEvent& e) override { setFrom (e); }
    int position() const { return pos; }   // 0 WRITE, 1 TRAINING, 2 PLAY
private:
    void setFrom (const juce::MouseEvent& e);
    const juce::Image& nub;
    int pos = 1;
    juce::ParameterAttachment attachment;
};

class LightButton : public juce::ToggleButton
{
public:
    void paintButton (juce::Graphics&, bool, bool down) override;
    const juce::Image* cap = nullptr;      // the small black button (photo)
};

class PageArrow : public juce::Button   // the sound page's instrument arrows
{
public:
    explicit PageArrow (bool right) : juce::Button (right ? "next" : "previous"), toRight (right) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
private:
    bool toRight;
};

class Led : public juce::Component
{
public:
    Led() { setInterceptsMouseClicks (false, false); }
    void setLit (bool on) { if (on != lit) { lit = on; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    bool lit = false;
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
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    Diode77Processor& proc;
    PanelImages img;

    KnobSlider tempoKnob { img }, volumeKnob { img };
    std::unique_ptr<SliderAtt> tempoAtt, volumeAtt;
    std::array<std::unique_ptr<FaderSlider>, kpr77::kNumFaders> faders;
    std::array<std::unique_ptr<SliderAtt>, kpr77::kNumFaders> faderAtts;
    std::vector<std::unique_ptr<KnobSlider>> soundKnobs;            // one per sound parameter
    std::vector<std::unique_ptr<SliderAtt>> soundAtts;
    std::vector<std::unique_ptr<KnobSlider>> lockKnobs;             // LOCK mode: the same knobs, editing the step's locks
    bool lockShown = false, updatingLocks = false;
    std::unique_ptr<ModeSwitch> modeSwitch;
    SlideSwitch editSwitch;
    bool isPlay() const { return modeSwitch->position() == 2; }
    bool isWrite() const { return modeSwitch->position() == 0; }
    std::unique_ptr<ButtonAtt> editAtt, lightAtt, metroAtt;
    LightButton lightButton, lockButton, metroButton;
    LightButton ownOutButton;
    PageArrow pagePrev { false }, pageNext { true };                                       // the sound page's OWN OUT (the drum's separate output)
    std::unique_ptr<ButtonAtt> ownOutAtt;
    int ownOutPage = -1;
    Led ledTempo, ledRecord;
    Lcd lcd;
    std::vector<std::unique_ptr<PanelKey>> keys;                    // 16 instrument keys, then the 13 on the right
    AboutOverlay about;

    // the sound page slides down over the faders (anim 0 = faders, 1 = sound page); a new instrument fades its knobs in
    float anim = 0, animTarget = 0, pageFade = 1;
    int shownPage = -1;
    double lastFrame = 0;
    std::unique_ptr<juce::VBlankAttachment> vblank;
    void animate();
    void applyAnim();
    int soundPage = 0;            // EDIT SOUND: which instrument's knobs (0..8, 8 = accent / metal)
    int lastVoice = -1, lastMidi = 0, midiFlash = 0, touchedKnob = -1, touchTimer = 0;
    std::array<int, kpr77::kNumVoices> lastHits {};
    int blink = 0;

    float scale() const { return (float) getWidth() / 2544.0f; }
    juce::Rectangle<int> at (float cx, float cy, float w, float h) const;
    void showPage();
    void keyPressed (int index);
    void timerCallback() override;
    static std::vector<int> knobsOf (int page);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Diode77Editor)
};
