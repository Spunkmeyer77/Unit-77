// Diode 77 - Transistor Labs. The LCD: a segment display like the KPR-77's - one row of 32 step bars between
// the printed 1..29 / 1..31 scales, plus a two-line 14-segment readout and small annunciators on the right.
// Unlit segments show faintly, lit ones cast a slight shadow on the reflector, and LIGHT switches on the
// amber backlight with its two bulb hot spots. Everything is drawn in code, so it stays sharp at any size.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

struct LcdState
{
    int length = 16;                       // steps in the pattern (bars shown short)
    uint32_t hits = 0;                     // steps with a hit (bars shown tall)
    bool valueMode = false;                // parameter locks: bar heights show values instead
    std::array<float, 32> values {};       // 0..1, < 0 = no lock (short bar)
    int cursor = -1;                       // blinking cursor under a step, -1 = none
    int playStep = -1;                     // the playing step (shown blinking)
    juce::String line1, line2;             // readout, up to 6 characters each
    enum Ann { Write = 1, Lock = 2, Chain = 4, Cmbn = 8, Accent = 16 };
    int annunciators = 0;
    bool light = false;
    bool blinkOn = true;                   // blink phase (the editor's timer)
    bool operator== (const LcdState& o) const
    {
        return length == o.length && hits == o.hits && valueMode == o.valueMode && values == o.values && cursor == o.cursor
            && playStep == o.playStep && line1 == o.line1 && line2 == o.line2 && annunciators == o.annunciators
            && light == o.light && blinkOn == o.blinkOn;
    }
    bool operator!= (const LcdState& o) const { return ! (*this == o); }
};

class Lcd : public juce::Component
{
public:
    Lcd();
    void setState (const LcdState& s) { if (s != state) { state = s; repaint(); } }
    const LcdState& getState() const { return state; }
    void paint (juce::Graphics&) override;

    // a 14-segment character as a path in a cell of width w and height h at (x, y)
    static void addChar (juce::Path& lit, juce::Path& unlit, juce::juce_wchar c, float x, float y, float w, float h);

private:
    LcdState state;
    juce::Font scaleFont, annFont;
};
