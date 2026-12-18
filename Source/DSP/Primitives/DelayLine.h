#pragma once

#include <cmath>
#include <vector>

namespace aurora::dsp
{
/**
    Circular delay line with a power-of-two buffer.

    All memory is allocated in prepare(); write()/read*() never allocate,
    so they are safe to call on the audio thread.
*/
class DelayLine
{
public:
    /** Allocates room for at least maxDelaySamples (+ interpolation headroom). */
    void prepare (int maxDelaySamples)
    {
        int size = 1;
        while (size < maxDelaySamples + 4)
            size <<= 1;

        buffer.assign ((size_t) size, 0.0f);
        mask = size - 1;
        writePos = 0;
    }

    void reset()
    {
        std::fill (buffer.begin(), buffer.end(), 0.0f);
        writePos = 0;
    }

    int capacity() const noexcept { return mask - 3; }

    void write (float x) noexcept
    {
        buffer[(size_t) writePos] = x;
        writePos = (writePos + 1) & mask;
    }

    /** Integer delay, 1 = the sample written by the last write(). */
    float read (int delay) const noexcept
    {
        return buffer[(size_t) ((writePos - delay) & mask)];
    }

    /** Fractional delay, 4-point Hermite interpolation (smooth for modulation). */
    float readHermite (float delay) const noexcept
    {
        const auto whole = (int) delay;
        const auto frac  = delay - (float) whole;

        const float xm1 = read (whole - 1 < 1 ? 1 : whole - 1);
        const float x0  = read (whole);
        const float x1  = read (whole + 1);
        const float x2  = read (whole + 2);

        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * frac + c2) * frac + c1) * frac + x0;
    }

private:
    std::vector<float> buffer;
    int mask = 0;
    int writePos = 0;
};
} // namespace aurora::dsp
