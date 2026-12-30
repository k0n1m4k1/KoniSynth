// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Cara de la Alisa 1377: seis placas azules con el camino de la señal impreso entre ellas. Posiciones medidas sobre una
// foto frontal, en tanto por ciento del ancho de las placas (User/Alisa/PANEL.md, sección 2). La incluye
// UI/AlisaPanel.h. No es una cabecera independiente.
#pragma once

#include "AlisaFace.h"

class Alisa1377Face : public AlisaFace
{
public:
    explicit Alisa1377Face (KoniSynthProcessor& processorToUse) : AlisaFace (processorToUse)
    {
        addVibratoGenerator();
        addToneGenerator();
        addFilter();
        addContours();
        addKnob ("alLevel", "LEVEL", knobAt (outputX, rowA, AlisaLook::evenMarks));
        addButton ("alOutOn", "OUTPUT ON", at (outputX, rowB), onLegend (outputX));
        addExtras (extrasPlaces(), AlisaKnob::Cap::black);
        refresh();
    }

private:
    //==============================================================================
    // Medidas. Alto, en px de diseño
    static constexpr float plateTop = 8.0f;
    static constexpr float plateBottom = 344.0f;
    static constexpr float upperPlateBottom = 142.0f; // la placa de contornos está partida en dos
    static constexpr float lowerPlateTop = 147.0f;
    static constexpr float rowA = 64.0f;
    static constexpr float rowB = 213.0f;
    static constexpr float captionDrop = 54.0f; // del centro de una perilla a su rótulo
    static constexpr float titleY = 317.0f;
    static constexpr float bandTop = 350.0f;
    static constexpr float bandRow = 388.0f; // la franja es baja: los rótulos van al lado de los mandos

    static ExtrasPlaces extrasPlaces()
    {
        constexpr float captionY = bandRow + 4.0f;
        return { { faceLeft, bandTop, 545.0f, bandBottom - bandTop },
                 { 235.0f, bandRow }, { 325.0f, bandRow }, { 495.0f, bandRow },
                 { 172.0f, captionY }, { 363.0f, captionY }, { 427.0f, captionY }, 15.0f };
    }

    // Ancho, en tanto por ciento de las placas
    static constexpr float rateX = 4.4f;
    static constexpr float lfoSwitchX = 9.4f;
    static constexpr float tuneX = 17.8f;
    static constexpr float octave1X = 23.0f;
    static constexpr float octave2X = 28.0f;
    static constexpr float fmX = 28.3f;
    static constexpr float triangleX = 33.6f;
    static constexpr float sawX = 38.7f;   // y el ancho del impulso
    static constexpr float pulseX = 43.8f; // y el PWM
    static constexpr float harmonicsX = 49.0f;
    static constexpr float cutoffX = 58.1f; // y el vibrato
    static constexpr float resonanceX = 63.3f;
    static constexpr float outputX = 96.2f;

    // Contornos, de izquierda a derecha
    struct Stage
    {
        float x;
        const char* filterId;
        const char* amplitudeId;
        Caption caption;
        AlisaParams::CircuitText filterText;
        AlisaParams::CircuitText amplitudeText;
    };

    static constexpr std::array<Stage, 4> stages {{
        { 71.9f, "alFAttack", "alAAttack", { "ATTACK", AlisaText::attack }, AlisaParams::filterAttackText,
          AlisaParams::attackText },
        { 77.2f, "alFDecay", "alADecay", { "DECAY", AlisaText::decay }, AlisaParams::filterDecayText,
          AlisaParams::decayText },
        { 82.5f, "alFSustain", "alASustain", { "SUSTAIN", AlisaText::sustain }, nullptr, nullptr },
        { 87.8f, "alFRelease", "alARelease", { "RELEASE", AlisaText::release }, AlisaParams::filterReleaseText,
          AlisaParams::releaseText },
    }};

    //==============================================================================
    // Mandos

    static AlisaKnob::Look knobAt (float percent, float y, const AlisaLook::Marks& marks)
    {
        AlisaKnob::Look look;
        look.centre = at (percent, y);
        look.marks = &marks;
        return look;
    }

    static AlisaPushButton::Legend onLegend (float percent)
    {
        return AlisaLegend::words (at (percent, rowB + 34.0f), { "ON", AlisaText::onPoint }, 34.0f);
    }

