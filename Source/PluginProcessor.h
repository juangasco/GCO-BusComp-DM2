#pragma once

#include <JuceHeader.h>
#include "GyrafModel.h"

class BusCompAudioProcessor : public juce::AudioProcessor
{
public:
    BusCompAudioProcessor();
    ~BusCompAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Reduccion de ganancia actual en dB (positivo). La lee el medidor de la interfaz.
    std::atomic<float> grMeter { 0.0f };

    // Textos de cada posicion (los usa tambien la interfaz)
    static const juce::StringArray& ratioNames();
    static const juce::StringArray& attackNames();
    static const juce::StringArray& releaseNames();

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    int choiceIndex (const char* id) const
    {
        return juce::roundToInt (apvts.getRawParameterValue (id)->load());
    }

    Gyraf::Model model;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BusCompAudioProcessor)
};
