#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
class MollyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MollyLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    static juce::Colour accent() { return juce::Colour (0xff35e07a); }
};

//==============================================================================
class LevelMeter : public juce::Component, private juce::Timer
{
public:
    explicit LevelMeter (MollyVoxProcessor& p) : proc (p) { startTimerHz (30); }
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override;
    void drawBar (juce::Graphics&, juce::Rectangle<float>, float level);
    MollyVoxProcessor& proc;
    float dispL = 0.f, dispR = 0.f;
};

//==============================================================================
struct CtrlSpec   { juce::String id, label; bool combo; };
struct ModuleSpec { juce::String title, onId; std::vector<CtrlSpec> ctrls; bool meter = false; };

class ModuleCard : public juce::Component
{
public:
    ModuleCard (MollyVoxProcessor&, const ModuleSpec&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Ctl
    {
        juce::Label label;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::ComboBox> combo;
        std::unique_ptr<SliderAtt> sAtt;
        std::unique_ptr<ComboAtt> cAtt;
    };

    void updateDim();

    juce::String title;
    bool hasPower;
    juce::ToggleButton power;
    std::unique_ptr<ButtonAtt> powerAtt;
    std::vector<std::unique_ptr<Ctl>> ctls;
    std::unique_ptr<LevelMeter> meter;
};

//==============================================================================
class MollyVoxEditor : public juce::AudioProcessorEditor
{
public:
    explicit MollyVoxEditor (MollyVoxProcessor&);
    ~MollyVoxEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void savePreset();
    void loadPreset();

    MollyVoxProcessor& processor;
    MollyLookAndFeel laf;
    std::vector<std::unique_ptr<ModuleCard>> cards;
    juce::ComboBox presetBox;
    juce::TextButton saveButton { "Save" }, loadButton { "Load" };
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MollyVoxEditor)
};
