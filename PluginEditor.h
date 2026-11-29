#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class AuraLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AuraLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    static juce::Colour accent() { return juce::Colour (0xff4fd1c5); }
};

class LevelMeter : public juce::Component, private juce::Timer
{
public:
    explicit LevelMeter (AuraDriveProcessor& p) : proc (p) { startTimerHz (30); }
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override;
    void drawBar (juce::Graphics&, juce::Rectangle<float>, float level);
    AuraDriveProcessor& proc;
    float dispL = 0.f, dispR = 0.f;
};

class AuraDriveEditor : public juce::AudioProcessorEditor
{
public:
    explicit AuraDriveEditor (AuraDriveProcessor&);
    ~AuraDriveEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<SliderAtt> att;
    };

    void setupKnob (Knob&, const juce::String& paramID, const juce::String& text);
    void savePreset();
    void loadPreset();

    AuraDriveProcessor& processor;
    AuraLookAndFeel laf;

    std::array<Knob, 9> knobs;
    juce::ComboBox filterBox;
    juce::Label filterLabel;
    std::unique_ptr<ComboAtt> filterAtt;
    juce::TextButton loadButton { "Load" }, saveButton { "Save" }, resetButton { "Reset" };
    LevelMeter meter;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> row1, row2;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AuraDriveEditor)
};
