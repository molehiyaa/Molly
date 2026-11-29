#include "PluginEditor.h"

//==============================================================================
AuraLookAndFeel::AuraLookAndFeel()
{
    setColourScheme (juce::LookAndFeel_V4::getMidnightColourScheme());
    setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (0xff15181e));
    setColour (juce::Slider::textBoxTextColourId,    juce::Colours::white.withAlpha (0.85f));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId,            juce::Colours::white.withAlpha (0.7f));
    setColour (juce::TextButton::buttonColourId,     juce::Colour (0xff262b35));
    setColour (juce::ComboBox::backgroundColourId,   juce::Colour (0xff262b35));
}

void AuraLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                        float startAngle, float endAngle, juce::Slider&)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.f);
    const float radius = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto centre = b.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float thick = 4.f;
    const float arcR = radius - thick * 0.5f;

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff2c313c));
    g.strokePath (track, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val;
    val.addCentredArc (centre.x, centre.y, arcR, arcR, 0.f, startAngle, angle, true);
    g.setColour (accent());
    g.strokePath (val, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float bodyR = radius - thick - 4.f;
    g.setColour (juce::Colour (0xff232832));
    g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.f, bodyR * 2.f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -bodyR + 2.f, 3.f, bodyR * 0.45f, 1.5f);
    g.setColour (juce::Colours::white);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));
}

//==============================================================================
void LevelMeter::timerCallback()
{
    dispL = juce::jmax (proc.levelL.load(), dispL * 0.85f);
    dispR = juce::jmax (proc.levelR.load(), dispR * 0.85f);
    repaint();
}

void LevelMeter::drawBar (juce::Graphics& g, juce::Rectangle<float> r, float level)
{
    g.setColour (juce::Colour (0xff232832));
    g.fillRoundedRectangle (r, 3.f);
    const float db  = juce::Decibels::gainToDecibels (level, -60.f);
    const float pos = juce::jmap (juce::jlimit (-60.f, 0.f, db), -60.f, 0.f, 0.f, 1.f);
    auto fill = r.withTrimmedTop (r.getHeight() * (1.f - pos));
    g.setColour (db > -1.f ? juce::Colours::red : db > -9.f ? juce::Colours::orange : AuraLookAndFeel::accent());
    g.fillRoundedRectangle (fill, 3.f);
}

void LevelMeter::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (juce::jmax (8.f, getWidth() * 0.3f), 14.f);
    const float barW = (b.getWidth() - 6.f) * 0.5f;
    drawBar (g, b.removeFromLeft (barW), dispL);
    b.removeFromLeft (6.f);
    drawBar (g, b, dispR);
}

//==============================================================================
AuraDriveEditor::AuraDriveEditor (AuraDriveProcessor& p)
    : AudioProcessorEditor (&p), processor (p), meter (p)
{
    setLookAndFeel (&laf);

    setupKnob (knobs[0], ParamIDs::inGain,    "INPUT");
    setupKnob (knobs[1], ParamIDs::drive,     "DRIVE");
    setupKnob (knobs[2], ParamIDs::cutoff,    "CUTOFF");
    setupKnob (knobs[3], ParamIDs::resonance, "RESONANCE");
    setupKnob (knobs[4], ParamIDs::outGain,   "OUTPUT");
    setupKnob (knobs[5], ParamIDs::delayTime, "DELAY TIME");
    setupKnob (knobs[6], ParamIDs::feedback,  "FEEDBACK");
    setupKnob (knobs[7], ParamIDs::delayMix,  "DELAY LEVEL");
    setupKnob (knobs[8], ParamIDs::mix,       "MIX");

    filterBox.addItemList (processor.apvts.getParameter (ParamIDs::filterType)->getAllValueStrings(), 1);
    addAndMakeVisible (filterBox);
    filterAtt = std::make_unique<ComboAtt> (processor.apvts, ParamIDs::filterType, filterBox);
    filterLabel.setText ("Filter", juce::dontSendNotification);
    filterLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (filterLabel);

    for (auto* b : { &loadButton, &saveButton, &resetButton })
        addAndMakeVisible (b);
    loadButton.onClick  = [this] { loadPreset(); };
    saveButton.onClick  = [this] { savePreset(); };
    resetButton.onClick = [this] { processor.resetToDefaults(); };

    addAndMakeVisible (meter);

    setResizable (true, true);
    setResizeLimits (620, 400, 1200, 760);
    getConstrainer()->setFixedAspectRatio (1.6);
    setSize (720, 450);
}

