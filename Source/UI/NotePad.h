// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (tras UI/ScaleBar.h). No es una cabecera
// independiente.
#pragma once

//==============================================================================
// UI: pad X/Y de KEYS para los motores sin pad propio (el Theremin y el DDSP usan el suyo). Ocupa el sitio del piano cuando el
// interruptor KEYS / PAD del pie está en PAD.
// X: notas, una franja por semitono, en el rango recomendado del preset (al menos dos octavas). Pasan por el mismo camino que
// las del piano: Transpose, escala, arpegiador y secuenciador actúan igual. Al cambiar de franja, la nota nueva entra antes de
// soltar la anterior, para que los sonidos Mono o Legato liguen.
// Y: la rueda de modulación o una de las ocho macros (clic derecho); se queda donde se suelta, como la rueda.
class NotePad : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit NotePad (KoniSynthProcessor& processor) : koni (processor), state (processor.apvts)
    {
        scene = readScene();
        setTooltip ("X: notes, one strip per semitone. Y: mod wheel or a macro. Right-click: choose what Y moves, MIDI Learn.");
        setMouseCursor (juce::MouseCursor::CrosshairCursor);
        startTimerHz (sceneRefreshHz);
    }

    // Destruido con el ratón pulsado (cambia el motor por el host, el agente o MIDI): no deja la nota sonando ni el gesto abierto
    ~NotePad() override
    {
        stopTimer();
        release();
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // el pad es una pantalla: sus colores, también en el skin claro
        g.fillAll (Skin::c (background));
        for (int note = scene.lowNote; note <= scene.highNote; ++note)
            paintStrip (g, note);
        paintLevel (g);
        paintReading (g);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
        {
            showMenu (e.getScreenPosition());
            return;
        }
        held = true;
        gestureMacro = macroParameter();
        if (gestureMacro != nullptr)
            gestureMacro->beginChangeGesture();
        update (e.position);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (held)
            update (e.position);
    }

    void mouseUp (const juce::MouseEvent&) override { release(); }

