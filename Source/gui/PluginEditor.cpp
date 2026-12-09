#include "PluginEditor.h"

namespace ab8
{
using namespace theme;
using R = juce::Rectangle<int>;

//==============================================================================
MainView::MainView (AlphaBass8Processor& p)
    : roll (p), scope (p), env (p.apvts), proc (p), apvts (p.apvts), dragTile (p)
{
    setOpaque (true);
    setSize (baseW, baseH);

    // ------------------------------------------------------------------ header
    caption ({ 400, 6, 290, 16 }, "SOUND PRESET");
    presetLcd.fontHeight = 17.0f;
    presetLcd.setBounds (400, 24, 290, 34);
    presetLcd.setTooltip ("Click to browse the factory and user sounds");
    presetLcd.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    presetLcd.onClick = [this] { showPresetMenu(); };
    addAndMakeVisible (presetLcd);

    button (juce::String::charToString (0x25C0), { 696, 24, 32, 34 }, "Previous sound").onClick = [this] { proc.stepPreset (-1); };
    button (juce::String::charToString (0x25B6), { 732, 24, 32, 34 }, "Next sound").onClick = [this] { proc.stepPreset (1); };
    button ("RANDOM", { 768, 24, 70, 34 }, "Random sound design (keeps the bassline)").onClick = [this] { proc.randomSound(); };
    lockBtn = &button ("LOCK", { 842, 24, 64, 34 }, "Sound lock: keep the current sound when you change genre");
    lockBtn->setClickingTogglesState (true);
    lockBtn->setToggleState (proc.soundLock, juce::dontSendNotification);
    lockBtn->onClick = [this] { proc.soundLock = lockBtn->getToggleState(); };
    button ("SAVE", { 910, 24, 52, 34 }, "Save the current sound as a user preset").onClick = [this] { savePresetDialog(); };

    statusLcd.fontHeight = 13.0f;
    statusLcd.setBounds (970, 14, 220, 46);
    addAndMakeVisible (statusLcd);

    // ------------------------------------------------------------------ style
    {
        const int x = 10, y = 82;
        panels.push_back ({ { x, y, 370, 180 }, "STYLE" });
        caption ({ x + 12, y + 29, 200, 14 }, "GENRE");
        auto& g = combo (pid::genre, { x + 12, y + 44, 346, 34 }, 0, "Musical style of the bassline");
        // group the genre list with section headers
        g.clear (juce::dontSendNotification);
        juce::String lastGroup;
        for (size_t i = 0; i < genres().size(); ++i)
        {
            if (lastGroup != genres()[i].group)
            {
                lastGroup = genres()[i].group;
                g.addSectionHeading (lastGroup);
            }
            g.addItem (genres()[i].name, (int) i + 1);
        }
        cAtt.removeLast();
        cAtt.add (new CA (apvts, pid::genre, g));

        caption ({ x + 12, y + 85, 60, 14 }, "KEY");
        caption ({ x + 82, y + 85, 120, 14 }, "SCALE");
        caption ({ x + 250, y + 85, 100, 14 }, "LENGTH");
        combo (pid::key, { x + 12, y + 100, 62, 26 }, 0, "Key: changing it transposes the bassline and the chords");
        combo (pid::scale, { x + 82, y + 100, 160, 26 }, 0, "Scale used for passing and approach notes");
        combo (pid::bars, { x + 250, y + 100, 108, 26 }, 0, "Pattern length");
        caption ({ x + 12, y + 131, 200, 14 }, "CHORD PROGRESSION");
        combo (pid::progression, { x + 12, y + 146, 346, 26 }, 0,
               "Chord progression. Play chords into the plugin (MIDI Input: Chord Listen) or click the chord lane to set your own.");
    }

    // ------------------------------------------------------------------ generator
    {
        const int x = 388, y = 82;
        panels.push_back ({ { x, y, 440, 180 }, "BASSLINE GENERATOR" });
        const char* ids[] = { pid::complexity, pid::density, pid::octaves, pid::slideAmt, pid::swing };
        const char* names[] = { "COMPLEXITY", "DENSITY", "OCTAVES", "SLIDES", "SWING" };
        const char* tips[] = { "Simple and solid (low) to busy and melodic (high)", "Fewer (low) or more (high) notes than the genre's groove",
                               "How often the line jumps an octave", "Glides / legato between notes", "Shuffle on the off-beat 16ths (applied on playback and export)" };
        for (int i = 0; i < 5; ++i)
            knob (ids[i], names[i], { x + 20 + i * 82, y + 32, 56, 56 }, 0, tips[i]);

        auto& gen = button ("GENERATE", { x + 12, y + 124, 124, 42 }, "New bassline (new random seed) in the selected genre");
        gen.getProperties().set ("primary", true);
        gen.onClick = [this] { proc.generate (true); };
        button ("VARIATION", { x + 142, y + 124, 92, 42 }, "Small variation of the current line").onClick = [this] { proc.mutate(); };
        undoBtn = &button ("UNDO", { x + 240, y + 124, 56, 42 }, "Undo");
        undoBtn->onClick = [this] { proc.undo(); };
        redoBtn = &button ("REDO", { x + 302, y + 124, 56, 42 }, "Redo");
        redoBtn->onClick = [this] { proc.redo(); };
        auto stepKey = [this] (int d)
        {
            if (auto* k = apvts.getParameter (pid::key))
            {
                const int cur = (int) apvts.getRawParameterValue (pid::key)->load();
                k->setValueNotifyingHost (k->convertTo0to1 ((float) ((cur + d + 12) % 12)));
            }
        };
        button ("-1", { x + 364, y + 124, 32, 42 }, "Transpose down a semitone").onClick = [stepKey] { stepKey (-1); };
        button ("+1", { x + 398, y + 124, 32, 42 }, "Transpose up a semitone").onClick = [stepKey] { stepKey (1); };
    }

    // ------------------------------------------------------------------ transport / output
    {
        const int x = 836, y = 82;
        panels.push_back ({ { x, y, 354, 180 }, "PLAY & EXPORT" });
        playBtn = &button ("PLAY", { x + 12, y + 32, 100, 38 }, "Play / stop the pattern (when the host is stopped)");
        playBtn->getProperties().set ("led", true);
        playBtn->onClick = [this] { proc.previewOn.store (! proc.previewOn.load()); };

        auto& pat = button ("PATTERN", { x + 12, y + 76, 100, 26 }, "Play the pattern in sync with the host transport");
        pat.setClickingTogglesState (true);
        bAtt.add (new BA (apvts, pid::autoPlay, pat));
        auto& snd = button ("SOUND", { x + 12, y + 106, 100, 26 }, "Internal bass sound on/off (turn off to drive another instrument via MIDI out)");
        snd.setClickingTogglesState (true);
        bAtt.add (new BA (apvts, pid::sound, snd));
        dragTile.setBounds (x + 12, y + 136, 100, 36);
        addAndMakeVisible (dragTile);

        scope.setBounds (x + 124, y + 32, 196, 72);
        addAndMakeVisible (scope);
        meter.setBounds (x + 326, y + 32, 16, 72);
        addAndMakeVisible (meter);

        caption ({ x + 124, y + 108, 130, 14 }, "MIDI INPUT");
        combo (pid::inputMode, { x + 124, y + 122, 130, 24 }, 0,
               "Chord Listen: play chords to set the harmony.  Play Synth: play the bass sound.  Transpose: a key transposes the line.");
        caption ({ x + 262, y + 108, 80, 14 }, "OCTAVE");
        combo (pid::octaveShift, { x + 262, y + 122, 80, 24 }, 0, "Octave of the output (sound and MIDI)");
        caption ({ x + 124, y + 152, 50, 20 }, "TEMPO");
        if (proc.isStandalone())
        {
            auto& s = *sliders.add (new juce::Slider (juce::Slider::LinearBarVertical, juce::Slider::NoTextBox));
            s.setBounds (x + 176, y + 151, 166, 22);
            s.setTooltip ("Tempo (drag up / down)");
            s.setMouseDragSensitivity (300);
            addAndMakeVisible (s);
            sAtt.add (new SA (apvts, pid::bpm, s));
            bpmSlider = &s;
        }
        else
        {
            bpmLcd.fontHeight = 14.0f;
            bpmLcd.just = juce::Justification::centred;
            bpmLcd.setBounds (x + 176, y + 151, 166, 22);
            bpmLcd.setTooltip ("Tempo follows the host");
            addAndMakeVisible (bpmLcd);
        }
    }

    // ------------------------------------------------------------------ pattern
    panels.push_back ({ { 10, 272, 1180, 270 }, "PATTERN" });
    roll.setBounds (20, 300, 1160, 234);
    addAndMakeVisible (roll);

    // ------------------------------------------------------------------ sound row
    const int sy = 552, ks = 50;
    {
        const int x = 10, y = sy;
        panels.push_back ({ { x, y, 330, 258 }, "OSCILLATOR" });
        caption ({ x + 12, y + 32, 60, 26 }, "ENGINE");
        combo (pid::engine, { x + 74, y + 32, 150, 26 }, 0, "Analog synth, String (physical model electric bass) or Sampler (your own sound)");

        caption ({ x + 12, y + 66, 140, 14 }, "WAVE A", 1);
        caption ({ x + 170, y + 66, 140, 14 }, "WAVE B", 1);
        combo (pid::waveA, { x + 12, y + 80, 148, 24 }, 1);
        combo (pid::waveB, { x + 170, y + 80, 148, 24 }, 1);
        knob (pid::semiB, "B SEMI", { x + 16, y + 116, ks, ks }, 1);
        knob (pid::detune, "DETUNE", { x + 94, y + 116, ks, ks }, 1, "Detunes two Osc B voices against each other (Reese)");
        knob (pid::mixAB, "A / B MIX", { x + 172, y + 116, ks, ks }, 1);
        knob (pid::noise, "NOISE", { x + 250, y + 116, ks, ks }, 1);

        knob (pid::pluckBright, "TONE", { x + 16, y + 116, ks, ks }, 2, "Brightness of the pluck and the string");
        knob (pid::pluckDecay, "SUSTAIN", { x + 94, y + 116, ks, ks }, 2, "How long the string rings");
        caption ({ x + 12, y + 70, 306, 30 }, "Electric bass string model", 2);

        auto& load = button ("LOAD", { x + 12, y + 72, 70, 26 }, "Load a WAV / AIFF / FLAC one-shot (or drop it on the plugin)");
        load.onClick = [this] { chooseSample(); };
        grouped.push_back ({ &load, 3 });
        sampleLcd.setBounds (x + 88, y + 72, 230, 26);
        sampleLcd.fontHeight = 13.0f;
        addChildComponent (sampleLcd);
        grouped.push_back ({ &sampleLcd, 3 });
        knob (pid::sampleRoot, "ROOT", { x + 16, y + 116, ks, ks }, 3, "Original pitch of the sample");
        knob (pid::sampleStart, "START", { x + 94, y + 116, ks, ks }, 3, "Sample start offset");

        knob (pid::sub, "SUB", { x + 16, y + 190, ks - 6, ks - 6 }, 0, "Sine sub oscillator one octave down");
    }
    {
        const int x = 348, y = sy;
        panels.push_back ({ { x, y, 250, 258 }, "FILTER" });
        caption ({ x + 12, y + 32, 50, 24 }, "TYPE");
        combo (pid::filterType, { x + 60, y + 32, 110, 24 });
        knob (pid::cutoff, "CUTOFF", { x + 20, y + 68, 64, 64 });
        knob (pid::reso, "RESONANCE", { x + 104, y + 68, 64, 64 });
        knob (pid::keytrack, "KEY TRACK", { x + 190, y + 76, 44, 44 });
        knob (pid::envAmt, "ENV AMOUNT", { x + 26, y + 168, ks, ks });
        knob (pid::fDecay, "ENV DECAY", { x + 110, y + 168, ks, ks });
        knob (pid::drive, "DRIVE", { x + 190, y + 172, 44, 44 }, 0, "Saturation after the filter");
    }
    {
        const int x = 606, y = sy;
        panels.push_back ({ { x, y, 250, 258 }, "AMP ENVELOPE" });
        env.setBounds (x + 12, y + 32, 226, 62);
        addAndMakeVisible (env);
        knob (pid::attack, "ATTACK", { x + 14, y + 104, 46, 46 });
        knob (pid::decay, "DECAY", { x + 74, y + 104, 46, 46 });
        knob (pid::sustain, "SUSTAIN", { x + 134, y + 104, 46, 46 });
        knob (pid::release, "RELEASE", { x + 194, y + 104, 46, 46 });
        knob (pid::velSens, "VELOCITY", { x + 14, y + 182, 46, 46 });
    }
    {
        const int x = 864, y = sy;
        panels.push_back ({ { x, y, 130, 258 }, "808 & GLIDE" });
        knob (pid::pitchAmt, "PITCH", { x + 10, y + 34, 46, 46 }, 0, "808-style pitch drop at the start of each note");
        knob (pid::pitchTime, "TIME", { x + 72, y + 34, 46, 46 });
        knob (pid::glide, "GLIDE", { x + 10, y + 112, 46, 46 }, 0, "Glide time for slide notes");
        caption ({ x + 66, y + 112, 60, 46 }, "");
        caption ({ x + 12, y + 182, 106, 14 }, "GLIDE MODE");
        combo (pid::glideMode, { x + 12, y + 198, 106, 24 }, 0, "Slide Notes: glide only on slide notes.  Always: legato glide.  Off: no glide.");
    }
    {
        const int x = 1002, y = sy;
        panels.push_back ({ { x, y, 188, 258 }, "FX & OUTPUT" });
        knob (pid::chorus, "CHORUS", { x + 12, y + 34, 46, 46 }, 0, "Stereo chorus on the upper band only (lows stay mono)");
        knob (pid::reverb, "REVERB", { x + 71, y + 34, 46, 46 });
        knob (pid::width, "WIDTH", { x + 130, y + 34, 46, 46 }, 0, "Stereo width of the upper band");
        knob (pid::glue, "GLUE", { x + 12, y + 112, 46, 46 }, 0, "Bus compressor");
        knob (pid::volume, "VOLUME", { x + 71, y + 112, 46, 46 });
        caption ({ x + 12, y + 190, 164, 44 }, "Lows below 180 Hz are kept mono", 0);
    }

    updateEngineVisibility (true);
    tick();
}

MainView::~MainView()
{
    for (auto* s : sliders) s->setLookAndFeel (nullptr);
}

//==============================================================================
juce::Slider& MainView::knob (const char* id, const juce::String& cap, R r, int group, const juce::String& tip)
{
    auto& s = *sliders.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox));
    s.setBounds (r);
    s.setPopupDisplayEnabled (true, true, this, 1200);
    s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    s.setMouseDragSensitivity (220);
    s.setVelocityBasedMode (false);
    s.setScrollWheelEnabled (true);
    if (tip.isNotEmpty()) s.setTooltip (tip);
    s.setPaintingIsUnclipped (false);
    sAtt.add (new SA (apvts, id, s));
    if (group == 0) addAndMakeVisible (s); else { addChildComponent (s); grouped.push_back ({ &s, group }); }
    // double-click resets to default
    if (auto* prm = apvts.getParameter (id))
        s.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    captions.push_back ({ R (r.getX() - 14, r.getBottom() + 1, r.getWidth() + 28, 14), cap, group });
    return s;
}

