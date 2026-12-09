#pragma once
#include "AlphaLookAndFeel.h"
#include "Widgets.h"
#include "../PluginProcessor.h"

namespace ab8
{
/** All controls live in this fixed-size view (1200 x 820); the editor scales it with a transform. */
class MainView : public juce::Component
{
public:
    explicit MainView (AlphaBass8Processor&);
    ~MainView() override;

    static constexpr int baseW = 1200, baseH = 820;

    void paint (juce::Graphics&) override;
    void tick();   // called by the editor timer (30 Hz)

    PianoRoll roll;
    Scope scope;
    Meter meter;
    EnvDisplay env;

private:
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Panel { juce::Rectangle<int> r; juce::String title; };
    struct Caption { juce::Rectangle<int> r; juce::String text; int group; };   // group: 0 always, 1 analog, 2 string, 3 sampler, 4 standalone

    juce::Slider& knob (const char* id, const juce::String& caption, juce::Rectangle<int> r, int group = 0, const juce::String& tip = {});
    juce::ComboBox& combo (const char* id, juce::Rectangle<int> r, int group = 0, const juce::String& tip = {});
    juce::TextButton& button (const juce::String& text, juce::Rectangle<int> r, const juce::String& tip = {});
    void caption (juce::Rectangle<int> r, const juce::String& text, int group = 0) { captions.push_back ({ r, text, group }); }
    void renderBackground (juce::Graphics&);
    void updateEngineVisibility (bool force);
    void showPresetMenu();
    void chooseSample();
    void savePresetDialog();

    AlphaBass8Processor& proc;
    juce::AudioProcessorValueTreeState& apvts;

    std::vector<Panel> panels;
    std::vector<Caption> captions;
    std::vector<std::pair<juce::Component*, int>> grouped;
    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::ComboBox> combos;
    juce::OwnedArray<juce::TextButton> buttons;
    juce::OwnedArray<SA> sAtt;
    juce::OwnedArray<CA> cAtt;
    juce::OwnedArray<BA> bAtt;

    LcdLabel presetLcd, statusLcd, sampleLcd, bpmLcd;
    MidiDragTile dragTile;
    juce::TextButton* playBtn = nullptr;
    juce::TextButton* lockBtn = nullptr;
    juce::TextButton* undoBtn = nullptr;
    juce::TextButton* redoBtn = nullptr;
    juce::Slider* bpmSlider = nullptr;

    theme::ImageCache background;
    int engineShown = -1;
    int lastModel = -1, lastActivity = 0, activityFlash = 0;
    bool scopeActive = false;
    std::unique_ptr<juce::FileChooser> chooser;
};

//==============================================================================
class AlphaBass8Editor : public juce::AudioProcessorEditor,
                         public juce::DragAndDropContainer,
                         public juce::FileDragAndDropTarget,
                         private juce::Timer
{
public:
    explicit AlphaBass8Editor (AlphaBass8Processor&);
    ~AlphaBass8Editor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int, int) override;

private:
    void timerCallback() override { view.tick(); }

    AlphaBass8Processor& proc;
    AlphaLookAndFeel laf;
    juce::TooltipWindow tooltips { this, 900 };
    MainView view;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AlphaBass8Editor)
};
} // namespace ab8
