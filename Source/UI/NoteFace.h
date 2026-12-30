// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (tras UI/XyPad.h, UI/ScaleBar.h y
// UI/DdspPad.h). No es una cabecera independiente.
#pragma once

//==============================================================================
// Cara del pad X/Y en los motores que se tocan por notas. X (padX): de C1 a C7 o el rango elegido (padLow y padHigh, en
// el menú), con los semitonos a la misma distancia; la rejilla solo orienta. En el DDSP, además, sus zonas. En las
// baterías, una franja por sonido
class NoteFace : public PadFace
{
public:
    explicit NoteFace (KoniSynthProcessor& processor) : state (processor.apvts), ddspZones (processor) {}

    const char* pitchId() const override { return "padX"; }
    const char* levelId() const override { return "padY"; }
    PadHand::Range range() const override
    {
        return PadHand::Range::fromOctaves (octaveOf ("padLow"), octaveOf ("padHigh"));
    }
    bool picksSounds() const override { return scene.keysPickSounds; }

    bool refresh (const PadControls& controls) override
    {
        auto latest = readScene (controls);
        if (latest == scene)
            return false;
        scene = std::move (latest);
        return true;
    }

    void paint (juce::Graphics& g, juce::Rectangle<float> newArea) const override
    {
        padArea = newArea;
        g.fillAll (Skin::c (background));
        if (scene.keysPickSounds)
            paintStrips (g);
        else
            paintPitchGrid (g);
    }

    void paintStruck (juce::Graphics& g, juce::Rectangle<float> newArea, int note) const override
    {
        padArea = newArea;
        if (note == PadHand::noNote)
            return;
        g.setColour (Skin::c (struckColour).withAlpha (0.45f));
        g.fillRect (stripOf (note));
    }

    float snapped (float across) const override
    {
        const auto note = PadHand::nearestInScale (range().pitchOf (across), scene.scaleMask);
        return range().positionOf ((float) juce::jlimit (scene.lowNote, scene.highNote, note));
    }

    int soundAt (float across) const override
    {
        const auto numSounds = scene.highNote - scene.lowNote + 1;
        const auto strip = (int) std::floor (across * (float) numSounds);
        return juce::jlimit (scene.lowNote, scene.highNote, scene.lowNote + strip);
    }

    juce::String reading (const PadControls&) const override
    {
        juce::StringArray parts;
        if (scene.sounding)
            parts.add (pitchText());
        parts.add (scene.verticalText);
        parts.add (scene.ddsp.remark);
        parts.removeEmptyStrings();
        return parts.joinIntoString ("   ");
    }

    juce::String hint (const PadControls& controls) const override
    {
        if (scene.isSilent)
            return "No model loaded for this family: the pad is silent";
        if (scene.keysPickSounds)
            return "Click & drag: X = sounds, Y = force. TOUCHPAD: play with your fingers";
        return "Click & drag: X = pitch, Y = " + controls.getVertical().name().toLowerCase() + ". Right-click: options";
    }
    juce::Colour hintColour() const override
    {
        return scene.isSilent ? Skin::c (warningText) : PadFace::hintColour();
    }

    void addMenuItems (juce::PopupMenu& menu, PadControls& controls, juce::Component& pad) override
    {
        const juce::Component::SafePointer<juce::Component> safe (&pad);
        const auto addNotes = [this, &menu, &controls, safe] (const char* parameterId, const juce::String& name,
                                                              auto isAllowed)
        {
            const auto& parameter = *state.getParameter (parameterId);
            const auto notes = parameter.getAllValueStrings();
            juce::PopupMenu list;
            for (int octave = 0; octave < notes.size(); ++octave)
                list.addItem (notes[octave], isAllowed (octave), octave == octaveOf (parameterId),
                              [this, &controls, safe, parameterId, octave]
                              {
                                  if (safe != nullptr)
                                      setOctave (controls, parameterId, octave); // el pad vive, y con él esta cara
                              });
            menu.addSubMenu (name + ": " + parameter.getCurrentValueAsText(), list);
        };
        addNotes ("padLow", "Lowest note", [highest = octaveOf ("padHigh")] (int octave) { return octave < highest; });
        addNotes ("padHigh", "Highest note", [lowest = octaveOf ("padLow")] (int octave) { return octave > lowest; });
    }

private:
    static constexpr int ddspEngineIndex = 18;
    static constexpr juce::uint32 background = 0xff060b0f, struckColour = 0xff42a2c8, warningText = 0xffe0a84a;
    // Una por zona, en ciclo
    static constexpr juce::uint32 zoneTints[] = { 0xffe0a040, 0xff5cc07a, 0xff5aa0e0, 0xffc070d0 };
    static constexpr float rowHeight = 16.0f;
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

