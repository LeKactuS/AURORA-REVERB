#pragma once

#include "Algorithms/ReverbAlgorithm.h"
#include "EarlyReflections.h"
#include "Primitives/DelayLine.h"
#include "Primitives/Filters.h"

#include <array>
#include <memory>
#include <vector>

namespace aurora::dsp
{
/** Every value the engine needs, already in physical units. */
struct EngineParams
{
    int        algorithm   = 0;      // index in algorithmRegistry()
    TailParams tail;
    float      predelayMs  = 20.0f;
    float      earlyLevel  = 0.5f;   // 0..1
    float      lowCutHz    = 120.0f; // on the wet signal
    float      highCutHz   = 12000.0f;
    float      width       = 1.0f;   // 0 = mono, 1 = normal, 1.5 = extra wide
    float      mix         = 0.3f;   // 0 = dry, 1 = wet
    float      outputDb    = 0.0f;
};

/**
    Full reverb chain, independent of JUCE (unit-testable, portable):

      in ──┬────────────────────────────────────────────────┐ dry
           └─ pre-delay ─┬─ early reflections ──┐            │
                         └─ tail algorithm ─────┴─ wet EQ ─ width ─ mix ─ output gain

    Switching algorithm crossfades the old and new tail (no click).
*/
class ReverbEngine
{
public:
    static constexpr int kMaxChunk = 256;

    ReverbEngine();
    ~ReverbEngine();

    void prepare (double sampleRate);
    void reset();

    /** Audio thread: call once per host block, before process(). */
    void setParams (const EngineParams& p) noexcept { params = p; }

    /** In-place stereo processing, any block size. */
    void process (float* left, float* right, int numSamples) noexcept;

private:
    void processChunk (float* left, float* right, int numSamples) noexcept;

    double sampleRate = 44100.0;
    EngineParams params;

    std::vector<std::unique_ptr<ReverbAlgorithm>> algorithms;
    int activeAlgorithm = 0;
    int fadingAlgorithm = -1;   // previous algorithm while crossfading
    int fadeRemaining = 0, fadeLength = 1;

    DelayLine preDelayL, preDelayR;
    EarlyReflections early;
    StateVariableFilter lowCutL, lowCutR, highCutL, highCutR;

    Smoother preDelaySmoother, earlySmoother, widthSmoother, mixSmoother, gainSmoother, erInputSmoother;

    std::array<float, kMaxChunk> pdL {}, pdR {}, erL {}, erR {}, wetL {}, wetR {}, tmpL {}, tmpR {};
};
} // namespace aurora::dsp