    void addVibratoGenerator()
    {
        addKnob ("alLfoRate", "VIBRATO RATE", knobAt (rateX, rowA, AlisaLook::evenMarks), AlisaParams::lfoText);
        addButton ("alLfoFast", "VIBRATO RANGE", at (lfoSwitchX, rowA), rangeLegend());
        addButton ("alLfoOn", "VIBRATO ON", at (rateX, rowB), onLegend (rateX));
        addButton ("alLfoWave", "VIBRATO WAVE", at (lfoSwitchX, rowB),
                   AlisaLegend::triangleOrSquare (at (lfoSwitchX, rowB + 38.0f), 28.0f));
        addLamp (at (lfoSwitchX, 142.0f));
    }

    static AlisaPushButton::Legend rangeLegend()
    {
        const auto words = [] (const char* text, float y)
        {
            return [text, y] (juce::Graphics& g, float alpha)
            {
                LabelStyle style;
                style.size = 9.5f;
                style.alpha = alpha;
                AlisaLook::english (g, at (lfoSwitchX, y), juce::String::fromUTF8 (text), style);
            };
        };
        return AlisaLegend::split (at (lfoSwitchX, rowA + 39.0f), { 32.0f, 14.0f },
                                   words (AlisaText::oneHertz, rowA + 34.0f),
                                   words (AlisaText::tenHertz, rowA + 50.0f));
    }

    void addToneGenerator()
    {
        addKnob ("alTune", "TUNE", knobAt (tuneX, rowA, AlisaLook::plusMinusOneMarks), AlisaParams::tuneText);
        addKnob ("alPortaTime", "PORTAMENTO", knobAt (tuneX, rowB, AlisaLook::evenMarks));
        addButton ("alOctUp1", "OCTAVE UP +1", at (octave1X, rowA),
                   AlisaLegend::words (at (octave1X, rowA + 30.0f), { "+1" }, 24.0f)).hasNoEffect =
            [this] { return isOn ("alOctUp2"); };
        addButton ("alOctUp2", "OCTAVE UP +2", at (octave2X, rowA),
                   AlisaLegend::words (at (octave2X, rowA + 30.0f), { "+2" }, 24.0f));
        addKnob ("alFm", "FM", knobAt (fmX, rowB, AlisaLook::evenMarks)).hasNoEffect = whileOff ("alLfoOn");

        addWave ("alTri", "TRIANGLE", triangleX, Wave::triangle);
        addWave ("alSaw", "SAW", sawX, Wave::saw);
        addWave ("alPulse", "PULSE", pulseX, Wave::pulse);
        addWave ("alHarmOn", "HARMONICS ON", harmonicsX, Wave::harmonics);

        addKnob ("alWidth", "PULSE WIDTH", knobAt (sawX, rowB, AlisaLook::widthMarks)).hasNoEffect =
            whileOff ("alPulse");
        addKnob ("alPwm", "PWM", knobAt (pulseX, rowB, AlisaLook::pwmMarks)).hasNoEffect =
            [this] { return ! isOn ("alPulse") || ! isOn ("alLfoOn"); };
        addKnob ("alHarmonics", "HARMONICS", knobAt (harmonicsX, rowB, AlisaLook::harmonicsMarks)).hasNoEffect =
            whileOff ("alHarmOn");
    }

    void addWave (const char* id, const char* name, float percent, Wave shape)
    {
        addButton (id, name, at (percent, rowA), AlisaLegend::wave (at (percent, rowA + 32.0f), shape));
    }

    void addFilter()
    {
        addKnob ("alCutoff", "CUTOFF", knobAt (cutoffX, rowA, AlisaLook::plusMinusOneMarks), AlisaParams::cutoffText);
        auto resonance = knobAt (resonanceX, rowA, AlisaLook::fiveTenMarks);
        resonance.zone = { 7.0f, 9.4f }; // ГЕН.: el filtro oscila solo
        resonance.zoneWidth = 3.0f;
        addKnob ("alReso", "RESONANCE", resonance);
        addKnob ("alFiltLfo", "FILTER VIBRATO", knobAt (cutoffX, rowB, AlisaLook::evenMarks)).hasNoEffect =
            whileOff ("alLfoOn");
        addButton ("alFiltEnvOn", "FILTER CONTOUR ON", at (resonanceX, rowB), contourLegend());
    }

