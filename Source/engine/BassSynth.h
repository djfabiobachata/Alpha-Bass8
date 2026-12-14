// Monophonic bass synthesizer: Analog (poly-BLEP oscillators), String (Karplus-Strong electric bass)
// and Sampler engines, a resonant TPT state-variable filter, envelopes, 808 pitch envelope, glide and drive.
// Everything here is allocation-free after prepare() and safe to run on the audio thread.
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <vector>

namespace ab8
{
//==============================================================================
struct SampleData : public juce::ReferenceCountedObject
{
    using Ptr = juce::ReferenceCountedObjectPtr<SampleData>;
    std::vector<float> data;
    double sampleRate = 44100.0;
    juce::String name, path;
};

//==============================================================================
struct SynthParams
{
    int engine = 0;            // 0 Analog, 1 String, 2 Sampler
    int waveA = 2, waveB = 3;  // 0 sine, 1 triangle, 2 saw, 3 square, 4 pulse
    float semiB = 0.0f, detune = 0.0f, mixAB = 0.0f, sub = 0.5f, noise = 0.0f;
    float pluckBright = 0.6f, pluckDecay = 1.5f, pluckPosition = 0.2f;
    int sampleRoot = 48; float sampleStart = 0.0f;
    int filterType = 0;        // 0 LP12, 1 LP24, 2 BP, 3 HP
    float cutoff = 800.0f, reso = 0.2f, envAmt = 0.3f, fDecay = 0.25f, keytrack = 0.3f;
    float attack = 0.002f, decay = 0.3f, sustain = 0.8f, release = 0.08f, velSens = 0.5f;
    float pitchAmt = 0.0f, pitchTime = 0.06f, glide = 0.08f;
    int glideMode = 0;         // 0 slide notes only, 1 always (legato), 2 off
    float drive = 0.0f;
};

//==============================================================================
class Envelope
{
public:
    void setSampleRate (double sr) { fs = (float) sr; }
    void set (float a, float d, float s, float r)
    {
        attackInc = 1.0f / juce::jmax (1.0f, a * fs);
        decayCoef = std::exp (-4.6f / juce::jmax (1.0f, d * fs));
        sustain = s;
        releaseCoef = std::exp (-4.6f / juce::jmax (1.0f, r * fs));
    }
    void noteOn() noexcept    { stage = Attack; }       // restarts from the current level: no clicks
    void noteOff() noexcept   { if (stage != Idle) stage = Release; }
    void kill() noexcept      { stage = Idle; value = 0.0f; }
    bool isActive() const noexcept { return stage != Idle; }
    float getValue() const noexcept { return value; }

