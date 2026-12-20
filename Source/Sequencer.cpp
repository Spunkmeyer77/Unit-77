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
// the sound knobs of each instrument (Knob order in KprEngine.h); 24 ACCENT AMOUNT and 25 METAL TUNE go with every hit
constexpr int kKnobFirst[kSeqInstruments] { 0, 3, 7, 10, 13, 17, 19, 21 };
constexpr int kKnobCount[kSeqInstruments] { 3, 4, 3, 3, 4, 2, 2, 3 };

void put (char* dst, const char* src) { std::snprintf (dst, 16, "%s", src); }
void patName (char* dst, int p) { std::snprintf (dst, 16, "%c-%02d", 'A' + p / 16, p % 16 + 1); }
void songName (char* dst, int s) { std::snprintf (dst, 16, "%c%d", 'A' + s / 2, s % 2 + 1); }
void barText (char* dst, int bar) { if (bar < 0) put (dst, "NONE"); else std::snprintf (dst, 16, "BAR %d", bar + 1); }
}

void Sequencer::message (const char* a, const char* b)
{
    put (msg1, a); put (msg2, b);
    msgSamples = (int) (sampleRate * 1.3);
}

// where play starts: the selected bar of the song, the first pattern of a combination, or the selected pattern
void Sequencer::resetToStart()
{
    playStep = -1; queued = -1; songDone = false;
    pendingStart = pendingDC = pendingDS = false;
    if (songHasBars())
    {
        const Chain& c = chains[(size_t) songSel];
        songPos = juce::jlimit (0, c.count - 1, barSel);
        repLeft = c.repCount;
        startPattern (c.pat[(size_t) songPos]);
    }
    else if (cmbnFirst >= 0) startPattern (cmbnFirst);
    else startPattern (selected());
}

