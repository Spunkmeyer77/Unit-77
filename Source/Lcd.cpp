// Diode 77 - Transistor Labs. See Lcd.h.
#include "Lcd.h"
#include <map>

namespace
{
// segments: a top, b upper right, c lower right, d bottom, e lower left, f upper left, g middle left, G middle
// right, h upper-left diagonal, i upper centre, j upper-right diagonal, k lower-left diagonal, l lower centre,
// m lower-right diagonal, p point
const std::map<juce::juce_wchar, const char*>& font14()
{
    static const std::map<juce::juce_wchar, const char*> f {
        { '0', "abcdefjk" }, { '1', "bc" }, { '2', "abgGed" }, { '3', "abGcdg" }, { '4', "fgGbc" }, { '5', "afgGcd" },
        { '6', "afedcgG" }, { '7', "abc" }, { '8', "abcdefgG" }, { '9', "abcdfgG" },
        { 'A', "abcefgG" }, { 'B', "abcdilG" }, { 'C', "adef" }, { 'D', "abcdil" }, { 'E', "adefg" }, { 'F', "aefg" },
        { 'G', "acdefG" }, { 'H', "bcefgG" }, { 'I', "adil" }, { 'J', "bcde" }, { 'K', "efgjm" }, { 'L', "def" },
        { 'M', "bcefhj" }, { 'N', "bcefhm" }, { 'O', "abcdef" }, { 'P', "abefgG" }, { 'Q', "abcdefm" }, { 'R', "abefgGm" },
        { 'S', "acdfgG" }, { 'T', "ail" }, { 'U', "bcdef" }, { 'V', "efkj" }, { 'W', "bcefkm" }, { 'X', "hjkm" },
        { 'Y', "hjl" }, { 'Z', "adjk" }, { '-', "gG" }, { '+', "gGil" }, { '/', "jk" }, { '.', "p" }, { '=', "gGd" },
        { '*', "ghijklmG" }, { '_', "d" }, { ':', "il" }, { '>', "hk" }, { '<', "jm" }, { ' ', "" } };
    return f;
}

void addSeg (juce::Path& p, char s, float x, float y, float w, float h)
{
    const float t = w * 0.16f, g = t * 0.35f, mx = x + w * 0.5f, my = y + h * 0.5f, r = x + w, b = y + h;
    auto hseg = [&] (float x0, float x1, float yc)
    {
        juce::Path q; q.startNewSubPath (x0 + g, yc); q.lineTo (x0 + g + t * 0.5f, yc - t * 0.5f); q.lineTo (x1 - g - t * 0.5f, yc - t * 0.5f);
        q.lineTo (x1 - g, yc); q.lineTo (x1 - g - t * 0.5f, yc + t * 0.5f); q.lineTo (x0 + g + t * 0.5f, yc + t * 0.5f); q.closeSubPath(); p.addPath (q);
    };
    auto vseg = [&] (float xc, float y0, float y1)
    {
        juce::Path q; q.startNewSubPath (xc, y0 + g); q.lineTo (xc + t * 0.5f, y0 + g + t * 0.5f); q.lineTo (xc + t * 0.5f, y1 - g - t * 0.5f);
        q.lineTo (xc, y1 - g); q.lineTo (xc - t * 0.5f, y1 - g - t * 0.5f); q.lineTo (xc - t * 0.5f, y0 + g + t * 0.5f); q.closeSubPath(); p.addPath (q);
    };
    auto dseg = [&] (float x0, float y0, float x1, float y1)
    {
        const juce::Line<float> ln (x0, y0, x1, y1);
        const auto in = ln.withShortenedStart (t * 1.1f).withShortenedEnd (t * 1.1f);
        juce::Path q; q.addLineSegment (in, t * 0.8f); p.addPath (q);
    };
    const float L = x + t * 0.5f, R = r - t * 0.5f, T = y + t * 0.5f, B = b - t * 0.5f;
    switch (s)
    {
        case 'a': hseg (L, R, T); break;
        case 'd': hseg (L, R, B); break;
        case 'g': hseg (L, mx, my); break;
        case 'G': hseg (mx, R, my); break;
        case 'b': vseg (R, T, my); break;
        case 'c': vseg (R, my, B); break;
        case 'e': vseg (L, my, B); break;
        case 'f': vseg (L, T, my); break;
        case 'i': vseg (mx, T, my); break;
        case 'l': vseg (mx, my, B); break;
        case 'h': dseg (L, T, mx, my); break;
        case 'j': dseg (R, T, mx, my); break;
        case 'k': dseg (L, B, mx, my); break;
        case 'm': dseg (R, B, mx, my); break;
        case 'p': p.addEllipse (r + t * 0.2f, b - t, t, t); break;
        default: break;
    }
}
} // namespace

void Lcd::addChar (juce::Path& lit, juce::Path& unlit, juce::juce_wchar c, float x, float y, float w, float h)
{
    const auto& f = font14();
    auto it = f.find (juce::CharacterFunctions::toUpperCase (c));
    const juce::String on = it != f.end() ? it->second : "";
    for (const char* s = "abcdefgGhijklm"; *s; ++s)
        addSeg (on.containsChar (*s) ? lit : unlit, *s, x, y, w, h);
}

