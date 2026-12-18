#pragma once

#include "Theme.h"

#include <juce_audio_processors/juce_audio_processors.h>

struct LevelMeter;

namespace aurora
{
/**
    The living centre of the UI: a luminous, breathing orb.
      - its glow follows the output level
      - its outline wobbles with the modulation settings
      - every transient in the input launches a ripple; ripples travel at a
        speed set by "Size" and fade with the "Decay" time
      - freeze turns it icy and stills the ripples
*/
class AuraVisualizer final : public juce::Component, private juce::Timer
{
public:
    AuraVisualizer (const LevelMeter& meter, juce::AudioProcessorValueTreeState& state);
    ~AuraVisualizer() override;

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    juce::Path makeBlob (juce::Point<float> centre, float radius, float amount, float phase, int seed) const;

    struct Ripple
    {
        float radius = 0.0f;
        float alpha = 0.0f;
        float hue = 0.0f;
    };

    const LevelMeter& meter;
    std::atomic<float>* decay;
    std::atomic<float>* size;
    std::atomic<float>* modRate;
    std::atomic<float>* modDepth;
    std::atomic<float>* mix;
    std::atomic<float>* freeze;
    std::atomic<float>* algorithm;

    std::array<Ripple, 14> ripples {};
    size_t nextRipple = 0;
    float time = 0.0f, phase = 0.0f;
    float inEnv = 0.0f, inSlow = 0.0f, outEnv = 0.0f;
    float freezeAmount = 0.0f;
    float rippleCooldown = 0.0f;
};
} // namespace aurora
