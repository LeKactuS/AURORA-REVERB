// Offline checks for the DSP core (no JUCE, no host needed).
//   - every algorithm stays finite and stable
//   - measured RT60 is close to the requested decay
//   - loudness is roughly equal between algorithms (normalisation)
//   - freeze actually sustains
//   - the full engine handles odd block sizes and algorithm switches
// Run: build/Release/AuroraDspTests.exe   (exit code 0 = all good)

#include "../Source/DSP/Algorithms/AlgorithmRegistry.h"
#include "../Source/DSP/ReverbEngine.h"

#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

using namespace aurora::dsp;

namespace
{
int failures = 0;

void check (bool ok, const char* what, double value)
{
    std::printf ("    [%s] %-38s %8.3f\n", ok ? " ok " : "FAIL", what, value);
    if (! ok)
        ++failures;
}

constexpr double kSampleRate = 48000.0;
constexpr int kBlock = ReverbEngine::kMaxChunk;

double rms (const std::vector<float>& v, size_t from, size_t to)
{
    double acc = 0.0;
    for (size_t i = from; i < to; ++i)
        acc += (double) v[i] * v[i];
    return std::sqrt (acc / (double) (to - from));
}

bool allFinite (const std::vector<float>& v)
{
    for (float x : v)
        if (! std::isfinite (x) || std::abs (x) > 100.0f)
            return false;
    return true;
}

/** Runs an algorithm on a mono signal, returns the left output. */
std::vector<float> run (ReverbAlgorithm& algo, const TailParams& p, const std::vector<float>& input)
{
    std::vector<float> outL (input.size()), outR (input.size());
    for (size_t start = 0; start < input.size(); start += kBlock)
    {
        const int n = (int) std::min ((size_t) kBlock, input.size() - start);
        algo.setParams (p);
        algo.process (input.data() + start, input.data() + start, outL.data() + start, outR.data() + start, n);
    }
    return outL;
}

/** RT60 from the Schroeder backward-integrated energy curve (-5 dB to -25 dB, extrapolated). */
double measureRt60 (const std::vector<float>& ir)
{
    std::vector<double> energy (ir.size());
    double acc = 0.0;
    for (size_t i = ir.size(); i-- > 0;)
    {
        acc += (double) ir[i] * ir[i];
        energy[i] = acc;
    }

    const double total = energy[0];
    size_t t5 = 0, t25 = 0;
    for (size_t i = 0; i < energy.size(); ++i)
    {
        const double db = 10.0 * std::log10 (energy[i] / total + 1e-30);
        if (t5 == 0 && db <= -5.0)   t5 = i;
        if (t25 == 0 && db <= -25.0) { t25 = i; break; }
    }
    return 3.0 * (double) (t25 - t5) / kSampleRate;
}
} // namespace

int main()
{
    std::mt19937 rng (1234);
    std::uniform_real_distribution<float> uni (-1.0f, 1.0f);

    std::vector<float> noise ((size_t) (kSampleRate * 3.0));
    for (auto& x : noise)
        x = uni (rng) * 0.25f;

    const double noiseRms = rms (noise, 0, noise.size());

    for (const auto& info : algorithmRegistry())
    {
        std::printf ("\n== %s ==\n", info.name.c_str());

        // ---- stability + loudness with long decay and full modulation
        {
            auto algo = info.create();
            TailParams p;
            p.decaySeconds = 8.0f;
            p.size = 1.0f;
            p.modDepth = 1.0f;
            p.modRateHz = 3.0f;
            algo->setParams (p);
            algo->prepare (kSampleRate);
            const auto out = run (*algo, p, noise);
            check (allFinite (out), "finite / bounded (8 s, max size+mod)", 0.0);

            auto algo2 = info.create();
            TailParams q; // defaults: 2.5 s, size 0.5
            algo2->setParams (q);
            algo2->prepare (kSampleRate);
            const auto out2 = run (*algo2, q, noise);
            const double gainDb = 20.0 * std::log10 (rms (out2, out2.size() / 2, out2.size()) / noiseRms);
            check (gainDb > -9.0 && gainDb < 3.0, "noise gain dB (target ~ -3 dB)", gainDb);
        }

        // ---- RT60 accuracy (no damping, to measure the broadband decay)
        for (float target : { 1.0f, 3.0f })
        {
            auto algo = info.create();
            TailParams p;
            p.decaySeconds = target;
            p.dampingHz = 20000.0f;
            p.modDepth = 0.0f;
            algo->setParams (p);
            algo->prepare (kSampleRate);

            std::vector<float> impulse ((size_t) (kSampleRate * (target * 2.5 + 1.0)), 0.0f);
            impulse[0] = 1.0f;
            const double rt = measureRt60 (run (*algo, p, impulse));
            char label[64];
            std::snprintf (label, sizeof (label), "RT60 for %.1f s (within 35%%)", target);
            check (std::abs (rt - target) / target < 0.35, label, rt);
        }

        // ---- freeze: after 4 s with no new input the tail must still ring
        {
            auto algo = info.create();
            TailParams p;
            algo->setParams (p);
            algo->prepare (kSampleRate);
            std::vector<float> sig ((size_t) (kSampleRate * 5.0), 0.0f);
            for (size_t i = 0; i < (size_t) kSampleRate; ++i)
                sig[i] = noise[i];

            auto first = run (*algo, p, std::vector<float> (sig.begin(), sig.begin() + (long) kSampleRate));
            p.freeze = true;
            auto rest = run (*algo, p, std::vector<float> (sig.begin() + (long) kSampleRate, sig.end()));
            const double early = rms (rest, (size_t) (kSampleRate * 0.5), (size_t) (kSampleRate * 1.0));
            const double late  = rms (rest, (size_t) (kSampleRate * 3.5), (size_t) (kSampleRate * 4.0));
            const double dropDb = 20.0 * std::log10 (late / early);
            check (dropDb > -6.0 && dropDb < 1.0 && allFinite (rest), "freeze level change over 3 s (dB)", dropDb);
        }
    }

    // ---- full engine: odd block sizes + algorithm switching, everything stays finite
    {
        std::printf ("\n== Engine ==\n");
        ReverbEngine engine;
        EngineParams p;
        p.mix = 0.5f;
        engine.setParams (p);
        engine.prepare (kSampleRate);

        std::vector<float> l (noise), r (noise);
        size_t pos = 0;
        int block = 1, switches = 0;
        while (pos < l.size())
        {
            const int n = (int) std::min ((size_t) block, l.size() - pos);
            if ((pos / 20000) % 2 == 1 && p.algorithm != (int) ((pos / 40000) % algorithmRegistry().size()))
            {
                p.algorithm = (int) ((pos / 40000) % algorithmRegistry().size());
                ++switches;
            }
            p.tail.size = 0.5f + 0.5f * std::sin ((float) pos * 1e-4f);
            engine.setParams (p);
            engine.process (l.data() + pos, r.data() + pos, n);
            pos += (size_t) n;
            block = block * 3 % 1999 + 1; // 1..1999 samples, includes blocks > kMaxChunk
        }
        check (allFinite (l) && allFinite (r), "finite with random blocks + switches", switches);
    }

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED",
                 failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
