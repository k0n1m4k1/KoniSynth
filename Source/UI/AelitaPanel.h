// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Panel de la Aelita (motor 19) con la disposición del aparato: las cuatro chapas del panel plegable y, bajo las dos
// primeras, el volumen, el pedal y lo añadido. Rótulos y posiciones, de las fotos y del pasaporte
// (User/Aelita/PANEL.md); maqueta aprobada: User/Aelita/Panel/mockup-rack_B.html.
// La incluye KoniSynth.cpp tras UI/Vl1Panel.h (VlLook) y UI/Widgets.h. No es una cabecera independiente.
#pragma once

#include "AelitaControls.h"
#include "AelitaText.h"

class AelitaPanel : public juce::Component, public RackSurface, private juce::Timer
{
public:
    explicit AelitaPanel (KoniSynthProcessor& processorToUse) : processor (processorToUse)
    {
        addTuningPlate();
        addVoicePlate();
        addMixerPlate();
        addTimbrePlate();
        addVolumeBlock();
        addExtras();
        refreshControls();
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope keepsItsColours;
        g.fillAll (caseColour); // si el módulo es más ancho que el aparato, sobra caja a los lados
        g.addTransform (juce::AffineTransform::scale (scale).translated (origin));
        paintCase (g);
        paintTuningPlate (g);
        paintVoicePlate (g);
        paintMixerPlate (g);
        paintTimbrePlate (g);
        paintVolumeBlock (g);
        paintPedalPlate (g);
        paintExtras (g);
    }

    // Una sola escala, para que los círculos no se deformen
    void resized() override
    {
        scale = juce::jmin ((float) getWidth() / designWidth, (float) getHeight() / designHeight);
        origin = { 0.5f * ((float) getWidth() - scale * designWidth),
                   0.5f * ((float) getHeight() - scale * designHeight) };
        for (auto& control : controls)
            control->place (scale, origin);
    }

private:
    using Anchor = AelitaLook::Anchor;
    using Point = juce::Point<float>;
    using Track = AelitaFader::Track;

    //==============================================================================
    // Medidas, en px de diseño
    static constexpr float designWidth = 1600.0f;
    static constexpr float designHeight = 512.0f;
    static constexpr float cheekWidth = 26.0f;
    static constexpr float plateTop = 8.0f;
    static constexpr float frameTop = 42.0f;
    static constexpr float shortFrameBottom = 244.0f; // chapas 1 y 2
    static constexpr float tallFrameBottom = 408.0f;  // chapas 3 y 4, a todo el alto

    static constexpr size_t numVoices = Aelita::numOscillators;
    static constexpr std::array<float, numVoices> voiceRows { 78.0f, 136.0f, 194.0f };
    static constexpr std::array<float, numVoices> mixerRows { 98.0f, 206.0f, 314.0f };
    static constexpr float lowerRow = 276.0f;
    static constexpr float lowerCaption = 303.0f;
    static constexpr float tallFaderTop = 82.0f;
    static constexpr float tallFaderBottom = 342.0f;
    static constexpr float tallFaderCaption = 380.0f;
    static constexpr float tallLowerRow = 454.0f;
    static constexpr float tallLowerCaption = 486.0f;
    static constexpr float tallDigits = 11.0f;
    static constexpr float tallCaptions = 11.5f;

    static constexpr std::array<float, 5> registerX { 387.0f, 425.0f, 464.0f, 502.0f, 541.0f };
    static constexpr std::array<const char*, 5> registerNames { "32'", "16'", "8'", "4'", "2'" };
    static constexpr std::array<float, 3> waveX { 601.0f, 641.0f, 680.0f };
    static constexpr std::array<const char*, 3> waveNames { "square", "narrow pulse", "saw" };
    static constexpr std::array<float, 4> lfoX { 563.0f, 602.0f, 641.0f, 680.0f };
    static constexpr std::array<const char*, 4> lfoNames { "triangle", "square", "ramp up", "ramp down" };
    static constexpr std::array<const char*, numVoices> unisonFeet { "2'", "4'", "8'" };
    static constexpr float buttonColumnX = 752.0f; // VIBRATO 1-3 y MOD 1*3
    static constexpr float onColumnX = 1008.0f;
    static constexpr float volume16X = 1074.0f;
    static constexpr float timbreButtonX = 1166.0f;

