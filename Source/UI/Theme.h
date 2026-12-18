#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/** Soft-futuristic palette: deep night background, luminous neon accents. */
namespace aurora::theme
{
inline const juce::Colour bgDeep    { 0xff07051a };
inline const juce::Colour bgMid     { 0xff140b33 };
inline const juce::Colour bgHigh    { 0xff241255 };

inline const juce::Colour pink      { 0xffff4fd8 };
inline const juce::Colour violet    { 0xff8b5cff };
inline const juce::Colour cyan      { 0xff3df2ff };
inline const juce::Colour mint      { 0xff3dffb5 };
inline const juce::Colour peach     { 0xffffa96b };
inline const juce::Colour blue      { 0xff4f7dff };

inline const juce::Colour text      { 0xffefeaff };
inline const juce::Colour textDim   { 0xff9a93c9 };
inline const juce::Colour textFaint { 0xff5d568a };

inline const juce::Colour glassFill   = juce::Colours::white.withAlpha (0.045f);
inline const juce::Colour glassBorder = juce::Colours::white.withAlpha (0.10f);

/** Base design size: everything is laid out at this size, then scaled. */
inline constexpr int kDesignWidth  = 1000;
inline constexpr int kDesignHeight = 640;

/** A pair of accent colours (used for gradients). */
struct Accent
{
    juce::Colour a, b;
};

inline juce::FontOptions font (float height, bool bold = false)
{
    return juce::FontOptions ("Segoe UI", height, bold ? juce::Font::bold : juce::Font::plain);
}

inline juce::FontOptions wideFont (float height, float tracking, bool bold = true)
{
    return font (height, bold).withKerningFactor (tracking);
}

/** Frosted-glass rounded panel with a luminous top edge. */
inline void drawGlassPanel (juce::Graphics& g, juce::Rectangle<float> r, float radius, Accent accent)
{
    // soft coloured halo behind the panel
    for (int i = 3; i > 0; --i)
    {
        g.setColour (accent.a.withAlpha (0.018f * (float) i));
        g.fillRoundedRectangle (r.expanded ((float) i * 3.0f), radius + (float) i * 3.0f);
    }

    juce::ColourGradient fill (juce::Colours::white.withAlpha (0.075f), r.getX(), r.getY(),
                               juce::Colours::white.withAlpha (0.02f), r.getX(), r.getBottom(), false);
    g.setGradientFill (fill);
    g.fillRoundedRectangle (r, radius);

    juce::ColourGradient edge (accent.a.withAlpha (0.55f), r.getX(), r.getY(),
                               accent.b.withAlpha (0.10f), r.getRight(), r.getBottom(), false);
    g.setGradientFill (edge);
    g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
}
} // namespace aurora::theme