juce::ComboBox& MainView::combo (const char* id, R r, int group, const juce::String& tip)
{
    auto& c = *combos.add (new juce::ComboBox());
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (id)))
        c.addItemList (choice->choices, 1);
    else if (auto* ip = dynamic_cast<juce::AudioParameterInt*> (apvts.getParameter (id)))
        for (int v = ip->getRange().getStart(); v <= ip->getRange().getEnd(); ++v) c.addItem (juce::String (v), v - ip->getRange().getStart() + 1);
    c.setBounds (r);
    if (tip.isNotEmpty()) c.setTooltip (tip);
    cAtt.add (new CA (apvts, id, c));
    if (group == 0) addAndMakeVisible (c); else { addChildComponent (c); grouped.push_back ({ &c, group }); }
    return c;
}

juce::TextButton& MainView::button (const juce::String& text, R r, const juce::String& tip)
{
    auto& b = *buttons.add (new juce::TextButton (text));
    b.setBounds (r);
    if (tip.isNotEmpty()) b.setTooltip (tip);
    addAndMakeVisible (b);
    return b;
}

void MainView::updateEngineVisibility (bool force)
{
    const int eng = (int) apvts.getRawParameterValue (pid::engine)->load();
    if (! force && eng == engineShown) return;
    engineShown = eng;
    for (auto& [c, grp] : grouped)
        c->setVisible (grp == eng + 1);
    background.invalidate();
    repaint();
}

