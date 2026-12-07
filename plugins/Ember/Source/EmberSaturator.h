#pragma once

#include <juce_dsp/juce_dsp.h>

// EMBER DSP core. Signal flow per channel:
//   input gain -> tilt pre-emphasis -> oversampled waveshaper -> tilt de-emphasis
//   -> DC blocker -> (auto-gain) -> dry/wet mix (dry delayed to match latency) -> output gain
// Real-time safe: prepare() allocates, process() never does.
class EmberSaturator
{
public:
    enum class Mode { Glow = 0, Burn = 1, Blaze = 2 };

    struct Params
    {
        float inputDb   = 0.0f;    // -24..+24
        float heat      = 0.25f;   // 0..1  -> 0..+36 dB drive into the shaper
        Mode  mode      = Mode::Glow;
        float tone      = 0.0f;    // -1..+1 tilt around 800 Hz
        float mix       = 1.0f;    // 0..1
        float outputDb  = 0.0f;    // -24..+24
        bool  autoGain  = true;
    };

    // Allocates everything, including all four oversampling stages (1x/2x/4x/8x).
    void prepare (double sampleRate, int maxBlockSize, int numChannels);

    // 0=1x, 1=2x, 2=4x, 3=8x. Real-time safe (switches between preallocated stages, resets the new one).
    void setQuality (int oversamplingIndex);
    void reset();

    // Call from audio thread before process(); values are smoothed internally.
    void setParams (const Params& p);

    void process (juce::dsp::AudioBlock<float>& block);

    // Latency in samples at the base rate for the current quality (rounded). Dry path is delayed to match.
    int getLatencySamples() const;

    // Static transfer curve of the shaper (with current heat + mode, no filters) for UI drawing.
    // Pure function, safe to call from the message thread.
    static float transfer (float x, float heat, Mode mode);

private:
    struct Impl;
    std::shared_ptr<Impl> impl; // shared_ptr so the header stays light; created in prepare()
};
