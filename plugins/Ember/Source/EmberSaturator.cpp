#include "EmberSaturator.h"

namespace
{
    constexpr float maxDriveDb   = 36.0f;
    constexpr float glowBias     = 0.2f;    // Glow asymmetry (even harmonics)
    constexpr float tiltHz       = 800.0f;
    constexpr float dcHz         = 7.0f;
    constexpr float smoothSec    = 0.03f;
    constexpr float modeFadeSec  = 0.01f;
    constexpr float autoGainRef  = 0.125f;  // -18 dBFS peak reference level

    const float glowT     = std::tanh (glowBias);
    const float glowSlope = 1.0f - glowT * glowT;

    // All shapers: f(0) = 0, f'(0) = 1, bounded (Glow ~[-1.25, 0.84], others +-1).
    inline float shape (EmberSaturator::Mode m, float u)
    {
        switch (m)
        {
            case EmberSaturator::Mode::Glow:  return (std::tanh (u + glowBias) - glowT) / glowSlope;
            case EmberSaturator::Mode::Burn:  return u / std::sqrt (1.0f + u * u);
            case EmberSaturator::Mode::Blaze: { const float u2 = u * u; return u / std::sqrt (std::sqrt (1.0f + u2 * u2)); }
        }
        return u;
    }

    inline float driveFor (float heat) { return juce::Decibels::decibelsToGain (heat * maxDriveDb); }
    // The shaper fades in over the first 12.5 % of Heat so Heat 0 is exactly linear.
    inline float blendFor (float heat) { return juce::jmin (1.0f, heat * 8.0f); }
    // Burn tape head loss: ~20 kHz at Heat 0 down to ~6 kHz at Heat 1.
    inline float burnCutoff (float heat) { return 20000.0f * std::pow (0.3f, heat); }

    // First-order tilt H(s) = k (s + w/k) / (s + w k): DC gain 1/k, HF gain k, unity at 800 Hz.
    // Bilinear with prewarped w (g = tan(pi f / fs)). Inverse swaps zero and pole.
    struct OnePole { float b0, b1, a1; };
    inline OnePole tiltCoeffs (float g, float k, bool inverse)
    {
        const float z = g / k, p = g * k;
        if (! inverse)
            return { k * (1 + z) / (1 + p), k * (z - 1) / (1 + p), (p - 1) / (1 + p) };
        return { (1 + p) / (k * (1 + z)), (p - 1) / (k * (1 + z)), (z - 1) / (1 + z) };
    }

    // Transposed direct form I-ish one-pole: y = b0 x + s; s = b1 x - a1 y.
    inline float runOnePole (const OnePole& c, float x, float& s)
    {
        const float y = c.b0 * x + s;
        s = c.b1 * x - c.a1 * y;
        return y;
    }
}

struct EmberSaturator::Impl
{
    struct ChannelState { float pre = 0, de = 0, dcX = 0, dcY = 0, lp = 0; };

    double sampleRate = 44100.0;
    int maxBlock = 0, numChannels = 0, quality = 0;
    float tiltG = 0, dcR = 0;

    std::array<std::unique_ptr<juce::dsp::Oversampling<float>>, 4> os;
    std::array<int, 4> latency {};
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay;
    juce::AudioBuffer<float> dry;
    std::vector<ChannelState> state;

    juce::SmoothedValue<float> inGain, heat, tone, mix, outGain, comp;
    Mode mode = Mode::Glow, prevMode = Mode::Glow;
    int fadeLeft = 0, fadeLen = 1;
    bool first = true;

    // Per base-rate-sample control values for the current chunk.
    std::vector<float> kBuf, driveBuf, blendBuf, lpBuf, wBuf, burnBuf, mixBuf, outBuf, compBuf;

    static float compFor (float h, Mode m)
    {
        const float g = (transfer (autoGainRef, h, m) - transfer (-autoGainRef, h, m)) / (2.0f * autoGainRef);
        return 1.0f / g;
    }

