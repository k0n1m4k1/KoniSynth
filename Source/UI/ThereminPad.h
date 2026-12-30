// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

// UI: pad del theremin. X = distancia de la mano a la antena de tono (Physical) o tono lineal (Ideal); Y = volumen.
// La rejilla marca dónde suena cada semitono según el modelo activo, incluido el descenso de tono por el
// acoplamiento (frecuencia audible = √(Δf² - Lock²)); la zona sombreada es la de enganche (silencio).
// Pulsar y arrastrar toca; soltar lleva el volumen a 0 (la mano se aleja de la antena). Snap, Transition, Path, Hold, lo que
// mueve Y y el menú son los de todos los pads (UI/PadControls.h).
// Escribe los parámetros como gestos, así el DAW puede grabarlos como automatización.
class ThereminPad : public juce::Component
{
public:
    explicit ThereminPad (APVTS& s)
        : state (s),
          pitch  (*s.getParameter ("thereminPitch"),  [this] (float v) { pitchValue = v;  refresh(); }),
          volume (*s.getParameter ("thereminVolume"), [this] (float v) { volumeValue = v; refresh(); }),
          range  (*s.getParameter ("thereminRange"),  [this] (float v) { rangeValue = v;  refresh(); }),
          model  (*s.getParameter ("thereminModel"),  [this] (float v) { physical = v < 0.5f; refresh(); }),
          fieldP (*s.getParameter ("thereminField"),  [this] (float v) { fieldValue = v;  refresh(); }),
          lock   (*s.getParameter ("thereminLock"),   [this] (float v) { lockValue = v;   refresh(); }),
          zero   (*s.getParameter ("thereminZero"),   [this] (float v) { zeroValue = v;   refresh(); }),
          controls (*this, dynamic_cast<KoniSynthProcessor&> (s.processor), "thereminPitch", "thereminVolume",
                    [] { return PadHand::Range { 0.0f, 1.0f }; }, [this] { refresh(); })
    {
        for (auto* a : { &pitch, &volume, &range, &model, &fieldP, &lock, &zero })
            a->sendInitialUpdate();
        setMouseCursor (juce::MouseCursor::CrosshairCursor);
    }

    PadControls& getControls() { return controls; }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        g.setOrigin (0, PadControls::stripHeight); // el pad va bajo la franja de las teclas
        const auto r = getLocalBounds().withTrimmedBottom (PadControls::stripHeight).toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (r, 0.0f);
        // Antenas dibujadas (decorado): la de tono, vertical y cromada, en el borde derecho (la distancia X se mide hacia
        // ella); el lazo de volumen a la izquierda, tenue para no tapar la rejilla
        {
            const auto rod = juce::Rectangle<float> (8.0f, r.getHeight() - 8.0f).withPosition (r.getRight() - 14.0f, r.getY() + 4.0f);
            juce::ColourGradient chrome (juce::Colour (0xff777777), rod.getX(), 0.0f, juce::Colour (0xff888888), rod.getRight(), 0.0f, false);
            chrome.addColour (0.45, juce::Colour (0xfff2f2f2));
            g.setGradientFill (chrome);
            g.fillRoundedRectangle (rod, 4.0f);
            const auto loopH = juce::jmin (r.getHeight() * 0.6f, 120.0f);
            g.setColour (juce::Colour (0xffc8c8c8).withAlpha (0.35f));
            g.drawEllipse (juce::Rectangle<float> (loopH * 0.55f, loopH).withCentre ({ r.getX() + 6.0f + loopH * 0.3f, r.getCentreY() }), 4.0f);
        }
        g.setFont (juce::FontOptions (12.0f));

        configureField();

        auto xToPixel = [&r] (double x) { return r.getX() + r.getWidth() * (float) x; };

        // Zona de enganche: entre el punto de batido cero y donde el batido alcanza Lock
        if (physical && lockValue > 0.0f)
        {
            const auto xZero = juce::jlimit (0.0, 1.0, ThereminField::xForDistance (zeroValue));
            const auto xLock = field.xForBeat (lockValue);
            if (xLock > xZero)
            {
                g.setColour (juce::Colour (0xffc84242).withAlpha (0.15f));
                g.fillRect (juce::Rectangle<float>::leftTopRightBottom (xToPixel (xZero), r.getY(), xToPixel (xLock), r.getBottom()));
                g.setColour (juce::Colours::white.withAlpha (0.35f));
                g.drawText ("lock", juce::Rectangle<float>::leftTopRightBottom (xToPixel (xZero), r.getBottom() - 16.0f, xToPixel (xLock), r.getBottom()),
                            juce::Justification::centred);
            }
        }

        // Rejilla: una línea por semitono hasta el tono máximo; naturales más visibles que alteraciones; C con etiqueta
        for (int note = 24; note <= 120; ++note)
        {
            const auto x = xOfNote (note);
            if (x < 0.0)
                continue;

            const auto px = xToPixel (x);
            const auto isC = note % 12 == 0;
            const auto isSharp = juce::MidiMessage::getMidiNoteName (note, true, false, 4).contains ("#");

            g.setColour (juce::Colours::white.withAlpha (isC ? 0.45f : (isSharp ? 0.06f : 0.16f)));
            g.drawVerticalLine (juce::roundToInt (px), r.getY(), r.getBottom());

            if (isC)
                g.drawText (juce::MidiMessage::getMidiNoteName (note, true, true, 4),
                            juce::Rectangle<float> (px + 3.0f, r.getBottom() - 16.0f, 40.0f, 14.0f), juce::Justification::left);
        }

