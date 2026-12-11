#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

// crush DSP core (see ../DESIGN.md). No JUCE GUI, no allocation after prepare().
//
//   in -> drive gain (0..+30 dB) -> tanh soft clip
//      -> crush (drive 0.5..1: bits 16 -> 4, sample-rate hold 1x -> 16x)
//      -> one-pole tilt (tone) -> auto compensation (-0.5 x drive dB, never boosts)
//      -> equal-power dry/wet mix -> click-free bypass crossfade
class CrushDSP
{
public:
    static constexpr int maxChannels = 8;
    static constexpr float maxDriveDb = 30.0f;

    struct Params
    {
        float drive = 0.35f;   // 0..1
        float tone = 0.5f;     // 0..1 (0.5 = flat)
        float mix = 1.0f;      // 0..1
        bool bypass = false;
    };

    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();                     // clears filter/hold state, snaps smoothers to targets
    void setParams (const Params&);   // call once per block, before process()

    // In place. numChannels <= the prepared count (extra channels are left untouched).
    void process (float* const* channels, int numChannels, int numSamples) noexcept;

    // Mean-square of the wet (pre-mix) signal over the last process() call, all channels.
    float getLastWetMeanSquare() const noexcept { return lastWetMeanSquare; }

private:
    struct ChannelState
    {
        float holdPhase = 1.0f;  // >= 1 -> take a new sample
        float held = 0.0f;
        float lpDark = 0.0f;     // one-pole @ ~1.2 kHz
        float lpBright = 0.0f;   // one-pole @ ~2 kHz (shelf split)
    };

    double sr = 44100.0;
    int numPrepared = 0;
    std::array<ChannelState, maxChannels> state {};
    float coefDark = 0.0f, coefBright = 0.0f;
    float lastWetMeanSquare = 0.0f;

    Params target;
    juce::SmoothedValue<float> drive, tone, mix, bypassAmt;
};
