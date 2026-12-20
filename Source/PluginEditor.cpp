// Diode 77 - Transistor Labs. See PluginEditor.h.
#include "PluginEditor.h"
#include "Layout.h"
#include "BinaryData.h"
#include "KnobUnits.h"
#include <cmath>

namespace
{
using namespace layout;
const juce::Colour kInk (0xff2a2a2a), kCream (0xffe8e0cc), kGold (0xffe7c07a), kOrange (0xffe8662a);

// the instrument keys (KPR-77 order): what each plays
//                            1      2      3       4       5       6       7       8
constexpr int kRow1Voice[8] { -1,    -1,    kpr77::CY, kpr77::CP, kpr77::OH, kpr77::OH, kpr77::HT, kpr77::HT };
constexpr int kRow2Voice[8] { kpr77::BD, kpr77::BD, kpr77::SD, kpr77::SD, kpr77::CH, kpr77::CH, kpr77::LT, kpr77::LT };
// EDIT SOUND page for each voice (BD SD LT HT CP CH OH CY MT)
constexpr int kVoicePage[kpr77::kNumVoices] { 0, 1, 2, 3, 4, 5, 6, 7, 8 };
// the separate output of each sound page (-1 = none: ACCENT / METAL)
constexpr int kPageOut[9] { 0, 1, 2, 3, 4, 5, 5, 6, -1 };
const char* const kPageName[9] { "BD", "SD", "LO TOM", "HI TOM", "CLAP", "CL HH", "OP HH", "CYMBAL", "ACC MT" };
const char* const kKnobShort[kpr77::kNumKnobs] {
    "TUNE", "DECAY", "ATTACK", "TUNE", "DECAY", "SNAPPY", "SN DCY", "TUNE", "DECAY", "BEND", "TUNE", "DECAY", "BEND",
    "TONE", "DECAY", "REVERB", "RV DCY", "DECAY", "TONE", "DECAY", "TONE", "HIT DC", "RING D", "TONE", "ACCENT", "METAL" };
const char* const kKnobCaption[kpr77::kNumKnobs] {
    "TUNE", "DECAY", "ATTACK", "TUNE", "DECAY", "SNAPPY", "SNAPPY DECAY", "TUNE", "DECAY", "BEND", "TUNE", "DECAY", "BEND",
    "TONE", "DECAY", "REVERB", "REVERB DECAY", "DECAY", "TONE", "DECAY", "TONE", "HIT DECAY", "RING DECAY", "TONE",
    "ACCENT AMOUNT", "METAL TUNE" };

// what a sound knob is set to, in real units where they mean something (measured through the engine: KnobUnits.h)
juce::String knobText (int k, float v)
{
    using namespace kpr77;
    auto ms = [] (double t) { return t < 1000.0 ? juce::String (juce::roundToInt (t)) + " MS" : juce::String (t / 1000.0, t < 9950.0 ? 2 : 1) + " S"; };
    for (const auto& u : kKnobUnits)
        if (u.knob == k)
        {
            const float x = juce::jlimit (0.0f, 1.0f, v) * (kKnobUnitPoints - 1);
            const int i = juce::jmin ((int) x, kKnobUnitPoints - 2);
            float lo = u.v[i], hi = u.v[i + 1];
            if (u.kind == 2) { lo = juce::jmax (lo, u.v[0]); for (int j = 1; j <= i; ++j) lo = juce::jmax (lo, u.v[j]); hi = juce::jmax (hi, lo); }
            const double val = lo + (hi - lo) * (x - (float) i);
            return u.kind == 1 ? juce::String (juce::roundToInt (val)) + " HZ" : ms (val);
        }
    const double span3 = std::pow (3.0, 2.0 * v - 1.0);
    switch (k)
    {
        case CyHitDecay:    return ms (4.605 * 76.9 * span3);    // -40 dB of the hit part
        case CyRingDecay:   return ms (4.605 * 675.0 * span3);   // -40 dB of the ring
        case CpReverbDecay: return ms (4.605 * 216.0 * span3);
        case SdSnappy:      { const int db = juce::roundToInt (20.0 * std::log10 (std::pow (4.0, 2.0 * v - 1.0))); return (db > 0 ? "+" : "") + juce::String (db) + " DB"; }
        case CpReverb:      { if (v < 0.005f) return "OFF"; const int db = juce::roundToInt (20.0 * std::log10 (2.0 * v)); return (db > 0 ? "+" : "") + juce::String (db) + " DB"; }
        case AccentAmount:  return "+" + juce::String (20.0 * std::log10 (1.0 + 0.6 * std::pow (2.0, 2.0 * v - 1.0)), 1) + "DB";
        case MetalTune:     { const double st = 12.0 * std::log2 (std::pow (1.5, 2.0 * v - 1.0)); return (st >= 0.05 ? "+" : "") + juce::String (st, 1) + "ST"; }
        default:            return juce::String (v * 10.0f, 1);   // a 0-10 scale
    }
}

juce::Image load (const char* data, int size) { return juce::ImageCache::getFromMemory (data, size); }
} // namespace

