#include "PluginProcessor.h"
#include "engine/AlphaSafety.h"
#include "gui/PluginEditor.h"

using namespace ab8;

//==============================================================================
AlphaBass8Processor::AlphaBass8Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ALPHABASS8", pid::createLayout())
{
    for (auto& d : detectedSlots) d.store (0);
    formatManager.registerBasicFormats();

    const std::pair<int, const char*> ids[] = {
        { kAutoPlay, pid::autoPlay }, { kInputMode, pid::inputMode }, { kSound, pid::sound }, { kBpm, pid::bpm },
        { kSwing, pid::swing }, { kOctShift, pid::octaveShift }, { kEngine, pid::engine }, { kWaveA, pid::waveA },
        { kWaveB, pid::waveB }, { kSemiB, pid::semiB }, { kDetune, pid::detune }, { kMixAB, pid::mixAB }, { kSub, pid::sub },
        { kNoise, pid::noise }, { kPluckBright, pid::pluckBright }, { kPluckDecay, pid::pluckDecay },
        { kSampleRoot, pid::sampleRoot }, { kSampleStart, pid::sampleStart }, { kFilterType, pid::filterType },
        { kCutoff, pid::cutoff }, { kReso, pid::reso }, { kEnvAmt, pid::envAmt }, { kFDecay, pid::fDecay },
        { kKeytrack, pid::keytrack }, { kAttack, pid::attack }, { kDecay, pid::decay }, { kSustain, pid::sustain },
        { kRelease, pid::release }, { kVelSens, pid::velSens }, { kPitchAmt, pid::pitchAmt }, { kPitchTime, pid::pitchTime },
        { kGlide, pid::glide }, { kGlideMode, pid::glideMode }, { kDrive, pid::drive }, { kChorus, pid::chorus },
        { kReverb, pid::reverb }, { kGlue, pid::glue }, { kWidth, pid::width }, { kVolume, pid::volume }, { kKey, pid::key } };
    for (auto& [idx, id] : ids)
    {
        p[idx] = apvts.getRawParameterValue (id);
        jassert (p[idx] != nullptr);
    }

    // Initial content: factory sound + a bachata pattern
    fillChordsFromProgression ((int) apvts.getRawParameterValue (pid::progression)->load());
    loadFactoryPreset (presetIndexByName ("Bachata Electric"));
    syncAppliedSettings();
    generate (false);

    startTimerHz (15);
}

AlphaBass8Processor::~AlphaBass8Processor() { stopTimer(); }

bool AlphaBass8Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void AlphaBass8Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    const int maxBlock = juce::jmax (samplesPerBlock, 64);
    synth.prepare (sampleRate);
    fx.prepare (sampleRate, maxBlock);
    monoBuffer.assign ((size_t) maxBlock, 0.0f);
    midiOut.ensureSize (4096);
    outNoteOn.fill (false);
    synthNoteOn.fill (0);
    wasPlaying = false;
    expectedPpq = -1.0;
}

//==============================================================================
ab8::GeneratorSettings AlphaBass8Processor::currentSettings() const
{
    GeneratorSettings s;
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    s.genre = (int) v (pid::genre);
    s.key = (int) v (pid::key);
    s.scale = (int) v (pid::scale);
    s.bars = std::array<int, 4> { 1, 2, 4, 8 } [(size_t) juce::jlimit (0, 3, (int) v (pid::bars))];
    s.complexity = v (pid::complexity) / 100.0f;
    s.density = v (pid::density) / 100.0f;
    s.octaves = v (pid::octaves) / 100.0f;
    s.slide = v (pid::slideAmt) / 100.0f;
    s.seed = seed;
    return s;
}

void AlphaBass8Processor::syncAppliedSettings()
{
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    applied.genre = (int) v (pid::genre);
    applied.key = (int) v (pid::key);
    applied.scale = (int) v (pid::scale);
    applied.bars = (int) v (pid::bars);
    applied.prog = (int) v (pid::progression);
    applied.cx = v (pid::complexity);
    applied.dens = v (pid::density);
    applied.oct = v (pid::octaves);
    applied.sl = v (pid::slideAmt);
}

void AlphaBass8Processor::generate (bool newSeed)
{
    if (newSeed) seed = (uint32_t) juce::Random::getSystemRandom().nextInt (0x7fffffff);
    Pattern np;
    Generator::generate (np, currentSettings(), chords);
    commitPattern (np, true);
    statusText = juce::String ("Generated: ") + genres()[(size_t) currentSettings().genre].name;
}

