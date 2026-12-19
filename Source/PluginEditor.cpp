// Diode 77 - Transistor Labs. See PluginEditor.h.
#include "PluginEditor.h"

namespace
{
const juce::Colour kPanel (0xff1d1d1f), kPanelHi (0xff2b2b2e), kCream (0xffe9dfc6), kGold (0xffe7c07a),
                   kOrange (0xffe8662a), kText (0xffe4e0d6), kDim (0xff8d8a83), kLcd (0xff9aa58a);

const char* const kTabNames[] = { "BD", "SD", "LOW TOM", "HIGH TOM", "CLAP", "CLOSED HH", "OPEN HH", "CYMBAL", "ACCENT / METAL" };
const char* const kPadNames[] = { "BD", "SD", "LOW TOM", "HIGH TOM", "CLAP", "CLOSED HH", "OPEN HH", "CYMBAL", "METRONOME" };
// short knob captions (the parameter names carry the instrument)
const char* const kKnobCaption[kpr77::kNumKnobs] = {
    "TUNE", "DECAY", "ATTACK",
    "TUNE", "DECAY", "SNAPPY", "SNAPPY DECAY",
    "TUNE", "DECAY", "BEND",
    "TUNE", "DECAY", "BEND",
    "TONE", "DECAY", "REVERB", "REVERB DECAY",
    "DECAY", "TONE",
    "DECAY", "TONE",
    "HIT DECAY", "RING DECAY", "TONE",
    "ACCENT AMOUNT", "METAL TUNE" };
} // namespace

// ---------------------------------------------------------------- look
Diode77Look::Diode77Look()
{
    setColour (juce::Slider::textBoxTextColourId, kText);
    setColour (juce::ToggleButton::textColourId, kText);
    setColour (juce::ToggleButton::tickColourId, kGold);
    setColour (juce::HyperlinkButton::textColourId, kGold);
}

void Diode77Look::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                    juce::Slider::SliderStyle, juce::Slider&)
{
    const float cx = x + w * 0.5f;
    // scale ticks
    g.setColour (kDim.withAlpha (0.6f));
    for (int i = 0; i <= 10; ++i)
    {
        const float ty = (float) y + 10 + (h - 20) * i / 10.0f;
        g.drawLine (cx - 22, ty, cx - 12, ty, 1.0f);
        g.drawLine (cx + 12, ty, cx + 22, ty, 1.0f);
    }
    // slot
    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (cx - 4, (float) y + 6, 8, (float) h - 12, 3);
    // cap
    const juce::Rectangle<float> cap (cx - 15, pos - 13, 30, 26);
    g.setGradientFill (juce::ColourGradient (kGold.brighter (0.25f), cap.getX(), cap.getY(), kGold.darker (0.35f), cap.getX(), cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 3);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawRoundedRectangle (cap, 3, 1);
    g.drawLine (cap.getX() + 4, cap.getCentreY(), cap.getRight() - 4, cap.getCentreY(), 1.5f);
}

void Diode77Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end,
                                    juce::Slider&)
{
    const auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6);
    const float rad = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f;
    const auto c = r.getCentre();
    // ring of dots
    g.setColour (kDim);
    for (int i = 0; i <= 10; ++i)
    {
        const float a = start + (end - start) * i / 10.0f;
        g.fillEllipse (c.x + (rad + 2) * std::sin (a) - 1.2f, c.y - (rad + 2) * std::cos (a) - 1.2f, 2.4f, 2.4f);
    }
    // the calibrated position (knob at 0.5)
    const float mid = start + (end - start) * 0.5f;
    g.setColour (kOrange);
    g.fillEllipse (c.x + (rad + 2) * std::sin (mid) - 2.0f, c.y - (rad + 2) * std::cos (mid) - 2.0f, 4.0f, 4.0f);
    const float kr = rad - 4;
    g.setGradientFill (juce::ColourGradient (kGold.brighter (0.3f), c.x - kr, c.y - kr, kGold.darker (0.5f), c.x + kr, c.y + kr, true));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 1.0f);
    const float a = start + (end - start) * pos;
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawLine (c.x + kr * 0.15f * std::sin (a), c.y - kr * 0.15f * std::cos (a), c.x + kr * 0.9f * std::sin (a), c.y - kr * 0.9f * std::cos (a), 2.2f);
}

