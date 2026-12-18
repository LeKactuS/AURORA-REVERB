#pragma once

#include "ReverbAlgorithm.h"
#include "../Primitives/Allpass.h"
#include "../Primitives/DelayLine.h"
#include "../Primitives/Filters.h"

#include <array>

namespace aurora::dsp
{
/**
    HALL: 8-line Feedback Delay Network.

    in -> 4 allpass diffusers -> [ 8 modulated delay lines ]
                                   |  damping lowpass + decay gain
                                   |  Householder 8x8 mixing matrix
                                   +-> back into the lines
    Outputs are taken from the lines with orthogonal sign patterns
    (decorrelated L/R = wide stereo image).
*/
class FdnHall final : public ReverbAlgorithm
{
public:
    static constexpr int N = 8;

    void prepare (double sampleRate) override;
    void reset() override;
    void setParams (const TailParams& params) override;
    void process (const float* inL, const float* inR,
                  float* outL, float* outR, int numSamples) override;

private:
    float sr = 44100.0f;
    TailParams params;

    std::array<DelayLine, N> lines;
    std::array<OnePoleLowpass, N> damping;
    std::array<SineLfo, N> lfos;
    std::array<float, N> gains {};

    static constexpr int kDiffusers = 4;
    std::array<Allpass, kDiffusers> diffL, diffR;

    float sizeScale = 1.0f;        // smoothed per sample
    float sizeScaleTarget = 1.0f;
    float sizeSmoothCoeff = 0.999f;
    float inputGain = 1.0f;        // ramps to 0 when frozen
    float modDepthSamples = 0.0f;
};
} // namespace aurora::dsp
