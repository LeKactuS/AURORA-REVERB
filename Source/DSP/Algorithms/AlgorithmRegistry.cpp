#include "AlgorithmRegistry.h"

#include "DattorroPlate.h"
#include "FdnHall.h"
#include "FreeverbRoom.h"

namespace aurora::dsp
{
const std::vector<AlgorithmInfo>& algorithmRegistry()
{
    // APPEND ONLY (the index is saved in projects and presets).
    static const std::vector<AlgorithmInfo> registry {
        { "Hall",  "8-line feedback delay network: smooth, wide, natural",
          [] { return std::make_unique<FdnHall>(); } },
        { "Room",  "Freeverb (Schroeder/Moorer): compact, slightly grainy",
          [] { return std::make_unique<FreeverbRoom>(); } },
        { "Plate", "Dattorro plate: dense, bright, instant build-up",
          [] { return std::make_unique<DattorroPlate>(); } },
        // { "Shimmer", "...", [] { return std::make_unique<ShimmerHall>(); } },
    };
    return registry;
}
} // namespace aurora::dsp
