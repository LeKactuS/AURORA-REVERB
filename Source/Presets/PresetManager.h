#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace aurora
{
/**
    Factory presets (compiled in) + user presets (.aurora XML files in
    Documents/Aurora Reverb/Presets). Also exposed to the host as "programs",
    so FL Studio's own preset arrows work.
*/
class PresetManager
{
public:
    struct Preset
    {
        juce::String name;
        bool isFactory = true;
        juce::File file;                                  // user presets only
        std::vector<std::pair<juce::String, float>> values; // factory presets only (real units)
    };

    explicit PresetManager (juce::AudioProcessorValueTreeState& state);

    static juce::File getUserPresetFolder();

    /** Rescans the user folder (message thread). */
    void refresh();

    const std::vector<Preset>& getPresets() const noexcept { return presets; }
    int getCurrentIndex() const noexcept { return currentIndex; }
    juce::String getCurrentName() const;

    void load (int index);

    /** Marks a preset as current without applying it (after a project reload). */
    void selectByName (const juce::String& name);
    void loadNext()     { if (! presets.empty()) load ((currentIndex + 1) % (int) presets.size()); }
    void loadPrevious() { if (! presets.empty()) load ((currentIndex - 1 + (int) presets.size()) % (int) presets.size()); }

    /** Saves the current state as a user preset and selects it. */
    bool saveUserPreset (const juce::File& file);

    std::function<void()> onPresetChanged;

private:
    void applyValues (const std::vector<std::pair<juce::String, float>>& values);

    juce::AudioProcessorValueTreeState& state;
    std::vector<Preset> presets;
    int currentIndex = 0;
};
} // namespace aurora
