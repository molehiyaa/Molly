#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout MollyVoxProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto addF = [&] (const String& id, const String& name, float lo, float hi, float def, float skew, const String& unit)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
                        NormalisableRange<float> (lo, hi, 0.01f, skew), def,
                        AudioParameterFloatAttributes().withLabel (unit)));
    };
    auto addB = [&] (const String& id, const String& name, bool def)
    {
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
    };
    auto addC = [&] (const String& id, const String& name, const StringArray& items, int def)
    {
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def));
    };

    addF (PID::inGain,  "Input",  -24.f, 24.f, 0.f, 1.f, "dB");
    addF (PID::outGain, "Output", -24.f, 12.f, 0.f, 1.f, "dB");

    addB (PID::tuneOn, "Tune On", false);
    addC (PID::tuneKey, "Tune Key", { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0);
    addC (PID::tuneScale, "Tune Scale", { "Chromatic", "Major", "Minor" }, 0);
    addF (PID::tuneSpeed, "Tune Speed", 0.f, 400.f, 20.f, 0.5f, "ms");
    addF (PID::tuneAmount, "Tune Amount", 0.f, 100.f, 100.f, 1.f, "%");

    addB (PID::gateOn, "Gate On", false);
    addF (PID::gateThresh, "Gate Threshold", -80.f, 0.f, -55.f, 1.f, "dB");
    addF (PID::gateRelease, "Gate Release", 10.f, 500.f, 120.f, 0.5f, "ms");

    addB (PID::eqOn, "EQ On", false);
    addF (PID::eqHpf, "EQ Low Cut", 20.f, 400.f, 80.f, 0.5f, "Hz");
    addF (PID::eqLow, "EQ Low", -12.f, 12.f, 0.f, 1.f, "dB");
    addF (PID::eqMid, "EQ Mid", -12.f, 12.f, 0.f, 1.f, "dB");
    addF (PID::eqMidF, "EQ Mid Freq", 300.f, 6000.f, 1500.f, 0.5f, "Hz");
    addF (PID::eqHigh, "EQ Air", -12.f, 12.f, 0.f, 1.f, "dB");

    addB (PID::compOn, "Comp On", false);
    addF (PID::compThresh, "Comp Threshold", -40.f, 0.f, -18.f, 1.f, "dB");
    addF (PID::compRatio, "Comp Ratio", 1.f, 20.f, 3.f, 0.5f, ":1");
    addF (PID::compAttack, "Comp Attack", 0.1f, 80.f, 8.f, 0.4f, "ms");
    addF (PID::compRelease, "Comp Release", 20.f, 800.f, 120.f, 0.5f, "ms");
    addF (PID::compMakeup, "Comp Gain", 0.f, 24.f, 3.f, 1.f, "dB");

    addB (PID::deessOn, "De-ess On", false);
    addF (PID::deessFreq, "De-ess Freq", 4000.f, 10000.f, 7000.f, 1.f, "Hz");
    addF (PID::deessAmount, "De-ess Amount", 0.f, 100.f, 40.f, 1.f, "%");

    addB (PID::driveOn, "Drive On", false);
    addF (PID::driveAmount, "Drive", 0.f, 24.f, 6.f, 1.f, "dB");
    addF (PID::driveMix, "Drive Mix", 0.f, 100.f, 50.f, 1.f, "%");

    addB (PID::doubleOn, "Double On", false);
    addF (PID::doubleAmount, "Double Amount", 0.f, 100.f, 50.f, 1.f, "%");
    addF (PID::doubleTime, "Double Time", 10.f, 45.f, 22.f, 1.f, "ms");

    addB (PID::chorusOn, "Chorus On", false);
    addF (PID::chorusRate, "Chorus Rate", 0.1f, 5.f, 0.8f, 0.5f, "Hz");
    addF (PID::chorusDepth, "Chorus Depth", 0.f, 100.f, 40.f, 1.f, "%");
    addF (PID::chorusMix, "Chorus Mix", 0.f, 100.f, 30.f, 1.f, "%");

    addB (PID::delayOn, "Delay On", false);
    addC (PID::delayDiv, "Delay Time", { "1/4", "1/8", "1/8 dotted", "1/16" }, 1);
    addF (PID::delayFb, "Delay Feedback", 0.f, 90.f, 35.f, 1.f, "%");
    addF (PID::delayMix, "Delay Mix", 0.f, 100.f, 25.f, 1.f, "%");

    addB (PID::verbOn, "Verb On", false);
    addF (PID::verbSize, "Verb Size", 0.f, 100.f, 50.f, 1.f, "%");
    addF (PID::verbDamp, "Verb Damp", 0.f, 100.f, 50.f, 1.f, "%");
    addF (PID::verbMix, "Verb Mix", 0.f, 100.f, 20.f, 1.f, "%");

    addB (PID::limitOn, "Limit On", true);
    addF (PID::limitCeil, "Limit Ceiling", -12.f, 0.f, -1.f, 1.f, "dB");

    return layout;
}

