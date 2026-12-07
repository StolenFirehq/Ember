#pragma once

#include <juce_core/juce_core.h>
#include <array>

namespace stolenfire
{
// Lock-free single-producer (audio) / single-consumer (UI) sample ring.
// Producer drops samples when full; UI reads whatever is available.
template <int Capacity>
class SampleFifo
{
public:
    void push (const float* data, int num) noexcept
    {
        const auto scope = fifo.write (num);
        if (scope.blockSize1 > 0) std::copy (data, data + scope.blockSize1, buffer.begin() + scope.startIndex1);
        if (scope.blockSize2 > 0) std::copy (data + scope.blockSize1, data + scope.blockSize1 + scope.blockSize2, buffer.begin() + scope.startIndex2);
    }

    // Returns number of samples copied into dest (<= maxNum).
    int pull (float* dest, int maxNum) noexcept
    {
        const auto scope = fifo.read (juce::jmin (maxNum, fifo.getNumReady()));
        if (scope.blockSize1 > 0) std::copy (buffer.begin() + scope.startIndex1, buffer.begin() + scope.startIndex1 + scope.blockSize1, dest);
        if (scope.blockSize2 > 0) std::copy (buffer.begin() + scope.startIndex2, buffer.begin() + scope.startIndex2 + scope.blockSize2, dest + scope.blockSize1);
        return scope.blockSize1 + scope.blockSize2;
    }

private:
    juce::AbstractFifo fifo { Capacity };
    std::array<float, Capacity> buffer {};
};
} // namespace stolenfire
