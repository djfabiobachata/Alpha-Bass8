// Post-synth effects: low end stays mono (chorus/reverb only touch the band above ~180 Hz),
// glue compressor, output gain and a soft safety clipper. Allocation-free after prepare().
#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>

namespace ab8
{
struct FXParams
{
    float chorus = 0.0f;   // 0..1
    float reverb = 0.0f;   // 0..1
    float glue = 0.0f;     // 0..1
    float width = 0.5f;    // 0..1 (stereo width of the upper band)
    float outputDb = 0.0f;
};

class FXChain
{
public:
    void prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        juce::dsp::ProcessSpec mono { sampleRate, (juce::uint32) maxBlock, 1 };
        juce::dsp::ProcessSpec stereo { sampleRate, (juce::uint32) maxBlock, 2 };
        lp.prepare (mono); hp.prepare (mono);
        lp.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
        hp.setType (juce::dsp::LinkwitzRileyFilterType::highpass);
        lp.setCutoffFrequency (180.0f); hp.setCutoffFrequency (180.0f);
        comp.prepare (stereo);
        comp.setRatio (4.0f); comp.setAttack (8.0f); comp.setRelease (120.0f);
        reverb.setSampleRate (sampleRate);
        juce::Reverb::Parameters rp; rp.roomSize = 0.42f; rp.damping = 0.55f; rp.width = 1.0f; rp.wetLevel = 0.0f; rp.dryLevel = 1.0f;
        reverb.setParameters (rp);

        const int maxDelay = (int) (sampleRate * 0.03) + 4;
        chorusBuf.assign ((size_t) juce::nextPowerOfTwo (maxDelay), 0.0f);
        chorusMask = (int) chorusBuf.size() - 1;
        low.assign ((size_t) maxBlock, 0.0f);
        high.assign ((size_t) maxBlock, 0.0f);
        wetL.assign ((size_t) maxBlock, 0.0f);
        wetR.assign ((size_t) maxBlock, 0.0f);
        revR.assign ((size_t) maxBlock, 0.0f);
        gainSmoothed.reset (sampleRate, 0.05);
        reset();
    }

    void reset()
    {
        lp.reset(); hp.reset(); comp.reset(); reverb.reset();
        std::fill (chorusBuf.begin(), chorusBuf.end(), 0.0f);
        lfo = 0.0;
    }

    /** mono -> stereo. `out` must have 1 or 2 channels; `mono` holds numSamples. */
    void process (const float* mono, juce::AudioBuffer<float>& out, int numSamples, const FXParams& p)
    {
        const int nch = out.getNumChannels();
        float* L = out.getWritePointer (0);
        float* R = nch > 1 ? out.getWritePointer (1) : nullptr;

        // split
        for (int i = 0; i < numSamples; ++i)
        {
            low[(size_t) i]  = lp.processSample (0, mono[i]);
            high[(size_t) i] = hp.processSample (0, mono[i]);
        }

        // stereo chorus on the high band
        const float depth = p.chorus;
        const float widthAmt = p.width * 2.0f;
        const double lfoInc = 0.6 / sr;
        for (int i = 0; i < numSamples; ++i)
        {
            const float h = high[(size_t) i];
            chorusBuf[(size_t) writePos] = h;
            float cl = h, cr = h;
            if (depth > 0.001f)
            {
                const float m1 = (float) std::sin (lfo * juce::MathConstants<double>::twoPi);
                const float m2 = (float) std::cos (lfo * juce::MathConstants<double>::twoPi);
                const float dl = (float) sr * (0.007f + 0.003f * m1);
                const float dr = (float) sr * (0.009f + 0.003f * m2);
                const float tl = read (dl), tr = read (dr);
                cl = h * (1.0f - 0.5f * depth) + tl * depth * 0.8f;
                cr = h * (1.0f - 0.5f * depth) + tr * depth * 0.8f;
            }
            writePos = (writePos + 1) & chorusMask;
            lfo += lfoInc; if (lfo >= 1.0) lfo -= 1.0;

            const float mid = 0.5f * (cl + cr), side = 0.5f * (cl - cr) * widthAmt;
            wetL[(size_t) i] = low[(size_t) i] + mid + side;
            wetR[(size_t) i] = low[(size_t) i] + mid - side;
        }

        // reverb (send-style, upper band dominated)
        if (p.reverb > 0.001f)
        {
            juce::Reverb::Parameters rp = reverb.getParameters();
            rp.wetLevel = p.reverb * 0.45f; rp.dryLevel = 0.0f;
            reverb.setParameters (rp);
            for (int i = 0; i < numSamples; ++i)
            {
                high[(size_t) i] = wetL[(size_t) i] - low[(size_t) i] * 0.7f;   // reuse as reverb send L
                revR[(size_t) i] = wetR[(size_t) i] - low[(size_t) i] * 0.7f;
            }
            reverb.processStereo (high.data(), revR.data(), numSamples);
            for (int i = 0; i < numSamples; ++i)
            {
                wetL[(size_t) i] += high[(size_t) i];
                wetR[(size_t) i] += revR[(size_t) i];
            }
        }

        // glue compressor
        float* chs[] = { wetL.data(), wetR.data() };
        if (p.glue > 0.001f)
        {
            comp.setThreshold (-p.glue * 22.0f);
            juce::dsp::AudioBlock<float> blk (chs, 2, (size_t) numSamples);
            comp.process (juce::dsp::ProcessContextReplacing<float> (blk));
        }
        const float makeup = juce::Decibels::decibelsToGain (p.glue * 7.0f);

        // output gain + safety soft clip
        gainSmoothed.setTargetValue (juce::Decibels::decibelsToGain (p.outputDb) * makeup);
        for (int i = 0; i < numSamples; ++i)
        {
            const float g = gainSmoothed.getNextValue();
            const float l = softClip (wetL[(size_t) i] * g), r = softClip (wetR[(size_t) i] * g);
            if (R != nullptr) { L[i] = l; R[i] = r; }
            else L[i] = 0.5f * (l + r);
        }
        for (int c = 2; c < nch; ++c) out.clear (c, 0, numSamples);
    }

private:
    static inline float softClip (float x) noexcept
    {
        const float a = std::abs (x);
        if (a < 0.85f) return x;
        const float s = x < 0 ? -1.0f : 1.0f;
        return s * (0.85f + 0.15f * std::tanh ((a - 0.85f) / 0.15f));
    }

    inline float read (float delaySamples) const noexcept
    {
        float rp = (float) writePos - delaySamples;
        while (rp < 0) rp += (float) (chorusMask + 1);
        const int i0 = (int) rp;
        const float f = rp - (float) i0;
        const float a = chorusBuf[(size_t) (i0 & chorusMask)], b = chorusBuf[(size_t) ((i0 + 1) & chorusMask)];
        return a + (b - a) * f;
    }

    double sr = 44100.0, lfo = 0.0;
    juce::dsp::LinkwitzRileyFilter<float> lp, hp;
    juce::dsp::Compressor<float> comp;
    juce::Reverb reverb;
    std::vector<float> chorusBuf, low, high, wetL, wetR, revR;
    int chorusMask = 0, writePos = 0;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> gainSmoothed { 1.0f };
};
} // namespace ab8
