#pragma once

#include <JuceHeader.h>
#include "DMProcessor.h"

//==============================================================================
// Aspecto de las perillas, botones y slider
//==============================================================================
class BusCompDMLookAndFeel : public juce::LookAndFeel_V4
{
public:
    bool powerOn = true;     // con el power apagado todo el frontal se ve gris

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
class BusCompDMContent : public juce::Component,
                         private juce::Timer
{
public:
    explicit BusCompDMContent (BusCompDMAudioProcessor&);
    ~BusCompDMContent() override;

    // Escala de la ventana (para dibujar el frontal con la resolucion justa)
    void setUiScale (float s);
    std::function<void (int)> onHeightChanged;   // avisa al contenedor cuando cambia la altura (animacion)

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    static constexpr int kW = 1220, kPanelH = 250;

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    // Controles de un canal
    struct Chan
    {
        juce::Slider input, threshold, ratio, attack, release, output;
        juce::ToggleButton bypass;
        std::unique_ptr<SliderAtt> att[6];
        std::unique_ptr<ButtonAtt> bypassAtt;
        juce::Rectangle<int> cells[7], knobAreas[7], meterArea;
        float needle = 0.0f;
    };

    void timerCallback() override;
    void setupKnob (juce::Slider&);
    void drawMeter (juce::Graphics&, juce::Rectangle<int> meterArea, float needle);
    juce::String valueText (const Chan&, int knobIndex) const;
    void buildPanel();
    void copyAtoB (bool force);

    BusCompDMAudioProcessor& audioProcessor;
    BusCompDMLookAndFeel lnf;

    Chan chan[2];
    juce::Slider colour, mix;            // perillas chicas con aro rojo (Colour y Dry/Wet, comunes a los dos canales)
    juce::ToggleButton power, link, openB;
    std::unique_ptr<SliderAtt> colourAtt, mixAtt;
    std::unique_ptr<ButtonAtt> powerAtt, linkAtt, openBAtt;

    juce::Image logo;
    juce::Image panelCache;              // frontal pre-dibujado de un panel (1220 x 250)
    int panelScale = 1;                  // resolucion del frontal pre-dibujado
    float openAmount = 0.0f;             // 0 = panel B cerrado, 1 = abierto (animado)

    juce::Rectangle<int> logoArea, colourArea, mixArea, powerArea, openBArea, linkArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BusCompDMContent)
};

//==============================================================================
// Ventana del plugin: contiene el panel y lo escala al cambiar de tamano
//==============================================================================
class BusCompDMAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit BusCompDMAudioProcessorEditor (BusCompDMAudioProcessor&);
    ~BusCompDMAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override {}
    void resized() override;

private:
    static constexpr int kW = 1220;
    void updateSize (int logicalHeight);

    BusCompDMAudioProcessor& audioProcessor;
    BusCompDMContent content;
    juce::ComponentBoundsConstrainer constrainer;
    int logicalH = 250;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BusCompDMAudioProcessorEditor)
};
