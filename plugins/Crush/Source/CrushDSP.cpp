#include "CrushDSP.h"
#include <cmath>

namespace
{
    constexpr double smoothingSeconds = 0.02;
    constexpr double bypassFadeSeconds = 0.01;
    constexpr float darkHz = 1200.0f, brightHz = 2000.0f;

    float onePoleCoef (float hz, double sr)
    {
        return (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * hz / sr));
    }
}

void CrushDSP::prepare (double sampleRate, int, int numChannels)
{
    sr = sampleRate > 0.0 ? sampleRate : 44100.0;
    numPrepared = juce::jlimit (0, maxChannels, numChannels);
    coefDark = onePoleCoef (darkHz, sr);
    coefBright = onePoleCoef (brightHz, sr);

    drive.reset (sr, smoothingSeconds);
    tone.reset (sr, smoothingSeconds);
    mix.reset (sr, smoothingSeconds);
    bypassAmt.reset (sr, bypassFadeSeconds);
    reset();
}

void CrushDSP::reset()
{
    state.fill ({});
    drive.setCurrentAndTargetValue (target.drive);
    tone.setCurrentAndTargetValue (target.tone);
    mix.setCurrentAndTargetValue (target.mix);
    bypassAmt.setCurrentAndTargetValue (target.bypass ? 1.0f : 0.0f);
    lastWetMeanSquare = 0.0f;
}

void CrushDSP::setParams (const Params& p)
{
    target.drive = juce::jlimit (0.0f, 1.0f, p.drive);
    target.tone = juce::jlimit (0.0f, 1.0f, p.tone);
    target.mix = juce::jlimit (0.0f, 1.0f, p.mix);
    target.bypass = p.bypass;

    drive.setTargetValue (target.drive);
    tone.setTargetValue (target.tone);
    mix.setTargetValue (target.mix);
    bypassAmt.setTargetValue (target.bypass ? 1.0f : 0.0f);
}

void CrushDSP::process (float* const* channels, int numChannels, int numSamples) noexcept
{
    numChannels = juce::jmin (numChannels, numPrepared);
    if (numChannels <= 0 || numSamples <= 0)
        return;

    const auto halfPi = juce::MathConstants<float>::halfPi;
    double wetSq = 0.0;

    for (int i = 0; i < numSamples; ++i)
    {
        const auto dv = drive.getNextValue();
        const auto tv = tone.getNextValue();
        const auto mv = mix.getNextValue();
        const auto bv = bypassAmt.getNextValue();

        const auto inGain = juce::Decibels::decibelsToGain (maxDriveDb * dv);
        const auto outGain = juce::Decibels::decibelsToGain (-0.5f * maxDriveDb * dv); // never > 1

        // Crush amount: 0 below drive 0.5, 1 at full drive.
        const auto crush = juce::jlimit (0.0f, 1.0f, (dv - 0.5f) * 2.0f);
        const auto bits = 16.0f - 12.0f * crush;
        const auto levels = std::exp2 (bits - 1.0f);
        const auto holdLen = 1.0f + 15.0f * crush;

        const auto dark = juce::jlimit (0.0f, 1.0f, (0.5f - tv) * 2.0f);
        const auto bright = juce::jlimit (0.0f, 1.0f, (tv - 0.5f) * 2.0f);

        const auto dryGain = std::cos (mv * halfPi);
        const auto wetGain = std::sin (mv * halfPi);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto& st = state[(size_t) ch];
            const auto dry = channels[ch][i];

            auto y = std::tanh (dry * inGain);

            if (crush > 0.0f)
            {
                st.holdPhase += 1.0f;
                if (st.holdPhase >= holdLen)
                {
                    st.holdPhase = std::fmod (st.holdPhase, holdLen);
                    st.held = std::round (y * levels) / levels;
                }
                y = st.held;
            }
            else
            {
                st.holdPhase = holdLen; // next crushed sample is taken immediately
                st.held = y;
            }

            // Tilt: blend toward a 1.2 kHz lowpass (dark) or add a +6 dB shelf above ~2 kHz (bright).
            st.lpDark += coefDark * (y - st.lpDark);
            st.lpBright += coefBright * (y - st.lpBright);
            y += dark * (st.lpDark - y) + bright * (y - st.lpBright);

            const auto wet = y * outGain;
            wetSq += (double) wet * wet;

            const auto mixed = dry * dryGain + wet * wetGain;
            channels[ch][i] = mixed + bv * (dry - mixed);
        }
    }

    // Flush tiny filter states (denormal safety on hosts that don't set FTZ).
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto& st = state[(size_t) ch];
        if (std::abs (st.lpDark) < 1.0e-15f) st.lpDark = 0.0f;
        if (std::abs (st.lpBright) < 1.0e-15f) st.lpBright = 0.0f;
    }

    lastWetMeanSquare = (float) (wetSq / ((double) numSamples * numChannels));
}
