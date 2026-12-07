<picture>
  <source media="(prefers-color-scheme: dark)" srcset="branding/logo-horizontal.svg">
  <img src="branding/logo-black.svg" alt="Stolen Fire" width="420">
</picture>

# STOLEN FIRE · EMBER

[![CI](https://github.com/StolenFirehq/Ember/actions/workflows/ci.yml/badge.svg)](https://github.com/StolenFirehq/Ember/actions/workflows/ci.yml)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)

**Free plugins don't have to be ugly.**

> Fire belongs to everyone.
> Making music shouldn't depend on what you can afford.
> AI has made building tools faster and cheaper than ever, so great tools should finally become free or affordable for everyone.
> Every Stolen Fire plugin is free, open source, and designed with the same care as a premium product.
> Take the fire. Make something.

Stolen Fire is an open-source audio plugin studio. Prometheus stole fire from the gods and gave it to humans. We do the same with sound.

![Ember](docs/screenshot.png)

![Ember in Glow mode](docs/screenshot-glow.png)

## Ember

An everyday saturator for guitars, bass, drums, vocals and buses. From subtle warmth to full burn.

- Three shaper modes, each with its own shape: ● **Glow** (soft, tube-like, even harmonics), ◼ **Burn** (tape-style soft clip with a gentle top-end rolloff), ▲ **Blaze** (hard diode-style clip, odd harmonics).
- 1x / 2x / 4x / 8x oversampling, latency reported to the host.
- Tilt EQ around 800 Hz, applied before the shaper and undone after it, so Tone shapes *what* distorts.
- Latency-compensated dry/wet mix for parallel saturation.
- Auto Gain keeps loudness steady while you push Heat.
- **Heat Shape** visualizer: a circle (clean sound) that morphs toward a triangle (fire) as Heat rises, driven by the audio.
- VST3, CLAP, AU (macOS) and Standalone. Mono and stereo. 44.1–192 kHz.

Signal flow: Input → tilt pre-emphasis → oversampled waveshaper → tilt de-emphasis → DC blocker → mix → output.
The DSP is documented in [docs/DSP.md](docs/DSP.md).

### Parameters

| Parameter | Range | Default | What it does |
|---|---|---|---|
| Input | -24 to +24 dB | 0 dB | Gain before the shaper |
| Heat | 0–100 % | 25 % | Drive into the shaper, 0 to +36 dB |
| Mode | Glow / Burn / Blaze | Glow | Shaper character |
| Tone | -100 to +100 | 0 | Tilt EQ around 800 Hz: negative is darker, positive is brighter |
| Mix | 0–100 % | 100 % | Dry/wet blend |
| Output | -24 to +24 dB | 0 dB | Final gain |
| Auto Gain | on / off | on | Compensates the level change from Heat |
| Quality | 1x / 2x / 4x / 8x | 4x | Oversampling factor |

All parameters are automatable and smoothed.

### Presets

| Preset | Mode | Heat | For |
|---|---|---|---|
| Candlelight | Glow | 15 % | Barely-there warmth on anything |
| Warm Bus | Glow | 30 % | Glue on a mix or group bus |
| Bass Coal | Burn | 45 % | Dark, thick bass |
| Vocal Ember | Glow | 30 %, 60 % mix | Presence and density on vocals |
| Drum Burn | Burn | 65 %, 45 % mix | Parallel crunch on drums |
| Guitar Blaze | Blaze | 75 % | Hard-clipped guitar grit |
| Wildfire | Blaze | 100 %, 8x | Everything on fire |

## Brand

Everything is built from three shapes: the **triangle** is fire, the **circle** is sound, the **line** is time and signal.
The logo is *the stolen fragment*: an outlined fire triangle with its tip cut off and lifted away, solid and burning.
Every plugin glyph carries that same fragment.

All assets are vector and live in [`branding/`](branding): mark, horizontal lockup, one-colour white and black, a heavier-stroke mark for 16 px, and the Ember glyph.

![Brand assets](branding/preview.png)

## Install

Download the zip for your OS from [Releases](https://github.com/StolenFirehq/Ember/releases) and copy the plugin into the folder below.

**macOS**

| Format | Folder |
|---|---|
| VST3 | `~/Library/Audio/Plug-Ins/VST3` |
| AU | `~/Library/Audio/Plug-Ins/Components` |
| CLAP | `~/Library/Audio/Plug-Ins/CLAP` |

Builds are universal (Apple Silicon and Intel) but not notarized. If macOS refuses to load them, clear the quarantine flag:

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Ember.vst3
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Ember.component
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/CLAP/Ember.clap
```

**Windows**

| Format | Folder |
|---|---|
| VST3 | `C:\Program Files\Common Files\VST3` |
| CLAP | `C:\Program Files\Common Files\CLAP` |

**Linux**

| Format | Folder |
|---|---|
| VST3 | `~/.vst3` |
| CLAP | `~/.clap` |

Rescan plugins in your DAW after copying.

## Build from source

Requirements: CMake 3.24+, a C++20 compiler (Xcode, Visual Studio 2022, GCC or Clang), Git. JUCE, clap-juce-extensions and Catch2 are fetched automatically.

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release
```

Built plugins land in `build/plugins/Ember/Ember_artefacts/Release/`.

On macOS, add `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"` for a universal binary.

On Debian/Ubuntu, install JUCE's dependencies first:

```sh
sudo apt-get install libasound2-dev libjack-jackd2-dev ladspa-sdk libcurl4-openssl-dev \
  libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev \
  libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libwebkit2gtk-4.1-dev \
  libglu1-mesa-dev mesa-common-dev
```

See [CONTRIBUTING.md](CONTRIBUTING.md) for tests, pluginval and code rules.

## Repo layout

```
shared/StolenFireUI   LookAndFeel, fonts, colours, visualizer base, preset browser
plugins/Ember         Ember plugin: Source/, Tests/, Presets/
docs/                 DSP notes, screenshots
branding/             Logo, lockups and plugin glyphs (SVG)
```

Every Stolen Fire plugin lives in `plugins/` and reuses `shared/StolenFireUI`.

## The lineup

Every plugin is a fragment of the stolen fire.

| Plugin | Type | Status |
|---|---|---|
| **Ember** | Saturator | 0.1.0 |
| Flint | Compressor | Planned |
| Smoke | Reverb | Planned |
| Afterglow | Delay | Planned |
| Spark | Transient shaper | Planned |
| Ash | Lo-fi | Planned |
| Wildfire | Glitch | Planned |

## License

Ember is free software under the [GNU General Public License v3.0](LICENSE).

- JUCE is used under its GPLv3 licensing option.
- Space Grotesk, Inter and JetBrains Mono are licensed under the SIL Open Font License 1.1.
- VST is a registered trademark of Steinberg Media Technologies GmbH.
