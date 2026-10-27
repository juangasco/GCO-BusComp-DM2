#pragma once

#include <JuceHeader.h>
#include "GyrafModel.h"

// GCO BusComp DM: modo Stereo (un sidechain enlazado) o Dual Mono (dos compresores independientes, A = izquierdo, B = derecho)
class BusCompDMAudioProcessor : public juce::AudioProcessor
{
public:
    BusCompDMAudioProcessor();
    ~BusCompDMAudioProcessor() override = default;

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

    // Reduccion de ganancia actual en dB (positivo) de cada canal; la leen los medidores
    std::atomic<float> grMeter[2] { 0.0f, 0.0f };

    // Escala de la ventana (se guarda con el proyecto)
    std::atomic<float> uiScale { 1.0f };

    static const juce::StringArray& ratioNames();
    static const juce::StringArray& attackNames();
    static const juce::StringArray& releaseNames();

    // Prefijo de los parametros: "" para el canal A, "b_" para el canal B
    static juce::String pid (int ch, const char* name) { return (ch == 0 ? juce::String() : juce::String ("b_")) + name; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    float value (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }

    void saveDry (const juce::AudioBuffer<float>&, int numCh, int n, int firstCh, int srcCtl);
    void applyMix (juce::AudioBuffer<float>&, int numCh, int n, int);
    void mixOneChannel (juce::AudioBuffer<float>&, int ch, int n, bool advance);
    void applyWetGain (juce::AudioBuffer<float>&, int ch, int n, int srcCtl);
    float wetPrev[2] { 1.0f, 1.0f };

    Gyraf::Model model[2];
    bool wasDual = false;

    juce::AudioBuffer<float> dryBuf;
    juce::SmoothedValue<float> mixSmooth;
    float dryGain[2] { 1.0f, 1.0f };
    std::vector<float> mixRamp;
    int mixRampSize = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BusCompDMAudioProcessor)
};
