// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (tras UI/Widgets.h: ParamToggle, ParamMenu). No es
// una cabecera independiente.
#pragma once

//==============================================================================
// UI: pad X/Y del DDSP Neural Network, en su propia ventana (botón "X/Y Pad..." del panel; el editor la cierra al cambiar de
// motor). X = altura continua sobre el rango que calcula el motor (DdspEngine::padRange: el ratón y un mando MIDI dan la misma
// nota); Y = nivel (DdspEngine::padDb; 0 = no suena: es la "nota pulsada"). Pulsar y arrastrar toca; soltar lleva el nivel a 0.
// Escribe ddspPadX y ddspPadY como gestos (X antes que Y), así el DAW puede grabarlos. Clic derecho: MIDI Learn de cada eje.
// La rejilla marca los semitonos (Do rotulado) y, con Auto Harmony, los grados de la escala: el pad lleva la parte de Lead.
// Las franjas dicen, con su nombre siempre a la vista, qué registro canta cada zona (Auto by pitch: una octava por registro;
// la primera y la última llegan al borde) o la tesitura entrenada del registro elegido. Se resalta el registro que suena de
// verdad: el motor lo elige al empezar la nota y lo mantiene mientras se arrastra.
// Arriba, con los mandos del tema: Family (si cabe), Auto by pitch y Snap; al cambiarlos, rejilla y franjas se rehacen
class DdspPad : public juce::Component, private juce::Timer
{
public:
    explicit DdspPad (KoniSynthProcessor& processor)
        : koni (processor), state (processor.apvts),
          autoRegister (state, "ddspAutoReg", "Auto by pitch"),
          snapToSemitone (state, "ddspPadSnap", "Snap"),
          pitch (*state.getParameter ("ddspPadX"), [this] (float value) { pitchPosition = value; repaint(); }),
          level (*state.getParameter ("ddspPadY"), [this] (float value) { levelPosition = value; repaint(); })
    {
        // Los elementos del desplegable, antes de su attachment
        auto* familyParameter = state.getParameter ("ddspFamily");
        const auto familyCount = juce::jmax (2, familyParameter->getNumSteps());
        for (int index = 0; index < familyCount; ++index)
            family.addItem (familyParameter->getText ((float) index / (float) (familyCount - 1), 32), index + 1);
        familyAttachment = std::make_unique<APVTS::ComboBoxAttachment> (state, "ddspFamily", family);
        familyMenu = std::make_unique<ParamMenu> (state, "ddspFamily", family);
        family.setTooltip (paramTooltip (state, "ddspFamily"));

        addAndMakeVisible (family);
        addAndMakeVisible (autoRegister);
        addAndMakeVisible (snapToSemitone);
        pitch.sendInitialUpdate();
        level.sendInitialUpdate();
        scene = readScene();
        setMouseCursor (juce::MouseCursor::CrosshairCursor);
        startTimerHz (sceneRefreshHz);
    }

    // Destruido con el ratón pulsado (la ventana se cierra si cambia el motor por el host, el agente o MIDI): suelta como
    // mouseUp, para no dejar un gesto abierto ni la nota sonando
    ~DdspPad() override
    {
        stopTimer();
        release();
    }

    // Abreviatura inequívoca del nombre de un registro, para donde no cabe entero (las de orquesta: Vln y Vla, no "Vio")
    static juce::String shortName (const juce::String& registerName)
    {
        struct Abbreviation { const char* name; const char* brief; };
        static const Abbreviation abbreviations[] = {
            { "Soprano", "Sop" }, { "Mezzo", "Mez" }, { "Countertenor", "CT" }, { "Tenor", "Ten" }, { "Baritone-Bass", "Bar" },
            { "Baritone", "Bar" }, { "Alto", "Alt" },
            { "Violin", "Vln" }, { "Viola", "Vla" }, { "Cello", "Vc" }, { "Double Bass", "Cb" },
            { "Trumpet", "Tpt" }, { "Horn", "Hn" }, { "Trombone", "Tbn" }, { "Tuba", "Tba" },
            { "Flute", "Fl" }, { "Oboe", "Ob" }, { "Clarinet", "Cl" }, { "Bassoon", "Bsn" } };
        for (const auto& abbreviation : abbreviations)
            if (registerName.equalsIgnoreCase (abbreviation.name))
                return abbreviation.brief;
        return registerName.substring (0, 3);
    }

