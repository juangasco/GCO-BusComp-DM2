#include "PluginEditor.h"
#include "LogoData.h"

namespace
{
    const juce::Colour logoRed   (0xffb3382c);   // rojo del logo
    const juce::Colour inkWhite  (0xffe9e9ea);   // serigrafia blanca
    const juce::Colour inkDim    (0xffa9acb2);
    const juce::Colour panelTop  (0xff17181a);
    const juce::Colour panelBot  (0xff0b0b0c);
}

//==============================================================================
// Look and feel
//==============================================================================
void BusCompLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float startAngle, float endAngle,
                                           juce::Slider& s)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (2.0f);
    const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    // --- Marcas serigrafiadas alrededor ------------------------------------
    const bool stepped = s.getInterval() >= 1.0 && (s.getMaximum() - s.getMinimum()) <= 10.0;
    const int numTicks = stepped ? (int) std::round ((s.getMaximum() - s.getMinimum()) / s.getInterval()) + 1 : 11;

    for (int i = 0; i < numTicks; ++i)
    {
        const float t = numTicks > 1 ? (float) i / (float) (numTicks - 1) : 0.0f;
        const float a = startAngle + t * (endAngle - startAngle);
        const bool active = std::abs (a - angle) < 0.02f;

        g.setColour (active ? logoRed : inkWhite.withAlpha (0.85f));
        g.drawLine (juce::Line<float> (c.getPointOnCircumference (r * 0.80f, a),
                                       c.getPointOnCircumference (r * 0.99f, a)),
                    active ? 2.4f : 1.4f);
    }

    // --- Sombra ------------------------------------------------------------
    const float skirt = r * 0.68f;
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (c.x - skirt + 1.5f, c.y - skirt + 3.0f, skirt * 2.0f, skirt * 2.0f);

    // --- Falda oscura de la perilla -----------------------------------------
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3b3d41), c.x - skirt * 0.6f, c.y - skirt,
                                             juce::Colour (0xff050506), c.x + skirt * 0.5f, c.y + skirt, false));
    g.fillEllipse (c.x - skirt, c.y - skirt, skirt * 2.0f, skirt * 2.0f);

    g.setColour (juce::Colour (0xff000000).withAlpha (0.9f));
    g.drawEllipse (c.x - skirt, c.y - skirt, skirt * 2.0f, skirt * 2.0f, 1.2f);

    // Puntero rojo sobre la falda
    g.setColour (logoRed);
    g.drawLine (juce::Line<float> (c.getPointOnCircumference (r * 0.50f, angle),
                                   c.getPointOnCircumference (skirt * 0.97f, angle)), 3.0f);

    // --- Anillo metalico y tapa clara ---------------------------------------
    const float ring = r * 0.46f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffefeff1), c.x - ring, c.y - ring,
                                             juce::Colour (0xff6c6e73), c.x + ring, c.y + ring, false));
    g.fillEllipse (c.x - ring, c.y - ring, ring * 2.0f, ring * 2.0f);

    const float inner = ring * 0.84f;
    g.setColour (juce::Colour (0xff0d0d0e));
    g.fillEllipse (c.x - inner, c.y - inner, inner * 2.0f, inner * 2.0f);

    const float cap = inner * 0.86f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff4f4f5), c.x - cap, c.y - cap,
                                             juce::Colour (0xffb7b9bd), c.x + cap, c.y + cap, false));
    g.fillEllipse (c.x - cap, c.y - cap, cap * 2.0f, cap * 2.0f);
}

void BusCompLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float, float, juce::Slider::SliderStyle,
                                           juce::Slider&)
{
    const float cy = (float) y + (float) height * 0.5f;
    const float x0 = (float) x + 8.0f, x1 = (float) (x + width) - 8.0f;

    // Marcas serigrafiadas (11)
    g.setColour (inkWhite.withAlpha (0.55f));
    for (int i = 0; i <= 10; ++i)
    {
        const float tx = x0 + (x1 - x0) * (float) i / 10.0f;
        g.drawLine (tx, cy - 9.0f, tx, cy - (i % 5 == 0 ? 5.0f : 6.5f), 1.0f);
    }

    // Ranura
    juce::Rectangle<float> groove (x0 - 4.0f, cy - 2.5f, (x1 - x0) + 8.0f, 5.0f);
    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (groove, 2.5f);
    g.setColour (juce::Colours::white.withAlpha (0.14f));
    g.drawRoundedRectangle (groove.expanded (0.5f), 3.0f, 1.0f);

    // Tramo activo en rojo
    g.setColour (logoRed.withAlpha (0.85f));
    g.fillRoundedRectangle (groove.withRight (sliderPos).reduced (0.5f, 1.0f), 2.0f);

    // Cursor metalico con linea roja
    juce::Rectangle<float> cap (0.0f, 0.0f, 13.0f, 22.0f);
    cap = cap.withCentre ({ sliderPos, cy });
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (cap.translated (1.0f, 2.0f), 3.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff2f2f4), cap.getX(), cap.getY(),
                                             juce::Colour (0xff75777c), cap.getRight(), cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 3.0f);
    g.setColour (juce::Colour (0xff0d0d0e));
    g.drawRoundedRectangle (cap, 3.0f, 1.0f);
    g.setColour (logoRed);
    g.fillRect (sliderPos - 1.0f, cap.getY() + 3.0f, 2.0f, cap.getHeight() - 6.0f);
}

void BusCompLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (4.0f);
    const float d = juce::jmin (r.getWidth(), r.getHeight());
    auto c = r.withSizeKeepingCentre (d, d);
    const bool on = b.getToggleState();

    if (on)
    {
        g.setColour (logoRed.withAlpha (0.28f));
        g.fillEllipse (c.expanded (6.0f));
    }

    // base metalica
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffefeff1), c.getX(), c.getY(),
                                             juce::Colour (0xff6c6e73), c.getRight(), c.getBottom(), false));
    g.fillEllipse (c.expanded (2.5f));

    g.setColour (juce::Colour (0xff0d0d0e));
    g.fillEllipse (c);

    auto lens = c.reduced (4.0f);
    g.setColour (on ? logoRed : juce::Colour (0xff3a3c40));
    g.fillEllipse (lens);

    if (highlighted)
    {
        g.setColour (juce::Colours::white.withAlpha (0.15f));
        g.fillEllipse (lens);
    }
}

//==============================================================================
// Editor
//==============================================================================
BusCompAudioProcessorEditor::BusCompAudioProcessorEditor (BusCompAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    logo = juce::ImageCache::getFromMemory (LogoData::png, LogoData::pngSize);

    setupKnob (threshold);
    setupKnob (ratio);
    setupKnob (attack);
    setupKnob (release);
    setupKnob (makeup);
    setupKnob (input);
    colour.setSliderStyle (juce::Slider::LinearHorizontal);
    colour.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    colour.setLookAndFeel (&lnf);
    colour.onValueChange = [this] { repaint(); };
    addAndMakeVisible (colour);

    bypass.setLookAndFeel (&lnf);
    addAndMakeVisible (bypass);
    power.setLookAndFeel (&lnf);
    addAndMakeVisible (power);

    auto& apvts = audioProcessor.apvts;
    thresholdAtt = std::make_unique<SliderAtt> (apvts, "threshold", threshold);
    ratioAtt     = std::make_unique<SliderAtt> (apvts, "ratio",     ratio);
    attackAtt    = std::make_unique<SliderAtt> (apvts, "attack",    attack);
    releaseAtt   = std::make_unique<SliderAtt> (apvts, "release",   release);
    makeupAtt    = std::make_unique<SliderAtt> (apvts, "makeup",    makeup);
    inputAtt     = std::make_unique<SliderAtt> (apvts, "input",     input);
    colourAtt    = std::make_unique<SliderAtt> (apvts, "colour",    colour);
    bypassAtt    = std::make_unique<ButtonAtt> (apvts, "bypass",    bypass);
    powerAtt     = std::make_unique<ButtonAtt> (apvts, "power",     power);

    setSize (1220, 250);
    startTimerHz (30);
}

BusCompAudioProcessorEditor::~BusCompAudioProcessorEditor()
{
    threshold.setLookAndFeel (nullptr);
    ratio.setLookAndFeel (nullptr);
    attack.setLookAndFeel (nullptr);
    release.setLookAndFeel (nullptr);
    makeup.setLookAndFeel (nullptr);
    input.setLookAndFeel (nullptr);
    colour.setLookAndFeel (nullptr);
    bypass.setLookAndFeel (nullptr);
    power.setLookAndFeel (nullptr);
}