//==============================================================================
void MainView::paint (juce::Graphics& g)
{
    if (background.needsRender (g, getLocalBounds()))
    {
        auto bg = background.beginRender();
        renderBackground (*bg);
    }
    background.draw (g, getLocalBounds());
}

void MainView::renderBackground (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.fillAll (col::bg);

    // subtle brushed texture
    juce::Random rng (8);
    for (int i = 0; i < 900; ++i)
    {
        g.setColour (juce::Colours::white.withAlpha (rng.nextFloat() * 0.018f));
        const float y = rng.nextFloat() * b.getHeight();
        g.fillRect (0.0f, y, b.getWidth(), 1.0f);
    }

    // header bar
    auto head = b.withHeight (72.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2c2c31), 0, 0, juce::Colour (0xff141417), 0, head.getBottom(), false));
    g.fillRect (head);
    g.setColour (col::red);
    g.fillRect (head.withTop (head.getBottom() - 2.0f));
    g.setColour (juce::Colours::black);
    g.fillRect (head.withTop (head.getBottom()).withHeight (2.0f));

    // title
    g.setFont (display (50.0f));
    const juce::String t1 ("ALPHA BASS");
    const float w1 = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), t1);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawText (t1, juce::Rectangle<float> (22.0f, 9.0f, w1 + 4, 58.0f), juce::Justification::centredLeft, false);
    g.setColour (col::cream);
    g.drawText (t1, juce::Rectangle<float> (20.0f, 7.0f, w1 + 4, 58.0f), juce::Justification::centredLeft, false);
    g.setColour (col::red);
    g.drawText ("8", juce::Rectangle<float> (20.0f + w1 + 1.0f, 7.0f, 40.0f, 58.0f), juce::Justification::centredLeft, false);
    const float w8 = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), "8");

    // the dachshund
    drawDachshund (g, { 20.0f + w1 + w8 + 14.0f, 12.0f, 104.0f, 52.0f }, col::red, col::cream);

    // panels
    for (auto& p : panels)
    {
        const auto r = p.r.toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (r.translated (0, 2.0f), 6.0f);
        g.setGradientFill (juce::ColourGradient (col::panel, 0, r.getY(), col::panelDark, 0, r.getBottom(), false));
        g.fillRoundedRectangle (r, 6.0f);
        // header strip
        auto hs = r.withHeight (24.0f);
        juce::Path strip;
        strip.addRoundedRectangle (hs.getX(), hs.getY(), hs.getWidth(), hs.getHeight(), 6.0f, 6.0f, true, true, false, false);
        g.setGradientFill (juce::ColourGradient (col::panelHead.brighter (0.15f), 0, hs.getY(), col::panelHead.darker (0.25f), 0, hs.getBottom(), false));
        g.fillPath (strip);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRect (hs.withTop (hs.getBottom() - 1.0f));
        g.setColour (col::cream);
        g.setFont (display (17.0f));
        g.drawText (p.title, hs.reduced (12.0f, 0), juce::Justification::centred, false);
        // screws
        for (auto pt : { juce::Point<float> (r.getX() + 9, r.getY() + 12), juce::Point<float> (r.getRight() - 9, r.getY() + 12) })
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffcfcfcf), pt.x - 3, pt.y - 3, juce::Colour (0xff5a5a5a), pt.x + 3, pt.y + 3, false));
            g.fillEllipse (pt.x - 3.5f, pt.y - 3.5f, 7.0f, 7.0f);
            g.setColour (juce::Colour (0xff2a2a2a));
            g.drawLine (pt.x - 2.2f, pt.y + 2.2f, pt.x + 2.2f, pt.y - 2.2f, 1.0f);
        }
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (r, 6.0f, 1.2f);
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.drawRoundedRectangle (r.reduced (1.5f), 5.0f, 1.0f);
    }

    // pattern header hint
    g.setFont (label (11.5f));
    g.setColour (col::cream.withAlpha (0.65f));
    g.drawText ("DOUBLE-CLICK add/delete  |  DRAG move  |  EDGE length  |  SHIFT-CLICK slide  |  ALT fine grid",
                juce::Rectangle<float> (560.0f, 272.0f, 610.0f, 24.0f), juce::Justification::centredRight, false);

    // captions
    g.setColour (col::cream);
    for (auto& c : captions)
    {
        if (c.group != 0 && c.group != engineShown + 1) continue;
        if (c.text.isEmpty()) continue;
        const bool multi = c.r.getHeight() > 24;
        g.setFont (multi ? label (12.0f) : label (11.5f));
        g.setColour (multi ? col::creamDim : col::cream);
        const auto just = c.r.getHeight() > 20 && ! multi ? juce::Justification::centredLeft
                        : (c.r.getWidth() > 90 || multi ? juce::Justification::centredLeft : juce::Justification::centred);
        g.drawFittedText (c.text, c.r, just, multi ? 3 : 1, 0.8f);
    }

    // small brand line
    g.setColour (col::creamDim.withAlpha (0.5f));
    g.setFont (label (10.5f));
    g.drawText ("v" ALPHA_VERSION_STRING, juce::Rectangle<float> (20.0f, b.getBottom() - 9.0f, 100.0f, 9.0f), juce::Justification::centredLeft, false);
}