PanelImages::PanelImages()
{
    panel = load (BinaryData::panel_jpg, BinaryData::panel_jpgSize);
    knob = load (BinaryData::knob_png, BinaryData::knob_pngSize);
    fader = load (BinaryData::fader_png, BinaryData::fader_pngSize);
    keyUp = load (BinaryData::key_up_png, BinaryData::key_up_pngSize);
    keyDown = load (BinaryData::key_down_png, BinaryData::key_down_pngSize);
    startUp = load (BinaryData::start_up_png, BinaryData::start_up_pngSize);
    startDown = load (BinaryData::start_down_png, BinaryData::start_down_pngSize);
    switchNub = load (BinaryData::switch_nub_png, BinaryData::switch_nub_pngSize);
    buttonBlack = load (BinaryData::button_black_png, BinaryData::button_black_pngSize);
    inter = juce::Typeface::createSystemTypefaceFor (BinaryData::InterBold_otf, BinaryData::InterBold_otfSize);
    serif = juce::Typeface::createSystemTypefaceFor (BinaryData::DejaVuSerifBoldItalic_ttf, BinaryData::DejaVuSerifBoldItalic_ttfSize);
    symbols = juce::Typeface::createSystemTypefaceFor (BinaryData::DejaVuSansBold_ttf, BinaryData::DejaVuSansBold_ttfSize);
}

// ---------------------------------------------------------------- parts
void KnobSlider::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float d = juce::jmin (b.getWidth(), b.getHeight());
    const auto c = b.getCentre();
    const bool lockStyle = fixedValue >= 0.0f;
    const float angle = juce::jmap (lockStyle ? fixedValue : (float) valueToProportionOfLength (getValue()), -2.35f, 2.35f);
    // contact shadow
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillEllipse (c.x - d * 0.48f + d * 0.015f, c.y - d * 0.48f + d * 0.03f, d * 0.96f, d * 0.96f);
    const float s = d / (float) img.knob.getWidth();
    g.setOpacity (1.0f);
    g.drawImageTransformed (img.knob, juce::AffineTransform::translation (-img.knob.getWidth() * 0.5f, -img.knob.getHeight() * 0.5f)
                                          .rotated (angle).scaled (s).translated (c.x, c.y), false);
    const bool lockMarker = lockStyle ? (locked || isMouseButtonDown()) : lockArc >= 0.0f;
    if (lockMarker)   // the lock: an arc from the knob's setting to the locked value, and a pointer
    {
        const float lockAngle = juce::jmap (lockStyle ? (float) valueToProportionOfLength (getValue()) : lockArc, -2.35f, 2.35f);
        const float r = d * 0.5f - juce::jmax (2.0f, d * 0.03f), w = juce::jmax (2.5f, d * 0.045f);
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, r, r, 0.0f, juce::jmin (angle, lockAngle), juce::jmax (angle, lockAngle) + 0.001f, true);
        g.setColour (kOrange.withAlpha (0.85f));
        g.strokePath (arc, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const juce::Point<float> tip (c.x + std::sin (lockAngle) * r, c.y - std::cos (lockAngle) * r);
        g.setColour (kOrange);
        g.fillEllipse (juce::Rectangle<float> (w * 2.4f, w * 2.4f).withCentre (tip));
        g.setColour (juce::Colour (0xff2a1608));
        g.fillEllipse (juce::Rectangle<float> (w * 0.9f, w * 0.9f).withCentre (tip));
    }
}

void FaderSlider::paint (juce::Graphics& g)
{
    const float p = (float) valueToProportionOfLength (getValue());
    const float w = (float) getWidth() * 0.86f, h = w * img.fader.getHeight() / (float) img.fader.getWidth() * 1.24f;   // taller, like the real caps
    const float cy = juce::jmap (p, travelBottom, travelTop);
    const juce::Rectangle<float> r (getWidth() * 0.5f - w * 0.5f, cy - h * 0.5f, w, h);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (w * 0.05f, w * 0.12f).reduced (w * 0.04f), w * 0.08f);
    g.setOpacity (1.0f);
    g.drawImage (img.fader, r);
}

void PanelKey::paintButton (juce::Graphics& g, bool, bool down)
{
    const bool pressed = down || latched;
    const auto& im = isOrange ? (pressed ? img.startDown : img.startUp) : (pressed ? img.keyDown : img.keyUp);
    auto b = getLocalBounds().toFloat();
    const juce::Rectangle<float> r = b;   // the photo, bezel included, fills the key's place
    const float w = r.getWidth();
    g.setOpacity (1.0f);
    g.drawImage (im, r);
    if (pressed && ! isOrange && &im == &img.keyUp) { g.setColour (juce::Colours::black.withAlpha (0.08f)); g.fillRect (r.reduced (w * 0.1f)); }
    // corner triangle (bar-select number on keys 1-10, plain on D.C.)
    if (corner > 0 || mark)
    {
        const float t = w * 0.24f, x0 = r.getX() + w * 0.06f, y0 = r.getY() + w * 0.05f;
        juce::Path tri; tri.addTriangle (x0, y0, x0 + t, y0, x0, y0 + t);
        g.setColour (juce::Colour (0xff191919)); g.fillPath (tri);
        if (corner > 0)
        {
            g.setColour (juce::Colour (0xffebe6d7));
            g.setFont (juce::FontOptions (img.inter).withHeight (w * 0.11f));
            g.drawText (juce::String (corner % 10), juce::Rectangle<float> (x0 + w * 0.02f, y0, t * 0.5f, t * 0.5f), juce::Justification::centred);
        }
    }
    if (text.isNotEmpty())
    {
        const bool big = text.length() <= 2;
        g.setColour (isOrange ? juce::Colours::white : kInk);
        if (useSerif) g.setFont (juce::FontOptions (img.serif).withHeight (w * 0.25f));
        else g.setFont (juce::FontOptions (img.inter).withHeight (w * (big ? 0.40f : 0.17f)));
        g.drawFittedText (text, r.reduced (w * 0.06f).toNearestInt(), juce::Justification::centred, 2, 1.0f);
    }
}