    static constexpr float volumeTop = 386.0f;
    static constexpr float volumeBottom = 466.0f;
    static constexpr Point pedalCorner { 388.0f, 336.0f };
    static constexpr Point extrasCorner { 568.0f, 337.0f };

    inline static const juce::Colour caseColour { 0xff131415 };

    // Deslizador vertical con su rótulo doble debajo
    struct FaderColumn
    {
        const char* id;
        float x;
        const char* english;
        const char* russian;
    };

    static constexpr std::array<FaderColumn, 6> timbreFaders {{
        { "aeCutoff", 1240.0f, "CUTOFF", AelitaText::cutoff },
        { "aeRes", 1295.0f, "RES", AelitaText::resonance },
        { "aeEnvDepth", 1350.0f, "DEPTH", AelitaText::depth },
        { "aeFAttack", 1405.0f, "ATTACK", AelitaText::attack },
        { "aeFDecay", 1460.0f, "DECAY", AelitaText::decay },
        { "aeFLevel", 1515.0f, "LEVEL", AelitaText::level },
    }};

    // El último lleva solo el símbolo de un altavoz: es el Output Gain común
    static constexpr std::array<FaderColumn, 4> volumeFaders {{
        { "aeAttack", 122.0f, "ATTACK", AelitaText::attack },
        { "aeDecay", 184.0f, "DECAY", AelitaText::decay },
        { "aeLevel", 246.0f, "LEVEL", AelitaText::level },
        { "outputGain", 312.0f, "VOLUME", "" },
    }};

    //==============================================================================
    // Mandos

    template <typename Control, typename... Arguments>
    Control& add (const juce::String& id, const juce::String& name, Arguments&&... arguments)
    {
        auto control = std::make_unique<Control> (processor, id, name, std::forward<Arguments> (arguments)...);
        auto& added = *control;
        addAndMakeVisible (added);
        controls.push_back (std::move (control));
        return added;
    }

    AelitaRoundButton& addButton (const juce::String& id, const juce::String& name, Point centre)
    {
        return add<AelitaRoundButton> (id, name, centre);
    }

    bool isOn (const juce::String& id) const { return processor.apvts.getRawParameterValue (id)->load() > 0.5f; }

    static juce::String numbered (const char* text, size_t voice) { return text + juce::String ((int) voice + 1); }

    void addTuningPlate()
    {
        add<AelitaFader> ("aeTune", "MASTER TUNE", Track { true, 92.0f, 88.0f, 224.0f, true }, AelitaLook::red);
        for (size_t voice = 0; voice < numVoices; ++voice)
            add<AelitaFader> (AelitaParams::voiceId ("Tune", voice), numbered ("TUNE ", voice),
                              Track { false, voiceRows[voice] + 5.0f, 158.0f, 288.0f }, AelitaLook::red);
        add<AelitaSquareKey> ("aeShortDecay", "SHORT DECAY", Point (108.0f, lowerRow - 2.0f));
        add<AelitaSquareKey> ("aeUnison", "VOICES / UNISON", Point (184.0f, lowerRow - 2.0f));
        add<AelitaSquareKey> ("aeStrings", "STRINGS", Point (264.0f, lowerRow - 2.0f));
    }

    void addVoicePlate()
    {
        for (size_t voice = 0; voice < numVoices; ++voice)
            addVoiceRow (voice, voiceRows[voice] - 5.0f);

        add<AelitaFader> ("aeLfoRate", "VIBRATO, TREMOLO RATE", Track { false, lowerRow + 1.0f, 378.0f, 510.0f },
                          AelitaLook::yellow);
        for (size_t wave = 0; wave < lfoX.size(); ++wave)
            add<AelitaRoundButton> ("aeLfoWave", juce::String ("VIBRATO, TREMOLO WAVE, ") + lfoNames[wave],
                                    Point (lfoX[wave], lowerRow), (int) wave);
        addButton ("aeMod13", "MOD 1*3", { buttonColumnX, lowerRow });
    }

