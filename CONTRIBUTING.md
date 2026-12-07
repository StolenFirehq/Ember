# Contributing to Stolen Fire

Thanks for helping take the fire. Bug reports, presets, DSP fixes and new plugins are all welcome.

## Build

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Needs CMake 3.24+ and a C++20 compiler. Linux packages are listed in the [README](README.md#build-from-source). Using Ninja (`-G Ninja`) is faster and matches CI.

## Test

```sh
ctest --test-dir build -C Release --output-on-failure
```

DSP tests use Catch2 and live in `plugins/<Plugin>/Tests`. Any DSP change needs a test: at minimum, nothing produces NaN/inf, and neutral settings null against the dry signal.

## pluginval

CI validates every build at strictness 10. Run the same check before opening a PR. Download pluginval from [its releases](https://github.com/Tracktion/pluginval/releases), then:

```sh
pluginval --strictness-level 10 --validate-in-process \
  --validate build/plugins/Ember/Ember_artefacts/Release/VST3/Ember.vst3
```

On macOS the binary is `pluginval.app/Contents/MacOS/pluginval`. On a headless Linux box, prefix with `xvfb-run -a`.

## Code style

- Follow JUCE style: 4-space indent, braces on their own line, a space before call parentheses (`foo (x)`), `camelCase` methods and members, `PascalCase` types.
- Keep DSP in plain classes with no GUI dependencies so it can be tested on its own.
- Draw UI in code through `StolenFireLookAndFeel`. Use the brand palette from `shared/StolenFireUI`, not hard-coded colours.
- Build warning-free with `juce::juce_recommended_warning_flags`.

## Real-time safety (audio thread)

Code that runs in `processBlock` must never:

- allocate or free memory (no `new`, `std::vector::push_back`, `juce::String` building, etc.);
- take locks or wait on anything (`std::mutex`, `CriticalSection`, `MessageManagerLock`);
- do I/O, logging, or call into the message thread;
- throw exceptions.

Allocate in `prepareToPlay`. Read parameters through cached `std::atomic<float>*` pointers. Smooth every parameter. Use `juce::ScopedNoDenormals`. Pass data to the UI with lock-free FIFOs or atomics.

## Adding a new plugin

1. Create `plugins/<Name>/` with `Source/`, `Tests/` and `Presets/`, modelled on `plugins/Ember`.
2. Write its `CMakeLists.txt` with `juce_add_plugin` and `clap_juce_extensions_plugin`, a unique `PLUGIN_CODE` and `BUNDLE_ID com.stolenfire.<name>`, and link `StolenFireUI`.
3. Add `add_subdirectory(plugins/<Name>)` to the root `CMakeLists.txt`.
4. Give it its own accent gradient; take everything else (fonts, palette, knobs, visualizer base, preset browser) from `shared/StolenFireUI`.
5. Extend `.github/workflows/ci.yml` to validate and package it.

## Pull requests

1. Fork, branch from `main`, keep the change focused.
2. Make sure it builds, `ctest` passes and pluginval passes at strictness 10.
3. Add a line to `CHANGELOG.md` under `Unreleased`.
4. Open the PR with what changed and why. For sound changes, say how you listened (material, settings).

By contributing you agree your work is licensed under GPLv3.
