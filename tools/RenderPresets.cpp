// Offline renderer: plays an audio file (or a built-in demo) through every
// factory preset and writes one WAV per preset. No host or plugin needed.
//
//   AuroraRender                       -> built-in demo, writes to ./renders
//   AuroraRender input.wav             -> your file (16/24/32-bit PCM or float)
//   AuroraRender input.wav outFolder
//   AuroraRender - outFolder           -> built-in demo, custom folder

#include "DSP/ReverbEngine.h"
#include "Presets/FactoryPresets.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace aurora;

namespace
{
struct Audio
{
    double sampleRate = 48000.0;
    std::vector<float> left, right;
};

// ---------------------------------------------------------------- WAV I/O
template <typename T> T readLE (const uint8_t* p)
{
    T v {};
    std::memcpy (&v, p, sizeof (T));
    return v;
}

bool readWav (const fs::path& path, Audio& out)
{
    std::ifstream f (path, std::ios::binary);
    std::vector<uint8_t> d ((std::istreambuf_iterator<char> (f)), {});
    if (d.size() < 12 || std::memcmp (d.data(), "RIFF", 4) != 0 || std::memcmp (d.data() + 8, "WAVE", 4) != 0)
        return false;

    int format = 0, channels = 0, bits = 0;
    size_t pos = 12;
    while (pos + 8 <= d.size())
    {
        const auto size = readLE<uint32_t> (d.data() + pos + 4);
        const uint8_t* body = d.data() + pos + 8;
        if (std::memcmp (d.data() + pos, "fmt ", 4) == 0)
        {
            format   = readLE<uint16_t> (body);
            channels = readLE<uint16_t> (body + 2);
            out.sampleRate = readLE<uint32_t> (body + 4);
            bits     = readLE<uint16_t> (body + 14);
            if (format == 0xFFFE && size >= 26) // WAVE_FORMAT_EXTENSIBLE: real format in the sub-GUID
                format = readLE<uint16_t> (body + 24);
        }
        else if (std::memcmp (d.data() + pos, "data", 4) == 0 && channels > 0)
        {
            const int bytes = bits / 8;
            const size_t frames = std::min<size_t> (size, d.size() - pos - 8) / (size_t) (bytes * channels);
            out.left.resize (frames);
            out.right.resize (frames);
            for (size_t i = 0; i < frames; ++i)
                for (int ch = 0; ch < std::min (channels, 2); ++ch)
                {
                    const uint8_t* s = body + (i * (size_t) channels + (size_t) ch) * (size_t) bytes;
                    float v = 0.0f;
                    if (format == 3 && bits == 32)      v = readLE<float> (s);
                    else if (format == 1 && bits == 16) v = (float) readLE<int16_t> (s) / 32768.0f;
                    else if (format == 1 && bits == 24) v = (float) ((int32_t) ((uint32_t) s[0] << 8 | (uint32_t) s[1] << 16 | (uint32_t) s[2] << 24) >> 8) / 8388608.0f;
                    else if (format == 1 && bits == 32) v = (float) readLE<int32_t> (s) / 2147483648.0f;
                    else return false;
                    (ch == 0 ? out.left : out.right)[i] = v;
                }
            if (channels == 1)
                out.right = out.left;
            return true;
        }
        pos += 8 + size + (size & 1);
    }
    return false;
}

void writeWav (const fs::path& path, const Audio& a)
{
    const auto frames = (uint32_t) a.left.size();
    const uint32_t dataBytes = frames * 2 * 2;
    std::ofstream f (path, std::ios::binary);
    auto u32 = [&f] (uint32_t v) { f.write ((const char*) &v, 4); };
    auto u16 = [&f] (uint16_t v) { f.write ((const char*) &v, 2); };

    f.write ("RIFF", 4); u32 (36 + dataBytes); f.write ("WAVE", 4);
    f.write ("fmt ", 4); u32 (16); u16 (1); u16 (2); u32 ((uint32_t) a.sampleRate);
    u32 ((uint32_t) a.sampleRate * 4); u16 (4); u16 (16);
    f.write ("data", 4); u32 (dataBytes);

    for (uint32_t i = 0; i < frames; ++i)
        for (float v : { a.left[i], a.right[i] })
            u16 ((uint16_t) (int16_t) std::lround (std::clamp (v, -1.0f, 1.0f) * 32767.0f));
}

// ---------------------------------------------------------------- demo signal
/** 8 s groove at 110 BPM (kick, snare, hats, Cm9 stabs, pluck melody), then 3 s of silence. */
Audio makeDemo()
{
    Audio a;
    const double sr = a.sampleRate;
    const double beat = 60.0 / 110.0;
    const size_t total = (size_t) (sr * 11.0);
    a.left.assign (total, 0.0f);
    a.right.assign (total, 0.0f);
    std::mt19937 rng (7);
    std::uniform_real_distribution<float> noise (-1.0f, 1.0f);
    constexpr double twoPi = 6.283185307179586;

    auto add = [&] (double start, double len, float pan, auto&& voice)
    {
        const size_t s0 = (size_t) (start * sr);
        for (size_t i = 0; i < (size_t) (len * sr) && s0 + i < total; ++i)
        {
            const float v = voice ((double) i / sr);
            a.left[s0 + i]  += v * (1.0f - pan);
            a.right[s0 + i] += v * (1.0f + pan);
        }
    };

    const int beats = (int) (8.0 / beat);
    for (int b = 0; b < beats; ++b)
    {
        const double t = b * beat;
        // kick: pitch-swept sine
        add (t, 0.35, 0.0f, [&] (double x) {
            const double f = 45.0 + 120.0 * std::exp (-x * 30.0);
            return (float) (0.8 * std::sin (twoPi * f * x) * std::exp (-x * 9.0));
        });
        // snare on 2 and 4: noise + body
        if (b % 2 == 1)
            add (t, 0.25, 0.05f, [&] (double x) {
                return (float) ((0.45 * noise (rng) + 0.3 * std::sin (twoPi * 190.0 * x)) * std::exp (-x * 18.0));
            });
        // hats on 8ths
        for (int h = 0; h < 2; ++h)
            add (t + h * beat * 0.5, 0.05, 0.3f, [&] (double x) {
                return (float) (0.12 * noise (rng) * std::exp (-x * 90.0));
            });
    }

    // Cm9 stabs every 2 beats (detuned saws through a soft envelope)
    const double chord[] { 130.81, 155.56, 196.0, 233.08, 293.66 };
    for (int b = 0; b < beats; b += 2)
        add (b * beat + beat * 0.5, 0.4, -0.2f, [&] (double x) {
            double v = 0.0;
            for (double f : chord)
                for (double det : { 0.997, 1.003 })
                    v += 2.0 * std::fmod (f * det * x, 1.0) - 1.0;
            return (float) (0.035 * v * std::exp (-x * 7.0) * std::min (1.0, x * 200.0));
        });

    // pluck melody
    const double melody[] { 523.25, 622.25, 783.99, 698.46, 622.25, 587.33, 523.25, 466.16 };
    for (int n = 0; n < 8; ++n)
        add (n * beat * 2.0 + beat * 1.5, 0.6, 0.35f, [&, n] (double x) {
            const double f = melody[n];
            return (float) (0.18 * (std::sin (twoPi * f * x) + 0.3 * std::sin (twoPi * 2 * f * x)) * std::exp (-x * 6.0));
        });

    return a;
}

std::string safeName (std::string s)
{
    for (auto& c : s)
        if (! std::isalnum ((unsigned char) c) && c != '-')
            c = '_';
    return s;
}
} // namespace