    void addVoiceRow (size_t voice, float y)
    {
        const auto inUnison = [this] { return isOn ("aeUnison"); };
        const auto prefix = numbered ("VOICE ", voice);
        for (size_t i = 0; i < registerX.size(); ++i)
            add<AelitaRoundButton> (AelitaParams::voiceId ("Reg", voice), prefix + " REGISTER " + registerNames[i],
                                    Point (registerX[i], y), (int) i).hasNoEffect = inUnison;
        for (size_t i = 0; i < waveX.size(); ++i)
            add<AelitaRoundButton> (AelitaParams::voiceId ("Wave", voice), prefix + " TIMBRE, " + waveNames[i],
                                    Point (waveX[i], y), (int) i).hasNoEffect = inUnison;
        addButton (AelitaParams::voiceId ("Vib", voice), numbered ("VIBRATO ", voice), { buttonColumnX, y });
    }

    void addMixerPlate()
    {
        for (size_t voice = 0; voice < numVoices; ++voice)
        {
            const auto onId = AelitaParams::voiceId ("On", voice);
            const auto name = numbered ("VOLUME ", voice) + " / " + unisonFeet[voice];
            auto& volume = add<AelitaFader> (AelitaParams::voiceId ("Vol", voice), name,
                                             Track { false, mixerRows[voice] + 5.0f, 826.0f, 956.0f }, AelitaLook::red);
            volume.hasNoEffect = [this, onId] { return ! isOn (onId); };
            addButton (onId, numbered ("ON ", voice), { onColumnX, mixerRows[voice] + 3.0f });
        }
        add<AelitaFader> ("aeVol16", "16' UNISON VOLUME", Track { true, volume16X, tallFaderTop, tallFaderBottom },
                          AelitaLook::red).hasNoEffect = [this] { return ! isOn ("aeUnison"); };
        add<AelitaFader> ("aeVibDepth", "VIBRATO DEPTH", Track { false, tallLowerRow, 826.0f, 956.0f },
                          AelitaLook::yellow).hasNoEffect = [this] { return ! hasAnyVibrato(); };
    }

    bool hasAnyVibrato() const
    {
        for (size_t voice = 0; voice < numVoices; ++voice)
            if (isOn (AelitaParams::voiceId ("Vib", voice)))
                return true;
        return false;
    }

    void addTimbrePlate()
    {
        addButton ("aeKbd1", "KEYBOARD CONTROL 1", { timbreButtonX, 92.0f });
        addButton ("aeKbd2", "KEYBOARD CONTROL 2", { timbreButtonX, 184.0f });
        addButton ("aeTremolo", "TREMOLO", { timbreButtonX, 318.0f });

        constexpr size_t firstOfEnvelope = 3; // ATTACK, DECAY y LEVEL no hacen nada con DEPTH a 0
        const auto* depth = processor.apvts.getRawParameterValue ("aeEnvDepth");
        for (size_t i = 0; i < timbreFaders.size(); ++i)
        {
            const auto& column = timbreFaders[i];
            auto& fader = add<AelitaFader> (column.id, juce::String ("TIMBRE ") + column.english,
                                            Track { true, column.x, tallFaderTop, tallFaderBottom }, AelitaLook::brown);
            if (i >= firstOfEnvelope)
                fader.hasNoEffect = [depth] { return depth->load() < 0.05f; };
        }
        add<AelitaFader> ("aeTremDepth", "TREMOLO DEPTH", Track { false, tallLowerRow, 1144.0f, 1274.0f },
                          AelitaLook::yellow).hasNoEffect = [this] { return ! isOn ("aeTremolo"); };
    }

    void addVolumeBlock()
    {
        for (const auto& column : volumeFaders)
        {
            const auto isLoudspeaker = juce::String (column.id) == "outputGain";
            const auto name = isLoudspeaker ? juce::String ("VOLUME") : juce::String ("VOLUME ") + column.english;
            add<AelitaFader> (column.id, name, Track { true, column.x, volumeTop, volumeBottom },
                              isLoudspeaker ? AelitaLook::red : AelitaLook::blue);
        }
        add<AelitaPedal> ("aePedal", "PEDAL", pedalCorner);
    }

    void addExtras()
    {
        addButton ("aePoly", "POLY", extrasCorner.translated (40.0f, 78.0f));
        add<AelitaExtraKnob> ("aeVoices", "VOICES", extrasCorner.translated (109.0f, 78.0f)).hasNoEffect =
            [this] { return ! isOn ("aePoly"); };
        add<AelitaExtraKnob> ("aeDrift", "DRIFT", extrasCorner.translated (178.0f, 78.0f));
    }