void SlideSwitch::paintButton (juce::Graphics& g, bool, bool)
{
    const auto b = getLocalBounds().toFloat();
    // the nub sits at the left or right end of the slot (the component is the slot)
    const float nw = b.getWidth() * (layout::kSwitchNubW / layout::kSwitchW);
    const float nh = (nub != nullptr && nub->isValid()) ? nw * nub->getHeight() / (float) nub->getWidth() : b.getHeight() * 0.7f;
    const float cx = getToggleState() ? b.getRight() - nw * 0.5f - b.getHeight() * 0.08f : b.getX() + nw * 0.5f + b.getHeight() * 0.08f;
    const juce::Rectangle<float> r (cx - nw * 0.5f, b.getCentreY() - nh * 0.5f, nw, nh);
    g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (r.translated (nw * 0.04f, nh * 0.08f), nh * 0.15f);
    if (nub != nullptr && nub->isValid()) { g.setOpacity (1.0f); g.drawImage (*nub, r); }
}

ModeSwitch::ModeSwitch (juce::RangedAudioParameter& p, const juce::Image& nubImage)
    : nub (nubImage), attachment (p, [this] (float v) { pos = juce::jlimit (0, 2, juce::roundToInt (v)); repaint(); })
{
    attachment.sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void ModeSwitch::setFrom (const juce::MouseEvent& e)
{
    const int p = juce::jlimit (0, 2, (int) (e.position.x / (float) getWidth() * 3.0f));
    if (p != pos) attachment.setValueAsCompleteGesture ((float) p);
}

void ModeSwitch::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float nw = b.getHeight() * (layout::kSwitchNubW / layout::kSwitchH);
    const float nh = nub.isValid() ? nw * nub.getHeight() / (float) nub.getWidth() : b.getHeight() * 0.7f;
    const float inset = b.getHeight() * 0.08f;
    const float x0 = b.getX() + inset + nw * 0.5f, x1 = b.getRight() - inset - nw * 0.5f;
    const float cx = x0 + (x1 - x0) * 0.5f * (float) pos;
    const juce::Rectangle<float> r (cx - nw * 0.5f, b.getCentreY() - nh * 0.5f, nw, nh);
    g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (r.translated (nw * 0.04f, nh * 0.08f), nh * 0.15f);
    if (nub.isValid()) { g.setOpacity (1.0f); g.drawImage (nub, r); }
}

void LightButton::paintButton (juce::Graphics& g, bool, bool down)
{
    const auto b = getLocalBounds().toFloat().reduced (1);
    const bool on = down || getToggleState();
    if (cap != nullptr && cap->isValid())
    {
        g.setOpacity (1.0f);
        g.drawImage (*cap, on ? b.reduced (b.getWidth() * 0.02f).translated (0, 1.0f) : b);
        if (on) { g.setColour (juce::Colours::black.withAlpha (0.18f)); g.fillRoundedRectangle (b.reduced (b.getWidth() * 0.12f, b.getHeight() * 0.2f), 3); }
    }
    if (getToggleState())   // a small lamp in the cap shows it is on
    {
        const auto lamp = juce::Rectangle<float> (b.getWidth() * 0.5f, b.getHeight() * 0.22f).withCentre (b.getCentre().translated (0, 1.5f));
        g.setColour (juce::Colour (0x55ff3a20)); g.fillRoundedRectangle (lamp.expanded (3, 2), 3);
        g.setColour (juce::Colour (0xffff4a2d)); g.fillRoundedRectangle (lamp, 2);
    }
}

void PageArrow::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto b = getLocalBounds().toFloat().reduced (getHeight() * 0.18f);
    juce::Path t;
    if (toRight) t.addTriangle (b.getX(), b.getY(), b.getRight(), b.getCentreY(), b.getX(), b.getBottom());
    else         t.addTriangle (b.getRight(), b.getY(), b.getX(), b.getCentreY(), b.getRight(), b.getBottom());
    g.setColour (kGold.withAlpha (down ? 1.0f : (over ? 0.95f : 0.75f)));
    g.fillPath (t);
}

void Led::paint (juce::Graphics& g)
{
    // a small rectangular red LED in its dark window, like the KPR-77's (component: 100 x 50 design units)
    const auto b = getLocalBounds().toFloat();
    const float k = b.getWidth() / 100.0f, cx = b.getCentreX(), cy = b.getCentreY();
    const juce::Rectangle<float> led (cx - 22 * k, cy - 8 * k, 44 * k, 16 * k);
    if (lit)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0x70ff2040), cx, cy, juce::Colour (0x00ff2040), cx + 48 * k, cy, true));
        g.fillRect (b);
    }
    g.setColour (juce::Colour (0xff161618));
    g.fillRect (led.expanded (4 * k, 3 * k));
    g.setGradientFill (juce::ColourGradient (lit ? juce::Colour (0xffff5a78) : juce::Colour (0xff6e1018), cx, led.getY(),
                                             lit ? juce::Colour (0xffe0183c) : juce::Colour (0xff4a0a10), cx, led.getBottom(), false));
    g.fillRect (led);
    g.setColour (lit ? juce::Colour (0x66ffffff) : juce::Colour (0x22ffffff));   // the lens's top edge
    g.fillRect (led.withHeight (2.0f * k).reduced (2 * k, 0));
}