void AlphaBass8Processor::mutate()
{
    Pattern np = pattern;
    Generator::mutate (np, currentSettings(), chords, (uint32_t) juce::Random::getSystemRandom().nextInt (0x7fffffff), 0.3f);
    commitPattern (np, true);
    statusText = "Variation applied";
}

void AlphaBass8Processor::commitPattern (const ab8::Pattern& np, bool addToHistory)
{
    pattern = np;
    pattern.sort();
    if (addToHistory) pushHistory();
    publishPattern();
}

void AlphaBass8Processor::pushHistory()
{
    if (historyPos >= 0 && historyPos < (int) history.size() && history[(size_t) historyPos] == pattern) return;
    history.resize ((size_t) (historyPos + 1));
    history.push_back (pattern);
    if (history.size() > 64) history.erase (history.begin());
    historyPos = (int) history.size() - 1;
}

void AlphaBass8Processor::undo()
{
    if (! canUndo()) return;
    pattern = history[(size_t) --historyPos];
    publishPattern();
}

void AlphaBass8Processor::redo()
{
    if (! canRedo()) return;
    pattern = history[(size_t) ++historyPos];
    publishPattern();
}

void AlphaBass8Processor::publishPattern()
{
    {
        const juce::SpinLock::ScopedLockType sl (patternLock);
        sharedPattern = pattern;
        sharedVersion.fetch_add (1);
    }
    modelVersion.fetch_add (1);
}

void AlphaBass8Processor::transposePattern (int semis)
{
    Pattern np = pattern;
    np.transpose (semis);
    for (auto& c : chords) c.root = ((c.root + semis) % 12 + 12) % 12;
    commitPattern (np, true);
}

void AlphaBass8Processor::setChord (int slot, ab8::Chord c)
{
    if (slot < 0 || slot >= 8) return;
    chords[(size_t) slot] = c;
    if (auto* prm = apvts.getParameter (pid::progression))
        prm->setValueNotifyingHost (0.0f);   // Custom
    applied.prog = 0;
    generate (false);
}

void AlphaBass8Processor::fillChordsFromProgression (int progIndex)
{
    const auto& progs = progressions();
    if (progIndex <= 0 || progIndex >= (int) progs.size()) return;
    const auto& pr = progs[(size_t) progIndex];
    const int key = (int) apvts.getRawParameterValue (pid::key)->load();
    for (int i = 0; i < 8; ++i)
    {
        const auto& pc = pr.chords[(size_t) (i % pr.numChords)];
        chords[(size_t) i] = { (key + pc.interval) % 12, pc.quality };
    }
}

void AlphaBass8Processor::applyGenreDefaults (int genreIndex)
{
    const auto& g = genres()[(size_t) juce::jlimit (0, (int) genres().size() - 1, genreIndex)];
    if (! soundLock)
    {
        const int idx = presetIndexByName (g.preset);
        if (idx >= 0) loadFactoryPreset (idx);
    }
    if (auto* sw = apvts.getParameter (pid::swing))
        sw->setValueNotifyingHost (sw->convertTo0to1 (g.swing * 100.0f));
    // The tempo is never changed here: it belongs to the user (or the host).
}

void AlphaBass8Processor::detectKeyFromChords()
{
    const int n = std::array<int, 4> { 1, 2, 4, 8 } [(size_t) juce::jlimit (0, 3, applied.bars)];
    bool minor = true;
    const int k = ab8::detectKey (chords.data(), n, minor);
    if (auto* prm = apvts.getParameter (pid::key))
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) k));
    if (auto* prm = apvts.getParameter (pid::scale))
        prm->setValueNotifyingHost (prm->convertTo0to1 (minor ? 0.0f : 1.0f));
    applied.key = k;
    applied.scale = minor ? 0 : 1;
}

