#include "Generator.h"
#include <vector>
#include <cstring>
#include <algorithm>

namespace ab8
{
namespace
{
    struct Hit
    {
        int step;
        int hold;     // number of steps the template holds this note for (>= 1)
        char kind;    // 'X', 'x', 'g'
        bool explicitHold;
        char role = '*';
    };

    std::vector<Hit> parseTemplate (const char* t, const char* roles = nullptr)
    {
        const int rlen = roles != nullptr ? (int) std::strlen (roles) : 0;
        std::vector<Hit> hits;
        const int len = juce::jmin (16, (int) std::strlen (t));
        for (int s = 0; s < len; ++s)
        {
            const char c = t[s];
            if (c == 'X' || c == 'x' || c == 'g')
            {
                int hold = 1;
                while (s + hold < len && t[s + hold] == '-') ++hold;
                hits.push_back ({ s, hold, c, hold > 1, s < rlen && roles[s] != '.' ? roles[s] : '*' });
            }
        }
        return hits;
    }

    enum Role { RootR, FifthR, OctaveR, ThirdR, SeventhR, ScaleR, ApproachR, SameR };

    float rnd (juce::Random& r) { return r.nextFloat(); }

    int fitRange (int p, int lo, int hi)
    {
        while (p < lo) p += 12;
        while (p > hi) p -= 12;
        return p;
    }

