#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"
#include <functional>

namespace ab8
{
//==============================================================================
/** Pattern editor: chord lane + piano roll. Grid and notes are cached; only the playhead strip repaints while playing. */
class PianoRoll : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit PianoRoll (AlphaBass8Processor&);

    void refresh (bool refit);           // model changed
    void setPlayStep (float step);       // cheap: repaints two thin strips
    void setListenSlot (int slot, bool listening);

    void paint (juce::Graphics&) override;
    void resized() override { cache.invalidate(); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    static constexpr int laneH = 24, keysW = 40;

private:
    void renderCache (juce::Graphics&);
    juce::Rectangle<float> rollArea() const;
    float stepWidth() const;
    float rowHeight() const;
    juce::Rectangle<float> noteRect (const BassNote&) const;
    int noteAt (juce::Point<float>, bool& onRightEdge) const;
    float xForStep (float step) const;
    void fitToContent();
    void showChordMenu (int slot);

    AlphaBass8Processor& proc;
    theme::ImageCache cache;
    Pattern edit;
    int lowPitch = 26;
    int range = 18;   // visible semitones (adapts to the line)
    float playX = -1.0f;
    int listenSlot = 0;
    bool listening = false;

    enum class Drag { none, move, resize } drag = Drag::none;
    int dragIndex = -1;
    BassNote dragOrig;
    juce::Point<float> dragStart;
    bool dragChanged = false;
};

//==============================================================================
class Scope : public juce::Component
{
public:
    explicit Scope (AlphaBass8Processor& p) : proc (p) { setOpaque (true); }
    void paint (juce::Graphics&) override;
    void resized() override { cache.invalidate(); }
private:
    AlphaBass8Processor& proc;
    theme::ImageCache cache;
    std::array<float, 256> snap {};
};

class Meter : public juce::Component
{
public:
    Meter() { setOpaque (true); }
    void setLevel (float v);
    void paint (juce::Graphics&) override;
private:
    float level = 0.0f;
    int lit = -1;
};

//==============================================================================
class EnvDisplay : public juce::Component
{
public:
    explicit EnvDisplay (juce::AudioProcessorValueTreeState& state) : apvts (state) { setOpaque (true); }
    void update();   // repaints only if the envelope changed
    void paint (juce::Graphics&) override;
private:
    juce::AudioProcessorValueTreeState& apvts;
    float a = -1, d = -1, s = -1, r = -1;
};

//==============================================================================
/** Drag this tile into the DAW to drop the bassline as a MIDI clip. Click to save a .mid file. */
class MidiDragTile : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit MidiDragTile (AlphaBass8Processor& p);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
private:
    AlphaBass8Processor& proc;
    bool dragging = false;
    std::unique_ptr<juce::FileChooser> chooser;
};

//==============================================================================
/** LCD text line that repaints only when its text changes. */
class LcdLabel : public juce::Component, public juce::SettableTooltipClient
{
public:
    LcdLabel() { setOpaque (true); }
    void setText (const juce::String& t, bool alert = false);
    void paint (juce::Graphics&) override;
    std::function<void()> onClick;
    void mouseUp (const juce::MouseEvent& e) override { if (onClick && e.mouseWasClicked()) onClick(); }
    float fontHeight = 15.0f;
    juce::Justification just = juce::Justification::centredLeft;
private:
    juce::String text;
    bool alertState = false;
};
//==============================================================================
/** Tempo box: drag up/down (4 px per BPM, Shift = 0.1 steps), mouse wheel, arrows, or double-click to type an exact value. */
class BpmBox : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit BpmBox (juce::RangedAudioParameter& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    static juce::String format (double v);
    void showEditor();

private:
    void setBpm (double v, bool gesture);
    void commitEditor();
    juce::Rectangle<int> upArrow() const   { return getLocalBounds().removeFromRight (18).removeFromTop (getHeight() / 2); }
    juce::Rectangle<int> downArrow() const { return getLocalBounds().removeFromRight (18).removeFromBottom (getHeight() / 2); }

    juce::RangedAudioParameter& param;
    juce::ParameterAttachment attachment;
    juce::TextEditor editor;
    double value = 120.0, dragStartValue = 120.0;
    bool dragged = false, inGesture = false;
};
} // namespace ab8
