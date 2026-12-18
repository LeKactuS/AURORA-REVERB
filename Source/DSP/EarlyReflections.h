#pragma once

#include "Primitives/Allpass.h"
#include "Primitives/DelayLine.h"

#include <array>
#include <cmath>

namespace aurora::dsp
{
/**
    Early reflections: a multi-tap delay. Each tap is one bounce on a wall.
    Tap times scale with the room size, so a bigger room spreads them out.
    A short allpass per side softens the taps into a "cluster".
*/
class EarlyReflections
{
public:
    static constexpr int kTaps = 8;

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        const float msToSamples = sr * 0.001f;
        const int maxSamples = (int) std::ceil (kMaxTapMs * kMaxScale * msToSamples) + 4;
        lineL.prepare (maxSamples);
        lineR.prepare (maxSamples);

        for (auto* ap : { &smearL, &smearR })
        {
            ap->prepare ((int) std::ceil (6.0f * msToSamples) + 2);
            ap->setGain (0.55f);
        }
        smearL.setDelay (4.7f * msToSamples);
        smearR.setDelay (5.3f * msToSamples);

        smoothCoeff = std::exp (-1.0f / (0.06f * sr));
        scale = scaleTarget;
        reset();
    }

    void reset()
    {
        lineL.reset();
        lineR.reset();
        smearL.reset();
        smearR.reset();
    }

    void setSize (float size01) noexcept { scaleTarget = 0.4f + (kMaxScale - 0.4f) * size01; }

    void process (float inL, float inR, float& outL, float& outR) noexcept
    {
        scale = scaleTarget + smoothCoeff * (scale - scaleTarget);
        lineL.write (inL);
        lineR.write (inR);

        const float msToSamples = sr * 0.001f * scale;
        float l = 0.0f, r = 0.0f;

        for (size_t k = 0; k < (size_t) kTaps; ++k)
        {
            // each side hears mostly its own wall, with a bit of the opposite one
            l += kGains[k] * (0.8f * lineL.readHermite (kTapsMsL[k] * msToSamples)
                            + 0.2f * lineR.readHermite (kTapsMsL[k] * msToSamples));
            r += kGains[k] * (0.8f * lineR.readHermite (kTapsMsR[k] * msToSamples)
                            + 0.2f * lineL.readHermite (kTapsMsR[k] * msToSamples));
        }

        outL = smearL.process (l);
        outR = smearR.process (r);
    }

private:
    static constexpr float kMaxScale = 1.6f;
    static constexpr float kMaxTapMs = 57.1f;
    static constexpr std::array<float, kTaps> kTapsMsL { 7.1f, 11.3f, 16.9f, 23.7f, 29.3f, 37.9f, 44.1f, 53.3f };
    static constexpr std::array<float, kTaps> kTapsMsR { 8.3f, 12.7f, 18.1f, 21.9f, 31.7f, 35.3f, 47.9f, 57.1f };
    static constexpr std::array<float, kTaps> kGains   { 0.80f, -0.66f, 0.55f, -0.46f, 0.38f, -0.31f, 0.26f, -0.21f };

    float sr = 44100.0f;
    DelayLine lineL, lineR;
    Allpass smearL, smearR;
    float scale = 1.0f, scaleTarget = 1.0f, smoothCoeff = 0.999f;
};
} // namespace aurora::dsp
