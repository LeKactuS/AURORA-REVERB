#pragma once

#include "Theme.h"

namespace aurora
{
/** Deep-night gradient with soft luminous colour blobs and a fine star grid. */
class Background final : public juce::Component
{
public:
    Background();
    void paint (juce::Graphics&) override;

    /** Glass panels drawn behind groups of knobs (in local coordinates). */
    struct Panel
    {
        juce::Rectangle<float> bounds;
        juce::String title;
        theme::Accent accent;
    };
    void setPanels (std::vector<Panel> p) { panels = std::move (p); repaint(); }

private:
    std::vector<Panel> panels;
    std::vector<juce::Point<float>> stars;
};
} // namespace aurora