    int scaleNeighbour (int from, int dir, int key, int scale)
    {
        for (int i = 1; i <= 3; ++i)
        {
            const int p = from + dir * i;
            if (inScale (p, key, scale)) return p;
        }
        return from + dir * 2;
    }
}

int Generator::rootPitch (int pc, int base)
{
    return base + ((pc - (base % 12)) % 12 + 12) % 12;
}

void Generator::generate (Pattern& out, const GeneratorSettings& s, const std::array<Chord, 8>& chords)
{
    const auto& all = genres();
    const auto& g = all[(size_t) juce::jlimit (0, (int) all.size() - 1, s.genre)];
    juce::Random rng ((juce::int64) s.seed * 7919 + s.genre * 131 + 17);

    out.clear();
    out.bars = juce::jlimit (1, 8, s.bars);

    const int numT = (int) g.templates.size();
    const float cx = juce::jlimit (0.0f, 1.0f, s.complexity);
    const bool scriptedGenre = ! g.roles.empty();
    // Scripted (idiomatic) genres stay on the basic groove up to medium complexity.
    int tA = juce::roundToInt (cx * (float) (numT - 1));
    if (scriptedGenre)   // main groove: one of the core grooves, busier ones become possible with complexity
        tA = rng.nextInt (juce::jlimit (1, numT, 2 + juce::roundToInt (cx * cx * (float) (numT - 2))));
    const float r0 = rnd (rng);
    if (r0 < 0.2f && ! scriptedGenre) tA = juce::jmax (0, tA - 1);
    else if (r0 > 0.8f && (! scriptedGenre || cx > 0.6f)) tA = juce::jmin (numT - 1, tA + 1);
    const int tB = juce::jmin (numT - 1, tA + 1 + (rnd (rng) < cx * 0.5f ? 1 : 0));
    const int tC = rnd (rng) < 0.5f ? juce::jmax (0, tA - 1) : tA;

    const int lo = g.baseNote - 5, hi = g.baseNote + 24;
    const float octaveAmt = juce::jlimit (0.0f, 1.0f, s.octaves);
    const float slideAmt  = juce::jlimit (0.0f, 1.0f, s.slide);
    const float density   = juce::jlimit (0.0f, 1.0f, s.density);

    const bool scripted = ! g.roles.empty() && g.roles.size() == g.templates.size();
    int prevPitch = rootPitch (chords[0].root, g.baseNote);
    bool skipDownbeat = false;
    float carryLength = 0.0f;       // anticipated note: extra length that crosses the bar line

    for (int bar = 0; bar < out.bars; ++bar)
    {
        // Phrase structure: A A A B (fill on the 4th bar), occasional variation on even bars.
        int t = tA;
        const char* fillRhythm = nullptr;
        const char* fillRoles = nullptr;
        if (scripted)
        {
            // Idiomatic lines: a main groove that comes back, other grooves from the same vocabulary, and a fill
            // (chosen from many) at the end of each phrase. Complexity widens the vocabulary.
            const int pool = juce::jlimit (2, numT, 2 + juce::roundToInt (cx * 1.2f * (float) (numT - 2)));
            const bool phraseEnd = (out.bars >= 4 && (bar % 4) == 3) || (out.bars == 2 && bar == 1)
                                   || (out.bars == 1 && rnd (rng) < 0.3f);
            const bool midFill = out.bars >= 4 && (bar % 4) == 1 && rnd (rng) < cx * 0.3f;
            if (! g.fills.empty() && ((phraseEnd && rnd (rng) < 0.6f + cx * 0.35f) || midFill))
            {
                const int nf = (int) g.fills.size();
                const int fpool = juce::jlimit (2, nf, 3 + juce::roundToInt (cx * (float) (nf - 3)));
                const auto& f = g.fills[(size_t) rng.nextInt (fpool)];
                fillRhythm = f.first; fillRoles = f.second;
            }
            else if (bar == 0 || rnd (rng) < 0.5f) t = tA;                   // main groove
            else t = rng.nextInt (pool);                                      // another groove of the style
        }
        else
        {
            if (out.bars >= 2 && (bar % 4) == 3 && rnd (rng) < 0.45f + cx * 0.5f) t = tB;
            else if ((bar % 2) == 1 && rnd (rng) < cx * 0.35f) t = tC;
            if (out.bars == 1 && rnd (rng) < cx * 0.3f) t = tB;
        }

        std::vector<Hit> hits = fillRhythm != nullptr ? parseTemplate (fillRhythm, fillRoles)
                                                      : parseTemplate (g.templates[(size_t) t], scripted ? g.roles[(size_t) t] : nullptr);

        // ---------------------------------------------------------------- density
        bool occupied[16] = {};
        for (auto& h : hits)
            for (int k = 0; k < h.hold && h.step + k < 16; ++k) occupied[h.step + k] = true;

        if (density > 0.5f)
        {
            const float extra = (density - 0.5f) * 2.0f;
            for (int st = 1; st < 16; ++st)
            {
                if (occupied[st]) continue;
                const float w = (st % 4 == 2) ? 0.55f : (st % 2 == 1 ? 0.25f : 0.4f);
                if (rnd (rng) < extra * w)
                {
                    hits.push_back ({ st, 1, (st % 2 == 1 && rnd (rng) < 0.5f) ? 'g' : 'x', false, '*' });
                    occupied[st] = true;
                }
            }
        }
        else if (density < 0.5f && hits.size() > 1)
        {
            const float remove = (0.5f - density) * 2.0f;
            const Hit keep = hits.front();
            hits.erase (std::remove_if (hits.begin(), hits.end(), [&] (const Hit& h)
            {
                if (h.step == 0 || h.kind == 'X') return false;
                return rnd (rng) < remove * 0.85f;
            }), hits.end());
            if (hits.empty()) hits.push_back (keep);   // never leave a bar silent
        }
        std::sort (hits.begin(), hits.end(), [] (const Hit& a, const Hit& b) { return a.step < b.step; });

        if (skipDownbeat && ! hits.empty() && hits.front().step == 0)
            hits.erase (hits.begin());
        skipDownbeat = false;

        if (hits.empty()) continue;

        const Chord chord = chords[(size_t) (bar % 8)];
        const Chord next  = chords[(size_t) ((bar + 1) % out.bars % 8)];
        const bool chordChanges = next != chord;
        const int rootP = rootPitch (chord.root, g.baseNote);
        const auto iv = qualityIntervals (chord.quality);

        auto pitchFor = [&] (Role role) -> int
        {
            switch (role)
            {
                case RootR:    return rootP;
                case OctaveR:  return (prevPitch >= rootP + 7 && rnd (rng) < 0.6f) ? rootP : (rootP + 12 <= hi ? rootP + 12 : rootP - 12);
                case FifthR:
                {
                    const int up = rootP + iv[1], down = rootP + iv[1] - 12;
                    if (down < lo) return up;
                    return std::abs (up - prevPitch) <= std::abs (down - prevPitch) ? (rnd (rng) < 0.75f ? up : down)
                                                                                    : (rnd (rng) < 0.75f ? down : up);
                }
                case ThirdR:   return rootP + iv[0];
                case SeventhR:
                {
                    int sev = iv[2] >= 0 ? iv[2] : (inScale (rootP + 10, s.key, s.scale) ? 10 : 11);
                    const int p = rootP + sev;
                    return (p - 12 >= lo && rnd (rng) < 0.55f) ? p - 12 : p;
                }
                case ScaleR:
                {
                    const int target = rootPitch (next.root, g.baseNote);
                    const int dir = target > prevPitch ? 1 : (target < prevPitch ? -1 : (rnd (rng) < 0.5f ? 1 : -1));
                    return scaleNeighbour (prevPitch, rnd (rng) < 0.75f ? dir : -dir, s.key, s.scale);
                }
                case ApproachR:
                {
                    const int target = rootPitch (next.root, g.baseNote);
                    if (rnd (rng) < 0.25f + cx * 0.5f)
                        return target + (rnd (rng) < 0.65f ? -1 : 1);          // chromatic
                    if (rnd (rng) < 0.5f)
                        return scaleNeighbour (target, rnd (rng) < 0.6f ? -1 : 1, s.key, s.scale);
                    return target - 5;                                         // fifth below the next root
                }
                case SameR:    return prevPitch;
            }
            return rootP;
        };

        const float wRoot = g.wRoot * (1.35f - cx * 0.6f);
        const float wFifth = g.wFifth;
        const float wOct = g.wOctave * (0.25f + octaveAmt * 1.75f);
        const float wThird = g.wThird * (0.3f + cx);
        const float wSev = g.wSeventh * (0.15f + cx * 1.2f);
        const float wScale = g.wScale * (0.2f + cx);
        const float wSum = wRoot + wFifth + wOct + wThird + wSev + wScale;

        for (size_t i = 0; i < hits.size(); ++i)
        {
            const auto& h = hits[i];
            const bool isFirst = i == 0;
            const bool isLast = i + 1 == hits.size();
            const int nextStep = isLast ? 16 : hits[i + 1].step;

            Role role;
            int scriptedPitch = -1;
            const bool followScript = h.role != '*' && (h.step == 0 || rnd (rng) >= juce::jmax (0.0f, cx - 0.6f) * 0.9f);
            if (followScript)
            {
                const int target = rootPitch (next.root, g.baseNote);
                switch (h.role)
                {
                    case 'R': scriptedPitch = rootP; break;
                    case 'r': scriptedPitch = (rnd (rng) < 0.1f + octaveAmt * 0.3f && rootP + 12 <= hi) ? rootP + 12 : rootP; break;
                    case 'F':
                    {
                        const int down = rootP + iv[1] - 12, up = rootP + iv[1];            // E1 is the lowest string
                        scriptedPitch = (down >= 28 && rnd (rng) < 0.7f) ? down : up;
                        break;
                    }
                    case '4':
                    {
                        float w[5] = { 0.35f, 0.3f, 0.12f + octaveAmt * 0.3f, 0.05f + cx * 0.15f, chordChanges ? 0.1f + cx * 0.2f : 0.0f };
                        float sum = 0; for (float x : w) sum += x;
                        float r = rnd (rng) * sum; int k = 0;
                        while (k < 4 && (r -= w[k]) >= 0) ++k;
                        const int down = rootP + iv[1] - 12;
                        if (k == 0)      scriptedPitch = rootP;
                        else if (k == 1) scriptedPitch = (down >= 28 && rnd (rng) < 0.5f) ? down : rootP + iv[1];
                        else if (k == 2) scriptedPitch = rootP + 12 <= hi ? rootP + 12 : rootP;
                        else if (k == 3) scriptedPitch = rootP + iv[0];
                        else             scriptedPitch = fitRange (target, lo, hi) + (prevPitch > target ? 1 : -1);
                        break;
                    }
                    case 'P':
                    {
                        const float r = rnd (rng);
                        if (chordChanges && r < 0.55f)
                        {
                            const int t0 = fitRange (target, lo, hi);
                            const int dir = rnd (rng) < 0.6f ? -1 : 1;
                            scriptedPitch = rnd (rng) < 0.6f ? t0 + dir : scaleNeighbour (t0, dir, s.key, s.scale);
                        }
                        else if (r < 0.75f) scriptedPitch = rootP + 12 <= hi ? rootP + 12 : rootP + iv[1];
                        else                scriptedPitch = scaleNeighbour (prevPitch, rnd (rng) < 0.5f ? 1 : -1, s.key, s.scale);
                        break;
                    }
                    case 'f': scriptedPitch = rootP + iv[1]; break;
                    case 'O': scriptedPitch = rootP + 12 <= hi ? rootP + 12 : rootP; break;
                    case 'T': scriptedPitch = rootP + iv[0]; break;
                    case 'W': scriptedPitch = scaleNeighbour (prevPitch, -1, s.key, s.scale); break;
                    case 'U': scriptedPitch = scaleNeighbour (prevPitch, 1, s.key, s.scale); break;
                    case 'S': scriptedPitch = prevPitch; break;
                    case 'A':
                    {
                        // approach the next root from the nearest side of the previous note
                        const int t0 = fitRange (target, lo, hi);
                        const int from = prevPitch > t0 ? 1 : -1;
                        const float r = rnd (rng);
                        if (r < 0.5f)       scriptedPitch = t0 + from;                                   // chromatic
                        else if (r < 0.8f)  scriptedPitch = scaleNeighbour (t0, from, s.key, s.scale);  // diatonic
                        else if (r < 0.9f)  scriptedPitch = t0 - from;                                   // from the other side
                        else                scriptedPitch = t0 + 7 - 12 >= 28 ? t0 - 5 : t0 + 7;        // fifth of the next chord
                        break;
                    }
                    default: break;
                }
            }
            if (scriptedPitch >= 0)
                role = SameR;
            else if (isFirst && h.step <= 2)
                role = rnd (rng) < 0.9f ? RootR : (g.wOctave > 0.6f ? OctaveR : FifthR);
            else if (h.kind == 'g')
                role = rnd (rng) < 0.55f ? SameR : OctaveR;
            else if (! scripted && isLast && chordChanges && out.bars > 1 && rnd (rng) < g.approach * (0.45f + cx * 0.8f))
                role = ApproachR;
            else
            {
                float r = rnd (rng) * wSum;
                if ((r -= wRoot) < 0)       role = RootR;
                else if ((r -= wFifth) < 0) role = FifthR;
                else if ((r -= wOct) < 0)   role = OctaveR;
                else if ((r -= wThird) < 0) role = ThirdR;
                else if ((r -= wSev) < 0)   role = SeventhR;
                else                        role = ScaleR;
            }

            BassNote n;
            n.start = (float) (bar * 16 + h.step);
            n.pitch = fitRange (scriptedPitch >= 0 ? scriptedPitch : pitchFor (role), lo, hi);

            // Length: held template notes keep their length (clipped by the next hit); others use the gate.
            const int room = nextStep - h.step;
            if (h.explicitHold) n.length = (float) juce::jmin (h.hold, room) - (room > h.hold ? 0.0f : 0.04f);
            else                n.length = juce::jmin ((float) room, 1.0f) * g.gate;
            if (h.kind == 'g') n.length = juce::jmin (n.length, 0.5f);
            n.length = juce::jmax (0.2f, n.length);

            // Anticipation: the last hit of the bar plays the next chord and ties over the bar line.
            const bool canAnticipate = isLast && h.kind != 'g' && h.step >= 10 && chordChanges && out.bars > 1;
            if (canAnticipate && rnd (rng) < g.anticipation * (0.55f + cx * 0.6f))
            {
                n.pitch = fitRange (rootPitch (next.root, g.baseNote) + (rnd (rng) < g.wOctave * 0.3f ? 12 : 0), lo, hi);
                const float toBar = 16.0f - (float) h.step;
                n.length = toBar;
                if (bar + 1 < out.bars)
                {
                    skipDownbeat = true;
                    carryLength = 2.0f + (float) juce::roundToInt (rnd (rng) * 2.0f);
                    n.length += carryLength;
                }
                else n.length -= 0.04f;
            }

            // Velocity
            const int base = h.kind == 'X' ? 112 : (h.kind == 'x' ? 96 : 64);
            n.velocity = juce::jlimit (30, 127, base + (h.step % 4 == 0 ? 4 : 0) + rng.nextInt ({ -7, 8 }));

            prevPitch = n.pitch;
            out.add (n);
        }
        juce::ignoreUnused (carryLength);
    }

    // Fix overlaps created by anticipations (clip a held note at the next start).
    out.sort();
    for (int i = 0; i + 1 < out.numNotes; ++i)
    {
        auto& a = out.notes[(size_t) i];
        const auto& b = out.notes[(size_t) i + 1];
        if (a.start + a.length > b.start) a.length = juce::jmax (0.2f, b.start - a.start - 0.02f);
    }
    {
        auto& last = out.notes[(size_t) juce::jmax (0, out.numNotes - 1)];
        if (out.numNotes > 0 && last.start + last.length > out.lengthSteps())
            last.length = out.lengthSteps() - last.start - 0.02f;
    }

    // Slides / legato: glide between adjacent notes of different pitch.
    const float slideProb = juce::jlimit (0.0f, 0.95f, g.slide * slideAmt * 2.0f + juce::jmax (0.0f, slideAmt - 0.5f) * 0.3f);
    for (int i = 1; i < out.numNotes; ++i)
    {
        auto& prev = out.notes[(size_t) i - 1];
        auto& cur = out.notes[(size_t) i];
        const float gap = cur.start - (prev.start + prev.length);
        if (cur.pitch != prev.pitch && gap < 1.05f && rnd (rng) < slideProb)
        {
            cur.slide = true;
            prev.length = cur.start - prev.start + 0.08f;   // overlap = legato in any synth
        }
    }
}

void Generator::mutate (Pattern& p, const GeneratorSettings& s, const std::array<Chord, 8>& chords, uint32_t seed, float amount)
{
    const auto& g = genres()[(size_t) juce::jlimit (0, (int) genres().size() - 1, s.genre)];
    juce::Random rng ((juce::int64) seed * 104729 + 3);
    const int lo = g.baseNote - 5, hi = g.baseNote + 24;

    for (int i = 0; i < p.numNotes; ++i)
    {
        auto& n = p.notes[(size_t) i];
        const int bar = (int) (n.start / 16.0f);
        const float inBar = n.start - (float) bar * 16.0f;
        if (inBar < 0.01f) continue;   // keep downbeats
        if (rng.nextFloat() >= amount) continue;

        const Chord c = chords[(size_t) (bar % 8)];
        const int rootP = rootPitch (c.root, g.baseNote);
        const auto iv = qualityIntervals (c.quality);
        const int choices[] = { rootP, rootP + iv[1], rootP + 12, rootP + iv[0], rootP + iv[1] - 12,
                                scaleNeighbour (n.pitch, rng.nextBool() ? 1 : -1, s.key, s.scale) };
        n.pitch = fitRange (choices[rng.nextInt (6)], lo, hi);
        if (rng.nextFloat() < 0.3f) n.velocity = juce::jlimit (40, 127, n.velocity + rng.nextInt ({ -15, 16 }));
    }

    // Occasionally add a pickup ghost note before a downbeat.
    for (int bar = 0; bar < p.bars; ++bar)
    {
        if (rng.nextFloat() >= amount * 0.8f) continue;
        const float st = (float) (bar * 16 + 15);
        bool free = true;
        for (int i = 0; i < p.numNotes; ++i)
        {
            const auto& n = p.notes[(size_t) i];
            if (st < n.start + n.length && st + 0.5f > n.start) { free = false; break; }
        }
        if (! free) continue;
        const Chord nc = chords[(size_t) ((bar + 1) % p.bars % 8)];
        BassNote n;
        n.start = st; n.length = 0.5f; n.velocity = 70;
        n.pitch = fitRange (rootPitch (nc.root, g.baseNote) - 1, lo, hi);
        p.add (n);
    }
    p.sort();
}
} // namespace ab8