// ---------------------------------------------------------------- about
AboutOverlay::AboutOverlay()
{
    addAndMakeVisible (store); addAndMakeVisible (mail);
    store.setFont (juce::FontOptions (15.0f), false); mail.setFont (juce::FontOptions (15.0f), false);
    store.setColour (juce::HyperlinkButton::textColourId, kGold); mail.setColour (juce::HyperlinkButton::textColourId, kGold);
}

void AboutOverlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.72f));
    auto card = getLocalBounds().withSizeKeepingCentre (460, 300).toFloat();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2b2b2e), card.getX(), card.getY(), juce::Colour (0xff1d1d1f), card.getX(), card.getBottom(), false));
    g.fillRoundedRectangle (card, 12);
    g.setColour (kOrange); g.drawRoundedRectangle (card, 12, 1.5f);
    juce::Path hex; const auto hc = juce::Point<float> (card.getCentreX(), card.getY() + 62);
    for (int i = 0; i < 6; ++i)
    {
        const float a = juce::MathConstants<float>::pi / 3 * i + juce::MathConstants<float>::pi / 6;
        const auto pt = hc + juce::Point<float> (std::cos (a), std::sin (a)) * 30.0f;
        if (i == 0) hex.startNewSubPath (pt); else hex.lineTo (pt);
    }
    hex.closeSubPath(); g.strokePath (hex, juce::PathStrokeType (2.5f));
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold)); g.drawText ("TR", juce::Rectangle<float> (hc.x - 30, hc.y - 14, 60, 28), juce::Justification::centred);
    g.setColour (juce::Colour (0xffe4e0d6)); g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("DIODE 77", card.withY (card.getY() + 104).withHeight (32), juce::Justification::centred);
    g.setFont (juce::FontOptions (14.0f)); g.setColour (juce::Colour (0xff8d8a83));
    g.drawText ("Programmable rhythm composer", card.withY (card.getY() + 138).withHeight (20), juce::Justification::centred);
    g.setColour (kGold);
    g.drawText (juce::String ("Version ") + JucePlugin_VersionString + "   -   Transistor Labs", card.withY (card.getY() + 162).withHeight (20), juce::Justification::centred);
    g.setColour (juce::Colour (0xff8d8a83)); g.setFont (juce::FontOptions (12.0f));
    g.drawText ("Click anywhere to close", card.withY (card.getBottom() - 30).withHeight (20), juce::Justification::centred);
}

void AboutOverlay::resized()
{
    auto card = getLocalBounds().withSizeKeepingCentre (460, 300);
    store.setBounds (card.getX(), card.getY() + 196, card.getWidth(), 24);
    mail.setBounds (card.getX(), card.getY() + 222, card.getWidth(), 24);
}