//==============================================================================
void AlphaBass8Processor::timerCallback()
{
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    bool regen = false;

    // ---- chords captured from MIDI input
    bool chordsChanged = false;
    for (int i = 0; i < 8; ++i)
    {
        const int d = detectedSlots[(size_t) i].load();
        if (d != lastDetected[(size_t) i])
        {
            lastDetected[(size_t) i] = d;
            if (d > 0)
            {
                const auto c = Chord::decode (d);
                if (c != chords[(size_t) i]) { chords[(size_t) i] = c; chordsChanged = true; }
            }
        }
    }
    const int lc = liveCounter.load();
    if (lc != lastLiveCounter)
    {
        lastLiveCounter = lc;
        const int enc = liveChord.load();
        if (enc > 0)
        {
            const int nBars = std::array<int, 4> { 1, 2, 4, 8 } [(size_t) juce::jlimit (0, 3, (int) v (pid::bars))];
            chords[(size_t) juce::jlimit (0, 7, selectedSlot)] = Chord::decode (enc);
            selectedSlot = (selectedSlot + 1) % nBars;
            chordsChanged = true;
        }
    }
    if (chordsChanged)
    {
        if (auto* prm = apvts.getParameter (pid::progression)) prm->setValueNotifyingHost (0.0f);
        applied.prog = 0;
        detectKeyFromChords();
        regen = true;
        statusText = "Chords captured from MIDI input";
    }

    // ---- parameter changes
    const int genre = (int) v (pid::genre);
    const int key = (int) v (pid::key);
    const int scale = (int) v (pid::scale);
    const int bars = (int) v (pid::bars);
    const int prog = (int) v (pid::progression);

    if (key != applied.key)
    {
        int d = ((key - applied.key) % 12 + 12) % 12;
        if (d > 6) d -= 12;                       // smart transpose: nearest direction
        applied.key = key;
        transposePattern (d);
        statusText = juce::String ("Transposed to ") + noteNames()[key];
    }
    if (prog != applied.prog)
    {
        applied.prog = prog;
        if (prog > 0) { fillChordsFromProgression (prog); regen = true; }
    }
    if (genre != applied.genre)
    {
        applied.genre = genre;
        if (! suppressGenreSound) applyGenreDefaults (genre);
        regen = true;
    }
    if (scale != applied.scale || bars != applied.bars) { applied.scale = scale; applied.bars = bars; regen = true; }

    const float cx = v (pid::complexity), dens = v (pid::density), oct = v (pid::octaves), sl = v (pid::slideAmt);
    if (cx != applied.cx || dens != applied.dens || oct != applied.oct || sl != applied.sl)
    {
        applied.cx = cx; applied.dens = dens; applied.oct = oct; applied.sl = sl;
        Pattern np;
        Generator::generate (np, currentSettings(), chords);
        commitPattern (np, false);   // slider moves morph the current pattern (same seed)
        if (historyPos >= 0) history[(size_t) historyPos] = pattern;
    }

    if (regen) generate (false);
    suppressGenreSound = false;

    releaseUnusedSamples();
}

//==============================================================================
void AlphaBass8Processor::loadFactoryPreset (int index)
{
    const auto& all = factoryPresets();
    if (index < 0 || index >= (int) all.size()) return;
    applyPreset (apvts, all[(size_t) index]);
    presetName = all[(size_t) index].name;
    modelVersion.fetch_add (1);
}

void AlphaBass8Processor::stepPreset (int delta)
{
    const auto& all = factoryPresets();
    int idx = presetIndexByName (presetName);
    idx = ((idx < 0 ? 0 : idx + delta) % (int) all.size() + (int) all.size()) % (int) all.size();
    loadFactoryPreset (idx);
}

void AlphaBass8Processor::randomSound()
{
    juce::Random r;
    randomizeSound (apvts, r);
    presetName = "Random Sound";
    modelVersion.fetch_add (1);
}

juce::File AlphaBass8Processor::userPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Alpha Bass8").getChildFile ("Presets");
}

juce::Array<juce::File> AlphaBass8Processor::getUserPresets() const
{
    auto dir = userPresetFolder();
    auto files = dir.findChildFiles (juce::File::findFiles, false, "*.ab8preset");
    files.sort();
    return files;
}

bool AlphaBass8Processor::saveUserPreset (const juce::File& f)
{
    juce::XmlElement xml ("AB8PRESET");
    xml.setAttribute ("name", f.getFileNameWithoutExtension());
    for (auto& id : pid::soundParams())
        if (auto* prm = apvts.getParameter (id))
            xml.setAttribute (id, prm->convertFrom0to1 (prm->getValue()));
    f.getParentDirectory().createDirectory();
    if (! xml.writeTo (f)) return false;
    presetName = f.getFileNameWithoutExtension();
    modelVersion.fetch_add (1);
    return true;
}

