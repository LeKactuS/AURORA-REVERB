#include "ReverbEngine.h"

#include "Algorithms/AlgorithmRegistry.h"

#include <algorithm>
#include <cmath>

namespace aurora::dsp
{
namespace
{
    constexpr float kMaxPreDelayMs = 500.0f;
    constexpr float kFadeSeconds   = 0.08f;
} // namespace

ReverbEngine::ReverbEngine()
{
    for (const auto& info : algorithmRegistry())
        algorithms.push_back (info.create());
}

ReverbEngine::~ReverbEngine() = default;

void ReverbEngine::prepare (double newSampleRate)
{
    sampleRate = newSampleRate;
    const auto sr = (float) sampleRate;

    for (auto& algo : algorithms)
    {
        algo->setParams (params.tail);
        algo->prepare (sampleRate);
    }

    const int maxPreDelay = (int) std::ceil (kMaxPreDelayMs * 0.001f * sr) + 4;
    preDelayL.prepare (maxPreDelay);
    preDelayR.prepare (maxPreDelay);

    early.setSize (params.tail.size);
    early.prepare (sampleRate);

    lowCutL.setMode (StateVariableFilter::Mode::highpass);
    lowCutR.setMode (StateVariableFilter::Mode::highpass);
    highCutL.setMode (StateVariableFilter::Mode::lowpass);
    highCutR.setMode (StateVariableFilter::Mode::lowpass);

    preDelaySmoother.prepare (sr, 0.15f);
    earlySmoother.prepare (sr, 0.05f);
    widthSmoother.prepare (sr, 0.05f);
    mixSmoother.prepare (sr, 0.05f);
    gainSmoother.prepare (sr, 0.05f);
    erInputSmoother.prepare (sr, 0.02f);

    fadeLength = std::max (1, (int) (kFadeSeconds * sr));
    reset();
}

void ReverbEngine::reset()
{
    for (auto& algo : algorithms)
        algo->reset();

    preDelayL.reset();
    preDelayR.reset();
    early.reset();
    lowCutL.reset(); lowCutR.reset(); highCutL.reset(); highCutR.reset();

    activeAlgorithm = std::clamp (params.algorithm, 0, (int) algorithms.size() - 1);
    fadingAlgorithm = -1;
    fadeRemaining = 0;

    preDelaySmoother.snapTo (params.predelayMs);
    earlySmoother.snapTo (params.earlyLevel);
    widthSmoother.snapTo (params.width);
    mixSmoother.snapTo (params.mix);
    gainSmoother.snapTo (std::pow (10.0f, params.outputDb / 20.0f));
    erInputSmoother.snapTo (params.tail.freeze ? 0.0f : 1.0f);
}

void ReverbEngine::process (float* left, float* right, int numSamples) noexcept
{
    for (int start = 0; start < numSamples; start += kMaxChunk)
        processChunk (left + start, right + start, std::min (kMaxChunk, numSamples - start));
}

void ReverbEngine::processChunk (float* left, float* right, int n) noexcept
{
    const auto sr = (float) sampleRate;

    // ---- algorithm change: start a crossfade from the old tail to the new one
    const int requested = std::clamp (params.algorithm, 0, (int) algorithms.size() - 1);
    if (requested != activeAlgorithm)
    {
        fadingAlgorithm = activeAlgorithm;
        activeAlgorithm = requested;
        algorithms[(size_t) activeAlgorithm]->reset();
        fadeRemaining = fadeLength;
    }

    // ---- per-chunk parameter updates
    preDelaySmoother.setTarget (std::clamp (params.predelayMs, 0.0f, kMaxPreDelayMs));
    earlySmoother.setTarget (params.earlyLevel);
    widthSmoother.setTarget (params.width);
    mixSmoother.setTarget (params.mix);
    gainSmoother.setTarget (std::pow (10.0f, params.outputDb / 20.0f));
    erInputSmoother.setTarget (params.tail.freeze ? 0.0f : 1.0f);
    early.setSize (params.tail.size);

    lowCutL.setCutoff (params.lowCutHz, sr);
    lowCutR.setCutoff (params.lowCutHz, sr);
    highCutL.setCutoff (params.highCutHz, sr);
    highCutR.setCutoff (params.highCutHz, sr);

    // ---- 1. pre-delay + early reflections
    for (int i = 0; i < n; ++i)
    {
        preDelayL.write (left[i]);
        preDelayR.write (right[i]);

        const float delay = std::max (1.0f, preDelaySmoother.next() * 0.001f * sr);
        pdL[(size_t) i] = preDelayL.readHermite (delay);
        pdR[(size_t) i] = preDelayR.readHermite (delay);

        const float erIn = erInputSmoother.next();
        early.process (pdL[(size_t) i] * erIn, pdR[(size_t) i] * erIn, erL[(size_t) i], erR[(size_t) i]);
    }

    // ---- 2. late tail (with crossfade when the algorithm just changed)
    auto& active = *algorithms[(size_t) activeAlgorithm];
    active.setParams (params.tail);
    active.process (pdL.data(), pdR.data(), wetL.data(), wetR.data(), n);

    if (fadeRemaining > 0 && fadingAlgorithm >= 0)
    {
        auto& old = *algorithms[(size_t) fadingAlgorithm];
        old.setParams (params.tail);
        old.process (pdL.data(), pdR.data(), tmpL.data(), tmpR.data(), n);

        for (size_t i = 0; i < (size_t) n; ++i)
        {
            // equal-power crossfade: t goes 0 -> 1 over the fade
            const float t = 1.0f - (float) std::max (0, fadeRemaining) / (float) fadeLength;
            const float gNew = std::sin (t * 0.5f * kPi);
            const float gOld = std::cos (t * 0.5f * kPi);
            wetL[i] = wetL[i] * gNew + tmpL[i] * gOld;
            wetR[i] = wetR[i] * gNew + tmpR[i] * gOld;
            --fadeRemaining;
        }

        if (fadeRemaining <= 0)
            fadingAlgorithm = -1;
    }

    // ---- 3. wet EQ, width, dry/wet, output
    for (size_t i = 0; i < (size_t) n; ++i)
    {
        const float erGain = earlySmoother.next();
        float wl = wetL[i] + erL[i] * erGain;
        float wr = wetR[i] + erR[i] * erGain;

        wl = highCutL.process (lowCutL.process (wl));
        wr = highCutR.process (lowCutR.process (wr));

        const float mid  = 0.5f * (wl + wr);
        const float side = 0.5f * (wl - wr) * widthSmoother.next();
        wl = mid + side;
        wr = mid - side;

        const float mix    = mixSmoother.next();
        const float wetGain = std::sin (mix * 0.5f * kPi);   // equal-power dry/wet law
        const float dryGain = std::cos (mix * 0.5f * kPi);
        const float out     = gainSmoother.next();

        left[i]  = (left[i]  * dryGain + wl * wetGain) * out;
        right[i] = (right[i] * dryGain + wr * wetGain) * out;
    }
}
} // namespace aurora::dsp
