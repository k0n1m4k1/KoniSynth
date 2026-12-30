// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (tras UI/PadControls.h). No es una cabecera
// independiente.
#pragma once

//==============================================================================
// Lo que un tipo de motor aporta al pad X/Y: qué parámetros mueve, qué altura hay en cada punto de X y su dibujo. Las
// hay para los motores que se tocan por notas (UI/NoteFace.h) y para el Theremin (UI/ThereminFace.h)
class PadFace
{
public:
    virtual ~PadFace() = default;

    virtual const char* pitchId() const = 0; // parámetros de X y de Y
    virtual const char* levelId() const = 0;
    virtual PadHand::Range range() const = 0; // lo que abarca X, para conservar la altura si cambia

    virtual bool refresh (const PadControls& controls) = 0; // relee lo que dibuja; true si ha cambiado
    virtual void paint (juce::Graphics& g, juce::Rectangle<float> area) const = 0;
    virtual float snapped (float across) const = 0; // la posición de la nota más cercana, de 0 a 1
    virtual juce::String reading (const PadControls& controls) const = 0;
    virtual juce::String hint (const PadControls& controls) const = 0;
    virtual juce::Colour hintColour() const { return Skin::white().withAlpha (0.4f); }
    virtual void addMenuItems (juce::PopupMenu&, PadControls&, juce::Component&) {} // las propias del motor

    // Donde cada tecla es un sonido distinto (baterías) no hay altura que deslizar: X elige el sonido e Y la fuerza
    virtual bool picksSounds() const { return false; }
    virtual int soundAt (float) const { return PadHand::noNote; }
    virtual void paintStruck (juce::Graphics&, juce::Rectangle<float>, int) const {}
};

//==============================================================================
// UI: pad X/Y, el mismo para todos los motores. Ocupa el sitio del piano cuando el interruptor KEYS / PAD del pie está
// en PAD, acoplado o en su ventana; el del Theremin va además en su panel, y el DDSP lo abre desde el suyo. X: altura
// continua: suena la altura exacta bajo la mano y al arrastrar se desliza sin volver a atacar. Y: nivel. Las opciones
// (Snap, Transition, Path, Hold, Y moves), el menú y el panel táctil, en PadControls. Aquí solo se escriben los
// parámetros, como gestos: los hace sonar el hilo de audio (Midi/PadHand.h o el propio motor), así que un mando MIDI o
// el DAW tocan igual que el ratón y se pueden grabar
class XyPad : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    XyPad (KoniSynthProcessor& processor, std::unique_ptr<PadFace> faceToShow)
        : koni (processor), face (std::move (faceToShow)),
          controls (*this, processor, face->pitchId(), face->levelId(), [this] { return face->range(); },
                    [this] { refresh(); repaint(); })
    {
        controls.addOwnItems = [this] (juce::PopupMenu& menu) { face->addMenuItems (menu, controls, *this); };
        setTooltip ("X: continuous pitch, like a theremin. Y: level. Right-click: Snap, Transition, Path, Hold, range, "
                    "what Y moves and MIDI Learn. Drum kits: one strip per sound.");
        setMouseCursor (juce::MouseCursor::CrosshairCursor);
        refresh();
        startTimerHz (refreshHz);
    }

    // Destruido con el ratón pulsado (cambia el motor por el host, el agente o MIDI): no deja la nota sonando ni el
    // gesto abierto
    ~XyPad() override
    {
        stopTimer();
        release();
    }

    PadControls& getControls() { return controls; }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // el pad es una pantalla: sus colores, también en el skin claro
        g.setOrigin (0, PadControls::stripHeight); // va bajo la franja de las teclas
        const auto area = padArea();
        g.reduceClipRegion (area.toNearestInt());
        face->paint (g, area);
        if (face->picksSounds())
            face->paintStruck (g, area, struckNote);
        else
            controls.paintMarks (g, area);
        if (isPlaying())
            paintCursor (g, area);
        else
            paintHint (g, area);
        controls.paintFingers (g, area);
    }

    void resized() override { controls.resized(); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
        {
            controls.showMenu (e);
            return;
        }
        if (face->picksSounds())
        {
            strikeAt (e.position);
            return;
        }
        held = true;
        controls.begin();
        moveTo (e.position);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (held)
            moveTo (e.position);
        else if (struckNote != PadHand::noNote)
            strikeAt (e.position);
    }

    void mouseUp (const juce::MouseEvent&) override { release(); }

