#pragma once

#include "PluginProcessor.h"
#include "UI/AuraVisualizer.h"
#include "UI/AuroraLookAndFeel.h"
#include "UI/Background.h"
#include "UI/NeonKnob.h"

/**
    Everything is laid out once at the design size (1000 x 640) inside
    `content`, then scaled with an AffineTransform: the UI is fully vector and
    stays sharp at any size. The window keeps its aspect ratio and remembers
    its size in the plugin state.
*/
class AuroraAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit AuroraAudioProcessorEditor (AuroraAudioProcessor&);
    ~AuroraAudioProcessorEditor() override;

    void resized() override;

private:
    class Content final : public juce::Component
    {
    public:
        explicit Content (AuroraAudioProcessor&);
        ~Content() override;

        void resized() override;
        void paintOverChildren (juce::Graphics&) override;

    private:
        void refreshPresetList();
        void savePreset();

        AuroraAudioProcessor& processor;

        aurora::Background background;
        aurora::AuraVisualizer visualizer;

        // hero knobs
        aurora::NeonKnob mix, decay;

        // SPACE / TONE / MOTION / OUTPUT
        aurora::NeonKnob predelay, size, early;
        aurora::NeonKnob damping, lowCut, highCut;
        aurora::NeonKnob diffusion, modRate, modDepth;
        aurora::NeonKnob width, output;

        // header
        std::vector<std::unique_ptr<juce::TextButton>> algorithmButtons;
        std::unique_ptr<juce::ParameterAttachment> algorithmAttachment;
        juce::ComboBox presetBox;
        juce::TextButton prevPreset { "<" }, nextPreset { ">" }, savePresetButton { "SAVE" };
        std::unique_ptr<juce::FileChooser> fileChooser;

        juce::ToggleButton freeze { "FREEZE" };
        juce::AudioProcessorValueTreeState::ButtonAttachment freezeAttachment;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Content)
    };

    AuroraAudioProcessor& processor;
    aurora::AuroraLookAndFeel lookAndFeel;
    Content content;
    juce::TooltipWindow tooltips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AuroraAudioProcessorEditor)
};