void Sequencer::key (int k, bool write, std::array<Event, kMaxEvents>& ev, int& nev)
{
    char a[16], b[16];
    keyVoice = -1;
    if (k >= KeySetLock && k < KeyViewLock)   // a knob turned in LOCK mode
    {
        const int knob = (k >> 8) & 0xff, val = k & 0xff;
        if (knob >= kLockKnobs) return;
        lockKnob = knob;
        if (! (lockMode && write) || inSong()) return;
        Pattern& p = patterns[(size_t) selected()];
        const int st = (lockMode == 2 && running) ? (playing == selected() ? playStep : -1) : cursor;   // LIVE: the playing step
        if (st >= 0 && st < p.length) p.locks[(size_t) st][(size_t) knob] = (uint8_t) val;
        return;
    }
    if (k >= KeyViewLock) { lockKnob = juce::jlimit (0, kLockKnobs - 1, k - KeyViewLock); return; }
    if (k >= KeyAudition && k < KeyAudition + kSeqInstruments)   // EDIT SOUND: the key only plays its sound
    {
        if (nev < kMaxEvents) ev[(size_t) nev++] = { 0, k - KeyAudition, false };
        return;
    }
    if (k >= KeyNum1 && k < KeyNum1 + 16)
    {
        const int n = k - KeyNum1;   // 0..15
        if (barSelArmed)             // BAR SELECT: keys 1-10 are the digits 1..9, 0
        {
            if (n < 10)
            {
                barDigits = (barDigits * 10 + (n + 1) % 10) % 100;
                barText (b, barDigits - 1); message ("SELECT", b);
            }
            return;
        }
        if (funcArmed)
        {
            funcArmed = false;
            if (inSong())
            {
                Chain& c = chains[(size_t) songSel];
                if (write && n < 9) { c.repCount = (uint8_t) (n + 1); std::snprintf (b, 16, "X%d", n + 1); message ("REPEAT", b); }
                else if (write && n == 13) { c.repStart = (int8_t) barSel; barText (b, barSel); message ("RPT ||:", b); }
                else if (write && n == 14) { c.repEnd = (int8_t) barSel; barText (b, barSel); message ("RPT :||", b); }
                else if (write && n == 15) { finalArmed = true; message ("LAST", "BAR"); }
                else if (! write && n == 15) { c.fine = ! c.fine; message ("END", c.fine ? "FINE" : "D.S."); }
                return;
            }
            Pattern& p = patterns[(size_t) selected()];
            if (n == 8 && write) { cycleLock(); return; }
            if (n == 9 && write)
            {
                for (auto& st : p.locks) st[(size_t) lockKnob] = kNoLock;
                message ("CLEAR", "LOCKS"); return;
            }
            if (n < 8) { p.length = (uint8_t) ((n + 1) * 4); std::snprintf (b, 16, "%d", (int) p.length); message ("LENGTH", b); cursor %= p.length; }
            else if (n >= 10 && n <= 13) { p.res = (uint8_t) (n - 10); std::snprintf (b, 16, "=%d", stepsPerBeat (p.res)); message ("STEPS", b); }
            else if (n == 14) clapAndCymbalToggled = true;   // the processor flips the parameter and shows it
            else if (n == 15) { tomFlam = ! tomFlam; message ("FLAM", tomFlam ? "ON" : "OFF"); }
            return;
        }
        if (train && ! write)   // TRAINING: the keys play their sounds (ACCENT keys arm the accent)
        {
            const int v = kKeyVoice[n];
            if (v < 0) { accentArmed = ! accentArmed; return; }
            keyVoice = v; viewVoice = v;
            if (nev < kMaxEvents) ev[(size_t) nev++] = { 0, v, accentArmed };
            return;
        }
        if (write && inSong())   // writing a song: keys 1-16 choose the pattern of the next bar
        {
            number = n;
            patName (a, selected()); message ("BAR", a);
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
            keyVoice = v;
            if (basicArmed) { viewVoice = v; basicArmed = false; message ("VIEW", kInstName[v]); return; }
            viewVoice = v;
            if (eraseArmed)   // stopped: erase the stroke at the cursor; running: the whole instrument
            {
                eraseArmed = false;
                if (running) { p.inst[(size_t) v] = 0; message ("ERASE", kInstName[v]); }
                else { p.inst[(size_t) v] &= ~(1u << cursor); std::snprintf (b, 16, "STEP%d", cursor + 1); message ("ERASE", b); }
                return;
            }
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
            else if (! running)   // step entry: the stroke goes on the cursor step, and the cursor moves to the next step
            {
                const uint32_t bit = 1u << cursor;
                p.inst[(size_t) v] |= bit;
                if (accentArmed) p.accent |= bit;
                cursor = (cursor + 1) % p.length;
            }
            return;
        }
        // PLAY
        if (inSong())   // keys 14 / 15 / 16 show the song's marks
        {
            const Chain& c = chains[(size_t) songSel];
            if (n == 13) { barText (b, c.repStart); message ("RPT ||:", b); }
            else if (n == 14) { barText (b, c.repEnd); std::snprintf (a, 16, ":|| X%d", (int) c.repCount); message (a, b); }
            else if (n == 15) { barText (b, c.count - 1); message (c.fine ? "FINE" : "D.S.", b); }
            return;
        }
        if (basicArmed)   // BASIC + two keys: CMBN
        {
            if (cmbnPick < 0) { cmbnPick = n; std::snprintf (b, 16, "%02d-", n + 1); message ("CMBN", b); return; }
            const int lo = juce::jmin (cmbnPick, n), hi = juce::jmax (cmbnPick, n);
            cmbnPick = -1; basicArmed = false;
            number = lo;
            if (lo == hi) cmbnFirst = -1;
            else { cmbnFirst = group * 16 + lo; cmbnLast = group * 16 + hi; }
            if (running) queued = selected(); else startPattern (selected());
            std::snprintf (b, 16, "%02d-%02d", lo + 1, hi + 1); message (lo == hi ? "BASIC" : "CMBN", b);
            return;
        }
        number = n; cmbnFirst = -1;
        if (running) queued = selected(); else startPattern (selected());
        patName (a, selected()); message ("BASIC", a);
        return;
    }
    switch (k)
    {
        case KeyFunc: funcArmed = ! funcArmed; eraseArmed = basicArmed = false; break;
        case KeyA: case KeyB: case KeyC:
            if (funcArmed) { funcArmed = false; message ("TAPE", "NONE"); break; }
            group = k - KeyA;
            if (inSong() && ! write)   // another song of the same chain button
            {
                songSel = group * 2 + songSel % 2;
                barSel = 0;
                if (running) pendingStart = true; else resetToStart();
                songName (a, songSel); std::snprintf (b, 16, "%d BAR", (int) chains[(size_t) songSel].count); message (a, b);
            }
            else if (inSong()) { patName (a, selected()); message ("BAR", a); }
            else
            {
                cmbnFirst = -1;
                if (write && running) { playing = selected(); counter %= patterns[(size_t) playing].length; }
                else if (running) queued = selected();
                else startPattern (selected());
                patName (a, selected()); message ("GROUP", a);
            }
            break;
        case KeyChain1: case KeyChain2:
            songSel = group * 2 + (k - KeyChain1);
            cmbnFirst = -1; barSel = 0; finalArmed = false;
            if (running) pendingStart = true; else resetToStart();
            songName (a, songSel); std::snprintf (b, 16, "%d BAR", (int) chains[(size_t) songSel].count);
            message (a, b);
            break;
        case KeyBasic:
            if (inSong())
            {
                songSel = -1;
                if (running) queued = selected(); else startPattern (selected());
                message ("BASIC", "BANK");
                break;
            }
            basicArmed = ! basicArmed; cmbnPick = -1;
            if (write && basicArmed) { viewVoice = -1; }   // BASIC VIEW; BASIC + instrument views that one
            break;
        case KeyChainWrite:
            if (! write) break;
            if (inSong())
            {
                Chain& c = chains[(size_t) songSel];
                if (c.closed) { c.count = 0; c.closed = false; c.repStart = c.repEnd = -1; }   // a new song
                if (c.count < kChainLen) c.pat[c.count++] = (uint8_t) selected();
                if (finalArmed) { c.closed = true; finalArmed = false; }
                songName (a, songSel); std::snprintf (a + std::strlen (a), 8, " %02d", (int) c.count);
                if (c.closed) put (b, "END"); else patName (b, selected());
                message (a, b);
            }
            else eraseArmed = ! eraseArmed;
            break;
        case KeyStepDown:
            if (barSelArmed) { barDigits = juce::jmax (1, barDigits - 1); barText (b, barDigits - 1); message ("SELECT", b); break; }
            if (! write) break;
            if (eraseArmed)
            {
                Pattern& p = patterns[(size_t) selected()];
                p.inst.fill (0); p.accent = 0; eraseArmed = false; message ("ERASE", "ALL");
            }
            else if (inSong())
            {
                Chain& c = chains[(size_t) songSel];
                if (c.count > 0) --c.count;
                c.closed = false;
                songName (a, songSel); std::snprintf (a + std::strlen (a), 8, " %02d", (int) c.count); message (a, "DELETE");
            }
            else if (! running || lockMode) { const int L = patterns[(size_t) selected()].length; cursor = (cursor + L - 1) % L; }
            break;
        case KeyStepUp:
            if (barSelArmed) { barDigits = juce::jmin (99, barDigits + 1); barText (b, barDigits - 1); message ("SELECT", b); break; }
            if (write && (! running || lockMode) && ! inSong()) cursor = (cursor + 1) % patterns[(size_t) selected()].length;
            break;
        case KeyDC:
            if (barSelArmed)   // second press: take the bar
            {
                barSelArmed = false;
                const int cnt = inSong() ? juce::jmax (1, (int) chains[(size_t) songSel].count) : 1;
                barSel = juce::jlimit (0, juce::jmax (0, cnt - 1), barDigits - 1);
                if (! running && ! write) resetToStart();
                barText (b, barSel); message ("START", b);
            }
            else if (! running && inSong()) { barSelArmed = true; barDigits = 0; message ("BAR", "SELECT"); }
            else if (running && inSong()) { pendingDC = true; message ("D.C.", "NEXT"); }
            else if (running && cmbnFirst >= 0) { playing = cmbnFirst; counter = 0; }
            else if (running) counter = 0;
            break;
        case KeyDS:
            if (running && inSong()) { pendingDS = true; message ("D.S.", "NEXT"); }
            else if (running && cmbnFirst >= 0) { playing = playing >= cmbnLast ? cmbnFirst : playing + 1; counter = 0; }
            break;
        case KeyLock:
            if (write && ! inSong()) cycleLock();
            else message ("LOCK", inSong() ? "BASIC?" : "WRITE?");
            break;
        case KeyStart:
            if (barSelArmed) key (KeyDC, write, ev, nev);
            internalRun = ! internalRun;
            break;
        default: break;
    }
}

