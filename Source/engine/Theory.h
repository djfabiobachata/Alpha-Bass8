// Music theory helpers: scales, chords, chord + key detection, progressions.
#pragma once
#include <array>
#include <cstdint>
#include <juce_core/juce_core.h>

namespace ab8
{
//==============================================================================
inline const juce::StringArray& noteNames()
{
    static const juce::StringArray n { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return n;
}

inline juce::String midiNoteName (int note)
{
    return noteNames()[((note % 12) + 12) % 12] + juce::String (note / 12 - 1);
}

//==============================================================================
struct Scale
{
    const char* name;
    int size;
    std::array<int, 7> steps;
};

inline const std::array<Scale, 8>& scales()
{
    static const std::array<Scale, 8> s { {
        { "Minor",          7, { 0, 2, 3, 5, 7, 8, 10 } },
        { "Major",          7, { 0, 2, 4, 5, 7, 9, 11 } },
        { "Dorian",         7, { 0, 2, 3, 5, 7, 9, 10 } },
        { "Phrygian",       7, { 0, 1, 3, 5, 7, 8, 10 } },
        { "Mixolydian",     7, { 0, 2, 4, 5, 7, 9, 10 } },
        { "Harmonic Minor", 7, { 0, 2, 3, 5, 7, 8, 11 } },
        { "Minor Penta",    5, { 0, 3, 5, 7, 10, 0, 0 } },
        { "Major Penta",    5, { 0, 2, 4, 7, 9, 0, 0 } },
    } };
    return s;
}

inline bool inScale (int pitch, int key, int scaleIndex)
{
    const auto& sc = scales()[(size_t) juce::jlimit (0, 7, scaleIndex)];
    const int pc = ((pitch - key) % 12 + 12) % 12;
    for (int i = 0; i < sc.size; ++i)
        if (sc.steps[(size_t) i] == pc) return true;
    return false;
}

//==============================================================================
enum ChordQuality : int { Maj = 0, Min, Dim, Aug, Sus2, Sus4, Dom7, Maj7, Min7, HalfDim, NumQualities };

inline const char* qualitySuffix (int q)
{
    static const char* s[] = { "", "m", "dim", "aug", "sus2", "sus4", "7", "maj7", "m7", "m7b5" };
    return s[juce::jlimit (0, NumQualities - 1, q)];
}

inline const char* qualityName (int q)
{
    static const char* s[] = { "Major", "Minor", "Diminished", "Augmented", "Sus2", "Sus4", "Dominant 7", "Major 7", "Minor 7", "Half-dim 7" };
    return s[juce::jlimit (0, NumQualities - 1, q)];
}

/** Intervals: third, fifth, seventh (-1 = none). */
inline std::array<int, 3> qualityIntervals (int q)
{
    switch (q)
    {
        case Maj:     return { 4, 7, -1 };
        case Min:     return { 3, 7, -1 };
        case Dim:     return { 3, 6, -1 };
        case Aug:     return { 4, 8, -1 };
        case Sus2:    return { 2, 7, -1 };
        case Sus4:    return { 5, 7, -1 };
        case Dom7:    return { 4, 7, 10 };
        case Maj7:    return { 4, 7, 11 };
        case Min7:    return { 3, 7, 10 };
        case HalfDim: return { 3, 6, 10 };
        default:      return { 4, 7, -1 };
    }
}

inline bool isMinorish (int q) { return q == Min || q == Min7 || q == Dim || q == HalfDim; }

struct Chord
{
    int root = 0;    // pitch class 0..11
    int quality = Maj;

    juce::String name() const { return noteNames()[root] + qualitySuffix (quality); }
    uint16_t mask() const
    {
        auto iv = qualityIntervals (quality);
        uint16_t m = (uint16_t) (1u << root);
        for (int i : iv)
            if (i >= 0) m |= (uint16_t) (1u << ((root + i) % 12));
        return m;
    }
    int encode() const { return 1 + root * 16 + quality; }            // 0 = "no chord"
    static Chord decode (int v) { --v; return { (v / 16) % 12, juce::jlimit (0, NumQualities - 1, v % 16) }; }
    bool operator== (const Chord& o) const { return root == o.root && quality == o.quality; }
    bool operator!= (const Chord& o) const { return ! (*this == o); }
};

/** Template matching over a 12-bin pitch-class weight histogram. Returns false if nothing usable. */
inline bool detectChord (const float* weights, int lowestPc, Chord& out)
{
    float maxW = 0.0f;
    for (int i = 0; i < 12; ++i) maxW = juce::jmax (maxW, weights[i]);
    if (maxW <= 0.0f) return false;

    uint16_t present = 0;
    int count = 0;
    for (int i = 0; i < 12; ++i)
        if (weights[i] >= maxW * 0.25f) { present |= (uint16_t) (1u << i); ++count; }

    if (count == 1)
    {
        // Single note: treat it as the root of a power chord; pick major as neutral default.
        for (int i = 0; i < 12; ++i) if (present & (1u << i)) { out = { i, Maj }; return true; }
    }

    float best = -1.0e9f;
    for (int r = 0; r < 12; ++r)
        for (int q = 0; q < NumQualities; ++q)
        {
            Chord c { r, q };
            const uint16_t m = c.mask();
            float score = 0.0f;
            for (int i = 0; i < 12; ++i)
            {
                const bool inC = (m >> i) & 1u, inP = (present >> i) & 1u;
                if (inC && inP) score += 1.0f + weights[i] / maxW;
                else if (inC)   score -= (i == (r + 7) % 12) ? 0.6f : 1.3f;   // a missing fifth is common
                else if (inP)   score -= 1.0f;
            }
            if (r == lowestPc) score += 0.9f;
            if (q == Aug || q == Sus2 || q == Sus4 || q == HalfDim) score -= 0.25f;  // prefer common chords on ties
            if (! (present & (1u << r))) score -= 2.0f;
            if (score > best) { best = score; out = c; }
        }
    return true;
}

/** Krumhansl-style key estimate from chord list. Returns key pitch class; isMinor set. */
inline int detectKey (const Chord* chords, int num, bool& isMinor)
{
    static const float majP[12] = { 6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f };
    static const float minP[12] = { 6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f };
    float hist[12] = {};
    for (int c = 0; c < num; ++c)
    {
        const auto m = chords[c].mask();
        for (int i = 0; i < 12; ++i) if ((m >> i) & 1u) hist[i] += 1.0f;
        hist[chords[c].root] += c == 0 ? 1.5f : 0.5f;   // first chord is usually the tonic
    }
    float best = -1.0e9f; int key = 0; isMinor = true;
    for (int k = 0; k < 12; ++k)
        for (int mode = 0; mode < 2; ++mode)
        {
            const float* prof = mode == 0 ? majP : minP;
            float s = 0.0f;
            for (int i = 0; i < 12; ++i) s += hist[(i + k) % 12] * prof[i];
            if (s > best) { best = s; key = k; isMinor = mode == 1; }
        }
    return key;
}

//==============================================================================
struct ProgressionChord { int interval; int quality; };

struct Progression
{
    const char* name;
    int numChords;
    std::array<ProgressionChord, 8> chords;
};

/** Index 0 is "Custom" (the chord slots are used as they are). */
inline const std::array<Progression, 22>& progressions()
{
    static const std::array<Progression, 22> p { {
        { "Custom (chord lane)",           0, {} },
        { "i - VI - III - VII",            4, { { { 0, Min }, { 8, Maj }, { 3, Maj }, { 10, Maj } } } },
        { "i - iv - v - i",                4, { { { 0, Min }, { 5, Min }, { 7, Min }, { 0, Min } } } },
        { "i - VII - VI - VII",            4, { { { 0, Min }, { 10, Maj }, { 8, Maj }, { 10, Maj } } } },
        { "i - iv - VII - III",            4, { { { 0, Min }, { 5, Min }, { 10, Maj }, { 3, Maj } } } },
        { "i - VI - iv - V",               4, { { { 0, Min }, { 8, Maj }, { 5, Min }, { 7, Maj } } } },
        { "i - i - VI - V  (Dark)",        4, { { { 0, Min }, { 0, Min }, { 8, Maj }, { 7, Maj } } } },
        { "i  (one chord)",                1, { { { 0, Min } } } },
        { "I - V - vi - IV",               4, { { { 0, Maj }, { 7, Maj }, { 9, Min }, { 5, Maj } } } },
        { "I - vi - IV - V",               4, { { { 0, Maj }, { 9, Min }, { 5, Maj }, { 7, Maj } } } },
        { "vi - IV - I - V",               4, { { { 9, Min }, { 5, Maj }, { 0, Maj }, { 7, Maj } } } },
        { "I - IV - I - V",                4, { { { 0, Maj }, { 5, Maj }, { 0, Maj }, { 7, Maj } } } },
        { "I  (one chord)",                1, { { { 0, Maj } } } },
        { "ii7 - V7 - Imaj7 - Imaj7",      4, { { { 2, Min7 }, { 7, Dom7 }, { 0, Maj7 }, { 0, Maj7 } } } },
        { "Imaj7 - vi7 - ii7 - V7",        4, { { { 0, Maj7 }, { 9, Min7 }, { 2, Min7 }, { 7, Dom7 } } } },
        { "i7 - iv7  (Neo Soul)",          2, { { { 0, Min7 }, { 5, Min7 } } } },
        { "Bachata: i - iv - V - i",       4, { { { 0, Min }, { 5, Min }, { 7, Maj }, { 0, Min } } } },
        { "Bachata: I - IV - V - IV",      4, { { { 0, Maj }, { 5, Maj }, { 7, Maj }, { 5, Maj } } } },
        { "Bachata: i - VI - III - VII",   4, { { { 0, Min }, { 8, Maj }, { 3, Maj }, { 10, Maj } } } },
        { "Bachata: i - V - i - V",        4, { { { 0, Min }, { 7, Maj }, { 0, Min }, { 7, Maj } } } },
        { "Bachata: i - VII - VI - V",     4, { { { 0, Min }, { 10, Maj }, { 8, Maj }, { 7, Maj } } } },
        { "Bachata: VI - VII - i - V",     4, { { { 8, Maj }, { 10, Maj }, { 0, Min }, { 7, Maj } } } },
    } };
    return p;
}

} // namespace ab8