Lcd::Lcd()
{
    setInterceptsMouseClicks (false, false);
}

void Lcd::paint (juce::Graphics& g)
{
    const float W = (float) getWidth(), H = (float) getHeight(), k = W / 661.0f;   // design units: 661 x 147
    auto X = [k] (float v) { return v * k; };

    // the glass: grey-green reflector, or the amber backlight with two bulb hot spots
    if (state.light)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe9883c), 0, 0, juce::Colour (0xffd8702c), W, H, false));
        g.fillAll();
        for (float cx : { 0.26f, 0.72f })
        {
            juce::ColourGradient spot (juce::Colour (0xfff6e39a).withAlpha (0.95f), W * cx, H * 0.38f, juce::Colour (0x00f0a050), W * cx + W * 0.13f, H * 0.38f, true);
            g.setGradientFill (spot);
            g.fillEllipse (W * cx - W * 0.13f, H * 0.38f - H * 0.45f, W * 0.26f, H * 0.9f);
        }
    }
    else
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff9da894), 0, 0, juce::Colour (0xff8c9884), 0, H, false));
        g.fillAll();
    }
    const juce::Colour seg = state.light ? juce::Colour (0xff2a1d12) : juce::Colour (0xff222a1e);

    juce::Path lit, unlit;
    // step bars
    const float x0 = 40, pitch = 13.6f, bw = 7, ybar = 84;
    for (int i = 0; i < 32; ++i)
    {
        const float x = x0 + i * pitch;
        const juce::Rectangle<float> full (X (x), X (ybar - 26), X (bw), X (44));
        bool show = i < state.length;
        if (state.playStep == i && ! state.blinkOn) show = false;
        if (! show) { unlit.addRectangle (full); continue; }
        float top;
        if (state.valueMode)
        {
            const float v = state.values[(size_t) i];
            top = v < 0 ? ybar + 12 : ybar + 18 - (12 + 32 * juce::jlimit (0.0f, 1.0f, v));   // no lock: the shortest bar
        }
        else
            top = ((state.hits >> i) & 1u) ? ybar - 26 : ybar - 6;
        unlit.addRectangle (full.withBottom (X (top)));
        lit.addRectangle (juce::Rectangle<float> (X (x), X (top), X (bw), X (ybar + 18 - top)));
    }
    // step cursor (blinks)
    for (int i = 0; i < 32; ++i)
    {
        const juce::Rectangle<float> r (X (x0 + i * pitch - 1), X (ybar + 22), X (bw + 2), X (3));
        (i == state.cursor && state.blinkOn ? lit : unlit).addRectangle (r);
    }
    // readout: two lines of six 14-segment characters
    for (int line = 0; line < 2; ++line)
    {
        const juce::String txt = (line == 0 ? state.line1 : state.line2).toUpperCase().paddedRight (' ', 6).substring (0, 6);
        for (int c = 0; c < 6; ++c)
            addChar (lit, unlit, txt[c], X (494 + c * 26.5f), X (16 + line * 44), X (19), X (34));
    }

    // unlit segments: a faint ghost
    g.setColour (seg.withAlpha (state.light ? 0.10f : 0.075f));
    g.fillPath (unlit);
    // lit segments with their shadow on the reflector
    juce::DropShadow (juce::Colours::black.withAlpha (0.32f), (int) std::round (X (2.5f)), { (int) std::round (X (3)), (int) std::round (X (4)) }).drawForPath (g, lit);
    g.setColour (seg);
    g.fillPath (lit);

    // printed scales (always dark, like the glass's print) and the annunciators
    g.setFont (juce::FontOptions (X (10.5f), juce::Font::bold));
    for (int n : { 1, 5, 9, 13, 17, 21, 25, 29 })
        g.drawText (juce::String (n), juce::Rectangle<float> (X (x0 + (n - 1) * pitch + bw / 2 - 12), X (ybar - 46), X (24), X (14)), juce::Justification::centred);
    for (int n : { 1, 7, 13, 19, 25, 31 })
        g.drawText (juce::String (n), juce::Rectangle<float> (X (x0 + (n - 1) * pitch + bw / 2 - 12), X (ybar + 27), X (24), X (14)), juce::Justification::centred);
    const char* ann[] = { "WRITE", "LOCK", "CHAIN", "CMBN", "ACC" };
    g.setFont (juce::FontOptions (X (9.0f), juce::Font::bold));
    for (int a = 0; a < 5; ++a)
    {
        const bool on = (state.annunciators >> a) & 1;
        g.setColour (on ? seg : seg.withAlpha (state.light ? 0.10f : 0.075f));
        g.drawText (ann[a], juce::Rectangle<float> (X (494 + a * 32.0f), X (112), X (32), X (14)), juce::Justification::centredLeft);
    }

    // glass reflection
    juce::Path refl;
    refl.startNewSubPath (0, 0); refl.lineTo (W * 0.55f, 0); refl.lineTo (W * 0.35f, H); refl.lineTo (0, H); refl.closeSubPath();
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (state.light ? 0.05f : 0.07f), 0, 0, juce::Colours::white.withAlpha (0.0f), W * 0.5f, H, false));
    g.fillPath (refl);
}
