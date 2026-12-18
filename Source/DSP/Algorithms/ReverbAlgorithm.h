#pragma once

namespace aurora::dsp
{
/** Parameters that every late-reverb ("tail") algorithm understands. */
struct TailParams
{
    float decaySeconds = 2.5f;   // RT60: time for the tail to fall by 60 dB
    float size         = 0.5f;   // 0..1, scales the delay lengths
    float dampingHz    = 8000.f; // cutoff of the lowpass inside the feedback loop
    float diffusion    = 0.7f;   // 0..1, density of the echoes
    float modRateHz    = 0.6f;   // speed of the delay modulation
    float modDepth     = 0.3f;   // 0..1, depth of the delay modulation
    bool  freeze       = false;  // infinite sustain, input muted
};

/**
    Interface for a late-reverb algorithm.

    To add a new algorithm:
      1. derive from ReverbAlgorithm (see FdnHall, FreeverbRoom, DattorroPlate),
      2. append ONE line to the registry in AlgorithmRegistry.cpp.
    The parameter list, the UI selector and the factory presets pick it up
    automatically.

    Contract:
      - prepare() may allocate; everything else runs on the audio thread
        and must not allocate, lock, or do I/O.
      - process() is called with blocks of at most ReverbEngine::kMaxChunk
        samples and must write a 100% wet stereo signal.
      - output level should be roughly normalised: a white-noise input should
        give a similar loudness whatever the algorithm (tests/DspTests checks it).
*/
class ReverbAlgorithm
{
public:
    virtual ~ReverbAlgorithm() = default;

    virtual void prepare (double sampleRate) = 0;
    virtual void reset() = 0;

    /** Called once per processed chunk, before process(). */
    virtual void setParams (const TailParams& params) = 0;

    virtual void process (const float* inL, const float* inR,
                          float* outL, float* outR, int numSamples) = 0;
};
} // namespace aurora::dsp