bool AlphaBass8Processor::loadUserPreset (const juce::File& f)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr || ! xml->hasTagName ("AB8PRESET")) return false;
    for (auto& id : pid::soundParams())
        if (auto* prm = apvts.getParameter (id))
            if (xml->hasAttribute (id))
                prm->setValueNotifyingHost (prm->convertTo0to1 ((float) xml->getDoubleAttribute (id)));
    presetName = f.getFileNameWithoutExtension();
    modelVersion.fetch_add (1);
    return true;
}

//==============================================================================
bool AlphaBass8Processor::loadSample (const juce::File& f)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (f));
    if (reader == nullptr || reader->lengthInSamples <= 0) return false;
    const int len = (int) std::min ((long long) reader->lengthInSamples, (long long) (reader->sampleRate * 30.0));
    juce::AudioBuffer<float> buf ((int) juce::jmax (1u, reader->numChannels), len);
    reader->read (&buf, 0, len, 0, true, true);

    ab8::SampleData::Ptr s = new ab8::SampleData();
    s->data.resize ((size_t) len + 1);
    const float g = 1.0f / (float) buf.getNumChannels();
    float peak = 0.0f;
    for (int i = 0; i < len; ++i)
    {
        float x = 0.0f;
        for (int c = 0; c < buf.getNumChannels(); ++c) x += buf.getSample (c, i) * g;
        s->data[(size_t) i] = x;
        peak = juce::jmax (peak, std::abs (x));
    }
    if (peak > 0.0f) for (auto& x : s->data) x *= 0.9f / peak;
    s->data[(size_t) len] = 0.0f;
    s->sampleRate = reader->sampleRate;
    s->name = f.getFileNameWithoutExtension();
    s->path = f.getFullPathName();

    allSamples.add (s);
    currentSample = s;
    samplePath = s->path;
    {
        const juce::SpinLock::ScopedLockType sl (patternLock);
        sharedSample = s;
        sharedSampleVersion.fetch_add (1);
    }
    modelVersion.fetch_add (1);
    return true;
}

void AlphaBass8Processor::releaseUnusedSamples()
{
    // A sample is freed on the message thread once neither the model nor the audio thread holds it.
    for (int i = allSamples.size(); --i >= 0;)
    {
        auto* s = allSamples.getObjectPointerUnchecked (i);
        if (s != currentSample.get() && s->getReferenceCount() == 1)
            allSamples.remove (i);
    }
}

//==============================================================================
bool AlphaBass8Processor::writeMidiFile (const juce::File& f)
{
    constexpr int ppqRes = 960;
    juce::MidiMessageSequence seq;
    const double bpmNow = currentBpm.load();
    auto tempo = juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / juce::jmax (20.0, bpmNow)));
    tempo.setTimeStamp (0);
    seq.addEvent (tempo);
    auto ts = juce::MidiMessage::timeSignatureMetaEvent (4, 4);
    ts.setTimeStamp (0);
    seq.addEvent (ts);
    auto name = juce::MidiMessage::textMetaEvent (3, "Alpha Bass8");
    name.setTimeStamp (0);
    seq.addEvent (name);

    const int shift = 12 * ((int) apvts.getRawParameterValue (pid::octaveShift)->load() - 2);
    const float swing = apvts.getRawParameterValue (pid::swing)->load() / 100.0f;
    for (int i = 0; i < pattern.numNotes; ++i)
    {
        const auto& n = pattern.notes[(size_t) i];
        float st = n.start;
        const bool odd = std::abs (std::fmod (n.start, 2.0f) - 1.0f) < 0.01f;
        if (odd) st += swing * 0.33f;
        const double t0 = st * (ppqRes / 4.0), t1 = (st + n.length) * (ppqRes / 4.0);
        const int pitch = juce::jlimit (0, 127, n.pitch + shift);
        auto on = juce::MidiMessage::noteOn (1, pitch, (juce::uint8) n.velocity);
        on.setTimeStamp (t0);
        auto off = juce::MidiMessage::noteOff (1, pitch);
        off.setTimeStamp (t1);
        seq.addEvent (on);
        seq.addEvent (off);
    }
    seq.updateMatchedPairs();
    seq.sort();

    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (ppqRes);
    mf.addTrack (seq);
    f.deleteFile();
    juce::FileOutputStream out (f);
    if (! out.openedOk()) return false;
    return mf.writeTo (out, 1);
}