// ---------------------------------------------------------------- editor
std::vector<int> Diode77Editor::knobsOf (int page)
{
    using namespace kpr77;
    switch (page)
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
    auto& prm = proc.params;
    for (auto* k : { &tempoKnob, &volumeKnob }) { k->setDoubleClickReturnValue (true, k == &tempoKnob ? 120.0 : 0.8); addAndMakeVisible (*k); }
    tempoAtt = std::make_unique<SliderAtt> (prm, "tempo", tempoKnob);
    volumeAtt = std::make_unique<SliderAtt> (prm, "volume", volumeKnob);
    tempoKnob.setDoubleClickReturnValue (true, 120.0); volumeKnob.setDoubleClickReturnValue (true, 0.8);
    for (int f = 0; f < kpr77::kNumFaders; ++f)
    {
        faders[(size_t) f] = std::make_unique<FaderSlider> (img);
        faders[(size_t) f]->setDoubleClickReturnValue (true, 0.8);
        addAndMakeVisible (*faders[(size_t) f]);
        faderAtts[(size_t) f] = std::make_unique<SliderAtt> (prm, Diode77Processor::faderId (f), *faders[(size_t) f]);
    }
    for (int k = 0; k < kpr77::kNumKnobs; ++k)
    {
        auto s = std::make_unique<KnobSlider> (img);
        s->setDoubleClickReturnValue (true, Diode77Processor::knobDefault (k));
        s->onValueChange = [this, k] { touchedKnob = k; touchTimer = 45; };
        addChildComponent (*s);
        soundAtts.push_back (std::make_unique<SliderAtt> (prm, Diode77Processor::knobId (k), *s));
        soundKnobs.push_back (std::move (s));
    }
    for (int k = 0; k < kpr77::kNumKnobs; ++k)
    {
        auto s = std::make_unique<KnobSlider> (img);
        s->setRange (0.0, 1.0);
        s->onValueChange = [this, k]
        {
            if (updatingLocks) return;
            const int v = juce::roundToInt (lockKnobs[(size_t) k]->getValue() * 254.0);
            proc.pressKey (kpr77::KeySetLock + (k << 8) + v);
            touchedKnob = k; touchTimer = 45;
        };
        s->onDoubleClick = [this, k] { proc.pressKey (kpr77::KeySetLock + (k << 8) + kpr77::kNoLock); touchedKnob = k; touchTimer = 45; };
        addChildComponent (*s);
        lockKnobs.push_back (std::move (s));
    }
    touchedKnob = -1; touchTimer = 0;   // the attachments set the values above; nothing was touched yet

    modeSwitch = std::make_unique<ModeSwitch> (*prm.getParameter ("mode"), img.switchNub);
    addAndMakeVisible (*modeSwitch); addAndMakeVisible (editSwitch); addAndMakeVisible (lightButton);
    editSwitch.nub = &img.switchNub;
    lightButton.cap = lockButton.cap = metroButton.cap = ownOutButton.cap = &img.buttonBlack;
    editAtt = std::make_unique<ButtonAtt> (prm, "editSound", editSwitch);
    lightAtt = std::make_unique<ButtonAtt> (prm, "light", lightButton);
    addAndMakeVisible (lockButton); addAndMakeVisible (metroButton);
    addChildComponent (ownOutButton);
    addChildComponent (pagePrev); addChildComponent (pageNext);
    auto stepPage = [this] (int dir)
    {
        soundPage = (soundPage + dir + 9) % 9;
        proc.params.state.setProperty ("soundPage", soundPage, nullptr);
        showPage();
    };
    pagePrev.onClick = [stepPage] { stepPage (-1); };
    pageNext.onClick = [stepPage] { stepPage (1); };
    metroAtt = std::make_unique<ButtonAtt> (prm, "metronome", metroButton);
    lockButton.setClickingTogglesState (false);   // lit from the sequencer's LOCK mode
    lockButton.onClick = [this]
    {
        if (! isWrite())   // LOCK works in WRITE mode: go there
            if (auto* p = proc.params.getParameter ("mode")) p->setValueNotifyingHost (0.0f);
        proc.pressKey (kpr77::KeyLock);
    };
    editSwitch.onStateChange = [this]
    {
        const float t = editSwitch.getToggleState() ? 1.0f : 0.0f;
        if (t == animTarget) return;
        animTarget = t;
        lastFrame = juce::Time::getMillisecondCounterHiRes();
        if (! vblank) vblank = std::make_unique<juce::VBlankAttachment> (this, [this] { animate(); });
        showPage();
    };
    addAndMakeVisible (ledTempo); addAndMakeVisible (ledRecord); addAndMakeVisible (lcd);

    // keys: 1-16, FUNC SET, A, B, C, CHAIN I, CHAIN II, BASIC, CHAIN WRITE, STEP DOWN, STEP UP, D.C., D.S., START/STOP
    for (int i = 0; i < 16; ++i)
        keys.push_back (std::make_unique<PanelKey> (img, juce::String (i + 1), false, i < 10 ? i + 1 : 0, false, false));
    const char* right[] = { "", "A", "B", "C", "CHAIN\nI", "CHAIN\nII", "BASIC", "CHAIN\nWRITE", "STEP\nDOWN", "STEP\nUP", "D.C.", "D.S.", "START/\nSTOP" };
    for (int i = 0; i < 13; ++i)
        keys.push_back (std::make_unique<PanelKey> (img, right[i], i == 12, 0, i == 10, i == 10 || i == 11));
    for (int i = 0; i < (int) keys.size(); ++i)
    {
        keys[(size_t) i]->onClick = [this, i] { keyPressed (i); };
        keys[(size_t) i]->setTriggeredOnMouseDown (true);
        addAndMakeVisible (*keys[(size_t) i]);
    }

    soundPage = juce::jlimit (0, 8, (int) proc.params.state.getProperty ("soundPage", 0));
    anim = animTarget = editSwitch.getToggleState() ? 1.0f : 0.0f;   // opens as it was, no slide
    addChildComponent (about);
    setResizable (true, true);
    setResizeLimits (954, 381, 2544, 1017);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio (kPanelW / kPanelH);
    setSize (1272, 508);
    showPage();
    startTimerHz (30);
}

Diode77Editor::~Diode77Editor() = default;

juce::Rectangle<int> Diode77Editor::at (float cx, float cy, float w, float h) const
{
    const float k = scale();
    return juce::Rectangle<float> ((cx - w * 0.5f) * k, (cy - h * 0.5f) * k, w * k, h * k).toNearestInt();
}

void Diode77Editor::showPage()
{
    if (soundPage != shownPage)   // another instrument: its knobs fade in
    {
        if (shownPage >= 0 && anim > 0.0f)
        {
            pageFade = 0.0f;
            lastFrame = juce::Time::getMillisecondCounterHiRes();
            if (! vblank) vblank = std::make_unique<juce::VBlankAttachment> (this, [this] { animate(); });
        }
        shownPage = soundPage;
        if (lockShown) proc.pressKey (kpr77::KeyViewLock + knobsOf (soundPage).front());   // the LCD shows this page's first knob
    }
    resized();
    applyAnim();
    repaint();
}

void Diode77Editor::animate()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float dt = (float) juce::jlimit (0.0, 0.1, (now - lastFrame) / 1000.0);
    lastFrame = now;
    const float step = dt / 0.32f;   // the slide takes about a third of a second
    anim = animTarget > anim ? juce::jmin (animTarget, anim + step) : juce::jmax (animTarget, anim - step);
    pageFade = juce::jmin (1.0f, pageFade + dt / 0.18f);
    applyAnim();
    repaint (juce::Rectangle<float> (kFaderAreaX, kFaderAreaY, kFaderAreaW, kFaderAreaH).transformedBy (juce::AffineTransform::scale (scale())).getSmallestIntegerContainer().expanded (4));
    if (anim == animTarget && pageFade >= 1.0f) vblank.reset();
}

