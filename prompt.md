Build a VST plugin UI (and interactive prototype/code) called "oddly — crush" matching the minimalist tactile aesthetic in the reference image.

### 1. Visual & Material Style
- **Color Palette:** Warm off-white / light stone-cream background (#E6E1D8 to #DDD6CA), deep matte charcoal/ink black (#141414) for primary shapes, active indicators, and typography, and subtle warm grey borders/shadows.
- **Tactile Grain Overlay:** Apply a subtle, fine film/paper grain and light speckling across the entire plugin surface—noticeable enough to feel organic and analog, but light enough that text, knobs, and lines stay crisp and legible. Keep the grain slightly more visible on the dark central blob/shape and along subtle surface edges, without heavy grime or muddy contrast.
- **Frame & Depth:** Rounded outer corners (~14–18px) with a soft drop shadow and a very subtle inner highlight/bevel so it feels like a physical hardware faceplate or tactile screen.

### 2. Layout & UI Elements
Use a clean, spacious asymmetric grid with generous breathing room:
- **Top Header Bar:**
  - Left: Bold lowercase brand wordmark `oddly` (rounded geometric sans-serif), followed by a thin dash `—` and `crush` in a clean lighter/regular sans-serif.
  - Right: Three small minimalist icon buttons/controls spaced cleanly: a power/bypass icon (circle with top break), a two-line menu/options icon (`=`), and a square/window or view toggle icon.
- **Left Column (Controls):**
  - **Primary Knob (`drive`):** Large circular rotary knob in light stone/cream with a crisp dark outer ring/border, subtle shadow, and a sharp diagonal/angled indicator line showing rotation. Centered lowercase label `drive` underneath in a clean geometric/monospaced-friendly sans font.
  - **Secondary Knob (`tone`):** Smaller circular rotary knob below `drive`, matching light stone surface with a dark rim and pointer tick/line, with lowercase label `tone` centered below it.
- **Centerpiece (Interactive Visualizer / Shape):**
  - A large, organic, amoeba/blob-like silhouette in solid matte black (#141414) occupying the central-right space, with smooth, fluid curves and subtle light grain texture across it.
  - Make this shape react smoothly and organically to audio/parameter changes (such as morphing, pulsing, or warping subtly with `drive` and incoming signal) while preserving its recognizable sculptural silhouette at rest.
- **Right Edge (`mix` Fader):**
  - A vertical slider track consisting of a thin dark vertical line with a solid circular black thumb/handle positioned along it, and the lowercase label `mix` centered below the track.
- **Bottom Footer Bar:**
  - Separated from the main canvas by a thin horizontal hairline divider.
  - Bottom-left: Small solid black status dot followed by `crush v1.0.0` in a clean monospace/technical font.
  - Bottom-right: Bold lowercase `oddly` wordmark aligned with the right edge.

### 3. Interaction & Implementation Notes
- Ensure all knobs and the vertical `mix` slider support smooth drag interaction, value updates, double-click to reset, and visual feedback.
- Keep typography crisp, restrained, and faithful to the lowercase editorial/hardware vibe (`oddly`, `crush`, `drive`, `tone`, `mix`, `crush v1.0.0`).
- If generating web/UI code first, use clean SVG/Canvas/CSS filters or a subtle procedural noise texture for the light grain overlay so performance stays smooth at 60fps.
