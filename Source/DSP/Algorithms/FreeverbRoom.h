#pragma once

#include "ReverbAlgorithm.h"
#include "../Primitives/Allpass.h"
#include "../Primitives/DelayLine.h"
#include "../Primitives/Filters.h"

#include <array>

namespace aurora::dsp
{
/**
    ROOM: Schroeder/Moorer reverb as in Jezar's "Freeverb".

    in -> 8 parallel lowpass-feedback comb filters -> 4 series allpasses -> out
    (one network per channel, right channel lengths offset by a "stereo spread").

    Simple and cheap, with a slightly grainy, early-digital character.
*/
class FreeverbRoom final : public ReverbAlgorithm
{
public:
    void prepare (double sampleRate) override;
    void reset() override;
    void setParams (const TailParams& params) override;
    void process (const float* inL, const float* inR,
                  float* outL, float* outR, int numSamples) override;

private:
    static constexpr int kCombs = 8;
    static constexpr int kAllpasses = 4;

    struct Comb
    {
        DelayLine line;
        OnePoleLowpass damping;
        float length = 1.0f;
        float feedback = 0.8f;

        float process (float x) noexcept
        {
            const float out = line.readHermite (length);
            line.write (x + damping.process (out) * feedback);
            return out;
        }
    };

    struct Channel
    {
        std::array<Comb, kCombs> combs;
        std::array<Allpass, kAllpasses> allpasses;
    };

    float sr = 44100.0f;
    TailParams params;
    std::array<Channel, 2> channels;
    float sizeScale = 1.0f, sizeScaleTarget = 1.0f, sizeSmoothCoeff = 0.999f;
    float inputGain = 1.0f;
};
} // namespace aurora::dsp
