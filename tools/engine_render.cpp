// engine_render: plays single hits through the Diode 77 engine (no JUCE) and writes a mono 16-bit WAV per voice,
// for A/B checks against a real KPR-77. Usage: engine_render outdir [rate]
#include "../Source/dsp/KprEngine.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
static void writeWav (const std::string& path, const std::vector<float>& x, int rate)
{
    FILE* f = std::fopen (path.c_str(), "wb"); if (! f) return;
    const int n = (int) x.size(), bytes = n * 2;
    auto w32 = [&] (int v) { std::fwrite (&v, 4, 1, f); }; auto w16 = [&] (short v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); w32 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f); w32 (16); w16 (1); w16 (1);
    w32 (rate); w32 (rate * 2); w16 (2); w16 (16); std::fwrite ("data", 1, 4, f); w32 (bytes);
    for (float v : x) { const float c = std::fmax (-1.0f, std::fmin (1.0f, v)); w16 ((short) std::lrint (c * 32767)); }
    std::fclose (f);
}
int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : ".";
    const int rate = argc > 2 ? std::atoi (argv[2]) : 44100;
    const char* names[] = { "BD", "SD", "LT", "HT", "CP", "CH", "OH", "CY", "MT" };
    const double len[] = { 1.5, 1.5, 1.5, 1.5, 1.5, 1.5, 3.0, 4.0, 0.3 };
    for (int v = 0; v < kpr77::kNumVoices; ++v)
    {
        kpr77::Engine e; e.prepare (rate);
        kpr77::Params p; p.fader.fill (1.0f); p.volume = 1.0f; e.setParams (p);
        std::vector<float> out; const int block = 256; std::vector<float> buf (block);
        const int total = (int) (len[v] * rate), pre = (int) (0.01 * rate);
        bool fired = false; float peak = 0;
        for (int pos = 0; pos < total; pos += block)
        {
            if (! fired && pos >= pre) { e.trigger ((kpr77::Voice) v, false); fired = true; }
            e.render (buf.data(), nullptr, block);
            for (float s : buf) { out.push_back (s); peak = std::fmax (peak, std::fabs (s)); }
        }
        writeWav (dir + "/eng_" + names[v] + ".wav", out, rate);
        std::printf ("%s peak %.3f (%.1f dBFS)\n", names[v], peak, 20 * std::log10 (peak + 1e-9));
    }
}
