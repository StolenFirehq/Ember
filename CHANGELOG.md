# Changelog

All notable changes to this project are documented here.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Added

- **Ember 0.1.0**, the first Stolen Fire plugin: a saturator for guitars, bass, drums, vocals and buses.
- Three shaper modes: Glow, Burn and Blaze.
- Input, Heat, Tone (tilt EQ around 800 Hz), Mix, Output, Auto Gain and Quality (1x/2x/4x/8x oversampling) parameters, all automatable and smoothed.
- Latency reporting and latency-compensated dry/wet mix.
- Seven factory presets: Candlelight, Warm Bus, Bass Coal, Vocal Ember, Drum Burn, Guitar Blaze, Wildfire.
- VST3, CLAP, AU (macOS) and Standalone builds; mono and stereo.
- Shared `StolenFireUI` library: look and feel, fonts, palette, visualizer base, preset browser.
- Catch2 DSP tests and GitHub Actions CI on Windows, macOS (universal) and Linux with pluginval at strictness 10.
- Shape-language UI redesign: the **Heat Shape** visualizer morphs a circle (clean sound) toward a triangle (fire) as Heat rises; modes get their own shapes (● Glow, ◼ Burn, ▲ Blaze).
- Brand assets in `branding/` (all SVG, wordmark outlined to paths): the stolen-fragment logo mark, a 16 px mark with a heavier stroke, horizontal lockup, one-colour white and black lockups, the Ember glyph, and a preview sheet.

[Unreleased]: https://github.com/StolenFirehq/Ember/commits/main
