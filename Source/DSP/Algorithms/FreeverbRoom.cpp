#include "FreeverbRoom.h"

#include <cmath>

namespace aurora::dsp
{
namespace
{
    // Original Freeverb tunings, in samples at 44.1 kHz.
    constexpr std::array<int, 8> kCombTuning { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
    constexpr std::array<int, 4> kAllpassTuning { 556, 441, 341, 225 };
    constexpr int kStereoSpread = 23;

    constexpr float kMaxSizeScale = 1.6f;
    constexpr float kOutputGain   = 0.11f; // loudness normalisation (see tests)

    float sizeToScale (float size) { return 0.4f + 1.2f * size; }
} // namespace

void FreeverbRoom::prepare (double sampleRate)
{
    sr = (float) sampleRate;
    const float rateScale = sr / 44100.0f;

    for (size_t ch = 0; ch < 2; ++ch)
    {
        const int spread = ch == 0 ? 0 : kStereoSpread;

        for (size_t i = 0; i < (size_t) kCombs; ++i)
            channels[ch].combs[i].line.prepare ((int) std::ceil ((float) (kCombTuning[i] + spread) * rateScale * kMaxSizeScale) + 2);

        for (size_t i = 0; i < (size_t) kAllpasses; ++i)
        {
            auto& ap = channels[ch].allpasses[i];
            const float len = (float) (kAllpassTuning[i] + spread) * rateScale;
            ap.prepare ((int) std::ceil (len) + 2);
            ap.setDelay (len);
        }
    }

    sizeSmoothCoeff = std::exp (-1.0f / (0.06f * sr));
    sizeScale = sizeScaleTarget = sizeToScale (params.size);
    reset();
}

void FreeverbRoom::reset()
{
    for (auto& ch : channels)
    {
        for (auto& c : ch.combs)
        {
            c.line.reset();
            c.damping.reset();
        }
        for (auto& a : ch.allpasses)
            a.reset();
    }
    inputGain = params.freeze ? 0.0f : 1.0f;
}

void FreeverbRoom::setParams (const TailParams& p)
{
    params = p;
    sizeScaleTarget = sizeToScale (p.size);

    const float rateScale = sr / 44100.0f;
    const float rt60 = std::max (0.05f, p.decaySeconds);

    for (size_t ch = 0; ch < 2; ++ch)
    {
        const int spread = ch == 0 ? 0 : kStereoSpread;

        for (size_t i = 0; i < (size_t) kCombs; ++i)
        {
            auto& c = channels[ch].combs[i];
            const float len = (float) (kCombTuning[i] + spread) * rateScale * sizeScale;

            if (p.freeze)
            {
                c.feedback = 1.0f;
                c.damping.setCoefficient (0.0f);
            }
            else
            {
                c.feedback = std::min (0.995f, std::pow (10.0f, -3.0f * len / (rt60 * sr)));
                c.damping.setCutoff (p.dampingHz, sr);
            }
        }

        for (auto& ap : channels[ch].allpasses)
            ap.setGain (0.3f + 0.4f * p.diffusion);
    }
}

void FreeverbRoom::process (const float* inL, const float* inR, float* outL, float* outR, int numSamples)
{
    const float rateScale   = sr / 44100.0f;
    const float inputTarget = params.freeze ? 0.0f : 1.0f;
    const float inputStep   = 1.0f / (0.02f * sr);

    for (int n = 0; n < numSamples; ++n)
    {
        sizeScale = sizeScaleTarget + sizeSmoothCoeff * (sizeScale - sizeScaleTarget);

        if (inputGain < inputTarget)      inputGain = std::min (inputTarget, inputGain + inputStep);
        else if (inputGain > inputTarget) inputGain = std::max (inputTarget, inputGain - inputStep);

        // Freeverb feeds the same mono sum to both channels; the spread decorrelates them.
        const float input = (inL[n] + inR[n]) * 0.5f * inputGain;

        for (size_t ch = 0; ch < 2; ++ch)
        {
            auto& c = channels[ch];
            const int spread = ch == 0 ? 0 : kStereoSpread;

            float acc = 0.0f;
            for (size_t i = 0; i < (size_t) kCombs; ++i)
            {
                c.combs[i].length = (float) (kCombTuning[i] + spread) * rateScale * sizeScale;
                acc += c.combs[i].process (input);
            }

            for (auto& ap : c.allpasses)
                acc = ap.process (acc);

            (ch == 0 ? outL : outR)[n] = acc * kOutputGain;
        }
    }
}
} // namespace aurora::dsp