        controls.paintMarks (g, r);
        controls.paintFingers (g, r);

        if (! held && volumeValue <= 0.0f)
        {
            g.setColour (juce::Colours::white.withAlpha (0.35f));
            g.drawText (physical ? "Click & drag: X = hand distance (antenna on the right), Y = volume. Right-click: options"
                                 : "Click & drag: X = pitch, Y = volume. Right-click: options",
                        r, juce::Justification::centred);
            return;
        }

        const juce::Point<float> c (xToPixel (pitchValue), r.getBottom() - controls.getVertical().position() * r.getHeight());
        g.setColour (juce::Colour (0xff42a2c8));
        g.drawVerticalLine (juce::roundToInt (c.x), r.getY(), r.getBottom());
        g.fillEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (c));
    }

    // Destruido con el ratón pulsado (la copia flotante se cierra si cambia el motor por el host, el agente o MIDI): suelta
    // como mouseUp, para no dejar un gesto abierto ni el theremin sonando sin mano
    ~ThereminPad() override { release(); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
            return controls.showMenu (e);
        held = true;
        controls.begin();
        update (e);
    }

    void mouseDrag (const juce::MouseEvent& e) override { if (held) update (e); }

    void mouseUp (const juce::MouseEvent&) override { release(); }

    void resized() override { controls.resized(); }

private:
    void refresh()
    {
        controls.setReading (readingText());
        repaint();
    }

    void release()
    {
        if (! held)
            return; // clic derecho (menú): no hubo gesto
        held = false;
        controls.end();
    }

    void update (const juce::MouseEvent& e)
    {
        const auto hand = juce::jlimit (0.0f, 1.0f, e.position.x / (float) getWidth());
        const auto padHeight = (float) juce::jmax (1, getHeight() - PadControls::stripHeight);
        const auto y = juce::jlimit (0.0f, 1.0f, 1.0f - (e.position.y - (float) PadControls::stripHeight) / padHeight);
        controls.move (controls.isSnapOn() ? snapped (hand) : hand, y);
    }

    juce::String readingText()
    {
        configureField();
        // Lectura del tono estático en la posición del pad (sin glide, LFO ni deriva)
        juce::String reading;
        double hz;
        if (physical)
        {
            const auto beat = std::abs (field.beatAt (ThereminField::distanceForX (pitchValue)));
            hz = beat > lockValue ? std::sqrt (beat * beat - (double) lockValue * lockValue) : 0.0;
            reading << juce::String (ThereminField::distanceForX (pitchValue), 1) << " cm   ";
        }
        else
        {
            hz = Theremin::lowHz * std::exp2 (rangeValue * pitchValue);
        }

        if (hz >= 20.0)
        {
            const auto midi = 69.0 + 12.0 * std::log2 (hz / 440.0);
            const auto nearest = juce::roundToInt (midi);
            const auto cents = juce::roundToInt (100.0 * (midi - nearest));
            reading << juce::MidiMessage::getMidiNoteName (nearest, true, true, 4)
                    << (cents >= 0 ? " +" : " ") << cents << " ct   " << juce::String (hz, 1) << " Hz";
        }
        else
        {
            reading << (hz > 0.0 ? "sub-audio" : "locked");
        }
        reading << "   vol " << juce::roundToInt (volumeValue * 100.0f) << " %";
        if (! controls.getVertical().movesLevel())
            reading << "   " << controls.getVertical().text();
        return reading;
    }

    double topHz() const { return (double) Theremin::lowHz * std::exp2 ((double) rangeValue); }
    void configureField() { field.configure (topHz(), fieldValue, zeroValue); }

    double xOfNote (int note) const // 0..1, con el campo configurado; negativo si el modelo no llega a ella
    {
        const auto hz = 440.0 * std::exp2 ((note - 69) / 12.0);
        if (hz > topHz() * 1.0001)
            return -1.0;
        if (physical)
            return field.xForBeat (std::sqrt (hz * hz + (double) lockValue * lockValue)); // batido necesario para oír hz
        return note < Theremin::lowNote ? -1.0 : (note - Theremin::lowNote) / (12.0 * rangeValue);
    }

    float snapped (float hand) // la nota más cercana a la mano, de la escala del pie si está encendida
    {
        configureField();
        const auto scaleMask = ScaleBar::info (state).first;
        auto best = -1.0;
        for (int note = 24; note <= 120; ++note)
        {
            const auto x = xOfNote (note);
            if (x >= 0.0 && PadHand::isInScale (note, scaleMask) && (best < 0.0 || std::abs (x - hand) < std::abs (best - hand)))
                best = x;
        }
        return best < 0.0 ? hand : (float) best;
    }

    float pitchValue = 0.5f, volumeValue = 0.0f, rangeValue = 3.0f, fieldValue = 10.0f, lockValue = 12.0f, zeroValue = 60.0f;
    bool physical = true, held = false;
    ThereminField field;
    APVTS& state; // antes de los attachments: orden de inicialización
    juce::ParameterAttachment pitch, volume, range, model, fieldP, lock, zero;
    PadControls controls;
};