    float next() noexcept
    {
        switch (stage)
        {
            case Attack:
                value += attackInc;
                if (value >= 1.0f) { value = 1.0f; stage = Decay; }
                break;
            case Decay:
                value = sustain + (value - sustain) * decayCoef;
                break;
            case Release:
                value *= releaseCoef;
                if (value < 1.0e-4f) { value = 0.0f; stage = Idle; }
                break;
            case Idle: break;
        }
        return value;
    }

private:
    enum Stage { Idle, Attack, Decay, Release } stage = Idle;
    float fs = 44100.0f, value = 0.0f, attackInc = 1.0f, decayCoef = 0.999f, sustain = 1.0f, releaseCoef = 0.999f;
};

//==============================================================================
class SVF
{
public:
    void reset() noexcept { ic1 = ic2 = 0.0f; }
   #if ALPHA_TEST_BUILD
    void debugPoison (float v) noexcept { ic1 = ic2 = v; }   // tests only
   #endif
    void setCoefs (float g_, float k_) noexcept
    {
        g = g_; k = k_;
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    // mode: 0 LP, 1 BP, 2 HP
    inline float process (float x, int mode) noexcept
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        if (mode == 0) return v2;
        if (mode == 1) return v1;
        return x - k * v1 - v2;
    }
private:
    float g = 0.1f, k = 1.4f, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0;
};

//==============================================================================
class BassSynth
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        ampEnv.setSampleRate (sr);
        const int maxDelay = juce::nextPowerOfTwo ((int) (sr / 18.0) + 8);
        delay.assign ((size_t) maxDelay, 0.0f);
        delayMask = maxDelay - 1;
        reset();
    }

    void reset()
    {
        ampEnv.kill();
        f1.reset(); f2.reset();
        std::fill (delay.begin(), delay.end(), 0.0f);
        currentNote = -1; heldNote = -1;
        phaseA = phaseB = phaseB2 = phaseSub = 0.0;
        fEnv = 0.0f; pitchEnv = 0.0f; ksLp = 0.0f; exciteLeft = 0; dcX = dcY = 0.0f;
        samplePos = -1.0;
    }

    void setSample (SampleData* s) noexcept { sample = s; }

   #if ALPHA_TEST_BUILD
    /** Tests only: the filters in the state a numerical accident would leave them. */
    void debugPoison (float v) noexcept { f1.debugPoison (v); f2.debugPoison (v); dcY = v; }
   #endif

    void setParams (const SynthParams& p) noexcept
    {
        params = p;
        ampEnv.set (p.attack, p.decay, p.sustain, p.release);
        glideCoef = p.glide <= 0.0005f ? 0.0f : std::exp (-1.0f / (float) (p.glide * 0.35 * sr));
        pitchEnvCoef = std::exp (-1.0f / (float) (juce::jmax (0.002f, p.pitchTime) * 0.4 * sr));
        fEnvCoef = std::exp (-1.0f / (float) (juce::jmax (0.005f, p.fDecay) * 0.3 * sr));
    }

    void noteOn (int note, int velocity, bool slide) noexcept
    {
        const bool wasActive = ampEnv.isActive();
        const bool active = wasActive && currentNote >= 0 && heldNote >= 0;
        const bool legato = active && params.glideMode != 2 && (slide || params.glideMode == 1);
        heldNote = note;
        currentNote = note;
        targetPitch = (float) note;

        if (legato)
            return;   // glide: keep envelopes running, pitch slews toward the target

        if (! wasActive || params.glide <= 0.0005f || params.glideMode == 2 || ! slide)
            pitch = (float) note;

        vel = (float) velocity / 127.0f;
        velGain = 1.0f - params.velSens + params.velSens * vel;
        ampEnv.noteOn();
        fEnv = 1.0f;
        pitchEnv = params.pitchAmt;

        if (! wasActive || ampEnv.getValue() < 0.02f)
            phaseA = phaseB = phaseB2 = phaseSub = 0.0;            // punchy, consistent low end

        if (params.engine == 1) exciteString();
        if (params.engine == 2) samplePos = (sample != nullptr) ? params.sampleStart * (double) sample->data.size() : -1.0;
    }

    void noteOff (int note) noexcept
    {
        if (note == heldNote)
        {
            heldNote = -1;
            ampEnv.noteOff();
        }
    }

    void allNotesOff() noexcept { heldNote = -1; ampEnv.noteOff(); }
    bool isActive() const noexcept { return ampEnv.isActive(); }
    int playingNote() const noexcept { return ampEnv.isActive() ? currentNote : -1; }

    /** Adds mono output into dest. */
    void render (float* dest, int numSamples) noexcept
    {
        if (! ampEnv.isActive()) return;
        const auto& p = params;
        const int fmode = p.filterType == 2 ? 1 : (p.filterType == 3 ? 2 : 0);
        const bool twoPole = p.filterType == 1;
        const float k = 2.0f - 1.94f * juce::jlimit (0.0f, 1.0f, p.reso);
        const float driveK = 1.0f + p.drive * p.drive * 24.0f;
        const float driveNorm = 1.0f / std::tanh (juce::jmin (3.0f, driveK * 0.5f));
        const double invSr = 1.0 / sr;

        for (int i = 0; i < numSamples; ++i)
        {
            // ---- pitch (glide + 808 pitch envelope)
            if (glideCoef > 0.0f) pitch = targetPitch + (pitch - targetPitch) * glideCoef;
            else pitch = targetPitch;
            pitchEnv *= pitchEnvCoef;
            const float notePitch = pitch + pitchEnv;

            if ((i & 7) == 0)
            {
                freq = 440.0 * std::pow (2.0, (notePitch - 69.0f) / 12.0);
                const float keyOct = p.keytrack * (notePitch - 48.0f) / 12.0f;
                float fc = p.cutoff * std::pow (2.0f, p.envAmt * 6.0f * fEnv + keyOct + (vel - 0.7f) * 0.6f * p.velSens);
                fc = juce::jlimit (20.0f, (float) (sr * 0.45), fc);
                const float g = std::tan (juce::MathConstants<float>::pi * fc / (float) sr);
                f1.setCoefs (g, k);
                f2.setCoefs (g, juce::jmax (k, 1.0f));
                if (p.engine == 1)
                {
                    const double period = sr / freq;
                    ksFb = std::pow (0.001f, (float) (period / (juce::jmax (0.05f, p.pluckDecay) * sr)));
                }
                else if (p.engine == 2 && sample != nullptr)
                    sampleRatio = (sample->sampleRate / sr) * std::pow (2.0, ((double) notePitch - p.sampleRoot) / 12.0);
            }
            fEnv *= fEnvCoef;

            float x = 0.0f;
            const double dt = freq * invSr;

            if (p.engine == 0)
            {
                const float a = osc (p.waveA, phaseA, dt);
                const double dtB = dt * std::pow (2.0, p.semiB / 12.0);
                const double det = p.detune * 0.012;   // up to ~20 cents at 1.0 (x2 voices spread)
                const float b1 = osc (p.waveB, phaseB, dtB * (1.0 + det));
                const float b2 = p.detune > 0.001f ? osc (p.waveB, phaseB2, dtB * (1.0 - det)) : b1;
                const float b = 0.5f * (b1 + b2);
                x = a * (1.0f - p.mixAB) + b * p.mixAB;
                if (p.noise > 0.0f) x += p.noise * 0.6f * (noise.nextFloat() * 2.0f - 1.0f);
            }
            else if (p.engine == 1)
            {
                x = processString() * 1.4f;
            }
            else
            {
                x = processSample();
            }

            // Sub oscillator (sine, one octave down) keeps the low end solid for every engine.
            if (p.sub > 0.0f)
            {
                phaseSub += dt * 0.5;
                if (phaseSub >= 1.0) phaseSub -= 1.0;
                x += p.sub * std::sin ((float) (phaseSub * juce::MathConstants<double>::twoPi));
            }

            float y = f1.process (x, fmode);
            if (twoPole) y = f2.process (y, 0);

            if (p.drive > 0.001f)
                y = std::tanh (y * driveK * 0.5f) * driveNorm * 0.7f + y * 0.3f * (1.0f - p.drive);

            const float env = ampEnv.next();
            dest[i] += y * env * velGain * 0.5f;
            if (! ampEnv.isActive()) break;
        }
    }