juce::File AlphaBass8Processor::exportMidiToTempFile()
{
    const auto s = currentSettings();
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("AlphaBass8");
    dir.createDirectory();
    juce::String g (genres()[(size_t) s.genre].name);
    g = g.replaceCharacters ("/&", "--").removeCharacters ("()");
    auto f = dir.getChildFile ("Alpha Bass8 - " + g.trim() + " - " + noteNames()[s.key] + " " + scales()[(size_t) s.scale].name + ".mid");
    writeMidiFile (f);
    return f;
}

//==============================================================================
void AlphaBass8Processor::stopAllPatternNotes (int samplePos)
{
    for (int n = 0; n < 128; ++n)
        if (outNoteOn[(size_t) n])
        {
            midiOut.addEvent (juce::MidiMessage::noteOff (1, n), samplePos);
            outNoteOn[(size_t) n] = false;
        }
    synth.allNotesOff();
    synthNoteOn.fill (0);
}

void AlphaBass8Processor::schedulePattern (double ppq0, double ppqPerSample, int numSamples, int octaveShift, float swing)
{
    const auto& pat = audioPattern;
    const double L = pat.bars * 4.0;   // pattern length in quarter notes
    if (L <= 0.0 || pat.numNotes == 0) return;

    double a = std::fmod (ppq0, L);
    if (a < 0) a += L;
    const double span = ppqPerSample * numSamples;

    auto segment = [&] (double segA, double segB, double sampleBase)
    {
        for (int i = 0; i < pat.numNotes; ++i)
        {
            const auto& n = pat.notes[(size_t) i];
            double st = n.start;
            if (swing > 0.0f && std::abs (std::fmod (n.start, 2.0f) - 1.0f) < 0.01f) st += swing * 0.33;
            const double s = st * 0.25;
            double e = s + n.length * 0.25;
            if (e >= L) e -= L;
            const int pitch = juce::jlimit (0, 127, n.pitch + octaveShift + transposeSemis);
            if (s >= segA && s < segB)
                addEvent ({ juce::jlimit (0, numSamples - 1, (int) (sampleBase + (s - segA) / ppqPerSample)), 1, pitch, n.velocity, n.slide, true });
            if (e >= segA && e < segB)
                addEvent ({ juce::jlimit (0, numSamples - 1, (int) (sampleBase + (e - segA) / ppqPerSample)), 0, pitch, 0, false, true });
        }
    };

    if (a + span <= L) segment (a, a + span, 0.0);
    else
    {
        segment (a, L, 0.0);
        const double done = (L - a) / ppqPerSample;
        segment (0.0, a + span - L, done);
    }
}

