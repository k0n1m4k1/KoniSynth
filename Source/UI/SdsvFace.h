// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Cara del Simmons SDS-V en el panel de la Drum Machine. La incluye UI/DrumKitPanel.h detrás de DkFace, su clase base
#pragma once

//==============================================================================
// Simmons SDS-V (1981), 1208 x 500 px de diseño: el rack con sus siete módulos y el mezclador, y debajo los pads y el
// pedal, que eran aparatos sueltos. Rótulos y posiciones de las fotos y del manual de usuario
// (User/Drum Machine/Simmons SDS-V/Panel/SOURCES.md; maqueta aprobada: mockup-sds5.html). Marca y modelo, en texto.
namespace SdsvLook
{
    inline const juce::Colour rack { 0xff121213 }, rackEdge { 0xff3a3a3a };
    inline const juce::Colour plateLight { 0xffdededc }, plateDark { 0xffc3c3c1 }, ink { 0xff17171a };
    inline const juce::Colour screw { 0xffa8a8a8 }, screwSlot { 0xff333333 };
    inline const juce::Colour knobSkirt { 0xff1a1a1c }, knobCap { 0xffe4e5e2 }, knobPointer { 0xff111111 };
    inline const juce::Colour trimmerEdge { 0xff3b3830 }, trimmerCap { 0xff8d8673 }, trimmerSlot { 0xff2b2820 };
    inline const juce::Colour keyHole { 0xff08080a }, keyTop { 0xff2a2a2e };
    inline const juce::Colour padRow { 0xff262628 }, padRim { 0xffa9a9aa };
    inline const juce::Colour padBlack { 0xff19191b }, padGrey { 0xffa9aaab };
    inline const juce::Colour pedal { 0xff202023 }, pedalRib { 0xff3c3c40 };
    inline const juce::Colour rowText { 0xffdddddd }, rowFaint { 0xffaaaaaa }, warning { 0xffd9a066 };
}

struct SdsvFace : DkFace
{
    explicit SdsvFace (DkModel& m) : DkFace (m, 1208.0f, "SDS-V")
    {
        for (int module = 0; module < Sdsv::numModules; ++module)
        {
            addKnobs (module);
            addTrimmers (module);
            addMemoryKeys (module);
            addMixerKnobs (module);
            addPad (module);
        }
        addPedal();
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope;
        box (g, 0, 0, designW, rackHeight, SdsvLook::rack, 3.0f);
        outline (g, 0, 0, designW, rackHeight, SdsvLook::rackEdge, 1.0f, 3.0f);
        for (int module = 0; module < Sdsv::numModules; ++module)
            paintModule (g, module);
        paintMixer (g);
        paintPadRow (g);
    }

private:
    // Medidas de la maqueta, en px de diseño. Las de un módulo y las del mezclador parten de la esquina de su chapa
    static constexpr float rackHeight = 382.0f;
    static constexpr float plateLeft = 12.0f;
    static constexpr float plateTop = 9.0f;
    static constexpr float plateHeight = rackHeight - 2.0f * plateTop;
    static constexpr float moduleWidth = 139.0f;

    static constexpr float knobX = 114.0f;
    static constexpr float knobRadius = 13.8f;
    static constexpr std::array<float, SdsvParams::numKnobs> knobRows { 62.0f, 111.0f, 160.0f, 209.0f, 258.0f, 307.0f };

    static constexpr float trimmerRadius = 6.0f;
    static constexpr std::array<float, 2> trimmerColumns { 26.0f, 71.0f }; // memorias 3 y 4
    static constexpr std::array<float, SdsvParams::numKnobs> trimmerRows { 205.0f, 225.0f, 245.0f,
                                                                           265.0f, 285.0f, 305.0f };

    static constexpr float keyHoleSize = 35.0f;
    static constexpr std::array<float, 2> keyColumns { 27.5f, 71.5f }; // centros
    static constexpr std::array<float, 2> keyRows { 105.5f, 153.5f };

