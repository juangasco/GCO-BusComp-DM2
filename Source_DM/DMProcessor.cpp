#include "DMProcessor.h"
#include "DMEditor.h"

//==============================================================================
const juce::StringArray& BusCompDMAudioProcessor::ratioNames()
{
    static const juce::StringArray n { "2:1", "4:1", "10:1" };
    return n;
}

const juce::StringArray& BusCompDMAudioProcessor::attackNames()
{
    static const juce::StringArray n { "F", "2", "3", "4", "5", "S" };
    return n;
}

const juce::StringArray& BusCompDMAudioProcessor::releaseNames()
{
    static const juce::StringArray n { "F", "2", "3", "S", "Auto" };
    return n;
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout BusCompDMAudioProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto oneDecimal = [] (float v, int) { return String (v, 1); };

    for (int ch = 0; ch < 2; ++ch)
    {
        const String tag = ch == 0 ? " A" : " B";

        p.push_back (std::make_unique<AudioParameterFloat> (
            ParameterID { pid (ch, "threshold"), 5 }, "Threshold" + tag,
            NormalisableRange<float> (1.0f, 11.0f, 0.01f), 1.0f,
            AudioParameterFloatAttributes().withStringFromValueFunction (oneDecimal)));

        p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { pid (ch, "ratio"), 1 },   "Ratio" + tag,   ratioNames(),   1));
        p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { pid (ch, "attack"), 1 },  "Attack" + tag,  attackNames(),  5));
        p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { pid (ch, "release"), 1 }, "Release" + tag, releaseNames(), 0));

        // Output: 0 dB en el centro. Positivo = makeup del original (con su ruido); negativo = atenua la senal comprimida
        p.push_back (std::make_unique<AudioParameterFloat> (
            ParameterID { pid (ch, "output"), 1 }, "Output" + tag,
            NormalisableRange<float> (-15.0f, 15.0f, 0.1f), 0.0f,
            AudioParameterFloatAttributes().withLabel ("dB")));

        p.push_back (std::make_unique<AudioParameterFloat> (
            ParameterID { pid (ch, "input"), 1 }, "Input" + tag,
            NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f,
            AudioParameterFloatAttributes().withLabel ("dB")));

        p.push_back (std::make_unique<AudioParameterBool> (ParameterID { pid (ch, "bypass"), 1 }, "Bypass" + tag, false));


    }

    // Color: comun a los dos canales. 0 = clean (sin distorsion ni ruido), 1 = original (como el hardware)
    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "colour", 3 }, "Colour",
        NormalisableRange<float> (0.0f, 1.0f, 0.01f), 1.0f,
        AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int)
            {
                if (v <= 0.005f) return String ("Clean");
                if (v >= 0.995f) return String ("Original");
                return String (roundToInt (v * 100.0f)) + "%";
            })));

    // Dry/Wet: comun a los dos canales (compresion paralela). 100 % = solo la senal comprimida
    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "mix", 1 }, "Dry/Wet",
        NormalisableRange<float> (0.0f, 1.0f, 0.01f), 1.0f,
        AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; })));

    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "power", 1 }, "Power", true));

    // Modo: apagado = Stereo (la senal estereo pasa por un unico sidechain enlazado, controles del canal A)
    //       encendido = Dual Mono (dos sidechains independientes, A = izquierdo, B = derecho)
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "dualmono", 1 }, "Dual Mono", false));

    // Link de controles: con el link activado, el canal B copia los controles del A
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "link", 1 }, "Link Controls", true));

    return { p.begin(), p.end() };
}

//==============================================================================
BusCompDMAudioProcessor::BusCompDMAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    model[0].setNoiseSeed (0x1234567u);
    model[1].setNoiseSeed (0x7a3c91d5u);
}

bool BusCompDMAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void BusCompDMAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    for (auto& m : model) {
        m.tune.circLPHz = 8000.0f;                                  // la distorsion del circuito no sube la fundamental en agudos
        m.tune.cleanRms = 0.030f; m.tune.cleanRmsLF = 0.15f; m.tune.holdLF = 0.075f;   // modo clean: ventana RMS extra (mas larga con subgrave)
        m.prepare (sampleRate);
    }
    dryBuf.setSize (2, juce::jmax (1, samplesPerBlock));
    mixRamp.assign ((size_t) juce::jmax (1, samplesPerBlock), 1.0f);
    mixSmooth.reset (sampleRate, 0.02);
    mixSmooth.setCurrentAndTargetValue (value ("mix"));
    grMeter[0].store (0.0f);
    grMeter[1].store (0.0f);
}

