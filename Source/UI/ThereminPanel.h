// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (JUCE ya incluido). No es una cabecera independiente.
#pragma once

//==============================================================================
// Botón lateral FLOAT (Theremin y Stylophone): franja vertical junto al pad con el rótulo girado. Lleva el pad a su propia
// ventana (el del panel sigue tocando); encendido mientras la ventana está abierta. Lo conecta el editor (onClick, estado)
struct FloatPadButton : juce::Button
{
    FloatPadButton() : juce::Button ("FLOAT")
    {
        setTooltip ("Float pad: open the pad in its own resizable window (the one here keeps working). Click again or close "
                    "the window to close it.");
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        const auto r = getLocalBounds().toFloat().reduced (2.0f);
        const auto on = getToggleState();
        g.setColour (juce::Colour (on ? 0xff2e4a5a : 0xff26262a).brighter (down ? 0.25f : over ? 0.12f : 0.0f));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (juce::Colour (on ? 0xff42a2c8 : 0xff5a5a60));
        g.drawRoundedRectangle (r, 4.0f, 1.2f);
        // Rótulo girado 90° (de abajo arriba), centrado en la franja
        juce::Graphics::ScopedSaveState s (g);
        g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, r.getCentreX(), r.getCentreY()));
        g.setColour (on ? juce::Colour (0xffe4f4ff) : juce::Colour (0xffbdbdbd));
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText ("FLOAT", juce::Rectangle<float> (r.getHeight(), r.getWidth()).withCentre (r.getCentre()), juce::Justification::centred, false);
    }
};

//==============================================================================
// UI: panel del motor Theremin con la estética de un theremin de antena vertical actual (foto de referencia en
// User/Theremin/Panel): listones de madera clara arriba y abajo, frontal negro con tapas laterales gris oscuro, perillas de
// tapa de aluminio, rótulos blancos en mayúsculas y la placa con el nombre en un recuadro (aquí sobre la rejilla del
// altavoz, como en los paneles del Stylophone). Los mandos del sonido a la izquierda; a su derecha, el LFO 1 en un bloque
// (antes LFO 1 y Mod Patch aparte): pantalla cuadrada de todo el alto; a su lado, arriba los interruptores LFO y
// VIBRATO / TREMOLO (lfoTarget; Filter no actúa en el Theremin) y abajo RATE y DEPTH, una al lado de la otra. Shape y Sync no se muestran: el Theremin no los lee (Engines/Theremin.h). La rejilla
// rellena el ancho que sobra. El pad (ThereminPad, del editor) va dentro del frontal, abajo y a todo el ancho entre las
// tapas: el aparato es una sola pieza
class ThereminPanel : public juce::Component, public RackSurface
{
public:
    explicit ThereminPanel (APVTS& s)
        : lfoView (s, false),
          lfoOn (s, "lfoOn", "LFO", { "OFF", "ON" }),
          target (s, "lfoTarget", "", { "VIBRATO", "TREMOLO" }, { 0, 1 })
    {
        static const char* ids[] = { "thereminRange", "thereminGlide", "thereminTone", "thereminField", "thereminLock", "thereminZero", "drift" };
        static const char* names[] = { "RANGE", "GLIDE", "TONE", "FIELD", "LOCK", "ZERO", "DRIFT" };
        for (int i = 0; i < 7; ++i)
        {
            knobs.push_back (std::make_unique<Knob> (s, ids[i], names[i]));
            addAndMakeVisible (*knobs.back());
        }
        rate = std::make_unique<Knob> (s, "lfoRate", "RATE");
        depth = std::make_unique<Knob> (s, "lfoDepth", "DEPTH");
        for (auto* c : std::initializer_list<juce::Component*> { &lfoView, &lfoOn, &target, rate.get(), depth.get(), &floatButton })
            addAndMakeVisible (*c);
        getProperties().set ("darkSurface", true); // frontal oscuro: rótulos de las perillas en blanco también en el skin claro (Knob)
    }

    FloatPadButton floatButton; // en la tapa derecha, a la altura del pad (lo conecta el editor)

    // Ancho mínimo: tapas (2 × 56), 7 perillas de 92 px, el bloque LFO (pantalla y columna de 224 px) y la rejilla mínima
    static constexpr int minWidth = 1240;

