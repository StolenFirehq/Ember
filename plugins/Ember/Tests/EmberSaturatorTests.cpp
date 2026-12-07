#include "EmberSaturator.h"
#include <catch2/catch_test_macros.hpp>
#include <complex>

using Mode = EmberSaturator::Mode;

namespace
{
    constexpr double fs = 48000.0;
    constexpr int maxBlock = 512;

    // Runs the whole buffer through in host-sized blocks (or one oversized block).
    void run (EmberSaturator& s, juce::AudioBuffer<float>& buf, int blockSize = maxBlock)
    {
        for (int start = 0; start < buf.getNumSamples(); start += blockSize)
        {
            const int n = juce::jmin (blockSize, buf.getNumSamples() - start);
            juce::dsp::AudioBlock<float> b (buf.getArrayOfWritePointers(), (size_t) buf.getNumChannels(), (size_t) start, (size_t) n);
            s.process (b);
        }
    }

    juce::AudioBuffer<float> noise (int ch, int n, float amp, int seed = 1)
    {
        juce::Random r (seed);
        juce::AudioBuffer<float> b (ch, n);
        for (int c = 0; c < ch; ++c)
            for (int i = 0; i < n; ++i)
                b.setSample (c, i, amp * (2.0f * r.nextFloat() - 1.0f));
        return b;
    }

    // Amplitude of frequency f in x[start, start+len) via a single DFT bin.
    double amplitude (const float* x, int start, int len, double f)
    {
        std::complex<double> acc;
        const double w = juce::MathConstants<double>::twoPi * f / fs;
        for (int i = 0; i < len; ++i)
            acc += (double) x[start + i] * std::polar (1.0, -w * i);
        return 2.0 * std::abs (acc) / len;
    }

    struct Harmonics { double h1, h2, h3, thd; };

    Harmonics measure (float heat, Mode mode)
    {
        EmberSaturator s;
        s.prepare (fs, maxBlock, 1);
        s.setQuality (2);
        EmberSaturator::Params p;
        p.heat = heat;
        p.mode = mode;
        s.setParams (p);

        const int n = (int) fs; // 1 s; analyse the last 0.5 s (500 whole cycles)
        juce::AudioBuffer<float> b (1, n);
        for (int i = 0; i < n; ++i)
            b.setSample (0, i, 0.25f * (float) std::sin (juce::MathConstants<double>::twoPi * 1000.0 * i / fs));
        run (s, b);

        const auto* y = b.getReadPointer (0);
        Harmonics h {};
        h.h1 = amplitude (y, n / 2, n / 2, 1000.0);
        double sum = 0;
        for (int k = 2; k <= 9; ++k)
        {
            const double a = amplitude (y, n / 2, n / 2, 1000.0 * k);
            if (k == 2) h.h2 = a;
            if (k == 3) h.h3 = a;
            sum += a * a;
        }
        h.thd = std::sqrt (sum) / h.h1;
        return h;
    }
}

TEST_CASE ("Heat 0 + Mix 0 nulls against the latency-delayed input")
{
    for (int ch : { 1, 2 })
        for (int q = 0; q < 4; ++q)
        {
            EmberSaturator s;
            s.prepare (fs, maxBlock, ch);
            s.setQuality (q);
            EmberSaturator::Params p;
            p.heat = 0.0f;
            p.mix = 0.0f;
            s.setParams (p);

            const auto in = noise (ch, 8192, 0.5f);
            auto out = in;
            run (s, out);

            const int lat = s.getLatencySamples();
            double err = 0, ref = 0;
            for (int c = 0; c < ch; ++c)
                for (int i = lat; i < in.getNumSamples(); ++i)
                {
                    const double d = out.getSample (c, i) - in.getSample (c, i - lat);
                    err += d * d;
                    ref += (double) in.getSample (c, i) * in.getSample (c, i);
                }
            INFO ("channels " << ch << " quality " << q);
            CHECK (10.0 * std::log10 ((err + 1e-30) / ref) < -100.0);
        }
}

TEST_CASE ("THD sanity at 1 kHz, -12 dBFS")
{
    CHECK (measure (0.0f, Mode::Glow).thd < 1e-4);

    const auto glow  = measure (0.5f, Mode::Glow);
    const auto burn  = measure (0.5f, Mode::Burn);
    const auto blaze = measure (0.5f, Mode::Blaze);
    CHECK (glow.thd > 0.005);
    CHECK (burn.thd > 0.005);
    CHECK (blaze.thd > 0.005);

    // Glow is the even-harmonic mode, Blaze the odd-harmonic one.
    CHECK (glow.h2 / glow.h3 > blaze.h2 / blaze.h3);
    CHECK (blaze.h3 / blaze.h1 > glow.h3 / glow.h1);
}

TEST_CASE ("No NaN or Inf under extreme settings")
{
    auto allFinite = [] (const juce::AudioBuffer<float>& b)
    {
        for (int c = 0; c < b.getNumChannels(); ++c)
            for (int i = 0; i < b.getNumSamples(); ++i)
                if (! std::isfinite (b.getSample (c, i)))
                    return false;
        return true;
    };

    for (auto mode : { Mode::Glow, Mode::Burn, Mode::Blaze })
        for (int q = 0; q < 4; ++q)
            for (float tone : { -1.0f, 1.0f })
            {
                EmberSaturator s;
                s.prepare (fs, maxBlock, 2);
                s.setQuality (q);
                EmberSaturator::Params p { 24.0f, 1.0f, mode, tone, 1.0f, 24.0f, true };
                s.setParams (p);

                auto b = noise (2, 2048, 4.0f, q);
                run (s, b);
                CHECK (allFinite (b));

                juce::AudioBuffer<float> silence (2, 2048);
                silence.clear();
                run (s, silence);
                CHECK (allFinite (silence));

                juce::AudioBuffer<float> dc (2, 3000);
                for (int c = 0; c < 2; ++c)
                    juce::FloatVectorOperations::fill (dc.getWritePointer (c), 1.0f, 3000);
                run (s, dc, 3000); // larger than maxBlock
                CHECK (allFinite (dc));

                p.autoGain = false;
                p.mode = Mode::Glow; // mode switch mid-stream
                s.setParams (p);
                auto b2 = noise (2, 5000, 1.0f, 7);
                run (s, b2, 5000);
                CHECK (allFinite (b2));
            }
}

TEST_CASE ("Latency is 0 at 1x and non-decreasing with quality")
{
    EmberSaturator s;
    s.prepare (fs, maxBlock, 2);
    int prev = 0;
    for (int q = 0; q < 4; ++q)
    {
        s.setQuality (q);
        const int lat = s.getLatencySamples();
        if (q == 0)
            CHECK (lat == 0);
        CHECK (lat >= prev);
        prev = lat;
    }
}

TEST_CASE ("Transfer curve is centred and bounded")
{
    for (auto mode : { Mode::Glow, Mode::Burn, Mode::Blaze })
        for (float heat : { 0.0f, 0.25f, 0.5f, 1.0f })
        {
            CHECK (std::abs (EmberSaturator::transfer (0.0f, heat, mode)) < 1e-7f);
            for (float x = -1.0f; x <= 1.0f; x += 0.01f)
                CHECK (std::abs (EmberSaturator::transfer (x, heat, mode)) < 1.3f);
        }
}
