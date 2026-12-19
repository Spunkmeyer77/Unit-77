// Diode 77 sound engine - Transistor Labs. See KprEngine.h.
#include "KprEngine.h"
#include "KprNetlists.h"
#include "circuit.h"
#include "oversampler.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace kpr77
{
using tr808::circuit::Circuit;
using tr808::circuit::Netlist;

namespace
{
constexpr double kPi = 3.14159265358979323846;
// the six metal square oscillators (measured from a KPR-77: 3607 4107 5057 9619 12480 13636 Hz)
constexpr double kMetalHz[6] = { 3607, 4107, 5057, 9619, 12480, 13636 };

// knob 0..1 (0.5 = calibrated) -> multiplier spanning 1/range .. range, exponentially
inline double span (float k, double range) { return std::pow (range, 2.0 * (double) k - 1.0); }

// output scaling per voice: volts at the voice's output -> full-scale-ish at fader 1 (measured with
// tools/engine_render at the calibrated settings, unaccented, so that every voice peaks near -6 dBFS)
// the tail filter (900 Hz band-pass, Q 1, then a 300 Hz high-pass) turns unit white noise into noise of RMS
// 0.2428 at 44.1 kHz, falling with the square root of the rate; tailNorm brings it back to unit RMS
constexpr float kVoltsToDigital[kNumVoices] = { 0.137f, 0.117f, 0.274f, 0.247f, 0.93f, 0.33f, 0.33f, 16.7f, 1.0f };

// RBJ biquad (direct form I), for the clap's reverb tail colour
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    void bandpass (double fc, double q, double fs)
    {
        const double w = 2 * kPi * fc / fs, al = std::sin (w) / (2 * q), a0 = 1 + al;
        b0 = al / a0; b1 = 0; b2 = -al / a0; a1 = -2 * std::cos (w) / a0; a2 = (1 - al) / a0;
    }
    void highpass (double fc, double q, double fs)
    {
        const double w = 2 * kPi * fc / fs, al = std::sin (w) / (2 * q), c = std::cos (w), a0 = 1 + al;
        b0 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; b2 = (1 + c) / 2 / a0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
    }
    float process (float x)
    {
        const double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
        x2 = x1; x1 = x; y2 = y1; y1 = y;
        return (float) y;
    }
    void reset() { x1 = x2 = y1 = y2 = 0; }
};
} // namespace

struct Engine::VoiceState
{
    Voice id = BD;
    std::unique_ptr<Circuit> circuit;
    std::unique_ptr<tr808::Decimator> dec;
    int iTrig = -1, iWn = -1, iClosed = -1, iSq[6] { -1, -1, -1, -1, -1, -1 };
    double trigAmp = 15;       // calibrated trigger height for this voice
    double noiseRms = 0;       // calibrated white-noise level fed to the circuit
    double age = 1e9;          // seconds since the last trigger (at the circuit rate)
    double hitAmp = 15;        // this hit's trigger height (accent included)
    double activeFor = 1.0;    // seconds a hit keeps the circuit running
    double closedV = 0;        // hi-hat: Q5 drive (closed = 4.5 V, open = 0)
    float held = 0; int holdLeft = 0, holdN = 2;
    std::vector<float> os;     // oversampled block
    double dc = 0;             // output offset (the circuit's resting output), tracked while idle
    // clap reverb tail and cymbal envelope state (host rate)
    Biquad tailBp, tailHp;
    double hostAge = 1e9;
    float level = 1;           // accent/level scale applied after the circuit (metronome, clap tail)
    double burstSq = 0; int burstN = 0;   // clap: the burst's level over its first 60 ms
    double peak = 0, ms = 0, fade = 1;     // end-of-hit detection and fade-out
    bool fading = false;
    bool running = false;
};

Engine::Engine() = default;
Engine::~Engine() = default;