    static AlisaPushButton::Legend contourLegend()
    {
        const auto paint = [] (juce::Graphics& g, bool isPressed)
        {
            LabelStyle style;
            style.alpha = isPressed ? 1.0f : 0.5f;
            AlisaLook::english (g, at (resonanceX, rowB + 34.0f), "CONTOUR", style);
            AlisaLook::caption (g, at (resonanceX, rowB + 45.0f), { "ON", AlisaText::contourOn }, style);
        };
        const auto area = juce::Rectangle<float> (60.0f, 36.0f).withCentre (at (resonanceX, rowB + 41.0f));
        return { area, paint };
    }

    void addContours()
    {
        for (const auto& stage : stages)
        {
            const juce::String name (stage.caption.english);
            addKnob (stage.filterId, "FILTER " + name, knobAt (stage.x, rowA, AlisaLook::fiveTenMarks),
                     stage.filterText).hasNoEffect = whileOff ("alFiltEnvOn");
            addKnob (stage.amplitudeId, name, knobAt (stage.x, rowB, AlisaLook::fiveTenMarks), stage.amplitudeText);
        }
    }

    //==============================================================================
    // Dibujo

    void paintDevice (juce::Graphics& g) override
    {
        paintCase (g);
        paintBrand (g, { faceRight - 6.0f, bandRow + 14.0f }, "1377");
        paintPlates (g);
        paintSignalPath (g);
        paintKnobCaptions (g);
        paintTitles (g);
        paintPowerLamp (g, { 600.0f, bandRow });
        paintExtras (g, extrasPlaces());
    }