// the LOCK button: off -> LOCK STEP -> LOCK LIVE -> off
void Sequencer::cycleLock()
{
    lockMode = (lockMode + 1) % 3;
    message ("LOCK", lockMode == 0 ? "OFF" : (lockMode == 1 ? "STEP" : "LIVE"));
}

void Sequencer::advanceSong()
{
    const Chain& c = chains[(size_t) songSel];
    const bool repeatOk = c.repStart >= 0 && c.repEnd >= c.repStart && c.repEnd < c.count;
    if (pendingStart || pendingDC) { songPos = 0; repLeft = c.repCount; }
    else if (pendingDS) songPos = (c.repStart >= 0 && c.repStart < c.count) ? c.repStart : 0;
    else if (repeatOk && songPos == c.repEnd && repLeft > 0) { --repLeft; songPos = c.repStart; }
    else
    {
        if (songPos == c.repEnd) repLeft = c.repCount;
        if (++songPos >= c.count)
        {
            if (c.fine) { songDone = true; internalRun = false; songPos = 0; }
            else { songPos = c.repStart >= 0 && c.repStart < c.count ? c.repStart : 0; repLeft = c.repCount; }
        }
    }
    pendingStart = pendingDC = pendingDS = false;
    playing = c.pat[(size_t) juce::jlimit (0, c.count - 1, songPos)];
}