private:
    static constexpr int sceneRefreshHz = 20;
    static constexpr int noNote = -1;
    static constexpr int midiChannel = 1;
    static constexpr float velocity = 0.8f;                 // como las placas del Stylophone: el pad no mide la fuerza
    static constexpr int defaultLow = 48, defaultHigh = 84; // C3-C6, si el preset no recomienda un rango
    static constexpr int minimumSpan = 24;                  // semitonos
    static constexpr int modWheelTarget = 0;                // destino de Y: 0, la rueda; 1-8, esa macro
    static constexpr int macroCount = 8;
    static inline const juce::Identifier verticalTargetProp { "notePadVertical" };

    static constexpr juce::uint32 background = 0xff060b0f, cursorColour = 0xff42a2c8;
    static constexpr float naturalAlpha = 0.11f, sharpAlpha = 0.035f, outOfScaleAlpha = 0.02f, dividerAlpha = 0.10f;
    static constexpr float labelHeight = 16.0f, readingMargin = 8.0f, cursorDiameter = 14.0f;

    // Lo que se dibuja además de la nota tocada; se lee a 20 Hz y solo se repinta si cambia
    struct Scene
    {
        int lowNote = defaultLow, highNote = defaultHigh;
        int scaleMask = 0, scaleRoot = 0; // ScaleBar::info: máscara 0, sin escala
        int verticalTarget = modWheelTarget;
        float level = 0.0f; // 0..1
        bool operator== (const Scene& other) const
        {
            return lowNote == other.lowNote && highNote == other.highNote && scaleMask == other.scaleMask && scaleRoot == other.scaleRoot
                && verticalTarget == other.verticalTarget && juce::approximatelyEqual (level, other.level);
        }
    };

    static juce::String noteName (int note) { return juce::MidiMessage::getMidiNoteName (note, true, true, 4); }

    static juce::String targetName (int target)
    {
        return target == modWheelTarget ? juce::String ("Mod wheel") : "Macro " + juce::String (target);
    }

    // Rango del preset, ensanchado por igual a los dos lados si es muy corto (los presets de secuencia recomiendan una tecla)
    std::pair<int, int> readRange() const
    {
        const int low = state.state.getProperty (PresetManager::playLowProp, -1);
        const int high = state.state.getProperty (PresetManager::playHighProp, -1);
        if (low < 0 || high < low)
            return { defaultLow, defaultHigh };
        const auto span = juce::jmax (minimumSpan, high - low);
        const auto start = juce::jlimit (0, 127 - span, (low + high - span) / 2);
        return { start, start + span };
    }

    Scene readScene() const
    {
        Scene result;
        std::tie (result.lowNote, result.highNote) = readRange();
        std::tie (result.scaleMask, result.scaleRoot) = ScaleBar::info (state);
        result.verticalTarget = juce::jlimit (modWheelTarget, macroCount, (int) state.state.getProperty (verticalTargetProp, modWheelTarget));
        if (const auto* macro = macroParameter (result.verticalTarget))
            result.level = macro->getValue();
        else
            result.level = (float) koni.wheelShown[(size_t) MidiLearn::wheelMod].load (std::memory_order_relaxed) / 127.0f;
        return result;
    }

    // Nulo si Y mueve la rueda de modulación
    juce::RangedAudioParameter* macroParameter (int target) const
    {
        return target == modWheelTarget ? nullptr : state.getParameter ("macro" + juce::String (target));
    }
    juce::RangedAudioParameter* macroParameter() const { return macroParameter (scene.verticalTarget); }

    float stripWidth() const { return (float) getWidth() / (float) (scene.highNote - scene.lowNote + 1); }

    int noteAt (float x) const
    {
        const auto strip = (int) std::floor (x / juce::jmax (1.0f, stripWidth()));
        return juce::jlimit (scene.lowNote, scene.highNote, scene.lowNote + strip);
    }

    juce::Rectangle<float> stripBounds (int note) const
    {
        return { stripWidth() * (float) (note - scene.lowNote), 0.0f, stripWidth(), (float) getHeight() };
    }

    float stripAlpha (int note) const
    {
        const auto inScale = scene.scaleMask == 0 || ((scene.scaleMask >> (note % 12)) & 1) != 0;
        if (! inScale)
            return outOfScaleAlpha;
        return juce::MidiMessage::isMidiNoteBlack (note) ? sharpAlpha : naturalAlpha;
    }

    // Franja de una nota: más clara en las naturales, casi apagada fuera de la escala y con el acento en la tónica
    void paintStrip (juce::Graphics& g, int note) const
    {
        const auto strip = stripBounds (note);
        const auto isRoot = scene.scaleMask != 0 && note % 12 == scene.scaleRoot;
        g.setColour (isRoot ? Skin::accent().withAlpha (0.22f) : Skin::white().withAlpha (stripAlpha (note)));
        g.fillRect (strip);
        if (note == soundingNote)
        {
            g.setColour (Skin::c (cursorColour).withAlpha (0.35f));
            g.fillRect (strip);
        }
        g.setColour (Skin::white().withAlpha (dividerAlpha));
        g.drawVerticalLine (juce::roundToInt (strip.getX()), 0.0f, strip.getBottom());
        if (note % 12 != 0)
            return;
        g.setColour (Skin::white().withAlpha (0.6f));
        g.setFont (juce::FontOptions (12.0f));
        g.drawText (noteName (note), strip.withTop (strip.getBottom() - labelHeight).withWidth (40.0f).translated (3.0f, 0.0f), juce::Justification::centredLeft, false);
    }

    // Línea a la altura del valor de Y y, tocando, el cursor en la nota
    void paintLevel (juce::Graphics& g) const
    {
        const auto y = (1.0f - scene.level) * (float) getHeight();
        g.setColour (Skin::c (cursorColour).withAlpha (held ? 0.8f : 0.35f));
        g.drawHorizontalLine (juce::jlimit (0, getHeight() - 1, juce::roundToInt (y)), 0.0f, (float) getWidth());
        if (soundingNote != noNote)
            g.fillEllipse (juce::Rectangle<float> (cursorDiameter, cursorDiameter).withCentre ({ stripBounds (soundingNote).getCentreX(), y }));
    }

    void paintReading (juce::Graphics& g) const
    {
        juce::String reading;
        if (soundingNote != noNote)
            reading << noteName (soundingNote) << "   ";
        reading << targetName (scene.verticalTarget) << " " << juce::roundToInt (100.0f * scene.level) << " %";
        const auto area = getLocalBounds().toFloat().reduced (readingMargin, 4.0f).removeFromTop (labelHeight);
        g.setFont (juce::FontOptions (12.0f));
        g.setColour (Skin::white().withAlpha (0.85f));
        g.drawText (reading, area, juce::Justification::centredLeft, false);
        if (held)
            return;
        g.setColour (Skin::white().withAlpha (0.4f));
        g.drawText ("Click & drag: X = notes, Y = " + targetName (scene.verticalTarget) + ". Right-click: change Y", area, juce::Justification::centred, true);
    }

    // Y antes que la nota: la nota nueva ya empieza con su modulación
    void update (juce::Point<float> position)
    {
        setLevel (juce::jlimit (0.0f, 1.0f, 1.0f - position.y / (float) juce::jmax (1, getHeight())));
        play (noteAt (position.x));
        repaint();
    }

    void setLevel (float level)
    {
        scene.level = level;
        if (gestureMacro != nullptr)
            gestureMacro->setValueNotifyingHost (level);
        else
            koni.screenWheel[(size_t) MidiLearn::wheelMod].store (juce::roundToInt (127.0f * level));
    }

    void play (int note)
    {
        if (note == soundingNote)
            return;
        const auto previous = soundingNote;
        soundingNote = note;
        if (note != noNote)
            koni.keyboardState.noteOn (midiChannel, note, velocity);
        if (previous != noNote)
            koni.keyboardState.noteOff (midiChannel, previous, 0.0f);
    }

    void release()
    {
        if (! held)
            return;
        held = false;
        play (noNote);
        if (gestureMacro != nullptr)
            gestureMacro->endChangeGesture();
        gestureMacro = nullptr;
        repaint();
    }

    void showMenu (juce::Point<int> screenPosition)
    {
        juce::PopupMenu menu;
        menu.addSectionHeader ("Y moves");
        for (int target = modWheelTarget; target <= macroCount; ++target)
            menu.addItem (targetName (target), true, target == scene.verticalTarget, [safe = juce::Component::SafePointer<NotePad> (this), target]
            {
                if (safe != nullptr)
                    safe->state.state.setProperty (verticalTargetProp, target, nullptr);
            });
        menu.addSeparator();
        const auto* macro = macroParameter();
        const auto learnTarget = macro != nullptr ? macro->getParameterIndex() : MidiLearn::wheelBase + MidiLearn::wheelMod;
        addMidiLearnItems (menu, koni.midiLearn, learnTarget, targetName (scene.verticalTarget));
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (juce::Rectangle<int> (1, 1).withPosition (screenPosition)));
    }

    void timerCallback() override
    {
        if (held)
            return; // tocando manda el ratón: ni el rango ni el valor cambian bajo la mano
        const auto latest = readScene();
        if (latest == scene)
            return;
        scene = latest;
        repaint();
    }

    KoniSynthProcessor& koni;
    APVTS& state;
    Scene scene;
    juce::RangedAudioParameter* gestureMacro = nullptr; // la macro que mueve el gesto en curso
    int soundingNote = noNote;
    bool held = false;
};
