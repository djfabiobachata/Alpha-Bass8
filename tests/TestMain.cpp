// Offline test harness: generator rules, DSP sanity + CPU cost, MIDI output, chord listening,
// state handling, GUI paint timing and screenshots.
#include "PluginProcessor.h"
#include "gui/PluginEditor.h"
#include <chrono>
#include <limits>
#include <iostream>
#include <set>

using namespace juce;
using namespace ab8;
using Clock = std::chrono::high_resolution_clock;

static int failures = 0;
#define CHECK(cond, msg) do { if (! (cond)) { ++failures; std::cout << "  FAIL: " << msg << "\n"; } else std::cout << "  ok: " << msg << "\n"; } while (0)

struct FakeHead : public AudioPlayHead
{
    double ppq = 0.0, bpm = 120.0;
    bool playing = true;
    Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setBpm (bpm);
        p.setIsPlaying (playing);
        p.setPpqPosition (ppq);
        p.setTimeSignature (TimeSignature { 4, 4 });
        return p;
    }
};

static void setParam (AlphaBass8Processor& p, const char* id, float v)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

static double msSince (Clock::time_point t0) { return std::chrono::duration<double, std::milli> (Clock::now() - t0).count(); }

static void printPattern (const Pattern& p, int bars = 2)
{
    for (int b = 0; b < juce::jmin (bars, p.bars); ++b)
    {
        std::string line (16, '.');
        for (int i = 0; i < p.numNotes; ++i)
        {
            const auto& n = p.notes[(size_t) i];
            const int st = (int) n.start - b * 16;
            if (st < 0 || st >= 16) continue;
            line[(size_t) st] = n.slide ? '/' : 'o';
            for (int k = 1; k < (int) std::round (n.length) && st + k < 16; ++k) if (line[(size_t) (st + k)] == '.') line[(size_t) (st + k)] = '-';
        }
        std::cout << "      |" << line << "|";
    }
    std::cout << "\n      ";
    for (int i = 0; i < juce::jmin (12, p.numNotes); ++i) std::cout << midiNoteName (p.notes[(size_t) i].pitch) << " ";
    std::cout << "\n";
}

