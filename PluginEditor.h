#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
namespace Theme
{
    inline juce::Colour accent() { return juce::Colour (0xff3ee07d); }
    inline juce::Colour lime()   { return juce::Colour (0xffbaff5c); }
    inline juce::Colour panel()  { return juce::Colour (0xff09120c); }
    inline juce::Colour edge()   { return juce::Colour (0xff1c3326); }
}

juce::Path makeLeafPath();   // 7-leaflet leaf, unit size, origin at the leaflet base

//==============================================================================
class MollyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MollyLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
};

//==============================================================================
// Animated background: rising smoke + drifting leaves
class AtmosphereLayer : public juce::Component, private juce::Timer
{
public:
    AtmosphereLayer();
    void paint (juce::Graphics&) override;
private:
    struct Puff { float x, y, r, vy, drift, phase, alpha; };
    struct Leaf { float x, y, s, rot, vr, vy, vx, alpha; };
    void timerCallback() override;
    std::vector<Puff> puffs;
    std::vector<Leaf> leaves;
    juce::Path leaf;
    float t = 0.f;
};

//==============================================================================
class LeafLogo : public juce::Component, private juce::Timer
{
public:
    explicit LeafLogo (MollyVoxProcessor& p) : proc (p) { leaf = makeLeafPath(); startTimerHz (30); }
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override;
    MollyVoxProcessor& proc;
    juce::Path leaf;
    float lvl = 0.f, t = 0.f;
};

//==============================================================================
enum class VisualKind { Scope, Gate, Tune, Eq, Comp, Drive, Delay, Stutter, Riser, Master };

class VisualPanel : public juce::Component, private juce::Timer
{
public:
    VisualPanel (VisualKind k, MollyVoxProcessor& p) : kind (k), proc (p) { startTimerHz (30); }
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override;
    float pv (const juce::String& id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void drawScope (juce::Graphics&, juce::Rectangle<float>, float thresholdDb);
    void drawTune (juce::Graphics&, juce::Rectangle<float>);
    void drawEq (juce::Graphics&, juce::Rectangle<float>);
    void drawComp (juce::Graphics&, juce::Rectangle<float>);
    void drawDrive (juce::Graphics&, juce::Rectangle<float>);
    void drawDelay (juce::Graphics&, juce::Rectangle<float>);
    void drawStutter (juce::Graphics&, juce::Rectangle<float>);
    void drawRiser (juce::Graphics&, juce::Rectangle<float>);
    void drawMaster (juce::Graphics&, juce::Rectangle<float>);

    VisualKind kind;
    MollyVoxProcessor& proc;
    float t = 0.f, needle = 0.f, dispL = 0.f, dispR = 0.f, riserShown = 0.f;
    std::array<float, 120> grHist {};
    int grPos = 0;
};

//==============================================================================
class PowerSwitch : public juce::Button, private juce::Timer
{
public:
    PowerSwitch() : juce::Button ("power") { setClickingTogglesState (true); setMouseCursor (juce::MouseCursor::PointingHandCursor); startTimerHz (30); }
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
private:
    void timerCallback() override;
    float pos = 0.f;
};

//==============================================================================
struct TabInfo { juce::String name, onId; };

class TabBar : public juce::Component, private juce::Timer
{
public:
    TabBar (MollyVoxProcessor& p, std::vector<TabInfo> t) : proc (p), tabs (std::move (t)) { startTimerHz (30); }
    std::function<void (int)> onSelect;
    void setSelected (int i) { selected = i; }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; }
private:
    void timerCallback() override;
    int indexAt (int x) const;
    MollyVoxProcessor& proc;
    std::vector<TabInfo> tabs;
    int selected = 0, hover = -1;
    float ux = 0.f, uw = 0.f;
    bool snap = true;
};

//==============================================================================
struct CtrlSpec { juce::String id, label; bool combo; };

struct ModuleSpec
{
    juce::String title, onId, powerText, description, holdId, holdText;
    std::vector<CtrlSpec> ctrls;
    VisualKind visual = VisualKind::Scope;
};

class ModulePage : public juce::Component, private juce::Timer
{
public:
    ModulePage (MollyVoxProcessor&, const ModuleSpec&);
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

    void timerCallback() override;
    void updateDim();

    MollyVoxProcessor& proc;
    juce::String title, description, onId, holdId;
    bool hasPower;
    PowerSwitch power;
    std::unique_ptr<ButtonAtt> powerAtt;
    std::vector<std::unique_ptr<Ctl>> ctls;
    std::unique_ptr<juce::TextButton> holdBtn;
    bool held = false;
    float lastDim = -1.f;
    VisualPanel visual;
};

//==============================================================================
class MollyVoxEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MollyVoxEditor (MollyVoxProcessor&);
    ~MollyVoxEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void selectPage (int index);
    void stepPreset (int delta);
    void savePreset();
    void loadPreset();

    MollyVoxProcessor& processor;
    MollyLookAndFeel laf;
    AtmosphereLayer atmosphere;
    LeafLogo logo;
    VisualPanel headerScope;
    std::unique_ptr<TabBar> tabBar;
    std::vector<std::unique_ptr<ModulePage>> pages;
    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "Save" }, loadButton { "Load" };
    std::unique_ptr<juce::FileChooser> chooser;

    int current = 0;
    float transition = 1.f;
    juce::Rectangle<int> pageBounds, titleArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MollyVoxEditor)
};
