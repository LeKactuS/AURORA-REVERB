#pragma once

#include "Params/ParamIDs.h"

#include <initializer_list>
#include <vector>

/** Factory presets, JUCE-free (used by the plugin and the offline renderer). */
namespace aurora
{
struct FactoryPreset
{
    const char* name;
    std::vector<ParamValue> values; // parameters not listed keep their default
};

inline const std::vector<FactoryPreset>& factoryPresets()
{
    using namespace ParamID;
    // algorithm indices (see AlgorithmRegistry.cpp)
    constexpr float hall = 0.0f, room = 1.0f, plate = 2.0f;

    static const std::vector<FactoryPreset> presets {
        { "Init", {} },
        { "Aurora Hall", { { algorithm, hall }, { decay, 4.5f }, { size, 80 }, { predelay, 35 }, { damping, 6000 },
                           { diffusion, 80 }, { early, 30 }, { modRate, 0.5f }, { modDepth, 40 },
                           { lowCut, 150 }, { highCut, 11000 }, { width, 120 }, { mix, 35 } } },
        { "Vocal Plate", { { algorithm, plate }, { decay, 1.8f }, { size, 45 }, { predelay, 60 }, { damping, 9000 },
                           { diffusion, 70 }, { early, 0 }, { modRate, 0.8f }, { modDepth, 20 },
                           { lowCut, 250 }, { highCut, 9000 }, { width, 110 }, { mix, 25 } } },
        { "Shiny Snare Plate", { { algorithm, plate }, { decay, 1.2f }, { size, 35 }, { predelay, 0 }, { damping, 14000 },
                                 { diffusion, 85 }, { early, 0 }, { lowCut, 400 }, { highCut, 16000 }, { mix, 22 } } },
        { "Tight Room", { { algorithm, room }, { decay, 0.7f }, { size, 30 }, { predelay, 5 }, { damping, 5000 },
                          { diffusion, 60 }, { early, 70 }, { lowCut, 100 }, { highCut, 10000 }, { width, 90 }, { mix, 20 } } },
        { "Drum Ambience", { { algorithm, room }, { decay, 1.1f }, { size, 50 }, { predelay, 10 }, { damping, 7000 },
                             { early, 80 }, { lowCut, 300 }, { highCut, 8000 }, { mix, 18 } } },
        { "Neon Cathedral", { { algorithm, hall }, { decay, 12.0f }, { size, 100 }, { predelay, 80 }, { damping, 4500 },
                              { diffusion, 90 }, { early, 20 }, { modRate, 0.3f }, { modDepth, 60 },
                              { lowCut, 200 }, { highCut, 8000 }, { width, 140 }, { mix, 45 } } },
        { "Dream Pad Wash", { { algorithm, hall }, { decay, 20.0f }, { size, 95 }, { predelay, 120 }, { damping, 3500 },
                              { diffusion, 100 }, { early, 0 }, { modRate, 0.15f }, { modDepth, 80 },
                              { lowCut, 250 }, { highCut, 7000 }, { width, 150 }, { mix, 60 } } },
        { "Warped Tape Space", { { algorithm, hall }, { decay, 2.2f }, { size, 55 }, { predelay, 25 }, { damping, 2500 },
                                 { diffusion, 65 }, { early, 35 }, { modRate, 2.5f }, { modDepth, 85 },
                                 { lowCut, 300 }, { highCut, 4000 }, { width, 70 }, { mix, 35 } } },
    };
    return presets;
}

/** Engine params for a factory preset. */
inline dsp::EngineParams engineParamsFor (const FactoryPreset& preset)
{
    auto p = defaultEngineParams();
    for (const auto& v : preset.values)
        applyParam (p, v.id, v.value);
    return p;
}
} // namespace aurora