// ---- recovery from NaN / Inf ---------------------------------------------------------------
// Played as an instrument: a note every 250 ms for 4 s; at 2 s the synth filters get a NaN / Inf
// (what a numerical accident would leave). Returns the peak of the last second, -1 if a
// non-finite value came out. Before the fix the plug-in went silent until re-inserted.
static float recoveryRun (float poison, bool doPoison, int block)
{
    const double sr = 48000.0;
    AlphaBass8Processor p;
    p.setPlayConfigDetails (0, 2, sr, 512);
    p.prepareToPlay (sr, 512);
    setParam (p, pid::inputMode, 1);
    AudioBuffer<float> buf (2, block);
    const int total = (int) (sr * 4.0), quarter = (int) (sr * 0.25), poisonAt = (int) (sr * 2.0);
    float peak = 0.0f;
    bool finite = true, poisoned = false;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = jmin (block, total - pos);
        buf.setSize (2, n, false, false, true);
        MidiBuffer m;
        for (int i = 0; i < n; ++i)
            if ((pos + i) % quarter == 0)
            {
                const int k = (pos + i) / quarter;
                if (k > 0) m.addEvent (MidiMessage::noteOff (1, 36 + ((k - 1) % 2) * 7), i);
                m.addEvent (MidiMessage::noteOn (1, 36 + (k % 2) * 7, (uint8) 100), i);
            }
        if (doPoison && ! poisoned && pos + n > poisonAt) { p.debugPoisonDspState (poison); poisoned = true; }
        p.processBlock (buf, m);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < n; ++i)
            {
                const float v = buf.getSample (ch, i);
                if (! std::isfinite (v)) finite = false;
                else if (pos + i >= (int) (sr * 3.0)) peak = jmax (peak, std::abs (v));
            }
    }
    return finite ? peak : -1.0f;
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    const String outDir = argc > 1 ? argv[1] : ".";

    //==========================================================================
    std::cout << "== Generator ==\n";
    {
        bool templatesOk = true;
        for (auto& g : genres())
            for (auto* t : g.templates)
                if (std::strlen (t) != 16) { templatesOk = false; std::cout << "  bad template in " << g.name << ": " << t << "\n"; }
        CHECK (templatesOk, "all rhythm templates are one bar of 16 steps");
        CHECK (genres().size() >= 29, "29+ genres (" + std::to_string (genres().size()) + ")");

        int bachata = 0;
        for (auto& g : genres()) if (String (g.name).startsWith ("Bachata")) ++bachata;
        CHECK (bachata == 4, "4 bachata styles");

        std::array<Chord, 8> chords;
        for (int i = 0; i < 8; ++i)
        {
            const int iv[] = { 0, 5, 7, 0 };
            const int q[] = { Min, Min, Maj, Min };
            chords[(size_t) i] = { (9 + iv[i % 4]) % 12, q[i % 4] };
        }

        bool allOk = true, deterministic = true, presetsOk = true;
        auto t0 = Clock::now();
        int generated = 0;
        for (int gi = 0; gi < (int) genres().size(); ++gi)
        {
            if (presetIndexByName (genres()[(size_t) gi].preset) < 0) { presetsOk = false; std::cout << "  missing preset " << genres()[(size_t) gi].preset << "\n"; }
            for (int bars : { 1, 2, 4, 8 })
                for (float cx : { 0.0f, 0.5f, 1.0f })
                    for (float dens : { 0.0f, 0.5f, 1.0f })
                        for (uint32_t seed : { 1u, 77u, 9999u })
                        {
                            GeneratorSettings s;
                            s.genre = gi; s.bars = bars; s.complexity = cx; s.density = dens; s.seed = seed; s.key = 9;
                            Pattern p;
                            Generator::generate (p, s, chords);
                            ++generated;
                            if (p.numNotes == 0) { allOk = false; std::cout << "  empty: " << genres()[(size_t) gi].name << "\n"; }
                            for (int i = 0; i < p.numNotes; ++i)
                            {
                                const auto& n = p.notes[(size_t) i];
                                if (n.start < 0 || n.start + n.length > p.lengthSteps() + 0.01f || n.length <= 0.0f
                                    || n.pitch < 12 || n.pitch > 72 || n.velocity < 1 || n.velocity > 127)
                                {
                                    allOk = false;
                                    std::cout << "  bad note in " << genres()[(size_t) gi].name << " start " << n.start << " len " << n.length << " pitch " << n.pitch << "\n";
                                    break;
                                }
                                if (i > 0)
                                {
                                    const auto& pr = p.notes[(size_t) i - 1];
                                    const float overlap = pr.start + pr.length - n.start;
                                    if (overlap > 0.1f) { allOk = false; std::cout << "  overlap in " << genres()[(size_t) gi].name << "\n"; break; }
                                }
                            }
                            Pattern q;
                            Generator::generate (q, s, chords);
                            if (! (p == q)) deterministic = false;
                        }
        }
        const double ms = msSince (t0);
        CHECK (allOk, "every genre / length / setting produces valid notes");
        CHECK (deterministic, "same seed + settings = same bassline");
        CHECK (presetsOk, "every genre points to an existing factory sound");
        std::cout << "  " << generated << " patterns in " << ms << " ms (" << ms / generated * 1000.0 << " us each)\n";
        CHECK (ms / generated < 2.0, "generation is instant (< 2 ms)");

        // Bachata Tradicional: syncopated 1, 2&, 3, 4 groove ("1 e 3 4, 5 e 7 8") with root on the downbeat
        {
            bool grooveOk = true, rootOk = true, rolesOk = true;
            for (auto& gg : genres())
                if (! gg.roles.empty())
                {
                    if (gg.roles.size() != gg.templates.size()) rolesOk = false;
                    for (auto* r : gg.roles) if (std::strlen (r) != 16) rolesOk = false;
                    for (auto& f : gg.fills) if (std::strlen (f.first) != 16 || std::strlen (f.second) != 16) rolesOk = false;
                }
            CHECK (rolesOk, "scripted role strings match their templates");
            const int gi = genreIndexByName ("Bachata Tradicional");
            std::set<std::string> lines, fills, grooves;
            for (uint32_t seed = 1; seed < 60; ++seed)
            {
                GeneratorSettings s; s.genre = gi; s.bars = 4; s.seed = seed; s.key = 9;
                Pattern p; Generator::generate (p, s, chords);
                std::string whole;
                for (int bar = 0; bar < 4; ++bar)
                {
                    std::set<int> on;
                    std::string sig;
                    for (int i = 0; i < p.numNotes; ++i)
                    {
                        const auto& n = p.notes[(size_t) i];
                        if ((int) n.start / 16 != bar) continue;
                        on.insert ((int) n.start % 16);
                        sig += std::to_string ((int) n.start % 16) + ":" + std::to_string (n.pitch - 24) + " ";
                        if ((int) n.start % 16 == 0 && n.pitch % 12 != chords[(size_t) bar].root) rootOk = false;
                    }
                    whole += sig + "| ";
                    if (bar == 3) fills.insert (sig);
                    else
                    {
                        std::string rh; for (int st : on) rh += std::to_string (st) + " ";
                        grooves.insert (rh);
                        // every groove bar keeps the bachata syncopation: downbeat, the "and" of 2, beat 3
                        for (int must : { 0, 6, 8 }) if (! on.count (must)) grooveOk = false;
                    }
                }
                lines.insert (whole);
            }
            std::cout << "  bachata variety (59 seeds): " << lines.size() << " different lines, " << grooves.size()
                      << " groove rhythms, " << fills.size() << " different phrase endings\n";
            CHECK (lines.size() >= 55, "Bachata generations are all different");
            CHECK (grooves.size() >= 4, "Bachata uses several groove variations");
            CHECK (fills.size() >= 25, "Bachata phrase endings vary");
            CHECK (grooveOk, "Bachata Tradicional keeps 1, 2&, 3 syncopation in every groove bar");
            CHECK (rootOk, "Bachata Tradicional starts every bar on the chord root");
        }
        CHECK (BpmBox::format (128.0) == "128" && BpmBox::format (127.5) == "127.5" && BpmBox::format (96.25) == "96.25", "BPM display format");

        for (int gi = 0; gi < 4; ++gi)
        {
            GeneratorSettings s; s.genre = gi; s.bars = 4; s.seed = 5;
            Pattern p; Generator::generate (p, s, chords);
            std::cout << "  " << genres()[(size_t) gi].name << ":\n";
            printPattern (p);
        }

        // chord detection
        float w[12] = {}; w[0] = w[4] = w[7] = 1.0f; Chord c;
        CHECK (detectChord (w, 0, c) && c.root == 0 && c.quality == Maj, "detects C major");
        float w2[12] = {}; w2[9] = w2[0] = w2[4] = 1.0f;
        CHECK (detectChord (w2, 9, c) && c.root == 9 && c.quality == Min, "detects A minor");
        float w3[12] = {}; w3[7] = w3[11] = w3[2] = w3[5] = 1.0f;
        CHECK (detectChord (w3, 7, c) && c.root == 7 && c.quality == Dom7, "detects G7");
        Chord prog[] = { { 9, Min }, { 2, Min }, { 4, Maj }, { 9, Min } };
        bool minor = false;
        CHECK (detectKey (prog, 4, minor) == 9 && minor, "key of Am-Dm-E-Am is A minor");
    }

    //==========================================================================
    std::cout << "== DSP + MIDI output ==\n";
    {
        AlphaBass8Processor p;
        FakeHead head;
        p.setPlayHead (&head);
        for (int presetIdx = 0; presetIdx < (int) factoryPresets().size(); presetIdx += 1)
        {
            p.loadFactoryPreset (presetIdx);
            p.setPlayConfigDetails (0, 2, 48000, 256);
            p.prepareToPlay (48000, 256);
            AudioBuffer<float> buf (2, 256);
            MidiBuffer midi;
            head.ppq = 0; head.playing = true; head.bpm = 128;
            bool finite = true; float peak = 0;
            for (int b = 0; b < 400; ++b)
            {
                midi.clear();
                p.processBlock (buf, midi);
                head.ppq += 256.0 / 48000.0 * head.bpm / 60.0;
                for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) { const float s = buf.getSample (c, i); finite &= std::isfinite (s); peak = jmax (peak, std::abs (s)); }
            }
            if (! finite || peak < 0.01f || peak > 1.0f)
            {
                ++failures;
                std::cout << "  FAIL: preset " << factoryPresets()[(size_t) presetIdx].name << " peak " << peak << " finite " << finite << "\n";
            }
        }
        std::cout << "  ok: all " << factoryPresets().size() << " factory sounds play, finite, peak within (0.01, 1.0]\n";

        // CPU at several rates, MIDI out count
        for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            p.loadFactoryPreset (presetIndexByName ("Neuro Reese"));
            setParam (p, pid::chorus, 50); setParam (p, pid::reverb, 40); setParam (p, pid::glue, 60);
            const int block = 128;
            p.setPlayConfigDetails (0, 2, fs, block);
            p.prepareToPlay (fs, block);
            AudioBuffer<float> buf (2, block);
            MidiBuffer midi;
            head.ppq = 0; head.bpm = 128;
            int ons = 0, offs = 0;
            const double seconds = 10.0;
            auto t0 = Clock::now();
            for (int pos = 0; pos < (int) (fs * seconds); pos += block)
            {
                midi.clear();
                p.processBlock (buf, midi);
                for (const auto m : midi) { if (m.getMessage().isNoteOn()) ++ons; else if (m.getMessage().isNoteOff()) ++offs; }
                head.ppq += block / fs * head.bpm / 60.0;
            }
            const double rt = msSince (t0) / 1000.0 / seconds;
            std::cout << "  " << fs << " Hz: " << rt * 100.0 << " % of one core, MIDI out: " << ons << " on / " << offs << " off\n";
            if (fs == 48000.0)
            {
                CHECK (ons > 20, "pattern notes are sent to MIDI out");
                CHECK (std::abs (ons - offs) <= 1, "every MIDI note-on gets a note-off");
            }
            CHECK (rt < 0.05, "CPU below 5% of a core at " + String (fs) + " Hz");
        }

        // stop: no hanging notes
        {
            MidiBuffer midi; AudioBuffer<float> buf (2, 128);
            head.playing = true; p.processBlock (buf, midi);
            head.playing = false; midi.clear(); p.processBlock (buf, midi);
            float tail = 0;
            for (int b = 0; b < 2000; ++b) { midi.clear(); p.processBlock (buf, midi); }
            tail = buf.getMagnitude (0, 128);
            CHECK (tail < 1.0e-3f, "sound stops when the transport stops");
        }
    }

    //==========================================================================
    std::cout << "== Chord listening / state ==\n";
    {
        AlphaBass8Processor p;
        FakeHead head; head.playing = false;
        p.setPlayHead (&head);
        p.setPlayConfigDetails (0, 2, 48000, 256);
        p.prepareToPlay (48000, 256);
        setParam (p, pid::inputMode, 0);
        p.selectedSlot = 0;
        AudioBuffer<float> buf (2, 256);
        auto playChord = [&] (std::initializer_list<int> notes)
        {
            MidiBuffer m;
            for (int n : notes) m.addEvent (MidiMessage::noteOn (1, n, (uint8) 100), 0);
            p.processBlock (buf, m);
            MidiBuffer m2;
            for (int n : notes) m2.addEvent (MidiMessage::noteOff (1, n), 10);
            p.processBlock (buf, m2);
            MessageManager::getInstance()->runDispatchLoopUntil (150);
        };
        playChord ({ 50, 53, 57 });   // D minor
        playChord ({ 55, 59, 62 });   // G major
        CHECK (p.getChords()[0] == (Chord { 2, Min }), "slot 1 = Dm from played chord (got " + p.getChords()[0].name().toStdString() + ")");
        CHECK (p.getChords()[1] == (Chord { 7, Maj }), "slot 2 = G from played chord (got " + p.getChords()[1].name().toStdString() + ")");

        // genre change regenerates and is undoable
        const Pattern before = p.getPattern();
        setParam (p, pid::genre, (float) genreIndexByName ("Bachata Derecho / Mambo"));
        MessageManager::getInstance()->runDispatchLoopUntil (150);
        CHECK (! (p.getPattern() == before), "changing genre regenerates the line");
        CHECK (std::abs (p.apvts.getRawParameterValue (pid::bpm)->load() - 128.0f) < 0.01f, "changing genre keeps the user's tempo");
        p.undo();
        CHECK (p.getPattern() == before, "undo restores the previous line");

        // key change = smart transpose
        const Pattern pre = p.getPattern();
        const int keyNow = (int) p.apvts.getRawParameterValue (pid::key)->load();
        setParam (p, pid::key, (float) ((keyNow + 2) % 12));
        MessageManager::getInstance()->runDispatchLoopUntil (150);
        CHECK (p.getPattern().numNotes == pre.numNotes && p.getPattern().notes[0].pitch == pre.notes[0].pitch + 2, "key change transposes the line by the shortest interval");

        // state round trip
        MemoryBlock mb;
        p.getStateInformation (mb);
        AlphaBass8Processor q;
        q.setStateInformation (mb.getData(), (int) mb.getSize());
        MessageManager::getInstance()->runDispatchLoopUntil (150);
        CHECK (q.getPattern() == p.getPattern(), "pattern survives save / load");
        CHECK (q.getChords() == p.getChords(), "chords survive save / load");
        CHECK (q.getPresetName() == p.getPresetName(), "preset name survives save / load");

        // MIDI file export
        auto f = p.exportMidiToTempFile();
        FileInputStream in (f);
        MidiFile mf;
        CHECK (f.existsAsFile() && mf.readFrom (in) && mf.getNumTracks() == 1, "MIDI file export (" + f.getFileName().toStdString() + ")");
    }

    //==========================================================================
    std::cout << "== GUI ==\n";
    {
        AlphaBass8Processor p;
        FakeHead head;
        p.setPlayHead (&head);
        p.setPlayConfigDetails (0, 2, 48000, 256);
        p.prepareToPlay (48000, 256);
        std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
        std::cout << "  editor " << ed->getWidth() << "x" << ed->getHeight() << "\n";

        // run audio so the scope / playhead have data
        AudioBuffer<float> buf (2, 256);
        for (int b = 0; b < 120; ++b) { MidiBuffer m; p.processBlock (buf, m); head.ppq += 256.0 / 48000.0 * 2.0; }

        auto* view = dynamic_cast<ab8::AlphaBass8Editor*> (ed.get());
        jassert (view != nullptr);

        auto timePaint = [&] (Component& c, Rectangle<int> area, int reps, float scale)
        {
            Image img (Image::ARGB, roundToInt (c.getWidth() * scale), roundToInt (c.getHeight() * scale), true);
            auto t0 = Clock::now();
            for (int i = 0; i < reps; ++i)
            {
                Graphics g (img);
                g.addTransform (AffineTransform::scale (scale));
                g.reduceClipRegion (area);
                c.paintEntireComponent (g, true);
            }
            return msSince (t0) / reps;
        };

        ed->setSize (1200, 820);
        MessageManager::getInstance()->runDispatchLoopUntil (100);
        const double cold = timePaint (*ed, ed->getLocalBounds(), 1, 1.0f);
        const double warm = timePaint (*ed, ed->getLocalBounds(), 10, 1.0f);
        const double strip = timePaint (*ed, { 400, 300, 7, 234 }, 50, 1.0f);
        const double scopeArea = timePaint (*ed, { 960, 114, 196, 72 }, 50, 1.0f);
        const double knob = timePaint (*ed, { 410, 112, 60, 60 }, 50, 1.0f);
        const double warm2x = timePaint (*ed, ed->getLocalBounds(), 3, 2.0f);
        std::cout << "  full paint (cold caches): " << cold << " ms\n";
        std::cout << "  full paint (warm):        " << warm << " ms\n";
        std::cout << "  full paint @2x (warm):    " << warm2x << " ms\n";
        std::cout << "  playhead strip repaint:   " << strip << " ms\n";
        std::cout << "  scope repaint:            " << scopeArea << " ms\n";
        std::cout << "  knob repaint:             " << knob << " ms\n";
        CHECK (warm < 25.0, "full repaint under 25 ms (software renderer)");
        CHECK (strip < 1.5, "playhead repaint is cheap");
        CHECK (scopeArea < 2.5, "scope repaint is cheap");
        CHECK (knob < 1.5, "knob repaint is cheap");

        // timer tick cost
        {
            auto t0 = Clock::now();
            for (int i = 0; i < 200; ++i) MessageManager::getInstance()->runDispatchLoopUntil (1);
            std::cout << "  message loop slice: " << msSince (t0) / 200.0 << " ms\n";
        }

        // screenshots
        for (float sc : { 1.0f, 2.0f })
        {
            Image img (Image::ARGB, roundToInt (1200 * sc), roundToInt (820 * sc), true);
            {
                Graphics g (img);
                g.addTransform (AffineTransform::scale (sc));
                ed->paintEntireComponent (g, true);
            }
            File out = File::getCurrentWorkingDirectory().getChildFile (outDir).getChildFile (sc == 1.0f ? "alpha-bass8.png" : "alpha-bass8@2x.png");
            out.deleteFile();
            FileOutputStream os (out);
            PNGImageFormat().writeImageToStream (img, os);
            std::cout << "  wrote " << out.getFullPathName() << "\n";
        }

        // other engines visible
        setParam (p, pid::engine, 0);
        MessageManager::getInstance()->runDispatchLoopUntil (100);
        {
            Image img (Image::ARGB, 1200, 820, true);
            { Graphics g (img); ed->paintEntireComponent (g, true); }
            File out = File::getCurrentWorkingDirectory().getChildFile (outDir).getChildFile ("alpha-bass8-analog.png");
            out.deleteFile();
            FileOutputStream os (out);
            PNGImageFormat().writeImageToStream (img, os);
        }
        ed.reset();
    }

    std::cout << "== Recovery from NaN / Inf (the plug-in must not stay silent or stuck)\n";
    for (int block : { 64, 512 })
    {
        const float clean = recoveryRun (0.0f, false, block);
        for (float poison : { std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity() })
        {
            const float bad = recoveryRun (poison, true, block);
            const double diffDb = 20.0 * std::log10 (jmax (1.0e-9f, bad) / jmax (1.0e-9f, clean));
            CHECK (bad > 0.0f && std::abs (diffDb) < 3.0,
                   "block " + std::to_string (block) + ", " + (std::isnan (poison) ? "NaN" : "Inf")
                   + " in the synth: peak after " + std::to_string (bad) + " (clean run " + std::to_string (clean) + ")");
        }
    }

    std::cout << (failures == 0 ? "\nALL TESTS PASSED\n" : "\nTESTS FAILED: " + std::to_string (failures) + "\n");
    return failures == 0 ? 0 : 1;
}