void AlphaBass8Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    if (numSamples > (int) monoBuffer.size())
    {
        // host broke its promise: process in chunks to stay allocation-free
        juce::MidiBuffer empty;
        for (int start = 0; start < numSamples; start += (int) monoBuffer.size())
        {
            const int n = juce::jmin ((int) monoBuffer.size(), numSamples - start);
            juce::AudioBuffer<float> sub (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), start, n);
            juce::MidiBuffer chunk;
            if (start == 0) chunk.swapWith (midi);
            processBlock (sub, chunk);
        }
        midi.clear();
        return;
    }

    // ---- sync model from message thread (never blocks)
    if (sharedVersion.load() != audioVersion || sharedSampleVersion.load() != audioSampleVersion)
    {
        const juce::SpinLock::ScopedTryLockType sl (patternLock);
        if (sl.isLocked())
        {
            audioPattern = sharedPattern;
            audioVersion = sharedVersion.load();
            if (audioSampleVersion != sharedSampleVersion.load())
            {
                audioSample = sharedSample;
                audioSampleVersion = sharedSampleVersion.load();
            }
        }
    }

    // ---- parameters
    SynthParams sp;
    sp.engine = (int) p[kEngine]->load();
    sp.waveA = (int) p[kWaveA]->load();
    sp.waveB = (int) p[kWaveB]->load();
    sp.semiB = p[kSemiB]->load();
    sp.detune = p[kDetune]->load() / 100.0f;
    sp.mixAB = p[kMixAB]->load() / 100.0f;
    sp.sub = p[kSub]->load() / 100.0f;
    sp.noise = p[kNoise]->load() / 100.0f;
    sp.pluckBright = p[kPluckBright]->load() / 100.0f;
    sp.pluckDecay = p[kPluckDecay]->load();
    sp.sampleRoot = (int) p[kSampleRoot]->load();
    sp.sampleStart = p[kSampleStart]->load() / 100.0f;
    sp.filterType = (int) p[kFilterType]->load();
    sp.cutoff = p[kCutoff]->load();
    sp.reso = p[kReso]->load() / 100.0f;
    sp.envAmt = p[kEnvAmt]->load() / 100.0f;
    sp.fDecay = p[kFDecay]->load();
    sp.keytrack = p[kKeytrack]->load() / 100.0f;
    sp.attack = p[kAttack]->load();
    sp.decay = p[kDecay]->load();
    sp.sustain = p[kSustain]->load() / 100.0f;
    sp.release = p[kRelease]->load();
    sp.velSens = p[kVelSens]->load() / 100.0f;
    sp.pitchAmt = p[kPitchAmt]->load();
    sp.pitchTime = p[kPitchTime]->load();
    sp.glide = p[kGlide]->load();
    sp.glideMode = (int) p[kGlideMode]->load();
    sp.drive = p[kDrive]->load() / 100.0f;
    synth.setParams (sp);
    synth.setSample (audioSample.get());

    FXParams fp;
    fp.chorus = p[kChorus]->load() / 100.0f;
    fp.reverb = p[kReverb]->load() / 100.0f;
    fp.glue = p[kGlue]->load() / 100.0f;
    fp.width = p[kWidth]->load() / 100.0f;
    fp.outputDb = p[kVolume]->load();

    const bool autoPlay = p[kAutoPlay]->load() > 0.5f;
    const int inputMode = (int) p[kInputMode]->load();   // 0 listen, 1 play, 2 transpose
    const bool soundOn = p[kSound]->load() > 0.5f;
    const int octShift = 12 * ((int) p[kOctShift]->load() - 2);
    const float swing = p[kSwing]->load() / 100.0f;
    const int key = (int) p[kKey]->load();

    // ---- transport
    double bpm = p[kBpm]->load();
    bool hostPlaying = false;
    double hostPpq = 0.0;
    int beatsPerBar = 4;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            hostPlaying = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition()) hostPpq = *q;
            else hostPlaying = false;
            if (auto t = pos->getTimeSignature()) beatsPerBar = juce::jmax (1, t->numerator * 4 / juce::jmax (1, t->denominator));
        }
    }
    bpm = juce::jlimit (20.0, 400.0, bpm);
    currentBpm.store (bpm);
    hostIsPlaying.store (hostPlaying);
    const double ppqPerSample = bpm / 60.0 / sr;

    bool playingNow = false;
    double ppq0 = 0.0;
    if (hostPlaying && autoPlay) { playingNow = true; ppq0 = hostPpq; previewOn.store (false); }
    else if (! hostPlaying && previewOn.load()) { playingNow = true; ppq0 = internalPpq; }

    numEvents = 0;
    midiOut.clear();

    // stop / jump handling
    if (wasPlaying && (! playingNow || std::abs (ppq0 - expectedPpq) > ppqPerSample * 64.0))
        stopAllPatternNotes (0);
    if (! playingNow && wasPlaying) internalPpq = 0.0;
    wasPlaying = playingNow;

    // ---- incoming MIDI
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        const int pos = juce::jlimit (0, numSamples - 1, meta.samplePosition);
        if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            stopAllPatternNotes (pos);
            heldKeys.fill (false); heldCount = 0;
            continue;
        }
        if (! (m.isNoteOn() || m.isNoteOff())) { midiOut.addEvent (m, pos); continue; }
        const int note = m.getNoteNumber();
        const bool on = m.isNoteOn();

        // key tracking (for listen + transpose)
        if (on && ! heldKeys[(size_t) note]) { heldKeys[(size_t) note] = true; ++heldCount; }
        else if (! on && heldKeys[(size_t) note]) { heldKeys[(size_t) note] = false; heldCount = juce::jmax (0, heldCount - 1); }

        // Chord Listen with the pattern switched off = the plugin is used as an instrument (e.g. the exported
        // MIDI clip is played back into it), so notes go straight to the synth.
        const bool instrumentUse = inputMode == 1 || (inputMode == 0 && ! autoPlay);
        if (instrumentUse)
        {
            addEvent ({ pos, on ? 1 : 0, note, on ? (int) m.getVelocity() : 0, false, true });
        }
        else if (inputMode == 2)
        {
            if (on)
            {
                int d = ((note - key) % 12 + 12) % 12;
                if (d > 6) d -= 12;
                transposeSemis = d;
                listenActivity.fetch_add (1);
            }
        }
        else
        {
            if (on)
            {
                groupMask |= (uint16_t) (1u << (note % 12));
                groupLowest = juce::jmin (groupLowest, note);
                groupMaxHeld = juce::jmax (groupMaxHeld, heldCount);
                if (heldCount >= 2)
                {
                    for (int n = 0; n < 128; ++n) if (heldKeys[(size_t) n]) barLowest = juce::jmin (barLowest, n);
                    listenActivity.fetch_add (1);
                }
            }
            else if (heldCount == 0 && ! playingNow && groupMask != 0 && groupMaxHeld >= 2)   // chords only, single notes are ignored
            {
                float w[12] = {};
                for (int i = 0; i < 12; ++i) w[i] = (groupMask >> i) & 1u ? 1.0f : 0.0f;
                Chord c;
                if (detectChord (w, groupLowest % 12, c)) { liveChord.store (c.encode()); liveCounter.fetch_add (1); }
                groupMask = 0; groupLowest = 128;
            }
            if (heldCount == 0) { groupMask = 0; groupLowest = 128; groupMaxHeld = 0; }
        }
    }

    // ---- chord listening while the transport runs: one chord per bar
    if (inputMode == 0 && autoPlay && playingNow)
    {
        const long long bar = (long long) std::floor (ppq0 / beatsPerBar + 1.0e-6);
        if (bar != currentBar)
        {
            float sum = 0; for (float x : barHist) sum += x;
            if (currentBar >= 0 && sum > 0.0f)
            {
                Chord c;
                if (detectChord (barHist.data(), barLowest < 128 ? barLowest % 12 : -1, c))
                {
                    const int nBars = audioPattern.bars;
                    detectedSlots[(size_t) (((currentBar % nBars) + nBars) % nBars % 8)].store (c.encode());
                }
            }
            barHist.fill (0.0f);
            barLowest = 128;
            if (heldCount >= 2) for (int n = 0; n < 128; ++n) if (heldKeys[(size_t) n]) barLowest = juce::jmin (barLowest, n);
            currentBar = bar;
        }
        if (heldCount >= 2)   // only chords count; a monophonic line (e.g. a bassline) is not harmony
            for (int n = 0; n < 128; ++n)
                if (heldKeys[(size_t) n]) barHist[(size_t) (n % 12)] += (float) numSamples;
    }
    else if (! playingNow) currentBar = -1;

    if (inputMode != 2) transposeSemis = 0;

    // ---- pattern events
    if (playingNow)
    {
        schedulePattern (ppq0, ppqPerSample, numSamples, octShift, swing);
        if (! hostPlaying) internalPpq += ppqPerSample * numSamples;
        expectedPpq = ppq0 + ppqPerSample * numSamples;
        const double L = audioPattern.bars * 4.0;
        double ps = std::fmod (ppq0, L); if (ps < 0) ps += L;
        playStep.store ((float) (ps * 4.0));
    }
    else playStep.store (-1.0f);
    isPlayingNow.store (playingNow);

    // sort events: by sample, note-offs before note-ons
    std::sort (events.begin(), events.begin() + numEvents, [] (const Event& x, const Event& y)
    {
        return x.sample != y.sample ? x.sample < y.sample : x.type < y.type;
    });

    // ---- render
    std::fill (monoBuffer.begin(), monoBuffer.begin() + numSamples, 0.0f);
    int cursor = 0;
    for (int e = 0; e <= numEvents; ++e)
    {
        const int until = e < numEvents ? events[(size_t) e].sample : numSamples;
        if (until > cursor) { synth.render (monoBuffer.data() + cursor, until - cursor); cursor = until; }
        if (e == numEvents) break;
        const auto& ev = events[(size_t) e];
        if (ev.type == 1)
        {
            midiOut.addEvent (juce::MidiMessage::noteOn (1, ev.pitch, (juce::uint8) juce::jlimit (1, 127, ev.velocity)), ev.sample);
            outNoteOn[(size_t) ev.pitch] = true;
            synth.noteOn (ev.pitch, ev.velocity, ev.slide);
        }
        else
        {
            if (outNoteOn[(size_t) ev.pitch])
            {
                midiOut.addEvent (juce::MidiMessage::noteOff (1, ev.pitch), ev.sample);
                outNoteOn[(size_t) ev.pitch] = false;
            }
            synth.noteOff (ev.pitch);
        }
    }

    // self-healing: a NaN / Inf in the synth (filters, string, DC blocker) would stay there for
    // every following note and the plug-in went silent until it was re-inserted. Check the synth
    // before the FX (the soft clipper would turn an Inf into a constant full-scale signal).
    {
        const float* mono = monoBuffer.data();
        if (! alpha_safety::isClean (&mono, 1, numSamples))
        {
            std::fill (monoBuffer.begin(), monoBuffer.begin() + numSamples, 0.0f);
            synth.reset();
            fx.reset();
        }
    }

    if (! soundOn) std::fill (monoBuffer.begin(), monoBuffer.begin() + numSamples, 0.0f);

    buffer.clear();
    fx.process (monoBuffer.data(), buffer, numSamples, fp);

    if (! alpha_safety::isClean (buffer.getArrayOfReadPointers(), buffer.getNumChannels(), numSamples))
    {
        buffer.clear();
        synth.reset();
        fx.reset();
    }

    // ---- meters / scope
    float peak = 0.0f;
    const float* L = buffer.getReadPointer (0);
    int w = scopeWrite.load (std::memory_order_relaxed);
    for (int i = 0; i < numSamples; ++i)
    {
        peak = juce::jmax (peak, std::abs (L[i]));
        if ((i & 1) == 0) { scopeBuffer[(size_t) w] = L[i]; w = (w + 1) & (scopeSize - 1); }
    }
    scopeWrite.store (w, std::memory_order_release);
    outputPeak.store (juce::jmax (peak, outputPeak.load() * 0.85f));

    midi.swapWith (midiOut);
}

