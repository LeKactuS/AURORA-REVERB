#include "FdnHall.h"

#include <cmath>

namespace aurora::dsp
{
namespace
{
    // Mutually "prime-ish" lengths so echoes never line up (no metallic ringing).
    constexpr std::array<float, FdnHall::N> kLineMs { 31.3f, 37.9f, 41.9f, 47.3f, 53.7f, 61.1f, 67.9f, 79.3f };
    constexpr std::array<float, 4> kDiffMsL { 4.31f, 3.13f, 11.73f, 8.93f };
    constexpr std::array<float, 4> kDiffMsR { 4.73f, 3.59f, 12.91f, 9.71f };

    // Input injection and output taps: orthogonal sign patterns.
    constexpr std::array<float, FdnHall::N> kInSign  { 1, -1,  1,  1, -1,  1, -1, -1 };
    constexpr std::array<float, FdnHall::N> kOutL    { 1, -1,  1, -1,  1, -1,  1, -1 };
    constexpr std::array<float, FdnHall::N> kOutR    { 1,  1, -1, -1,  1,  1, -1, -1 };

    constexpr float kMaxSizeScale = 2.0f;
    constexpr float kMaxModMs     = 1.5f;
    constexpr float kOutputGain   = 0.42f; // loudness normalisation (see tests)

    float sizeToScale (float size) { return 0.3f + 1.7f * size; }
} // namespace

void FdnHall::prepare (double sampleRate)
{
    sr = (float) sampleRate;
    const float msToSamples = sr * 0.001f;

    for (int i = 0; i < N; ++i)
    {
        lines[(size_t) i].prepare ((int) std::ceil ((kLineMs[(size_t) i] * kMaxSizeScale + kMaxModMs + 1.0f) * msToSamples));
        lfos[(size_t) i].prepare (sr);
        lfos[(size_t) i].setPhase ((float) i / (float) N);
    }

    for (size_t i = 0; i < kDiffusers; ++i)
    {
        diffL[i].prepare ((int) std::ceil (kDiffMsL[i] * msToSamples) + 2);
        diffR[i].prepare ((int) std::ceil (kDiffMsR[i] * msToSamples) + 2);
        diffL[i].setDelay (kDiffMsL[i] * msToSamples);
        diffR[i].setDelay (kDiffMsR[i] * msToSamples);
    }

    // ~60 ms glide when the size changes (tape-like pitch bend instead of clicks)
    sizeSmoothCoeff = std::exp (-1.0f / (0.06f * sr));
    sizeScale = sizeScaleTarget = sizeToScale (params.size);
    reset();
}

void FdnHall::reset()
{
    for (auto& l : lines)   l.reset();
    for (auto& d : damping) d.reset();
    for (auto& a : diffL)   a.reset();
    for (auto& a : diffR)   a.reset();
    inputGain = params.freeze ? 0.0f : 1.0f;
}

void FdnHall::setParams (const TailParams& p)
{
    params = p;
    sizeScaleTarget = sizeToScale (p.size);

    const float msToSamples = sr * 0.001f;
    const float rt60 = std::max (0.05f, p.decaySeconds);

    for (size_t i = 0; i < (size_t) N; ++i)
    {
        const float lenSamples = kLineMs[i] * sizeScale * msToSamples;

        if (p.freeze)
        {
            gains[i] = 1.0f;                    // lossless loop
            damping[i].setCoefficient (0.0f);   // no HF loss
        }
        else
        {
            // gain per pass so that the energy drops by 60 dB after rt60 seconds
            gains[i] = std::pow (10.0f, -3.0f * lenSamples / (rt60 * sr));
            damping[i].setCutoff (p.dampingHz, sr);
        }

        // each line gets a slightly different rate: no audible "wobble" pattern
        lfos[i].setRate (p.modRateHz * (1.0f + 0.073f * (float) i));
    }

    const float diffGain = 0.75f * p.diffusion;
    for (size_t i = 0; i < kDiffusers; ++i)
    {
        diffL[i].setGain (diffGain);
        diffR[i].setGain (diffGain);
    }

    modDepthSamples = p.modDepth * kMaxModMs * msToSamples;
}

void FdnHall::process (const float* inL, const float* inR, float* outL, float* outR, int numSamples)
{
    const float msToSamples = sr * 0.001f;
    const float inputTarget = params.freeze ? 0.0f : 1.0f;
    const float inputStep   = 1.0f / (0.02f * sr);

    std::array<float, N> taps {};

    for (int n = 0; n < numSamples; ++n)
    {
        sizeScale = sizeScaleTarget + sizeSmoothCoeff * (sizeScale - sizeScaleTarget);

        if (inputGain < inputTarget)      inputGain = std::min (inputTarget, inputGain + inputStep);
        else if (inputGain > inputTarget) inputGain = std::max (inputTarget, inputGain - inputStep);

        // 1. input diffusion
        float dl = inL[n] * inputGain;
        float dr = inR[n] * inputGain;
        for (size_t i = 0; i < kDiffusers; ++i)
        {
            dl = diffL[i].process (dl);
            dr = diffR[i].process (dr);
        }

        // 2. read the delay lines (modulated), damp, apply decay gain
        float sum = 0.0f, yl = 0.0f, yr = 0.0f;
        for (size_t i = 0; i < (size_t) N; ++i)
        {
            const float len = kLineMs[i] * sizeScale * msToSamples
                            + modDepthSamples * (1.0f + lfos[i].next());
            const float d = lines[i].readHermite (len);

            yl += d * kOutL[i];
            yr += d * kOutR[i];

            taps[i] = damping[i].process (d) * gains[i];
            sum += taps[i];
        }

        // 3. Householder reflection (orthogonal = energy preserving), feed back + inject input
        const float reflect = sum * (2.0f / (float) N);
        for (size_t i = 0; i < (size_t) N; ++i)
        {
            const float input = ((i & 1) == 0 ? dl : dr) * kInSign[i];
            lines[i].write (taps[i] - reflect + input);
        }

        outL[n] = yl * kOutputGain;
        outR[n] = yr * kOutputGain;
    }
}
} // namespace aurora::dsp