//==============================================================================
void MainView::tick()
{
    // playhead / scope / meter
    roll.setPlayStep (proc.playStep.load());
    const float lvl = proc.outputPeak.load();
    meter.setLevel (lvl);
    const bool active = lvl > 1.0e-4f;
    if (active || scopeActive) scope.repaint();
    scopeActive = active;

    // model changes
    const int mv = proc.getModelVersion();
    if (mv != lastModel)
    {
        lastModel = mv;
        roll.refresh (true);
        presetLcd.setText (proc.getPresetName());
        sampleLcd.setText (proc.getSampleName());
        undoBtn->setEnabled (proc.canUndo());
        redoBtn->setEnabled (proc.canRedo());
    }

    updateEngineVisibility (false);
    env.update();

    const int inputMode = (int) apvts.getRawParameterValue (pid::inputMode)->load();
    roll.setListenSlot (proc.selectedSlot, inputMode == 0);

    const bool playing = proc.isPlayingNow.load();
    if (playBtn->getToggleState() != playing) playBtn->setToggleState (playing, juce::dontSendNotification);
    const juce::String pt = playing && ! proc.hostIsPlaying.load() ? "STOP" : "PLAY";
    if (playBtn->getButtonText() != pt) playBtn->setButtonText (pt);

    if (bpmSlider == nullptr)
        bpmLcd.setText (juce::String (proc.currentBpm.load(), 1) + " BPM");

    // status
    const int act = proc.listenActivity.load();
    if (act != lastActivity) { lastActivity = act; activityFlash = 12; }
    if (activityFlash > 0) --activityFlash;
    juce::String status = proc.getStatusText();
    bool alert = false;
    if (activityFlash > 0)
    {
        status = inputMode == 0 ? "MIDI in: listening to chords..." : (inputMode == 2 ? "MIDI in: transposing" : "MIDI in");
        alert = true;
    }
    else if (status.isEmpty())
        status = inputMode == 0 ? "Play chords to set the harmony" : "Ready";
    if (inputMode == 0 && apvts.getRawParameterValue (pid::autoPlay)->load() < 0.5f && activityFlash == 0)
        status = "Pattern off: MIDI in plays the bass";
    statusLcd.setText ("ALPHA BASS8 ONLINE\n" + status, alert);
}