    static constexpr float sensitivityX = 38.0f;
    static constexpr float volumeX = 108.0f;
    static constexpr float firstChannelY = 34.0f;
    static constexpr float channelPitch = 48.0f;

    static constexpr float padRowTop = 389.0f;
    static constexpr float padRowHeight = designH - padRowTop;
    static constexpr float padY = padRowTop + 0.5f * padRowHeight;
    static constexpr float padRimWidth = 5.0f;
    static constexpr float greyCentre = 0.58f; // radio del centro gris respecto al del pad
    static constexpr float pedalX = 1006.0f;
    static constexpr float pedalTop = padRowTop + 18.0f;
    static constexpr float pedalWidth = 74.0f;
    static constexpr float pedalHeight = 75.0f;

    static constexpr float labelSize = 7.4f; // 9,6 px en la maqueta (DkLook::silkPx)

    static float plateX (int module) { return plateLeft + moduleWidth * (float) module; }
    static float mixerX() { return plateX (Sdsv::numModules); }
    static float channelY (int module) { return plateTop + firstChannelY + channelPitch * (float) module; }
    static float padX (int module) { return plateX (module) + 48.0f; }
    // El bombo mide 22 pulgadas y los demás 14 1/4. Aquí la diferencia se reduce para que quepan en la fila
    static float padRadius (int module) { return module == Sdsv::bass ? 51.0f : 43.0f; }
    static bool isDigital (int module) { return Sdsv::partsOf (module).isDigital; }

    static const char* padName (int module)
    {
        static constexpr std::array<const char*, Sdsv::numModules> names { "BASS", "SNARE", "HI TOM", "MED TOM",
                                                                           "LOW TOM", "HI HAT", "CYMBAL" };
        return names[(size_t) module];
    }

    //==========================================================================
    // Mandos

    DkControl& rackKnob (const juce::String& id, float x, float y, const juce::String& name)
    {
        constexpr float halfWidth = 27.0f;
        constexpr float halfHeight = 23.0f;
        auto& control = make (K::knob, id, name, {}, x, y, halfWidth, halfHeight);
        control.r = knobRadius;
        control.skirt = SdsvLook::knobSkirt;
        control.cap = SdsvLook::knobCap;
        control.pointer = SdsvLook::knobPointer;
        control.ticks = false;
        control.arcShown = false; // el arco va impreso en la chapa
        return control;
    }

    // Sin su EPROM, el charles y el platillo callan
    void dimWithoutChip (DkControl& control, int module)
    {
        if (isDigital (module))
            control.dimmed = [this, module] { return ! model.koni.hasSdsvChip (module); };
    }

    void addKnobs (int module)
    {
        constexpr int memory = 1; // la 2 del panel
        for (int knob = 0; knob < SdsvParams::numKnobs; ++knob)
        {
            auto& control = rackKnob (SdsvParams::knobId (module, memory, knob), plateX (module) + knobX,
                                      plateTop + knobRows[(size_t) knob], SdsvParams::shownKnob (module, memory, knob));
            dimWithoutChip (control, module);
        }
    }

    void addTrimmers (int module)
    {
        constexpr int firstMemory = 2; // la 3 del panel
        for (int column = 0; column < (int) trimmerColumns.size(); ++column)
            for (int knob = 0; knob < SdsvParams::numKnobs; ++knob)
                addTrimmer (module, firstMemory + column, knob, trimmerColumns[(size_t) column]);
    }

    void addTrimmer (int module, int memory, int knob, float x)
    {
        constexpr float halfWidth = 16.0f;
        constexpr float halfHeight = 9.8f; // las filas van cada 20 px
        auto& control = make (K::knob, SdsvParams::knobId (module, memory, knob),
                              SdsvParams::shownKnob (module, memory, knob), {}, plateX (module) + x,
                              plateTop + trimmerRows[(size_t) knob], halfWidth, halfHeight);
        control.r = trimmerRadius;
        control.skirt = SdsvLook::trimmerEdge;
        control.cap = SdsvLook::trimmerCap;
        control.pointer = SdsvLook::trimmerSlot;
        control.ticks = false;
        control.arcShown = false;
        dimWithoutChip (control, module);
    }

