#pragma once

#include "Theme.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace aurora
{
/**
    Rotary knob + name + value readout, attached to one parameter.
    Double-click resets to default.
*/
class NeonKnob final : public juce::Component
{
public:
    enum class Style { small, hero };

    NeonKnob (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
              const juce::String& displayName, theme::Accent accent, Style style = Style::small);

    void resized() override;
    void paint (juce::Graphics&) override;

    juce::Slider& getSlider() noexcept { return slider; }

private:
    void updateValueText();

    juce::Slider slider;
    juce::String name;
    juce::String valueText;
    Style style;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NeonKnob)
};
} // namespace aurora