void BusCompAudioProcessorEditor::setupKnob (juce::Slider& s)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                           juce::MathConstants<float>::pi * 2.75f, true);
    s.setMouseDragSensitivity (160);
    s.setLookAndFeel (&lnf);
    s.onValueChange = [this] { repaint(); };
    addAndMakeVisible (s);
}

void BusCompAudioProcessorEditor::timerCallback()
{
    const float target = audioProcessor.grMeter.load();
    needle += (target - needle) * 0.15f;     // movimiento de aguja suave
    repaint (meterArea.expanded (4));
}

void BusCompAudioProcessorEditor::resized()
{
    const int cy = 118;                                   // linea central de las perillas

    logoArea   = { 52, 16, 152, getHeight() - 32 };
    meterArea  = { 226, cy - 62, 254, 76 };                 // VU un poco mas arriba
    colourArea = { 226, cy + 30, 254, 26 };                 // slider Colour debajo del VU
    colour.setBounds (colourArea);

    const int rx0 = getWidth() - 34 - 104;
    powerArea = { rx0 + 52 - 15, 40, 30, 30 };
    power.setBounds (powerArea);

    // a la derecha quedan las orejas de rack y el rotulo "STEREO COMPRESSOR"
    auto r = juce::Rectangle<int> (500, 0, getWidth() - 500 - 34 - 104, getHeight());
    const int cellW = r.getWidth() / 7;
    juce::Component* comps[7] = { &threshold, &ratio, &attack, &release, &makeup, &input, &bypass };

    for (int i = 0; i < 7; ++i)
    {
        cells[i] = r.removeFromLeft (cellW).withTop (0).withHeight (getHeight());

        const int side = (i == 6) ? 46 : juce::jmin (cellW - 8, 84);
        knobAreas[i] = juce::Rectangle<int> (0, 0, side, side).withCentre ({ cells[i].getCentreX(), cy });
        comps[i]->setBounds (knobAreas[i]);
    }
}

juce::String BusCompAudioProcessorEditor::valueText (int i) const
{
    switch (i)
    {
        case 0:  return juce::String (threshold.getValue(), 1);
        case 1:  return BusCompAudioProcessor::ratioNames()   [juce::jlimit (0, 2, juce::roundToInt (ratio.getValue()))];
        case 2:  return BusCompAudioProcessor::attackNames()  [juce::jlimit (0, 5, juce::roundToInt (attack.getValue()))];
        case 3:  return BusCompAudioProcessor::releaseNames() [juce::jlimit (0, 4, juce::roundToInt (release.getValue()))];
        case 4:  return juce::String (makeup.getValue(), 1);
        default: return juce::String (input.getValue(), 1) + " dB";
    }
}

