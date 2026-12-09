// Parameter IDs and layout.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace ab8::pid
{
// generator
inline constexpr const char* genre = "genre";
inline constexpr const char* key = "key";
inline constexpr const char* scale = "scale";
inline constexpr const char* bars = "bars";
inline constexpr const char* progression = "progression";
inline constexpr const char* complexity = "complexity";
inline constexpr const char* density = "density";
inline constexpr const char* octaves = "octaves";
inline constexpr const char* slideAmt = "slideAmt";
inline constexpr const char* swing = "swing";
inline constexpr const char* octaveShift = "octaveShift";
// playback
inline constexpr const char* autoPlay = "autoPlay";
inline constexpr const char* inputMode = "inputMode";
inline constexpr const char* sound = "sound";
inline constexpr const char* bpm = "bpm";
// sound
inline constexpr const char* engine = "engine";
inline constexpr const char* waveA = "waveA";
inline constexpr const char* waveB = "waveB";
inline constexpr const char* semiB = "semiB";
inline constexpr const char* detune = "detune";
inline constexpr const char* mixAB = "mixAB";
inline constexpr const char* sub = "sub";
inline constexpr const char* noise = "noise";
inline constexpr const char* pluckBright = "pluckBright";
inline constexpr const char* pluckDecay = "pluckDecay";
inline constexpr const char* sampleRoot = "sampleRoot";
inline constexpr const char* sampleStart = "sampleStart";
inline constexpr const char* filterType = "filterType";
inline constexpr const char* cutoff = "cutoff";
inline constexpr const char* reso = "reso";
inline constexpr const char* envAmt = "envAmt";
inline constexpr const char* fDecay = "fDecay";
inline constexpr const char* keytrack = "keytrack";
inline constexpr const char* attack = "attack";
inline constexpr const char* decay = "decay";
inline constexpr const char* sustain = "sustain";
inline constexpr const char* release = "release";
inline constexpr const char* velSens = "velSens";
inline constexpr const char* pitchAmt = "pitchAmt";
inline constexpr const char* pitchTime = "pitchTime";
inline constexpr const char* glide = "glide";
inline constexpr const char* glideMode = "glideMode";
inline constexpr const char* drive = "drive";
inline constexpr const char* chorus = "chorus";
inline constexpr const char* reverb = "reverb";
inline constexpr const char* glue = "glue";
inline constexpr const char* width = "width";
inline constexpr const char* volume = "volume";

/** Parameters that belong to the sound (presets / randomize touch only these). */
inline const juce::StringArray& soundParams()
{
    static const juce::StringArray s { engine, waveA, waveB, semiB, detune, mixAB, sub, noise, pluckBright, pluckDecay,
                                       sampleRoot, sampleStart, filterType, cutoff, reso, envAmt, fDecay, keytrack,
                                       attack, decay, sustain, release, velSens, pitchAmt, pitchTime, glide, glideMode,
                                       drive, chorus, reverb, glue, width };
    return s;
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
} // namespace ab8::pid
