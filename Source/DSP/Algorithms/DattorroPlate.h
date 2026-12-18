#pragma once

#include "ReverbAlgorithm.h"
#include "../Primitives/Allpass.h"
#include "../Primitives/DelayLine.h"
#include "../Primitives/Filters.h"

#include <array>

namespace aurora::dsp
{
/**
    PLATE: Jon Dattorro's figure-of-eight tank (JAES 1997, "Effect Design part 1").

    in -> bandwidth lowpass -> 4 input diffusers -> tank
    tank = two cross-coupled halves, each:
        modulated allpass -> delay -> damping -> *decay -> allpass -> delay -> *decay
    Stereo output = 7 signed taps per side spread across the tank.

    Very dense, bright, fast build-up: the classic "plate" sound.
*/
class DattorroPlate final : public ReverbAlgorithm
{
public:
    void prepare (double sampleRate) override;
    void reset() override;
    void setParams (const TailParams& params) override;
    void process (const float* inL, const float* inR,
                  float* outL, float* outR, int numSamples) override;

private:
    struct Half
    {
        Allpass modAllpass;   // decay diffusion 1, modulated
        DelayLine delay1;
        OnePoleLowpass damping;
        Allpass allpass2;     // decay diffusion 2
        DelayLine delay2;
        SineLfo lfo;
        float delay1Len = 1.0f, delay2Len = 1.0f;
    };

    float sr = 44100.0f;
    float scale = 1.0f;          // sampleRate / 29761 (Dattorro's design rate)
    TailParams params;

    OnePoleLowpass bandwidth;
    std::array<Allpass, 4> inputDiffusers;
    std::array<Half, 2> halves;

    float decay = 0.5f;
    float sizeScale = 1.0f, sizeScaleTarget = 1.0f, sizeSmoothCoeff = 0.999f;
    float modExcursion = 0.0f;
    float inputGain = 1.0f;

    int tapScaled (int samplesAt29761) const noexcept;
};
} // namespace aurora::dsp