void Sequencer::onWrap()
{
    if (songHasBars()) advanceSong();
    else if (queued >= 0) { playing = queued; queued = -1; }
    else if (cmbnFirst >= 0) playing = (playing >= cmbnLast || playing < cmbnFirst) ? cmbnFirst : playing + 1;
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
    const auto& lk = p.locks[(size_t) s];
    auto lockEvent = [&] (int knob)
    {
        if (lk[(size_t) knob] != kNoLock && nev < kMaxEvents) ev[(size_t) nev++] = { offset, -1, false, knob, lk[(size_t) knob] / 254.0f };
    };
    for (int i = 0; i < kSeqInstruments; ++i)
        if (((p.inst[(size_t) i] >> s) & 1u) && ! ((skip >> i) & 1u) && nev < kMaxEvents)
        {
            for (int kk = kKnobFirst[i]; kk < kKnobFirst[i] + kKnobCount[i]; ++kk) lockEvent (kk);   // the locks come first
            lockEvent (24); lockEvent (25);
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
        if (wasRunning) resetToStart();
        wasRunning = false; lastRes = -1; lastBeat = -1;
    }
    else if (songDone)   // the song played to its Fine: silent until the next start
    {
        playStep = -1;
        wasRunning = true;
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
            counter = hostRunning && ! inSong() ? (int) (((lastGlobal + 1) % L + L) % L) : 0;
            lastBeat = (long long) std::ceil (b - 1e-7) - 1;
            lastRes = spb;
        }
        else if (spb != lastRes)
        {
            lastGlobal = (long long) std::ceil (b * spb - 1e-7) - 1;
            lastRes = spb;
        }
        else
        {
            // the clock jumped back (the host's loop or a move of its playhead), or changed from the host to the
            // internal TEMPO clock or back: carry on from here instead of waiting for the old position to come again
            const long long gStart = (long long) std::ceil (b * spb - 1e-7);
            if (gStart < lastGlobal || hostRunning != lastClockHost)
            {
                lastGlobal = gStart - 1;
                if (hostRunning && ! inSong())
                {
                    const int L = patterns[(size_t) playing].length;
                    counter = (int) ((gStart % L + L) % L);
                }
                lastBeat = (long long) std::ceil (b - 1e-7) - 1;
            }
        }
        lastClockHost = hostRunning;
        wasRunning = true;

        const double end = b + bps * n;
        for (long long g = (long long) std::ceil (b * spb - 1e-7); (double) g / spb < end && ! songDone; ++g)
        {
            if (g <= lastGlobal) continue;
            if (g != lastGlobal + 1 && ! inSong())   // the host jumped
            {
                const int L = patterns[(size_t) playing].length;
                counter = (int) ((g % L + L) % L);
            }
            lastGlobal = g;
            const int off = juce::jlimit (0, n - 1, (int) (((double) g / spb - b) / bps));
            fireStep (off, ev, nev);
            if (stepsPerBeat (patterns[(size_t) playing].res) != spb) break;   // resynced next block
        }
        const double pos = end * spb;
        curFrac = pos - std::floor (pos);

        if (write)   // the metronome in WRITE mode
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
    const bool song = inSong();
    int shown = selected();
    if (! write && (running || song || cmbnFirst >= 0)) shown = playing;
    const Pattern& p = patterns[(size_t) shown];
    d.length = p.length;
    uint32_t h = 0;
    if (viewVoice < 0 || ! write) for (auto x : p.inst) h |= x;
    else h = p.inst[(size_t) viewVoice];
    d.hits = h; d.accent = p.accent;
    d.cursor = write && (! running || lockMode) && ! song ? cursor : -1;
    d.playStep = running && ! songDone && shown == playing ? playStep : -1;
    d.write = write; d.chain = song; d.cmbn = cmbnFirst >= 0 && ! song;
    d.accentArmed = accentArmed; d.funcArmed = funcArmed; d.eraseArmed = eraseArmed;
    d.basicArmed = basicArmed; d.barSelect = barSelArmed;
    d.running = running; d.basicView = viewVoice < 0 || ! write; d.keyVoice = keyVoice;
    d.train = train && ! write;
    d.lockMode = lockMode != 0 && write && ! song;
    d.lockLive = d.lockMode && lockMode == 2;
    d.lockKnob = lockKnob;
    d.lockStep = cursor;   // the knobs show the cursor step's locks, also while running (no jumping with the playing step)
    for (int i = 0; i < kMaxSteps; ++i)
    {
        const uint8_t v = p.locks[(size_t) i][(size_t) lockKnob];
        d.lane[(size_t) i] = v == kNoLock ? -1.0f : v / 254.0f;
    }
    if (d.lockStep >= 0 && d.lockStep < kMaxSteps) d.stepLocks = p.locks[(size_t) d.lockStep];
    else d.stepLocks.fill (kNoLock);
    if (running && ! songDone && playStep >= 0 && playStep < kMaxSteps) d.playLocks = patterns[(size_t) playing].locks[(size_t) playStep];
    else d.playLocks.fill (kNoLock);
    if (d.lockMode) d.cursor = cursor;

    if (msgSamples > 0) { put (d.line1, msg1); put (d.line2, msg2); return; }
    char s[16];
    if (song)
    {
        const Chain& c = chains[(size_t) songSel];
        songName (s, songSel);
        if (write)
        {
            patName (d.line1, selected());
            std::snprintf (d.line2, 16, "%s %02d", s, (int) c.count);
            if (finalArmed) put (d.line2, "LAST");
        }
        else
        {
            std::snprintf (d.line1, 16, "%s-%02d", s, (running ? songPos : juce::jlimit (0, juce::jmax (0, c.count - 1), barSel)) + 1);
            if (c.count == 0) put (d.line2, "EMPTY");
            else if (songDone) put (d.line2, "END");
            else patName (d.line2, shown);
        }
    }
    else
    {
        patName (d.line1, shown);
        if (queued >= 0 && queued != playing) { char q[16]; patName (q, queued); std::snprintf (d.line2, 16, ">%s", q); }
        else if (cmbnFirst >= 0 && ! write) std::snprintf (d.line2, 16, "%02d-%02d", cmbnFirst % 16 + 1, cmbnLast % 16 + 1);
        else if (write && viewVoice >= 0) put (d.line2, kInstName[viewVoice]);
        else if (write) put (d.line2, "ALL");
        else std::snprintf (d.line2, 16, "LEN %d", (int) p.length);
    }
    if (d.train && ! song && queued < 0) { if (keyVoice >= 0 || viewVoice >= 0) put (d.line2, kInstName[keyVoice >= 0 ? keyVoice : viewVoice]); else put (d.line2, "TRAIN"); }
    if (basicArmed) put (d.line2, write ? "VIEW" : (cmbnPick >= 0 ? "CMBN-" : "BASIC"));
    if (barSelArmed) { put (d.line1, "SELECT"); if (barDigits > 0) barText (d.line2, barDigits - 1); else put (d.line2, "BAR"); }
    if (d.lockMode && msgSamples <= 0 && ! basicArmed && ! barSelArmed) put (d.line2, lockMode == 2 ? "LIVE" : "LOCK");
    if (funcArmed) put (d.line2, "FUNC");
    if (eraseArmed) put (d.line2, "ERASE");
}