void Diode77Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (2);
    const bool on = b.getToggleState();
    juce::Colour top = b.getProperties()["orange"] ? kOrange : kCream;
    if (on) top = kGold;
    if (down) top = top.darker (0.25f);
    else if (over) top = top.brighter (0.08f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (r.translated (0, 2), 4);
    g.setGradientFill (juce::ColourGradient (top.brighter (0.15f), r.getX(), r.getY(), top.darker (0.15f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (down ? r.translated (0, 1) : r, 4);
    const float lamp = (float) b.getProperties()["lamp"];
    if (lamp > 0.01f)
    {
        g.setColour (juce::Colour (0xffff3b2f).withAlpha (lamp));
        g.fillEllipse (r.getRight() - 12, r.getY() + 5, 6, 6);
    }
}

void Diode77Look::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool down)
{
    g.setColour (b.getProperties()["orange"] ? juce::Colours::white : juce::Colour (0xff222222));
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4).translated (0, down ? 1 : 0), juce::Justification::centred, 2);
}

// ---------------------------------------------------------------- about
AboutOverlay::AboutOverlay()
{
    addAndMakeVisible (store);
    addAndMakeVisible (mail);
    store.setFont (juce::FontOptions (15.0f), false);
    mail.setFont (juce::FontOptions (15.0f), false);
}

void AboutOverlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.72f));
    auto card = getLocalBounds().withSizeKeepingCentre (460, 300).toFloat();
    g.setGradientFill (juce::ColourGradient (kPanelHi, card.getX(), card.getY(), kPanel, card.getX(), card.getBottom(), false));
    g.fillRoundedRectangle (card, 12);
    g.setColour (kGold);
    g.drawRoundedRectangle (card, 12, 1.5f);
    // hexagon "TR" mark
    juce::Path hex;
    const auto hc = juce::Point<float> (card.getCentreX(), card.getY() + 62);
    for (int i = 0; i < 6; ++i)
    {
        const float a = juce::MathConstants<float>::pi / 3 * i + juce::MathConstants<float>::pi / 6;
        const auto p = hc + juce::Point<float> (std::cos (a), std::sin (a)) * 30.0f;
        if (i == 0) hex.startNewSubPath (p); else hex.lineTo (p);
    }
    hex.closeSubPath();
    g.strokePath (hex, juce::PathStrokeType (2.5f));
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawText ("TR", juce::Rectangle<float> (hc.x - 30, hc.y - 14, 60, 28), juce::Justification::centred);
    g.setColour (kText);
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("DIODE 77", card.withY (card.getY() + 104).withHeight (32), juce::Justification::centred);
    g.setFont (juce::FontOptions (14.0f));
    g.setColour (kDim);
    g.drawText ("Programmable rhythm composer  -  engine preview", card.withY (card.getY() + 138).withHeight (20), juce::Justification::centred);
    g.setColour (kGold);
    g.drawText (juce::String ("Version ") + JucePlugin_VersionString + "   -   Transistor Labs", card.withY (card.getY() + 162).withHeight (20), juce::Justification::centred);
    g.setColour (kDim);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("Click anywhere to close", card.withY (card.getBottom() - 30).withHeight (20), juce::Justification::centred);
}

void AboutOverlay::resized()
{
    auto card = getLocalBounds().withSizeKeepingCentre (460, 300);
    store.setBounds (card.getX(), card.getY() + 196, card.getWidth(), 24);
    mail.setBounds (card.getX(), card.getY() + 222, card.getWidth(), 24);
}

// ---------------------------------------------------------------- editor
std::vector<int> Diode77Editor::knobsOf (int tab)
{
    using namespace kpr77;
    switch (tab)
    {
        case 0: return { BdTune, BdDecay, BdAttack };
        case 1: return { SdTune, SdDecay, SdSnappy, SdSnappyDecay };
        case 2: return { LtTune, LtDecay, LtBend };
        case 3: return { HtTune, HtDecay, HtBend };
        case 4: return { CpTone, CpDecay, CpReverb, CpReverbDecay };
        case 5: return { ChDecay, ChTone };
        case 6: return { OhDecay, OhTone };
        case 7: return { CyHitDecay, CyRingDecay, CyTone };
        default: return { AccentAmount, MetalTune };
    }
}