void Engine::prepare (double sampleRate)
{
    hostRate = sampleRate;
    tailNorm = (float) (4.119 * std::sqrt (sampleRate / 44100.0));
    factor = sampleRate >= 176000 ? 1 : sampleRate >= 88000 ? 2 : 4;
    rate = hostRate * factor;
    const int stages = factor == 4 ? 2 : factor == 2 ? 1 : 0;

    const char* texts[kNumVoices] = { netlists::bd, netlists::sd, netlists::lt, netlists::ht, netlists::cp,
                                      netlists::hh, nullptr, netlists::cy, nullptr };
    //                               BD    SD    LT   HT   CP    CH    OH CY    MT
    const double trig[kNumVoices]  { 15,   15,   4.5, 3.0, 15,   15,   15, 15,   0 };
    const double noise[kNumVoices] { 0,    0.07, 0,   0,   0.35, 0.3,  0.3, 0.2, 0 };
    const double active[kNumVoices]{ 0.8,  0.6,  1.0, 1.0, 0.8,  0.7,  1.6, 1.8,  0.1 };

    for (int v = 0; v < kNumVoices; ++v)
    {
        auto vs = std::make_unique<VoiceState>();
        vs->id = (Voice) v;
        vs->trigAmp = trig[v]; vs->noiseRms = noise[v]; vs->activeFor = active[v];
        vs->holdN = std::max (1, (int) std::lround (rate * 10e-6));   // noise steps of 10 us, as calibrated
        if (texts[v] != nullptr)
        {
            Netlist net = Netlist::parse (texts[v]);
            vs->circuit = std::make_unique<Circuit> (net);
            vs->circuit->setName (std::string ("kpr77 voice ") + std::to_string (v));
            vs->circuit->setRate (rate);
            vs->iTrig = net.input ("trig"); vs->iWn = net.input ("wn"); vs->iClosed = net.input ("closed");
            for (int k = 0; k < 6; ++k) vs->iSq[k] = net.input ("s" + std::to_string (k + 1));
            vs->circuit->solveDc();
            vs->dec = std::make_unique<tr808::Decimator>();
            vs->dec->setStages (stages);
        }
        vs->tailBp.bandpass (900, 1.0, hostRate);
        vs->tailHp.highpass (300, 0.7071, hostRate);
        voices[(size_t) v] = std::move (vs);
    }
    // buffers for blocks up to 8192 samples, so render never allocates on the audio thread
    tmp.assign (8192, 0.0f);
    for (auto& b : metalBuf) b.assign ((size_t) (8192 * factor), 0.0f);
    for (auto& v : voices) v->os.assign ((size_t) (8192 * factor), 0.0f);
    paramsDirty = true;
    applyParams();
}

void Engine::setParams (const Params& p) { want = p; paramsDirty = true; }

void Engine::applyParams()
{
    if (! paramsDirty) return;
    paramsDirty = false;
    applied = want;
    const auto& k = applied.knob;
    auto set = [] (VoiceState* v, const char* el, double val) { if (v && v->circuit) v->circuit->setValue (el, val); };

    // BD: tune = R37 (pitch ~ 1/sqrt), decay = R24 (Q), attack = C9 (the click's low-pass)
    set (voices[BD].get(), "R37", 1550.0 * span (1.0f - k[BdTune], 4.0));
    set (voices[BD].get(), "R24", 390e3 * span (k[BdDecay], 3.0));
    set (voices[BD].get(), "C9", 4.7e-9 * span (1.0f - k[BdAttack], 8.0));
    // SD: tune = R210, decay = R177 (body ring), snappy = noise level (at trigger), snappy decay = C108
    set (voices[SD].get(), "R210", 700.0 * span (1.0f - k[SdTune], 4.0));
    set (voices[SD].get(), "R177", 1e6 * span (k[SdDecay], 3.0));
    set (voices[SD].get(), "C108", 33e-9 * span (k[SdSnappyDecay], 3.0));
    // toms: tune = RG (the VR7 / VR1 trimmer), decay = R175, bend = R208 (lower = more pitch fall)
    set (voices[LT].get(), "RG", 395.0 * span (1.0f - k[LtTune], 4.0));
    set (voices[LT].get(), "R175", 2.2e6 * span (k[LtDecay], 3.0));
    set (voices[LT].get(), "R208", 1e6 * span (1.0f - k[LtBend], 4.0));
    set (voices[HT].get(), "RG", 253.0 * span (1.0f - k[HtTune], 4.0));
    set (voices[HT].get(), "R175", 3.3e6 * span (k[HtDecay], 3.0));
    set (voices[HT].get(), "R208", 1.3e6 * span (1.0f - k[HtBend], 4.0));
    // clap: tone = R42 (band-pass), decay = C26 (burst length); reverb is the tail generator below
    set (voices[CP].get(), "R42", 2200.0 * span (1.0f - k[CpTone], 4.0));
    set (voices[CP].get(), "C26", 15e-9 * span (k[CpDecay], 3.0));
    // hats share one circuit: decay R63 (closed) / R61 (open); tone is set at the trigger (below)
    set (voices[CH].get(), "R63", 100e3 * span (k[ChDecay], 4.0));
    set (voices[CH].get(), "R61", 680e3 * span (k[OhDecay], 3.0));
    // cymbal: tone = balance between the 3.5 kHz (A) and 7.8 kHz (B) channels
    set (voices[CY].get(), "R71", 33333.0 * span (1.0f - k[CyTone], 4.0));
}