// where the plate and the knobs are in the slide, and who can be seen
void Diode77Editor::applyAnim()
{
    const float e = anim * anim * (3.0f - 2.0f * anim);   // eased
    const float drop = -(1.0f - e) * kFaderAreaH * scale();
    const float faderAlpha = juce::jlimit (0.0f, 1.0f, 1.0f - anim * 3.5f);   // the faders fade out as the plate starts to drop
    for (auto& f : faders) { f->setVisible (faderAlpha > 0.0f); f->setAlpha (faderAlpha); }
    const auto mine = knobsOf (soundPage);
    {   // OWN OUT follows the page (its attachment moves to the page's output)
        const int o = kPageOut[soundPage];
        if (o != ownOutPage)
        {
            ownOutAtt.reset();
            ownOutPage = o;
            if (o >= 0) ownOutAtt = std::make_unique<ButtonAtt> (proc.params, Diode77Processor::outId (o), ownOutButton);
        }
    }
    const float knobAlpha = juce::jlimit (0.0f, 1.0f, (e - 0.35f) / 0.65f) * (0.25f + 0.75f * pageFade);
    for (int k = 0; k < kpr77::kNumKnobs; ++k)
    {
        const bool onPage = anim > 0.0f && std::find (mine.begin(), mine.end(), k) != mine.end();
        for (auto* kn : { soundKnobs[(size_t) k].get(), lockKnobs[(size_t) k].get() })
        {
            const bool show = onPage && ((kn == lockKnobs[(size_t) k].get()) == lockShown);
            kn->setVisible (show);
            if (show) { kn->setAlpha (knobAlpha); kn->setTransform (juce::AffineTransform::translation (0.0f, drop)); }
        }
    }
    for (auto* a : { (juce::Component*) &pagePrev, (juce::Component*) &pageNext })
    {
        a->setVisible (anim > 0.0f);
        a->setAlpha (juce::jlimit (0.0f, 1.0f, (e - 0.35f) / 0.65f));
        a->setTransform (juce::AffineTransform::translation (0.0f, drop));
    }
    const bool outShown = anim > 0.0f && kPageOut[soundPage] >= 0;
    ownOutButton.setVisible (outShown);
    if (outShown) { ownOutButton.setAlpha (knobAlpha); ownOutButton.setTransform (juce::AffineTransform::translation (0.0f, drop)); }
}

void Diode77Editor::keyPressed (int i)
{
    // EDIT SOUND: keys 1-16 choose the instrument and only play its sound (no pattern change, no writing);
    // the ACCENT keys show the accent / metal page
    // (in WRITE mode they still write, as always; in PLAY mode they only play the sound, no pattern change)
    // In PLAY mode they choose patterns as always; the arrows on the sound page step through the instruments.
    if (i < 16 && editSwitch.getToggleState() && ! isPlay())
    {
        const int v = i < 8 ? kRow1Voice[i] : kRow2Voice[i - 8];
        soundPage = v < 0 ? 8 : kVoicePage[v];
        proc.params.state.setProperty ("soundPage", soundPage, nullptr);   // reopens on this page
        showPage();
    }
    proc.pressKey (i);   // the sequencer decides what the key does (plays, writes, selects...)
}

