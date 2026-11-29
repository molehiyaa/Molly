#include "PluginProcessor.h"
#include "PluginEditor.h"

using Decibels = juce::Decibels;

juce::AudioProcessorValueTreeState::ParameterLayout AuraDriveProcessor::createLayout()
{
    using APF = juce::AudioParameterFloat;
    using Attr = juce::AudioParameterFloatAttributes;
    juce::AudioProcessorValueTreeState::ParameterLayout l;

    const juce::NormalisableRange<float> dbRange { -24.f, 24.f, 0.1f };

    l.add (std::make_unique<APF> (juce::ParameterID { ParamIDs::inGain, 1 }, "Input", dbRange, 0.f, Attr().withLabel ("dB")));
    l.add (std::make_unique<APF> (juce::ParameterID { ParamIDs::drive, 1 }, "Drive",
                                  juce::NormalisableRange<float> { 0.f, 24.f, 0.1f }, 6.f, Attr().withLabel ("dB")));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ParamIDs::filterType, 1 }, "Filter Type",
                                  juce::StringArray { "Low-pass", "Band-pass", "High-pass" }, 0));
    l.add (std::make_unique<APF> (juce::ParameterID { ParamIDs::cutoff, 1 }, "Cutoff",
                                  juce::NormalisableRange<float> { 20.f, 20000.f, 0.01f, 0.3f }, 18000.f, Attr().withLabel ("Hz")));
    l.add (std::make_unique<APF> (juce::ParameterID { ParamIDs::resonance, 1 }, "Resonance",
                                  juce::NormalisableRange<float> { 0.1f, 10.f, 0.01f, 0.5f }, 0.707f));
    l.add (std::make_unique<APF> (juce::ParameterID { ParamIDs::delayTime, 1 }, "Delay Time",
                                  juce::NormalisableRange<float> { 1.f, 1000.f, 0.1f, 0.5f }, 350.f, Attr().withLabel ("ms")));
    l.add (std::make_unique<APF> (juce::ParameterID { ParamIDs::feedback, 1 }, "Feedback",
                                  juce::NormalisableRange<float> { 0.f, 95.f, 0.1f }, 35.f, Attr().withLabel ("%")));
    l.add (std::make_unique<APF> (juce::ParameterID { ParamIDs::delayMix, 1 }, "Delay Level",
                                  juce::NormalisableRange<float> { 0.f, 100.f, 0.1f }, 0.f, Attr().withLabel ("%")));
    l.add (std::make_unique<APF> (juce::ParameterID { ParamIDs::outGain, 1 }, "Output", dbRange, 0.f, Attr().withLabel ("dB")));
    l.add (std::make_unique<APF> (juce::ParameterID { ParamIDs::mix, 1 }, "Mix",
                                  juce::NormalisableRange<float> { 0.f, 100.f, 0.1f }, 100.f, Attr().withLabel ("%")));
    return l;
}

AuraDriveProcessor::AuraDriveProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    inGainP     = apvts.getRawParameterValue (ParamIDs::inGain);
    driveP      = apvts.getRawParameterValue (ParamIDs::drive);
    filterTypeP = apvts.getRawParameterValue (ParamIDs::filterType);
    cutoffP     = apvts.getRawParameterValue (ParamIDs::cutoff);
    resP        = apvts.getRawParameterValue (ParamIDs::resonance);
    delayTimeP  = apvts.getRawParameterValue (ParamIDs::delayTime);
    feedbackP   = apvts.getRawParameterValue (ParamIDs::feedback);
    delayMixP   = apvts.getRawParameterValue (ParamIDs::delayMix);
    outGainP    = apvts.getRawParameterValue (ParamIDs::outGain);
    mixP        = apvts.getRawParameterValue (ParamIDs::mix);
}

bool AuraDriveProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void AuraDriveProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };

    oversampling.initProcessing ((size_t) samplesPerBlock);
    oversampling.reset();
    const int latency = juce::roundToInt (oversampling.getLatencyInSamples());
    setLatencySamples (latency);

    filter.prepare (spec);
    filter.reset();

    delay.setMaximumDelayInSamples (juce::roundToInt (sampleRate * 1.05));
    delay.prepare (spec);
    delay.reset();
    fbLowpass[0] = fbLowpass[1] = 0.f;

    mixer.prepare (spec);
    mixer.setWetLatency ((float) latency);
    mixer.setMixingRule (juce::dsp::DryWetMixingRule::balanced);
    mixer.setWetMixProportion (mixP->load() * 0.01f);
    mixer.reset();

    cutoffSm.reset (sampleRate, 0.03);
    cutoffSm.setCurrentAndTargetValue (cutoffP->load());
    delayTimeSm.reset (sampleRate, 0.08);
    delayTimeSm.setCurrentAndTargetValue (delayTimeP->load());

    const float drv = Decibels::decibelsToGain (driveP->load());
    prevIn    = Decibels::decibelsToGain (inGainP->load());
    prevDrive = drv;
    prevComp  = 1.f / std::sqrt (drv);
    prevOut   = Decibels::decibelsToGain (outGainP->load());
}

void AuraDriveProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, n);

    if (buffer.getNumChannels() < 2 || n == 0)
        return;

    juce::dsp::AudioBlock<float> block (buffer);

    // ---- parameters ----
    const float inG    = Decibels::decibelsToGain (inGainP->load());
    const float drvG   = Decibels::decibelsToGain (driveP->load());
    const float compG  = 1.f / std::sqrt (drvG);
    const float outG   = Decibels::decibelsToGain (outGainP->load());
    const float fb     = feedbackP->load() * 0.01f;
    const float dlyLvl = delayMixP->load() * 0.01f;

    cutoffSm.setTargetValue (cutoffP->load());
    delayTimeSm.setTargetValue (delayTimeP->load());
    mixer.setWetMixProportion (mixP->load() * 0.01f);

    switch ((int) filterTypeP->load())
    {
        case 1:  filter.setType (juce::dsp::StateVariableTPTFilterType::bandpass); break;
        case 2:  filter.setType (juce::dsp::StateVariableTPTFilterType::highpass); break;
        default: filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);  break;
    }
    filter.setResonance (resP->load());

    // ---- dry copy (before any processing) ----
    mixer.pushDrySamples (juce::dsp::AudioBlock<const float> (block));

    // ---- input gain + drive ----
    buffer.applyGainRamp (0, n, prevIn, inG);
    buffer.applyGainRamp (0, n, prevDrive, drvG);
    prevIn = inG;
    prevDrive = drvG;

    // ---- oversampled saturation ----
    {
        auto osBlock = oversampling.processSamplesUp (block);
        for (size_t ch = 0; ch < osBlock.getNumChannels(); ++ch)
        {
            auto* d = osBlock.getChannelPointer (ch);
            for (size_t i = 0; i < osBlock.getNumSamples(); ++i)
                d[i] = std::tanh (d[i]);
        }
        oversampling.processSamplesDown (block);
    }
    buffer.applyGainRamp (0, n, prevComp, compG);
    prevComp = compG;

    // ---- filter (cutoff smoothed in 32-sample chunks) ----
    constexpr int chunk = 32;
    for (int start = 0; start < n; start += chunk)
    {
        const int len = juce::jmin (chunk, n - start);
        filter.setCutoffFrequency (juce::jlimit (20.f, (float) (sr * 0.45), cutoffSm.skip (len)));
        auto sub = block.getSubBlock ((size_t) start, (size_t) len);
        filter.process (juce::dsp::ProcessContextReplacing<float> (sub));
    }

    // ---- stereo feedback delay (with damping in the loop) ----
    const float damp = 1.f - std::exp (-juce::MathConstants<float>::twoPi * 6000.f / (float) sr);
    for (int i = 0; i < n; ++i)
    {
        const float dSamples = juce::jlimit (1.f, (float) (sr * 1.0), delayTimeSm.getNextValue() * 0.001f * (float) sr);
        for (int ch = 0; ch < 2; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            const float in = data[i];
            const float delayed = delay.popSample (ch, dSamples, true);
            fbLowpass[ch] += damp * (delayed - fbLowpass[ch]);
            delay.pushSample (ch, juce::jlimit (-4.f, 4.f, in + fbLowpass[ch] * fb));
            data[i] = in + delayed * dlyLvl;
        }
    }

    // ---- dry/wet + output ----
    mixer.mixWetSamples (block);
    buffer.applyGainRamp (0, n, prevOut, outG);
    prevOut = outG;

    levelL.store (buffer.getMagnitude (0, 0, n));
    levelR.store (buffer.getMagnitude (1, 0, n));
}

juce::AudioProcessorEditor* AuraDriveProcessor::createEditor() { return new AuraDriveEditor (*this); }

void AuraDriveProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void AuraDriveProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::File AuraDriveProcessor::getPresetDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("AuraDrive").getChildFile ("Presets");
}

bool AuraDriveProcessor::savePresetToFile (const juce::File& file)
{
    if (auto xml = apvts.copyState().createXml())
    {
        file.getParentDirectory().createDirectory();
        return xml->writeTo (file);
    }
    return false;
}

bool AuraDriveProcessor::loadPresetFromFile (const juce::File& file)
{
    if (auto xml = juce::parseXML (file))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            return true;
        }
    return false;
}

void AuraDriveProcessor::resetToDefaults()
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            rp->beginChangeGesture();
            rp->setValueNotifyingHost (rp->getDefaultValue());
            rp->endChangeGesture();
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AuraDriveProcessor(); }
