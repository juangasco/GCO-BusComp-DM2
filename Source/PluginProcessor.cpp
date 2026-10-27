#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
const juce::StringArray& BusCompAudioProcessor::ratioNames()
{
    static const juce::StringArray n { "2:1", "4:1", "10:1" };
    return n;
}

const juce::StringArray& BusCompAudioProcessor::attackNames()
{
    static const juce::StringArray n { "F", "2", "3", "4", "5", "S" };
    return n;
}

const juce::StringArray& BusCompAudioProcessor::releaseNames()
{
    static const juce::StringArray n { "F", "2", "3", "S", "Auto" };
    return n;
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout BusCompAudioProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    // Threshold continuo de 0 a 10 (0 = el que menos comprime)
    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "threshold", 5 }, "Threshold",
        NormalisableRange<float> (1.0f, 11.0f, 0.01f), 1.0f,
        AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return String (v, 1); })));

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "ratio", 1 },   "Ratio",   ratioNames(),   0));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "attack", 1 },  "Attack",  attackNames(),  5));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "release", 1 }, "Release", releaseNames(), 0));

    // Makeup continuo de 1 a 11 (1 = sin ganancia)
    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "makeup", 2 }, "Makeup",
        NormalisableRange<float> (1.0f, 11.0f, 0.01f), 1.0f,
        AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return String (v, 1); })));

    // Nivel de entrada: calibra el plugin al nivel con el que se midio el original
    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "input", 1 }, "Input",
        NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));

    // Color: de limpio (0) al color original completo (1)
    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "colour", 1 }, "Colour",
        NormalisableRange<float> (0.0f, 1.0f, 0.01f), 1.0f,
        AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int)
            {
                if (v <= 0.005f) return String ("Clean");
                if (v >= 0.995f) return String ("Original");
                return String (roundToInt (v * 100.0f)) + "%";
            })));

    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "bypass", 1 }, "Bypass", false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "power", 1 }, "Power", true));

    return { p.begin(), p.end() };
}

//==============================================================================
BusCompAudioProcessor::BusCompAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

bool BusCompAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void BusCompAudioProcessor::prepareToPlay (double sampleRate, int)
{
    model.prepare (sampleRate);
    grMeter.store (0.0f);
}

//==============================================================================
void BusCompAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // Power: apagado = el audio pasa sin tocar
    if (apvts.getRawParameterValue ("power")->load() < 0.5f)
    {
        model.reset();
        grMeter.store (0.0f);
        return;
    }

    // Bypass como el del hardware: la senal sigue pasando por el circuito (con su color y ruido)
    // pero el sidechain no actua, asi que no hay compresion.
    model.setSidechainOff (apvts.getRawParameterValue ("bypass")->load() > 0.5f);

    model.setThreshold (apvts.getRawParameterValue ("threshold")->load());
    model.setRatio     (choiceIndex ("ratio"));
    model.setAttack    (choiceIndex ("attack"));
    model.setRelease   (choiceIndex ("release"));
    model.setMakeup    (apvts.getRawParameterValue ("makeup")->load() - 1.0f);
    model.setInputGainDb (apvts.getRawParameterValue ("input")->load());
    model.setColour      (apvts.getRawParameterValue ("colour")->load());

    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    model.process (buffer.getArrayOfWritePointers(), numCh, buffer.getNumSamples());

    grMeter.store (model.getGainReductionDb());
}

//==============================================================================
juce::AudioProcessorEditor* BusCompAudioProcessor::createEditor()
{
    return new BusCompAudioProcessorEditor (*this);
}

void BusCompAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void BusCompAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

// Punto de entrada que JUCE necesita para crear el plugin
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BusCompAudioProcessor();
}