juce::MemoryBlock Sequencer::save() const
{
    juce::MemoryOutputStream o;
    o.writeInt (0x44373753);   // "D77S"
    o.writeInt (3);
    for (const auto& p : patterns)
    {
        o.writeByte ((char) p.length); o.writeByte ((char) p.res);
        for (auto x : p.inst) o.writeInt ((int) x);
        o.writeInt ((int) p.accent);
        int count = 0;   // the locks, as (step, knob, value)
        for (const auto& st : p.locks) for (auto v : st) if (v != kNoLock) ++count;
        o.writeShort ((short) count);
        for (int si = 0; si < kMaxSteps; ++si)
            for (int kk = 0; kk < kLockKnobs; ++kk)
                if (p.locks[(size_t) si][(size_t) kk] != kNoLock)
                { o.writeByte ((char) si); o.writeByte ((char) kk); o.writeByte ((char) p.locks[(size_t) si][(size_t) kk]); }
    }
    for (const auto& c : chains)
    {
        o.writeByte ((char) c.count); o.write (c.pat.data(), c.pat.size());
        o.writeByte ((char) c.repStart); o.writeByte ((char) c.repEnd); o.writeByte ((char) c.repCount);
        o.writeBool (c.fine); o.writeBool (c.closed);
    }
    o.writeBool (tomFlam);
    o.writeByte ((char) group); o.writeByte ((char) number);
    return o.getMemoryBlock();
}