    static void paintPlate (juce::Graphics& g, float from, float to, float top, float bottom)
    {
        const auto area = juce::Rectangle<float>::leftTopRightBottom (across (from), top, across (to), bottom);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a5068), 0.0f, plateTop, juce::Colour (0xff32465b),
                                                 0.0f, plateBottom, false));
        g.fillRoundedRectangle (area, 9.0f);
    }

    static void paintPlates (juce::Graphics& g)
    {
        paintPlate (g, 0.0f, 13.4f, plateTop, plateBottom);
        paintPlate (g, 13.9f, 53.4f, plateTop, plateBottom);
        paintPlate (g, 54.0f, 67.0f, plateTop, plateBottom);
        paintPlate (g, 67.6f, 91.8f, plateTop, upperPlateBottom);
        paintPlate (g, 67.6f, 91.8f, lowerPlateTop, plateBottom);
        paintPlate (g, 92.4f, 100.0f, plateTop, plateBottom);
    }

    // Líneas y flechas impresas: qué mando actúa sobre qué, y el paso de una placa a la siguiente
    static void paintSignalPath (juce::Graphics& g)
    {
        AlisaLook::polyline (g, { at (octave1X, rowA), at (octave2X, rowA) }, 5.0f);
        AlisaLook::polyline (g, { at (triangleX, rowA), at (harmonicsX, rowA) }, 5.0f);
        AlisaLook::polyline (g, { at (sawX, rowB), at (pulseX, rowB) }, 4.0f);
        AlisaLook::polyline (g, { at (resonanceX, rowB), at (66.3f, rowB), at (66.3f, rowA), at (87.4f, rowA) }, 5.0f);
        for (const auto percent : { pulseX, harmonicsX })
            paintUpArrow (g, at (percent, rowB - 24.0f));
        for (const auto percent : { 12.9f, 53.0f, 66.6f, 91.5f })
            paintRightArrow (g, at (percent, 304.0f));
    }

    static void paintUpArrow (juce::Graphics& g, Point foot)
    {
        juce::Path arrow;
        arrow.startNewSubPath (foot.translated (-2.5f, 0.0f));
        arrow.lineTo (foot.translated (-2.5f, -40.0f));
        arrow.lineTo (foot.translated (0.0f, -47.0f));
        arrow.lineTo (foot.translated (2.5f, -40.0f));
        arrow.lineTo (foot.translated (2.5f, 0.0f));
        arrow.closeSubPath();
        g.setColour (AlisaLook::ink);
        g.fillPath (arrow);
    }

    static void paintRightArrow (juce::Graphics& g, Point corner)
    {
        juce::Path arrow;
        arrow.startNewSubPath (corner);
        arrow.lineTo (corner.translated (30.0f, 0.0f));
        arrow.lineTo (corner.translated (35.0f, 2.5f));
        arrow.lineTo (corner.translated (30.0f, 5.0f));
        arrow.lineTo (corner.translated (0.0f, 5.0f));
        arrow.closeSubPath();
        g.setColour (AlisaLook::ink);
        g.fillPath (arrow);
    }

    static void paintKnobCaptions (juce::Graphics& g)
    {
        const auto under = [&g] (float percent, float row, const Caption& words)
        {
            AlisaLook::caption (g, at (percent, row + captionDrop), words);
        };
        under (rateX, rowA, { "RATE", AlisaText::rate });
        under (tuneX, rowA, { "TUNE", AlisaText::tune });
        under (41.3f, rowA, { "WAVEFORM", AlisaText::waveform });
        under (cutoffX, rowA, { "CUTOFF", AlisaText::tune }); // el aparato también lo llama НАСТРОЙКА, «afinación»
        under (resonanceX, rowA, { "RESONANCE", AlisaText::resonance });
        under (outputX, rowA, { "LEVEL", AlisaText::level });
        under (tuneX, rowB, { "PORTAMENTO", AlisaText::portamento });
        under (fmX, rowB, { "FM", AlisaText::fm });
        under (sawX, rowB, { "PULSE WIDTH", AlisaText::pulseWidth });
        under (pulseX, rowB, { "PWM", AlisaText::pwm });
        under (harmonicsX, rowB, { "HARMONICS", AlisaText::harmonics });
        under (cutoffX, rowB, { "VIBRATO", AlisaText::vibrato });

        const auto octaveCentre = 0.5f * (octave1X + octave2X);
        LabelStyle small;
        small.size = 7.5f;
        AlisaLook::english (g, at (octaveCentre, rowA + 47.0f), "OCTAVE UP");
        AlisaLook::russian (g, at (octaveCentre, rowA + 57.0f), AlisaText::octaveUpTop, small);
        AlisaLook::russian (g, at (octaveCentre, rowA + 66.0f), AlisaText::octaveUpBottom, small);
        paintSelfOscillationMark (g);
        paintContourCaptions (g);
    }

    static void paintSelfOscillationMark (juce::Graphics& g)
    {
        const auto knob = at (resonanceX, rowA);
        LabelStyle style;
        style.size = 8.0f;
        style.spacing = 0.0f;
        style.anchor = Anchor::end;
        AlisaLook::english (g, knob.translated (25.0f, -32.0f), "GEN.", style);
        style.size = 7.0f;
        style.anchor = Anchor::start;
        AlisaLook::russian (g, knob.translated (28.0f, -32.0f), AlisaText::selfOscillation, style);
        AlisaLook::polyline (g, { knob.translated (18.0f, -28.0f), knob.translated (45.0f, -28.0f) }, 1.6f);
    }

    // En el aparato, la fila de arriba solo lleva los símbolos: su nombre va atenuado
    static void paintContourCaptions (juce::Graphics& g)
    {
        LabelStyle added;
        added.size = 9.5f;
        added.alpha = 0.8f;
        for (size_t i = 0; i < stages.size(); ++i)
        {
            const auto& stage = stages[i];
            AlisaLook::contourSymbol (g, at (stage.x, rowA + 45.0f), Contour::fourStages, (int) i);
            AlisaLook::english (g, at (stage.x, rowA + 66.0f), stage.caption.english, added);
            AlisaLook::contourSymbol (g, at (stage.x, rowB + 45.0f), Contour::fourStages, (int) i);
            AlisaLook::caption (g, at (stage.x, rowB + 66.0f), stage.caption);
        }
    }

    static void paintTitle (juce::Graphics& g, float percent, const Caption& words, float size, Anchor anchor)
    {
        LabelStyle style;
        style.size = size;
        style.spacing = 0.8f;
        style.anchor = anchor;
        AlisaLook::english (g, at (percent, titleY), words.english, style);
        style.size = 9.5f;
        AlisaLook::russian (g, at (percent, titleY + 13.0f), words.russian, style);
    }

    static void paintTitles (juce::Graphics& g)
    {
        paintTitle (g, 1.0f, { "VIBRATO GENERATOR", AlisaText::vibratoGenerator }, 12.5f, Anchor::start);
        paintTitle (g, 17.2f, { "TONE GENERATOR", AlisaText::toneGenerator }, 14.0f, Anchor::start);
        paintTitle (g, 57.8f, { "FILTER", AlisaText::filter }, 14.0f, Anchor::start);
        paintTitle (g, 71.1f, { "CONTOUR", AlisaText::contour }, 14.0f, Anchor::start);
        paintTitle (g, outputX, { "OUTPUT", AlisaText::output }, 14.0f, Anchor::middle);
    }
};
