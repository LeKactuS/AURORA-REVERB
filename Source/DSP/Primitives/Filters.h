#pragma once

#include <algorithm>
#include <cmath>

namespace aurora::dsp
{
inline constexpr float kPi    = 3.14159265358979f;
inline constexpr float kTwoPi = 6.28318530717959f;

/** One-pole lowpass, y = (1-a)x + a*y. Unity gain at DC. Used for damping. */
class OnePoleLowpass
{
public:
    void setCutoff (float hz, float sampleRate) noexcept
    {
        hz = std::clamp (hz, 10.0f, 0.49f * sampleRate);
        a = std::exp (-kTwoPi * hz / sampleRate);
    }

    /** a = 0 means a straight pass-through (used by freeze). */
    void setCoefficient (float coeff) noexcept { a = coeff; }

    float process (float x) noexcept
    {
        z = x + a * (z - x);
        return z;
    }

    void reset() noexcept { z = 0.0f; }

private:
    float a = 0.0f, z = 0.0f;
};

/**
    2-pole state variable filter, TPT topology (Zavalishin).
    Stable under fast modulation, one instance gives LP/HP/BP.
*/
class StateVariableFilter
{
public:
    enum class Mode { lowpass, highpass, bandpass };

    void setMode (Mode m) noexcept { mode = m; }

    void setCutoff (float hz, float sampleRate, float q = 0.7071f) noexcept
    {
        hz = std::clamp (hz, 10.0f, 0.49f * sampleRate);
        g = std::tan (kPi * hz / sampleRate);
        k = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k));
    }

    float process (float x) noexcept
    {
        const float v3 = x - s2;
        const float v1 = a1 * (s1 + g * v3);
        const float v2 = s2 + g * v1;
        s1 = 2.0f * v1 - s1;
        s2 = 2.0f * v2 - s2;

        switch (mode)
        {
            case Mode::lowpass:  return v2;
            case Mode::bandpass: return v1;
            case Mode::highpass: break;
        }
        return x - k * v1 - v2;
    }

    void reset() noexcept { s1 = s2 = 0.0f; }

private:
    Mode mode = Mode::lowpass;
    float g = 0.0f, k = 1.414f, a1 = 1.0f, s1 = 0.0f, s2 = 0.0f;
};

/** Sine LFO with phase offset, frequency in Hz. */
class SineLfo
{
public:
    void prepare (float sr) noexcept { sampleRate = sr; }
    void setPhase (float normalisedPhase) noexcept { phase = normalisedPhase - std::floor (normalisedPhase); }
    void setRate (float hz) noexcept { increment = hz / sampleRate; }

    float next() noexcept
    {
        const float out = std::sin (kTwoPi * phase);
        phase += increment;
        if (phase >= 1.0f)
            phase -= 1.0f;
        return out;
    }

private:
    float sampleRate = 44100.0f, phase = 0.0f, increment = 0.0f;
};

/** Linear-ramp parameter smoother (avoids zipper noise / clicks). */
class Smoother
{
public:
    void prepare (float sampleRate, float rampSeconds) noexcept
    {
        rampLength = std::max (1, (int) (sampleRate * rampSeconds));
    }

    void snapTo (float v) noexcept
    {
        current = target = v;
        remaining = 0;
    }

    void setTarget (float v) noexcept
    {
        if (v == target)
            return;
        target = v;
        remaining = rampLength;
        step = (target - current) / (float) rampLength;
    }

    float next() noexcept
    {
        if (remaining > 0)
        {
            current += step;
            if (--remaining == 0)
                current = target;
        }
        return current;
    }

    float getCurrent() const noexcept { return current; }
    float getTarget() const noexcept { return target; }
    bool isSmoothing() const noexcept { return remaining > 0; }

private:
    float current = 0.0f, target = 0.0f, step = 0.0f;
    int rampLength = 1, remaining = 0;
};
} // namespace aurora::dsp
