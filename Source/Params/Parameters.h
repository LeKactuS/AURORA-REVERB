#pragma once

#include "DSP/ReverbEngine.h"
#include "ParamIDs.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace aurora
{

/** Bump when adding parameters (lets hosts know the layout changed). */
inline constexpr int kParamVersion = 1;

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

/**
    Lock-free access to the raw parameter values from the audio thread,
    converted to the engine's physical units.
*/
class ParameterSnapshot
{
public:
    explicit ParameterSnapshot (juce::AudioProcessorValueTreeState& state);
    dsp::EngineParams read() const noexcept;

private:
    std::atomic<float>* algorithm;
    std::atomic<float>* mix;
    std::atomic<float>* predelay;
    std::atomic<float>* size;
    std::atomic<float>* decay;
    std::atomic<float>* damping;
    std::atomic<float>* diffusion;
    std::atomic<float>* early;
    std::atomic<float>* modRate;
    std::atomic<float>* modDepth;
    std::atomic<float>* lowCut;
    std::atomic<float>* highCut;
    std::atomic<float>* width;
    std::atomic<float>* output;
    std::atomic<float>* freeze;
};
} // namespace aurora
