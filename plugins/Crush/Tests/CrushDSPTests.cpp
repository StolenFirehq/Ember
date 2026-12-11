#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "CrushDSP.h"

#include <cmath>
#include <vector>

namespace
{
constexpr double sampleRate = 48000.0;
constexpr int blockSize = 256;

struct Stereo
{
    std::vector<float> l, r;
    explicit Stereo (int n) : l ((size_t) n, 0.0f), r ((size_t) n, 0.0f) {}
    float* const* ptrs() { arr[0] = l.data(); arr[1] = r.data(); return arr; }
    float* arr[2] {};
};

Stereo sine (int n, float amp, float hz = 440.0f)
{
    Stereo s (n);
    for (int i = 0; i < n; ++i)
    {
        const auto v = amp * (float) std::sin (2.0 * juce::MathConstants<double>::pi * hz * i / sampleRate);
        s.l[(size_t) i] = v;
        s.r[(size_t) i] = 0.7f * v;
    }
    return s;
}

CrushDSP makeDsp (CrushDSP::Params p)
{
    CrushDSP d;
    d.setParams (p);
    d.prepare (sampleRate, blockSize, 2); // prepare() snaps smoothers to the targets
    return d;
}

void run (CrushDSP& d, Stereo& s)
{
    const int n = (int) s.l.size();
    for (int pos = 0; pos < n; pos += blockSize)
    {
        const int len = std::min (blockSize, n - pos);
        float* chans[2] = { s.l.data() + pos, s.r.data() + pos };
        d.process (chans, 2, len);
    }
}
} // namespace

TEST_CASE ("silence in gives silence out", "[crush]")
{
    for (float drive : { 0.0f, 0.35f, 0.75f, 1.0f })
        for (float tone : { 0.0f, 0.5f, 1.0f })
        {
            auto d = makeDsp ({ drive, tone, 1.0f, false });
            Stereo s (4096);
            run (d, s);
            for (size_t i = 0; i < s.l.size(); ++i)
            {
                REQUIRE (std::fpclassify (s.l[i]) == FP_ZERO);
                REQUIRE (std::fpclassify (s.r[i]) == FP_ZERO);
            }
        }
}

TEST_CASE ("hot input stays finite and bounded", "[crush]")
{
    for (float drive : { 0.0f, 0.5f, 0.8f, 1.0f })
        for (float tone : { 0.0f, 0.5f, 1.0f })
            for (float mix : { 0.0f, 0.5f, 1.0f })
            {
                auto d = makeDsp ({ drive, tone, mix, false });
                auto s = sine (8192, 8.0f, 3000.0f); // +18 dBFS
                // Drop in some extreme values too.
                s.l[100] = 1000.0f;
                s.r[200] = -1000.0f;
                run (d, s);

                for (size_t i = 0; i < s.l.size(); ++i)
                {
                    REQUIRE (std::isfinite (s.l[i]));
                    REQUIRE (std::isfinite (s.r[i]));
                    if (mix > 0.99f)
                    {
                        // Wet path: tanh-bounded, at most +6 dB tilt.
                        REQUIRE (std::abs (s.l[i]) <= 2.5f);
                        REQUIRE (std::abs (s.r[i]) <= 2.5f);
                    }
                }
            }
}

TEST_CASE ("parameter changes mid-stream stay finite", "[crush]")
{
    auto d = makeDsp ({ 0.0f, 0.0f, 0.0f, false });
    auto s = sine (48000, 1.0f);
    for (int pos = 0, b = 0; pos < (int) s.l.size(); pos += blockSize, ++b)
    {
        const auto f = (float) (b % 17) / 16.0f;
        d.setParams ({ f, 1.0f - f, f, (b % 40) == 0 });
        float* chans[2] = { s.l.data() + pos, s.r.data() + pos };
        d.process (chans, 2, std::min (blockSize, (int) s.l.size() - pos));
    }
    for (auto v : s.l)
        REQUIRE (std::isfinite (v));
}

TEST_CASE ("mix = 0 is dry", "[crush]")
{
    auto d = makeDsp ({ 1.0f, 0.0f, 0.0f, false });
    const auto ref = sine (4096, 0.8f);
    auto s = ref;
    run (d, s);
    for (size_t i = 0; i < s.l.size(); ++i)
    {
        REQUIRE (s.l[i] == Catch::Approx (ref.l[i]).margin (1.0e-6));
        REQUIRE (s.r[i] == Catch::Approx (ref.r[i]).margin (1.0e-6));
    }
}

TEST_CASE ("bypass is dry", "[crush]")
{
    auto d = makeDsp ({ 1.0f, 1.0f, 1.0f, true });
    const auto ref = sine (4096, 0.8f);
    auto s = ref;
    run (d, s);
    for (size_t i = 0; i < s.l.size(); ++i)
    {
        REQUIRE (s.l[i] == Catch::Approx (ref.l[i]).margin (1.0e-6));
        REQUIRE (s.r[i] == Catch::Approx (ref.r[i]).margin (1.0e-6));
    }
}

TEST_CASE ("processing does change the signal and never boosts much", "[crush]")
{
    auto d = makeDsp ({ 0.8f, 0.5f, 1.0f, false });
    const auto ref = sine (8192, 0.5f);
    auto s = ref;
    run (d, s);

    double diff = 0.0, inSq = 0.0, outSq = 0.0;
    for (size_t i = 0; i < s.l.size(); ++i)
    {
        diff += std::abs (s.l[i] - ref.l[i]);
        inSq += (double) ref.l[i] * ref.l[i];
        outSq += (double) s.l[i] * s.l[i];
    }
    REQUIRE (diff > 1.0);
    REQUIRE (std::sqrt (outSq) <= std::sqrt (inSq) * 2.0); // auto compensation keeps it in check
}