    void processChunk (juce::dsp::AudioBlock<float> block)
    {
        const int n = (int) block.getNumSamples();
        const int nch = (int) block.getNumChannels();
        auto& ovs = *os[(size_t) quality];
        const int factor = (int) ovs.getOversamplingFactor();
        const float osRate = (float) sampleRate * (float) factor;

        // Control-rate pass: advance smoothers once per sample, shared by all channels.
        for (int i = 0; i < n; ++i)
        {
            const float h = heat.getNextValue();
            kBuf[(size_t) i]     = std::exp2 (tone.getNextValue()); // +-6 dB tilt at Tone +-1
            driveBuf[(size_t) i] = driveFor (h);
            blendBuf[(size_t) i] = blendFor (h);
            lpBuf[(size_t) i]    = 1.0f - std::exp (-juce::MathConstants<float>::twoPi
                                                    * juce::jmin (burnCutoff (h), 0.45f * osRate) / osRate);
            const float w = fadeLeft > 0 ? 1.0f - (float) --fadeLeft / (float) fadeLen : 1.0f;
            wBuf[(size_t) i]     = w;
            burnBuf[(size_t) i]  = (mode == Mode::Burn ? w : 0.0f) + (prevMode == Mode::Burn ? 1.0f - w : 0.0f);
            mixBuf[(size_t) i]   = mix.getNextValue();
            outBuf[(size_t) i]   = outGain.getNextValue();
            compBuf[(size_t) i]  = comp.getNextValue();
        }

        // Input gain, dry capture, pre-emphasis.
        for (int ch = 0; ch < nch; ++ch)
        {
            auto* x = block.getChannelPointer ((size_t) ch);
            auto* d = dry.getWritePointer (ch);
            auto& st = state[(size_t) ch];
            auto g = inGain; // copy so every channel sees the same ramp
            for (int i = 0; i < n; ++i)
            {
                const float in = x[i] * g.getNextValue();
                dryDelay.pushSample (ch, in);
                d[i] = dryDelay.popSample (ch);
                x[i] = runOnePole (tiltCoeffs (tiltG, kBuf[(size_t) i], false), in, st.pre);
            }
        }
        inGain.skip (n);

        // Oversampled shaper.
        auto up = ovs.processSamplesUp (block);
        for (int ch = 0; ch < nch; ++ch)
        {
            auto* y = up.getChannelPointer ((size_t) ch);
            auto& lp = state[(size_t) ch].lp;
            for (int j = 0; j < n * factor; ++j)
            {
                const auto i = (size_t) (j / factor);
                const float u = y[j] * driveBuf[i];
                float s = shape (mode, u);
                if (wBuf[i] < 1.0f)
                    s = wBuf[i] * s + (1.0f - wBuf[i]) * shape (prevMode, u);
                s = u + blendBuf[i] * (s - u);
                lp += lpBuf[i] * (s - lp);
                y[j] = s + burnBuf[i] * (lp - s);
            }
        }
        ovs.processSamplesDown (block);

        // De-emphasis, DC blocker, auto-gain, mix, output.
        for (int ch = 0; ch < nch; ++ch)
        {
            auto* x = block.getChannelPointer ((size_t) ch);
            const auto* d = dry.getReadPointer (ch);
            auto& st = state[(size_t) ch];
            for (int i = 0; i < n; ++i)
            {
                const auto k = (size_t) i;
                const float t = runOnePole (tiltCoeffs (tiltG, kBuf[k], true), x[i], st.de);
                const float dc = t - st.dcX + dcR * st.dcY;
                st.dcX = t;
                st.dcY = dc;
                const float wet = dc * compBuf[k];
                x[i] = (d[i] + mixBuf[k] * (wet - d[i])) * outBuf[k];
            }
            for (auto* v : { &st.pre, &st.de, &st.dcX, &st.dcY, &st.lp })
                juce::dsp::util::snapToZero (*v);
        }
    }
};