    void resized() override
    {
        auto bar = getLocalBounds().removeFromTop (barHeight).reduced (barMarginX, barMarginY);
        family.setVisible (getWidth() >= minWidthWithFamily); // el selector de familia, solo si cabe en la fila
        if (family.isVisible())
        {
            family.setBounds (bar.removeFromLeft (familyWidth));
            bar.removeFromLeft (barGap);
        }
        autoRegister.setBounds (bar.removeFromLeft (autoRegisterWidth));
        bar.removeFromLeft (barGap);
        snapToSemitone.setBounds (bar.removeFromLeft (snapWidth));
    }

    void paint (juce::Graphics& g) override
    {
        paintBar (g);
        const Skin::ScreenScope screenScope; // el pad es una pantalla: sus colores, también en el skin claro
        const auto pad = padArea().toFloat();
        if (pad.isEmpty())
            return;
        g.setGradientFill (juce::ColourGradient (Skin::c (screenTop), 0.0f, pad.getY(), Skin::c (screenBottom), 0.0f, pad.getBottom(), false));
        g.fillRect (pad);
        paintBands (g, pad);
        paintGrid (g, pad);
        if (! scene.loaded)
        {
            g.setFont (textFont());
            g.setColour (Skin::c (warningText));
            g.drawText ("No model loaded for this family: the pad is silent", pad, juce::Justification::centred);
            return;
        }
        paintReadingAndCursor (g, pad);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! padArea().contains (e.getPosition()))
            return;
        if (e.mods.isPopupMenu())
        {
            showLearnMenu (e.getScreenPosition());
            return;
        }
        held = true;
        pitch.beginGesture();
        level.beginGesture();
        update (e);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (held)
            update (e);
    }

    void mouseUp (const juce::MouseEvent&) override { release(); }