//==============================================================================
void AlphaBass8Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.removeChild (state.getChildWithName ("PATTERN"), nullptr);
    state.removeChild (state.getChildWithName ("MODEL"), nullptr);
    state.appendChild (pattern.toValueTree(), nullptr);

    juce::ValueTree model ("MODEL");
    model.setProperty ("seed", (int) seed, nullptr);
    model.setProperty ("preset", presetName, nullptr);
    model.setProperty ("sample", samplePath, nullptr);
    model.setProperty ("soundLock", soundLock, nullptr);
    model.setProperty ("slot", selectedSlot, nullptr);
    model.setProperty ("uiScale", uiScale, nullptr);
    juce::String ch;
    for (auto& c : chords) ch << c.encode() << " ";
    model.setProperty ("chords", ch.trim(), nullptr);
    state.appendChild (model, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void AlphaBass8Processor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr) return;
    auto state = juce::ValueTree::fromXml (*xml);
    if (! state.hasType (apvts.state.getType())) return;

    const auto pat = state.getChildWithName ("PATTERN");
    const auto model = state.getChildWithName ("MODEL");
    apvts.replaceState (state);

    if (model.isValid())
    {
        seed = (uint32_t) (int) model.getProperty ("seed", 2024);
        presetName = model.getProperty ("preset", presetName).toString();
        soundLock = (bool) model.getProperty ("soundLock", false);
        selectedSlot = juce::jlimit (0, 7, (int) model.getProperty ("slot", 0));
        uiScale = juce::jlimit (0.6f, 1.6f, (float) model.getProperty ("uiScale", uiScale));
        auto toks = juce::StringArray::fromTokens (model.getProperty ("chords").toString(), " ", "");
        for (int i = 0; i < juce::jmin (8, toks.size()); ++i)
            if (toks[i].getIntValue() > 0) chords[(size_t) i] = Chord::decode (toks[i].getIntValue());
        const juce::String sp = model.getProperty ("sample").toString();
        if (sp.isNotEmpty() && juce::File (sp).existsAsFile()) loadSample (juce::File (sp));
    }

    syncAppliedSettings();
    if (pat.isValid())
    {
        Pattern np;
        np.fromValueTree (pat);
        history.clear(); historyPos = -1;
        commitPattern (np, true);
    }
    else generate (false);
    modelVersion.fetch_add (1);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AlphaBass8Processor();
}