void Sequencer::load (const void* data, size_t size)
{
    juce::MemoryInputStream in (data, size, false);
    if (in.readInt() != 0x44373753) return;
    const int version = in.readInt();
    if (version < 1 || version > 3) return;
    for (auto& p : patterns)
    {
        p.length = (uint8_t) juce::jlimit (4, 32, (int) (uint8_t) in.readByte());
        p.res = (uint8_t) ((uint8_t) in.readByte() & 3);
        for (auto& x : p.inst) x = (uint32_t) in.readInt();
        p.accent = (uint32_t) in.readInt();
        for (auto& st : p.locks) st.fill (kNoLock);
        if (version >= 3)
        {
            const int count = (int) (uint16_t) in.readShort();
            for (int c = 0; c < count; ++c)
            {
                const int si = (uint8_t) in.readByte(), kk = (uint8_t) in.readByte(); const uint8_t v = (uint8_t) in.readByte();
                if (si < kMaxSteps && kk < kLockKnobs) p.locks[(size_t) si][(size_t) kk] = v;
            }
        }
    }
    for (int i = 0; i < (version == 1 ? 2 : kSongs); ++i)   // version 1 had two chains: they become songs A1 and A2
    {
        Chain& c = chains[(size_t) i];
        c.count = (uint8_t) juce::jmin (kChainLen, (int) (uint8_t) in.readByte());
        in.read (c.pat.data(), (int) c.pat.size());
        for (auto& x : c.pat) x = (uint8_t) juce::jmin ((int) x, kPatterns - 1);
        if (version >= 2)
        {
            c.repStart = (int8_t) in.readByte(); c.repEnd = (int8_t) in.readByte();
            c.repCount = (uint8_t) juce::jlimit (1, 9, (int) in.readByte());
            c.fine = in.readBool(); c.closed = in.readBool();
        }
    }
    tomFlam = in.readBool();
    group = juce::jlimit (0, 2, (int) in.readByte()); number = juce::jlimit (0, 15, (int) in.readByte());
    songSel = -1; cmbnFirst = -1; cursor = 0; barSel = 0;
    resetToStart();
}
} // namespace kpr77
