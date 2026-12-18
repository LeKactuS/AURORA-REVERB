#include "Background.h"

namespace aurora
{
using namespace theme;

Background::Background()
{
    setInterceptsMouseClicks (false, false);

    juce::Random rng (42); // fixed seed: the same sky every time
    for (int i = 0; i < 90; ++i)
        stars.push_back ({ rng.nextFloat() * (float) kDesignWidth, rng.nextFloat() * (float) kDesignHeight });
}

void Background::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();

    // base: vertical night gradient
    juce::ColourGradient base (bgMid, r.getCentreX(), r.getY(), bgDeep, r.getCentreX(), r.getBottom(), false);
    g.setGradientFill (base);
    g.fillRect (r);

    // soft aurora blobs
    auto blob = [&g] (juce::Point<float> c, float radius, juce::Colour colour, float alpha)
    {
        juce::ColourGradient grad (colour.withAlpha (alpha), c.x, c.y, colour.withAlpha (0.0f), c.x + radius, c.y, true);
        g.setGradientFill (grad);
        g.fillEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (c));
    };

    const float w = r.getWidth(), h = r.getHeight();
    blob ({ w * 0.12f, h * 0.10f }, w * 0.42f, violet, 0.30f);
    blob ({ w * 0.92f, h * 0.18f }, w * 0.38f, pink,   0.20f);
    blob ({ w * 0.50f, h * 0.40f }, w * 0.30f, blue,   0.18f);
    blob ({ w * 0.85f, h * 0.95f }, w * 0.40f, cyan,   0.10f);
    blob ({ w * 0.10f, h * 0.95f }, w * 0.35f, pink,   0.08f);

    // star dust
    for (size_t i = 0; i < stars.size(); ++i)
    {
        const float a = 0.10f + 0.25f * (float) ((i * 7919) % 100) / 100.0f;
        const float s = (i % 7 == 0) ? 2.0f : 1.2f;
        g.setColour (juce::Colours::white.withAlpha (a));
        g.fillEllipse (stars[i].x, stars[i].y, s, s);
    }

    // horizon line under the header
    juce::ColourGradient line (pink.withAlpha (0.0f), 0.0f, 72.0f, violet.withAlpha (0.0f), w, 72.0f, false);
    line.addColour (0.3, pink.withAlpha (0.35f));
    line.addColour (0.7, cyan.withAlpha (0.35f));
    g.setGradientFill (line);
    g.fillRect (0.0f, 72.0f, w, 1.0f);

    // glass panels + their titles
    for (const auto& p : panels)
    {
        drawGlassPanel (g, p.bounds, 18.0f, p.accent);

        if (p.title.isNotEmpty())
        {
            auto titleArea = p.bounds.withHeight (30.0f).withTrimmedTop (8.0f);
            juce::ColourGradient tg (p.accent.a, titleArea.getX(), 0.0f, p.accent.b, titleArea.getRight(), 0.0f, false);
            g.setGradientFill (tg);
            g.setFont (wideFont (12.0f, 0.45f));
            g.drawText (p.title, titleArea, juce::Justification::centred, false);
        }
    }

    // vignette
    juce::ColourGradient vignette (juce::Colours::transparentBlack, r.getCentreX(), r.getCentreY(),
                                   juce::Colours::black.withAlpha (0.45f), 0.0f, 0.0f, true);
    g.setGradientFill (vignette);
    g.fillRect (r);
}
} // namespace aurora
