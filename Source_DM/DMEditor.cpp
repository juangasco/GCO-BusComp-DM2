#include "DMEditor.h"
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
void BusCompDMLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float startAngle, float endAngle,
                                           juce::Slider& s)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (2.0f);
    const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    // Perilla chica con aro (Colour, Dry/Wet) y colores segun el power
    const bool arcKnob = (bool) s.getProperties().getWithDefault ("arc", false);
    const float kS = arcKnob ? 0.735f : 1.0f;                     // escala de la perilla dentro de su area
    const juce::Colour red   = powerOn ? logoRed : juce::Colour (0xff6a6d73);
    const juce::Colour tickC = powerOn ? inkWhite.withAlpha (0.85f) : juce::Colour (0xff6a6d73).withAlpha (0.8f);

    // --- Marcas serigrafiadas alrededor ------------------------------------
    const bool stepped = s.getInterval() >= 1.0 && (s.getMaximum() - s.getMinimum()) <= 10.0;
    const int numTicks = stepped ? (int) std::round ((s.getMaximum() - s.getMinimum()) / s.getInterval()) + 1 : 11;

    for (int i = 0; i < numTicks; ++i)
    {
        const float t = numTicks > 1 ? (float) i / (float) (numTicks - 1) : 0.0f;
        const float a = startAngle + t * (endAngle - startAngle);
        const bool active = std::abs (a - angle) < 0.02f;

        g.setColour (active && ! arcKnob ? red : tickC);
        g.drawLine (juce::Line<float> (c.getPointOnCircumference (r * (arcKnob ? 0.88f : 0.80f), a),
                                       c.getPointOnCircumference (r * 0.99f, a)),
                    active && ! arcKnob ? 2.4f : 1.4f);
    }

    // --- Aro: pista oscura y tramo en rojo que se va llenando ---------------
    if (arcKnob)
    {
        const float ra = r * 0.71f;
        juce::Path track, val;
        track.addCentredArc (c.x, c.y, ra, ra, 0.0f, startAngle, endAngle, true);
        g.setColour (juce::Colour (0xff0a0a0b));
        g.strokePath (track, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        if (angle > startAngle + 0.01f)
        {
            val.addCentredArc (c.x, c.y, ra, ra, 0.0f, startAngle, angle, true);
            g.setColour (red);
            g.strokePath (val, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }

    // --- Sombra ------------------------------------------------------------
    const float skirt = r * 0.68f * kS;
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (c.x - skirt + 1.5f, c.y - skirt + 3.0f, skirt * 2.0f, skirt * 2.0f);

    // --- Falda oscura de la perilla -----------------------------------------
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3b3d41), c.x - skirt * 0.6f, c.y - skirt,
                                             juce::Colour (0xff050506), c.x + skirt * 0.5f, c.y + skirt, false));
    g.fillEllipse (c.x - skirt, c.y - skirt, skirt * 2.0f, skirt * 2.0f);

    g.setColour (juce::Colour (0xff000000).withAlpha (0.9f));
    g.drawEllipse (c.x - skirt, c.y - skirt, skirt * 2.0f, skirt * 2.0f, 1.2f);

    // Puntero rojo sobre la falda
    g.setColour (red);
    g.drawLine (juce::Line<float> (c.getPointOnCircumference (r * 0.50f * kS, angle),
                                   c.getPointOnCircumference (skirt * 0.97f, angle)), arcKnob ? 2.2f : 3.0f);

    // --- Anillo metalico y tapa clara ---------------------------------------
    const float ring = r * 0.46f * kS;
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

void BusCompDMLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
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

void BusCompDMLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (4.0f);
    const float d = juce::jmin (r.getWidth(), r.getHeight());
    auto c = r.withSizeKeepingCentre (d, d);
    const bool on = b.getToggleState() && powerOn;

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

void BusCompDMContent::drawMeter (juce::Graphics& g, juce::Rectangle<int> meterArea, float needle)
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