Diode77Editor::Diode77Editor (Diode77Processor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&look);
    auto makeSlider = [this] (const char* id, const juce::String& name, juce::Slider::SliderStyle style)
    {
        Labeled l;
        l.s = std::make_unique<juce::Slider> (style, juce::Slider::NoTextBox);
        l.s->setDoubleClickReturnValue (true, style == juce::Slider::LinearVertical ? 0.8 : 0.5);
        l.s->setPopupDisplayEnabled (true, true, this);
        l.a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.params, id, *l.s);
        l.name = name;
        addChildComponent (*l.s);
        return l;
    };
    for (int f = 0; f < kpr77::kNumFaders; ++f)
        faders.push_back (makeSlider (Diode77Processor::faderId (f), juce::String (Diode77Processor::faderName (f)).toUpperCase(), juce::Slider::LinearVertical));
    for (int k = 0; k < kpr77::kNumKnobs; ++k)
        knobs.push_back (makeSlider (Diode77Processor::knobId (k), kKnobCaption[k], juce::Slider::RotaryHorizontalVerticalDrag));
    volume = makeSlider ("volume", "VOLUME", juce::Slider::RotaryHorizontalVerticalDrag);
    volume.s->setVisible (true);
    bothAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.params, "clapAndCymbal", both);
    addAndMakeVisible (both);

    soundButton.setClickingTogglesState (true);
    soundButton.onClick = [this] { showPage(); };
    addAndMakeVisible (soundButton);
    for (int t = 0; t < 9; ++t)
    {
        auto b = std::make_unique<juce::TextButton> (kTabNames[t]);
        b->setRadioGroupId (77);
        b->setClickingTogglesState (true);
        b->onClick = [this, t] { soundVoice = t; showPage(); };
        addChildComponent (*b);
        voiceTabs.push_back (std::move (b));
    }
    voiceTabs[0]->setToggleState (true, juce::dontSendNotification);

    for (int v = 0; v < kpr77::kNumVoices; ++v)
    {
        auto b = std::make_unique<juce::TextButton> (kPadNames[v]);
        b->onClick = [this, v] { proc.padHit ((kpr77::Voice) v, accentPad.getToggleState()); };
        addAndMakeVisible (*b);
        pads.push_back (std::move (b));
    }
    accentPad.setClickingTogglesState (true);
    accentPad.getProperties().set ("orange", true);
    addAndMakeVisible (accentPad);
    lastHits.assign (kpr77::kNumVoices, 0);
    lamps.assign (kpr77::kNumVoices, 0.0f);

    addChildComponent (about);
    setSize (1040, 600);
    showPage();
    startTimerHz (30);
}

Diode77Editor::~Diode77Editor() { setLookAndFeel (nullptr); }

void Diode77Editor::showPage()
{
    const bool sound = soundButton.getToggleState();
    for (auto& f : faders) f.s->setVisible (! sound);
    for (auto& t : voiceTabs) t->setVisible (sound);
    const auto mine = knobsOf (soundVoice);
    for (int k = 0; k < kpr77::kNumKnobs; ++k)
        knobs[(size_t) k].s->setVisible (sound && std::find (mine.begin(), mine.end(), k) != mine.end());
    resized();
    repaint();
}

void Diode77Editor::timerCallback()
{
    for (int v = 0; v < kpr77::kNumVoices; ++v)
    {
        const int c = proc.hitCount[(size_t) v].load();
        if (c != lastHits[(size_t) v]) { lastHits[(size_t) v] = c; lamps[(size_t) v] = 1.0f; }
        else lamps[(size_t) v] *= 0.8f;
        pads[(size_t) v]->getProperties().set ("lamp", lamps[(size_t) v]);
        pads[(size_t) v]->repaint();
    }
}

void Diode77Editor::mouseDown (const juce::MouseEvent& e)
{
    if (logoArea.contains (e.getPosition()))
    {
        about.setBounds (getLocalBounds());
        about.setVisible (true);
        about.toFront (false);
    }
}

