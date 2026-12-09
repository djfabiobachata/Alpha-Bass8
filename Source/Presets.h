// Factory sound presets (sound parameters only; the pattern is never touched by a preset).
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

namespace ab8
{
struct Preset
{
    juce::String name, category;
    std::vector<std::pair<const char*, float>> values;   // overrides on top of the parameter defaults
};

const std::vector<Preset>& factoryPresets();
int presetIndexByName (const juce::String& name);

/** Applies a preset: every sound parameter goes back to its default, then the preset values are set. */
void applyPreset (juce::AudioProcessorValueTreeState& apvts, const Preset& p);

/** Musical random sound (used by the dice button). */
void randomizeSound (juce::AudioProcessorValueTreeState& apvts, juce::Random& rng);
} // namespace ab8
