#include "PluginEditor.h"

#include "DSP/Algorithms/AlgorithmRegistry.h"

using namespace aurora;
using aurora::theme::Accent;

namespace
{
    const Accent kHeroMix   { theme::pink, theme::violet };
    const Accent kHeroDecay { theme::cyan, theme::violet };
    const Accent kSpace     { theme::cyan, theme::blue };
    const Accent kTone      { theme::peach, theme::pink };
    const Accent kMotion    { theme::violet, theme::pink };
    const Accent kOutput    { theme::mint, theme::cyan };

    constexpr auto kUiScaleProperty = "uiScale";

    // Panel geometry, in design coordinates
    constexpr float kPanelTop = 392.0f, kPanelHeight = 228.0f, kPanelGap = 14.0f;
    constexpr float kWide = 250.0f, kNarrow = 172.0f;
    constexpr float kPanelsLeft = (theme::kDesignWidth - (3.0f * kWide + kNarrow + 3.0f * kPanelGap)) * 0.5f;

    juce::Rectangle<float> panelRect (int index)
    {
        const float x = kPanelsLeft + (float) index * (kWide + kPanelGap);
        return { x, kPanelTop, index < 3 ? kWide : kNarrow, kPanelHeight };
    }
} // namespace

// =============================================================================
AuroraAudioProcessorEditor::Content::Content (AuroraAudioProcessor& p)
    : processor (p),
      visualizer (p.meter, p.state),
      mix       (p.state, ParamID::mix,       "Mix",       kHeroMix,   NeonKnob::Style::hero),
      decay     (p.state, ParamID::decay,     "Decay",     kHeroDecay, NeonKnob::Style::hero),
      predelay  (p.state, ParamID::predelay,  "Pre-delay", kSpace),
      size      (p.state, ParamID::size,      "Size",      kSpace),
      early     (p.state, ParamID::early,     "Early",     kSpace),
      damping   (p.state, ParamID::damping,   "Damping",   kTone),
      lowCut    (p.state, ParamID::lowCut,    "Low cut",   kTone),
      highCut   (p.state, ParamID::highCut,   "High cut",  kTone),
      diffusion (p.state, ParamID::diffusion, "Diffusion", kMotion),
      modRate   (p.state, ParamID::modRate,   "Mod rate",  kMotion),
      modDepth  (p.state, ParamID::modDepth,  "Mod depth", kMotion),
      width     (p.state, ParamID::width,     "Width",     kOutput),
      output    (p.state, ParamID::output,    "Output",    kOutput),
      freezeAttachment (p.state, ParamID::freeze, freeze)
{
    addAndMakeVisible (background);
    addAndMakeVisible (visualizer);

    for (auto* k : { &mix, &decay, &predelay, &size, &early, &damping, &lowCut, &highCut,
                     &diffusion, &modRate, &modDepth, &width, &output })
        addAndMakeVisible (k);

    // ---- algorithm selector: one pill per registered algorithm
    const auto& registry = dsp::algorithmRegistry();
    for (size_t i = 0; i < registry.size(); ++i)
    {
        auto b = std::make_unique<juce::TextButton> (juce::String (registry[i].name).toUpperCase());
        b->setTooltip (registry[i].description);
        b->onClick = [this, i] { algorithmAttachment->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (*b);
        algorithmButtons.push_back (std::move (b));
    }

    algorithmAttachment = std::make_unique<juce::ParameterAttachment> (
        *p.state.getParameter (ParamID::algorithm),
        [this] (float value) {
            const int index = juce::roundToInt (value);
            for (size_t i = 0; i < algorithmButtons.size(); ++i)
                algorithmButtons[i]->setToggleState ((int) i == index, juce::dontSendNotification);
        });
    algorithmAttachment->sendInitialUpdate();

    // ---- presets
    presetBox.setTextWhenNothingSelected ("Presets");
    presetBox.onChange = [this] {
        const int index = presetBox.getSelectedItemIndex();
        if (index >= 0 && index != processor.presets.getCurrentIndex())
            processor.presets.load (index);
    };
    addAndMakeVisible (presetBox);

    prevPreset.onClick = [this] { processor.presets.loadPrevious(); };
    nextPreset.onClick = [this] { processor.presets.loadNext(); };
    savePresetButton.onClick = [this] { savePreset(); };
    prevPreset.setTooltip ("Previous preset");
    nextPreset.setTooltip ("Next preset");
    savePresetButton.setTooltip ("Save the current settings as a user preset");
    for (auto* b : { &prevPreset, &nextPreset, &savePresetButton })
        addAndMakeVisible (b);

    processor.presets.onPresetChanged = [safe = juce::Component::SafePointer<Content> (this)] {
        // may be called from the host's thread (setCurrentProgram): hop to the message thread
        juce::MessageManager::callAsync ([safe] {
            if (safe != nullptr)
                safe->refreshPresetList();
        });
    };
    refreshPresetList();

    freeze.setTooltip ("Holds the current tail forever, new input is muted");
    addAndMakeVisible (freeze);
}

AuroraAudioProcessorEditor::Content::~Content()
{
    processor.presets.onPresetChanged = nullptr;
}

void AuroraAudioProcessorEditor::Content::refreshPresetList()
{
    presetBox.clear (juce::dontSendNotification);

    const auto& list = processor.presets.getPresets();
    bool addedUserHeader = false;
    for (size_t i = 0; i < list.size(); ++i)
    {
        if (! list[i].isFactory && ! addedUserHeader)
        {
            presetBox.addSeparator();
            addedUserHeader = true;
        }
        presetBox.addItem (list[i].name, (int) i + 1);
    }
    presetBox.setSelectedId (processor.presets.getCurrentIndex() + 1, juce::dontSendNotification);
}

void AuroraAudioProcessorEditor::Content::savePreset()
{
    auto folder = PresetManager::getUserPresetFolder();
    folder.createDirectory();

    fileChooser = std::make_unique<juce::FileChooser> ("Save preset", folder.getChildFile ("My preset.aurora"), "*.aurora");
    fileChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& chooser) {
                                  const auto file = chooser.getResult();
                                  if (file != juce::File())
                                      processor.presets.saveUserPreset (file);
                              });
}

