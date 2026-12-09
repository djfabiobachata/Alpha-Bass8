#include "Params.h"
#include "engine/Genres.h"
#include "engine/Theory.h"

namespace ab8::pid
{
using namespace juce;
using APF = AudioParameterFloat;
using APC = AudioParameterChoice;
using APB = AudioParameterBool;

static NormalisableRange<float> skewed (float lo, float hi, float centre)
{
    NormalisableRange<float> r (lo, hi);
    r.setSkewForCentre (centre);
    return r;
}

static AudioParameterFloatAttributes pct()
{
    return AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; })
                                          .withValueFromStringFunction ([] (const String& s) { return s.getFloatValue(); });
}

static AudioParameterFloatAttributes secs()
{
    return AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
    {
        return v < 1.0f ? String (roundToInt (v * 1000.0f)) + " ms" : String (v, 2) + " s";
    }).withValueFromStringFunction ([] (const String& s)
    {
        return s.containsIgnoreCase ("ms") ? s.getFloatValue() / 1000.0f : s.getFloatValue();
    });
}

static AudioParameterFloatAttributes hz()
{
    return AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
    {
        return v < 1000.0f ? String (roundToInt (v)) + " Hz" : String (v / 1000.0f, 2) + " kHz";
    }).withValueFromStringFunction ([] (const String& s)
    {
        return s.containsIgnoreCase ("k") ? s.getFloatValue() * 1000.0f : s.getFloatValue();
    });
}

static AudioParameterFloatAttributes unit (const char* u, int decimals = 0)
{
    const String suffix (u);
    return AudioParameterFloatAttributes().withStringFromValueFunction ([suffix, decimals] (float v, int)
    {
        return (decimals == 0 ? String (roundToInt (v)) : String (v, decimals)) + suffix;
    }).withValueFromStringFunction ([] (const String& s) { return s.getFloatValue(); });
}

AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    auto addF = [&l] (const char* id, const char* name, NormalisableRange<float> r, float def, AudioParameterFloatAttributes a)
    {
        l.add (std::make_unique<APF> (ParameterID { id, 1 }, name, r, def, a));
    };
    auto addC = [&l] (const char* id, const char* name, const StringArray& c, int def)
    {
        l.add (std::make_unique<APC> (ParameterID { id, 1 }, name, c, def));
    };

    StringArray genreNames;
    for (auto& g : genres()) genreNames.add (g.name);
    StringArray scaleNames;
    for (auto& s : scales()) scaleNames.add (s.name);
    StringArray progNames;
    for (auto& p : progressions()) progNames.add (p.name);

    // ---------------------------------------------------------------- generator
    addC (genre, "Genre", genreNames, 0);
    addC (key, "Key", noteNames(), 9);
    addC (scale, "Scale", scaleNames, 0);
    addC (bars, "Bars", { "1 Bar", "2 Bars", "4 Bars", "8 Bars" }, 2);
    addC (progression, "Progression", progNames, 16);
    addF (complexity, "Complexity", { 0.0f, 100.0f, 1.0f }, 50.0f, pct());
    addF (density, "Density", { 0.0f, 100.0f, 1.0f }, 50.0f, pct());
    addF (octaves, "Octave Jumps", { 0.0f, 100.0f, 1.0f }, 40.0f, pct());
    addF (slideAmt, "Slides", { 0.0f, 100.0f, 1.0f }, 40.0f, pct());
    addF (swing, "Swing", { 0.0f, 100.0f, 1.0f }, 0.0f, pct());
    addC (octaveShift, "Octave", { "-2", "-1", "0", "+1", "+2" }, 2);

    // ---------------------------------------------------------------- playback
    l.add (std::make_unique<APB> (ParameterID { autoPlay, 1 }, "Pattern Play", true));
    addC (inputMode, "MIDI Input", { "Chord Listen", "Play Synth", "Transpose" }, 0);
    l.add (std::make_unique<APB> (ParameterID { sound, 1 }, "Internal Sound", true));
    addF (bpm, "Internal BPM", { 40.0f, 240.0f, 0.01f }, 128.0f, unit (" BPM", 2));

    // ---------------------------------------------------------------- sound
    const StringArray waves { "Sine", "Triangle", "Saw", "Square", "Pulse" };
    addC (engine, "Engine", { "Analog", "String", "Sampler" }, 1);
    addC (waveA, "Osc A Wave", waves, 2);
    addC (waveB, "Osc B Wave", waves, 3);
    addF (semiB, "Osc B Semi", { -24.0f, 24.0f, 1.0f }, 0.0f, unit (" st"));
    addF (detune, "Osc B Detune", { 0.0f, 100.0f, 1.0f }, 0.0f, pct());
    addF (mixAB, "Osc A/B Mix", { 0.0f, 100.0f, 1.0f }, 0.0f, pct());
    addF (sub, "Sub", { 0.0f, 100.0f, 1.0f }, 35.0f, pct());
    addF (noise, "Noise", { 0.0f, 100.0f, 1.0f }, 0.0f, pct());
    addF (pluckBright, "String Tone", { 0.0f, 100.0f, 1.0f }, 55.0f, pct());
    addF (pluckDecay, "String Sustain", skewed (0.1f, 8.0f, 1.5f), 2.5f, secs());
    l.add (std::make_unique<AudioParameterInt> (ParameterID { sampleRoot, 1 }, "Sample Root", 12, 96, 48,
              AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return midiNoteName (v); })));
    addF (sampleStart, "Sample Start", { 0.0f, 100.0f, 1.0f }, 0.0f, pct());
    addC (filterType, "Filter Type", { "LP 12", "LP 24", "Band", "High" }, 1);
    addF (cutoff, "Cutoff", skewed (20.0f, 20000.0f, 900.0f), 1200.0f, hz());
    addF (reso, "Resonance", { 0.0f, 100.0f, 1.0f }, 15.0f, pct());
    addF (envAmt, "Filter Env", { -100.0f, 100.0f, 1.0f }, 25.0f, pct());
    addF (fDecay, "Filter Decay", skewed (0.01f, 3.0f, 0.3f), 0.3f, secs());
    addF (keytrack, "Key Track", { 0.0f, 100.0f, 1.0f }, 30.0f, pct());
    addF (attack, "Attack", skewed (0.0005f, 2.0f, 0.05f), 0.002f, secs());
    addF (decay, "Decay", skewed (0.01f, 4.0f, 0.5f), 0.6f, secs());
    addF (sustain, "Sustain", { 0.0f, 100.0f, 1.0f }, 75.0f, pct());
    addF (release, "Release", skewed (0.005f, 3.0f, 0.2f), 0.08f, secs());
    addF (velSens, "Velocity", { 0.0f, 100.0f, 1.0f }, 50.0f, pct());
    addF (pitchAmt, "Pitch Env", { 0.0f, 36.0f, 0.1f }, 0.0f, unit (" st", 1));
    addF (pitchTime, "Pitch Time", skewed (0.005f, 0.6f, 0.08f), 0.06f, secs());
    addF (glide, "Glide", skewed (0.0f, 1.0f, 0.12f), 0.08f, secs());
    addC (glideMode, "Glide Mode", { "Slide Notes", "Always", "Off" }, 0);
    addF (drive, "Drive", { 0.0f, 100.0f, 1.0f }, 10.0f, pct());
    addF (chorus, "Chorus", { 0.0f, 100.0f, 1.0f }, 0.0f, pct());
    addF (reverb, "Reverb", { 0.0f, 100.0f, 1.0f }, 0.0f, pct());
    addF (glue, "Glue", { 0.0f, 100.0f, 1.0f }, 20.0f, pct());
    addF (width, "Width", { 0.0f, 100.0f, 1.0f }, 50.0f, pct());
    addF (volume, "Volume", { -36.0f, 6.0f, 0.1f }, -3.0f, unit (" dB", 1));
    return l;
}
} // namespace ab8::pid
