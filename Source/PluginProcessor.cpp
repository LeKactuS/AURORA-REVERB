#include "PluginProcessor.h"

#include "PluginEditor.h"

AuroraAudioProcessor::AuroraAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "AURORA", aurora::createParameterLayout()),
      presets (state),
      snapshot (state)
{
}

bool AuroraAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();

    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;

    // mono -> stereo is allowed (classic for reverbs), stereo -> mono is not
    return in == out || (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo());
}

void AuroraAudioProcessor::prepareToPlay (double sampleRate, int)
{
    engine.setParams (snapshot.read());
    engine.prepare (sampleRate);
}

void AuroraAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals; // reverb tails decay towards tiny numbers: avoid CPU spikes

    const int numSamples = buffer.getNumSamples();
    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();

    if (numOut == 0 || numSamples == 0)
        return;

    // mono input feeding a stereo output: duplicate the input
    if (numIn == 1 && numOut >= 2)
        buffer.copyFrom (1, 0, buffer, 0, 0, numSamples);

    float* left  = buffer.getWritePointer (0);
    float* right = numOut > 1 ? buffer.getWritePointer (1) : left;

    meter.input.store (LevelMeter::rms (left, numSamples));

    engine.setParams (snapshot.read());

    if (right == left)
    {
        // mono output: process a temporary stereo pair, then fold down
        // (only happens in mono-only hosts; tiny stack buffer, no allocation)
        constexpr int kChunk = aurora::dsp::ReverbEngine::kMaxChunk;
        float tmpL[kChunk], tmpR[kChunk];
        for (int start = 0; start < numSamples; start += kChunk)
        {
            const int n = std::min (kChunk, numSamples - start);
            std::copy (left + start, left + start + n, tmpL);
            std::copy (left + start, left + start + n, tmpR);
            engine.process (tmpL, tmpR, n);
            for (int i = 0; i < n; ++i)
                left[start + i] = 0.5f * (tmpL[i] + tmpR[i]);
        }
    }
    else
    {
        engine.process (left, right, numSamples);
    }

    meter.output.store (LevelMeter::rms (left, numSamples));
}

juce::AudioProcessorEditor* AuroraAudioProcessor::createEditor()
{
    return new AuroraAudioProcessorEditor (*this);
}

int AuroraAudioProcessor::getNumPrograms()
{
    return juce::jmax (1, (int) presets.getPresets().size());
}

int AuroraAudioProcessor::getCurrentProgram()
{
    return presets.getCurrentIndex();
}

void AuroraAudioProcessor::setCurrentProgram (int index)
{
    presets.load (index);
}

const juce::String AuroraAudioProcessor::getProgramName (int index)
{
    const auto& list = presets.getPresets();
    return juce::isPositiveAndBelow (index, (int) list.size()) ? list[(size_t) index].name : juce::String();
}

void AuroraAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto tree = state.copyState();
    tree.setProperty ("presetName", presets.getCurrentName(), nullptr);
    if (auto xml = tree.createXml())
        copyXmlToBinary (*xml, destData);
}

void AuroraAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
        {
            state.replaceState (juce::ValueTree::fromXml (*xml));
            presets.selectByName (state.state.getProperty ("presetName").toString());
        }
}

// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AuroraAudioProcessor();
}