void AuroraAudioProcessorEditor::Content::resized()
{
    background.setBounds (getLocalBounds());

    // ---- header
    const int numAlgos = (int) algorithmButtons.size();
    const int pillW = 92, pillH = 32;
    int x = 330 + (3 - numAlgos) * pillW / 2; // stays centred if more algorithms are added
    for (auto& b : algorithmButtons)
    {
        b->setBounds (x, 20, pillW - 6, pillH);
        x += pillW;
    }

    prevPreset.setBounds (632, 21, 30, 30);
    presetBox.setBounds (666, 20, 184, 32);
    nextPreset.setBounds (854, 21, 30, 30);
    savePresetButton.setBounds (892, 21, 78, 30);

    // ---- hero zone
    mix.setBounds (60, 110, 210, 240);
    visualizer.setBounds (290, 84, 420, 262);
    decay.setBounds (730, 110, 210, 240);
    freeze.setBounds (440, 348, 120, 30);

    // ---- panels
    background.setPanels ({ { panelRect (0), "SPACE",  kSpace },
                            { panelRect (1), "TONE",   kTone },
                            { panelRect (2), "MOTION", kMotion },
                            { panelRect (3), "OUTPUT", kOutput } });

    auto placeRow = [] (juce::Rectangle<float> panel, std::initializer_list<NeonKnob*> knobs)
    {
        auto area = panel.reduced (10.0f, 0.0f).withTrimmedTop (40.0f).withTrimmedBottom (14.0f).toNearestInt();
        const int w = area.getWidth() / (int) knobs.size();
        for (auto* k : knobs)
            k->setBounds (area.removeFromLeft (w));
    };

    placeRow (panelRect (0), { &predelay, &size, &early });
    placeRow (panelRect (1), { &damping, &lowCut, &highCut });
    placeRow (panelRect (2), { &diffusion, &modRate, &modDepth });
    placeRow (panelRect (3), { &width, &output });
}

void AuroraAudioProcessorEditor::Content::paintOverChildren (juce::Graphics& g)
{
    // ---- logo: gradient word-mark
    const juce::Rectangle<float> logo (30.0f, 14.0f, 220.0f, 34.0f);
    juce::ColourGradient grad (theme::pink, logo.getX(), 0.0f, theme::cyan, logo.getX() + 170.0f, 0.0f, false);
    grad.addColour (0.5, theme::violet);

    g.setColour (theme::violet.withAlpha (0.25f));
    g.setFont (theme::wideFont (30.0f, 0.38f));
    g.drawText ("AURORA", logo.translated (0.0f, 1.5f), juce::Justification::centredLeft, false);

    g.setGradientFill (grad);
    g.drawText ("AURORA", logo, juce::Justification::centredLeft, false);

    g.setColour (theme::textDim);
    g.setFont (theme::wideFont (10.5f, 0.6f));
    g.drawText ("REVERB  \xc2\xb7  v" JucePlugin_VersionString, logo.translated (2.0f, 30.0f).withHeight (16.0f),
                juce::Justification::centredLeft, false);
}

// =============================================================================
AuroraAudioProcessorEditor::AuroraAudioProcessorEditor (AuroraAudioProcessor& p)
    : AudioProcessorEditor (p), processor (p), content (p)
{
    setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (content);

    const double ratio = (double) theme::kDesignWidth / (double) theme::kDesignHeight;
    setResizable (true, true);
    setResizeLimits (700, juce::roundToInt (700 / ratio), 1800, juce::roundToInt (1800 / ratio));
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio (ratio);

    const float scale = (float) processor.state.state.getProperty (kUiScaleProperty, 1.0f);
    setSize (juce::roundToInt ((float) theme::kDesignWidth * scale), juce::roundToInt ((float) theme::kDesignHeight * scale));
}

AuroraAudioProcessorEditor::~AuroraAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void AuroraAudioProcessorEditor::resized()
{
    const float scale = (float) getWidth() / (float) theme::kDesignWidth;
    content.setBounds (0, 0, theme::kDesignWidth, theme::kDesignHeight);
    content.setTransform (juce::AffineTransform::scale (scale));
    processor.state.state.setProperty (kUiScaleProperty, scale, nullptr);
}