    //==============================================================================
    // Serigrafía

    static void english (juce::Graphics& g, Point at, const juce::String& text, float size,
                         Anchor anchor = Anchor::middle)
    {
        AelitaLook::text (g, at, text, { size, AelitaLook::silk, true, anchor });
    }

    static void russian (juce::Graphics& g, Point at, const char* text, float size, Anchor anchor = Anchor::middle)
    {
        const auto colour = AelitaLook::silk.withAlpha (0.78f);
        AelitaLook::text (g, at, juce::String::fromUTF8 (text), { size, colour, false, anchor });
    }

    static void digit (juce::Graphics& g, Point at, const juce::String& text, float size,
                       Anchor anchor = Anchor::middle)
    {
        AelitaLook::text (g, at, text, { size, AelitaLook::silk, false, anchor });
    }

    // Rótulo doble: el inglés y, debajo, el original en ruso
    static void caption (juce::Graphics& g, Point at, const juce::String& text, const char* original, float size)
    {
        english (g, at, text, size);
        russian (g, at.translated (0.0f, size), original, size - 1.5f);
    }

    // El título ruso ocupa el hueco del marco, como en el aparato, y el inglés va encima
    static void zoneTitle (juce::Graphics& g, float x, const char* text, const char* original, float frameY = frameTop)
    {
        english (g, { x, frameY - 10.0f }, text, 13.0f);
        russian (g, { x, frameY + 3.5f }, original, 10.0f);
    }

    static void strokeSilk (juce::Graphics& g, const juce::Path& path, float width)
    {
        g.setColour (AelitaLook::silk);
        g.strokePath (path, juce::PathStrokeType (width));
    }

