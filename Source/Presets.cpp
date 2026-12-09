#include "Presets.h"
#include "Params.h"

namespace ab8
{
using namespace pid;

// waves: 0 Sine 1 Triangle 2 Saw 3 Square 4 Pulse     engine: 0 Analog 1 String 2 Sampler
// filterType: 0 LP12 1 LP24 2 Band 3 High             glideMode: 0 Slide 1 Always 2 Off
const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> p {
        // ------------------------------------------------------------ Bachata / Electric
        { "Bachata Electric", "Bachata", { { engine, 1 }, { pluckBright, 50 }, { pluckDecay, 2.5f }, { sub, 30 }, { filterType, 1 }, { cutoff, 1300 }, { reso, 10 }, { envAmt, 15 }, { fDecay, 0.3f }, { attack, 0.001f }, { decay, 1.2f }, { sustain, 70 }, { release, 0.12f }, { drive, 8 }, { glue, 30 }, { chorus, 5 } } },
        { "Bachata Moderna",  "Bachata", { { engine, 1 }, { pluckBright, 42 }, { pluckDecay, 3.0f }, { sub, 40 }, { filterType, 1 }, { cutoff, 1000 }, { reso, 8 }, { envAmt, 12 }, { decay, 1.5f }, { sustain, 75 }, { release, 0.15f }, { drive, 12 }, { chorus, 12 }, { glide, 0.1f }, { glue, 35 } } },
        { "Bachata Derecho",  "Bachata", { { engine, 1 }, { pluckBright, 65 }, { pluckDecay, 1.5f }, { sub, 25 }, { filterType, 1 }, { cutoff, 1800 }, { envAmt, 25 }, { fDecay, 0.15f }, { decay, 0.6f }, { sustain, 50 }, { release, 0.06f }, { drive, 15 }, { glue, 40 } } },
        { "Bachata Deep Sub", "Bachata", { { engine, 0 }, { waveA, 1 }, { sub, 50 }, { filterType, 1 }, { cutoff, 450 }, { reso, 10 }, { envAmt, 15 }, { attack, 0.01f }, { decay, 1.0f }, { sustain, 80 }, { release, 0.3f }, { glide, 0.15f }, { chorus, 10 }, { reverb, 8 }, { drive, 6 } } },
        { "Bachata 808",      "Bachata", { { engine, 0 }, { waveA, 0 }, { sub, 0 }, { filterType, 0 }, { cutoff, 3000 }, { envAmt, 0 }, { attack, 0.001f }, { decay, 2.5f }, { sustain, 60 }, { release, 0.25f }, { pitchAmt, 4 }, { pitchTime, 0.05f }, { drive, 18 }, { glide, 0.14f }, { glue, 30 } } },
        { "Tumbao Bass",      "Bachata", { { engine, 1 }, { pluckBright, 38 }, { pluckDecay, 3.5f }, { sub, 35 }, { filterType, 1 }, { cutoff, 1100 }, { attack, 0.003f }, { decay, 1.5f }, { sustain, 70 }, { release, 0.15f }, { glue, 30 } } },
        { "Fretless Round",   "Bachata", { { engine, 1 }, { pluckBright, 35 }, { pluckDecay, 4.0f }, { sub, 25 }, { glide, 0.12f }, { glideMode, 1 }, { cutoff, 900 }, { chorus, 20 }, { sustain, 80 } } },

        // ------------------------------------------------------------ 808
        { "808 Classic",      "808", { { engine, 0 }, { waveA, 0 }, { sub, 0 }, { filterType, 0 }, { cutoff, 6000 }, { reso, 0 }, { envAmt, 0 }, { attack, 0.001f }, { decay, 1.6f }, { sustain, 30 }, { release, 0.25f }, { pitchAmt, 7 }, { pitchTime, 0.05f }, { drive, 25 }, { glide, 0.09f }, { glue, 30 } } },
        { "808 Long Glide",   "808", { { engine, 0 }, { waveA, 0 }, { sub, 0 }, { filterType, 0 }, { cutoff, 6000 }, { envAmt, 0 }, { attack, 0.001f }, { decay, 3.0f }, { sustain, 60 }, { release, 0.3f }, { pitchAmt, 5 }, { pitchTime, 0.05f }, { drive, 15 }, { glide, 0.18f }, { glue, 30 } } },
        { "808 Distorted",    "808", { { engine, 0 }, { waveA, 0 }, { sub, 0 }, { filterType, 0 }, { cutoff, 4000 }, { envAmt, 0 }, { attack, 0.001f }, { decay, 2.0f }, { sustain, 40 }, { release, 0.25f }, { pitchAmt, 9 }, { pitchTime, 0.04f }, { drive, 70 }, { glide, 0.1f }, { glue, 40 } } },
        { "808 Punchy",       "808", { { engine, 0 }, { waveA, 0 }, { sub, 0 }, { filterType, 0 }, { cutoff, 6000 }, { envAmt, 0 }, { attack, 0.001f }, { decay, 0.6f }, { sustain, 20 }, { release, 0.15f }, { pitchAmt, 12 }, { pitchTime, 0.03f }, { drive, 35 }, { glue, 35 } } },
        { "808 Drill Slide",  "808", { { engine, 0 }, { waveA, 0 }, { sub, 0 }, { filterType, 0 }, { cutoff, 5000 }, { envAmt, 0 }, { attack, 0.001f }, { decay, 2.5f }, { sustain, 55 }, { release, 0.25f }, { pitchAmt, 4 }, { pitchTime, 0.05f }, { drive, 30 }, { glide, 0.14f }, { glue, 35 } } },
        { "808 Deep Boom",    "808", { { engine, 0 }, { waveA, 0 }, { sub, 20 }, { filterType, 0 }, { cutoff, 2000 }, { envAmt, 0 }, { attack, 0.001f }, { decay, 3.5f }, { sustain, 70 }, { release, 0.35f }, { pitchAmt, 3 }, { pitchTime, 0.06f }, { drive, 8 }, { glue, 25 } } },

        // ------------------------------------------------------------ Sub
        { "Pure Sub",         "Sub", { { engine, 0 }, { waveA, 0 }, { sub, 0 }, { filterType, 0 }, { cutoff, 5000 }, { envAmt, 0 }, { attack, 0.003f }, { decay, 0.5f }, { sustain, 100 }, { release, 0.08f }, { drive, 0 }, { glue, 10 } } },
        { "Warm Sub",         "Sub", { { engine, 0 }, { waveA, 1 }, { sub, 40 }, { filterType, 1 }, { cutoff, 600 }, { envAmt, 10 }, { sustain, 90 }, { drive, 15 } } },
        { "Sub Triangle",     "Sub", { { engine, 0 }, { waveA, 1 }, { sub, 20 }, { filterType, 0 }, { cutoff, 1500 }, { envAmt, 0 }, { sustain, 95 } } },
        { "Ambient Sub Pad",  "Sub", { { engine, 0 }, { waveA, 2 }, { waveB, 2 }, { mixAB, 50 }, { detune, 40 }, { sub, 40 }, { filterType, 1 }, { cutoff, 350 }, { reso, 20 }, { envAmt, 5 }, { attack, 0.25f }, { decay, 2.0f }, { sustain, 90 }, { release, 1.2f }, { reverb, 35 }, { chorus, 35 }, { width, 80 } } },

        // ------------------------------------------------------------ Analog
        { "Moog Classic",     "Analog", { { engine, 0 }, { waveA, 2 }, { waveB, 3 }, { mixAB, 30 }, { sub, 30 }, { filterType, 1 }, { cutoff, 500 }, { reso, 25 }, { envAmt, 45 }, { fDecay, 0.25f }, { sustain, 70 }, { drive, 20 } } },
        { "Fat Square",       "Analog", { { engine, 0 }, { waveA, 3 }, { waveB, 2 }, { semiB, -12 }, { mixAB, 30 }, { sub, 20 }, { filterType, 1 }, { cutoff, 700 }, { reso, 10 }, { envAmt, 30 } } },
        { "Analog Round",     "Analog", { { engine, 0 }, { waveA, 1 }, { waveB, 3 }, { mixAB, 25 }, { sub, 30 }, { filterType, 0 }, { cutoff, 900 }, { reso, 5 }, { envAmt, 15 } } },
        { "Pop Pulse",        "Analog", { { engine, 0 }, { waveA, 4 }, { sub, 30 }, { filterType, 1 }, { cutoff, 1500 }, { envAmt, 35 }, { fDecay, 0.2f }, { decay, 0.3f }, { sustain, 50 } } },
        { "Synthwave Saw",    "Analog", { { engine, 0 }, { waveA, 2 }, { waveB, 2 }, { detune, 25 }, { mixAB, 50 }, { sub, 25 }, { filterType, 1 }, { cutoff, 1100 }, { reso, 25 }, { envAmt, 40 }, { fDecay, 0.18f }, { decay, 0.25f }, { sustain, 40 }, { chorus, 20 } } },
        { "Lo-Fi Warm",       "Analog", { { engine, 0 }, { waveA, 1 }, { sub, 35 }, { filterType, 1 }, { cutoff, 500 }, { reso, 5 }, { envAmt, 10 }, { noise, 4 }, { drive, 25 }, { sustain, 60 }, { attack, 0.005f }, { release, 0.12f }, { chorus, 12 } } },
        { "Dancehall Round",  "Analog", { { engine, 0 }, { waveA, 0 }, { waveB, 1 }, { mixAB, 30 }, { sub, 30 }, { filterType, 0 }, { cutoff, 2000 }, { envAmt, 0 }, { pitchAmt, 2 }, { pitchTime, 0.04f }, { decay, 0.8f }, { sustain, 60 }, { drive, 20 } } },

        // ------------------------------------------------------------ Reese / Growl
        { "Reese Classic",    "Reese", { { engine, 0 }, { waveA, 2 }, { waveB, 2 }, { detune, 55 }, { mixAB, 50 }, { sub, 45 }, { filterType, 1 }, { cutoff, 900 }, { reso, 15 }, { envAmt, 10 }, { width, 80 }, { chorus, 15 } } },
        { "Neuro Reese",      "Reese", { { engine, 0 }, { waveA, 2 }, { waveB, 2 }, { detune, 80 }, { mixAB, 50 }, { sub, 40 }, { filterType, 1 }, { cutoff, 1800 }, { reso, 35 }, { envAmt, 20 }, { drive, 55 }, { width, 70 } } },
        { "Wobble Growl",     "Reese", { { engine, 0 }, { waveA, 2 }, { waveB, 3 }, { semiB, 12 }, { mixAB, 40 }, { sub, 40 }, { filterType, 1 }, { cutoff, 400 }, { reso, 55 }, { envAmt, 60 }, { fDecay, 0.12f }, { drive, 60 } } },
        { "Dark Reese",       "Reese", { { engine, 0 }, { waveA, 2 }, { waveB, 2 }, { detune, 35 }, { mixAB, 50 }, { sub, 50 }, { filterType, 1 }, { cutoff, 380 }, { reso, 10 }, { envAmt, 5 } } },

        // ------------------------------------------------------------ Acid / Dance
        { "Acid Squelch",     "Acid", { { engine, 0 }, { waveA, 2 }, { sub, 0 }, { filterType, 1 }, { cutoff, 280 }, { reso, 82 }, { envAmt, 75 }, { fDecay, 0.15f }, { decay, 0.2f }, { sustain, 50 }, { drive, 35 }, { glide, 0.06f }, { keytrack, 50 } } },
        { "Acid Rubber",      "Acid", { { engine, 0 }, { waveA, 3 }, { sub, 15 }, { filterType, 1 }, { cutoff, 350 }, { reso, 70 }, { envAmt, 60 }, { fDecay, 0.2f }, { drive, 20 } } },
        { "Deep House Organ", "Dance", { { engine, 0 }, { waveA, 0 }, { waveB, 3 }, { semiB, 12 }, { mixAB, 25 }, { sub, 30 }, { filterType, 0 }, { cutoff, 900 }, { reso, 5 }, { envAmt, 20 }, { decay, 0.25f }, { sustain, 40 }, { release, 0.06f } } },
        { "Tech Rolling",     "Dance", { { engine, 0 }, { waveA, 2 }, { sub, 40 }, { filterType, 1 }, { cutoff, 450 }, { reso, 30 }, { envAmt, 55 }, { fDecay, 0.09f }, { decay, 0.15f }, { sustain, 20 }, { drive, 15 } } },
        { "Techno Pluck",     "Dance", { { engine, 0 }, { waveA, 3 }, { sub, 30 }, { filterType, 1 }, { cutoff, 300 }, { reso, 40 }, { envAmt, 70 }, { fDecay, 0.07f }, { decay, 0.12f }, { sustain, 10 }, { drive, 30 } } },
        { "Future Pluck",     "Dance", { { engine, 0 }, { waveA, 2 }, { waveB, 2 }, { detune, 20 }, { mixAB, 50 }, { sub, 30 }, { filterType, 1 }, { cutoff, 700 }, { reso, 20 }, { envAmt, 70 }, { fDecay, 0.14f }, { decay, 0.3f }, { sustain, 25 }, { chorus, 25 }, { reverb, 10 } } },

        // ------------------------------------------------------------ Pluck / Band
        { "Funk Pluck",       "Pluck", { { engine, 1 }, { pluckBright, 80 }, { pluckDecay, 1.2f }, { sub, 15 }, { filterType, 0 }, { cutoff, 2500 }, { envAmt, 20 }, { drive, 15 } } },
        { "Disco Octave",     "Pluck", { { engine, 0 }, { waveA, 2 }, { waveB, 3 }, { mixAB, 40 }, { sub, 20 }, { filterType, 1 }, { cutoff, 900 }, { envAmt, 40 }, { fDecay, 0.12f }, { decay, 0.2f }, { sustain, 35 } } },
        { "Rubber Pluck",     "Pluck", { { engine, 0 }, { waveA, 0 }, { waveB, 3 }, { mixAB, 20 }, { sub, 20 }, { pitchAmt, 3 }, { pitchTime, 0.02f }, { filterType, 1 }, { cutoff, 800 }, { envAmt, 50 } } },
        { "Finger Bass",      "Pluck", { { engine, 1 }, { pluckBright, 45 }, { pluckDecay, 2.0f }, { sub, 20 }, { filterType, 1 }, { cutoff, 1500 } } },
        { "Afro Bass",        "Pluck", { { engine, 1 }, { pluckBright, 55 }, { pluckDecay, 2.0f }, { sub, 30 }, { filterType, 1 }, { cutoff, 1400 }, { chorus, 8 } } },
        { "Rock Pick",        "Pluck", { { engine, 1 }, { pluckBright, 85 }, { pluckDecay, 2.0f }, { sub, 15 }, { filterType, 0 }, { cutoff, 3500 }, { drive, 45 } } },
        { "Metal Drive",      "Pluck", { { engine, 1 }, { pluckBright, 90 }, { pluckDecay, 1.8f }, { sub, 10 }, { filterType, 0 }, { cutoff, 4000 }, { drive, 75 }, { glue, 50 } } },

        // ------------------------------------------------------------ Sampler
        { "Sampler (load your sound)", "Sampler", { { engine, 2 }, { sub, 0 }, { filterType, 0 }, { cutoff, 18000 }, { envAmt, 0 }, { sustain, 100 }, { drive, 0 }, { glue, 10 } } },
    };
    return p;
}