void BusCompDMContent::buildPanel()
{
    const int w = kW, h = kPanelH;
    panelCache = juce::Image (juce::Image::ARGB, w * panelScale, h * panelScale, true);
    juce::Graphics g (panelCache);
    g.addTransform (juce::AffineTransform::scale ((float) panelScale));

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

//==============================================================================
// Editor
//==============================================================================
void BusCompDMContent::setUiScale (float s)
{
    const int rs = juce::jlimit (1, 3, (int) std::ceil (s));
    if (rs != panelScale) { panelScale = rs; panelCache = {}; repaint(); }
}

static float easeInOut (float t) { return t * t * (3.0f - 2.0f * t); }

BusCompDMContent::BusCompDMContent (BusCompDMAudioProcessor& p)
    : audioProcessor (p)
{
    logo = juce::ImageCache::getFromMemory (LogoData::png, LogoData::pngSize);
    auto& apvts = audioProcessor.apvts;

    for (int ch = 0; ch < 2; ++ch)
    {
        auto& c = chan[ch];
        juce::Slider* knobs[6] = { &c.input, &c.threshold, &c.ratio, &c.attack, &c.release, &c.output };
        const char* ids[6] = { "input", "threshold", "ratio", "attack", "release", "output" };

        for (int i = 0; i < 6; ++i)
        {
            setupKnob (*knobs[i]);
            c.att[i] = std::make_unique<SliderAtt> (apvts, BusCompDMAudioProcessor::pid (ch, ids[i]), *knobs[i]);
        }


        c.bypass.setLookAndFeel (&lnf);
        addAndMakeVisible (c.bypass);
        c.bypassAtt = std::make_unique<ButtonAtt> (apvts, BusCompDMAudioProcessor::pid (ch, "bypass"), c.bypass);
    }

    setupKnob (colour);
    colour.getProperties().set ("arc", true);
    colour.setDoubleClickReturnValue (true, 0.5);
    // Pausa (detent) en "original": cerca del centro el knob se queda en 0.5 y hay que pasarse un poco para salir
    colour.onValueChange = [this]
    {
        const double v = colour.getValue();
        if (v != 0.5 && std::abs (v - 0.5) < 0.035) colour.setValue (0.5, juce::sendNotificationSync);
    };
    colourAtt = std::make_unique<SliderAtt> (apvts, "colour", colour);

    setupKnob (mix);
    mix.getProperties().set ("arc", true);
    mix.setDoubleClickReturnValue (true, 1.0);
    mixAtt = std::make_unique<SliderAtt> (apvts, "mix", mix);

    power.setLookAndFeel (&lnf);
    addAndMakeVisible (power);
    powerAtt = std::make_unique<ButtonAtt> (apvts, "power", power);

    link.setLookAndFeel (&lnf);
    // Al soltar el link, el canal B empieza con los mismos valores que A
    link.onClick = [this]
    {
        if (! link.getToggleState()) copyAtoB (true);
        repaint();
    };
    addAndMakeVisible (link);
    linkAtt = std::make_unique<ButtonAtt> (apvts, "link", link);

    // Boton Dual Mono: activado despliega el canal B y separa los dos sidechains
    openB.setLookAndFeel (&lnf);
    addAndMakeVisible (openB);
    openBAtt = std::make_unique<ButtonAtt> (apvts, "dualmono", openB);

    openAmount = openB.getToggleState() ? 1.0f : 0.0f;
    setSize (kW, kPanelH + juce::roundToInt ((float) kPanelH * easeInOut (openAmount)));
    startTimerHz (30);
}

BusCompDMContent::~BusCompDMContent()
{
    for (auto& c : chan)
    {
        c.threshold.setLookAndFeel (nullptr); c.ratio.setLookAndFeel (nullptr); c.attack.setLookAndFeel (nullptr);
        c.release.setLookAndFeel (nullptr);   c.output.setLookAndFeel (nullptr); c.input.setLookAndFeel (nullptr);
        c.bypass.setLookAndFeel (nullptr);
    }
    colour.setLookAndFeel (nullptr);
    mix.setLookAndFeel (nullptr);
    power.setLookAndFeel (nullptr);
    link.setLookAndFeel (nullptr);
    openB.setLookAndFeel (nullptr);
}

void BusCompDMContent::setupKnob (juce::Slider& s)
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

// Copia los parametros del canal A al B (directamente en los parametros, no en las perillas)
void BusCompDMContent::copyAtoB (bool force)
{
    auto& apvts = audioProcessor.apvts;
    static const char* ids[7] = { "input", "threshold", "ratio", "attack", "release", "output", "bypass" };

    for (auto* id : ids)
    {
        auto* pa = apvts.getRawParameterValue (BusCompDMAudioProcessor::pid (0, id));
        auto* pbRaw = apvts.getRawParameterValue (BusCompDMAudioProcessor::pid (1, id));
        auto* pb = apvts.getParameter (BusCompDMAudioProcessor::pid (1, id));
        if (pa == nullptr || pb == nullptr) continue;

        const float v = pa->load();
        if (force || std::abs (pbRaw->load() - v) > 1.0e-4f)
        {
            pb->beginChangeGesture();
            pb->setValueNotifyingHost (pb->convertTo0to1 (v));
            pb->endChangeGesture();
        }
    }
}

void BusCompDMContent::timerCallback()
{
    lnf.powerOn = power.getToggleState();

    // Agujas suaves
    for (int ch = 0; ch < 2; ++ch)
    {
        const float target = audioProcessor.grMeter[ch].load();
        chan[ch].needle += (target - chan[ch].needle) * 0.15f;
    }

    // Con el link activado el canal B muestra (y sigue) los controles del A
    const bool linked = link.getToggleState();
    if (linked) copyAtoB (false);
    juce::Slider* a[6] = { &chan[0].input, &chan[0].threshold, &chan[0].ratio, &chan[0].attack, &chan[0].release, &chan[0].output };
    juce::Slider* b[6] = { &chan[1].input, &chan[1].threshold, &chan[1].ratio, &chan[1].attack, &chan[1].release, &chan[1].output };
    for (int i = 0; i < 6; ++i)
    {
        if (linked) b[i]->setValue (a[i]->getValue(), juce::dontSendNotification);
        b[i]->setEnabled (! linked);
        b[i]->setAlpha (linked ? 0.55f : 1.0f);
    }
    if (linked) chan[1].bypass.setToggleState (chan[0].bypass.getToggleState(), juce::dontSendNotification);
    chan[1].bypass.setEnabled (! linked);
    chan[1].bypass.setAlpha (linked ? 0.55f : 1.0f);

    // Animacion del panel B: unos 0.3 s, con arranque y frenado suaves
    const float target = openB.getToggleState() ? 1.0f : 0.0f;

    // En CLAP (wrapperType indefinido) el host gestiona el tamano de la ventana de otra forma y la
    // animacion paso a paso hace que tiemble: ahi el panel se abre de golpe.
    const bool animate = audioProcessor.wrapperType != juce::AudioProcessor::wrapperType_Undefined;
    if (! animate)
        openAmount = target;

    if (openAmount != target)
    {
        const float step = 1.0f / (0.30f * 30.0f);
        openAmount = target > openAmount ? juce::jmin (target, openAmount + step)
                                         : juce::jmax (target, openAmount - step);
    }
    const int h = kPanelH + juce::roundToInt ((float) kPanelH * easeInOut (openAmount));
    if (h != getHeight())
    {
        setSize (kW, h);
        if (onHeightChanged) onHeightChanged (h);
    }

    repaint();
}

void BusCompDMContent::resized()
{
    const int rx0 = kW - 34 - 104;
    const bool showB = openAmount > 0.0f || openB.getToggleState();

    for (int ch = 0; ch < 2; ++ch)
    {
        const int yOff = ch * kPanelH;
        const int cy = 125 + yOff;                                // linea central de las perillas (a la altura del logo)
        auto& c = chan[ch];

        c.meterArea = { 226, 56 + yOff, 254, 76 };

        auto r = juce::Rectangle<int> (500, 0, kW - 500 - 34 - 104, kPanelH);
        const int cellW = r.getWidth() / 7;
        juce::Component* comps[7] = { &c.input, &c.threshold, &c.ratio, &c.attack, &c.release, &c.output, &c.bypass };

        for (int i = 0; i < 7; ++i)
        {
            c.cells[i] = r.removeFromLeft (cellW).withTop (yOff).withHeight (kPanelH);
            const int side = (i == 6) ? 46 : juce::jmin (cellW - 8, 84);
            c.knobAreas[i] = juce::Rectangle<int> (0, 0, side, side).withCentre ({ c.cells[i].getCentreX(), cy });
            comps[i]->setBounds (c.knobAreas[i]);
            if (ch == 1) comps[i]->setVisible (showB);
        }

    }

    logoArea   = { 52, 16, 152, kPanelH - 32 };
    colourArea = juce::Rectangle<int> (0, 0, 68, 68).withCentre ({ 290, 181 });
    mixArea    = juce::Rectangle<int> (0, 0, 68, 68).withCentre ({ 416, 181 });
    colour.setBounds (colourArea);
    mix.setBounds (mixArea);

    powerArea = { rx0 + 52 - 15, 40, 30, 30 };
    power.setBounds (powerArea);

    openBArea = { rx0 + 52 - 15, 164, 30, 30 };
    openB.setBounds (openBArea);

    linkArea = { 52 + 76 - 15, kPanelH + 108, 30, 30 };
    link.setBounds (linkArea);
    link.setVisible (showB);
}

juce::String BusCompDMContent::valueText (const Chan& c, int i) const
{
    auto signedDb = [] (double v) { return (v > 0.05 ? juce::String ("+") : juce::String()) + juce::String (v, 1) + " dB"; };

    switch (i)
    {
        case 0:  return signedDb (c.input.getValue());
        case 1:  return juce::String (c.threshold.getValue(), 1);
        case 2:  return BusCompDMAudioProcessor::ratioNames()   [juce::jlimit (0, 2, juce::roundToInt (c.ratio.getValue()))];
        case 3:  return BusCompDMAudioProcessor::attackNames()  [juce::jlimit (0, 5, juce::roundToInt (c.attack.getValue()))];
        case 4:  return BusCompDMAudioProcessor::releaseNames() [juce::jlimit (0, 4, juce::roundToInt (c.release.getValue()))];
        default: return signedDb (c.output.getValue());
    }
}

void BusCompDMContent::paint (juce::Graphics& g)
{
    if (panelCache.isNull())
        buildPanel();

    const bool showB = getHeight() > kPanelH;

    // Visibilidad del canal B segun la animacion
    {
        juce::Component* compsB[7] = { &chan[1].input, &chan[1].threshold, &chan[1].ratio, &chan[1].attack, &chan[1].release, &chan[1].output, &chan[1].bypass };
        for (auto* c : compsB) if (c->isVisible() != showB) c->setVisible (showB);
        if (link.isVisible() != showB) link.setVisible (showB);
    }

    const bool on = power.getToggleState();
    const juce::Colour inkWhite = on ? juce::Colour (0xffe9e9ea) : juce::Colour (0xff80838a);
    const juce::Colour inkDim   = on ? juce::Colour (0xffa9acb2) : juce::Colour (0xff62656b);
    const juce::Colour logoRed  = on ? juce::Colour (0xffb3382c) : juce::Colour (0xff6a6d73);

    for (int ch = 0; ch < (showB ? 2 : 1); ++ch)
    {
        const int yOff = ch * kPanelH;
        auto& c = chan[ch];
        g.drawImage (panelCache, 0, yOff, kW, kPanelH, 0, 0, kW * panelScale, kPanelH * panelScale);

        // Tornillos pequenos a los lados del medidor
        for (int sx : { c.meterArea.getX() - 14, c.meterArea.getRight() + 14 })
        {
            const float sy = (float) c.meterArea.getCentreY();
            g.setColour (juce::Colours::black);
            g.fillEllipse ((float) sx - 3.5f, sy - 3.5f, 7.0f, 7.0f);
            g.setColour (juce::Colours::white.withAlpha (0.18f));
            g.drawEllipse ((float) sx - 3.5f, sy - 3.5f, 7.0f, 7.0f, 0.8f);
        }

        // Rotulo del canal sobre el medidor
        g.setColour (inkDim);
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        g.drawText (ch == 1 ? "CH B  -  R" : (openB.getToggleState() ? "CH A  -  L" : "STEREO"), c.meterArea.getX(), c.meterArea.getY() - 24, 120, 14,
                    juce::Justification::centredLeft);

        drawMeter (g, c.meterArea, c.needle);

        const char* names[7] = { "INPUT", "THRESHOLD", "RATIO", "ATTACK", "RELEASE", "OUTPUT", "BYPASS" };

        for (int i = 0; i < 7; ++i)
        {
            const auto cell = c.cells[i];
            const auto knob = c.knobAreas[i];

            if (i < 6)
            {
                g.setColour (logoRed.brighter (0.35f));
                g.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
                g.drawText (valueText (c, i), cell.getX(), knob.getY() - 28, cell.getWidth(), 20,
                            juce::Justification::centred);
            }

            g.setColour (inkWhite);
            g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
            g.drawText (names[i], cell.getX(), knob.getBottom() + 14, cell.getWidth(), 20,
                        juce::Justification::centred);
        }
    }

    // ---- Panel A: logo, slider Colour, rotulos de la derecha ----
    if (logo.isValid())
    {
        g.setOpacity (power.getToggleState() ? 1.0f : 0.28f);
        g.drawImage (logo, logoArea.toFloat(), juce::RectanglePlacement::centred);
        g.setOpacity (1.0f);
    }

    {
        g.setColour (inkWhite);
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        const int ly = colourArea.getBottom() + 2;
        g.drawText ("COLOUR",    colourArea.getX() - 20, ly, colourArea.getWidth() + 40, 16, juce::Justification::centred);

        // Rotulos chicos de la perilla de color: clean (izquierda), original (centro, arriba), hot (derecha)
        g.setColour (inkDim);
        g.setFont (juce::Font (juce::FontOptions (8.5f, juce::Font::bold)));
        const int ccx = colourArea.getCentreX(), ccy = colourArea.getCentreY();
        g.drawText ("CLEAN",    ccx - 74, ccy + 16, 50, 11, juce::Justification::centredRight);
        g.drawText ("ORIGINAL", ccx - 30, colourArea.getY() - 12, 60, 11, juce::Justification::centred);
        g.drawText ("HOT",      ccx + 24, ccy + 16, 50, 11, juce::Justification::centredLeft);
        g.setColour (inkWhite);
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        g.drawText ("DRY / WET", mixArea.getX() - 20,    ly, mixArea.getWidth() + 40,    16, juce::Justification::centred);
    }

    {
        const int rx = kW - 34 - 104;
        g.setColour (inkWhite);
        g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)));
        g.drawText ("POWER", rx, powerArea.getBottom() + 4, 104, 14, juce::Justification::centred);
        g.drawText ("STEREO BUS", rx, 100, 104, 16, juce::Justification::centred);
        g.drawText ("COMPRESSOR", rx, 116, 104, 16, juce::Justification::centred);
        g.setColour (inkDim);
        g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::plain)));
        g.drawText ("TYPE 4000", rx, 138, 104, 14, juce::Justification::centred);

        // Boton del canal B con una flecha que gira al abrir
        g.setColour (inkWhite);
        g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)));
        g.drawText ("DUAL MONO", rx, openBArea.getBottom() + 4, 104, 14, juce::Justification::centred);

        g.setColour (inkDim.withAlpha (0.55f));
        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::plain)));
        g.drawText ("v2.6.4", rx, kPanelH - 22, 104, 12, juce::Justification::centred);
    }

    // ---- Panel B: rotulo y link de controles ----
    if (showB)
    {
        const int yOff = kPanelH;
        g.setColour (inkWhite);
        g.setFont (juce::Font (juce::FontOptions (22.0f, juce::Font::bold)));
        g.drawText ("CHANNEL B", 52, yOff + 56, 152, 28, juce::Justification::centred);
        g.setColour (inkDim);
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::plain)));
        g.drawText ("RIGHT", 52, yOff + 82, 152, 14, juce::Justification::centred);

        // Con el link activado todo el panel B se ve apagado (sigue a A)
        if (link.getToggleState())
        {
            g.setColour (juce::Colours::black.withAlpha (0.50f));
            g.fillRect (0, yOff, kW, kPanelH);
        }

        g.setColour (inkWhite);
        g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)));
        g.drawText ("LINK", 52, linkArea.getBottom() + 4, 152, 14, juce::Justification::centred);
        g.setColour (inkDim);
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::plain)));
        g.drawText (link.getToggleState() ? "CONTROLS FOLLOW A" : "INDEPENDENT", 52, linkArea.getBottom() + 20, 152, 12,
                    juce::Justification::centred);
    }
}

