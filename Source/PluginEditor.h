#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
// Aspecto de las perillas y del boton de bypass
//==============================================================================
class BusCompLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
};

//==============================================================================
class BusCompAudioProcessorEditor : public juce::AudioProcessorEditor,
                                    private juce::Timer
{
public:
    explicit BusCompAudioProcessorEditor (BusCompAudioProcessor&);
    ~BusCompAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob (juce::Slider&);
    void drawMeter (juce::Graphics&);
    juce::String valueText (int knobIndex) const;

    BusCompAudioProcessor& audioProcessor;
    BusCompLookAndFeel lnf;

    juce::Slider threshold, ratio, attack, release, makeup, input, colour;
    juce::ToggleButton bypass, power;

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAtt> thresholdAtt, ratioAtt, attackAtt, releaseAtt, makeupAtt, inputAtt, colourAtt;
    std::unique_ptr<ButtonAtt> bypassAtt, powerAtt;

    juce::Image logo;
    juce::Image panelCache;              // frontal pre-dibujado (textura y orejas de rack)
    void buildPanel();
    float needle = 0.0f;                 // reduccion de ganancia suavizada (dB)

    juce::Rectangle<int> logoArea;
    juce::Rectangle<int> meterArea;
    juce::Rectangle<int> cells[7];       // 6 perillas + bypass
    juce::Rectangle<int> knobAreas[7];
    juce::Rectangle<int> powerArea;      // interruptor ON/OFF
    juce::Rectangle<int> colourArea;     // slider Colour, debajo del VU

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BusCompAudioProcessorEditor)
};