//==============================================================================
// Medidor de reduccion de ganancia: franja ancha de cara blanca, escala de 0 a 20 dB
//==============================================================================
void BusCompAudioProcessorEditor::drawMeter (juce::Graphics& g)
{
    // Medidor "edgewise" como el original: caja negra recta, cara blanca, escala recta
    // y un cristal abombado por delante
    auto outer = meterArea.toFloat();

    // Marco negro con filo metalico fino
    g.setColour (juce::Colour (0xff060607));
    g.fillRoundedRectangle (outer, 3.0f);
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.drawRoundedRectangle (outer.reduced (0.5f), 3.0f, 1.0f);

    auto face = outer.reduced (6.0f, 7.0f);

    // Cara blanca, un poco violacea como en la foto
    juce::ColourGradient cg (juce::Colour (0xffd9d8df), face.getX(), face.getY(),
                             juce::Colour (0xffcfced6), face.getX(), face.getBottom(), false);
    cg.addColour (0.18, juce::Colour (0xffeeeef3));
    cg.addColour (0.50, juce::Colour (0xfff3f3f7));
    cg.addColour (0.85, juce::Colour (0xffe6e6ec));
    g.setGradientFill (cg);
    g.fillRect (face);

    g.saveState();
    g.reduceClipRegion (face.toNearestInt());

    const juce::Colour ink (0xff111113);
    const float maxDb = 20.0f;
    const float fw = face.getWidth(), fh = face.getHeight();
    const float x0 = face.getX() + 0.150f * fw;      // posicion del 0
    const float x1 = face.getX() + 0.937f * fw;      // posicion del 20
    const float top = face.getY() + 0.48f * fh;      // linea de la que cuelgan las marcas
    auto xFor = [=] (float db) { return x0 + juce::jlimit (0.0f, maxDb, db) / maxDb * (x1 - x0); };

    // Marcas: gruesas cada 4 dB, media a los 2 dB, cortas a los 1 y 3 dB
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::plain)));
    g.setColour (ink);
    for (int v = 0; v <= 20; ++v)
    {
        const float x = xFor ((float) v);
        const int m = v % 4;
        const float len = (m == 0) ? 0.25f * fh : (m == 2 ? 0.19f * fh : 0.136f * fh);
        const float wd  = (m == 0) ? 2.8f : (m == 2 ? 1.5f : 1.3f);
        g.fillRect (x - wd * 0.5f, top, wd, len);

        if (m == 0)
            g.drawText (juce::String (v), juce::Rectangle<float> (24.0f, 13.0f).withCentre ({ x, face.getY() + 0.37f * fh }),
                        juce::Justification::centred);
    }

    // "dB" a la izquierda y rotulo en la parte baja de la cara
    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::plain)));
    g.drawText ("dB", juce::Rectangle<float> (face.getX() + 0.045f * fw, top + 0.05f * fh, 0.09f * fw, 14.0f),
                juce::Justification::centredLeft);
    g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
    g.drawText ("GAIN REDUCTION", juce::Rectangle<float> (face.getCentreX() - 56.0f, face.getBottom() - 15.0f, 112.0f, 12.0f),
                juce::Justification::centred);

    // Aguja: barra negra vertical con una sombra suave a la derecha
    const float nx = xFor (needle);
    g.setColour (juce::Colours::black.withAlpha (0.20f));
    g.fillRect (nx + 1.2f, face.getY() + 0.10f * fh, 2.6f, 0.60f * fh);
    g.setColour (ink);
    g.fillRect (nx - 1.3f, face.getY() + 0.06f * fh, 2.6f, 0.66f * fh);

    // Bordes abombados del cristal (arcos suaves arriba y abajo)
    for (int side = 0; side < 2; ++side)
    {
        juce::Path edge;
        const float y = side == 0 ? face.getY() + 3.0f : face.getBottom() - 3.0f;
        const float bow = side == 0 ? 4.0f : -4.0f;
        edge.startNewSubPath (face.getX() - 2.0f, y);
        edge.quadraticTo (face.getCentreX(), y + bow, face.getRight() + 2.0f, y);
        g.setColour (juce::Colour (0xff23211c).withAlpha (0.16f));
        g.strokePath (edge, juce::PathStrokeType (1.1f));
    }

    // Sombras laterales interiores
    g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.20f), face.getX(), 0.0f,
                                             juce::Colours::transparentBlack, face.getX() + 10.0f, 0.0f, false));
    g.fillRect (face);
    g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.16f), face.getRight(), 0.0f,
                                             juce::Colours::transparentBlack, face.getRight() - 10.0f, 0.0f, false));
    g.fillRect (face);

    // Brillo del cristal arriba
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.30f), 0.0f, face.getY(),
                                             juce::Colours::white.withAlpha (0.0f), 0.0f, face.getY() + fh * 0.42f, false));
    g.fillRect (face);

    g.restoreState();
}

void BusCompAudioProcessorEditor::buildPanel()
{
    const int w = getWidth(), h = getHeight();
    panelCache = juce::Image (juce::Image::ARGB, w, h, true);
    juce::Graphics g (panelCache);

    // Aluminio anodizado negro con vetas muy finas
    g.setGradientFill (juce::ColourGradient (panelTop, 0.0f, 0.0f, panelBot, 0.0f, (float) h, false));
    g.fillAll();

    juce::Random rnd (4000);
    for (int y = 1; y < h - 1; ++y)
    {
        g.setColour (juce::Colours::white.withAlpha (rnd.nextFloat() * 0.020f));
        g.drawHorizontalLine (y, 0.0f, (float) w);
        g.setColour (juce::Colours::black.withAlpha (rnd.nextFloat() * 0.06f));
        g.drawHorizontalLine (y, 0.0f, (float) w);
    }

    // Canto superior e inferior
    g.setColour (juce::Colours::white.withAlpha (0.13f));
    g.drawLine (0.0f, 0.5f, (float) w, 0.5f, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.9f));
    g.drawLine (0.0f, (float) h - 0.5f, (float) w, (float) h - 0.5f, 1.0f);

    // Orejas de rack con ranuras de montaje
    const int ear = 34;
    for (int side = 0; side < 2; ++side)
    {
        const int x0 = side == 0 ? 0 : w - ear;

        g.setColour (juce::Colours::black.withAlpha (0.30f));
        g.fillRect (x0, 0, ear, h);

        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.drawVerticalLine (side == 0 ? ear : w - ear - 1, 0.0f, (float) h);
        g.setColour (juce::Colours::black.withAlpha (0.9f));
        g.drawVerticalLine (side == 0 ? ear - 1 : w - ear, 0.0f, (float) h);

        for (float sy : { 24.0f, (float) h - 24.0f })
        {
            juce::Rectangle<float> slot (0.0f, 0.0f, 20.0f, 11.0f);
            slot = slot.withCentre ({ (float) x0 + ear * 0.5f, sy });
            g.setColour (juce::Colours::black);
            g.fillRoundedRectangle (slot, 5.5f);
            g.setColour (juce::Colours::white.withAlpha (0.20f));
            g.drawRoundedRectangle (slot.expanded (0.8f), 6.0f, 1.0f);
            g.setColour (juce::Colours::white.withAlpha (0.05f));
            g.drawRoundedRectangle (slot.reduced (1.5f), 4.0f, 0.8f);
        }
    }

    // Marco fino
    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.drawRect (0, 0, w, h, 1);
}

void BusCompAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (panelCache.isNull() || panelCache.getWidth() != getWidth() || panelCache.getHeight() != getHeight())
        buildPanel();
    g.drawImageAt (panelCache, 0, 0);

    // Logo del estudio, directamente sobre el frontal (PNG con transparencia)
    if (logo.isValid())
        g.drawImage (logo, logoArea.toFloat(), juce::RectanglePlacement::centred);

    // Tornillos pequenos a los lados del medidor
    for (int sx : { meterArea.getX() - 14, meterArea.getRight() + 14 })
    {
        const float sy = (float) meterArea.getCentreY();
        g.setColour (juce::Colours::black);
        g.fillEllipse ((float) sx - 3.5f, sy - 3.5f, 7.0f, 7.0f);
        g.setColour (juce::Colours::white.withAlpha (0.18f));
        g.drawEllipse ((float) sx - 3.5f, sy - 3.5f, 7.0f, 7.0f, 0.8f);
    }

    // Rotulo de la derecha
    {
        const int rx = getWidth() - 34 - 104;
        g.setColour (inkWhite);
        g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)));
        g.drawText ("POWER", rx, powerArea.getBottom() + 4, 104, 14, juce::Justification::centred);
        g.drawText ("STEREO BUS", rx, 100, 104, 16, juce::Justification::centred);
        g.drawText ("COMPRESSOR", rx, 116, 104, 16, juce::Justification::centred);
        g.setColour (inkDim);
        g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::plain)));
        g.drawText ("TYPE 4000", rx, 138, 104, 14, juce::Justification::centred);
    }

    // Version (para saber que archivos se compilaron)
    g.setColour (inkDim.withAlpha (0.55f));
    g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::plain)));
    g.drawText ("v1.2.5", getWidth() - 34 - 104, getHeight() - 22, 104, 12, juce::Justification::centred);

    drawMeter (g);

    // Rotulos del slider Colour
    {
        g.setColour (inkWhite);
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        const int ly = colourArea.getBottom() + 2;
        g.drawText ("CLEAN",    colourArea.getX(), ly, 80, 16, juce::Justification::centredLeft);
        g.drawText ("COLOUR",   colourArea.getX() + 80, ly, colourArea.getWidth() - 160, 16, juce::Justification::centred);
        g.drawText ("ORIGINAL", colourArea.getRight() - 80, ly, 80, 16, juce::Justification::centredRight);
    }

    const char* names[7] = { "THRESHOLD", "RATIO", "ATTACK", "RELEASE", "MAKEUP", "INPUT", "BYPASS" };

    for (int i = 0; i < 7; ++i)
    {
        const auto cell = cells[i];
        const auto knob = knobAreas[i];

        // Valor actual, encima de la perilla
        if (i < 6)
        {
            g.setColour (logoRed.brighter (0.35f));
            g.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
            g.drawText (valueText (i), cell.getX(), knob.getY() - 28, cell.getWidth(), 20,
                        juce::Justification::centred);
        }

        // Nombre debajo
        g.setColour (inkWhite);
        g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        g.drawText (names[i], cell.getX(), knob.getBottom() + 14, cell.getWidth(), 20,
                    juce::Justification::centred);
    }
}