void Engine::trigger (Voice v, bool accent)
{
    if (v == OH || v == CH)
    {
        // one hi-hat circuit, like the KPR-77: the closed hat chokes the open one and vice versa
        auto& h = *voices[CH];
        h.closedV = v == CH ? 4.5 : 0.0;
        const double tone = applied.knob[v == CH ? ChTone : OhTone];
        h.circuit->setValue ("C12", 1.5e-9 * span (1.0f - (float) tone, 3.0));
        h.circuit->setValue ("C13", 1.5e-9 * span (1.0f - (float) tone, 3.0));
        h.circuit->setValue ("C10", 2.2e-9 * span (1.0f - (float) tone, 3.0));
        h.circuit->setValue ("C11", 2.2e-9 * span (1.0f - (float) tone, 3.0));
        h.activeFor = v == CH ? 0.8 : 1.8;
        v = CH;
    }
    if (! applied.clapAndCymbal)
    {
        // the KPR-77's CYM/CLPS slot: the clap and the cymbal share it, the newer one takes over
        if (v == CP) voices[CY]->running = false;
        if (v == CY) voices[CP]->running = false;
    }
    auto& s = *voices[(size_t) v];
    // accent: the ACCENT fader sets how much harder accented hits are (0.8 = calibrated), the knob trims it
    const double acc = accent ? 1.0 + 0.6 * span (applied.knob[AccentAmount], 2.0) * (applied.fader[FAccent] / 0.8) : 1.0;
    s.hitAmp = s.trigAmp * acc;
    s.level = (float) acc;
    s.age = 0; s.hostAge = 0; s.burstSq = 0; s.burstN = 0;
    s.peak = 0; s.ms = 0; s.fade = 1; s.fading = false;
    s.running = true;
    if (v == SD)   // snappy: the noise reaching Q21
        s.noiseRms = 0.07 * span (applied.knob[SdSnappy], 4.0);
}

float Engine::voiceGain (Voice v) const
{
    const auto& f = applied.fader;
    float g = 1;
    switch (v)
    {
        case BD: g = f[FBD]; break;
        case SD: g = f[FSD]; break;
        case LT: case HT: g = f[FTom]; break;
        case CH: case OH: g = f[FHH]; break;
        case CP: case CY: g = f[FCymClp]; break;
        case MT: g = f[FMetronome]; break;
        default: break;
    }
    return g * g;   // the faders' audio taper
}

