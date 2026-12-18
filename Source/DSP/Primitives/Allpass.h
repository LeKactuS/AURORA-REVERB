#pragma once

#include "DelayLine.h"

namespace aurora::dsp
{
/**
    Schroeder allpass diffuser:
        w[n] = x[n] + g * w[n - D]
        y[n] = -g * w[n] + w[n - D]

    Flat magnitude response, but smears transients in time: this is what
    turns a handful of echoes into a dense "wash". The delay can be
    fractional and modulated (used by the plate's tank).
*/
class Allpass
{
public:
    void prepare (int maxDelaySamples) { line.prepare (maxDelaySamples); }
    void reset() { line.reset(); }

    void setDelay (float samples) noexcept { delay = samples; }
    void setGain (float g) noexcept { gain = g; }
    float getDelay() const noexcept { return delay; }

    float process (float x) noexcept
    {
        const float delayed = line.readHermite (delay);
        const float w = x + gain * delayed;
        line.write (w);
        return delayed - gain * w;
    }

    /** Same as process() but with an extra (modulation) offset in samples. */
    float processModulated (float x, float offset) noexcept
    {
        const float delayed = line.readHermite (delay + offset);
        const float w = x + gain * delayed;
        line.write (w);
        return delayed - gain * w;
    }

    /** Reads the internal line: used for multi-tap outputs (plate). */
    float tap (int samples) const noexcept { return line.read (samples); }

private:
    DelayLine line;
    float delay = 1.0f, gain = 0.5f;
};
} // namespace aurora::dsp
