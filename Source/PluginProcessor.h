#pragma once

#include "DSP/ReverbEngine.h"
#include "Params/Parameters.h"
#include "Presets/PresetManager.h"

#include <juce_audio_processors/juce_audio_processors.h>

/** Lock-free levels published by the audio thread for the visualizer. */
struct LevelMeter
{
    std::atomic<float> input { 0.0f };   // RMS of the incoming block
    std::atomic<float> output { 0.0f };  // RMS of the processed block

    static float rms (const float* data, int n) noexcept
    {
        float acc = 0.0f;
        for (int i = 0; i < n; ++i)
            acc += data[i] * data[i];
        return n > 0 ? std::sqrt (acc / (float) n) : 0.0f;
    }
};

class AuroraAudioProcessor final : public juce::AudioProcessor
{
public:
    AuroraAudioProcessor();
    ~AuroraAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 30.0; }

    // Host "programs" = presets (FL Studio shows them in its preset menu)
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState state;
    aurora::PresetManager presets;
    LevelMeter meter;

private:
    aurora::ParameterSnapshot snapshot;
    aurora::dsp::ReverbEngine engine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AuroraAudioProcessor)
};