    static void plate (juce::Graphics& g, juce::Rectangle<float> area)
    {
        g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xff37393a), juce::Colour (0xff2b2d2e), area));
        g.fillRoundedRectangle (area, 2.0f);
        g.setColour (AelitaLook::outline);
        g.drawRoundedRectangle (area, 2.0f, 1.0f);
    }

    // Marco de esquinas redondas, abierto por arriba donde van los títulos
    static void frame (juce::Graphics& g, juce::Rectangle<float> area, std::initializer_list<juce::Range<float>> gaps)
    {
        constexpr float radius = 10.0f;
        const auto left = area.getX();
        const auto right = area.getRight();
        const auto top = area.getY();
        const auto bottom = area.getBottom();

        juce::Path path;
        path.startNewSubPath (left + radius, top);
        path.quadraticTo (left, top, left, top + radius);
        path.lineTo (left, bottom - radius);
        path.quadraticTo (left, bottom, left + radius, bottom);
        path.lineTo (right - radius, bottom);
        path.quadraticTo (right, bottom, right, bottom - radius);
        path.lineTo (right, top + radius);
        path.quadraticTo (right, top, right - radius, top);

        auto start = left + radius;
        for (const auto& gap : gaps)
        {
            path.startNewSubPath (start, top);
            path.lineTo (gap.getStart(), top);
            start = gap.getEnd();
        }
        path.startNewSubPath (start, top);
        path.lineTo (right - radius, top);
        strokeSilk (g, path, 2.2f);
    }

    static juce::Rectangle<float> frameArea (float left, float right, float top, float bottom)
    {
        return juce::Rectangle<float>::leftTopRightBottom (left, top, right, bottom);
    }

    // Las dos escalas del aparato: de 0 a 10 y la de afinar, con el centro marcado con ~
    static juce::String scaleDigit (int index, bool isTuning)
    {
        if (! isTuning)
            return juce::String (index);
        if (index == 5)
            return "~";
        return juce::String (std::abs (index - 5));
    }

    static constexpr int numScaleMarks = 11;

    static void horizontalScale (juce::Graphics& g, float from, float to, float cross, float size,
                                 bool isTuning = false)
    {
        for (int i = 0; i < numScaleMarks; ++i)
        {
            const auto x = from + (to - from) * (float) i / 10.0f;
            digit (g, { x, cross - 23.0f }, scaleDigit (i, isTuning), size);
            AelitaLook::line (g, { x, cross - 20.0f }, { x, cross - 13.5f }, AelitaLook::silk, 1.2f);
        }
    }

    // Rayas a los dos lados. En la de afinar, las cifras van a la derecha
    static void verticalScale (juce::Graphics& g, float from, float to, float cross, float size, bool isTuning = false)
    {
        for (int i = 0; i < numScaleMarks; ++i)
        {
            const auto y = from + (to - from) * (float) i / 10.0f;
            AelitaLook::line (g, { cross - 18.0f, y }, { cross - 14.0f, y }, AelitaLook::silk, 1.2f);
            AelitaLook::line (g, { cross + 14.0f, y }, { cross + 18.0f, y }, AelitaLook::silk, 1.2f);
            const auto baseline = y + 0.35f * size;
            if (isTuning)
                digit (g, { cross + 26.0f, baseline }, scaleDigit (i, true), size);
            else
                digit (g, { cross - 21.0f, baseline }, scaleDigit (i, false), size, Anchor::end);
        }
    }

    enum class Glyph { triangle, square, pulse, saw, ramp };

    static void glyph (juce::Graphics& g, Point centre, Glyph shape)
    {
        juce::Path path;
        const auto draw = [&path, centre] (std::initializer_list<Point> points)
        {
            path.startNewSubPath (centre + *points.begin());
            for (const auto& point : points)
                path.lineTo (centre + point);
        };
        switch (shape)
        {
            case Glyph::triangle:
                draw ({ { -9, 4 }, { 0, -4 }, { 9, 4 } });
                break;
            case Glyph::square:
                draw ({ { -10, 5 }, { -7, 5 }, { -7, -5 }, { 3, -5 }, { 3, 5 }, { 10, 5 } });
                break;
            case Glyph::pulse:
                draw ({ { -8, 5 }, { -5, 5 }, { -5, -5 }, { 0, -5 }, { 0, 5 }, { 8, 5 } });
                break;
            case Glyph::saw:
                draw ({ { -6, 5 }, { -6, -5 }, { 8, 5 } });
                break;
            case Glyph::ramp:
                draw ({ { -8, 5 }, { 6, -5 }, { 6, 5 } });
                break;
        }
        strokeSilk (g, path, 1.6f);
    }

    //==============================================================================
    // Chapas

    static void paintCase (juce::Graphics& g)
    {
        g.setColour (caseColour);
        g.fillRoundedRectangle (0.0f, 0.0f, designWidth, designHeight, 8.0f);
        for (const auto x : { 0.0f, designWidth - cheekWidth })
        {
            const juce::Rectangle<float> cheek (x, 2.0f, cheekWidth, designHeight - 4.0f);
            g.setGradientFill (juce::ColourGradient::horizontal (juce::Colour (0xff4b4e49), juce::Colour (0xff3a3c39),
                                                                 cheek));
            g.fillRoundedRectangle (cheek, 5.0f);
        }
        // Anchos medidos sobre la foto: 19,8, 29,4, 21,3 y 29,4 % del panel
        plate (g, { 27.0f, plateTop, 304.0f, 322.0f });
        plate (g, { 333.0f, plateTop, 454.0f, 322.0f });
        plate (g, { 789.0f, plateTop, 328.0f, 500.0f });
        plate (g, { 1119.0f, plateTop, 454.0f, 500.0f });
    }

    static void paintTuningPlate (juce::Graphics& g)
    {
        frame (g, frameArea (38.0f, 322.0f, frameTop, shortFrameBottom), { { 166.0f, 236.0f } });
        zoneTitle (g, 201.0f, "TUNING", AelitaText::tuning);
        caption (g, { 92.0f, 62.0f }, "MASTER", AelitaText::master, 10.0f);
        verticalScale (g, 88.0f, 224.0f, 92.0f, 9.5f, true);
        for (size_t voice = 0; voice < numVoices; ++voice)
        {
            horizontalScale (g, 158.0f, 288.0f, voiceRows[voice] + 5.0f, 9.5f, true);
            digit (g, { 309.0f, voiceRows[voice] + 9.0f }, numbered ("", voice), 13.0f);
        }
        caption (g, { 100.0f, lowerCaption }, "SHORT DECAY", AelitaText::decay, 9.5f);
        caption (g, { 274.0f, lowerCaption }, "STRINGS", AelitaText::strings, 9.5f);
        paintModeLegend (g, { 148.0f, lowerCaption });
    }

    // Tecla fuera, VOICES; tecla hundida, UNISON
    static void paintModeLegend (juce::Graphics& g, Point corner)
    {
        const auto key = [&g, corner] (float bottom, float height)
        {
            g.setColour (AelitaLook::silk);
            g.fillRect (corner.x, corner.y + bottom - 2.0f, 9.0f, 2.0f);
            g.fillRect (corner.x + 2.0f, corner.y + bottom - height, 5.0f, height);
        };
        key (0.0f, 8.0f);
        key (11.0f, 5.0f);
        english (g, corner.translated (12.0f, 0.0f), "VOICES", 9.5f, Anchor::start);
        russian (g, corner.translated (50.0f, 0.0f), AelitaText::voices, 7.6f, Anchor::start);
        english (g, corner.translated (12.0f, 11.0f), "UNISON", 9.5f, Anchor::start);
        russian (g, corner.translated (50.0f, 11.0f), AelitaText::unison, 7.6f, Anchor::start);
    }

    static void paintVoicePlate (juce::Graphics& g)
    {
        frame (g, frameArea (346.0f, 716.0f, frameTop, shortFrameBottom),
               { { 430.0f, 498.0f }, { 560.0f, 582.0f }, { 616.0f, 662.0f } });
        paintZoneSplit (g);
        zoneTitle (g, 464.0f, "REGISTERS", AelitaText::registers);
        zoneTitle (g, 639.0f, "TIMBRE", AelitaText::timbre);
        for (size_t voice = 0; voice < numVoices; ++voice)
            paintVoiceRow (g, voice);

        horizontalScale (g, 378.0f, 510.0f, lowerRow + 1.0f, 9.5f);
        caption (g, { 444.0f, lowerCaption }, "VIBRATO, TREMOLO RATE", AelitaText::lfoRate, 9.5f);
        constexpr std::array<Glyph, 4> shapes { Glyph::triangle, Glyph::square, Glyph::ramp, Glyph::saw };
        for (size_t i = 0; i < shapes.size(); ++i)
            glyph (g, { lfoX[i], 254.0f }, shapes[i]);
        caption (g, { 622.0f, lowerCaption }, "VIBRATO, TREMOLO WAVE", AelitaText::lfoWave, 9.5f);
        caption (g, { buttonColumnX, lowerCaption }, "MOD 1*3", AelitaText::mod13, 9.5f);
    }

    // Las dos zonas comparten marco y se separan arriba con dos esquinas
    static void paintZoneSplit (juce::Graphics& g)
    {
        juce::Path corners;
        corners.startNewSubPath (560.0f, frameTop);
        corners.quadraticTo (568.0f, frameTop, 568.0f, frameTop + 8.0f);
        corners.lineTo (568.0f, frameTop + 14.0f);
        corners.startNewSubPath (582.0f, frameTop);
        corners.quadraticTo (574.0f, frameTop, 574.0f, frameTop + 8.0f);
        corners.lineTo (574.0f, frameTop + 14.0f);
        strokeSilk (g, corners, 2.2f);
    }

    static void paintVoiceRow (juce::Graphics& g, size_t voice)
    {
        const auto y = voiceRows[voice];
        for (size_t i = 0; i < registerX.size(); ++i)
            digit (g, { registerX[i], y + 23.0f }, registerNames[i], 12.0f);
        constexpr std::array<Glyph, 3> shapes { Glyph::square, Glyph::pulse, Glyph::saw };
        for (size_t i = 0; i < shapes.size(); ++i)
            glyph (g, { waveX[i], y + 19.0f }, shapes[i]);

        english (g, { buttonColumnX, y + 21.0f }, numbered ("VIBRATO ", voice), 9.5f);
        const auto original = juce::String::fromUTF8 (AelitaText::vibrato) + numbered (" ", voice);
        russian (g, { buttonColumnX, y + 30.5f }, original.toRawUTF8(), 8.0f);
    }

    static void paintMixerPlate (juce::Graphics& g)
    {
        frame (g, frameArea (798.0f, 1108.0f, frameTop, tallFrameBottom), { { 864.0f, 1042.0f } });
        zoneTitle (g, 953.0f, "VOICE, UNISON VOLUME", AelitaText::mixer);
        for (size_t voice = 0; voice < numVoices; ++voice)
        {
            const auto y = mixerRows[voice];
            digit (g, { 808.0f, y + 9.0f }, numbered ("", voice), 15.0f);
            horizontalScale (g, 826.0f, 956.0f, y + 5.0f, tallDigits);
            digit (g, { 979.0f, y + 9.0f }, unisonFeet[voice], 14.0f);
            caption (g, { onColumnX, y + 33.0f }, "ON", AelitaText::on, tallCaptions);
        }
        verticalScale (g, tallFaderTop, tallFaderBottom, volume16X, tallDigits);
        digit (g, { volume16X, tallFaderCaption + 4.0f }, "16'", 15.0f);
        horizontalScale (g, 826.0f, 956.0f, tallLowerRow, tallDigits);
        caption (g, { 891.0f, tallLowerCaption }, "VIBRATO DEPTH", AelitaText::vibratoDepth, tallCaptions);
    }

    static void paintTimbrePlate (juce::Graphics& g)
    {
        frame (g, frameArea (1130.0f, 1562.0f, frameTop, tallFrameBottom), { { 1277.0f, 1415.0f } });
        zoneTitle (g, 1346.0f, "TIMBRE CONTROL", AelitaText::timbreControl);
        digit (g, { 1190.0f, 97.0f }, "1", 15.0f);
        english (g, { 1172.0f, 130.0f }, "KBD CONTROL", 10.5f);
        russian (g, { 1172.0f, 142.0f }, AelitaText::keyboardControlTop, 9.0f);
        russian (g, { 1172.0f, 152.0f }, AelitaText::keyboardControlBottom, 9.0f);
        digit (g, { 1190.0f, 189.0f }, "2", 15.0f);
        caption (g, { 1170.0f, 354.0f }, "TREMOLO", AelitaText::tremolo, tallCaptions);
        for (const auto& column : timbreFaders)
        {
            verticalScale (g, tallFaderTop, tallFaderBottom, column.x, tallDigits);
            caption (g, { column.x, tallFaderCaption }, column.english, column.russian, 11.0f);
        }
        horizontalScale (g, 1144.0f, 1274.0f, tallLowerRow, tallDigits);
        caption (g, { 1209.0f, tallLowerCaption }, "TREMOLO DEPTH", AelitaText::tremoloDepth, tallCaptions);

        // El nombre, en texto corriente: no se copia el logotipo
        russian (g, { 1440.0f, 434.0f }, AelitaText::instrument, 12.0f);
        english (g, { 1440.0f, 474.0f }, juce::String::fromUTF8 (AelitaText::name), 42.0f);
        english (g, { 1440.0f, 494.0f }, "AELITA ELECTRONIC SYNTHESIZER", 11.0f);
    }

    static void paintVolumeBlock (juce::Graphics& g)
    {
        plate (g, { 27.0f, 336.0f, 356.0f, 172.0f });
        paintPower (g);
        constexpr float top = 366.0f;
        frame (g, frameArea (92.0f, 372.0f, top, 502.0f), { { 124.0f, 264.0f }, { 297.0f, 327.0f } });
        zoneTitle (g, 194.0f, "VOLUME CONTROL", AelitaText::volumeControl, top);
        paintLoudspeaker (g, { 302.0f, top });

        for (const auto& column : volumeFaders)
        {
            const auto wellHeight = volumeBottom - volumeTop + 18.0f;
            const juce::Rectangle<float> well (column.x - 12.0f, volumeTop - 9.0f, 24.0f, wellHeight);
            g.setColour (juce::Colour (0xff17181a));
            g.fillRoundedRectangle (well, 2.0f);
            g.setColour (juce::Colour (0xff0a0a0b));
            g.drawRoundedRectangle (well, 2.0f, 1.0f);
            caption (g, { column.x, 487.0f }, column.english, column.russian, 9.5f);
        }
        paintVolumeDigits (g);
    }

    // Como en el aparato: una columna de cifras a cada lado de DECAY y una escala con rayas a la derecha del altavoz
    static void paintVolumeDigits (juce::Graphics& g)
    {
        for (int i = 0; i < numScaleMarks; ++i)
        {
            const auto y = volumeTop + (volumeBottom - volumeTop) * (float) i / 10.0f;
            for (const auto x : { 153.0f, 215.0f, 348.0f })
                digit (g, { x, y + 2.9f }, juce::String (i), 8.4f);
            AelitaLook::line (g, { 329.0f, y }, { 337.0f, y }, AelitaLook::silk, 1.1f);
        }
    }

    // Solo dibujado: el motor está siempre encendido
    static void paintPower (juce::Graphics& g)
    {
        const auto lamp = juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ 58.0f, 384.0f });
        g.setColour (juce::Colour (0xffff3a30));
        g.fillEllipse (lamp);
        g.setColour (juce::Colour (0xff8b8f90));
        g.drawEllipse (lamp, 1.4f);
        caption (g, { 58.0f, 404.0f }, "POWER", AelitaText::power, 9.5f);

        g.setColour (juce::Colour (0xff4c060b));
        g.fillRoundedRectangle (40.0f, 426.0f, 36.0f, 32.0f, 3.0f);
        g.setColour (AelitaLook::red.main);
        g.fillRoundedRectangle (40.0f, 423.0f, 36.0f, 30.0f, 4.0f);
        g.setColour (juce::Colour (0xffa60e17));
        g.fillEllipse (49.0f, 429.0f, 18.0f, 14.0f);
    }

    static void paintLoudspeaker (juce::Graphics& g, Point at)
    {
        juce::Path symbol;
        symbol.startNewSubPath (at.translated (0.0f, -3.0f));
        symbol.lineTo (at.translated (4.0f, -3.0f));
        symbol.lineTo (at.translated (10.0f, -7.0f));
        symbol.lineTo (at.translated (10.0f, 7.0f));
        symbol.lineTo (at.translated (4.0f, 3.0f));
        symbol.lineTo (at.translated (0.0f, 3.0f));
        symbol.closeSubPath();
        for (const auto y : { -5.0f, 0.0f, 5.0f })
        {
            symbol.startNewSubPath (at.translated (13.0f, y));
            symbol.lineTo (at.translated (19.0f, y));
        }
        strokeSilk (g, symbol, 1.4f);
    }

    static void paintPedalPlate (juce::Graphics& g)
    {
        const juce::Rectangle<float> area (pedalCorner.x, pedalCorner.y, 176.0f, 172.0f);
        g.setColour (juce::Colour (0xff1f2122));
        g.fillRoundedRectangle (area, 3.0f);
        g.setColour (AelitaLook::outline);
        g.drawRoundedRectangle (area, 3.0f, 1.0f);
        caption (g, pedalCorner.translated (88.0f, 132.0f), "PEDAL", AelitaText::pedal, 10.5f);
    }

    static void paintExtras (juce::Graphics& g)
    {
        const juce::Rectangle<float> area (extrasCorner.x, extrasCorner.y, 218.0f, 170.0f);
        g.setColour (juce::Colour (0xff191a1b));
        g.fillRoundedRectangle (area, 4.0f);

        juce::Path border;
        border.addRoundedRectangle (area, 4.0f);
        juce::Path dashes;
        const std::array<float, 2> dashLengths { 5.0f, 3.0f };
        juce::PathStrokeType (1.2f).createDashedStroke (dashes, border, dashLengths.data(), (int) dashLengths.size());
        g.setColour (juce::Colour (0xff8a6d3b));
        g.fillPath (dashes);

        AelitaLook::text (g, extrasCorner.translated (109.0f, 22.0f), "NOT ON THE ORIGINAL",
                          { 10.0f, AelitaLook::extra });
        AelitaLook::text (g, extrasCorner.translated (40.0f, 106.0f), "POLY", { 10.0f, AelitaLook::extra });
    }

    //==============================================================================
    void refreshControls()
    {
        for (auto& control : controls)
            control->refresh();
    }

    void timerCallback() override
    {
        if (isShowing()) // no, con otro motor, el bloque plegado o la ventana minimizada
            refreshControls();
    }

    KoniSynthProcessor& processor;
    std::vector<std::unique_ptr<AelitaControl>> controls;
    float scale = 1.0f;
    Point origin;
};
