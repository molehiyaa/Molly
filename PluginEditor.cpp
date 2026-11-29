#include "PluginEditor.h"

//==============================================================================
MollyLookAndFeel::MollyLookAndFeel()
{
    const auto bgDark = juce::Colour (0xff0f1813);
    setColourScheme (juce::LookAndFeel_V4::getMidnightColourScheme());
    setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (0xff090e0b));
    setColour (juce::Label::textColourId,                 juce::Colours::white.withAlpha (0.65f));
    setColour (juce::Slider::textBoxTextColourId,         juce::Colours::white.withAlpha (0.9f));
    setColour (juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId,   juce::Colours::transparentBlack);
    setColour (juce::TextButton::buttonColourId,          juce::Colour (0xff1a2a21));
    setColour (juce::TextButton::textColourOffId,         juce::Colours::white);
    setColour (juce::ComboBox::backgroundColourId,        juce::Colour (0xff1a2a21));
    setColour (juce::ComboBox::outlineColourId,           juce::Colour (0xff2a4034));
    setColour (juce::ComboBox::textColourId,              juce::Colours::white);
    setColour (juce::ComboBox::arrowColourId,             accent());
    setColour (juce::PopupMenu::backgroundColourId,       bgDark);
    setColour (juce::PopupMenu::textColourId,             juce::Colours::white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent().darker (0.5f));
    setColour (juce::PopupMenu::highlightedTextColourId,  juce::Colours::white);
}

void MollyLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, juce::Slider&)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.f);
    const float radius = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto centre = b.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float thick = juce::jmax (3.f, radius * 0.12f);
    const float arcR = radius - thick * 0.5f;

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff22332a));
    g.strokePath (track, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val;
    val.addCentredArc (centre.x, centre.y, arcR, arcR, 0.f, startAngle, angle, true);
    g.setColour (accent());
    g.strokePath (val, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float bodyR = radius - thick - 3.f;
    g.setColour (juce::Colour (0xff17231c));
    g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.f, bodyR * 2.f);
    g.setColour (juce::Colour (0xff2a4034));
    g.drawEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.f, bodyR * 2.f, 1.f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -bodyR + 3.f, 3.f, bodyR * 0.42f, 1.5f);
    g.setColour (juce::Colours::white);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));
}

void MollyLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    auto r = b.getLocalBounds().toFloat();
    const bool on = b.getToggleState();
    const float d = 12.f;
    auto led = juce::Rectangle<float> (r.getX() + 4.f, r.getCentreY() - d * 0.5f, d, d);

    if (on)
    {
        g.setColour (accent().withAlpha (0.25f));
        g.fillEllipse (led.expanded (4.f));
    }
    g.setColour (on ? accent() : juce::Colour (0xff3a4a41));
    g.fillEllipse (led);

    g.setColour (on ? juce::Colours::white : juce::Colours::white.withAlpha (0.55f));
    g.setFont (juce::Font (juce::FontOptions (14.f, juce::Font::bold)));
    g.drawText (b.getButtonText().toUpperCase(), r.withTrimmedLeft (d + 14.f), juce::Justification::centredLeft);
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
    g.setColour (juce::Colour (0xff17231c));
    g.fillRoundedRectangle (r, 3.f);
    const float db  = juce::Decibels::gainToDecibels (level, -60.f);
    const float pos = juce::jmap (juce::jlimit (-60.f, 0.f, db), -60.f, 0.f, 0.f, 1.f);
    auto fill = r.withTrimmedTop (r.getHeight() * (1.f - pos));
    g.setColour (db > -1.f ? juce::Colours::red : db > -9.f ? juce::Colour (0xffe0d035) : MollyLookAndFeel::accent());
    g.fillRoundedRectangle (fill, 3.f);
}

void LevelMeter::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (6.f, 4.f);
    const float barW = (b.getWidth() - 5.f) * 0.5f;
    drawBar (g, b.removeFromLeft (barW), dispL);
    b.removeFromLeft (5.f);
    drawBar (g, b, dispR);
}