    Scene readScene (const PadControls& controls) const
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
        latest.verticalText = verticalText (controls, latest.vertical);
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

    static juce::String verticalText (const PadControls& controls, float vertical)
    {
        if (! controls.getVertical().movesLevel())
            return controls.getVertical().text();
        return vertical > 0.0f ? "level " + juce::String (PadHand::levelDb (vertical), 1) + " dB" : juce::String();
    }

    int octaveOf (const char* parameterId) const
    {
        return juce::roundToInt (state.getRawParameterValue (parameterId)->load());
    }

    // Lo que suena y las marcas conservan su altura
    void setOctave (PadControls& controls, const char* parameterId, int octave)
    {
        auto& parameter = *state.getParameter (parameterId);
        controls.keepPitchWhile ([&parameter, octave]
        {
            parameter.beginChangeGesture();
            parameter.setValueNotifyingHost (parameter.convertTo0to1 ((float) octave));
            parameter.endChangeGesture();
        });
    }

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

    //==========================================================================
    // Dibujo, en px del pad
    int getWidth() const { return juce::roundToInt (padArea.getWidth()); }
    int padHeight() const { return juce::roundToInt (padArea.getHeight()); }

    float xOfPitch (float pitch) const
    {
        return (float) getWidth() * (pitch - (float) scene.lowNote) / (float) (scene.highNote - scene.lowNote);
    }

    juce::Rectangle<float> stripOf (int note) const // baterías: la franja de un sonido
    {
        const auto width = (float) getWidth() / (float) (scene.highNote - scene.lowNote + 1);
        return { width * (float) (note - scene.lowNote), 0.0f, width, (float) padHeight() };
    }

    // Orientación: la altura exacta de cada nota, y las zonas del DDSP debajo
    void paintPitchGrid (juce::Graphics& g) const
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
        const auto left = juce::jmax (0.0f, xOfPitch (zone.fromNote));
        const auto right = juce::jmin ((float) getWidth(), xOfPitch (zone.toNote));
        if (right <= left)
            return; // fuera del rango del pad
        const auto tint = Skin::c (colour);
        g.setColour (tint.withAlpha (zone.sounding ? 0.30f : 0.13f));
        g.fillRect (left, 0.0f, right - left, (float) padHeight());
        g.setColour (tint.withAlpha (zone.sounding ? 1.0f : 0.55f));
        g.fillRect (left, zoneRuleY, right - left, zone.sounding ? 3.0f : 1.5f);

        const juce::Rectangle<float> nameArea (left + zoneMargin, zoneRuleY + zoneMargin,
                                               right - left - zoneMargin, zoneNameHeight);
        g.setFont (zoneFont());
        g.setColour (Skin::white().withAlpha (zone.sounding ? 1.0f : 0.75f));
        const auto name = fittingName (zone, nameArea.getWidth() - zoneMargin);
        g.drawText (name, nameArea, juce::Justification::centredLeft, false);
    }

    static juce::String fittingName (const DdspPadZones::Zone& zone, float room)
    {
        const auto fits = [room] (const juce::String& text)
        {
            return juce::GlyphArrangement::getStringWidth (zoneFont(), text) <= room;
        };
        const auto full = zone.name + "  " + zone.detail;
        if (fits (full))
            return full;
        return fits (zone.name) ? zone.name : zone.brief;
    }

    void paintStrips (juce::Graphics& g) const // una por sonido, más clara en las teclas blancas
    {
        for (int note = scene.lowNote; note <= scene.highNote; ++note)
        {
            const auto strip = stripOf (note);
            g.setColour (Skin::white().withAlpha (juce::MidiMessage::isMidiNoteBlack (note) ? 0.035f : 0.11f));
            g.fillRect (strip);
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
        const auto left = isLast ? x - width - gap : x + gap;
        const juce::Rectangle<float> area (left, (float) padHeight() - rowHeight, width, rowHeight);
        const auto side = isLast ? juce::Justification::centredRight : juce::Justification::centredLeft;
        g.setColour (Skin::white().withAlpha (0.6f));
        g.setFont (textFont());
        g.drawText (noteName (note), area, side, false);
    }

    juce::String pitchText() const
    {
        const auto nearest = juce::roundToInt (scene.pitch);
        const auto cents = juce::roundToInt (100.0f * (scene.pitch - (float) nearest));
        const auto hertz = 440.0 * std::exp2 (((double) scene.pitch - 69.0) / 12.0);
        return noteName (nearest) + (cents >= 0 ? " +" : " ") + juce::String (cents) + " ct   "
               + juce::String (hertz, 1) + " Hz";
    }

    APVTS& state;
    DdspPadZones ddspZones;
    Scene scene;
    mutable juce::Rectangle<float> padArea; // el pad que se está pintando
};