    static juce::String memoryHelp (int memory)
    {
        if (memory == 0)
            return "the factory sound, which cannot be adjusted.";
        if (memory == 1)
            return "the six knobs on the right.";
        return "the trimmers of column " + juce::String (memory + 1) + ".";
    }

    void addMemoryKeys (int module)
    {
        constexpr float keySize = keyHoleSize - 8.0f;
        for (int memory = 0; memory < SdsvParams::numMemories; ++memory)
        {
            const auto number = juce::String (memory + 1);
            const auto x = plateX (module) + keyColumns[(size_t) (memory % 2)];
            const auto y = plateTop + keyRows[(size_t) (memory / 2)];
            auto& control = key (x, y, keySize, keySize, SdsvLook::keyTop,
                                 juce::String (padName (module)) + ", memory " + number + ": " + memoryHelp (memory));
            control.frame = juce::Colours::black;
            control.named (juce::String (padName (module)) + " MEMORY " + number);
            control.onPress = [this, module, memory] (juce::ModifierKeys) { selectMemory (module, memory); };
        }
    }

    void selectMemory (int module, int memory)
    {
        DkLook::setChoice (model.koni.apvts, SdsvParams::memoryId (module).toRawUTF8(), memory);
    }

    int selectedMemory (int module) const
    {
        return DkLook::choice (model.koni.apvts, SdsvParams::memoryId (module).toRawUTF8());
    }

    void addMixerKnobs (int module)
    {
        const auto name = SdsvParams::shownModule (module);
        rackKnob (SdsvParams::sensitivityId (module), mixerX() + sensitivityX, channelY (module), name + " Sens");
        rackKnob (SdsvParams::volumeId (module), mixerX() + volumeX, channelY (module), name + " Vol");
    }

    //==========================================================================
    // Pads y pedal

    static juce::String padHelp (int module)
    {
        const auto name = juce::String (padName (module)) + " pad. ";
        const juce::String force ("The centre plays hard and the edge soft. The sens knob sets how much of it reaches "
                                  "the module.");
        if (module == Sdsv::snare)
            return name + force + "\nIts metal rim plays a rim shot.";
        if (module == Sdsv::cymbal)
            return name + force + "\nIts grey centre plays the bell.";
        return name + force;
    }

    // Una tecla transparente sobre el hexágono que pinta la cara
    void addPad (int module)
    {
        const auto radius = padRadius (module);
        auto& pad = key (padX (module), padY, 2.0f * radius, 2.0f * radius, juce::Colours::transparentBlack,
                         padHelp (module));
        pad.round = true;
        pad.frame = juce::Colours::transparentBlack;
        pad.plays ([module] { return padSound (module, false, 127); });
        pad.named (padName (module));
        pad.onPress = [this, module, &pad] (juce::ModifierKeys) { hitPad (module, pad); };
    }

    static LearnButtons::Sound padSound (int module, bool isSpecialZone, int velocity)
    {
        const auto number = isSpecialZone ? module + SdsvPads::specialZone : module;
        return { LearnButtons::Sound::Kind::sdsvPad, number, velocity };
    }

    // Golpe con el ratón: fuerte en el centro y flojo en el borde
    void hitPad (int module, const DkControl& pad)
    {
        const auto radius = padRadius (module);
        const auto offset = (pad.getMouseXYRelative().toFloat() - pad.centre) / s;
        const auto edge = hexagonDistance (offset, radius);
        if (edge > 1.0f)
            return; // en la esquina de su recuadro, fuera del hexágono
        const auto fromCentre = offset.getDistanceFromOrigin() / radius;
        const auto force = juce::jlimit (0.15f, 1.0f, 1.15f - fromCentre);
        const auto isOnRim = module == Sdsv::snare && edge > (radius - padRimWidth) / radius;
        const auto isOnBell = module == Sdsv::cymbal && fromCentre < greyCentre;
        const auto velocity = juce::roundToInt (127.0f * force);
        model.koni.playPanelSound (padSound (module, isOnRim || isOnBell, velocity), true);
    }