void Diode77Editor::timerCallback()
{
    kpr77::SeqDisplay d;
    proc.getDisplay (d);

    // LEDs: tempo (beat flash), record (WRITE mode or MIDI in)
    const double ph = proc.beatPhase.load();
    ledTempo.setLit (ph < 0.18);
    const int mc = proc.midiCount.load();
    if (mc != lastMidi) { lastMidi = mc; midiFlash = 4; }
    ledRecord.setLit (midiFlash-- > 0 || d.write);

    // keys held down by the sequencer's state
    auto latch = [this] (int k, bool on) { if (keys[(size_t) k]->latched != on) { keys[(size_t) k]->latched = on; keys[(size_t) k]->repaint(); } };
    latch (0, d.accentArmed); latch (1, d.accentArmed);
    latch (kpr77::KeyFunc, d.funcArmed);
    latch (kpr77::KeyChainWrite, d.eraseArmed);
    latch (kpr77::KeyStart, d.running);
    latch (kpr77::KeyBasic, d.basicArmed);
    latch (kpr77::KeyDC, d.barSelect);
    {   // the LOCK lamp: steady for LOCK STEP, blinking for LOCK LIVE
        const bool lamp = d.lockMode && (! d.lockLive || blink < 8);
        if (lockButton.getToggleState() != lamp) lockButton.setToggleState (lamp, juce::dontSendNotification);
    }

    // EDIT SOUND (not LOCK): each knob's ring shows the lock of the step playing now
    if (! lockShown && editSwitch.getToggleState())
        for (int k : knobsOf (soundPage))
        {
            auto& kn = *soundKnobs[(size_t) k];
            const uint8_t lv = d.playLocks[(size_t) k];
            const float a = lv == kpr77::kNoLock ? -1.0f : lv / 254.0f;
            if (kn.lockArc != a) { kn.lockArc = a; kn.repaint(); }
        }
    // LOCK mode: the knobs show and edit the locks of the cursor step (or the playing step)
    if (d.lockMode != lockShown)
    {
        lockShown = d.lockMode;
        if (lockShown && ! editSwitch.getToggleState())
            if (auto* p = proc.params.getParameter ("editSound")) p->setValueNotifyingHost (1.0f);
        showPage();
    }
    if (lockShown)
    {
        const juce::ScopedValueSetter<bool> svs (updatingLocks, true);
        for (int k : knobsOf (soundPage))
        {
            auto& kn = *lockKnobs[(size_t) k];
            // while the pattern runs, the ring follows the locks of the step playing now; stopped, the cursor step's
            const uint8_t lv = d.running ? d.playLocks[(size_t) k] : (d.lockStep >= 0 ? d.stepLocks[(size_t) k] : kpr77::kNoLock);
            const bool isLocked = lv != kpr77::kNoLock;
            const float normal = (float) soundKnobs[(size_t) k]->getValue();
            bool dirty = false;
            if (kn.fixedValue != normal) { kn.fixedValue = normal; dirty = true; }   // the knob itself stays at its normal setting
            if (! kn.isMouseButtonDown())
            {
                const double v = isLocked ? lv / 254.0 : normal;   // a drag starts from the lock, or from the normal setting
                if (std::abs (kn.getValue() - v) > 1e-6) { kn.setValue (v, juce::dontSendNotification); dirty = true; }
            }
            if (kn.locked != isLocked) { kn.locked = isLocked; dirty = true; }
            if (dirty) kn.repaint();
            // LOCK LIVE: holding a knob while the pattern runs keeps writing its value onto each step that passes
            if (d.lockLive && d.running && kn.isMouseButtonDown())
                proc.pressKey (kpr77::KeySetLock + (k << 8) + juce::roundToInt (kn.getValue() * 254.0));
        }
    }

    if (anim != animTarget || pageFade < 1.0f) animate();   // in case the display's refresh callback is not running

    blink = (blink + 1) % 16;
    LcdState s = lcd.getState();
    s.light = lightButton.getToggleState();
    s.blinkOn = blink < 10;
    s.length = d.length; s.hits = d.hits; s.cursor = d.cursor; s.playStep = d.playStep;
    s.valueMode = d.lockMode;
    for (int i = 0; i < 32; ++i) s.values[(size_t) i] = d.lane[(size_t) i];
    s.annunciators = (d.write ? LcdState::Write : 0) | (d.chain ? LcdState::Chain : 0) | (d.cmbn ? LcdState::Cmbn : 0) | (d.lockMode ? LcdState::Lock : 0) | (d.accentArmed ? LcdState::Accent : 0);
    if (touchTimer > 0 && touchedKnob >= 0)
    {
        --touchTimer;
        s.line1 = kKnobShort[touchedKnob];
        const auto& src = lockShown ? lockKnobs : soundKnobs;
        s.line2 = knobText (touchedKnob, (float) src[(size_t) touchedKnob]->getValue());
        if (lockShown && d.lockStep >= 0 && d.stepLocks[(size_t) touchedKnob] == kpr77::kNoLock) s.line2 = "NO LCK";
    }
    else if (lockShown && d.lockStep >= 0)   // LOCK mode: the step and its lock on the knob the bars show
    {
        s.line1 = "STEP" + juce::String (d.lockStep + 1);
        const uint8_t lv = d.stepLocks[(size_t) d.lockKnob];
        s.line2 = lv == kpr77::kNoLock ? juce::String ("NO LCK") : knobText (d.lockKnob, lv / 254.0f);
    }
    else if (editSwitch.getToggleState() && ! d.running) { s.line1 = "SOUND"; s.line2 = kPageName[soundPage]; }
    else { s.line1 = d.line1; s.line2 = d.line2; }
    lcd.setState (s);
}

void Diode77Editor::mouseDown (const juce::MouseEvent& e)
{
    const float k = scale();
    if (juce::Rectangle<float> (kLogoX * k, kLogoY * k, kLogoW * k, kLogoH * k).contains (e.position))
    {
        about.setBounds (getLocalBounds());
        about.setVisible (true);
        about.toFront (false);
    }
}

void Diode77Editor::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (img.panel, getLocalBounds().toFloat());

    if (anim > 0.0f)
    {
        // the fader area turns into the sound page: a dark plate with the instrument's knobs, sliding down
        const float k = scale();
        const juce::Rectangle<float> area (kFaderAreaX * k, kFaderAreaY * k, kFaderAreaW * k, kFaderAreaH * k);
        const float e = anim * anim * (3.0f - 2.0f * anim);
        const juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (area.toNearestInt());
        g.addTransform (juce::AffineTransform::translation (0.0f, -(1.0f - e) * area.getHeight()));
        g.setColour (juce::Colours::black.withAlpha (0.5f));   // its shadow on the faders
        g.fillRect (area.withY (area.getBottom() - 2 * k).withHeight (10 * k));
        g.setColour (juce::Colour (0xff202022)); g.fillRoundedRectangle (area.reduced (4 * k), 6 * k);
        g.setColour (juce::Colour (0xff101012)); g.drawRoundedRectangle (area.reduced (4 * k), 6 * k, 2 * k);
        g.setColour (kGold);
        g.setFont (juce::FontOptions (img.inter).withHeight (24 * k));
        g.drawText (juce::String (lockShown ? "PARAMETER LOCK  -  " : "EDIT SOUND  -  ") + kPageName[soundPage], area.withHeight (44 * k).withTrimmedLeft (88 * k).withTrimmedRight (18 * k), juce::Justification::centredLeft);
        if (kPageOut[soundPage] >= 0)   // OWN OUT: this drum on its own output in the host, out of the main mix
        {
            g.setColour (kCream.withAlpha (0.25f + 0.75f * pageFade));
            g.setFont (juce::FontOptions (img.inter).withHeight (15 * k));
            g.drawText ("OWN OUT",
                        juce::Rectangle<float> (area.getRight() - 360 * k, area.getY() + 12 * k, 270 * k, 28 * k), juce::Justification::centredRight);
        }
        g.setColour (kCream.withAlpha (0.25f + 0.75f * pageFade));
        g.setFont (juce::FontOptions (img.inter).withHeight (16 * k));
        for (int kn : knobsOf (soundPage))
        {
            const auto b = soundKnobs[(size_t) kn]->getBounds().toFloat();
            g.drawFittedText (kKnobCaption[kn], juce::Rectangle<float> (b.getX() - 30 * k, b.getBottom() + 2 * k, b.getWidth() + 60 * k, 20 * k).toNearestInt(), juce::Justification::centred, 1);
            // the default position
            const float a = juce::jmap (Diode77Processor::knobDefault (kn), -2.35f, 2.35f), r = b.getWidth() * 0.5f + 7 * k;
            g.setColour (kOrange.withAlpha (0.25f + 0.75f * pageFade)); g.fillEllipse (b.getCentreX() + r * std::sin (a) - 3 * k, b.getCentreY() - r * std::cos (a) - 3 * k, 6 * k, 6 * k);
            g.setColour (kCream.withAlpha (0.25f + 0.75f * pageFade));
        }
    }
}