//==============================================================================
ModuleCard::ModuleCard (MollyVoxProcessor& p, const ModuleSpec& spec)
    : title (spec.title), hasPower (spec.onId.isNotEmpty())
{
    auto& apvts = p.apvts;

    if (hasPower)
    {
        power.setButtonText (spec.title);
        addAndMakeVisible (power);
        powerAtt = std::make_unique<ButtonAtt> (apvts, spec.onId, power);
        power.onStateChange = [this] { updateDim(); repaint(); };
    }

    for (auto& c : spec.ctrls)
    {
        auto ctl = std::make_unique<Ctl>();
        ctl->label.setText (c.label, juce::dontSendNotification);
        ctl->label.setJustificationType (juce::Justification::centred);
        ctl->label.setFont (juce::Font (juce::FontOptions (11.f, juce::Font::bold)));
        addAndMakeVisible (ctl->label);

        if (c.combo)
        {
            ctl->combo = std::make_unique<juce::ComboBox>();
            ctl->combo->addItemList (apvts.getParameter (c.id)->getAllValueStrings(), 1);
            addAndMakeVisible (*ctl->combo);
            ctl->cAtt = std::make_unique<ComboAtt> (apvts, c.id, *ctl->combo);
        }
        else
        {
            ctl->slider = std::make_unique<juce::Slider>();
            ctl->slider->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            ctl->slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
            ctl->slider->setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                              juce::MathConstants<float>::pi * 2.8f, true);
            addAndMakeVisible (*ctl->slider);
            ctl->sAtt = std::make_unique<SliderAtt> (apvts, c.id, *ctl->slider);
        }
        ctls.push_back (std::move (ctl));
    }

    if (spec.meter)
    {
        meter = std::make_unique<LevelMeter> (p);
        addAndMakeVisible (*meter);
    }
    updateDim();
}

void ModuleCard::updateDim()
{
    const float a = (! hasPower || power.getToggleState()) ? 1.f : 0.45f;
    for (auto& c : ctls)
    {
        c->label.setAlpha (a);
        if (c->slider) c->slider->setAlpha (a);
        if (c->combo)  c->combo->setAlpha (a);
    }
}

void ModuleCard::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (2.f);
    const bool on = ! hasPower || power.getToggleState();
    g.setColour (juce::Colour (0xff0f1813));
    g.fillRoundedRectangle (b, 10.f);
    g.setColour (on ? MollyLookAndFeel::accent().withAlpha (0.5f) : juce::Colour (0xff1f2d25));
    g.drawRoundedRectangle (b, 10.f, 1.2f);

    if (! hasPower)
    {
        g.setColour (juce::Colours::white);
        g.setFont (juce::Font (juce::FontOptions (14.f, juce::Font::bold)));
        g.drawText (title.toUpperCase(), getLocalBounds().reduced (14, 8).removeFromTop (24), juce::Justification::centredLeft);
    }
}

void ModuleCard::resized()
{
    auto area = getLocalBounds().reduced (8);
    auto head = area.removeFromTop (26);
    if (hasPower) power.setBounds (head);

    if (meter != nullptr)
        meter->setBounds (area.removeFromRight (44));

    const int n = (int) ctls.size();
    if (n == 0) return;

    const int cols = juce::jmin (n, 3);
    const int rows = (n + cols - 1) / cols;
    const int cw = area.getWidth() / cols, ch = area.getHeight() / rows;

    for (int i = 0; i < n; ++i)
    {
        auto cell = juce::Rectangle<int> (area.getX() + (i % cols) * cw, area.getY() + (i / cols) * ch, cw, ch);
        auto& c = *ctls[(size_t) i];
        c.label.setBounds (cell.removeFromTop (16));
        if (c.slider) c.slider->setBounds (cell);
        if (c.combo)  c.combo->setBounds (cell.withSizeKeepingCentre (juce::jmax (40, cw - 12), 26));
    }
}

//==============================================================================
static std::vector<ModuleSpec> makeSpecs()
{
    return {
        { "Tune",   PID::tuneOn,   { { PID::tuneKey, "KEY", true }, { PID::tuneScale, "SCALE", true },
                                     { PID::tuneSpeed, "SPEED", false }, { PID::tuneAmount, "AMOUNT", false } } },
        { "Gate",   PID::gateOn,   { { PID::gateThresh, "THRESH", false }, { PID::gateRelease, "RELEASE", false } } },
        { "EQ",     PID::eqOn,     { { PID::eqHpf, "LOW CUT", false }, { PID::eqLow, "LOW", false }, { PID::eqMid, "MID", false },
                                     { PID::eqMidF, "MID FREQ", false }, { PID::eqHigh, "AIR", false } } },
        { "Comp",   PID::compOn,   { { PID::compThresh, "THRESH", false }, { PID::compRatio, "RATIO", false }, { PID::compAttack, "ATTACK", false },
                                     { PID::compRelease, "RELEASE", false }, { PID::compMakeup, "GAIN", false } } },
        { "De-ess", PID::deessOn,  { { PID::deessFreq, "FREQ", false }, { PID::deessAmount, "AMOUNT", false } } },
        { "Drive",  PID::driveOn,  { { PID::driveAmount, "DRIVE", false }, { PID::driveMix, "MIX", false } } },
        { "Double", PID::doubleOn, { { PID::doubleAmount, "AMOUNT", false }, { PID::doubleTime, "TIME", false } } },
        { "Chorus", PID::chorusOn, { { PID::chorusRate, "RATE", false }, { PID::chorusDepth, "DEPTH", false }, { PID::chorusMix, "MIX", false } } },
        { "Delay",  PID::delayOn,  { { PID::delayDiv, "TIME", true }, { PID::delayFb, "FEEDBACK", false }, { PID::delayMix, "MIX", false } } },
        { "Verb",   PID::verbOn,   { { PID::verbSize, "SIZE", false }, { PID::verbDamp, "DAMP", false }, { PID::verbMix, "MIX", false } } },
        { "Limit",  PID::limitOn,  { { PID::limitCeil, "CEILING", false } } },
        { "Master", {},            { { PID::inGain, "INPUT", false }, { PID::outGain, "OUTPUT", false } }, true },
    };
}