private:
    // Medidas (px)
    static constexpr int barHeight = 32, barMarginX = 8, barMarginY = 4, barGap = 8;
    static constexpr int familyWidth = 150, autoRegisterWidth = 128, snapWidth = 70, minWidthWithFamily = 440;
    static constexpr float bandRuleY = 22.0f, bandNameY = 28.0f, bandNameHeight = 20.0f, bandNameMargin = 6.0f;
    static constexpr float readingMarginX = 8.0f, readingMarginY = 4.0f, readingHeight = 16.0f;
    static constexpr float noteLabelWidth = 40.0f, noteLabelHeight = 14.0f, cursorDiameter = 14.0f;
    static constexpr int sceneRefreshHz = 20;

    // Colores (ARGB; se pasan por el skin al usarlos)
    static constexpr juce::uint32 screenTop = 0xff060b0f, screenBottom = 0xff0b1218; // fondo de la pantalla
    static constexpr juce::uint32 gridLine = 0xffffffff;                              // líneas de semitono (con su alfa)
    static constexpr juce::uint32 readingText = 0xffffffff, warningText = 0xffe0a84a;
    static constexpr juce::uint32 cursorColour = 0xff42a2c8;
    static constexpr int bandTintCount = 4;
    static constexpr juce::uint32 bandTints[bandTintCount] = { 0xffe0a040, 0xff5cc07a, 0xff5aa0e0, 0xffc070d0 }; // una por franja, en ciclo
    // Alfa de las líneas de la rejilla
    static constexpr float alphaC = 0.45f, alphaNatural = 0.16f, alphaSharp = 0.06f, alphaInScale = 0.26f, alphaOutOfScale = 0.05f;

    static juce::Font textFont() { return juce::Font (juce::FontOptions (12.0f)); }
    static juce::Font bandFont() { return juce::Font (juce::FontOptions (15.0f, juce::Font::bold)); }
    static juce::String noteName (int midiNote) { return juce::MidiMessage::getMidiNoteName (juce::jlimit (0, 127, midiNote), true, true, 4); }
    static juce::String noteName (float midiNote) { return noteName (juce::roundToInt (midiNote)); }
    static float textWidth (const juce::Font& font, const juce::String& text) { return juce::GlyphArrangement::getStringWidth (font, text); }

    juce::Rectangle<int> padArea() const { return getLocalBounds().withTrimmedTop (barHeight); }

    // Posición horizontal (px) de una altura en semitonos MIDI dentro del pad
    float xOfNote (juce::Rectangle<float> pad, float midiNote) const
    {
        const auto span = (float) juce::jmax (1, scene.highNote - scene.lowNote);
        return pad.getX() + pad.getWidth() * (midiNote - (float) scene.lowNote) / span;
    }

    // Lo que se dibuja además de la posición: rango, franjas, escala y registro que suena. Se lee a 20 Hz y solo se repinta
    // si cambia (familia, Auto by pitch, Snap, ensemble, modelos recargados, registro de la nota)
    struct Band
    {
        juce::String name, detail; // detail: su tramo ("C3-B3") o "trained C3-A4"
        float fromNote = 0.0f, toNote = 0.0f; // semitonos MIDI
        int registerIndex = 0;
        bool operator== (const Band& other) const
        {
            return name == other.name && detail == other.detail && fromNote == other.fromNote && toNote == other.toNote
                && registerIndex == other.registerIndex;
        }
    };
    struct Scene
    {
        bool loaded = false, autoRegister = false, harmony = false, minorScale = false, snap = false;
        int lowNote = 36, highNote = 84, harmonyKey = 0;
        int soundingRegister = -1; // -1: no suena nada
        juce::String soundingRegisterName;
        juce::String leadName;     // la parte que lleva el pad con Auto Harmony
        std::vector<Band> bands;
        bool operator== (const Scene& other) const
        {
            return loaded == other.loaded && autoRegister == other.autoRegister && harmony == other.harmony && minorScale == other.minorScale
                && snap == other.snap && lowNote == other.lowNote && highNote == other.highNote && harmonyKey == other.harmonyKey
                && soundingRegister == other.soundingRegister && soundingRegisterName == other.soundingRegisterName
                && leadName == other.leadName && bands == other.bands;
        }
    };

    // Barra de mandos: la placa del skin, para que los interruptores del tema lleven su tinta; a su derecha, el rango
    void paintBar (juce::Graphics& g) const
    {
        const auto bar = getLocalBounds().removeFromTop (barHeight).toFloat();
        const auto face = Skin::panelFace();
        g.setGradientFill (juce::ColourGradient (face.top, 0.0f, 0.0f, face.bottom, 0.0f, bar.getBottom(), false));
        g.fillRect (bar);
        const auto room = bar.withLeft ((float) snapToSemitone.getRight() + (float) barGap).withTrimmedRight ((float) barMarginX);
        if (room.getWidth() < 60.0f)
            return;
        juce::String summary ("no model");
        if (scene.loaded)
            summary = "X: " + noteName (scene.lowNote) + " - " + noteName (scene.highNote) + "   Y: level";
        g.setColour (Skin::white().withAlpha (0.6f));
        g.setFont (textFont());
        g.drawText (summary, room, juce::Justification::centredRight, true);
    }

    // Franjas: color tenue de arriba abajo, listón y nombre; la del registro que suena, encendida
    void paintBands (juce::Graphics& g, juce::Rectangle<float> pad) const
    {
        const auto font = bandFont();
        g.setFont (font);
        for (size_t index = 0; index < scene.bands.size(); ++index)
        {
            const auto& band = scene.bands[index];
            const auto left = juce::jmax (pad.getX(), xOfNote (pad, band.fromNote));
            const auto right = juce::jmin (pad.getRight(), xOfNote (pad, band.toNote));
            if (right <= left)
                continue;
            const auto sounding = scene.soundingRegister == band.registerIndex;
            const auto tint = Skin::c (bandTints[index % (size_t) bandTintCount]);
            g.setColour (tint.withAlpha (sounding ? 0.30f : 0.13f));
            g.fillRect (left, pad.getY(), right - left, pad.getHeight());
            g.setColour (tint.withAlpha (sounding ? 1.0f : 0.55f));
            g.fillRect (left, pad.getY() + bandRuleY, right - left, sounding ? 3.0f : 1.5f);

            // El nombre, con su tramo si cabe; si no, solo el nombre; si tampoco, la abreviatura
            const auto room = right - left - 2.0f * bandNameMargin;
            auto text = band.name;
            if (band.detail.isNotEmpty() && textWidth (font, band.name + "  " + band.detail) <= room)
                text = band.name + "  " + band.detail;
            else if (textWidth (font, band.name) > room)
                text = shortName (band.name);
            const juce::Rectangle<float> nameArea (left + bandNameMargin, pad.getY() + bandNameY, juce::jmax (room, 24.0f), bandNameHeight);
            g.setColour (Skin::white().withAlpha (sounding ? 1.0f : 0.75f));
            g.drawText (text, nameArea, juce::Justification::centredLeft, false);
        }
    }

    // Alfa de la línea de un semitono: Do > naturales > alteraciones. Con Auto Harmony manda la escala (grados visibles, lo de
    // fuera casi apagado); la tónica no usa este alfa: se dibuja con el acento
    float gridAlpha (int midiNote) const
    {
        const auto pitchClass = ((midiNote % 12) + 12) % 12;
        if (scene.harmony)
        {
            const auto inScale = DdspHarmony::snap (midiNote, scene.harmonyKey, scene.minorScale) == midiNote;
            return inScale ? alphaInScale : alphaOutOfScale;
        }
        if (pitchClass == 0)
            return alphaC;
        return juce::MidiMessage::isMidiNoteBlack (midiNote) ? alphaSharp : alphaNatural;
    }

    // Rejilla: una línea por semitono y el nombre de cada Do
    void paintGrid (juce::Graphics& g, juce::Rectangle<float> pad) const
    {
        g.setFont (textFont());
        for (int midiNote = scene.lowNote; midiNote <= scene.highNote; ++midiNote)
        {
            const auto x = xOfNote (pad, (float) midiNote);
            const auto pitchClass = ((midiNote % 12) + 12) % 12;
            if (scene.harmony && pitchClass == scene.harmonyKey)
            {
                g.setColour (Skin::accent().withAlpha (0.85f)); // la tónica
                g.fillRect (x - 0.75f, pad.getY(), 1.5f, pad.getHeight());
            }
            else
            {
                g.setColour (Skin::c (gridLine).withAlpha (gridAlpha (midiNote)));
                g.drawVerticalLine (juce::roundToInt (x), pad.getY(), pad.getBottom());
            }
            if (pitchClass == 0)
            {
                const juce::Rectangle<float> labelArea (x + 3.0f, pad.getBottom() - noteLabelHeight - 2.0f, noteLabelWidth, noteLabelHeight);
                g.setColour (Skin::c (gridLine).withAlpha (0.55f));
                g.drawText (noteName (midiNote), labelArea, juce::Justification::left);
            }
        }
    }

    // Lectura (sin vibrato, glide ni deriva: la posición del pad) y cursor
    void paintReadingAndCursor (juce::Graphics& g, juce::Rectangle<float> pad) const
    {
        auto midiNote = (float) scene.lowNote + pitchPosition * (float) (scene.highNote - scene.lowNote);
        if (scene.snap)
            midiNote = std::round (midiNote);
        const auto sounding = held || levelPosition > 0.0f;

        juce::String reading;
        if (sounding)
        {
            const auto nearestNote = juce::roundToInt (midiNote);
            const auto cents = juce::roundToInt (100.0f * (midiNote - (float) nearestNote));
            const auto hertz = 440.0 * std::exp2 (((double) midiNote - 69.0) / 12.0);
            reading << noteName (nearestNote) << (cents >= 0 ? " +" : " ") << cents << " ct   "
                    << juce::String (hertz, 1) << " Hz   level " << juce::String (DdspEngine::padDb (levelPosition), 1) << " dB";
            if (scene.soundingRegisterName.isNotEmpty())
                reading << "   " << scene.soundingRegisterName;
            if (scene.soundingRegisterName.isNotEmpty() && scene.autoRegister)
                reading << " (kept while dragging)";
        }
        else
        {
            reading << noteName (scene.lowNote) << " - " << noteName (scene.highNote);
        }
        if (scene.harmony)
        {
            const auto keyName = noteName (60 + scene.harmonyKey).dropLastCharacters (1); // sin la octava
            reading << "   Auto Harmony in " << keyName << (scene.minorScale ? " minor" : " major") << ": the pad leads the " << scene.leadName;
        }
        const auto readingArea = pad.reduced (readingMarginX, readingMarginY).withHeight (readingHeight);
        g.setFont (textFont());
        g.setColour (Skin::c (readingText).withAlpha (0.85f));
        g.drawText (reading, readingArea, juce::Justification::left);

        if (! sounding)
        {
            g.setColour (Skin::c (readingText).withAlpha (0.35f));
            g.drawText ("Click & drag: X = pitch, Y = level. Right-click: MIDI Learn", pad.withTrimmedTop (bandNameY + bandNameHeight), juce::Justification::centred);
            return;
        }
        const juce::Point<float> hand (xOfNote (pad, midiNote), pad.getBottom() - levelPosition * pad.getHeight());
        g.setColour (Skin::c (cursorColour));
        g.drawVerticalLine (juce::roundToInt (hand.x), pad.getY(), pad.getBottom());
        g.fillEllipse (juce::Rectangle<float> (cursorDiameter, cursorDiameter).withCentre (hand));
    }

    void release()
    {
        if (! held)
            return; // clic derecho (menú) o clic en la barra: no hubo gesto
        held = false;
        level.setValueAsPartOfGesture (0.0f);
        pitch.endGesture();
        level.endGesture();
    }

    // Clic derecho: MIDI Learn y Clear MIDI de cada eje por separado (X = DDSP Pad Pitch, Y = DDSP Pad Level), para tocar con
    // dos mandos del controlador (p. ej. una cinta para la altura y el pedal de expresión para el nivel)
    void showLearnMenu (juce::Point<int> screenPosition) // el menú sale donde se hizo clic
    {
        juce::PopupMenu menu;
        addMidiLearnItems (menu, koni.midiLearn, state.getParameter ("ddspPadX")->getParameterIndex(), "Pitch (X)");
        addMidiLearnItems (menu, koni.midiLearn, state.getParameter ("ddspPadY")->getParameterIndex(), "Level (Y)");
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (juce::Rectangle<int> (1, 1).withPosition (screenPosition)));
    }

    void update (const juce::MouseEvent& e)
    {
        const auto pad = padArea().toFloat();
        const auto newPitch = (e.position.x - pad.getX()) / juce::jmax (1.0f, pad.getWidth());
        const auto newLevel = 1.0f - (e.position.y - pad.getY()) / juce::jmax (1.0f, pad.getHeight());
        pitch.setValueAsPartOfGesture (juce::jlimit (0.0f, 1.0f, newPitch)); // X antes que Y
        level.setValueAsPartOfGesture (juce::jlimit (0.0f, 1.0f, newLevel));
    }

    float parameterValue (const char* id) const { return state.getRawParameterValue (id)->load(); }
    int parameterIndex (const char* id) const { return juce::roundToInt (parameterValue (id)); }
    bool parameterOn (const char* id) const { return parameterValue (id) > 0.5f; }

    // Registro que suena: el de la nota sin parte o de la parte que lleva el pad; si no hay, el de la última trama. -1 si no
    // suena nada
    int readSoundingRegister (int padPart) const
    {
        const auto& monitor = koni.getDdspMonitor();
        if (monitor.instances.load() <= 0)
            return -1;
        for (const auto& slot : monitor.note)
        {
            const auto packed = slot.load(); // nota + 1, parte SATB + 1 en los bits 8-10 y registro en 12-14
            const auto part = ((packed >> 8) & 15) - 1; // -1: sin parte; 0: soprano
            if (packed != 0 && (part < 0 || part == padPart))
                return (packed >> 12) & 7;
        }
        return monitor.reg.load();
    }

    // Con Auto by pitch: una octava Do-Si por registro (Ddsp::Family::autoRegister); la primera y la última llegan al borde
    static void addAutoBands (Scene& result, const Ddsp::Family& loadedFamily)
    {
        const auto lastIndex = (int) loadedFamily.autoOrder.size() - 1;
        for (int index = 0; index <= lastIndex; ++index)
        {
            const auto registerIndex = loadedFamily.autoOrder[(size_t) index];
            const auto octaveStart = 12 * (loadedFamily.autoOctave + index + 1); // el Do en que empieza su octava
            Band band;
            band.name = loadedFamily.regs[(size_t) registerIndex].name;
            band.registerIndex = registerIndex;
            band.fromNote = (float) octaveStart;
            band.toNote = (float) (octaveStart + 12);
            band.detail = noteName (octaveStart) + "-" + noteName (octaveStart + 11);
            if (index == 0)
            {
                band.fromNote = (float) result.lowNote;
                band.detail = "to " + noteName (octaveStart + 11);
            }
            if (index == lastIndex)
            {
                band.toNote = (float) result.highNote;
                band.detail = "from " + noteName (octaveStart);
            }
            if (band.toNote > (float) result.lowNote && band.fromNote < (float) result.highNote)
                result.bands.push_back (band);
        }
    }

    // Sin Auto: una sola franja con la tesitura entrenada (f0 p5-p95) del registro
    static void addTrainedBand (Scene& result, const Ddsp::Family& loadedFamily, int registerIndex)
    {
        const auto& trained = loadedFamily.regs[(size_t) registerIndex];
        Band band;
        band.name = trained.name;
        band.registerIndex = registerIndex;
        band.fromNote = trained.lo;
        band.toNote = trained.hi;
        band.detail = "trained " + noteName (trained.lo) + "-" + noteName (trained.hi);
        result.bands.push_back (band);
    }

    Scene readScene() const
    {
        Scene result;
        // Como DdspEngine::padPart: en SATB el pad lleva la parte S o, con Auto Harmony, la de Lead (con su familia), y el
        // rango es el de toda la familia
        const auto satb = parameterOn ("ddspEnsOn") && parameterIndex ("ddspEnsMode") >= 1;
        result.harmony = satb && parameterIndex ("ddspSatbAssign") == 2;
        const auto padPart = result.harmony ? juce::jlimit (0, 3, parameterIndex ("ddspLead")) : 0;
        result.leadName = state.getParameter ("ddspLead")->getCurrentValueAsText().toLowerCase();
        static constexpr const char* partFamilyIds[] = { "ddspPartFamS", "ddspPartFamA", "ddspPartFamT", "ddspPartFamB" };
        const auto partFamily = parameterIndex (partFamilyIds[padPart]); // 0: la familia del preset; si no, familia + 1
        auto familyIndex = parameterIndex ("ddspFamily");
        if (satb && partFamily > 0)
            familyIndex = partFamily - 1;
        const auto chosenRegister = parameterIndex ("ddspRegister");
        const auto byPitch = parameterOn ("ddspAutoReg");
        result.autoRegister = byPitch && ! satb;
        result.harmonyKey = juce::jlimit (0, 11, parameterIndex ("ddspHarmKey"));
        result.minorScale = parameterOn ("ddspHarmScale");
        result.snap = parameterOn ("ddspPadSnap");
        result.soundingRegister = readSoundingRegister (padPart);

        koni.ddspSlot.withCurrent ([&result, familyIndex, chosenRegister, satb, byPitch, padPart] (const Ddsp::Bank* bank)
        {
            const Ddsp::Family* loadedFamily = bank != nullptr ? bank->get (familyIndex) : nullptr;
            if (loadedFamily == nullptr || loadedFamily->regs.empty())
                return;
            result.loaded = true;
            const auto registerCount = (int) loadedFamily->regs.size();
            const auto range = DdspEngine::padRange (*loadedFamily, byPitch || satb, chosenRegister);
            result.lowNote = range.first;
            result.highNote = range.second;
            if (juce::isPositiveAndBelow (result.soundingRegister, registerCount))
                result.soundingRegisterName = loadedFamily->regs[(size_t) result.soundingRegister].name;
            else
                result.soundingRegister = -1;

            if (result.autoRegister && ! loadedFamily->autoOrder.empty())
            {
                addAutoBands (result, *loadedFamily);
                return;
            }
            const auto shownRegister = satb ? DdspEngine::partRegister (*loadedFamily, padPart) : juce::jlimit (0, registerCount - 1, chosenRegister);
            addTrainedBand (result, *loadedFamily, shownRegister);
        });
        return result;
    }

    void timerCallback() override
    {
        auto latest = readScene();
        if (latest == scene)
            return;
        scene = std::move (latest);
        repaint();
    }

    KoniSynthProcessor& koni;
    APVTS& state; // antes de los attachments: orden de inicialización
    float pitchPosition = 0.5f, levelPosition = 0.0f; // ddspPadX y ddspPadY, 0..1
    bool held = false;
    Scene scene;
    juce::ComboBox family;
    std::unique_ptr<APVTS::ComboBoxAttachment> familyAttachment; // tras family: muere antes
    std::unique_ptr<ParamMenu> familyMenu;
    ParamToggle autoRegister, snapToSemitone;
    juce::ParameterAttachment pitch, level;
};
