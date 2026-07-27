# Dynamic Velvet Decorrelator

Dynamic Velvet Decorrelator is a small, deterministic VST3 audio effect that
applies an independent sparse velvet-noise FIR to every channel. It renews the
filters with an equal-power transition instead of replacing an impulse response
abruptly.

The plug-in is an effect: it decorrelates input audio. It does not generate or
add a continuous noise signal.

## Parameters

- **Mode** — static or continuously evolving kernels
- **Amount** — dry/wet amount
- **Time Spread** — sparse FIR duration
- **Density** — average impulses per second
- **Evolution** — time between kernel transitions
- **Transition** — crossfade duration
- **Decay** — gain at the end of the sparse FIR
- **Variation** — deterministic seed stored with the project

The default 48 kHz kernel is about 27.6 ms long and contains 30 impulses,
matching the useful operating region described by:

- B. Alary, A. Politis, and V. Välimäki, “Velvet-Noise Decorrelator,” DAFx-17.
- S. J. Schlecht, B. Alary, V. Välimäki, and E. A. P. Habets,
  “Optimized Velvet-Noise Decorrelator,” DAFx-18.

This implementation was written independently. It does not contain impulse
responses or source code copied from Equalizer APO.

## Build

The VST3 SDK 3.8 is fetched from Steinberg's MIT-licensed repository at the
pinned `v3.8.0_build_66` tag.

```powershell
cmake -S . -B build -A x64 -DSMTG_CREATE_PLUGIN_LINK=0
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Build only the portable DSP and tests:

```powershell
cmake -S . -B build -DVND_BUILD_VST3=OFF
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## License

MIT. Steinberg's VST3 SDK is separately licensed under MIT; its copyright and
license notices are retained by the fetched SDK.
