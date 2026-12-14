#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <atomic>
#include "Params.h"
#include "Presets.h"
#include "engine/Pattern.h"
#include "engine/Theory.h"
#include "engine/Generator.h"
#include "engine/BassSynth.h"
#include "engine/FXChain.h"

class AlphaBass8Processor : public juce::AudioProcessor, private juce::Timer
{
public:
    AlphaBass8Processor();
    ~AlphaBass8Processor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    // Model (message thread only)
    juce::AudioProcessorValueTreeState apvts;

    const ab8::Pattern& getPattern() const noexcept { return pattern; }
    const std::array<ab8::Chord, 8>& getChords() const noexcept { return chords; }
    int getModelVersion() const noexcept { return modelVersion.load(); }

    void generate (bool newSeed);
    void mutate();
    void commitPattern (const ab8::Pattern& p, bool addToHistory = true);
    bool canUndo() const noexcept { return historyPos > 0; }
    bool canRedo() const noexcept { return historyPos + 1 < (int) history.size(); }
    void undo();
    void redo();
    void transposePattern (int semitones);
    void setChord (int slot, ab8::Chord c);
    int  selectedSlot = 0;
    juce::String getStatusText() const { return statusText; }

    // presets / sound
    juce::String getPresetName() const { return presetName; }
    void loadFactoryPreset (int index);
    void stepPreset (int delta);
    void randomSound();
    bool saveUserPreset (const juce::File& f);
    bool loadUserPreset (const juce::File& f);
    static juce::File userPresetFolder();
    juce::Array<juce::File> getUserPresets() const;
    bool soundLock = false;
    float uiScale = 0.85f;

    // sampler
    bool loadSample (const juce::File& f);
    juce::String getSampleName() const { return currentSample != nullptr ? currentSample->name : juce::String ("(no sample)"); }

    // MIDI export
    juce::File exportMidiToTempFile();
    bool writeMidiFile (const juce::File& f);

    ab8::GeneratorSettings currentSettings() const;

    //==============================================================================
    // Transport / UI feedback (written by the audio thread, read by the UI)
    std::atomic<bool>  previewOn { false };
    std::atomic<bool>  isPlayingNow { false };
    std::atomic<bool>  hostIsPlaying { false };
    std::atomic<float> playStep { -1.0f };     // 16th-step position inside the pattern
    std::atomic<float> outputPeak { 0.0f };
    std::atomic<double> currentBpm { 128.0 };
    std::atomic<int>   listenActivity { 0 };   // increments when MIDI input is captured

    static constexpr int scopeSize = 1024;
    std::array<float, scopeSize> scopeBuffer {};
    std::atomic<int> scopeWrite { 0 };

    bool isStandalone() const noexcept { return wrapperType == wrapperType_Standalone; }

   #if ALPHA_TEST_BUILD
    void debugPoisonDspState (float v) noexcept { synth.debugPoison (v); }
   #endif

private:
    void timerCallback() override;
    void publishPattern();
    void pushHistory();
    void syncAppliedSettings();
    void fillChordsFromProgression (int progIndex);
    void applyGenreDefaults (int genreIndex);
    void releaseUnusedSamples();
    void detectKeyFromChords();

    // model
    ab8::Pattern pattern;
    std::array<ab8::Chord, 8> chords {};
    uint32_t seed = 2024;
    std::vector<ab8::Pattern> history;
    int historyPos = -1;
    std::atomic<int> modelVersion { 0 };
    juce::String presetName { "Bachata Electric" }, statusText;
    juce::String samplePath;
    juce::ReferenceCountedArray<ab8::SampleData> allSamples;
    ab8::SampleData::Ptr currentSample;

    struct Applied { int genre = -1, key = -1, scale = -1, bars = -1, prog = -1; float cx = -1, dens = -1, oct = -1, sl = -1; } applied;
    std::array<int, 8> lastDetected {};
    int lastLiveCounter = 0;
    bool suppressGenreSound = false;

    // pattern hand-off to the audio thread
    juce::SpinLock patternLock;
    ab8::Pattern sharedPattern;
    std::atomic<int> sharedVersion { 0 };
    ab8::SampleData::Ptr sharedSample;
    std::atomic<int> sharedSampleVersion { 0 };

    // audio thread state
    ab8::Pattern audioPattern;
    int audioVersion = -1, audioSampleVersion = -1;
    ab8::SampleData::Ptr audioSample;
    ab8::BassSynth synth;
    ab8::FXChain fx;
    std::vector<float> monoBuffer;
    juce::MidiBuffer midiOut;
    double sr = 44100.0;
    double internalPpq = 0.0, expectedPpq = -1.0;
    bool wasPlaying = false;
    std::array<bool, 128> outNoteOn {};
    std::array<int, 128> synthNoteOn {};
    int transposeSemis = 0;

    struct Event { int sample; int type; int pitch; int velocity; bool slide; bool toSynth; };
    std::array<Event, 1024> events;
    int numEvents = 0;
    void addEvent (const Event& e) noexcept { if (numEvents < (int) events.size()) events[(size_t) numEvents++] = e; }
    void schedulePattern (double ppq0, double ppqPerSample, int numSamples, int octaveShift, float swing);
    void stopAllPatternNotes (int samplePos);

    // chord listening
    std::array<bool, 128> heldKeys {};
    int heldCount = 0;
    uint16_t groupMask = 0;
    int groupLowest = 128, groupMaxHeld = 0;
    std::array<float, 12> barHist {};
    int barLowest = 128;
    long long currentBar = -1;
    std::array<std::atomic<int>, 8> detectedSlots;
    std::atomic<int> liveChord { 0 }, liveCounter { 0 };

    // cached parameter pointers
    std::atomic<float>* p[64] = {};
    enum PI { kAutoPlay, kInputMode, kSound, kBpm, kSwing, kOctShift, kEngine, kWaveA, kWaveB, kSemiB, kDetune, kMixAB, kSub, kNoise,
              kPluckBright, kPluckDecay, kSampleRoot, kSampleStart, kFilterType, kCutoff, kReso, kEnvAmt, kFDecay, kKeytrack,
              kAttack, kDecay, kSustain, kRelease, kVelSens, kPitchAmt, kPitchTime, kGlide, kGlideMode, kDrive,
              kChorus, kReverb, kGlue, kWidth, kVolume, kKey, kNumCached };

    juce::AudioFormatManager formatManager;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AlphaBass8Processor)
};
