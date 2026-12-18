#include "AuraVisualizer.h"

#include "DSP/Algorithms/AlgorithmRegistry.h"
#include "Params/Parameters.h"
#include "PluginProcessor.h"

namespace aurora
{
using namespace theme;

namespace
{
    constexpr int kFps = 60;
    constexpr float kDt = 1.0f / (float) kFps;

    /** RMS -> 0..1 on a 60 dB scale. */
    float toUnit (float rms)
    {
        const float db = juce::Decibels::gainToDecibels (rms, -100.0f);
        return juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
    }
} // namespace

AuraVisualizer::AuraVisualizer (const LevelMeter& m, juce::AudioProcessorValueTreeState& state)
    : meter (m),
      decay (state.getRawParameterValue (ParamID::decay)),
      size (state.getRawParameterValue (ParamID::size)),
      modRate (state.getRawParameterValue (ParamID::modRate)),
      modDepth (state.getRawParameterValue (ParamID::modDepth)),
      mix (state.getRawParameterValue (ParamID::mix)),
      freeze (state.getRawParameterValue (ParamID::freeze)),
      algorithm (state.getRawParameterValue (ParamID::algorithm))
{
    setInterceptsMouseClicks (false, false);
    startTimerHz (kFps);
}

AuraVisualizer::~AuraVisualizer()
{
    stopTimer();
}

void AuraVisualizer::timerCallback()
{
    const bool frozen = freeze->load() > 0.5f;
    const float decaySeconds = decay->load();

    time += kDt;
    phase += kDt * (0.35f + modRate->load() * 0.8f) * (frozen ? 0.25f : 1.0f);
    freezeAmount += ((frozen ? 1.0f : 0.0f) - freezeAmount) * 0.08f;

    // envelopes: fast attack, release that follows the reverb decay
    const float in = toUnit (meter.input.load());
    const float out = toUnit (meter.output.load());
    inEnv  = in > inEnv ? in : inEnv + (in - inEnv) * 0.25f;
    inSlow += (in - inSlow) * 0.04f;
    const float release = 1.0f - std::exp (-kDt / juce::jmax (0.08f, decaySeconds * 0.25f));
    outEnv = out > outEnv ? outEnv + (out - outEnv) * 0.5f : outEnv + (out - outEnv) * release;

    // transient detection -> new ripple
    rippleCooldown -= kDt;
    if (! frozen && rippleCooldown <= 0.0f && inEnv > 0.25f && inEnv > inSlow + 0.06f)
    {
        auto& r = ripples[nextRipple];
        r.radius = 0.0f;
        r.alpha = juce::jlimit (0.3f, 1.0f, inEnv * 1.2f);
        r.hue = std::fmod (time * 0.05f, 1.0f);
        nextRipple = (nextRipple + 1) % ripples.size();
        rippleCooldown = 0.12f;
    }

    const float speed = 0.20f + 0.55f * size->load() * 0.01f; // in orb radii per second
    const float fade = std::exp (-kDt / juce::jmax (0.15f, decaySeconds * 0.35f));
    for (auto& r : ripples)
    {
        if (r.alpha <= 0.002f)
            continue;
        r.radius += speed * kDt * (frozen ? 0.1f : 1.0f);
        r.alpha *= frozen ? 0.999f : fade;
    }

    repaint();
}

juce::Path AuraVisualizer::makeBlob (juce::Point<float> c, float radius, float amount, float ph, int seed) const
{
    juce::Path p;
    constexpr int kPoints = 120;
    const float s = (float) seed;

    for (int i = 0; i <= kPoints; ++i)
    {
        const float theta = juce::MathConstants<float>::twoPi * (float) i / (float) kPoints;
        const float wobble = 0.50f * std::sin (3.0f * theta + ph * 1.0f + s)
                           + 0.30f * std::sin (5.0f * theta - ph * 1.6f + s * 2.1f)
                           + 0.20f * std::sin (8.0f * theta + ph * 2.3f + s * 0.7f);
        const float r = radius * (1.0f + amount * wobble);
        const juce::Point<float> pt { c.x + r * std::cos (theta), c.y + r * std::sin (theta) };
        if (i == 0) p.startNewSubPath (pt);
        else        p.lineTo (pt);
    }
    p.closeSubPath();
    return p;
}

void AuraVisualizer::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto c = bounds.getCentre().translated (0.0f, -8.0f);
    const float maxR = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float level = outEnv;
    const float breathe = 0.5f + 0.5f * std::sin (time * 0.9f);

    // colours drift towards ice when frozen
    const auto warmA = pink.interpolatedWith (cyan, freezeAmount);
    const auto warmB = violet.interpolatedWith (blue, freezeAmount);
    const auto coolC = cyan.interpolatedWith (juce::Colours::white, freezeAmount * 0.4f);

    const float orbR = maxR * (0.38f + 0.05f * breathe + 0.12f * level) * (0.85f + 0.3f * size->load() * 0.01f);

