#pragma once
#include <JuceHeader.h>
#include "Parameters.h"
#include "VocalDSP.h"

class MollyVoxProcessor : public juce::AudioProcessor
{
public:
    MollyVoxProcessor();
    ~MollyVoxProcessor() override = default;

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
    double getTailLengthSeconds() const override { return 6.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Presets
    bool savePresetToFile (const juce::File& file);
    bool loadPresetFromFile (const juce::File& file);
    void resetToDefaults();
    static int getNumFactoryPresets();
    static juce::String getFactoryPresetName (int index);
    void applyFactoryPreset (int index);
    static juce::File getPresetDirectory();

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> levelL { 0.f }, levelR { 0.f };

    // live data for the animated GUI (written on the audio thread, read by the editor)
    std::atomic<float> visTuneMidi { 0.f }, visTuneTarget { 0.f }, visGr { 0.f }, visRiser { 0.f }, visStutter { 0.f };
    std::array<std::atomic<float>, 256> scope {};
    std::atomic<int> scopePos { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void readSettings();

    mv::Chain chain;
    mv::Settings settings;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MollyVoxProcessor)
};
