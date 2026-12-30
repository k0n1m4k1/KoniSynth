// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (tras UI/ScaleBar.h). No es una cabecera
// independiente.
#pragma once

//==============================================================================
// UI: pad X/Y, el mismo para todos los motores (el Theremin conserva el suyo, con sus antenas). Ocupa el sitio del piano cuando
// el interruptor KEYS / PAD del pie está en PAD, acoplado o en su ventana; el DDSP lo abre además desde su panel.
// X (padX): altura continua, de C1 a C7 o el rango elegido (padLow y padHigh, en el menú), como en un theremin: suena la altura
// exacta bajo la mano y al arrastrar se desliza sin volver a atacar. La rejilla solo orienta. Y (padY): nivel. Las opciones (Snap,
// Transition, Path, Hold, Y moves) y el menú, en PadControls.
// Aquí solo se escriben los parámetros: los hace sonar el hilo de audio (Midi/PadHand.h, o el propio motor en el DDSP), así que
// un mando MIDI o el DAW tocan igual que el ratón.
// Donde cada tecla es un sonido distinto (baterías) no hay altura que deslizar: X recorre los sonidos, una franja por tecla, e
// Y es la fuerza del golpe. Un panel táctil toca ahí
// zonas (UI/TouchpadPanel.h)
class NotePad : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit NotePad (KoniSynthProcessor& processor)
        : koni (processor), state (processor.apvts), ddspZones (processor),
          controls (*this, processor, "padX", "padY", [this] { return range(); }, [this] { refresh(); repaint(); })
    {
        controls.addOwnItems = [this] (juce::PopupMenu& menu) { addRangeItems (menu); };
        setTooltip ("X: continuous pitch, like a theremin. Y: level. Right-click: Snap, Transition, Path, Hold, range, what Y moves and MIDI Learn. Drum kits: one strip per sound.");
        setMouseCursor (juce::MouseCursor::CrosshairCursor);
        refresh();
        startTimerHz (sceneRefreshHz);
    }

    // Destruido con el ratón pulsado (cambia el motor por el host, el agente o MIDI): no deja la nota sonando ni el gesto abierto
    ~NotePad() override
    {
        stopTimer();
        release();
    }

    PadControls& getControls() { return controls; }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // el pad es una pantalla: sus colores, también en el skin claro
        g.setOrigin (0, PadControls::stripHeight);
        g.reduceClipRegion (0, 0, getWidth(), padHeight());
        g.fillAll (Skin::c (background));
        if (scene.keysPickSounds)
        {
            paintStrips (g);
        }
        else
        {
            paintPitchGrid (g);
            controls.paintMarks (g, padArea());
        }
        paintCursor (g);
        paintHint (g);
        controls.paintFingers (g, padArea());
    }

    void resized() override { controls.resized(); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (scene.keysPickSounds)
        {
            if (e.mods.isPopupMenu())
                showDrumMenu();
            else
                strikeAt (e.position);
            return;
        }
        if (e.mods.isPopupMenu())
        {
            controls.showMenu (e);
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
    static constexpr int sceneRefreshHz = 20;
    static constexpr juce::uint32 background = 0xff060b0f, cursorColour = 0xff42a2c8, warningText = 0xffe0a84a;
    static constexpr juce::uint32 zoneTints[] = { 0xffe0a040, 0xff5cc07a, 0xff5aa0e0, 0xffc070d0 }; // una por zona, en ciclo
    static constexpr float rowHeight = 16.0f, cursorDiameter = 14.0f;
    static constexpr float zoneRuleY = 4.0f, zoneNameHeight = 20.0f, zoneMargin = 6.0f;

    // Lo que se dibuja; se lee a 20 Hz y solo se repinta si cambia
    struct Scene
    {
        bool keysPickSounds = false;
        int lowNote = 24, highNote = 96;
        int scaleMask = 0, scaleRoot = 0; // ScaleBar::info: máscara 0, sin escala
        bool sounding = false;
        float pitch = 60.0f, vertical = 0.0f;
        juce::String verticalText;
        DdspPadZones::Scene ddsp;
        bool isSilent = false;            // DDSP sin modelo
        bool operator== (const Scene&) const = default;
    };

    static juce::String noteName (int note) { return juce::MidiMessage::getMidiNoteName (note, true, true, 4); }
    static juce::Font textFont() { return juce::Font (juce::FontOptions (12.0f)); }
    static juce::Font zoneFont() { return juce::Font (juce::FontOptions (15.0f, juce::Font::bold)); }

    Scene readScene() const
    {
        Scene latest;
        latest.keysPickSounds = CommonControls::keysPickSounds (state);
        if (latest.keysPickSounds)
        {
            std::tie (latest.lowNote, latest.highNote) = soundRange();
            return latest;
        }
        latest.sounding = controls.isSounding();
        latest.lowNote = (int) range().low;
        latest.highNote = (int) range().high;
        latest.pitch = range().pitchOf (controls.pitchPosition());
        latest.vertical = controls.getVertical().position();
        latest.verticalText = verticalText (latest.vertical);
        std::tie (latest.scaleMask, latest.scaleRoot) = ScaleBar::info (state);
        if ((int) state.getRawParameterValue ("engine")->load() != ddspEngineIndex)
            return latest;
        latest.ddsp = ddspZones.read();
        latest.isSilent = ! latest.ddsp.loaded;
        if (latest.ddsp.scaleMask != 0) // con Auto Harmony manda su escala
        {
            latest.scaleMask = latest.ddsp.scaleMask;
            latest.scaleRoot = latest.ddsp.scaleRoot;
        }
        return latest;
    }

    juce::String verticalText (float vertical) const
    {
        if (! controls.getVertical().movesLevel())
            return controls.getVertical().text();
        return vertical > 0.0f ? "level " + juce::String (PadHand::levelDb (vertical), 1) + " dB" : juce::String();
    }

    // El pad va bajo la franja de las teclas: todo lo suyo se cuenta desde ahí
    int padHeight() const { return juce::jmax (1, getHeight() - PadControls::stripHeight); }
    juce::Rectangle<float> padArea() const { return { 0.0f, 0.0f, (float) getWidth(), (float) padHeight() }; }
    float heightOf (juce::Point<float> position) const // 0, abajo
    {
        return 1.0f - (position.y - (float) PadControls::stripHeight) / (float) padHeight();
    }

    //==========================================================================
    // Altura
    int octaveOf (const char* parameterId) const { return juce::roundToInt (state.getRawParameterValue (parameterId)->load()); }
    PadHand::Range range() const { return PadHand::Range::fromOctaves (octaveOf ("padLow"), octaveOf ("padHigh")); }

    void setOctave (const char* parameterId, int octave) // lo que suena y las marcas conservan su altura
    {
        auto& parameter = *state.getParameter (parameterId);
        controls.keepPitchWhile ([&parameter, octave]
        {
            parameter.beginChangeGesture();
            parameter.setValueNotifyingHost (parameter.convertTo0to1 ((float) octave));
            parameter.endChangeGesture();
        });
    }

    void addRangeItems (juce::PopupMenu& menu)
    {
        const auto addNotes = [this, &menu] (const char* parameterId, const juce::String& name, auto isAllowed)
        {
            const auto& parameter = *state.getParameter (parameterId);
            const auto notes = parameter.getAllValueStrings();
            juce::PopupMenu list;
            for (int octave = 0; octave < notes.size(); ++octave)
                list.addItem (notes[octave], isAllowed (octave), octave == octaveOf (parameterId),
                              [safe = juce::Component::SafePointer<NotePad> (this), parameterId, octave]
                              {
                                  if (safe != nullptr)
                                      safe->setOctave (parameterId, octave);
                              });
            menu.addSubMenu (name + ": " + parameter.getCurrentValueAsText(), list);
        };
        addNotes ("padLow", "Lowest note", [highest = octaveOf ("padHigh")] (int octave) { return octave < highest; });
        addNotes ("padHigh", "Highest note", [lowest = octaveOf ("padLow")] (int octave) { return octave > lowest; });
    }

    float xOfPitch (float pitch) const
    {
        return (float) getWidth() * (pitch - (float) scene.lowNote) / (float) (scene.highNote - scene.lowNote);
    }

    float snapped (float pitch) const
    {
        return (float) juce::jlimit (scene.lowNote, scene.highNote, PadHand::nearestInScale (pitch, scene.scaleMask));
    }

    void moveTo (juce::Point<float> position)
    {
        const auto across = juce::jlimit (0.0f, 1.0f, position.x / (float) juce::jmax (1, getWidth()));
        const auto up = juce::jlimit (0.0f, 1.0f, heightOf (position));
        controls.move (controls.isSnapOn() ? range().positionOf (snapped (range().pitchOf (across))) : across, up);
        refresh();
    }

    void release()
    {
        if (held)
            controls.end();
        held = false;
        strike (PadHand::noNote, 0.0f);
    }

    //==========================================================================
    // Baterías: las teclas que recomienda el preset, al menos dos octavas (los de secuencia recomiendan una tecla)
    std::pair<int, int> soundRange() const
    {
        constexpr int minimumSpan = 24, defaultLow = 36, defaultHigh = 84;
        const int low = state.state.getProperty (PresetManager::playLowProp, -1);
        const int high = state.state.getProperty (PresetManager::playHighProp, -1);
        if (low < 0 || high < low)
            return { defaultLow, defaultHigh };
        const auto span = juce::jmax (minimumSpan, high - low);
        const auto start = juce::jlimit (0, 127 - span, (low + high - span) / 2);
        return { start, start + span };
    }

    void showDrumMenu()
    {
        juce::PopupMenu menu;
        menu.addItem ("Touchpad...", [safe = juce::Component::SafePointer<NotePad> (this)]
        {
            if (safe != nullptr)
                safe->controls.openTouchpad();
        });
        menu.showMenuAsync ({});
    }

    float stripWidth() const { return (float) getWidth() / (float) (scene.highNote - scene.lowNote + 1); }

    void strikeAt (juce::Point<float> position)
    {
        constexpr float softest = 0.05f;
        const auto strip = (int) std::floor (position.x / juce::jmax (1.0f, stripWidth()));
        strike (juce::jlimit (scene.lowNote, scene.highNote, scene.lowNote + strip), juce::jlimit (softest, 1.0f, heightOf (position)));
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
        controls.setReading (readingText());
        repaint();
    }

    //==========================================================================
    // Dibujo
    void paintPitchGrid (juce::Graphics& g) const // orientación: la altura exacta de cada nota, y las zonas del DDSP debajo
    {
        for (size_t index = 0; index < scene.ddsp.zones.size(); ++index)
            paintZone (g, scene.ddsp.zones[index], zoneTints[index % std::size (zoneTints)]);
        for (int note = scene.lowNote; note <= scene.highNote; ++note)
        {
            const auto isRoot = scene.scaleMask != 0 && note % 12 == scene.scaleRoot;
            const auto x = xOfPitch ((float) note);
            g.setColour (isRoot ? Skin::accent().withAlpha (0.85f) : Skin::white().withAlpha (lineAlpha (note)));
            g.drawVerticalLine (juce::roundToInt (x), 0.0f, (float) padHeight());
            paintOctaveName (g, note, x);
        }
    }

    float lineAlpha (int note) const
    {
        if (scene.scaleMask != 0)
            return PadHand::isInScale (note, scene.scaleMask) ? 0.26f : 0.05f;
        if (note % 12 == 0)
            return 0.45f;
        return juce::MidiMessage::isMidiNoteBlack (note) ? 0.06f : 0.16f;
    }

    void paintZone (juce::Graphics& g, const DdspPadZones::Zone& zone, juce::uint32 colour) const
    {
        const auto left = juce::jmax (0.0f, xOfPitch (zone.fromNote)), right = juce::jmin ((float) getWidth(), xOfPitch (zone.toNote));
        if (right <= left)
            return; // fuera del rango del pad
        const auto tint = Skin::c (colour);
        g.setColour (tint.withAlpha (zone.sounding ? 0.30f : 0.13f));
        g.fillRect (left, 0.0f, right - left, (float) padHeight());
        g.setColour (tint.withAlpha (zone.sounding ? 1.0f : 0.55f));
        g.fillRect (left, zoneRuleY, right - left, zone.sounding ? 3.0f : 1.5f);

        const juce::Rectangle<float> nameArea (left + zoneMargin, zoneRuleY + zoneMargin, right - left - zoneMargin, zoneNameHeight);
        g.setFont (zoneFont());
        g.setColour (Skin::white().withAlpha (zone.sounding ? 1.0f : 0.75f));
        g.drawText (fittingName (zone, nameArea.getWidth() - zoneMargin), nameArea, juce::Justification::centredLeft, false);
    }

    static juce::String fittingName (const DdspPadZones::Zone& zone, float room)
    {
        const auto fits = [room] (const juce::String& text) { return juce::GlyphArrangement::getStringWidth (zoneFont(), text) <= room; };
        const auto full = zone.name + "  " + zone.detail;
        if (fits (full))
            return full;
        return fits (zone.name) ? zone.name : zone.brief;
    }

    void paintStrips (juce::Graphics& g) const // una por sonido, más clara en las teclas blancas
    {
        for (int note = scene.lowNote; note <= scene.highNote; ++note)
        {
            const juce::Rectangle<float> strip (stripWidth() * (float) (note - scene.lowNote), 0.0f, stripWidth(), (float) padHeight());
            g.setColour (Skin::white().withAlpha (juce::MidiMessage::isMidiNoteBlack (note) ? 0.035f : 0.11f));
            g.fillRect (strip);
            if (note == struckNote)
            {
                g.setColour (Skin::c (cursorColour).withAlpha (0.45f));
                g.fillRect (strip);
            }
            g.setColour (Skin::white().withAlpha (0.10f));
            g.drawVerticalLine (juce::roundToInt (strip.getX()), 0.0f, strip.getBottom());
            paintOctaveName (g, note, strip.getX());
        }
    }

    void paintOctaveName (juce::Graphics& g, int note, float x) const
    {
        if (note % 12 != 0)
            return;
        constexpr float width = 40.0f, gap = 3.0f;
        const auto isLast = x + width > (float) getWidth(); // el del borde derecho va a la izquierda de su línea
        const juce::Rectangle<float> area (isLast ? x - width - gap : x + gap, (float) padHeight() - rowHeight, width, rowHeight);
        g.setColour (Skin::white().withAlpha (0.6f));
        g.setFont (textFont());
        g.drawText (noteName (note), area, isLast ? juce::Justification::centredRight : juce::Justification::centredLeft, false);
    }

    void paintCursor (juce::Graphics& g) const
    {
        if (! scene.sounding)
            return;
        const juce::Point<float> hand (xOfPitch (scene.pitch), (1.0f - scene.vertical) * (float) padHeight());
        g.setColour (Skin::c (cursorColour));
        g.drawVerticalLine (juce::roundToInt (hand.x), 0.0f, (float) padHeight());
        g.fillEllipse (juce::Rectangle<float> (cursorDiameter, cursorDiameter).withCentre (hand));
    }

    juce::String pitchText() const
    {
        const auto nearest = juce::roundToInt (scene.pitch);
        const auto cents = juce::roundToInt (100.0f * (scene.pitch - (float) nearest));
        const auto hertz = 440.0 * std::exp2 (((double) scene.pitch - 69.0) / 12.0);
        return noteName (nearest) + (cents >= 0 ? " +" : " ") + juce::String (cents) + " ct   " + juce::String (hertz, 1) + " Hz";
    }

    juce::String readingText() const
    {
        juce::StringArray parts;
        if (struckNote != PadHand::noNote)
            parts.add (noteName (struckNote));
        if (scene.sounding)
            parts.add (pitchText());
        parts.add (scene.verticalText);
        parts.add (scene.ddsp.remark);
        parts.removeEmptyStrings();
        return parts.joinIntoString ("   ");
    }

    void paintHint (juce::Graphics& g) const
    {
        if (scene.sounding || struckNote != PadHand::noNote)
            return;
        auto hint = "Click & drag: X = pitch, Y = " + controls.getVertical().name().toLowerCase() + ". Right-click: options";
        if (scene.keysPickSounds)
            hint = "Click & drag: X = sounds, Y = force. TOUCHPAD: play with your fingers";
        if (scene.isSilent)
            hint = "No model loaded for this family: the pad is silent";
        g.setFont (textFont());
        g.setColour (scene.isSilent ? Skin::c (warningText) : Skin::white().withAlpha (0.4f));
        g.drawText (hint, padArea(), juce::Justification::centred, true);
    }

    //==========================================================================
    void refresh()
    {
        auto latest = readScene();
        if (latest == scene)
            return;
        scene = std::move (latest);
        controls.showPitchKeys (! scene.keysPickSounds);
        controls.setReading (readingText());
        repaint();
    }

    void timerCallback() override
    {
        if (struckNote == PadHand::noNote) // con un sonido pulsado, sus franjas no cambian bajo la mano
            refresh();
    }

    static constexpr int ddspEngineIndex = 18;

    KoniSynthProcessor& koni;
    APVTS& state;
    DdspPadZones ddspZones;
    Scene scene;
    PadControls controls;
    bool held = false;
    int struckNote = PadHand::noNote; // el sonido pulsado en una batería
};