void Engine::runVoice (VoiceState& s, float* out, int n)
{
    const int k = factor;
    if ((int) s.os.size() < n * k) s.os.resize ((size_t) (n * k));
    const double dt = 1.0 / rate, hostDt = 1.0 / hostRate;

    if (s.id == MT)
    {
        // metronome click: a short decaying ping
        for (int i = 0; i < n; ++i, s.hostAge += hostDt)
            out[i] = s.hostAge < 0.08 ? (float) (0.4 * s.level * std::sin (2 * kPi * 2400 * s.hostAge) * std::exp (-s.hostAge / 0.012)) : 0.0f;
        if (s.hostAge > 0.1) s.running = false;
        return;
    }

    Circuit& c = *s.circuit;
    if (s.iClosed >= 0) c.setInput (s.iClosed, s.closedV);
    for (int i = 0; i < n * k; ++i)
    {
        const double u = s.age;
        double v = 0;   // the KPR-77 trigger: 45 % step, ramp to full in 1.2 ms, hold to 4.5 ms, fall
        if (u < 4.515e-3)
            v = u < 15e-6 ? s.hitAmp * 0.45 * u / 15e-6
              : u < 1.215e-3 ? s.hitAmp * (0.45 + 0.55 * (u - 15e-6) / 1.2e-3)
              : u < 4.5e-3 ? s.hitAmp : s.hitAmp * (4.515e-3 - u) / 15e-6;
        if (s.iTrig >= 0) c.setInput (s.iTrig, v);
        if (s.iWn >= 0)
        {
            if (s.holdLeft-- <= 0) { s.held = gauss (rng) * (float) s.noiseRms; s.holdLeft = s.holdN - 1; }
            c.setInput (s.iWn, s.held);
        }
        if (s.iSq[0] >= 0)
            for (int q = 0; q < 6; ++q)
                c.setInput (s.iSq[q], metalBuf[(size_t) q][(size_t) i]);
        c.step();
        s.os[(size_t) i] = (float) c.output (0);
        s.age += dt;
    }
    for (int i = 0; i < n; ++i)
        out[i] = s.dec->process (s.os.data() + (size_t) i * (size_t) k);

    // per-voice output stage: remove the resting offset, invert (the KPR-77 mixer inverts), scale
    const float g = kVoltsToDigital[s.id];
    for (int i = 0; i < n; ++i)
    {
        const double x = out[i];
        if (s.age > 0.3) s.dc += 0.0005 * (x - s.dc);   // follow slow drift once the hit has settled
        out[i] = (float) (-(x - s.dc) * g);
    }

    if (s.id == CP)
    {
        // the clap: the burst (circuit) fades out from 100 to 180 ms, the reverb tail (measured from a
        // KPR-77: band-passed noise, 216 ms decay) fades in from 90 to 170 ms
        const double rev = 2.0 * applied.knob[CpReverb];
        const double tau = 0.216 * span (applied.knob[CpReverbDecay], 3.0);
        const double tauB = span (applied.knob[CpDecay], 3.0);
        for (int i = 0; i < n; ++i, s.hostAge += hostDt)
        {
            const double t = s.hostAge;
            const double gOut = t < 0.10 * tauB ? 1.0 : t > 0.18 * tauB ? 0.0 : 0.5 + 0.5 * std::cos (kPi * (t - 0.10 * tauB) / (0.08 * tauB));
            const double fi = t < 0.09 ? 0.0 : t > 0.17 ? 1.0 : 0.5 - 0.5 * std::cos (kPi * (t - 0.09) / 0.08);
            if (t < 0.06) { s.burstSq += (double) out[i] * out[i]; ++s.burstN; }
            const double burstRms = s.burstN > 0 ? std::sqrt (s.burstSq / s.burstN) : 0.0;
            const float nz = s.tailHp.process (s.tailBp.process (gauss (rng))) * tailNorm;
            const double tail = rev * 0.0326 * std::exp (-t / tau) * fi * burstRms;
            out[i] = (float) (out[i] * gOut + nz * tail);
        }
    }
    else if (s.id == CY)
    {
        // the cymbal: the circuit's tone under a two-part decay, hit 77 ms + ring 0.68 s at the knobs' centre
        // (the KPR-77 recording measured 105 ms + 1.1 s; the centre was set shorter by ear in v0.1.1)
        const double th = 0.0769 * span (applied.knob[CyHitDecay], 3.0);
        const double tr = 0.675 * span (applied.knob[CyRingDecay], 3.0);
        for (int i = 0; i < n; ++i, s.hostAge += hostDt)
        {
            const double t = s.hostAge;
            const double env = 0.964 * std::exp (-t / th) + 0.036 * std::exp (-t / tr);
            const double atk = t < 0.0005 ? t / 0.0005 : 1.0;
            out[i] *= (float) (env * atk * s.level);
        }
    }
    else
        s.hostAge += n * hostDt;

    // end of the hit: once its level has fallen far below its peak (the hats' closed gate still leaks a
    // little metal, about 54 dB down), fade out over 30 ms and stop the voice, so nothing hangs on and
    // nothing is cut off abruptly. The time limit is only a safety net, and fades too.
    const double floorDb = (s.id == CH ? -46.0 : -60.0);
    const double thr = std::pow (10.0, floorDb / 20.0);
    const double fadeStep = 1.0 / (0.03 * hostRate);
    const double limit = s.activeFor + (s.id == CY ? 6.0 * span (applied.knob[CyRingDecay], 3.0) : 2.0);
    for (int i = 0; i < n; ++i)
    {
        const double x = out[i];
        s.ms += 0.002 * (x * x - s.ms);                    // ~10 ms mean square
        const double rms = std::sqrt (s.ms);
        if (s.hostAge - (n - i) / hostRate < 0.03) s.peak = std::max (s.peak, rms);   // the hit's peak
        else if (! s.fading && (rms < s.peak * thr || s.age > limit)) s.fading = true;
        if (s.fading) { s.fade = std::max (0.0, s.fade - fadeStep); out[i] = (float) (x * s.fade); }
    }
    if (s.fading && s.fade <= 0.0) s.running = false;
}

