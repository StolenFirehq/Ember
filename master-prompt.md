# MASTER PROMPT — STOLEN FIRE · Plugin #1: EMBER (Saturator)

Copy everything below the line into Claude Code.

---

## 1. Who we are

**Stolen Fire** is an open-source audio plugin studio.

- **The myth:** Prometheus stole fire from the gods and gave it to humans. We do the same with sound. Premium-quality tools have been locked behind expensive paywalls; we take them and give them to everyone, for free, with the source code.
- **Punchline:** *Free plugins don't have to be ugly.*
- **Manifesto (put this in the README):**
  > Fire belongs to everyone.
  > Making music shouldn't depend on what you can afford.
  > AI has made building tools faster and cheaper than ever, so great tools should finally become free or affordable for everyone.
  > Every Stolen Fire plugin is free, open source, and designed with the same care as a premium product.
  > Take the fire. Make something.

## 2. The vibe (brand design system)

Inspired by the clarity of Valhalla, the boldness of Unfiltered Audio, the living modulation visuals of Cableguys and the coherent minimalism of Sinevibes. The brand stays original and copies none of them.

- **Dark and minimal:** near-black backgrounds, lots of space, no skeuomorphic gear.
- **One fire colour per plugin:** each plugin has its own accent gradient. The whole lineup looks like a family of flames.
- **The sound is visible:** every plugin has a large, animated, central visualizer that glows like embers. This is the "wow" moment.
- **Fire names:** every plugin is a fragment of the stolen fire.
  - Ember (saturator)
  - Flint (compressor)
  - Smoke (reverb)
  - Afterglow (delay)
  - Spark (transient shaper)
  - Ash (lo-fi)
  - Wildfire (glitch)
- **Brand palette:**
  - Background `#0B0B0E`
  - Panel `#16161C`
  - Lines and inactive elements `#2A2A33`
  - Text `#EDEAE4`
  - Secondary text `#8C8A93`
- **EMBER accent gradient:** `#FF4D1A` → `#FFB23F`, with a glow at 25% opacity.
- **Fonts (OFL, embed as BinaryData):**
  - *Space Grotesk* for titles
  - *Inter* for labels
  - *JetBrains Mono* for values
- **Logo:** the word "STOLEN FIRE" set in Space Grotesk, with a small flame glyph drawn in code.

## 3. Plugin #1: EMBER (Saturator)

### Purpose
An everyday saturator for guitars, bass, drums, vocals and buses. It goes from subtle warmth to full burn.

### Signal flow
Input → tilt pre-emphasis → oversampled waveshaper (Heat mode) → tilt de-emphasis → DC blocker → mix → output, with optional auto-gain.

### Parameters (all automatable and smoothed)
| Name | Range | Default | Notes |
|---|---|---|---|
| Input | -24 to +24 dB | 0 | |
| Heat (Drive) | 0–100 % | 25 % | Maps to 0 to +36 dB into the shaper |
| Mode | Glow / Burn / Blaze | Glow | **Glow**: soft, tube-like asymmetric tanh, even harmonics. **Burn**: tape-style soft clip with a gentle high-frequency rolloff. **Blaze**: hard diode-style clip, more odd harmonics |
| Tone | -100 to +100 | 0 | Tilt EQ around 800 Hz |
| Mix | 0–100 % | 100 % | Latency-compensated |
| Output | -24 to +24 dB | 0 | |
| Auto Gain | on/off | on | |
| Quality | 1x / 2x / 4x / 8x oversampling | 4x | Report latency to the host |

### Tech
- **JUCE 8 with CMake.** License the project **GPLv3**.
- Formats: **VST3 and CLAP** (via `clap-juce-extensions`), plus **AU** on macOS, plus Standalone.
- Mono and stereo support.
- Use `AudioProcessorValueTreeState` for parameters, with state save and restore.
- Keep the audio thread real-time safe: no allocations, no locks, and denormal protection.
- Support 44.1–192 kHz.
- Put the DSP in its own class (`EmberSaturator`) with Catch2 tests:
  - null test at Heat 0 and Mix 0
  - THD sanity check
  - no NaNs or infs
- Add GitHub Actions CI for Windows, macOS (universal binary) and Linux, running **pluginval** at strictness 10. Attach the build artifacts to GitHub Releases.
- Repo layout:

  ```
  /shared/StolenFireUI   (LookAndFeel, fonts, colours, visualizer base, preset browser)
  /plugins/Ember
  ```

  Every future plugin reuses the shared code.
- Presets:
  - **Candlelight** (subtle)
  - **Warm Bus**
  - **Bass Coal**
  - **Vocal Ember**
  - **Drum Burn**
  - **Guitar Blaze**
  - **Wildfire** (extreme)

### UI (simple, dark, one wow element)
- Window size 720 × 420, resizable with a fixed aspect ratio, HiDPI-sharp.
- **Top bar:** "EMBER" on the left (with the accent gradient), the preset browser in the centre, and the small "STOLEN FIRE" logo on the right.
- **Centre, the wow element:** a large animated visualizer.
  - The live output waveform flows from left to right and glows in the ember gradient. It gets brighter and "hotter" as Heat goes up, with a few small spark particles at high Heat.
  - Overlay the waveshaper's transfer curve as a thin line.
  - Target 60 fps with a cheap repaint: no allocations in the paint loop. Add a setting to turn off animations.
- **Bottom row:**
  - one big **Heat** knob
  - a 3-segment **Glow / Burn / Blaze** switch
  - small knobs for **Input**, **Tone**, **Mix** and **Output**
  - **Auto Gain** and **Quality** toggles
  - slim in/out meters
- Draw everything in code (`StolenFireLookAndFeel`), with no images needed for controls.
  - Knobs: flat dark discs with a thin gradient arc and a value readout in JetBrains Mono.
  - Hover and active states use a soft glow.
- Contrast: labels must meet WCAG AA.

### Deliverables
1. A project that builds with `cmake -B build && cmake --build build`.
2. A README with the manifesto, screenshots, install instructions for each OS, and the GPLv3 licence.
3. CONTRIBUTING.md and a CHANGELOG.
4. A short report on the DSP choices (shaper formulas per mode, oversampling, auto-gain).

Work step by step:
1. Scaffold the project and CI.
2. Write the DSP and its tests.
3. Build the UI and visualizer.
4. Add the presets.
5. Write the README.

Build and run the tests after each step.

---

## Image prompts (optional, for the website, GitHub banner and social posts)

The plugin UI needs no images. These are only for marketing.

**Style line (add to each):**
> minimal dark design, near-black background, glowing orange-to-gold fire gradient, clean modern, high contrast, no text

1. **GitHub / website banner (2400 × 800):**
   > A single glowing ember floating in darkness, thin flowing sound waves of light coming out of it like smoke, a few tiny sparks, [style line]

2. **EMBER icon (1024 × 1024):**
   > A simple geometric flame shape made of one continuous glowing waveform line, centred, [style line]

3. **Brand visual (2000 × 2000):**
   > A hand reaching up and catching a small flame of light that turns into a sound wave, silhouette, minimal, [style line]