//==============================================================================
MollyVoxEditor::MollyVoxEditor (MollyVoxProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&laf);

    for (auto& spec : makeSpecs())
    {
        cards.push_back (std::make_unique<ModuleCard> (processor, spec));
        addAndMakeVisible (*cards.back());
    }

    for (int i = 0; i < MollyVoxProcessor::getNumFactoryPresets(); ++i)
        presetBox.addItem (MollyVoxProcessor::getFactoryPresetName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("Presets");
    presetBox.onChange = [this] { processor.applyFactoryPreset (presetBox.getSelectedId() - 1); };
    addAndMakeVisible (presetBox);

    addAndMakeVisible (saveButton);
    addAndMakeVisible (loadButton);
    saveButton.onClick = [this] { savePreset(); };
    loadButton.onClick = [this] { loadPreset(); };

    setResizable (true, true);
    setResizeLimits (820, 560, 1500, 1000);
    setSize (980, 660);
}

MollyVoxEditor::~MollyVoxEditor() { setLookAndFeel (nullptr); }

void MollyVoxEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff090e0b));
    g.setGradientFill (juce::ColourGradient (MollyLookAndFeel::accent().withAlpha (0.12f), (float) getWidth() * 0.5f, 0.f,
                                             juce::Colours::transparentBlack, (float) getWidth() * 0.5f, 220.f, true));
    g.fillRect (getLocalBounds().removeFromTop (240));

    g.setFont (juce::Font (juce::FontOptions (28.f, juce::Font::bold)));
    g.setColour (MollyLookAndFeel::accent());
    g.drawText ("MOLLY", 18, 10, 120, 40, juce::Justification::centredLeft);
    g.setColour (juce::Colours::white.withAlpha (0.4f));
    g.setFont (juce::Font (juce::FontOptions (12.f, juce::Font::bold)));
    g.drawText ("VOCAL CHAIN", 18 + 124, 10, 120, 40, juce::Justification::centredLeft);
}

void MollyVoxEditor::resized()
{
    auto area = getLocalBounds().reduced (12);
    auto header = area.removeFromTop (48);

    loadButton.setBounds (header.removeFromRight (64).reduced (2, 8));
    saveButton.setBounds (header.removeFromRight (64).reduced (2, 8));
    presetBox.setBounds  (header.removeFromRight (170).reduced (2, 8));

    area.removeFromTop (4);
    const int cols = 4, rows = 3;
    const int cw = area.getWidth() / cols, ch = area.getHeight() / rows;
    for (size_t i = 0; i < cards.size(); ++i)
        cards[i]->setBounds (area.getX() + (int) (i % cols) * cw, area.getY() + (int) (i / cols) * ch, cw, ch);
}

void MollyVoxEditor::savePreset()
{
    auto dir = MollyVoxProcessor::getPresetDirectory();
    dir.createDirectory();

    chooser = std::make_unique<juce::FileChooser> ("Save Molly preset", dir.getChildFile ("Untitled.mollypreset"),
                                                   "*.mollypreset", true, false, this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode
                          | juce::FileBrowserComponent::canSelectFiles
                          | juce::FileBrowserComponent::warnAboutOverwriting,
        [safe = juce::Component::SafePointer<MollyVoxEditor> (this)] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (safe == nullptr || f == juce::File())
                return;
            if (! safe->processor.savePresetToFile (f.withFileExtension ("mollypreset")))
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                        "Save failed", "Could not write the preset file.");
        });
}

void MollyVoxEditor::loadPreset()
{
    auto dir = MollyVoxProcessor::getPresetDirectory();
    dir.createDirectory();

    chooser = std::make_unique<juce::FileChooser> ("Load Molly preset", dir, "*.mollypreset", true, false, this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safe = juce::Component::SafePointer<MollyVoxEditor> (this)] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (safe == nullptr || f == juce::File())
                return;
            if (! safe->processor.loadPresetFromFile (f))
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                        "Load failed", "That is not a valid Molly preset.");
        });
}