MollyVoxProcessor::MollyVoxProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

bool MollyVoxProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void MollyVoxProcessor::prepareToPlay (double sampleRate, int)
{
    chain.prepare (sampleRate);
    setLatencySamples (chain.latencySamples());
}

void MollyVoxProcessor::readSettings()
{
    auto f = [this] (const juce::String& id) { return apvts.getRawParameterValue (id)->load(); };
    auto b = [&] (const juce::String& id) { return f (id) > 0.5f; };
    auto c = [&] (const juce::String& id) { return (int) std::lround (f (id)); };

    auto& s = settings;
    s.inGainDb = f (PID::inGain);  s.outGainDb = f (PID::outGain);

    s.tuneOn = b (PID::tuneOn);  s.tuneKey = c (PID::tuneKey);  s.tuneScale = c (PID::tuneScale);
    s.tuneSpeedMs = f (PID::tuneSpeed);  s.tuneAmount = f (PID::tuneAmount);

    s.gateOn = b (PID::gateOn);  s.gateThreshDb = f (PID::gateThresh);  s.gateRelMs = f (PID::gateRelease);

    s.eqOn = b (PID::eqOn);  s.eqHpf = f (PID::eqHpf);  s.eqLow = f (PID::eqLow);
    s.eqMid = f (PID::eqMid);  s.eqMidF = f (PID::eqMidF);  s.eqHigh = f (PID::eqHigh);

    s.compOn = b (PID::compOn);  s.compThresh = f (PID::compThresh);  s.compRatio = f (PID::compRatio);
    s.compAtkMs = f (PID::compAttack);  s.compRelMs = f (PID::compRelease);  s.compMakeup = f (PID::compMakeup);

    s.deessOn = b (PID::deessOn);  s.deessFreq = f (PID::deessFreq);  s.deessAmount = f (PID::deessAmount);

    s.driveOn = b (PID::driveOn);  s.driveDb = f (PID::driveAmount);  s.driveMix = f (PID::driveMix);

    s.doubleOn = b (PID::doubleOn);  s.doubleAmount = f (PID::doubleAmount);  s.doubleTimeMs = f (PID::doubleTime);

    s.chorusOn = b (PID::chorusOn);  s.chorusRate = f (PID::chorusRate);
    s.chorusDepth = f (PID::chorusDepth);  s.chorusMix = f (PID::chorusMix);

    s.delayOn = b (PID::delayOn);  s.delayDiv = c (PID::delayDiv);  s.delayFb = f (PID::delayFb);  s.delayMix = f (PID::delayMix);

    s.verbOn = b (PID::verbOn);  s.verbSize = f (PID::verbSize);  s.verbDamp = f (PID::verbDamp);  s.verbMix = f (PID::verbMix);

    s.limitOn = b (PID::limitOn);  s.limitCeilDb = f (PID::limitCeil);
}

void MollyVoxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, n);

    if (buffer.getNumChannels() < 2 || n == 0)
        return;

    readSettings();

    double bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto hostBpm = pos->getBpm())
                bpm = *hostBpm;

    chain.process (buffer.getWritePointer (0), buffer.getWritePointer (1), n, settings, bpm);

    levelL.store (buffer.getMagnitude (0, 0, n));
    levelR.store (buffer.getMagnitude (1, 0, n));
}

juce::AudioProcessorEditor* MollyVoxProcessor::createEditor() { return new MollyVoxEditor (*this); }