    // Pad del editor (ThereminPad): dentro del frontal, bajo los mandos
    void setPad (ThereminPad& p)
    {
        pad = &p;
        addAndMakeVisible (p);
        resized();
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        const auto r = getLocalBounds().toFloat();
        // Listones de madera clara (veta procedimental con semilla fija: igual en cada repintado)
        for (auto rail : { r.withHeight (railH), r.withTrimmedTop (r.getHeight() - railH) })
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe6bc93), 0.0f, rail.getY(), juce::Colour (0xffb67d4f), 0.0f, rail.getBottom(), false));
            g.fillRoundedRectangle (rail, 3.0f);
            juce::Random rnd (7);
            g.setColour (juce::Colour (0xff8a5530).withAlpha (0.22f));
            for (int k = 0; k < 14; ++k)
            {
                const auto y = rail.getY() + 2.0f + rnd.nextFloat() * (rail.getHeight() - 4.0f);
                g.drawLine (rail.getX() + 4.0f, y, rail.getRight() - 4.0f, y + rnd.nextFloat() * 2.0f - 1.0f, 0.8f);
            }
        }
        const auto front = r.withTrimmedTop (railH).withTrimmedBottom (railH);
        g.setColour (juce::Colour (0xff141414));
        g.fillRect (front);
        // Tapas laterales gris oscuro con su junta
        for (auto cap : { front.withWidth (capW), front.withTrimmedLeft (front.getWidth() - capW) })
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2b2b2d), cap.getX(), cap.getY(), juce::Colour (0xff1c1c1e), cap.getX(), cap.getBottom(), false));
            g.fillRect (cap);
        }
        g.setColour (juce::Colour (0xff3d3d40));
        g.fillRect (front.getX() + capW, front.getY(), 3.0f, front.getHeight());
        g.fillRect (front.getRight() - capW - 3.0f, front.getY(), 3.0f, front.getHeight());
        // Separador entre el sonido y el LFO, y rótulo LFO
        g.setColour (juce::Colour (0xff4a4a4e));
        g.fillRect (separatorX, inner.getY() + 8.0f, 2.0f, inner.getHeight() - 16.0f);
        // Rejilla del altavoz (alambre oscuro) con la placa del nombre encima
        if (grille.getWidth() > 40.0f)
        {
            g.setColour (juce::Colour (0xff0b0b0b));
            g.fillRect (grille);
            g.setColour (juce::Colour (0xff3a3a3c));
            for (auto x = grille.getX() + 3.0f; x < grille.getRight(); x += 9.0f)
                g.drawVerticalLine (juce::roundToInt (x), grille.getY(), grille.getBottom());
            for (auto y = grille.getY() + 3.0f; y < grille.getBottom(); y += 6.0f)
                g.fillRect (grille.getX(), y, grille.getWidth(), 1.6f);
            const auto plate = juce::Rectangle<float> (juce::jmin (260.0f, grille.getWidth() - 30.0f), 40.0f)
                                   .withCentre ({ grille.getCentreX(), grille.getY() + 44.0f });
            g.setColour (juce::Colour (0xff101010));
            g.fillRoundedRectangle (plate, 3.0f);
            g.setColour (juce::Colour (0xffbdbdbd));
            g.drawRect (plate.reduced (5.0f), 1.2f);
            g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 18.0f, juce::Font::bold)).withExtraKerningFactor (0.18f));
            g.setColour (juce::Colour (0xffe4e4e4));
            g.drawText ("THEREMIN", plate, juce::Justification::centred, false);
        }
    }

    void resized() override
    {
        const auto r = getLocalBounds().toFloat();
        const auto front = r.withTrimmedTop (railH).withTrimmedBottom (railH);
        // Pad: 45 % del frontal (antes, su sección aparte era 0,8 / 1,8 = 44 % del módulo), entre 150 y 340 px
        auto controls = front;
        if (pad != nullptr)
        {
            const auto padH = juce::jlimit (150.0f, 340.0f, front.getHeight() * 0.45f);
            pad->setBounds (front.withTrimmedTop (front.getHeight() - padH).reduced (capW + 3.0f, 0.0f).withTrimmedBottom (8.0f).toNearestInt());
            controls = front.withTrimmedBottom (padH);
            // FLOAT: franja vertical dentro de la tapa derecha, a la altura del pad
            floatButton.setBounds (juce::Rectangle<float> (capW - 20.0f, (float) pad->getHeight())
                                       .withPosition (front.getRight() - capW + 10.0f, (float) pad->getY()).toNearestInt());
        }
        inner = controls.reduced (capW + 14.0f, 10.0f);
        auto area = inner.toNearestInt();
        // Perillas del sonido: celdas de 92 px, dial según el alto (40-64 px), centradas en vertical
        const auto dial = juce::jlimit (40, 64, area.getHeight() - 18 - 22 - 20);
        auto knobsRow = area.removeFromLeft (7 * 92);
        for (size_t i = 0; i < knobs.size(); ++i)
        {
            knobs[i]->maxDialPx = dial;
            knobs[i]->setBounds (knobsRow.removeFromLeft (92));
        }
        area.removeFromLeft (16);
        separatorX = (float) area.getX();
        area.removeFromLeft (18);
        // LFO: pantalla cuadrada de todo el alto y, a su derecha, los dos interruptores arriba (uno bajo otro) y RATE y
        // DEPTH abajo, una al lado de la otra (celdas de 112 px: más dial que apiladas)
        const auto colW = std::max ({ 2 * 112, lfoOn.preferredWidth(), target.preferredWidth() });
        const auto side = std::max (80, std::min (area.getHeight(), area.getWidth() - 14 - colW - 18 - 120)); // cuadrada, todo el alto si cabe
        lfoView.setBounds (area.removeFromLeft (side).withSizeKeepingCentre (side, side));
        area.removeFromLeft (14);
        auto col = area.removeFromLeft (colW);
        auto sw = col.removeFromTop (2 * switchRowH);
        lfoOn.setBounds (sw.removeFromTop (switchRowH).withSizeKeepingCentre (lfoOn.preferredWidth(), lfoOn.preferredHeight()).withX (col.getX()));
        target.setBounds (sw.withSizeKeepingCentre (target.preferredWidth(), target.preferredHeight()).withX (col.getX()));
        col.removeFromTop (4);
        const auto lfoDial = juce::jlimit (40, 72, col.getHeight() - 18 - 22 - 8);
        rate->maxDialPx = depth->maxDialPx = lfoDial;
        rate->setBounds (col.removeFromLeft (col.getWidth() / 2));
        depth->setBounds (col);
        area.removeFromLeft (18);
        grille = area.toFloat();
        repaint();
    }

private:
    static constexpr float railH = 14.0f, capW = 56.0f;
    static constexpr int switchRowH = 30; // alto de cada fila de interruptor del bloque LFO
    std::vector<std::unique_ptr<Knob>> knobs;
    LfoView lfoView;
    PanelSwitch lfoOn, target;
    std::unique_ptr<Knob> rate, depth;
    ThereminPad* pad = nullptr;
    juce::Rectangle<float> inner, grille;
    float separatorX = 0.0f;
};