void Engine::render (float* mix, float* const* outs, int n)
{
    if (n > 8192)   // longer than the prepared buffers: in pieces
    {
        float* part[kNumVoices];
        for (int off = 0; off < n; off += 8192)
        {
            for (int v = 0; v < kNumVoices; ++v) part[v] = outs != nullptr && outs[v] != nullptr ? outs[v] + off : nullptr;
            render (mix + off, outs != nullptr ? part : nullptr, std::min (8192, n - off));
        }
        return;
    }
    applyParams();
    std::memset (mix, 0, sizeof (float) * (size_t) n);
    if (tmp.size() < (size_t) n) tmp.resize ((size_t) n);
    // the six metal squares for this block at the circuit rate (shared by the hats and the cymbal, like
    // the CMOS oscillator bank); each edge is placed within its sample (less aliasing than a hard step)
    const double metalMul = span (applied.knob[MetalTune], 1.5), dt = 1.0 / rate;
    for (int q = 0; q < 6; ++q)
    {
        auto& b = metalBuf[(size_t) q];
        if (b.size() < (size_t) (n * factor)) b.resize ((size_t) (n * factor));
        const double inc = kMetalHz[q] * metalMul * dt;
        double p = metalPhase[q];
        for (int i = 0; i < n * factor; ++i)
        {
            const double p1 = p + inc;
            double hi;
            if (p1 < 0.5) hi = 1;
            else if (p < 0.5) hi = (0.5 - p) / inc;
            else if (p1 < 1.0) hi = 0;
            else hi = (p1 - 1.0) / inc;
            b[(size_t) i] = (float) (5.0 * hi);
            p = p1 >= 1.0 ? p1 - 1.0 : p1;
        }
        metalPhase[q] = p;
    }
    for (int v = 0; v < kNumVoices; ++v)
    {
        if (v == OH) continue;   // shares the CH circuit
        auto& s = *voices[(size_t) v];
        float* dst = outs != nullptr && outs[v] != nullptr ? outs[v] : tmp.data();
        if (! s.running) { if (outs && outs[v]) std::memset (outs[v], 0, sizeof (float) * (size_t) n); continue; }
        runVoice (s, dst, n);
        const float g = voiceGain ((Voice) v) * applied.volume;
        const bool sep = sepOut[(size_t) v] || (v == CH && sepOut[OH]);
        for (int i = 0; i < n; ++i) { dst[i] *= g; if (! sep) mix[i] += dst[i]; }
    }
}
} // namespace kpr77