    // De 0 en el centro a 1 en el borde de un hexágono con un vértice arriba
    static float hexagonDistance (juce::Point<float> offset, float radius)
    {
        constexpr float halfRootOfThree = 0.8660254f;
        const auto toSide = std::abs (offset.x);
        const auto toUpperSide = std::abs (0.5f * offset.x + halfRootOfThree * offset.y);
        const auto toLowerSide = std::abs (0.5f * offset.x - halfRootOfThree * offset.y);
        return juce::jmax (toSide, toUpperSide, toLowerSide) / (halfRootOfThree * radius);
    }

    void addPedal()
    {
        auto& pedal = make (K::key, SdsvParams::pedalId, "Hi-Hat Pedal", {}, pedalX + 0.5f * pedalWidth,
                            pedalTop + 0.5f * pedalHeight, 0.5f * pedalWidth + 2.0f, 0.5f * pedalHeight + 2.0f);
        pedal.w = pedalWidth;
        pedal.h = pedalHeight;
        pedal.fill = juce::Colours::transparentBlack;
        pedal.frame = juce::Colours::transparentBlack;
        // sin asignar aquí: es un parámetro y su menú ya lleva MIDI Learn
        pedal.onPress = [this] (juce::ModifierKeys)
        {
            DkLook::setChoice (model.koni.apvts, SdsvParams::pedalId, isPedalOpen() ? 0 : 1);
        };
    }

    bool isPedalOpen() const { return DkLook::choice (model.koni.apvts, SdsvParams::pedalId) == 1; }

    //==========================================================================
    // Dibujo

    // Texto centrado en vertical sobre y (DkFace::text lo apoya en su línea base)
    void label (juce::Graphics& g, float x, float y, const juce::String& t, juce::Colour colour = SdsvLook::ink,
                int anchor = 0) const
    {
        text (g, x, y + 0.36f * DkLook::silkPx (labelSize), t, labelSize, colour, true, anchor);
    }

    void monitorLed (juce::Graphics& g, float x, float y, bool isOn) const
    {
        led (g, x, y, isOn, 3.4f, MonitorLed::on, MonitorLed::off);
    }

    void paintScrew (juce::Graphics& g, float x, float y) const
    {
        led (g, x, y, false, 4.6f, SdsvLook::screw, SdsvLook::screw);
        line (g, x - 2.6f, y - 1.6f, x + 2.6f, y + 1.6f, SdsvLook::screwSlot, 1.2f);
    }

    void paintPlate (juce::Graphics& g, float x, float width) const
    {
        const auto area = rect (x, plateTop, width, plateHeight);
        g.setGradientFill (juce::ColourGradient (SdsvLook::plateLight, area.getX(), area.getY(), SdsvLook::plateDark,
                                                 area.getRight(), area.getBottom(), false));
        g.fillRect (area);
        line (g, x + width - 0.5f, plateTop, x + width - 0.5f, plateTop + plateHeight, juce::Colour (0xff2a2a2a), 1.0f);
        for (const auto screwX : { x + 7.0f, x + width - 7.0f })
        {
            paintScrew (g, screwX, plateTop + 8.0f);
            paintScrew (g, screwX, plateTop + plateHeight - 9.0f);
        }
    }

    // Arco impreso alrededor de una perilla. Con reposo en el centro, un hueco arriba
    void paintArc (juce::Graphics& g, float x, float y, bool hasCentreRest) const
    {
        constexpr float sweep = 135.0f; // el giro de DkControl a cada lado
        constexpr float restGap = 16.0f;
        if (! hasCentreRest)
        {
            paintArcPart (g, x, y, -sweep, sweep);
            return;
        }
        paintArcPart (g, x, y, -sweep, -restGap);
        paintArcPart (g, x, y, restGap, sweep);
    }