private:
    static constexpr int refreshHz = 20;

    int padHeight() const { return juce::jmax (1, getHeight() - PadControls::stripHeight); }
    juce::Rectangle<float> padArea() const { return { 0.0f, 0.0f, (float) getWidth(), (float) padHeight() }; }
    float acrossOf (juce::Point<float> position) const // 0, a la izquierda
    {
        return juce::jlimit (0.0f, 1.0f, position.x / (float) juce::jmax (1, getWidth()));
    }
    float upOf (juce::Point<float> position) const // 0, abajo
    {
        const auto fromTop = (position.y - (float) PadControls::stripHeight) / (float) padHeight();
        return juce::jlimit (0.0f, 1.0f, 1.0f - fromTop);
    }

    bool isPlaying() const { return held || controls.isSounding() || struckNote != PadHand::noNote; }

    void moveTo (juce::Point<float> position)
    {
        const auto across = acrossOf (position);
        controls.move (controls.isSnapOn() ? face->snapped (across) : across, upOf (position));
        refresh();
    }

    void release()
    {
        if (std::exchange (held, false))
            controls.end();
        strike (PadHand::noNote, 0.0f);
    }

    void strikeAt (juce::Point<float> position)
    {
        constexpr float softest = 0.05f;
        strike (face->soundAt (acrossOf (position)), juce::jmax (softest, upOf (position)));
    }

    void strike (int note, float velocity) // noNote: solo suelta
    {
        constexpr int midiChannel = 1;
        if (note == struckNote)
            return;
        if (struckNote != PadHand::noNote)
            koni.keyboardState.noteOff (midiChannel, struckNote, 0.0f);
        if (note != PadHand::noNote)
            koni.keyboardState.noteOn (midiChannel, note, velocity);
        struckNote = note;
        showReading();
        repaint();
    }

    void showReading()
    {
        if (struckNote != PadHand::noNote)
            controls.setReading (juce::MidiMessage::getMidiNoteName (struckNote, true, true, 4));
        else
            controls.setReading (face->reading (controls));
    }

    void refresh()
    {
        if (! face->refresh (controls))
            return;
        controls.showPitchKeys (! face->picksSounds());
        showReading();
        repaint();
    }

    void timerCallback() override
    {
        if (struckNote == PadHand::noNote) // con un sonido pulsado, sus franjas no cambian bajo la mano
            refresh();
    }

    //==========================================================================
    void paintCursor (juce::Graphics& g, juce::Rectangle<float> area) const
    {
        constexpr float diameter = 14.0f;
        if (face->picksSounds())
            return;
        const auto hand = area.getRelativePoint (controls.pitchPosition(), 1.0f - controls.getVertical().position());
        g.setColour (Skin::c (0xff42a2c8));
        g.drawVerticalLine (juce::roundToInt (hand.x), area.getY(), area.getBottom());
        g.fillEllipse (juce::Rectangle<float> (diameter, diameter).withCentre (hand));
    }

    void paintHint (juce::Graphics& g, juce::Rectangle<float> area) const
    {
        g.setFont (juce::FontOptions (12.0f));
        g.setColour (face->hintColour());
        g.drawText (face->hint (controls), area, juce::Justification::centred, true);
    }

    KoniSynthProcessor& koni;
    std::unique_ptr<PadFace> face; // antes que controls, que pregunta por sus parámetros
    PadControls controls;
    bool held = false;
    int struckNote = PadHand::noNote; // el sonido pulsado en una batería
};