int main (int argc, char** argv)
{
    Audio input;
    if (argc > 1 && std::string (argv[1]) != "-")
    {
        if (! readWav (argv[1], input))
        {
            std::fprintf (stderr, "Cannot read %s (expected a PCM 16/24/32-bit or float WAV)\n", argv[1]);
            return 1;
        }
    }
    else
    {
        input = makeDemo();
    }

    const fs::path outDir = argc > 2 ? fs::path (argv[2]) : fs::path ("renders");
    fs::create_directories (outDir);

    // extend with silence so the tails are heard to the end
    const size_t tail = (size_t) (input.sampleRate * 6.0);
    input.left.resize (input.left.size() + tail, 0.0f);
    input.right.resize (input.right.size() + tail, 0.0f);

    writeWav (outDir / "00_Dry.wav", input);
    std::printf ("wrote %s\n", (outDir / "00_Dry.wav").string().c_str());

    int index = 1;
    for (const auto& preset : factoryPresets())
    {
        Audio out = input;
        dsp::ReverbEngine engine;
        engine.setParams (engineParamsFor (preset));
        engine.prepare (input.sampleRate);
        engine.process (out.left.data(), out.right.data(), (int) out.left.size());

        float peak = 0.0f;
        for (size_t i = 0; i < out.left.size(); ++i)
            peak = std::max ({ peak, std::abs (out.left[i]), std::abs (out.right[i]) });

        char prefix[8];
        std::snprintf (prefix, sizeof (prefix), "%02d_", index++);
        const auto file = outDir / (prefix + safeName (preset.name) + ".wav");
        writeWav (file, out);
        std::printf ("wrote %-45s peak %6.1f dBFS%s\n", file.string().c_str(),
                     20.0 * std::log10 (std::max (peak, 1e-9f)), peak > 1.0f ? "  (CLIPPED)" : "");
    }
    return 0;
}
