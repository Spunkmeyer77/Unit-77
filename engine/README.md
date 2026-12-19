# Diode 77 circuit engine

The Diode 77 voices run sample by sample from their netlists in `netlists/` (one per KPR-77 instrument, transcribed
from the KLM-415 / KLM-416 voice boards and calibrated against a real KPR-77). The solver in `core/` is the Lemus
circuit engine, upstream source by Lemus, commit `900ce8d7fc64aa569b2ec698928a93d048afea10`
(https://github.com/lemus-dev/lemus), GNU AGPLv3 (see `LICENSE`), the same extract Diode 808 uses.

| Path | Contents |
| --- | --- |
| core/circuit.h, circuit.cpp | Netlist parser and circuit solver (unmodified) |
| core/oversampler.h, oversampler.cpp | Decimators (unmodified) |
| netlists/*.cir | The KPR-77 voice circuits (Transistor Labs) |

## Modification notice

Transistor Labs, 2026-12-19: the Lemus files above are used unmodified; the KPR-77 netlists, the engine wrapper
(`Source/dsp/KprEngine.*`) and the tools in `tools/netgen` are new. `tools/netgen/make_netlists_h.py` embeds the
netlists into the plug-in.
