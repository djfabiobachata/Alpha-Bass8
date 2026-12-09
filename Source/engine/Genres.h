// Genre definitions used by the bassline generator.
#pragma once
#include <vector>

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

    /** Optional scripted pitch roles, one string per template (same 16-step grid). When present the genre
        plays its idiomatic line note-for-note at low/medium complexity:
          R root, F fifth (below when the string allows), f fifth above, O octave, T third,
          W scale step down, U scale step up, A approach to the next chord's root, S same note, * free choice */
    std::vector<const char*> roles {};
    const char* fill = nullptr;        // phrase-ending fill bar (rhythm)
    const char* fillRoles = nullptr;   // ... and its roles
};

const std::vector<GenreSpec>& genres();
int genreIndexByName (const char* name);
} // namespace ab8
