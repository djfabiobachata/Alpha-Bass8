// Rule-based, genre-aware bassline generator. Deterministic for a given seed + settings.
#pragma once
#include "Pattern.h"
#include "Theory.h"
#include "Genres.h"

namespace ab8
{
struct GeneratorSettings
{
    int   genre = 0;
    int   key = 9;            // pitch class
    int   scale = 0;
    int   bars = 4;
    float complexity = 0.5f;  // 0..1
    float density = 0.5f;     // 0..1 (0.5 = template as written)
    float octaves = 0.5f;     // 0..1 octave-jump amount
    float slide = 0.5f;       // 0..1 glide amount
    uint32_t seed = 1;
};

class Generator
{
public:
    static void generate (Pattern& out, const GeneratorSettings& s, const std::array<Chord, 8>& chords);

    /** Changes roughly `amount` of the notes (pitch / rhythm details), keeping the groove. */
    static void mutate (Pattern& p, const GeneratorSettings& s, const std::array<Chord, 8>& chords, uint32_t seed, float amount = 0.25f);

    /** Root of a chord placed in the genre's register. */
    static int rootPitch (int pitchClass, int baseNote);
};
} // namespace ab8
