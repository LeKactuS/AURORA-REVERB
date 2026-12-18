#include "PresetManager.h"

#include "Params/Parameters.h"
#include "Presets/FactoryPresets.h"

namespace aurora
{
namespace
{
    constexpr auto kExtension = ".aurora";

    std::vector<PresetManager::Preset> makeFactoryPresets()
    {
        std::vector<PresetManager::Preset> list;
        for (const auto& f : factoryPresets())
        {
            PresetManager::Preset p;
            p.name = f.name;
            for (const auto& v : f.values)
                p.values.emplace_back (v.id, v.value);
            list.push_back (std::move (p));
        }
        return list;
    }
} // namespace

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& s) : state (s)
{
    refresh();
}

juce::File PresetManager::getUserPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
        .getChildFile ("Aurora Reverb").getChildFile ("Presets");
}

void PresetManager::refresh()
{
    const auto currentName = presets.empty() ? juce::String() : getCurrentName();
    presets = makeFactoryPresets();

    auto folder = getUserPresetFolder();
    if (folder.isDirectory())
    {
        auto files = folder.findChildFiles (juce::File::findFiles, false, juce::String ("*") + kExtension);
        files.sort();
        for (const auto& f : files)
        {
            Preset p;
            p.name = f.getFileNameWithoutExtension();
            p.isFactory = false;
            p.file = f;
            presets.push_back (std::move (p));
        }
    }

    for (size_t i = 0; i < presets.size(); ++i)
        if (presets[i].name == currentName)
            currentIndex = (int) i;
}

juce::String PresetManager::getCurrentName() const
{
    return juce::isPositiveAndBelow (currentIndex, (int) presets.size()) ? presets[(size_t) currentIndex].name : juce::String();
}

void PresetManager::applyValues (const std::vector<std::pair<juce::String, float>>& values)
{
    // start from defaults so a preset never inherits stray values from the previous one
    for (auto* param : state.processor.getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
        {
            ranged->beginChangeGesture();
            ranged->setValueNotifyingHost (ranged->getDefaultValue());
            ranged->endChangeGesture();
        }

    for (const auto& [id, value] : values)
        if (auto* param = state.getParameter (id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (value));
            param->endChangeGesture();
        }
}

void PresetManager::load (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;

    const auto& preset = presets[(size_t) index];

    if (preset.isFactory)
    {
        applyValues (preset.values);
    }
    else if (auto xml = juce::XmlDocument::parse (preset.file))
    {
        // APVTS format: <PARAMS><PARAM id="mix" value="30"/>...</PARAMS>
        std::vector<std::pair<juce::String, float>> values;
        for (auto* child : xml->getChildIterator())
            if (child->hasTagName ("PARAM"))
                values.emplace_back (child->getStringAttribute ("id"), (float) child->getDoubleAttribute ("value"));
        applyValues (values);
    }

    currentIndex = index;
    if (onPresetChanged)
        onPresetChanged();
}

void PresetManager::selectByName (const juce::String& name)
{
    for (size_t i = 0; i < presets.size(); ++i)
        if (presets[i].name == name)
        {
            currentIndex = (int) i;
            if (onPresetChanged)
                onPresetChanged();
            return;
        }
}

bool PresetManager::saveUserPreset (const juce::File& requested)
{
    auto file = requested.withFileExtension (kExtension);
    if (! file.getParentDirectory().createDirectory())
        return false;

    juce::XmlElement xml ("PARAMS");
    for (auto* param : state.processor.getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
        {
            auto* child = xml.createNewChildElement ("PARAM");
            child->setAttribute ("id", ranged->getParameterID());
            child->setAttribute ("value", ranged->convertFrom0to1 (ranged->getValue()));
        }

    if (! xml.writeTo (file))
        return false;

    refresh();
    for (size_t i = 0; i < presets.size(); ++i)
        if (! presets[i].isFactory && presets[i].file == file)
            currentIndex = (int) i;

    if (onPresetChanged)
        onPresetChanged();
    return true;
}
} // namespace aurora