private:
    static inline float polyBlep (double t, double dt) noexcept
    {
        if (t < dt) { t /= dt; return (float) (t + t - t * t - 1.0); }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
        return 0.0f;
    }

    inline float osc (int wave, double& ph, double dt) noexcept
    {
        dt = juce::jmin (dt, 0.45);
        float v = 0.0f;
        switch (wave)
        {
            case 0: v = std::sin ((float) (ph * juce::MathConstants<double>::twoPi)); break;
            case 1: v = (float) (4.0 * std::abs (ph - 0.5) - 1.0); break;
            case 2: v = (float) (2.0 * ph - 1.0) - polyBlep (ph, dt); break;
            case 3:
            {
                v = ph < 0.5 ? 1.0f : -1.0f;
                v += polyBlep (ph, dt);
                double t2 = ph + 0.5; if (t2 >= 1.0) t2 -= 1.0;
                v -= polyBlep (t2, dt);
                v *= 0.8f;
                break;
            }
            default:
            {
                v = ph < 0.25 ? 1.0f : -1.0f;
                v += polyBlep (ph, dt);
                double t2 = ph + 0.75; if (t2 >= 1.0) t2 -= 1.0;
                v -= polyBlep (t2, dt);
                v = (v + 0.5f) * 0.75f;
                break;
            }
        }
        ph += dt;
        if (ph >= 1.0) ph -= 1.0;
        return v;
    }

    // ---------------------------------------------------------------- Karplus-Strong string
    void exciteString() noexcept
    {
        const double period = sr / juce::jmax (20.0, 440.0 * std::pow (2.0, (targetPitch + pitchEnv - 69.0) / 12.0));
        exciteLeft = juce::jlimit (8, delayMask - 4, (int) period);
        exciteLen = exciteLeft;
        exciteLp = 0.0f;
    }

    inline float processString() noexcept
    {
        const double period = juce::jlimit (4.0, (double) delayMask - 4.0, sr / freq - 0.5);
        double rp = (double) writePos - period;
        if (rp < 0) rp += (double) (delayMask + 1);
        const int i0 = (int) rp;
        const float frac = (float) (rp - i0);
        const float s0 = delay[(size_t) (i0 & delayMask)], s1 = delay[(size_t) ((i0 + 1) & delayMask)];
        const float out = s0 + (s1 - s0) * frac;

        // loop filter: one-pole lowpass + per-period decay
        const float bright = 0.15f + 0.8f * params.pluckBright;
        ksLp += bright * (out - ksLp);
        float in = ksLp * ksFb;
        if (exciteLeft > 0)
        {
            // pluck: filtered noise burst with a comb for the pick position
            const float n = noise.nextFloat() * 2.0f - 1.0f;
            exciteLp += (0.1f + 0.85f * params.pluckBright) * (n - exciteLp);
            const float shape = std::sin (juce::MathConstants<float>::pi * (float) exciteLeft / (float) exciteLen);
            in += exciteLp * shape * (0.4f + 0.6f * vel) * 0.9f;
            --exciteLeft;
        }
        delay[(size_t) writePos] = in;
        writePos = (writePos + 1) & delayMask;

        // DC blocker
        const float y = out - dcX + 0.995f * dcY;
        dcX = out; dcY = y;
        return y;
    }

    // ---------------------------------------------------------------- sampler
    inline float processSample() noexcept
    {
        if (sample == nullptr || sample->data.empty() || samplePos < 0.0)
        {
            const float v = std::sin ((float) (phaseA * juce::MathConstants<double>::twoPi));
            phaseA += freq / sr; if (phaseA >= 1.0) phaseA -= 1.0;
            return v * 0.8f;
        }
        const auto& d = sample->data;
        const int i0 = (int) samplePos;
        if (i0 + 1 >= (int) d.size()) { samplePos = -2.0; return 0.0f; }
        const float frac = (float) (samplePos - i0);
        const float v = d[(size_t) i0] + (d[(size_t) i0 + 1] - d[(size_t) i0]) * frac;
        samplePos += sampleRatio;
        return v;
    }

    double sr = 44100.0;
    SynthParams params;
    Envelope ampEnv;
    SVF f1, f2;
    juce::Random noise { 12345 };

    int currentNote = -1, heldNote = -1;
    float pitch = 36.0f, targetPitch = 36.0f, glideCoef = 0.0f;
    float pitchEnv = 0.0f, pitchEnvCoef = 0.99f;
    float fEnv = 0.0f, fEnvCoef = 0.999f;
    float vel = 0.8f, velGain = 1.0f;
    double freq = 65.0;
    double phaseA = 0, phaseB = 0, phaseB2 = 0, phaseSub = 0;

    std::vector<float> delay;
    int delayMask = 0, writePos = 0, exciteLeft = 0, exciteLen = 1;
    float ksLp = 0.0f, exciteLp = 0.0f, dcX = 0.0f, dcY = 0.0f;

    SampleData* sample = nullptr;
    double samplePos = -1.0, sampleRatio = 1.0;
    float ksFb = 0.99f;
};
} // namespace ab8