void Diode77Editor::paintOverChildren (juce::Graphics& g)
{
    // version, printed small on the LCD frame
    const float k = scale();
    g.setColour (juce::Colour (0xff505050));
    g.setFont (juce::FontOptions (img.inter).withHeight (15 * k));
    g.drawText (juce::String ("v") + JucePlugin_VersionString, juce::Rectangle<float> ((kVersion.x - 120) * k, (kVersion.y - 10) * k, 120 * k, 20 * k), juce::Justification::centredRight);
}

void Diode77Editor::resized()
{
    const float k = scale();
    tempoKnob.setBounds (at (kTempoKnob.x, kTempoKnob.y, kKnobW, kKnobW));
    volumeKnob.setBounds (at (kVolumeKnob.x, kVolumeKnob.y, kKnobW, kKnobW));
    for (int f = 0; f < kpr77::kNumFaders; ++f)
    {
        auto& fd = *faders[(size_t) f];
        const float top = kFaderTop - 40, bottom = kFaderBottom + 40;
        fd.setBounds (at (kFaderX[f], (top + bottom) * 0.5f, kFaderCapW * 1.25f, bottom - top));
        fd.travelTop = 40 * k; fd.travelBottom = (bottom - top - 40) * k;
    }
    const auto mine = knobsOf (soundPage);
    for (size_t i = 0; i < mine.size(); ++i)
    {
        // centred on the plate whatever the number of knobs (2, 3 or 4), 180 apart
        const float x = kFaderAreaX + kFaderAreaW * 0.5f + ((float) i - (float) (mine.size() - 1) * 0.5f) * 180.0f;
        soundKnobs[(size_t) mine[i]]->setBounds (at (x, kFaderAreaY + 143, 112, 112));   // knobs + captions centred below the title
        lockKnobs[(size_t) mine[i]]->setBounds (soundKnobs[(size_t) mine[i]]->getBounds());
    }
    ownOutButton.setBounds (at (kFaderAreaX + kFaderAreaW - 52, kFaderAreaY + 26, 50, 28));
    pagePrev.setBounds (at (kFaderAreaX + 32, kFaderAreaY + 26, 30, 30));
    pageNext.setBounds (at (kFaderAreaX + 64, kFaderAreaY + 26, 30, 30));
    modeSwitch->setBounds (at (kModeSwitch.x, kModeSwitch.y, kModeSwitchW, kSwitchH));
    editSwitch.setBounds (at (kEditSwitch.x, kEditSwitch.y, kSwitchW, kSwitchH));
    lightButton.setBounds (at (kLightButton.x, kLightButton.y, kLightW, kLightH));
    lockButton.setBounds (at (kLockButton.x, kLockButton.y, kLightW, kLightH));
    metroButton.setBounds (at (kMetroButton.x, kMetroButton.y, kLightW, kLightH));
    ledTempo.setBounds (at (kLedTempo.x, kLedTempo.y, 116, 58));
    ledRecord.setBounds (at (kLedRecord.x, kLedRecord.y, 116, 58));
    lcd.setBounds (juce::Rectangle<float> (kLcdX * k, kLcdY * k, kLcdW * k, kLcdH * k).toNearestInt());
    for (int i = 0; i < 8; ++i)
    {
        keys[(size_t) i]->setBounds (at (kRow1[i].x, kRow1[i].y, kRowKeyW, kRowKeyH));
        keys[(size_t) i + 8]->setBounds (at (kRow2[i].x, kRow2[i].y, kRowKeyW, kRowKeyH));
    }
    for (int i = 0; i < 7; ++i) keys[(size_t) 16 + (size_t) i]->setBounds (at (kRightTop[i].x, kRightTop[i].y, kRightTopW, kRightTopH));
    for (int i = 0; i < 6; ++i)
    {
        const float w = i == 5 ? kStartW : kRightBotW;
        keys[(size_t) 23 + (size_t) i]->setBounds (at (kRightBot[i].x, kRightBot[i].y, w, kRightBotH));
    }
    if (about.isVisible()) about.setBounds (getLocalBounds());
}