int presetIndexByName (const juce::String& name)
{
    const auto& p = factoryPresets();
    for (size_t i = 0; i < p.size(); ++i)
        if (p[i].name == name) return (int) i;
    return -1;
}

static void setValue (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, float v)
{
    if (auto* prm = apvts.getParameter (id))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (v));
        prm->endChangeGesture();
    }
}

void applyPreset (juce::AudioProcessorValueTreeState& apvts, const Preset& p)
{
    for (auto& id : soundParams())
        if (auto* prm = apvts.getParameter (id))
            setValue (apvts, id, prm->convertFrom0to1 (prm->getDefaultValue()));
    for (auto& [id, v] : p.values)
        setValue (apvts, id, v);
}

void randomizeSound (juce::AudioProcessorValueTreeState& apvts, juce::Random& r)
{
    auto pick = [&r] (float lo, float hi) { return lo + r.nextFloat() * (hi - lo); };
    // start from a random factory sound (excluding the sampler) and push it around musically
    const auto& all = factoryPresets();
    applyPreset (apvts, all[(size_t) r.nextInt ((int) all.size() - 1)]);

    const int eng = r.nextFloat() < 0.65f ? 0 : 1;
    setValue (apvts, engine, (float) eng);
    if (eng == 0)
    {
        setValue (apvts, waveA, (float) r.nextInt (5));
        setValue (apvts, waveB, (float) r.nextInt (5));
        setValue (apvts, mixAB, r.nextFloat() < 0.5f ? 0.0f : pick (10, 60));
        setValue (apvts, detune, r.nextFloat() < 0.6f ? 0.0f : pick (5, 70));
        setValue (apvts, semiB, (float) std::array<int, 5> { 0, 0, 12, -12, 7 } [(size_t) r.nextInt (5)]);
        setValue (apvts, pitchAmt, r.nextFloat() < 0.75f ? 0.0f : pick (2, 12));
    }
    else
    {
        setValue (apvts, pluckBright, pick (25, 90));
        setValue (apvts, pluckDecay, pick (0.8f, 4.0f));
    }
    setValue (apvts, sub, pick (0, 55));
    setValue (apvts, filterType, r.nextFloat() < 0.7f ? 1.0f : 0.0f);
    setValue (apvts, cutoff, std::exp (pick (std::log (250.0f), std::log (4000.0f))));
    setValue (apvts, reso, pick (0, 60));
    setValue (apvts, envAmt, pick (-10, 70));
    setValue (apvts, fDecay, pick (0.06f, 0.8f));
    setValue (apvts, decay, pick (0.15f, 2.0f));
    setValue (apvts, sustain, pick (20, 95));
    setValue (apvts, release, pick (0.03f, 0.35f));
    setValue (apvts, drive, pick (0, 55));
    setValue (apvts, chorus, r.nextFloat() < 0.6f ? 0.0f : pick (5, 40));
    setValue (apvts, reverb, r.nextFloat() < 0.75f ? 0.0f : pick (5, 25));
    setValue (apvts, glide, pick (0.03f, 0.18f));
}
} // namespace ab8
