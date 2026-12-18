#pragma once

#include "DSP/ReverbEngine.h"

#include <string_view>

/**
    Parameter IDs, default values and the mapping "parameter value -> engine
    units". JUCE-free so that offline tools (tests, renderer) share them with
    the plugin.
*/
namespace aurora
{
/** Never rename an ID: they are saved in projects and presets. */
namespace ParamID
{
    inline constexpr auto algorithm = "algorithm";
    inline constexpr auto mix       = "mix";
    inline constexpr auto predelay  = "predelay";
    inline constexpr auto size      = "size";
    inline constexpr auto decay     = "decay";
    inline constexpr auto damping   = "damping";
    inline constexpr auto diffusion = "diffusion";
    inline constexpr auto early     = "early";
    inline constexpr auto modRate   = "modRate";
    inline constexpr auto modDepth  = "modDepth";
    inline constexpr auto lowCut    = "lowCut";
    inline constexpr auto highCut   = "highCut";
    inline constexpr auto width     = "width";
    inline constexpr auto output    = "output";
    inline constexpr auto freeze    = "freeze";
} // namespace ParamID

struct ParamValue
{
    const char* id;
    float value; // in the parameter's own unit (%, ms, s, Hz, dB, index, 0/1)
};

/** Default value of every parameter (single source of truth). */
inline constexpr ParamValue kDefaultValues[] {
    { ParamID::algorithm, 0.0f },   { ParamID::mix, 30.0f },        { ParamID::predelay, 20.0f },
    { ParamID::size, 60.0f },       { ParamID::decay, 2.8f },       { ParamID::damping, 7000.0f },
    { ParamID::diffusion, 75.0f },  { ParamID::early, 40.0f },      { ParamID::modRate, 0.6f },
    { ParamID::modDepth, 30.0f },   { ParamID::lowCut, 100.0f },    { ParamID::highCut, 12000.0f },
    { ParamID::width, 100.0f },     { ParamID::output, 0.0f },      { ParamID::freeze, 0.0f },
};

inline float defaultValue (std::string_view id)
{
    for (const auto& p : kDefaultValues)
        if (id == p.id)
            return p.value;
    return 0.0f;
}

/** Writes one parameter value (own unit) into engine params (physical units). */
inline void applyParam (dsp::EngineParams& p, std::string_view id, float v)
{
    using namespace ParamID;
    if      (id == algorithm) p.algorithm         = (int) (v + 0.5f);
    else if (id == mix)       p.mix               = v * 0.01f;
    else if (id == predelay)  p.predelayMs        = v;
    else if (id == early)     p.earlyLevel        = v * 0.01f;
    else if (id == lowCut)    p.lowCutHz          = v;
    else if (id == highCut)   p.highCutHz         = v;
    else if (id == width)     p.width             = v * 0.01f;
    else if (id == output)    p.outputDb          = v;
    else if (id == size)      p.tail.size         = v * 0.01f;
    else if (id == decay)     p.tail.decaySeconds = v;
    else if (id == damping)   p.tail.dampingHz    = v;
    else if (id == diffusion) p.tail.diffusion    = v * 0.01f;
    else if (id == modRate)   p.tail.modRateHz    = v;
    else if (id == modDepth)  p.tail.modDepth     = v * 0.01f;
    else if (id == freeze)    p.tail.freeze       = v > 0.5f;
}

/** Engine params for the plugin defaults. */
inline dsp::EngineParams defaultEngineParams()
{
    dsp::EngineParams p;
    for (const auto& d : kDefaultValues)
        applyParam (p, d.id, d.value);
    return p;
}
} // namespace aurora