//==============================================================================
void MainView::showPresetMenu()
{
    juce::PopupMenu m;
    const auto& all = factoryPresets();
    juce::StringArray cats;
    for (auto& p : all) cats.addIfNotAlreadyThere (p.category);
    for (auto& cat : cats)
    {
        juce::PopupMenu sub;
        for (size_t i = 0; i < all.size(); ++i)
            if (all[i].category == cat)
                sub.addItem ((int) i + 1, all[i].name, true, all[i].name == proc.getPresetName());
        m.addSubMenu (cat, sub);
    }
    const auto user = proc.getUserPresets();
    if (! user.isEmpty())
    {
        m.addSeparator();
        juce::PopupMenu u;
        for (int i = 0; i < user.size(); ++i)
            u.addItem (5000 + i, user[i].getFileNameWithoutExtension(), true, user[i].getFileNameWithoutExtension() == proc.getPresetName());
        m.addSubMenu ("User", u);
    }
    m.addSeparator();
    m.addItem (9001, "Save current sound...");
    m.addItem (9002, "Open user preset folder");

    juce::Component::SafePointer<MainView> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetLcd), [safe, user] (int r)
    {
        if (safe == nullptr || r == 0) return;
        if (r == 9001) { safe->savePresetDialog(); return; }
        if (r == 9002)
        {
            auto dir = AlphaBass8Processor::userPresetFolder();
            dir.createDirectory();
            dir.startAsProcess();
            return;
        }
        if (r >= 5000) { safe->proc.loadUserPreset (user[r - 5000]); return; }
        safe->proc.loadFactoryPreset (r - 1);
    });
}

