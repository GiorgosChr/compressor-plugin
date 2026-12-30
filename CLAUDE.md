# Compressor (compressor-plugin)

Compressor with eight characters, lookahead and sidechain filtering. One of nine plugins built on [plugin-core](https://github.com/GiorgosChr/plugin-core); the collection, development guides and Claude Code skills are in [plugins](https://github.com/GiorgosChr/plugins).

Keep this file, `docs/manual.md` and `docs/dsp.md` in step with the code. `docs/test-results.md`, `docs/parameters.md` and `docs/screenshot.png` are generated; never edit them by hand.

## Architecture

| File | Contents |
|---|---|
| `source/Processor.h`, `.cpp` | style table, parameters, presets, signal flow |
| `source/Editor.h`, `.cpp` | history, transfer curve, controls |
| `tests/Tests.cpp` | Plugin-specific measurements, screenshot settings, list of transparent settings |
| `CMakeLists.txt` | One `pc_add_plugin` call |
| `libs/plugin-core` | Submodule: DSP, `PluginBase`, UI kit, test harness, `pc_add_plugin` |
| `libs/JUCE` | Submodule, pinned to 9.0.7 |

`Processor` derives from `pc::PluginBase` and overrides `prepare`, `clear`, `render`, `latency`, `maxLatency` and `createEditor`. The base class handles buses, state, presets, undo, A/B, bypass, metering and the 64-sample grid. `render()` works in place on at most 64 samples of 64-bit audio.

The plugin has an optional stereo sidechain bus; `render()` receives it as the second argument, or null when the host leaves it unconnected.

Parameters are declared in `layout()` at the top of `Processor.cpp` and read through `pc::ParamRef`. **IDs and choice orders are part of saved projects: append, never rename or reorder.** The plugin code `Comp` and manufacturer code `Gchr` must not change either.

`Editor` derives from `pc::EditorBase`. Its constructor must call `open()` as the last statement.

## DSP

### Signal flow

`key (main or external) -> low/high cut -> lookahead offset -> detector -> curve -> ballistics -> gain`

The audio path has only a delay (when lookahead is on) and one multiplication, inside optional 2x/4x oversampling.

### Detector, curve, ballistics

- Peak detection with an adjustable fall, or RMS (calibrated so that a sine reads its peak, which keeps the threshold meaning the same in every style).
- Static curve with quadratic soft knee after Giannoulis, Massberg and Reiss, *Digital Dynamic Range Compressor Design*, JAES 60(6), 2012.
- Smoothing of the gain in decibels. Attack and release are the times to cover 63 % of the way.
- Hold bridges the crests of low notes. In Clean it is at least 12 ms, which is what keeps a 50 Hz tone free of distortion.

### Feedback styles

Here the detector sees the *output*. The static curve is rewritten as a function of the output level, using the exact inverse including the knee, so the loop settles precisely where the feed-forward curve would. Attack and release are scaled by the loop gain so that the knobs keep their meaning.

### Automatic release

A second, slow envelope is charged only by sustained reduction and takes over the release when it is the deeper one. Short peaks recover at the set release, long passages about six times slower.

## Technical decisions

- Mix is applied inside the gain, `1 + mix (g - 1)`, so dry and wet can never be out of phase.
- Lookahead latency is fixed at 20 ms when on, so moving the knob never changes the plugin delay.
- The oversampler is linear-phase with whole-sample latency.
- Nothing from ZL-Audio's (A)GPL code is reused, so that this source can be MIT.

## Dependencies

JUCE 9.0.7 (AGPLv3 or commercial) and plugin-core (MIT, includes the Inter typeface under OFL 1.1). See `THIRD_PARTY.md`.

## Build

```sh
git submodule update --init            # not --recursive
cmake -B build && cmake --build build --config Release --parallel
```

When the plugin is part of the `plugins` workspace, that build supplies JUCE and plugin-core, and the submodules here stay empty.

## Testing

```sh
./build/compressor-plugin-tests                       # all cases, each in its own process; CPU cases last, alone
./build/compressor-plugin-tests --filter=CPU          # cases whose name contains the text
./build/compressor-plugin-tests --no-timing           # on shared machines: CPU figures without limits
./build/compressor-plugin-tests --report=docs/test-results.md
./build/compressor-plugin-tests --parameters=docs/parameters.md
./build/compressor-plugin-tests --screenshot=docs/screenshot.png
PC_RECORDINGS=~/some/audio ./build/compressor-plugin-tests     # adds real recordings, every preset
```

A failing measurement is a bug until proven otherwise: fix the code, or show that the expectation was wrong and write down why. Do not widen a limit to make a test pass.

## Actual results

2026-12-30, Apple Silicon, macOS: **127 of 127 checks passed**. pluginval 1.0.4 (VST3, strictness 10) and `auval -strict` (AU) passed. Selected figures; the full list is in `docs/test-results.md`:

| Measurement | Result |
|---|---|
| Clean, ratio 20:1: largest deviation, five levels | 7.90e-14 dB |
| Classic, ratio 4:1: largest deviation, five levels | 0.085 dB |
| 48 kHz, attack 10 ms: time to 63 % | 9.979 ms |
| 48 kHz, attack 10 ms: release to 37 % (200 ms x 0.7 for Punch, plus detector fall) | 140.500 ms |
| Clean, about 13 dB reduction, 50 Hz: THD+N | -123.428 dB |
| 4x: everything but the tone | -65.9 dB |
| default settings, stereo, 48 kHz: share of one core | 0.162 % |
| default settings, stereo, 192 kHz: share of one core | 0.607 % |

## Known issues

- Oversampling reduces but does not remove aliasing at extreme settings; see "Oversampling reduces aliasing" in the results.
- Binaries are not signed or notarised.

## Development history

- 1.0.0 (December 2026): first version.

## Future tasks

- Mid/side operation
- Per-style harmonic colour
