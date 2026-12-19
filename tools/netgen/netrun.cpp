// netrun: runs one engine netlist with the KPR trigger shape, white noise and the six metal squares as inputs,
// writes "t v" lines. Development tool for checking the engine against the ngspice runs.
#include "../../engine/core/circuit.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
using namespace tr808::circuit;
int main(int argc, char** argv)
{
    if (argc < 4) { std::fprintf(stderr, "netrun file.cir rate seconds [trigV] [noiseRms] [closed]\n"); return 1; }
    std::ifstream f(argv[1]); std::stringstream ss; ss << f.rdbuf();
    const double rate = std::atof(argv[2]), secs = std::atof(argv[3]);
    const double tv = argc > 4 ? std::atof(argv[4]) : 15.0, nz = argc > 5 ? std::atof(argv[5]) : 0.0, closed = argc > 6 ? std::atof(argv[6]) : 0.0;
    Netlist net = Netlist::parse(ss.str());
    Circuit c(net); c.setRate(rate);
    const int iTrig = net.input("trig"), iWn = net.input("wn"), iCl = net.input("closed");
    int iS[6]; const double fr[6] = {3607, 4107, 5057, 9619, 12480, 13636};
    for (int k = 0; k < 6; ++k) iS[k] = net.input("s" + std::to_string(k + 1));
    std::mt19937 rng(1); std::normal_distribution<double> nd(0, 1);
    if (iCl >= 0) c.setInput(iCl, closed);
    c.solveDc();
    const long n = long(secs * rate); const double t0 = 0.05; double held = 0; int holdLeft = 0;
    const int holdN = std::max(1, int(std::round(rate * 10e-6)));   // ngspice TRNOISE step: 10 us
    for (long i = 0; i < n; ++i)
    {
        const double t = i / rate, u = t - t0;
        double v = 0;   // trigger: 45 % step, ramp to full in 1.2 ms, hold to 4.5 ms, fall
        if (u >= 0 && u < 4.515e-3) v = u < 15e-6 ? tv * 0.45 * u / 15e-6 : u < 1.215e-3 ? tv * (0.45 + 0.55 * (u - 15e-6) / 1.2e-3) : u < 4.5e-3 ? tv : tv * (4.515e-3 - u) / 15e-6;
        if (iTrig >= 0) c.setInput(iTrig, v);
        if (iWn >= 0) { if (holdLeft-- <= 0) { held = nd(rng) * nz; holdLeft = holdN - 1; } c.setInput(iWn, held); }
        for (int k = 0; k < 6; ++k) if (iS[k] >= 0) c.setInput(iS[k], std::fmod(t * fr[k], 1.0) < 0.5 ? 5.0 : 0.0);
        c.step();
        std::printf("%.8f %.6g\n", t, c.output(0));
    }
}