void EmberSaturator::prepare (double sampleRate, int maxBlockSize, int numChannels)
{
    auto p = std::make_shared<Impl>();
    p->sampleRate = sampleRate;
    p->maxBlock = juce::jmax (1, maxBlockSize);
    p->numChannels = juce::jmax (1, numChannels);
    p->tiltG = std::tan (juce::MathConstants<float>::pi * tiltHz / (float) sampleRate);
    p->dcR = std::exp (-juce::MathConstants<float>::twoPi * dcHz / (float) sampleRate);
    p->fadeLen = juce::jmax (1, (int) (modeFadeSec * sampleRate));

    int maxLatency = 0;
    for (size_t q = 0; q < p->os.size(); ++q)
    {
        p->os[q] = std::make_unique<juce::dsp::Oversampling<float>> (
            (size_t) p->numChannels, q, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
        p->os[q]->initProcessing ((size_t) p->maxBlock);
        p->latency[q] = (int) std::lround (p->os[q]->getLatencyInSamples());
        maxLatency = juce::jmax (maxLatency, p->latency[q]);
    }

    p->dryDelay.setMaximumDelayInSamples (maxLatency + 1);
    p->dryDelay.prepare ({ sampleRate, (juce::uint32) p->maxBlock, (juce::uint32) p->numChannels });
    p->dry.setSize (p->numChannels, p->maxBlock);
    p->state.resize ((size_t) p->numChannels);
    for (auto* b : { &p->kBuf, &p->driveBuf, &p->blendBuf, &p->lpBuf, &p->wBuf, &p->burnBuf, &p->mixBuf, &p->outBuf, &p->compBuf })
        b->assign ((size_t) p->maxBlock, 0.0f);

    for (auto* s : { &p->inGain, &p->heat, &p->tone, &p->mix, &p->outGain, &p->comp })
        s->reset (sampleRate, smoothSec);

    const int q = impl != nullptr ? impl->quality : 0;
    impl = std::move (p);
    setQuality (q);
}

void EmberSaturator::setQuality (int oversamplingIndex)
{
    if (impl == nullptr)
        return;
    impl->quality = juce::jlimit (0, 3, oversamplingIndex);
    impl->os[(size_t) impl->quality]->reset();
    impl->dryDelay.reset();
    impl->dryDelay.setDelay ((float) impl->latency[(size_t) impl->quality]);
}

void EmberSaturator::reset()
{
    if (impl == nullptr)
        return;
    impl->os[(size_t) impl->quality]->reset();
    impl->dryDelay.reset();
    std::fill (impl->state.begin(), impl->state.end(), Impl::ChannelState {});
    impl->fadeLeft = 0;
    impl->first = true;
}

void EmberSaturator::setParams (const Params& p)
{
    if (impl == nullptr)
        return;
    auto& s = *impl;
    const float h = juce::jlimit (0.0f, 1.0f, p.heat);
    const float c = p.autoGain ? Impl::compFor (h, p.mode) : 1.0f;
    const float targets[] = { juce::Decibels::decibelsToGain (p.inputDb), h, juce::jlimit (-1.0f, 1.0f, p.tone),
                              juce::jlimit (0.0f, 1.0f, p.mix), juce::Decibels::decibelsToGain (p.outputDb), c };
    juce::SmoothedValue<float>* sv[] = { &s.inGain, &s.heat, &s.tone, &s.mix, &s.outGain, &s.comp };

    for (size_t i = 0; i < std::size (sv); ++i)
    {
        if (s.first)
            sv[i]->setCurrentAndTargetValue (targets[i]);
        else
            sv[i]->setTargetValue (targets[i]);
    }

    if (s.first)
        s.mode = s.prevMode = p.mode;
    else if (p.mode != s.mode)
    {
        s.prevMode = s.mode;
        s.mode = p.mode;
        s.fadeLeft = s.fadeLen;
    }
    s.first = false;
}

void EmberSaturator::process (juce::dsp::AudioBlock<float>& block)
{
    if (impl == nullptr)
        return;
    const auto nch = juce::jmin (block.getNumChannels(), (size_t) impl->numChannels);
    const auto total = block.getNumSamples();
    for (size_t start = 0; start < total; start += (size_t) impl->maxBlock)
    {
        const auto len = juce::jmin ((size_t) impl->maxBlock, total - start);
        impl->processChunk (block.getSubsetChannelBlock (0, nch).getSubBlock (start, len));
    }
}

int EmberSaturator::getLatencySamples() const
{
    return impl != nullptr ? impl->latency[(size_t) impl->quality] : 0;
}

float EmberSaturator::transfer (float x, float heat, Mode mode)
{
    heat = juce::jlimit (0.0f, 1.0f, heat);
    const float u = x * driveFor (heat);
    return u + blendFor (heat) * (shape (mode, u) - u);
}