    void paintArcPart (juce::Graphics& g, float x, float y, float fromDegrees, float toDegrees) const
    {
        const auto centre = d (x, y);
        const auto radius = 17.0f * s;
        juce::Path arc;
        arc.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, juce::degreesToRadians (fromDegrees),
                           juce::degreesToRadians (toDegrees), true);
        g.setColour (SdsvLook::ink);
        g.strokePath (arc, juce::PathStrokeType (3.4f * s));
    }

    void paintModule (juce::Graphics& g, int module) const
    {
        static constexpr std::array<const char*, Sdsv::numModules> titles { "BASS", "SNARE", "TOM TOM", "TOM TOM",
                                                                            "TOM TOM", "HI HAT", "CYMBAL" };
        const auto x = plateX (module);
        paintPlate (g, x, moduleWidth);
        text (g, x + (isDigital (module) ? 25.0f : 11.0f), plateTop + 34.0f, titles[(size_t) module], 14.5f,
              SdsvLook::ink, false, -1);
        text (g, x + 46.0f, plateTop + plateHeight - 9.0f, "SIMMONS", 14.0f, SdsvLook::ink, false);
        paintMemoryLines (g, module);
        paintKeyHoles (g, x);
        paintKnobLabels (g, module);
        paintTrimmerLabels (g, x);
        paintLeds (g, module);
    }

    // Rayas impresas: de la tecla 2 a las perillas, y de las teclas 3 y 4 a sus trimmers
    void paintMemoryLines (juce::Graphics& g, int module) const
    {
        const auto x = plateX (module);
        for (const auto column : trimmerColumns)
            line (g, x + column, plateTop + 171.0f, x + column, plateTop + trimmerRows.back(), SdsvLook::ink, 2.4f);
        if (isDigital (module))
        {
            paintSweepArrows (g, x, plateTop + 43.0f);
            paintSweepArrows (g, x, plateTop + 183.0f);
            label (g, x + 112.0f, plateTop + 38.0f, "sweep");
            return;
        }
        line (g, x + 88.5f, plateTop + 88.0f, x + 88.5f, plateTop + 22.0f, SdsvLook::ink, 2.6f);
        line (g, x + 88.5f, plateTop + 22.0f, x + 107.0f, plateTop + 22.0f, SdsvLook::ink, 2.6f);
        label (g, x + knobX, plateTop + 22.0f, "2");
    }

    // Subir a la izquierda y bajar a la derecha, junto a los dos mandos con reposo en el centro
    void paintSweepArrows (juce::Graphics& g, float x, float y) const
    {
        constexpr float halfLength = 8.0f;
        paintArrow (g, x + 91.0f, y + halfLength, y - halfLength);
        paintArrow (g, x + 133.0f, y - halfLength, y + halfLength);
    }

    void paintArrow (juce::Graphics& g, float x, float fromY, float toY) const
    {
        g.setColour (SdsvLook::ink);
        g.drawArrow (juce::Line<float> (d (x, fromY), d (x, toY)), 2.6f * s, 8.0f * s, 8.0f * s);
    }

    void paintKeyHoles (juce::Graphics& g, float x) const
    {
        constexpr float half = 0.5f * keyHoleSize;
        for (const auto column : keyColumns)
            for (const auto row : keyRows)
                box (g, x + column - half, plateTop + row - half, keyHoleSize, keyHoleSize, SdsvLook::keyHole, 1.0f);
    }

    static const char* knobLabel (int module, int knob)
    {
        static constexpr std::array<const char*, SdsvParams::numKnobs> labels { "noise", "tone", "bend", "decay",
                                                                                "noise  tone", "click  drum" };
        constexpr int lastKnob = SdsvParams::numKnobs - 1;
        if (knob == lastKnob && module == Sdsv::hihat)
            return "level";
        if (knob == lastKnob && module == Sdsv::cymbal)
            return "bell cymbal"; // tapado en la única foto: es el del manual
        return labels[(size_t) knob];
    }

    void paintKnobLabels (juce::Graphics& g, int module) const
    {
        constexpr int noiseKnob = 0;
        constexpr int bendKnob = 2;
        const auto x = plateX (module) + knobX;
        for (int knob = 0; knob < SdsvParams::numKnobs; ++knob)
        {
            const auto y = plateTop + knobRows[(size_t) knob];
            const auto hasCentreRest = isDigital (module) && (knob == noiseKnob || knob == bendKnob);
            paintArc (g, x, y, hasCentreRest);
            label (g, x, y + 21.0f, knobLabel (module, knob));
        }
    }

    void paintTrimmerLabels (juce::Graphics& g, float x) const
    {
        static constexpr std::array<const char*, SdsvParams::numKnobs> labels { "noise", "tone", "bend", "decay",
                                                                                "bal", "bal" };
        for (size_t row = 0; row < labels.size(); ++row)
            label (g, x + 48.5f, plateTop + trimmerRows[row], labels[row]);
        label (g, x + trimmerColumns[0], plateTop + 320.0f, "3");
        label (g, x + trimmerColumns[1], plateTop + 320.0f, "4");
    }

    // trigger, verde: es actividad real, aunque en el aparato sea rojo. Los de memoria, rojos: función elegida
    void paintLeds (juce::Graphics& g, int module) const
    {
        const auto x = plateX (module);
        const auto isLit = (model.koni.sdsvLitModules() >> module & 1u) != 0;
        monitorLed (g, x + 14.0f, plateTop + 51.0f, isLit);
        label (g, x + 22.0f, plateTop + 51.0f, "trigger", SdsvLook::ink, -1);
        label (g, x + 22.0f, plateTop + 72.0f, "factory(1)", SdsvLook::ink, -1);

        const std::array<juce::Point<float>, SdsvParams::numMemories> places {{
            { 14.0f, 72.0f },
            { knobX, isDigital (module) ? 26.0f : 35.0f },
            { trimmerColumns[0], 184.0f },
            { trimmerColumns[1], 184.0f },
        }};
        const auto selected = selectedMemory (module);
        for (int memory = 0; memory < SdsvParams::numMemories; ++memory)
        {
            const auto& place = places[(size_t) memory];
            led (g, x + place.x, plateTop + place.y, memory == selected, 3.4f);
        }
    }

    void paintMixer (juce::Graphics& g) const
    {
        const auto x = mixerX();
        paintPlate (g, x, designW - plateLeft - x);
        label (g, x + sensitivityX, plateTop + 8.0f, "sens");
        label (g, x + volumeX, plateTop + 8.0f, "vol");
        for (int module = 0; module < Sdsv::numModules; ++module)
        {
            const auto y = channelY (module);
            paintArc (g, x + sensitivityX, y, false);
            paintArc (g, x + volumeX, y, false);
            label (g, x + 73.0f, y, "CH" + juce::String (module + 1));
        }
        led (g, x + 168.0f, plateTop + 55.0f, true, 3.4f);
        label (g, x + 168.0f, plateTop + 67.0f, "power");
        label (g, x + 168.0f, plateTop + 77.0f, "on");
        text (g, x + 172.0f, plateTop + 308.0f, "SDS", 14.0f, SdsvLook::ink, false);
        text (g, x + 172.0f, plateTop + 342.0f, "V", 38.0f, SdsvLook::ink, false);
    }

    juce::Path hexagon (float x, float y, float radius) const
    {
        constexpr int numCorners = 6;
        juce::Path shape;
        for (int corner = 0; corner < numCorners; ++corner)
        {
            const auto point = polar (x, y, radius, 60.0f * (float) corner);
            if (corner == 0)
                shape.startNewSubPath (point);
            else
                shape.lineTo (point);
        }
        shape.closeSubPath();
        return shape;
    }

    void paintPadRow (juce::Graphics& g) const
    {
        box (g, 0, padRowTop, designW, padRowHeight, SdsvLook::padRow, 3.0f);
        for (int module = 0; module < Sdsv::numModules; ++module)
        {
            paintPad (g, module);
            paintPadLabels (g, module);
        }
        paintPedal (g);
    }

    void paintPad (juce::Graphics& g, int module) const
    {
        const auto x = padX (module);
        const auto radius = padRadius (module);
        const auto surface = hexagon (x, padY, radius - padRimWidth);
        g.setColour (SdsvLook::padRim);
        g.fillPath (hexagon (x, padY, radius));
        g.setColour (SdsvLook::padBlack);
        g.fillPath (surface);
        const auto centreSize = 2.0f * greyCentre * radius * s;
        g.setColour (SdsvLook::padGrey);
        g.fillEllipse (juce::Rectangle<float> (centreSize, centreSize).withCentre (d (x, padY)));

        const auto isLit = (model.koni.sdsvLitModules() >> module & 1u) != 0;
        if (! isLit)
            return;
        g.setColour (MonitorLed::on.withAlpha (0.35f));
        g.fillPath (surface);
    }

    void paintPadLabels (juce::Graphics& g, int module) const
    {
        static constexpr std::array<const char*, Sdsv::numModules> notes { "C2", "D2", "D3", "B2", "F2", "F#2/A#2",
                                                                           "C#3" };
        const auto x = padX (module) + 0.87f * padRadius (module) + 4.0f;
        const auto isSilent = isDigital (module) && ! model.koni.hasSdsvChip (module);
        label (g, x, padRowTop + 45.0f, padName (module), SdsvLook::rowText, -1);
        label (g, x, padRowTop + 57.0f, "CH " + juce::String (module + 1), SdsvLook::rowFaint, -1);
        label (g, x, padRowTop + 69.0f, notes[(size_t) module], SdsvLook::rowFaint, -1);
        if (isSilent)
            label (g, x, padRowTop + 81.0f, "no ROM", SdsvLook::warning, -1);
    }

    void paintPedal (juce::Graphics& g) const
    {
        juce::Path plate;
        plate.startNewSubPath (d (pedalX + 5.0f, pedalTop));
        plate.lineTo (d (pedalX + 69.0f, pedalTop));
        plate.lineTo (d (pedalX + pedalWidth, pedalTop + pedalHeight));
        plate.lineTo (d (pedalX, pedalTop + pedalHeight));
        plate.closeSubPath();
        g.setColour (SdsvLook::pedal);
        g.fillPath (plate);

        constexpr int numRibs = 6;
        for (int rib = 0; rib < numRibs; ++rib)
        {
            const auto y = pedalTop + 12.0f + 10.0f * (float) rib;
            line (g, pedalX + 10.0f, y, pedalX + 64.0f, y, SdsvLook::pedalRib, 3.0f);
        }

        const auto isOpen = isPedalOpen();
        constexpr float textX = 1092.0f;
        label (g, textX, padRowTop + 39.0f, "HI-HAT PEDAL", SdsvLook::rowText, -1);
        led (g, textX + 4.0f, padRowTop + 56.0f, isOpen, 3.0f);
        label (g, textX + 12.0f, padRowTop + 56.0f, isOpen ? "open" : "closed", SdsvLook::rowFaint, -1);
    }

    // Lo que cambia sin tocar un mando: módulos que suenan, memorias elegidas, pedal y EPROM cargadas
    juce::int64 decor() const override
    {
        auto signature = (juce::int64) model.koni.sdsvLitModules();
        for (int module = 0; module < Sdsv::numModules; ++module)
            signature = signature * SdsvParams::numMemories + selectedMemory (module);
        signature = signature * 2 + (isPedalOpen() ? 1 : 0);
        for (const auto module : { Sdsv::hihat, Sdsv::cymbal })
            signature = signature * 2 + (model.koni.hasSdsvChip (module) ? 1 : 0);
        return signature;
    }
};
