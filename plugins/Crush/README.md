# oddly — crush

A lo-fi drive / bitcrusher by **oddly**. VST3, CLAP and Standalone (plus AU on macOS), JUCE 8.
`DESIGN.md` is the binding spec for both this plugin and the web prototype
(`prototype/index.html`); keep the two visually identical.

## Parameters

| id     | range | default | what it does |
|--------|-------|---------|--------------|
| drive  | 0..1  | 0.35    | 0..+30 dB into a tanh soft clipper; from 0.5 up it also crushes (16 → 4 bits, 1x → 16x sample hold) |
| tone   | 0..1  | 0.5     | one-pole tilt: dark (1.2 kHz lowpass) ← flat → bright (+6 dB above ~2 kHz) |
| mix    | 0..1  | 1.0     | equal-power dry/wet |
| bypass | bool  | off     | the power icon; the host bypass parameter; click-free crossfade |

Output is auto-compensated by about −0.5 × the drive gain in dB and is never boosted.

## UI

560 × 420 design px, fixed aspect, resizable 0.75x–2x (the window icon toggles 1x / 1.5x).
Knobs: 200 px drag = full range, Shift = fine, wheel = 1 %, double-click = default.
The mix fader follows the pointer, and clicking the track jumps to that point. The menu icon has
reset all, animations on/off (saved with the plugin state) and about.
The ink blob moves with the smoothed wet output level and gets pixelated edges at high drive.

## Build

From the repo root:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target Crush_VST3 Crush_CLAP Crush_Standalone CrushTests
ctest --test-dir build -R CrushTests
```

Options:
- `ODDLY_DISABLE_AUDIO_DEVICES=ON` builds without ALSA/JACK, for Linux machines without those dev
  headers. The Standalone then has no audio I/O. Keep it OFF for real builds.
- `ODDLY_BUILD_SNAPSHOT=ON` adds `CrushSnapshot <dir>`, which renders the editor offscreen to PNGs
  for checking against `reference.png`. It needs an X display on Linux.

On Linux machines without the Xrandr / Xinerama / Xcursor / Xcomposite dev headers, configure with
`CXXFLAGS="-DJUCE_USE_XRANDR=0 -DJUCE_USE_XINERAMA=0 -DJUCE_USE_XCURSOR=0 -DJUCE_USE_XRENDER=0"`
in the environment on a fresh build dir. This also covers JUCE's `juceaide` helper, which is built
at configure time.

## Code

- `Source/CrushDSP.*`: the DSP core, which has no GUI dependency. It is real-time safe (nothing is
  allocated after `prepare`) and its parameters are smoothed.
- `Source/BlobVisualizer.*`: Catmull-Rom blob through the 19 points from `DESIGN.md`, on a 60 Hz timer.
- `Source/PluginEditor.*`, `Source/PluginProcessor.*`.
- `../../shared/OddlyUI`: shared oddly look and feel, procedural grain, header icons and fonts.
  DM Sans Bold/Medium are static instances cut from the variable DM Sans in google/fonts (SIL OFL,
  see `OFL-DMSans.txt`). JetBrains Mono is reused from `shared/StolenFireUI/Fonts`.
