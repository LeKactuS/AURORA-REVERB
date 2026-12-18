#pragma once

#include "ReverbAlgorithm.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace aurora::dsp
{
struct AlgorithmInfo
{
    std::string name;        // shown in the UI and in the host's automation list
    std::string description; // tooltip
    std::function<std::unique_ptr<ReverbAlgorithm>()> create;
};

/**
    All available algorithms, in UI order.
    APPEND ONLY: the index is stored in the host project / presets, so
    re-ordering would change the sound of existing sessions.
*/
const std::vector<AlgorithmInfo>& algorithmRegistry();
} // namespace aurora::dsp
