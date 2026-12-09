// Genre definitions used by the bassline generator.
#pragma once
#include <vector>
#include <utility>

namespace ab8
{
/**
    Rhythm templates are one bar of 16th steps:
      'X' accented hit, 'x' hit, 'g' ghost note, '-' hold previous note, '.' rest
    Templates are ordered from simple to busy; the Complexity control walks through them.
*/
struct GenreSpec
{
    const char* name;
    const char* group;
    std::vector<const char*> templates;
    int   baseNote;        // MIDI note of "C" in the bass register this genre sits in
    float wRoot, wFifth, wOctave, wThird, wSeventh, wScale;   // pitch-role weights
    float approach;        // chance the last note before a chord change approaches the next root
    float anticipation;    // chance the last hit of a bar anticipates the next chord (tied over the bar line)
    float slide;           // base glide/legato probability
    float gate;            // length of un-held hits, in steps
    float swing;           // suggested swing (0..1)
    int   bpm;             // typical tempo (used for internal preview)
    const char* preset;    // suggested factory sound
    int   progression;     // suggested chord progression index

    /** Optional idiomatic vocabulary (used by the Bachata styles). One role string per template, same 16-step grid.
        Each role is a *slot* resolved at random every time, so lines vary while staying in the style:
          R root            r root (sometimes octave)      F fifth (below when the string allows, sometimes above)
          f fifth above     O octave                       T third
          4 beat-4 choice (root / fifth / octave / third / approach)
          P pickup (approach to the next chord, octave or passing note)
          W scale step down U scale step up                A approach to the next root     S same note   * free */
    std::vector<const char*> roles {};
    /** Phrase-ending fills: { rhythm, roles }, ordered from simple to busy. */
    std::vector<std::pair<const char*, const char*>> fills {};
};

const std::vector<GenreSpec>& genres();
int genreIndexByName (const char* name);
} // namespace ab8
