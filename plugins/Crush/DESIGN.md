# oddly — crush · UI & DSP spec

Single source of truth for both the web prototype (`plugins/Crush/prototype/index.html`)
and the JUCE plugin (`plugins/Crush/Source`). Keep them visually identical.

## Product
`crush`: a lo-fi drive/bitcrusher by **oddly**. Three controls plus bypass.

| id     | label   | range        | default | meaning |
|--------|---------|--------------|---------|---------|
| drive  | drive   | 0..1         | 0.35    | input gain 0..+30 dB into a soft clipper, then crush: bit depth 16 → 4 bits and sample-rate hold 1 → 16x as drive goes 0.5 → 1 (below 0.5 it is only saturation) |
| tone   | tone    | 0..1         | 0.5     | post one-pole tilt: 0 = dark (lowpass ~1.2 kHz), 0.5 = flat, 1 = bright (+6 dB shelf above ~2 kHz) |
| mix    | mix     | 0..1         | 1.0     | dry/wet, equal-power |
| bypass | (power) | bool         | false   | power icon in header; when bypassed the UI dims to 45% except the power icon |

Output auto-compensates loudly-driven gain (−0.5 × drive dB gain, roughly), never boosts.

## Canvas
Design size **560 × 420** logical px, scalable with fixed aspect ratio (0.75x – 2x).

Palette:
- surface `#E4DFD5` (gradient top `#E8E3DA` → bottom `#DDD6CA`, very subtle)
- ink `#141414` (shapes, text, active indicators)
- ink-soft `#3A3733` (secondary text, e.g. version string)
- hairline `#141414` at 14% alpha
- frame border `#C9C1B4`, inner top highlight white at 55% (1 px), drop shadow black 35%, blur 28, y+10
- knob face `#E9E5DD` → `#D8D2C7` (top-left lit), rim ink 2.5 px

Frame: rounded rect radius **16**, inset 0 in the plugin (the host window *is* the faceplate;
draw the radius anyway on the surface, outside corners painted `#1b1a19`). The web prototype
shows it floating on a dark `#2a2826` page with the drop shadow.

Grain: procedural, generated once (no per-frame cost). Fine monochrome noise, ~5% alpha
on the surface, ~9% light speckle on the blob (light specks `#E4DFD5` at low alpha, so the black
reads as printed ink), plus a sparse layer of 1-px speckles (~0.15% of pixels) across everything.

## Typography
- Wordmark `oddly`: bold rounded geometric sans (DM Sans Bold / Space Grotesk Bold), lowercase, tracking −2%.
- `crush`, control labels: same family, Medium/Regular.
- Version `crush v1.0.0`: monospace (JetBrains Mono), 11 px, ink-soft.

## Layout (design px, origin top-left)
- Header: `oddly` 24 px bold baseline-aligned at x=28, y-centre 34. Then ` — crush` (thin em dash, 18 px regular) 10 px gap.
- Header icons, y-centre 34, each 16 px box, ink 1.6 px stroke, right edge at x=532, 22 px between boxes:
  power (circle with top gap + short vertical stroke), menu (two horizontal lines `=`), window (square with small filled square inside top-right).
  Hover: ink 100%; idle: ink 85%. Power reflects bypass.
- drive knob: centre (104, 152), diameter 108. Label `drive` 15 px medium, centred, top at y=218.
- tone knob: centre (104, 294), diameter 50. Label `tone` centred, top at y=330.
- Knob look: cream face with soft radial light from top-left, 2.5 px ink rim, contact shadow (black 25%, blur 8, y+4), and an ink **pointer line** from ~22% radius to ~88% radius, 2 px, round caps. Rotation range −135°..+135° (0 = straight up). No value arc.
- Blob region: x 184..470, y 68..356.
- mix fader: track x=508, y 104..306, 1.5 px ink line, round caps. Thumb: solid ink circle d=22 with a faint highlight; position top = 1.0. Label `mix` centred under track, top at y=322.
- Footer hairline: y=372, x 0..560 (full width).
- Footer: status dot d=6 at (32, 396). `crush v1.0.0` mono 11 px at x=46, y-centre 396. Right: `oddly` bold 20 px, right edge x=532, y-centre 396.
  The status dot pulses subtly (opacity 0.6..1) with signal; solid when idle.

## Interaction
- Knobs: vertical drag (also horizontal adds), 200 px = full range; Shift = fine (×0.2); wheel steps 1%; double-click resets to default.
  While dragging/hovering, a small mono value readout (e.g. `62%`) fades in under the label in place of nothing (11 px, ink-soft), fades out 600 ms after release.
- mix fader: drag the thumb or click the track to jump; same double-click/Shift/wheel rules.
- Visual feedback: hover darkens rim slightly; pressed thumb scales 1.08.

## The blob (visualizer)
Closed Catmull-Rom spline (centripetal or uniform, tension 0.5) through these 19 control points,
normalised to the blob region (0..1 x, 0..1 y), clockwise from the top-left lobe:

```
(0.012,0.035) (0.175,0.015) (0.295,0.224) (0.426,0.134) (0.554,0.007)
(0.757,0.022) (0.919,0.138) (1.002,0.298) (1.002,0.550) (0.914,0.626)
(0.701,0.655) (0.503,0.747) (0.308,0.920) (0.189,0.882) (0.243,0.673)
(0.269,0.511) (0.203,0.420) (-0.008,0.464) (-0.054,0.230)
```
(Fitted to `reference.png` by least squares against the traced silhouette, using a uniform
Catmull-Rom; a few values sit just outside 0..1 on purpose: the lobe reaches x ≈ 168 design px
and the tail bottoms out near y ≈ 336. Map with `region.x + u*region.w`, `region.y + v*region.h`.)
Tune these points by eye against `reference.png` so the silhouette matches: a round lobe top-left,
a soft notch between lobe and body, a large rounded body to the right, and a tail sweeping down-left.
Keep the same count (19) in both implementations and copy the final numbers into both.

Animation (60 fps web, 60 Hz timer in JUCE), with c = centroid of the points, r_i = |p_i − c|:
```
level   = smoothed RMS of wet output (attack 40 ms, release 250 ms), 0..1 (×3 then clamp)
energy  = 0.25*drive + 0.75*level
p_i'    = c + (p_i − c) * (1 + 0.025*level
                              + energy*0.045*sin(t*(0.55 + 0.11*i) + 1.7*i)
                              + level*0.03*sin(t*2.3 + 2.9*i))
```
- Idle breathing even with no signal: amplitude 0.008 at 0.35 Hz.
- Crush look: when drive > 0.5, snap each rendered (subdivided) outline point to a grid of
  `q = 1 + 2 * (drive − 0.5) * 2` px (max 3 px), so the edge gets faintly stepped/pixelated at high drive.
- tone shifts the grain contrast on the blob very slightly (dark tone = softer speckle).
- Always lerp displayed values toward targets (time constant ~80 ms) so motion stays smooth.
- Bypassed: blob eases to rest shape and stops reacting.