//==============================================================================
// Ventana redimensionable: el panel se escala manteniendo la proporcion
//==============================================================================
BusCompDMAudioProcessorEditor::BusCompDMAudioProcessorEditor (BusCompDMAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p), content (p)
{
    addAndMakeVisible (content);
    content.onHeightChanged = [this] (int h) { updateSize (h); };

    constrainer.setMinimumSize (610, 120);
    constrainer.setMaximumSize (2440, 1000);
    setConstrainer (&constrainer);
    setResizable (true, true);

    logicalH = content.getHeight();
    const float s = juce::jlimit (0.5f, 2.0f, audioProcessor.uiScale.load());
    constrainer.setFixedAspectRatio ((double) kW / (double) logicalH);
    setSize (juce::roundToInt ((float) kW * s), juce::roundToInt ((float) logicalH * s));
}

void BusCompDMAudioProcessorEditor::updateSize (int h)
{
    logicalH = h;
    const float s = getWidth() > 0 ? (float) getWidth() / (float) kW : 1.0f;
    constrainer.setFixedAspectRatio ((double) kW / (double) h);
    setSize (juce::roundToInt ((float) kW * s), juce::roundToInt ((float) h * s));
}

void BusCompDMAudioProcessorEditor::resized()
{
    const float s = (float) getWidth() / (float) kW;
    audioProcessor.uiScale.store (s);
    content.setUiScale (s);
    content.setTransform (juce::AffineTransform::scale (s));
    content.setTopLeftPosition (0, 0);
}