    // ---- 1. outer aura
    {
        juce::ColourGradient aura (warmB.withAlpha (0.20f + 0.35f * level), c.x, c.y,
                                   warmB.withAlpha (0.0f), c.x + maxR, c.y, true);
        g.setGradientFill (aura);
        g.fillEllipse (juce::Rectangle<float> (maxR * 2.0f, maxR * 2.0f).withCentre (c));
    }

    // ---- 2. ripples (one per transient)
    for (const auto& r : ripples)
    {
        if (r.alpha <= 0.002f)
            continue;
        const float radius = orbR * (1.0f + r.radius * 1.6f);
        if (radius >= maxR - 4.0f)
            continue;
        const float edgeFade = 1.0f - radius / (maxR - 4.0f); // vanish before the component edge
        const float alpha = r.alpha * edgeFade;
        const auto colour = coolC.interpolatedWith (warmA, r.hue);
        g.setColour (colour.withAlpha (alpha * 0.18f));
        g.drawEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (c), 6.0f);
        g.setColour (colour.withAlpha (alpha * 0.7f));
        g.drawEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (c), 1.4f);
    }

    // ---- 3. orbit ring with rotating light segments
    {
        const float ringR = orbR * 1.32f;
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.drawEllipse (juce::Rectangle<float> (ringR * 2.0f, ringR * 2.0f).withCentre (c), 1.0f);

        for (int i = 0; i < 3; ++i)
        {
            const float start = phase * 0.6f + (float) i * juce::MathConstants<float>::twoPi / 3.0f;
            juce::Path arc;
            arc.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, start, start + 0.55f + 0.5f * level, true);
            const auto col = i == 0 ? warmA : i == 1 ? coolC : mint;
            g.setColour (col.withAlpha (0.18f));
            g.strokePath (arc, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (col.withAlpha (0.85f));
            g.strokePath (arc, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }

    // ---- 4. two layered liquid blobs
    const float wobble = 0.035f + 0.10f * level + 0.06f * modDepth->load() * 0.01f;

    const auto back = makeBlob (c, orbR * 1.06f, wobble * 1.3f, -phase * 0.8f, 3);
    {
        juce::ColourGradient fill (coolC.withAlpha (0.35f), c.x - orbR, c.y - orbR,
                                   warmB.withAlpha (0.10f), c.x + orbR, c.y + orbR, false);
        g.setGradientFill (fill);
        g.fillPath (back);
    }

    const auto front = makeBlob (c, orbR, wobble, phase, 0);
    {
        juce::ColourGradient fill (juce::Colours::white.withAlpha (0.85f), c.x - orbR * 0.25f, c.y - orbR * 0.35f,
                                   warmB.withAlpha (0.55f), c.x + orbR * 0.9f, c.y + orbR * 0.9f, true);
        fill.addColour (0.25, warmA.withAlpha (0.90f));
        fill.addColour (0.70, warmB.withAlpha (0.70f));
        g.setGradientFill (fill);
        g.fillPath (front);

        for (int i = 3; i >= 1; --i)
        {
            g.setColour (warmA.withAlpha (0.08f));
            g.strokePath (front, juce::PathStrokeType ((float) i * 5.0f));
        }
        juce::ColourGradient edge (warmA, c.x - orbR, c.y, coolC, c.x + orbR, c.y, false);
        g.setGradientFill (edge);
        g.strokePath (front, juce::PathStrokeType (1.5f));
    }

    // ---- 5. glossy highlight + hot core
    {
        const auto hl = juce::Rectangle<float> (orbR * 0.9f, orbR * 0.5f).withCentre (c.translated (-orbR * 0.22f, -orbR * 0.45f));
        juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.35f), hl.getCentreX(), hl.getY(),
                                    juce::Colours::white.withAlpha (0.0f), hl.getCentreX(), hl.getBottom(), false);
        g.setGradientFill (gloss);
        g.fillEllipse (hl);

        const float coreR = orbR * (0.18f + 0.25f * inEnv);
        juce::ColourGradient core (juce::Colours::white.withAlpha (0.55f + 0.45f * inEnv), c.x, c.y,
                                   warmA.withAlpha (0.0f), c.x + coreR, c.y, true);
        g.setGradientFill (core);
        g.fillEllipse (juce::Rectangle<float> (coreR * 2.0f, coreR * 2.0f).withCentre (c));
    }

    // ---- 6. caption
    {
        const auto& registry = dsp::algorithmRegistry();
        const int algo = juce::jlimit (0, (int) registry.size() - 1, juce::roundToInt (algorithm->load()));
        juce::String caption = juce::String (registry[(size_t) algo].name).toUpperCase()
                             + "   " + juce::String (decay->load(), 2) + " s"
                             + "   " + juce::String (juce::roundToInt (mix->load())) + " % WET";
        if (freezeAmount > 0.5f)
            caption = "FROZEN   " + caption;

        g.setColour (text.withAlpha (0.75f));
        g.setFont (wideFont (11.5f, 0.35f));
        g.drawText (caption, bounds.withTrimmedTop (bounds.getHeight() - 18.0f), juce::Justification::centred, false);
    }
}
} // namespace aurora