void Diode77Editor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (kPanelHi, 0, 0, kPanel, 0, (float) getHeight(), false));
    g.fillAll();
    // header
    g.setColour (kText);
    g.setFont (juce::FontOptions (34.0f, juce::Font::bold));
    g.drawText ("DIODE 77", 28, 18, 220, 40, juce::Justification::centredLeft);
    g.setColour (kOrange);
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText ("PROGRAMMABLE RHYTHM  -  ENGINE PREVIEW", 236, 30, 420, 20, juce::Justification::centredLeft);
    // version window (an LCD-coloured plate)
    const juce::Rectangle<float> lcd (660, 20, 150, 36);
    g.setColour (kLcd);
    g.fillRoundedRectangle (lcd, 4);
    g.setColour (juce::Colour (0xff2c3324));
    g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 18.0f, juce::Font::bold));
    g.drawText (juce::String ("v") + JucePlugin_VersionString, lcd, juce::Justification::centred);
    // logo (opens the About window)
    g.setColour (kGold);
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText ("TRANSISTOR LABS", logoArea, juce::Justification::centredRight);

    // fader / sound area plate
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (faderArea.toFloat(), 8);
    g.setColour (kText);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    if (! soundButton.getToggleState())
    {
        for (auto& f : faders)
            g.drawText (f.name, f.s->getBounds().withY (f.s->getBottom() + 2).withHeight (16).expanded (14, 0), juce::Justification::centred);
        g.setColour (kDim);
        g.drawText ("MAX", faderArea.getX() + 8, faderArea.getY() + 10, 40, 14, juce::Justification::centredLeft);
        g.drawText ("MIN", faderArea.getX() + 8, faders[0].s->getBottom() - 16, 40, 14, juce::Justification::centredLeft);
    }
    else
    {
        g.setColour (kGold);
        g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
        g.drawText (juce::String ("SOUND  -  ") + kTabNames[soundVoice], faderArea.getX() + 20, faderArea.getY() + 64, 400, 22, juce::Justification::centredLeft);
        g.setColour (kText);
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        for (int k : knobsOf (soundVoice))
            g.drawText (knobs[(size_t) k].name, knobs[(size_t) k].s->getBounds().withY (knobs[(size_t) k].s->getBottom()).withHeight (16).expanded (20, 0), juce::Justification::centred);
        g.setColour (kDim);
        g.setFont (juce::FontOptions (11.0f));
        g.drawText ("Orange dot = the calibrated KPR-77 setting. Double-click a knob to return to it.", faderArea.getX() + 20, faderArea.getBottom() - 26, 600, 16, juce::Justification::centredLeft);
    }
    g.setColour (kText);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("VOLUME", volume.s->getBounds().withY (volume.s->getBottom()).withHeight (16), juce::Justification::centred);

    // pad strip
    g.setColour (kCream.withAlpha (0.9f));
    g.fillRoundedRectangle (padArea.toFloat(), 8);
    g.setColour (juce::Colour (0xff2a3446));
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("TEST PADS  (or play MIDI notes: GM drum map)", padArea.getX() + 14, padArea.getY() + 6, 500, 16, juce::Justification::centredLeft);
}

void Diode77Editor::resized()
{
    logoArea = { getWidth() - 220, 22, 196, 30 };
    faderArea = { 20, 76, getWidth() - 220, 330 };
    padArea = { 20, 424, getWidth() - 40, 156 };

    // faders
    const int fw = faderArea.getWidth() / (int) faders.size();
    for (int i = 0; i < (int) faders.size(); ++i)
        faders[(size_t) i].s->setBounds (faderArea.getX() + i * fw + fw / 2 - 26, faderArea.getY() + 16, 52, faderArea.getHeight() - 48);
    // sound page
    soundButton.setBounds (faderArea.getRight() + 30, faderArea.getY(), 140, 44);
    soundButton.getProperties().set ("orange", soundButton.getToggleState());
    const int tw = (faderArea.getWidth() - 20) / 9;
    for (int t = 0; t < 9; ++t)
        voiceTabs[(size_t) t]->setBounds (faderArea.getX() + 10 + t * tw, faderArea.getY() + 12, tw - 4, 44);
    const auto mine = knobsOf (soundVoice);
    for (size_t i = 0; i < mine.size(); ++i)
        knobs[(size_t) mine[i]].s->setBounds (faderArea.getX() + 40 + (int) i * 170, faderArea.getY() + 110, 120, 120);
    volume.s->setBounds (faderArea.getRight() + 40, faderArea.getY() + 70, 120, 120);
    both.setBounds (faderArea.getRight() + 26, faderArea.getY() + 230, 170, 26);

    // pads
    const int pw = (padArea.getWidth() - 28) / 10;
    for (int v = 0; v < (int) pads.size(); ++v)
        pads[(size_t) v]->setBounds (padArea.getX() + 14 + v * pw, padArea.getY() + 40, pw - 8, 96);
    accentPad.setBounds (padArea.getX() + 14 + 9 * pw, padArea.getY() + 40, pw - 8, 96);
    if (about.isVisible()) about.setBounds (getLocalBounds());
}
