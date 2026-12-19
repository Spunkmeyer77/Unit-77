// Diode 77 - Transistor Labs. See Sequencer.h.
#include "Sequencer.h"
#include <cmath>
#include <cstdio>
#include <cstring>

#if defined (__GNUC__) && ! defined (__clang__)
 #pragma GCC diagnostic ignored "-Wformat-truncation"   // LCD texts are cut to six characters on purpose
#endif

namespace kpr77
{
namespace
{
// what keys 1-16 play in WRITE mode (-1 = ACCENT). Voice order: BD SD LT HT CP CH OH CY
constexpr int kKeyVoice[16] { -1, -1, 7, 4, 6, 6, 3, 3,    0, 0, 1, 1, 5, 5, 2, 2 };
const char* const kInstName[kSeqInstruments] { "BD", "SD", "LO TOM", "HI TOM", "CLAP", "CL HH", "OP HH", "CYMBAL" };
constexpr int kMetronome = 8;   // Voice MT

void put (char* dst, const char* src) { std::snprintf (dst, 16, "%s", src); }
void patName (char* dst, int p) { std::snprintf (dst, 16, "%c-%02d", 'A' + p / 16, p % 16 + 1); }
}

void Sequencer::message (const char* a, const char* b)
{
    put (msg1, a); put (msg2, b);
    msgSamples = (int) (sampleRate * 1.3);
}

void Sequencer::key (int k, bool write, std::array<Event, kMaxEvents>& ev, int& nev)
{
    char a[16], b[16];
    keyVoice = -1;
    if (k >= KeyNum1 && k < KeyNum1 + 16)
    {
        const int n = k - KeyNum1;   // 0..15
        if (funcArmed)
        {
            funcArmed = false;
            Pattern& p = patterns[(size_t) selected()];
            if (n < 8) { p.length = (uint8_t) ((n + 1) * 4); std::snprintf (b, 16, "%d", (int) p.length); message ("LENGTH", b); cursor %= p.length; }
            else if (n >= 10 && n <= 13) { p.res = (uint8_t) (n - 10); std::snprintf (b, 16, "=%d", stepsPerBeat (p.res)); message ("STEPS", b); }
            else if (n == 14) clapAndCymbalToggled = true;   // the processor flips the parameter and shows it
            else if (n == 15) { tomFlam = ! tomFlam; message ("FLAM", tomFlam ? "ON" : "OFF"); }
            return;
        }
        if (write)
        {
            const int v = kKeyVoice[n];
            Pattern& p = patterns[(size_t) selected()];
            if (v < 0)
            {
                if (eraseArmed) { p.accent = 0; eraseArmed = false; message ("ERASE", "ACCENT"); return; }
                accentArmed = ! accentArmed;
                return;
            }
            keyVoice = v; viewVoice = v;
            if (eraseArmed) { p.inst[(size_t) v] = 0; eraseArmed = false; message ("ERASE", kInstName[v]); return; }
            if (nev < kMaxEvents) ev[(size_t) nev++] = { 0, v, accentArmed };
            if (running && playing == selected())
            {
                int s = playStep;
                if (curFrac >= 0.5 || s < 0) { s = counter; skipStep = s; skipMask |= 1u << v; }
                if (s >= 0 && s < p.length)
                {
                    p.inst[(size_t) v] |= 1u << s;
                    if (accentArmed) p.accent |= 1u << s;
                }
            }
            else if (! running)
            {
                const uint32_t bit = 1u << cursor;
                p.inst[(size_t) v] ^= bit;
                if (accentArmed && (p.inst[(size_t) v] & bit)) p.accent |= bit;
            }
            return;
        }
        // PLAY: choose the pattern
        number = n;
        if (chainSel < 0)
        {
            if (running) queued = selected(); else startPattern (selected());
        }
        patName (a, selected()); message ("BASIC", a);
        return;
    }
    switch (k)
    {
        case KeyFunc: funcArmed = ! funcArmed; eraseArmed = false; break;
        case KeyA: case KeyB: case KeyC:
            if (funcArmed) { funcArmed = false; message ("TAPE", "NONE"); break; }
            group = k - KeyA;
            if (chainSel < 0)
            {
                if (write && running) { playing = selected(); counter %= patterns[(size_t) playing].length; }
                else if (running) queued = selected();
                else startPattern (selected());
            }
            patName (a, selected()); message ("GROUP", a);
            break;
        case KeyChain1: case KeyChain2:
            chainSel = k - KeyChain1;
            if (running) chainPos = -1;   // starts at the end of the playing pattern
            else { chainPos = 0; if (chains[(size_t) chainSel].count > 0) startPattern (chains[(size_t) chainSel].pat[0]); }
            std::snprintf (a, 16, "CHAIN%d", chainSel + 1); std::snprintf (b, 16, "%d STEP", (int) chains[(size_t) chainSel].count);
            message (a, b);
            break;
        case KeyBasic:
            chainSel = -1; viewVoice = -1;
            if (running) queued = selected(); else startPattern (selected());
            message ("BASIC", "VIEW");
            break;
        case KeyChainWrite:
            if (! write) break;
            if (chainSel >= 0)
            {
                Chain& c = chains[(size_t) chainSel];
                if (c.count < kChainLen) c.pat[c.count++] = (uint8_t) selected();
                std::snprintf (a, 16, "C%d %02d", chainSel + 1, (int) c.count); patName (b, selected()); message (a, b);
            }
            else eraseArmed = ! eraseArmed;
            break;
        case KeyStepDown:
            if (! write) break;
            if (eraseArmed)
            {
                Pattern& p = patterns[(size_t) selected()];
                p.inst.fill (0); p.accent = 0; eraseArmed = false; message ("ERASE", "ALL");
            }
            else if (chainSel >= 0)
            {
                Chain& c = chains[(size_t) chainSel];
                if (c.count > 0) --c.count;
                std::snprintf (a, 16, "C%d %02d", chainSel + 1, (int) c.count); message (a, "DELETE");
            }
            else if (! running) { const int L = patterns[(size_t) selected()].length; cursor = (cursor + L - 1) % L; }
            break;
        case KeyStepUp:
            if (write && ! running && chainSel < 0) cursor = (cursor + 1) % patterns[(size_t) selected()].length;
            break;
        case KeyDC: message ("D.C.", "SOON"); break;
        case KeyDS: message ("D.S.", "SOON"); break;
        case KeyStart: internalRun = ! internalRun; break;
        default: break;
    }
}

void Sequencer::onWrap()
{
    if (chainSel >= 0 && chains[(size_t) chainSel].count > 0)
    {
        const Chain& c = chains[(size_t) chainSel];
        chainPos = (chainPos + 1) % c.count;
        playing = c.pat[(size_t) chainPos];
    }
    else if (queued >= 0) { playing = queued; queued = -1; }
}

void Sequencer::fireStep (int offset, std::array<Event, kMaxEvents>& ev, int& nev)
{
    const Pattern& p = patterns[(size_t) playing];
    if (counter >= p.length) counter = 0;
    const int s = counter;
    playStep = s;
    const uint32_t skip = skipStep == s ? skipMask : 0u;
    skipStep = -1; skipMask = 0;
    const bool acc = (p.accent >> s) & 1u;
    for (int i = 0; i < kSeqInstruments; ++i)
        if (((p.inst[(size_t) i] >> s) & 1u) && ! ((skip >> i) & 1u) && nev < kMaxEvents)
        {
            ev[(size_t) nev++] = { offset, i, acc };
            if (tomFlam && (i == 2 || i == 3)) flamPending[i - 2] = offset + (int) (0.018 * sampleRate);
        }
    if (++counter >= p.length) { counter = 0; onWrap(); }
}

void Sequencer::process (double beat, double bps, int n, bool hostRunning, bool write, std::array<Event, kMaxEvents>& ev, int& nev)
{
    if (msgSamples > 0) msgSamples -= n;
    running = hostRunning || internalRun;
    if (! running)
    {
        if (wasRunning)
        {
            playStep = -1; queued = -1; chainPos = 0;
            if (chainSel >= 0 && chains[(size_t) chainSel].count > 0) startPattern (chains[(size_t) chainSel].pat[0]);
            else startPattern (selected());
        }
        wasRunning = false; lastRes = -1; lastBeat = -1;
    }
    else
    {
        double b = beat;
        if (! hostRunning)
        {
            if (! wasRunning) internalBeat = 0;
            b = internalBeat;
            internalBeat += bps * n;
        }
        int spb = stepsPerBeat (patterns[(size_t) playing].res);
        if (! wasRunning)
        {
            lastGlobal = (long long) std::ceil (b * spb - 1e-7) - 1;
            const int L = patterns[(size_t) playing].length;
            counter = hostRunning ? (int) (((lastGlobal + 1) % L + L) % L) : 0;
            lastBeat = (long long) std::ceil (b - 1e-7) - 1;
            lastRes = spb;
        }
        else if (spb != lastRes)
        {
            lastGlobal = (long long) std::ceil (b * spb - 1e-7) - 1;
            lastRes = spb;
        }
        wasRunning = true;

        const double end = b + bps * n;
        for (long long g = (long long) std::ceil (b * spb - 1e-7); (double) g / spb < end; ++g)
        {
            if (g <= lastGlobal) continue;
            if (g != lastGlobal + 1)   // the host jumped
            {
                const int L = patterns[(size_t) playing].length;
                counter = (int) ((g % L + L) % L);
            }
            lastGlobal = g;
            const int off = juce::jlimit (0, n - 1, (int) (((double) g / spb - b) / bps));
            fireStep (off, ev, nev);
            const int nspb = stepsPerBeat (patterns[(size_t) playing].res);
            if (nspb != spb) break;   // the next pattern steps differently: resynced next block
        }
        const double pos = end * spb;
        curFrac = pos - std::floor (pos);

        // the metronome in WRITE mode
        if (write)
            for (long long B = (long long) std::ceil (b - 1e-7); (double) B < end; ++B)
            {
                if (B <= lastBeat) continue;
                lastBeat = B;
                if (nev < kMaxEvents) ev[(size_t) nev++] = { juce::jlimit (0, n - 1, (int) (((double) B - b) / bps)), kMetronome, (B & 3) == 0 };
            }
        else lastBeat = (long long) std::ceil (end - 1e-7) - 1;
    }
    for (int j = 0; j < 2; ++j)
        if (flamPending[j] >= 0)
        {
            if (flamPending[j] < n) { if (nev < kMaxEvents) ev[(size_t) nev++] = { flamPending[j], 2 + j, false }; flamPending[j] = -1; }
            else flamPending[j] -= n;
        }
}

void Sequencer::makeDisplay (SeqDisplay& d, bool write)
{
    const bool inChain = chainSel >= 0;
    int shown = selected();
    if (! write && (running || inChain)) shown = playing;
    const Pattern& p = patterns[(size_t) shown];
    d.length = p.length;
    uint32_t h = 0;
    if (viewVoice < 0 || ! write) for (auto x : p.inst) h |= x;
    else h = p.inst[(size_t) viewVoice];
    d.hits = h; d.accent = p.accent;
    d.cursor = write && ! running && ! inChain ? cursor : -1;
    d.playStep = running && shown == playing ? playStep : -1;
    d.write = write; d.chain = inChain; d.accentArmed = accentArmed; d.funcArmed = funcArmed; d.eraseArmed = eraseArmed;
    d.running = running; d.basicView = viewVoice < 0 || ! write; d.keyVoice = keyVoice;

    if (msgSamples > 0) { put (d.line1, msg1); put (d.line2, msg2); return; }
    if (inChain)
    {
        std::snprintf (d.line1, 16, "C%d-%02d", chainSel + 1, juce::jmax (0, chainPos) + 1);
        if (chains[(size_t) chainSel].count == 0) put (d.line2, "EMPTY"); else patName (d.line2, shown);
        if (write) { patName (d.line1, selected()); std::snprintf (d.line2, 16, "C%d %02d", chainSel + 1, (int) chains[(size_t) chainSel].count); }
    }
    else
    {
        patName (d.line1, shown);
        if (queued >= 0 && queued != playing) { char q[16]; patName (q, queued); std::snprintf (d.line2, 16, ">%s", q); }
        else if (write && viewVoice >= 0) put (d.line2, kInstName[viewVoice]);
        else if (write) put (d.line2, "ALL");
        else std::snprintf (d.line2, 16, "LEN %d", (int) p.length);
    }
    if (funcArmed) put (d.line2, "FUNC");
    if (eraseArmed) put (d.line2, "ERASE");
}

juce::MemoryBlock Sequencer::save() const
{
    juce::MemoryOutputStream o;
    o.writeInt (0x44373753);   // "D77S"
    o.writeInt (1);
    for (const auto& p : patterns)
    {
        o.writeByte ((char) p.length); o.writeByte ((char) p.res);
        for (auto x : p.inst) o.writeInt ((int) x);
        o.writeInt ((int) p.accent);
    }
    for (const auto& c : chains) { o.writeByte ((char) c.count); o.write (c.pat.data(), c.pat.size()); }
    o.writeBool (tomFlam);
    o.writeByte ((char) group); o.writeByte ((char) number);
    return o.getMemoryBlock();
}

void Sequencer::load (const void* data, size_t size)
{
    juce::MemoryInputStream in (data, size, false);
    if (in.readInt() != 0x44373753 || in.readInt() != 1) return;
    for (auto& p : patterns)
    {
        p.length = (uint8_t) juce::jlimit (4, 32, (int) (uint8_t) in.readByte());
        p.res = (uint8_t) ((uint8_t) in.readByte() & 3);
        for (auto& x : p.inst) x = (uint32_t) in.readInt();
        p.accent = (uint32_t) in.readInt();
    }
    for (auto& c : chains) { c.count = (uint8_t) juce::jmin (kChainLen, (int) (uint8_t) in.readByte()); in.read (c.pat.data(), (int) c.pat.size()); for (auto& x : c.pat) x = (uint8_t) juce::jmin (x, (uint8_t) (kPatterns - 1)); }
    tomFlam = in.readBool();
    group = juce::jlimit (0, 2, (int) in.readByte()); number = juce::jlimit (0, 15, (int) in.readByte());
    chainSel = -1; queued = -1; startPattern (selected()); cursor = 0;
}
} // namespace kpr77
