#include "Parameters.h"

#include "DSP/Algorithms/AlgorithmRegistry.h"

namespace aurora
{
namespace
{
    using Float = juce::AudioParameterFloat;
    using Attr  = juce::AudioParameterFloatAttributes;

    juce::String formatHz (float v, int)
    {
        return v >= 1000.0f ? juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz"
                            : juce::String (juce::roundToInt (v)) + " Hz";
    }

    juce::String formatSeconds (float v, int) { return v < 10.0f ? juce::String (v, 2) + " s" : juce::String (v, 1) + " s"; }
    juce::String formatMs (float v, int)      { return juce::String (juce::roundToInt (v)) + " ms"; }
    juce::String formatPercent (float v, int) { return juce::String (juce::roundToInt (v)) + " %"; }
    juce::String formatDb (float v, int)      { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; }

    /** Accepts "7k", "7 kHz", "7000"... */
    float parseHz (const juce::String& text)
    {
        const auto t = text.trim().toLowerCase();
        const auto value = t.getFloatValue();
        return t.containsChar ('k') ? value * 1000.0f : value;
    }

    juce::NormalisableRange<float> skewed (float min, float max, float centre, float interval = 0.0f)
    {
        juce::NormalisableRange<float> r (min, max, interval);
        r.setSkewForCentre (centre);
        return r;
    }

    std::unique_ptr<Float> makeFloat (const char* id, const char* name, juce::NormalisableRange<float> range, float def,
                                      juce::String (*format) (float, int), const char* unit)
    {
        auto attr = Attr().withStringFromValueFunction (format).withLabel (unit);
        if (juce::String (unit) == "Hz")
            attr = attr.withValueFromStringFunction (parseHz);
        return std::make_unique<Float> (juce::ParameterID { id, kParamVersion }, name, range, def, attr);
    }
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    juce::StringArray algorithmNames;
    for (const auto& info : dsp::algorithmRegistry())
        algorithmNames.add (info.name);

    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ParamID::algorithm, kParamVersion },
                                                              "Algorithm", algorithmNames, (int) defaultValue (ParamID::algorithm)));

    layout.add (makeFloat (ParamID::mix,       "Mix",       { 0.0f, 100.0f, 0.1f }, defaultValue (ParamID::mix), formatPercent, "%"));
    layout.add (makeFloat (ParamID::predelay,  "Pre-delay", skewed (0.0f, 500.0f, 60.0f), defaultValue (ParamID::predelay), formatMs, "ms"));
    layout.add (makeFloat (ParamID::size,      "Size",      { 0.0f, 100.0f, 0.1f }, defaultValue (ParamID::size), formatPercent, "%"));
    layout.add (makeFloat (ParamID::decay,     "Decay",     skewed (0.1f, 30.0f, 3.0f), defaultValue (ParamID::decay), formatSeconds, "s"));
    layout.add (makeFloat (ParamID::damping,   "Damping",   skewed (500.0f, 20000.0f, 5000.0f), defaultValue (ParamID::damping), formatHz, "Hz"));
    layout.add (makeFloat (ParamID::diffusion, "Diffusion", { 0.0f, 100.0f, 0.1f }, defaultValue (ParamID::diffusion), formatPercent, "%"));
    layout.add (makeFloat (ParamID::early,     "Early",     { 0.0f, 100.0f, 0.1f }, defaultValue (ParamID::early), formatPercent, "%"));
    layout.add (makeFloat (ParamID::modRate,   "Mod rate",  skewed (0.05f, 5.0f, 0.8f), defaultValue (ParamID::modRate),
                           [] (float v, int) { return juce::String (v, 2) + " Hz"; }, "Hz"));
    layout.add (makeFloat (ParamID::modDepth,  "Mod depth", { 0.0f, 100.0f, 0.1f }, defaultValue (ParamID::modDepth), formatPercent, "%"));
    layout.add (makeFloat (ParamID::lowCut,    "Low cut",   skewed (20.0f, 1000.0f, 150.0f), defaultValue (ParamID::lowCut), formatHz, "Hz"));
    layout.add (makeFloat (ParamID::highCut,   "High cut",  skewed (1000.0f, 20000.0f, 6000.0f), defaultValue (ParamID::highCut), formatHz, "Hz"));
    layout.add (makeFloat (ParamID::width,     "Width",     { 0.0f, 150.0f, 0.1f }, defaultValue (ParamID::width), formatPercent, "%"));
    layout.add (makeFloat (ParamID::output,    "Output",    { -24.0f, 12.0f, 0.1f }, defaultValue (ParamID::output), formatDb, "dB"));

    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ParamID::freeze, kParamVersion },
                                                            "Freeze", defaultValue (ParamID::freeze) > 0.5f));
    return layout;
}

ParameterSnapshot::ParameterSnapshot (juce::AudioProcessorValueTreeState& s)
    : algorithm (s.getRawParameterValue (ParamID::algorithm)),
      mix       (s.getRawParameterValue (ParamID::mix)),
      predelay  (s.getRawParameterValue (ParamID::predelay)),
      size      (s.getRawParameterValue (ParamID::size)),
      decay     (s.getRawParameterValue (ParamID::decay)),
      damping   (s.getRawParameterValue (ParamID::damping)),
      diffusion (s.getRawParameterValue (ParamID::diffusion)),
      early     (s.getRawParameterValue (ParamID::early)),
      modRate   (s.getRawParameterValue (ParamID::modRate)),
      modDepth  (s.getRawParameterValue (ParamID::modDepth)),
      lowCut    (s.getRawParameterValue (ParamID::lowCut)),
      highCut   (s.getRawParameterValue (ParamID::highCut)),
      width     (s.getRawParameterValue (ParamID::width)),
      output    (s.getRawParameterValue (ParamID::output)),
      freeze    (s.getRawParameterValue (ParamID::freeze))
{
}

dsp::EngineParams ParameterSnapshot::read() const noexcept
{
    dsp::EngineParams p;
    p.algorithm           = juce::roundToInt (algorithm->load());
    p.mix                 = mix->load() * 0.01f;
    p.predelayMs          = predelay->load();
    p.earlyLevel          = early->load() * 0.01f;
    p.lowCutHz            = lowCut->load();
    p.highCutHz           = highCut->load();
    p.width               = width->load() * 0.01f;
    p.outputDb            = output->load();
    p.tail.size           = size->load() * 0.01f;
    p.tail.decaySeconds   = decay->load();
    p.tail.dampingHz      = damping->load();
    p.tail.diffusion      = diffusion->load() * 0.01f;
    p.tail.modRateHz      = modRate->load();
    p.tail.modDepth       = modDepth->load() * 0.01f;
    p.tail.freeze         = freeze->load() > 0.5f;
    return p;
}
} // namespace aurora
