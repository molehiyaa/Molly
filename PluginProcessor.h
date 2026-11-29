#pragma once
#include <JuceHeader.h>
#include "Parameters.h"

/*  AuraDrive: stereo effect
    Input gain -> 2x-oversampled tanh saturation -> TPT state-variable filter
    -> stereo feedback delay -> dry/wet mix -> output gain                       */
class AuraDriveProcessor : public juce::AudioProcessor
{
public:
    AuraDriveProcessor();
    ~AuraDriveProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi()  const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Preset file I/O (message thread only)
    bool savePresetToFile (const juce::File& file);
    bool loadPresetFromFile (const juce::File& file);
    void resetToDefaults();
    static juce::File getPresetDirectory();

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> levelL { 0.f }, levelR { 0.f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::atomic<float> *inGainP, *driveP, *filterTypeP, *cutoffP, *resP,
                       *delayTimeP, *feedbackP, *delayMixP, *outGainP, *mixP;

    juce::dsp::Oversampling<float> oversampling { 2, 1,
        juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true };
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delay { 48000 };
    juce::dsp::DryWetMixer<float> mixer;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> cutoffSm;
    juce::SmoothedValue<float> delayTimeSm;
    float prevIn = 1.f, prevDrive = 1.f, prevComp = 1.f, prevOut = 1.f;
    float fbLowpass[2] { 0.f, 0.f };
    double sr = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AuraDriveProcessor)
};
