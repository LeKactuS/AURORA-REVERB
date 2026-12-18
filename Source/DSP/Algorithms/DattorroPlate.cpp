#include "DattorroPlate.h"

#include <cmath>

namespace aurora::dsp
{
namespace
{
    constexpr float kDesignRate = 29761.0f;

    // Tank lengths from the paper (samples at 29761 Hz): [half][element]
    constexpr float kModApLen[2]  { 672.0f, 908.0f };
    constexpr float kDelay1Len[2] { 4453.0f, 4217.0f };
    constexpr float kAp2Len[2]    { 1800.0f, 2656.0f };
    constexpr float kDelay2Len[2] { 3720.0f, 3163.0f };
    constexpr std::array<float, 4> kInputDiffLen { 142.0f, 107.0f, 379.0f, 277.0f };

    constexpr float kLoopLength = 672 + 4453 + 1800 + 3720 + 908 + 4217 + 2656 + 3163;

    constexpr float kMaxSizeScale = 1.5f;
    constexpr float kMaxExcursion = 32.0f;  // samples at design rate (paper uses 16)
    constexpr float kOutputGain   = 0.38f;  // loudness normalisation (see tests)

    float sizeToScale (float size) { return 0.5f + 1.0f * size; }
} // namespace

int DattorroPlate::tapScaled (int samplesAt29761) const noexcept
{
    return std::max (1, (int) ((float) samplesAt29761 * scale * sizeScale));
}

void DattorroPlate::prepare (double sampleRate)
{
    sr = (float) sampleRate;
    scale = sr / kDesignRate;

    for (size_t i = 0; i < inputDiffusers.size(); ++i)
    {
        inputDiffusers[i].prepare ((int) std::ceil (kInputDiffLen[i] * scale) + 2);
        inputDiffusers[i].setDelay (kInputDiffLen[i] * scale);
    }

    for (size_t h = 0; h < 2; ++h)
    {
        auto& half = halves[h];
        const float maxScale = scale * kMaxSizeScale;
        half.modAllpass.prepare ((int) std::ceil (kModApLen[h] * maxScale + 2.0f * kMaxExcursion * scale) + 4);
        half.delay1.prepare ((int) std::ceil (kDelay1Len[h] * maxScale) + 2);
        half.allpass2.prepare ((int) std::ceil (kAp2Len[h] * maxScale) + 2);
        half.delay2.prepare ((int) std::ceil (kDelay2Len[h] * maxScale) + 2);
        half.lfo.prepare (sr);
        half.lfo.setPhase (h == 0 ? 0.0f : 0.25f);
    }

    bandwidth.setCutoff (std::min (16000.0f, 0.45f * sr), sr);
    sizeSmoothCoeff = std::exp (-1.0f / (0.06f * sr));
    sizeScale = sizeScaleTarget = sizeToScale (params.size);
    reset();
}

void DattorroPlate::reset()
{
    bandwidth.reset();
    for (auto& d : inputDiffusers)
        d.reset();

    for (auto& h : halves)
    {
        h.modAllpass.reset();
        h.delay1.reset();
        h.damping.reset();
        h.allpass2.reset();
        h.delay2.reset();
    }
    inputGain = params.freeze ? 0.0f : 1.0f;
}

void DattorroPlate::setParams (const TailParams& p)
{
    params = p;
    sizeScaleTarget = sizeToScale (p.size);

    // Signal crossing the whole figure-of-eight meets the decay multiplier 4 times.
    const float loopSeconds = kLoopLength * sizeScale / kDesignRate;
    const float rt60 = std::max (0.05f, p.decaySeconds);
    decay = p.freeze ? 1.0f : std::min (0.9995f, std::pow (0.001f, loopSeconds / (4.0f * rt60)));

    const float g1 = 0.75f * p.diffusion;
    const float g2 = 0.625f * p.diffusion;
    inputDiffusers[0].setGain (g1);
    inputDiffusers[1].setGain (g1);
    inputDiffusers[2].setGain (g2);
    inputDiffusers[3].setGain (g2);

    for (auto& h : halves)
    {
        h.modAllpass.setGain (-0.7f);
        h.allpass2.setGain (0.5f);
        h.lfo.setRate (p.modRateHz);

        if (p.freeze)
            h.damping.setCoefficient (0.0f);
        else
            h.damping.setCutoff (p.dampingHz, sr);
    }

    modExcursion = p.modDepth * kMaxExcursion * scale;
}

void DattorroPlate::process (const float* inL, const float* inR, float* outL, float* outR, int numSamples)
{
    const float inputTarget = params.freeze ? 0.0f : 1.0f;
    const float inputStep   = 1.0f / (0.02f * sr);

    auto& L = halves[0];
    auto& R = halves[1];

    for (int n = 0; n < numSamples; ++n)
    {
        sizeScale = sizeScaleTarget + sizeSmoothCoeff * (sizeScale - sizeScaleTarget);

        if (inputGain < inputTarget)      inputGain = std::min (inputTarget, inputGain + inputStep);
        else if (inputGain > inputTarget) inputGain = std::max (inputTarget, inputGain - inputStep);

        // --- input section
        float x = bandwidth.process ((inL[n] + inR[n]) * 0.5f * inputGain);
        for (auto& d : inputDiffusers)
            x = d.process (x);

        // --- tank: each half is fed by the other half's output (figure of eight)
        const float sizeFactor = scale * sizeScale;
        const float fromR = R.delay2.readHermite (kDelay2Len[1] * sizeFactor) * decay;
        const float fromL = L.delay2.readHermite (kDelay2Len[0] * sizeFactor) * decay;

        for (size_t h = 0; h < 2; ++h)
        {
            auto& half = halves[h];
            const float in = x + (h == 0 ? fromR : fromL);

            half.modAllpass.setDelay (kModApLen[h] * sizeFactor + modExcursion);
            const float a = half.modAllpass.processModulated (in, modExcursion * half.lfo.next());

            const float b = half.delay1.readHermite (kDelay1Len[h] * sizeFactor);
            half.delay1.write (a);

            const float c = half.damping.process (b) * decay;

            half.allpass2.setDelay (kAp2Len[h] * sizeFactor);
            const float d = half.allpass2.process (c);

            half.delay2.write (d);
        }

        // --- output taps (positions from the paper, scaled)
        float yl = R.delay1.read (tapScaled (266))
                 + R.delay1.read (tapScaled (2974))
                 - R.allpass2.tap (tapScaled (1913))
                 + R.delay2.read (tapScaled (1996))
                 - L.delay1.read (tapScaled (1990))
                 - L.allpass2.tap (tapScaled (187))
                 - L.delay2.read (tapScaled (1066));

        float yr = L.delay1.read (tapScaled (353))
                 + L.delay1.read (tapScaled (3627))
                 - L.allpass2.tap (tapScaled (1228))
                 + L.delay2.read (tapScaled (2673))
                 - R.delay1.read (tapScaled (2111))
                 - R.allpass2.tap (tapScaled (335))
                 - R.delay2.read (tapScaled (121));

        outL[n] = yl * kOutputGain;
        outR[n] = yr * kOutputGain;
    }
}
} // namespace aurora::dsp