void MainView::savePresetDialog()
{
    auto dir = AlphaBass8Processor::userPresetFolder();
    dir.createDirectory();
    chooser = std::make_unique<juce::FileChooser> ("Save sound preset", dir.getChildFile (proc.getPresetName() + ".ab8preset"), "*.ab8preset");
    juce::Component::SafePointer<MainView> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                          | juce::FileBrowserComponent::warnAboutOverwriting, [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr) return;
        const auto f = fc.getResult();
        if (f != juce::File()) safe->proc.saveUserPreset (f.withFileExtension (".ab8preset"));
    });
}

void MainView::chooseSample()
{
    chooser = std::make_unique<juce::FileChooser> ("Load a bass sample", juce::File::getSpecialLocation (juce::File::userMusicDirectory),
                                                   "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
    juce::Component::SafePointer<MainView> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr) return;
        const auto f = fc.getResult();
        if (f.existsAsFile()) safe->proc.loadSample (f);
    });
}

//==============================================================================
AlphaBass8Editor::AlphaBass8Editor (AlphaBass8Processor& p)
    : AudioProcessorEditor (p), proc (p), view (p)
{
    setLookAndFeel (&laf);
    setOpaque (true);
    addAndMakeVisible (view);

    const float s = juce::jlimit (0.6f, 1.6f, proc.uiScale);
    setResizable (true, true);
    setResizeLimits (juce::roundToInt (MainView::baseW * 0.6f), juce::roundToInt (MainView::baseH * 0.6f),
                     juce::roundToInt (MainView::baseW * 1.6f), juce::roundToInt (MainView::baseH * 1.6f));
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) MainView::baseW / (double) MainView::baseH);
    setSize (juce::roundToInt (MainView::baseW * s), juce::roundToInt (MainView::baseH * s));
    startTimerHz (30);
}

AlphaBass8Editor::~AlphaBass8Editor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void AlphaBass8Editor::resized()
{
    const float s = (float) getWidth() / (float) MainView::baseW;
    view.setTransform (juce::AffineTransform::scale (s));
    view.setBounds (0, 0, MainView::baseW, MainView::baseH);
    proc.uiScale = s;
}

bool AlphaBass8Editor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;ogg;mp3")) return true;
    return false;
}

void AlphaBass8Editor::filesDropped (const juce::StringArray& files, int, int)
{
    for (auto& f : files)
        if (proc.loadSample (juce::File (f)))
        {
            if (auto* e = proc.apvts.getParameter (pid::engine)) e->setValueNotifyingHost (e->convertTo0to1 (2.0f));
            break;
        }
}
} // namespace ab8

juce::AudioProcessorEditor* AlphaBass8Processor::createEditor()
{
    return new ab8::AlphaBass8Editor (*this);
}