AuraDriveEditor::~AuraDriveEditor() { setLookAndFeel (nullptr); }

void AuraDriveEditor::setupKnob (Knob& k, const juce::String& id, const juce::String& text)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
    k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                  juce::MathConstants<float>::pi * 2.8f, true);
    k.slider.setPopupDisplayEnabled (true, false, this);
    addAndMakeVisible (k.slider);

    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (juce::Font (juce::FontOptions (12.f, juce::Font::bold)));
    addAndMakeVisible (k.label);

    k.att = std::make_unique<SliderAtt> (processor.apvts, id, k.slider);
}

void AuraDriveEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff15181e));

    for (auto r : { row1, row2 })
    {
        g.setColour (juce::Colour (0xff1c2028));
        g.fillRoundedRectangle (r.toFloat(), 10.f);
    }

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (juce::FontOptions (24.f, juce::Font::bold)));
    g.drawText ("AURA", 16, 12, 70, 36, juce::Justification::centredLeft);
    g.setColour (AuraLookAndFeel::accent());
    g.drawText ("DRIVE", 16 + 62, 12, 90, 36, juce::Justification::centredLeft);
}

void AuraDriveEditor::resized()
{
    auto area = getLocalBounds().reduced (16);
    auto header = area.removeFromTop (44);

    resetButton.setBounds (header.removeFromRight (64).reduced (2));
    saveButton.setBounds  (header.removeFromRight (64).reduced (2));
    loadButton.setBounds  (header.removeFromRight (64).reduced (2));
    header.removeFromRight (12);
    filterBox.setBounds   (header.removeFromRight (120).reduced (2, 6));
    filterLabel.setBounds (header.removeFromRight (50));

    area.removeFromTop (6);
    const int rowH = area.getHeight() / 2;
    row1 = area.removeFromTop (rowH).reduced (0, 3);
    row2 = area.reduced (0, 3);

    auto layoutRow = [] (juce::Rectangle<int> row, int cols)
    {
        std::vector<juce::Rectangle<int>> cells;
        const int w = row.getWidth() / cols;
        for (int i = 0; i < cols; ++i)
            cells.push_back (row.removeFromLeft (w));
        return cells;
    };

    auto place = [] (Knob& k, juce::Rectangle<int> c)
    {
        k.label.setBounds (c.removeFromTop (22));
        k.slider.setBounds (c);
    };

    auto c1 = layoutRow (row1, 5);
    for (int i = 0; i < 5; ++i) place (knobs[(size_t) i], c1[(size_t) i]);

    auto c2 = layoutRow (row2, 5);
    for (int i = 0; i < 4; ++i) place (knobs[(size_t) (5 + i)], c2[(size_t) i]);
    meter.setBounds (c2[4]);
}

//==============================================================================
void AuraDriveEditor::savePreset()
{
    auto dir = AuraDriveProcessor::getPresetDirectory();
    dir.createDirectory();

    chooser = std::make_unique<juce::FileChooser> ("Save AuraDrive preset",
                                                   dir.getChildFile ("Untitled.aurapreset"),
                                                   "*.aurapreset", true, false, this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode
                          | juce::FileBrowserComponent::canSelectFiles
                          | juce::FileBrowserComponent::warnAboutOverwriting,
        [safe = juce::Component::SafePointer<AuraDriveEditor> (this)] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (safe == nullptr || f == juce::File())
                return;
            if (! safe->processor.savePresetToFile (f.withFileExtension ("aurapreset")))
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                        "Save failed", "Could not write the preset file.");
        });
}

void AuraDriveEditor::loadPreset()
{
    auto dir = AuraDriveProcessor::getPresetDirectory();
    dir.createDirectory();

    chooser = std::make_unique<juce::FileChooser> ("Load AuraDrive preset", dir, "*.aurapreset", true, false, this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safe = juce::Component::SafePointer<AuraDriveEditor> (this)] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (safe == nullptr || f == juce::File())
                return;
            if (! safe->processor.loadPresetFromFile (f))
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                        "Load failed", "That is not a valid AuraDrive preset.");
        });
}
