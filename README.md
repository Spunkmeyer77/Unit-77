# Diode 77

KPR-77-style programmable rhythm composer by **Transistor Labs**: AU / VST3 / LV2 / Standalone for macOS, Windows and Linux.
The eight instruments run live from circuit models of the original voice boards, tuned against a real KPR-77.

**Current version: 0.1.0, engine preview.** The sounds, played from MIDI notes (General MIDI drum map) or test pads, with the
seven level faders and the SOUND page (26 sound parameters). The KPR-77 panel and its LCD sequencer come next.

- Manual: [`docs/Diode77-Manual.pdf`](docs/Diode77-Manual.pdf)
- Update history: [`docs/Diode77-History.pdf`](docs/Diode77-History.pdf)
- Installers: see [Releases](../../releases)

## Building

CMake 3.22+ and a C++17 compiler; JUCE 8 is downloaded automatically.

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

GitHub Actions builds only when the workflow is started by hand (or a `v*` tag is pushed) and then publishes the release
with the installers, the manual and the update history. `tools/make_docs.py` makes the PDFs, `tools/engine_render.cpp`
renders single hits for checks, `tools/netgen/` turns the voice netlists into `Source/dsp/KprNetlists.h`.

## Licence

GNU AGPLv3: the circuit engine in `engine/core` is the Lemus engine (see `engine/README.md`). Korg and KPR-77 are trademarks
of their owner; Diode 77 is not affiliated with Korg.
