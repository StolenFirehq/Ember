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

## 2. The vibe: abstract shape language

Inspired by the clarity of Valhalla, the boldness of Unfiltered Audio, the living modulation visuals of Cableguys and the coherent minimalism of Sinevibes. The brand stays original and copies none of them.

The whole brand is built from **three abstract shapes**. No illustrations, no objects, no literal flames.

| Shape | Meaning | Use |
|---|---|---|
| **Triangle ▲** | Fire (the old alchemical symbol for fire) | Energy, heat, aggressive modes |
| **Circle ●** | Sound, cycles, the waveform | Smooth, warm, clean modes |
| **Line ─** | Time, signal flow | Connections, meters, delays |

**Rules:**
- Flat geometric shapes only: thin strokes (1.5–2 px at 1x) and solid fills. No gradients except on the accent shape.
- Shapes move and morph to show what the audio is doing. **The shape is the visualizer.**
- Never use an outline and a fill on the same element. Use one or the other.
- Lots of negative space and a strict 8 px grid.

### Logo: "the stolen fragment"
- An upward **equilateral triangle** (fire), drawn as an outline, with its **top tip cut off and lifted away**. The small detached triangle floats slightly above and to the right, solid and filled with the fire gradient.
- It means the piece of fire that was taken and given away.
- The wordmark "STOLEN FIRE" sits in Space Grotesk Medium, all caps, with wide letter-spacing (+12%), to the right of or under the mark.
- Variants:
  - mark only (app icons and favicon)
  - horizontal lockup
  - one-colour white
  - one-colour black
- The mark must stay readable at 16 px.

### Plugin glyphs
Every plugin gets its own glyph, built only from triangle, circle and line, in the same stroke weight as the logo. The shared stolen-fragment triangle (the small detached tip) appears in every glyph, so they feel like one family.
- **Ember:** a circle with the small fragment triangle sitting inside it, slightly off-centre, like a hot core.
- **Flint:** two triangles pressing toward each other (compression).
- **Smoke:** three overlapping circles fading in opacity (diffusion).
- **Afterglow:** a circle followed by repeating smaller circles along a line (echoes).
- **Spark:** a short line ending in a tiny triangle burst (transient).

### Colour
- Background `#0B0B0E`
- Panel `#16161C`
- Lines and inactive elements `#2A2A33`
- Text `#EDEAE4`
- Secondary text `#8C8A93`
- **Each plugin owns one accent gradient.** Only the "active" shape gets it. EMBER: `#FF4D1A` → `#FFB23F`.

### Type (OFL, embed as BinaryData)
- *Space Grotesk* for titles
- *Inter* for labels
- *JetBrains Mono* for values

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

### UI: abstract, dark, one wow element
- Window size 720 × 420, resizable with a fixed aspect ratio, HiDPI-sharp.
- **Top bar:**
  - left: the Ember glyph followed by "EMBER"
  - centre: the preset browser
  - right: the small Stolen Fire logo mark

#### Centre: the "Heat Shape" visualizer (the wow element)
- A large **circle** drawn as a polar plot of the output signal: a 360° ring whose radius follows the signal over one cycle window.
- With a clean signal (Heat at 0), the shape is a smooth, calm circle.
- As **Heat rises**, saturation flattens the peaks, so the shape gets **squarer and more angular**. At full Blaze it pushes toward a **triangle-like, jagged form**. You literally see the circle (sound) turning into the triangle (fire).
- The stroke colour moves through the Ember gradient as Heat increases, with a soft glow. Inactive history fades out as 2–3 faint trailing outlines.
- Behind it, draw a thin static reference circle in `#2A2A33`.
- Target 60 fps with no allocations in paint. Add an "animations off" option.

#### Bottom row
- **Heat knob (large):** a thin circular track in `#2A2A33` with a gradient value arc. The pointer is a small solid triangle riding on the arc. The value sits in the centre in JetBrains Mono.
- **Mode switch:** 3 shape buttons that literally show their sound.
  - **Glow** = circle ● (soft)
  - **Burn** = rounded square ◼ (tape)
  - **Blaze** = triangle ▲ (hard)

  Inactive buttons show an outline. The active one is filled with the gradient.
- **Small knobs** for Input, Tone, Mix and Output, in the same style without the glow.
- **Auto Gain and Quality:** small pill toggles.
- **Meters:** two thin vertical lines that fill upward, with a tiny triangle marking the peak hold.

#### Motion
- Every state change animates over 120–180 ms with an ease-out curve.
- Hover makes the stroke slightly brighter.

#### Code
- Draw everything in code (`StolenFireLookAndFeel` plus a `ShapeVisualizer` base class in `/shared/StolenFireUI`), so future plugins reuse the same shape language. **No image files in the UI.**
- Labels must meet WCAG AA contrast.

### Deliverables
1. A project that builds with `cmake -B build && cmake --build build`.
2. A README with the manifesto, screenshots, install instructions for each OS, and the GPLv3 licence.
3. CONTRIBUTING.md and a CHANGELOG.
4. A short report on the DSP choices (shaper formulas per mode, oversampling, auto-gain).
5. Brand assets as SVG in `/branding/`: the logo mark, the horizontal lockup, white and black versions, and the Ember glyph, all built from the descriptions in section 2.

Work step by step:
1. Scaffold the project and CI.
2. Write the DSP and its tests.
3. Build the UI and visualizer.
4. Add the presets.
5. Make the SVG brand assets.
6. Write the README.

Build and run the tests after each step.

---

## Image prompts (optional, for the website, GitHub banner and social posts)

The plugin UI and logo are drawn in code or vector. These prompts are only for marketing visuals in the same abstract language.

**Style line (add to each):**
> abstract geometric composition, only triangles, circles and thin lines, flat shapes, near-black background, single glowing orange-to-gold gradient accent, lots of negative space, Swiss minimal design, no text, no objects, no people

1. **GitHub / website banner (2400 × 800):**
   > A large thin outlined circle slowly deforming into a triangle from left to right, with a small solid glowing triangle fragment floating above it, [style line]

2. **Brand visual (2000 × 2000):**
   > An outlined upward triangle with its top tip detached and floating away, the floating fragment glowing, centred, [style line]

3. **Lineup poster (2000 × 2000):**
   > A grid of five abstract glyphs made from circles, triangles and lines, each with one small glowing triangle fragment, evenly spaced, [style line]

Tip: for the real logo, ask Claude Code to write it as an **SVG** (`/branding/logo.svg`, plus variants) from the logo description in section 2, rather than generating it as an image. That keeps it sharp and editable.