//==============================================================================
void BusCompDMAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // Power: apagado = el audio pasa sin tocar
    if (value ("power") < 0.5f)
    {
        for (auto& m : model) m.reset();
        grMeter[0].store (0.0f);
        grMeter[1].store (0.0f);
        return;
    }

    const bool dual = value ("dualmono") > 0.5f;
    const bool link = value ("link") > 0.5f;
    const int numCh = juce::jmin (buffer.getNumChannels(), 2);

    const float colour = value ("colour");

    auto setParams = [this, colour] (Gyraf::Model& m, int src)
    {
        m.setSidechainOff (value (pid (src, "bypass")) > 0.5f);
        m.setThreshold (value (pid (src, "threshold")));   // la perilla va de 1 a 11; el numero = posicion del modelo (el 11 queda igual que el 10)
        m.setRatio     (juce::roundToInt (value (pid (src, "ratio"))));
        m.setAttack    (juce::roundToInt (value (pid (src, "attack"))));
        m.setRelease   (juce::roundToInt (value (pid (src, "release"))));
        m.setMakeupDb  (juce::jmax (0.0f, value (pid (src, "output"))));
        m.setInputGainDb (value (pid (src, "input")));
        m.setColour    (colour);   // 0 clean, 1 original
    };

    if (! dual || numCh < 2)
    {
        // Stereo: toda la senal pasa por un solo compresor, con deteccion enlazada
        if (wasDual) { model[0].copyChannelFrom (model[1], 0, 1); wasDual = false; }   // sin reset: evita el pop al cambiar de modo
        setParams (model[0], 0);

        const int n = buffer.getNumSamples();
        saveDry (buffer, numCh, n, 0, 0);
        model[0].process (buffer.getArrayOfWritePointers(), numCh, n);
        for (int c = 0; c < numCh; ++c) applyWetGain (buffer, c, n, 0);
        applyMix (buffer, numCh, n, 0);
        grMeter[0].store (model[0].getGainReductionDb());
        grMeter[1].store (0.0f);
        return;
    }

    // Dual mono: cada canal pasa solo por su propio compresor
    if (! wasDual)
    {
        // B arranca con la dinamica de A (sin reset) para que no salte la ganancia al cambiar de modo
        model[1].copyDynamicsFrom (model[0]);
        model[1].copyChannelFrom (model[0], 1, 0);
        wasDual = true;
    }

    for (int ch = 0; ch < 2; ++ch)
    {
        setParams (model[ch], link ? 0 : ch);      // con el link activado B usa los controles de A

        const int n = buffer.getNumSamples();
        saveDry (buffer, 1, n, ch, link ? 0 : ch);
        float* data[1] = { buffer.getWritePointer (ch) };
        model[ch].process (data, 1, n);
        applyWetGain (buffer, ch, n, link ? 0 : ch);
        mixOneChannel (buffer, ch, n, ch == 0);
        grMeter[ch].store (model[ch].getGainReductionDb());
    }
}

//==============================================================================
// Dry/Wet: la senal "dry" es la entrada despues del Input y antes de la compresion y del circuito
//==============================================================================
void BusCompDMAudioProcessor::saveDry (const juce::AudioBuffer<float>& buffer, int numCh, int n, int firstCh, int srcCtl)
{
    if (dryBuf.getNumSamples() < n) dryBuf.setSize (2, n, false, false, true);
    const float g = std::pow (10.0f, value (pid (srcCtl, "input")) / 20.0f);
    for (int i = 0; i < numCh; ++i)
    {
        dryGain[firstCh + i] = g;
        dryBuf.copyFrom (firstCh + i, 0, buffer, firstCh + i, 0, n);
    }
}

void BusCompDMAudioProcessor::applyMix (juce::AudioBuffer<float>& buffer, int numCh, int n, int)
{
    mixSmooth.setTargetValue (value ("mix"));
    if (! mixSmooth.isSmoothing() && mixSmooth.getTargetValue() >= 0.9999f) return;

    for (int i = 0; i < n; ++i)
    {
        const float m = mixSmooth.getNextValue();
        for (int c = 0; c < numCh; ++c)
        {
            float* w = buffer.getWritePointer (c);
            w[i] = dryBuf.getSample (c, i) * dryGain[c] * (1.0f - m) + w[i] * m;
        }
    }
}

// Output negativo: atenua la senal comprimida (no actua en bypass ni con output positivo, que es el makeup del modelo)
void BusCompDMAudioProcessor::applyWetGain (juce::AudioBuffer<float>& buffer, int ch, int n, int srcCtl)
{
    const bool byp = value (pid (srcCtl, "bypass")) > 0.5f;
    const float db = juce::jmin (0.0f, value (pid (srcCtl, "output")));
    const float g = byp ? 1.0f : std::pow (10.0f, db / 20.0f);
    if (std::abs (g - wetPrev[ch]) < 1.0e-6f)
    {
        if (std::abs (g - 1.0f) > 1.0e-6f) buffer.applyGain (ch, 0, n, g);
    }
    else
    {
        buffer.applyGainRamp (ch, 0, n, wetPrev[ch], g);
        wetPrev[ch] = g;
    }
}


void BusCompDMAudioProcessor::mixOneChannel (juce::AudioBuffer<float>& buffer, int ch, int n, bool advance)
{
    // En dual mono el suavizado avanza una sola vez por bloque (con el canal 0); el canal 1 usa los mismos valores
    if (mixRamp.size() < (size_t) n) mixRamp.resize ((size_t) n, 1.0f);
    if (advance)
    {
        mixSmooth.setTargetValue (value ("mix"));
        for (int i = 0; i < n; ++i) mixRamp[(size_t) i] = mixSmooth.getNextValue();
        mixRampSize = n;
    }
    if (mixRampSize < n) return;

    float* w = buffer.getWritePointer (ch);
    for (int i = 0; i < n; ++i)
        w[i] = dryBuf.getSample (ch, i) * dryGain[ch] * (1.0f - mixRamp[(size_t) i]) + w[i] * mixRamp[(size_t) i];
}

//==============================================================================
juce::AudioProcessorEditor* BusCompDMAudioProcessor::createEditor()
{
    return new BusCompDMAudioProcessorEditor (*this);
}

void BusCompDMAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    apvts.state.setProperty ("uiScale", uiScale.load(), nullptr);
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void BusCompDMAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            uiScale.store ((float) (double) apvts.state.getProperty ("uiScale", 1.0));
        }
}

// Punto de entrada que JUCE necesita para crear el plugin
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BusCompDMAudioProcessor();
}
