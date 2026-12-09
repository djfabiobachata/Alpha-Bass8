// A bass pattern: a fixed-capacity list of notes (no heap allocation, safe to copy on the audio thread).
#pragma once
#include <array>
#include <algorithm>
#include <juce_data_structures/juce_data_structures.h>

namespace ab8
{
struct BassNote
{
    float start  = 0.0f;   // in 16th steps from pattern start
    float length = 1.0f;   // in 16th steps
    int   pitch  = 36;
    int   velocity = 100;
    bool  slide  = false;  // glide into this note from the previous one (legato)
};

struct Pattern
{
    static constexpr int maxNotes = 256;
    static constexpr int stepsPerBar = 16;

    std::array<BassNote, maxNotes> notes {};
    int numNotes = 0;
    int bars = 4;

    float lengthSteps() const noexcept { return (float) (bars * stepsPerBar); }

    bool add (const BassNote& n) noexcept
    {
        if (numNotes >= maxNotes) return false;
        notes[(size_t) numNotes++] = n;
        return true;
    }

    void remove (int index) noexcept
    {
        if (index < 0 || index >= numNotes) return;
        for (int i = index; i < numNotes - 1; ++i) notes[(size_t) i] = notes[(size_t) i + 1];
        --numNotes;
    }

    void clear() noexcept { numNotes = 0; }

    void sort() noexcept
    {
        std::stable_sort (notes.begin(), notes.begin() + numNotes,
                          [] (const BassNote& a, const BassNote& b) { return a.start < b.start; });
    }

    void transpose (int semis, int lo = 12, int hi = 84) noexcept
    {
        for (int i = 0; i < numNotes; ++i)
            notes[(size_t) i].pitch = juce::jlimit (lo, hi, notes[(size_t) i].pitch + semis);
    }

    int lowestPitch() const noexcept
    {
        int lo = 127;
        for (int i = 0; i < numNotes; ++i) lo = std::min (lo, notes[(size_t) i].pitch);
        return lo;
    }

    int highestPitch() const noexcept
    {
        int hi = 0;
        for (int i = 0; i < numNotes; ++i) hi = std::max (hi, notes[(size_t) i].pitch);
        return hi;
    }

    bool operator== (const Pattern& o) const noexcept
    {
        if (bars != o.bars || numNotes != o.numNotes) return false;
        for (int i = 0; i < numNotes; ++i)
        {
            const auto& a = notes[(size_t) i]; const auto& b = o.notes[(size_t) i];
            if (a.start != b.start || a.length != b.length || a.pitch != b.pitch || a.velocity != b.velocity || a.slide != b.slide)
                return false;
        }
        return true;
    }

    juce::ValueTree toValueTree() const
    {
        juce::ValueTree t ("PATTERN");
        t.setProperty ("bars", bars, nullptr);
        for (int i = 0; i < numNotes; ++i)
        {
            const auto& n = notes[(size_t) i];
            juce::ValueTree c ("N");
            c.setProperty ("s", n.start, nullptr);
            c.setProperty ("l", n.length, nullptr);
            c.setProperty ("p", n.pitch, nullptr);
            c.setProperty ("v", n.velocity, nullptr);
            c.setProperty ("g", n.slide ? 1 : 0, nullptr);
            t.appendChild (c, nullptr);
        }
        return t;
    }

    void fromValueTree (const juce::ValueTree& t)
    {
        clear();
        bars = juce::jlimit (1, 8, (int) t.getProperty ("bars", 4));
        for (const auto& c : t)
        {
            BassNote n;
            n.start    = juce::jlimit (0.0f, lengthSteps() - 0.25f, (float) c.getProperty ("s", 0.0f));
            n.length   = juce::jlimit (0.125f, lengthSteps(), (float) c.getProperty ("l", 1.0f));
            n.pitch    = juce::jlimit (0, 127, (int) c.getProperty ("p", 36));
            n.velocity = juce::jlimit (1, 127, (int) c.getProperty ("v", 100));
            n.slide    = (int) c.getProperty ("g", 0) != 0;
            add (n);
        }
        sort();
    }
};
} // namespace ab8
