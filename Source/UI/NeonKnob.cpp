#include "NeonKnob.h"

namespace aurora
{
NeonKnob::NeonKnob (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                    const juce::String& displayName, theme::Accent accent, Style s)
    : name (displayName.toUpperCase()), style (s)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent.a);
    slider.setColour (juce::Slider::thumbColourId, accent.b);
    slider.getProperties().set ("hero", style == Style::hero);
    slider.setMouseDragSensitivity (style == Style::hero ? 320 : 220);
    addAndMakeVisible (slider);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramID, slider);

    if (auto* param = state.getParameter (paramID))
    {
        slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        slider.setTooltip (param->getName (64) + "  (double-click: reset)");
    }

    slider.onValueChange = [this] { updateValueText(); };
    updateValueText();
}

void NeonKnob::updateValueText()
{
    valueText = slider.getTextFromValue (slider.getValue());
    repaint();
}

void NeonKnob::resized()
{
    auto r = getLocalBounds();
    if (style == Style::hero)
        slider.setBounds (r.removeFromTop (r.getHeight() - 26));
    else
        slider.setBounds (r.removeFromTop (r.getHeight() - 38));
}

void NeonKnob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();

    if (style == Style::hero)
    {
        // hero knobs show the value inside the knob: only the name below
        g.setColour (theme::text);
        g.setFont (theme::wideFont (15.0f, 0.35f));
        g.drawText (name, r.removeFromBottom (24.0f), juce::Justification::centred, false);
        return;
    }

    auto label = r.removeFromBottom (38.0f);
    g.setColour (theme::textDim);
    g.setFont (theme::wideFont (11.0f, 0.25f));
    g.drawText (name, label.removeFromTop (17.0f), juce::Justification::centred, false);

    g.setColour (slider.isMouseOverOrDragging() ? juce::Colours::white : theme::text);
    g.setFont (theme::font (13.5f, true));
    g.drawText (valueText, label, juce::Justification::centredTop, false);
}
} // namespace aurora