//==============================================================================
void MollyVoxProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void MollyVoxProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::File MollyVoxProcessor::getPresetDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("Molly").getChildFile ("Presets");
}

bool MollyVoxProcessor::savePresetToFile (const juce::File& file)
{
    if (auto xml = apvts.copyState().createXml())
    {
        file.getParentDirectory().createDirectory();
        return xml->writeTo (file);
    }
    return false;
}

bool MollyVoxProcessor::loadPresetFromFile (const juce::File& file)
{
    if (auto xml = juce::parseXML (file))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            return true;
        }
    return false;
}

void MollyVoxProcessor::resetToDefaults()
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            rp->beginChangeGesture();
            rp->setValueNotifyingHost (rp->getDefaultValue());
            rp->endChangeGesture();
        }
}

//==============================================================================
namespace
{
    using PV = std::vector<std::pair<juce::String, float>>;

    const char* const kPresetNames[] = { "Init", "Clean Vocal", "Trap Tune", "Wide & Dreamy", "Dark Hall", "Radio" };

    PV presetValues (int i)
    {
        switch (i)
        {
            case 1: return { { PID::gateOn, 1 }, { PID::eqOn, 1 }, { PID::eqHpf, 90 }, { PID::eqMid, 2 }, { PID::eqMidF, 3000 }, { PID::eqHigh, 3 },
                             { PID::compOn, 1 }, { PID::compThresh, -20 }, { PID::compRatio, 3 }, { PID::compMakeup, 4 },
                             { PID::deessOn, 1 }, { PID::verbOn, 1 }, { PID::verbSize, 40 }, { PID::verbMix, 12 } };
            case 2: return { { PID::tuneOn, 1 }, { PID::tuneSpeed, 0 }, { PID::tuneAmount, 100 },
                             { PID::compOn, 1 }, { PID::compRatio, 4 }, { PID::compThresh, -22 }, { PID::compMakeup, 5 },
                             { PID::driveOn, 1 }, { PID::driveAmount, 6 }, { PID::driveMix, 30 },
                             { PID::doubleOn, 1 }, { PID::doubleAmount, 40 },
                             { PID::delayOn, 1 }, { PID::delayDiv, 1 }, { PID::delayFb, 30 }, { PID::delayMix, 20 },
                             { PID::verbOn, 1 }, { PID::verbMix, 22 } };
            case 3: return { { PID::eqOn, 1 }, { PID::eqHigh, 4 }, { PID::chorusOn, 1 }, { PID::chorusMix, 35 },
                             { PID::doubleOn, 1 }, { PID::doubleAmount, 60 },
                             { PID::delayOn, 1 }, { PID::delayDiv, 0 }, { PID::delayFb, 45 }, { PID::delayMix, 30 },
                             { PID::verbOn, 1 }, { PID::verbSize, 80 }, { PID::verbMix, 35 } };
            case 4: return { { PID::eqOn, 1 }, { PID::eqLow, 3 }, { PID::eqHigh, -4 }, { PID::compOn, 1 },
                             { PID::verbOn, 1 }, { PID::verbSize, 85 }, { PID::verbDamp, 70 }, { PID::verbMix, 40 } };
            case 5: return { { PID::eqOn, 1 }, { PID::eqHpf, 300 }, { PID::eqLow, -6 }, { PID::eqMid, 6 }, { PID::eqMidF, 1800 }, { PID::eqHigh, -3 },
                             { PID::compOn, 1 }, { PID::compRatio, 6 }, { PID::driveOn, 1 }, { PID::driveAmount, 12 }, { PID::driveMix, 60 } };
            default: return {};
        }
    }
}

int MollyVoxProcessor::getNumFactoryPresets() { return (int) (sizeof (kPresetNames) / sizeof (kPresetNames[0])); }
juce::String MollyVoxProcessor::getFactoryPresetName (int index) { return kPresetNames[juce::jlimit (0, getNumFactoryPresets() - 1, index)]; }

void MollyVoxProcessor::applyFactoryPreset (int index)
{
    resetToDefaults();
    for (auto& kv : presetValues (index))
        if (auto* p = apvts.getParameter (kv.first))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (kv.second));
            p->endChangeGesture();
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MollyVoxProcessor(); }
