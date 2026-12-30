// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Cara de la Alisa 1387: panel negro con un recuadro blanco por bloque y, debajo, el de modulación, que en el aparato
// está a la izquierda del teclado. Posiciones medidas sobre una foto frontal, en tanto por ciento del ancho del marco
// (User/Alisa/PANEL.md, sección 3). La incluye UI/AlisaPanel.h. No es una cabecera independiente.
#pragma once

#include "AlisaFace.h"

class Alisa1387Face : public AlisaFace
{
public:
    explicit Alisa1387Face (KoniSynthProcessor& processorToUse) : AlisaFace (processorToUse)
    {
        addFirstGenerator();
        addSecondGenerator();
        addRegisters();
        addMixer();
        addFilter();
        addFilterContour();
        addSignalContour();
        addKnob ("alLevel", "LEVEL", knobAt (outputX, rowA));
        addButton ("alOutOn", "OUTPUT ON", at (outputX, rowB), onLegend (outputX, rowB));
        addModulation();
        addExtras (bandTop, AlisaKnob::Cap::brown);
        refresh();
    }

private:
    //==============================================================================
    // Medidas. Alto, en px de diseño
    static constexpr float frameTop = 59.0f;
    static constexpr float frameBottom = 349.0f;
    static constexpr float upperBottom = 199.0f; // de los recuadros de la fila de arriba
    static constexpr float lowerTop = 207.0f;
    static constexpr float rowA = 111.0f;
    static constexpr float rowB = 256.0f;
    static constexpr float bandTop = 359.0f;

    // Ancho, en tanto por ciento del marco
    static constexpr float tuneX = 3.8f;
    static constexpr float triangleX = 8.9f;
    static constexpr float sawX = 14.1f;
    static constexpr float subharmonicX = 14.2f;
    static constexpr float pulseX = 19.4f; // y el registro de 32'
    static constexpr float widthX = 24.7f; // y el de 16'
    static constexpr float pwmX = 30.1f;   // y el de 8'
    static constexpr float syncX = 38.9f;  // y el nivel del generador 1
    static constexpr float intervalX = 44.0f;
    static constexpr float wave2X = 49.1f;
    static constexpr float cutoffX = 57.8f;
    static constexpr float resonanceX = 63.0f;
    static constexpr float attackX = 72.0f;
    static constexpr float decayX = 77.2f;
    static constexpr float amountX = 82.5f;   // y el sostenimiento
    static constexpr float contourOnX = 87.7f; // y el final
    static constexpr float outputX = 96.2f;

    // Bloque de modulación, en px de diseño
    static constexpr Point tempoCentre { 80.0f, 403.0f };
    static constexpr Point lampCentre { 135.0f, 403.0f };
    static constexpr Point lfoWaveCentre { 200.0f, 385.0f };
    static constexpr Point destinationCentre { 92.0f, 474.0f };
    static constexpr float wheelTop = 441.0f;
    static constexpr float wheelHeight = 64.0f;
    static constexpr float wheelX = 214.0f;

    static float across (float percent) { return 22.0f + 14.7f * percent; }
    static Point at (float percent, float y) { return { across (percent), y }; }

    //==============================================================================
    // Mandos

    static AlisaKnob::Look knobAt (float percent, float y, const AlisaLook::Marks& marks = AlisaLook::zeroFiveTenMarks)
    {
        AlisaKnob::Look look;
        look.centre = at (percent, y);
        look.marks = &marks;
        look.cap = AlisaKnob::Cap::brown;
        return look;
    }

    // Con el arco impreso de 8 a 10: resonancia y mezclador
    static AlisaKnob::Look knobWithZone (float percent, float y)
    {
        auto look = knobAt (percent, y);
        look.zone = { 8.0f, 9.4f };
        return look;
    }

    static AlisaPushButton::Legend onLegend (float percent, float row)
    {
        return AlisaLegend::words (at (percent, row + 34.0f), { "ON", AlisaText::on }, 34.0f);
    }

    void addFirstGenerator()
    {
        addKnob ("alTune", "TUNE", knobAt (tuneX, rowA, AlisaLook::pitchMarks), AlisaParams::tuneText);
        addWave ("alTri", "GENERATOR 1 TRIANGLE", triangleX, Wave::roundTriangle);
        addWave ("alSaw", "GENERATOR 1 SAW", sawX, Wave::saw);
        addWave ("alPulse", "GENERATOR 1 PULSE", pulseX, Wave::pulse);
        addKnob ("alWidth", "PULSE WIDTH", knobAt (widthX, rowA)).hasNoEffect = whileOff ("alPulse");
        addKnob ("alPwm", "PWM", knobAt (pwmX, rowA)).hasNoEffect = whileOff ("alPulse");
        addKnob ("alPortaTime", "PORTAMENTO", knobAt (tuneX, rowB)).hasNoEffect = whileOff ("alPortaOn");
        addButton ("alPortaOn", "PORTAMENTO ON", at (triangleX, rowB), onLegend (triangleX, rowB));
    }

    void addWave (const char* id, const char* name, float percent, Wave shape)
    {
        addButton (id, name, at (percent, rowA), AlisaLegend::wave (at (percent, rowA + 34.0f), shape));
    }

    void addSecondGenerator()
    {
        addButton ("alSync", "SYNC ON", at (syncX, rowA),
                   AlisaLegend::words (at (syncX, rowA + 36.0f), { "SYNC ON", AlisaText::syncOn }, 56.0f));
        addKnob ("alInterval", "INTERVAL", knobAt (intervalX, rowA), AlisaParams::intervalText);
        addButton ("alWave2", "GENERATOR 2 WAVE", at (wave2X, rowA),
                   AlisaLegend::triangleOrSquare (at (wave2X, rowA + 37.0f), 19.0f));
    }

    void addRegisters()
    {
        addButton ("alSub", "SUBHARMONIC", at (subharmonicX, rowB),
                   AlisaLegend::words (at (subharmonicX, rowB + 34.0f), { "SUBHARMONIC", AlisaText::subharmonic },
                                       78.0f));
        addRegister ("alReg32", "32'", pulseX);
        addRegister ("alReg16", "16'", widthX);
        addRegister ("alReg8", "8'", pwmX);
    }

    void addRegister (const char* id, const char* feet, float percent)
    {
        addButton (id, juce::String ("REGISTER ") + feet, at (percent, rowB),
                   AlisaLegend::words (at (percent, rowB + 34.0f), { feet }, 26.0f));
    }

    void addMixer()
    {
        addKnob ("alMix1", "GENERATOR 1 LEVEL", knobWithZone (syncX, rowB));
        addKnob ("alMix2", "GENERATOR 2 LEVEL", knobWithZone (intervalX, rowB));
        addKnob ("alNoise", "NOISE LEVEL", knobWithZone (wave2X, rowB));
    }

    void addFilter()
    {
        addKnob ("alCutoff", "CUTOFF", knobAt (cutoffX, rowA), AlisaParams::cutoffText);
        addKnob ("alReso", "RESONANCE", knobWithZone (resonanceX, rowA));
        addKnob ("alFiltLfo", "FILTER VIBRATION", knobAt (cutoffX, rowB)).hasNoEffect = whileOff ("alModDest");
        addKnob ("alTrack", "TRACKING", knobAt (resonanceX, rowB));
    }

    // Con ON suelto, el ataque y la caída no se atenúan: pasan a mandar el nivel del generador 2 y del ruido
    void addFilterContour()
    {
        addKnob ("alFAttack", "FILTER ATTACK", knobAt (attackX, rowA), AlisaParams::filterAttackText);
        addKnob ("alFDecay", "FILTER DECAY", knobAt (decayX, rowA), AlisaParams::filterDecayText);
        addKnob ("alFiltEnvAmt", "CONTOUR AMOUNT", knobAt (amountX, rowA, AlisaLook::signMarks)).hasNoEffect =
            whileOff ("alFiltEnvOn");
        addButton ("alFiltEnvOn", "FILTER CONTOUR ON", at (contourOnX, rowA), onLegend (contourOnX, rowA));
    }

    void addSignalContour()
    {
        addKnob ("alAAttack", "ATTACK", knobAt (attackX, rowB), AlisaParams::attackText);
        addKnob ("alADecay", "DECAY", knobAt (decayX, rowB), AlisaParams::decayText).hasNoEffect =
            [this] { return isOn ("alSustainOn"); };
        addButton ("alSustainOn", "SUSTAIN ON", at (amountX, rowB), sustainLegend());
        addKnob ("alARelease", "RELEASE", knobAt (contourOnX, rowB), AlisaParams::releaseText);
    }

    static AlisaPushButton::Legend sustainLegend()
    {
        const auto paint = [] (juce::Graphics& g, bool isPressed)
        {
            LabelStyle style;
            style.size = 9.5f;
            style.alpha = isPressed ? 1.0f : 0.5f;
            AlisaLook::contourSymbol (g, at (amountX, rowB + 37.0f), Contour::held, noStage, style.alpha);
            AlisaLook::english (g, at (amountX, rowB + 57.0f), "SUSTAIN", style);
        };
        return { juce::Rectangle<float> (46.0f, 32.0f).withCentre (at (amountX, rowB + 45.0f)), paint };
    }

    void addModulation()
    {
        AlisaKnob::Look tempo;
        tempo.centre = tempoCentre;
        tempo.cap = AlisaKnob::Cap::brown;
        tempo.radius = 18.0f;
        addKnob ("alLfoRate", "MODULATION TEMPO", tempo, AlisaParams::lfoText);
        addLamp (lampCentre);
        addButton ("alLfoWave", "MODULATION WAVE", lfoWaveCentre,
                   AlisaLegend::triangleOrSquare (lfoWaveCentre.translated (0.0f, 31.0f), 19.0f));
        addButton ("alModDest", "MODULATION TO", destinationCentre, destinationLegend());
        const juce::Rectangle<float> slot (wheelX - 11.0f, wheelTop, 22.0f, wheelHeight);
        addItem (std::make_unique<AlisaWheel> (processor, slot));
    }

    static AlisaPushButton::Legend destinationLegend()
    {
        const auto words = [] (const Caption& caption, float y)
        {
            return [caption, y] (juce::Graphics& g, float alpha)
            {
                LabelStyle style;
                style.size = 9.0f;
                style.alpha = alpha;
                style.anchor = Anchor::end;
                AlisaLook::english (g, { 89.0f, y }, caption.english, style);
                style.size = 7.0f;
                style.anchor = Anchor::start;
                AlisaLook::russian (g, { 95.0f, y }, caption.russian, style);
            };
        };
        return AlisaLegend::split (destinationCentre.translated (0.0f, 25.0f), { 62.0f, 12.0f },
                                   words ({ "GENERATOR", AlisaText::generator }, 496.0f),
                                   words ({ "FILTER", AlisaText::filter }, 509.0f));
    }

    //==============================================================================
    // Dibujo

    void paintDevice (juce::Graphics& g) override
    {
        paintCase (g);
        paintBrand (g, at (100.0f, 50.0f), "1387");
        paintToneGenerators (g);
        paintMixer (g);
        paintFilter (g);
        paintFilterContour (g);
        paintSignalContour (g);
        paintOutput (g);
        paintModulation (g);
        paintExtras (g, bandTop);

        g.beginTransparencyLayer (connectorAlpha);
        paintConnectors (g);
        g.endTransparencyLayer();
    }

    static constexpr int noStage = -1;
    static constexpr float thin = 1.4f;

    static void box (juce::Graphics& g, float left, float top, float right, float bottom)
    {
        g.setColour (AlisaLook::ink);
        g.drawRoundedRectangle (juce::Rectangle<float>::leftTopRightBottom (left, top, right, bottom), 4.0f, 1.8f);
    }

    // Título de un recuadro, abajo, tras una raya
    static void boxTitle (juce::Graphics& g, float left, float right, float bottom, const Caption& words)
    {
        AlisaLook::polyline (g, { { left + 6.0f, bottom - 27.0f }, { right - 6.0f, bottom - 27.0f } }, thin);
        const auto middle = 0.5f * (left + right);
        LabelStyle style;
        style.size = 12.5f;
        style.spacing = 1.2f;
        AlisaLook::english (g, { middle, bottom - 14.0f }, words.english, style);
        style.size = 8.5f;
        AlisaLook::russian (g, { middle, bottom - 4.0f }, words.russian, style);
    }

    // Corchete impreso con el rótulo en medio. legY: hasta dónde llegan las patas
    static void bracket (juce::Graphics& g, juce::Range<float> span, float y, float legY, const Caption& words,
                         float halfGap)
    {
        const auto middle = span.getStart() + 0.5f * span.getLength();
        AlisaLook::polyline (g, { { span.getStart(), legY }, { span.getStart(), y }, { middle - halfGap, y } }, thin);
        AlisaLook::polyline (g, { { middle + halfGap, y }, { span.getEnd(), y }, { span.getEnd(), legY } }, thin);

        // Las dos palabras en la misma línea: la inglesa acaba donde empieza la rusa
        LabelStyle style;
        style.size = 11.0f;
        style.spacing = 0.6f;
        style.anchor = Anchor::end;
        const auto join = middle + bracketJoin (words);
        AlisaLook::english (g, { join - 2.0f, y + 4.0f }, words.english, style);
        style.size = 7.5f;
        style.anchor = Anchor::start;
        AlisaLook::russian (g, { join + 2.0f, y + 4.0f }, words.russian, style);
    }

    // Lo que se aparta del centro la junta de las dos palabras, para que el conjunto quede centrado. Por número de
    // letras: 7,2 px la inglesa y 5,6 px la rusa, de media
    static float bracketJoin (const Caption& words)
    {
        const auto englishWidth = 7.2f * (float) juce::String (words.english).length();
        const auto russianWidth = 5.6f * (float) juce::String::fromUTF8 (words.russian).length();
        return 0.5f * (englishWidth - russianWidth);
    }

    static void under (juce::Graphics& g, float percent, float y, const Caption& words)
    {
        AlisaLook::caption (g, at (percent, y), words);
    }

    // Nombre en inglés de lo que en el aparato solo lleva símbolo: atenuado
    static void added (juce::Graphics& g, float percent, float y, const char* text)
    {
        LabelStyle style;
        style.size = 9.5f;
        style.alpha = 0.8f;
        AlisaLook::english (g, at (percent, y), text, style);
    }

    static void paintToneGenerators (juce::Graphics& g)
    {
        // Recuadro en L: el mezclador ocupa su esquina inferior derecha
        constexpr float notch = 197.0f;
        AlisaLook::polyline (g, { at (0.0f, frameTop), at (52.7f, frameTop), at (52.7f, notch), at (34.0f, notch),
                                  at (34.0f, frameBottom), at (0.0f, frameBottom), at (0.0f, frameTop) }, 1.8f);
        boxTitle (g, across (0.0f), across (34.0f), frameBottom, { "TONE GENERATORS", AlisaText::toneGenerators });

        AlisaLook::polyline (g, { at (pulseX, rowA), at (pwmX, rowA) }, thin);
        under (g, tuneX, rowA + 50.0f, { "TUNE", AlisaText::tune });
        AlisaLook::waveSymbol (g, at (widthX, rowA + 42.0f), Wave::width);
        added (g, widthX, rowA + 60.0f, "WIDTH");
        AlisaLook::waveSymbol (g, at (pwmX, rowA + 42.0f), Wave::modulatedWidth);
        added (g, pwmX, rowA + 60.0f, "PWM");
        under (g, intervalX, rowA + 50.0f, { "INTERVAL", AlisaText::interval });
        bracket (g, { across (triangleX), across (32.2f) }, 186.0f, 159.0f, { "GENERATOR 1", AlisaText::generator1 },
                 78.0f);
        bracket (g, { across (syncX), across (wave2X) }, 186.0f, 171.0f, { "GEN 2", AlisaText::generator2 }, 59.0f);

        AlisaLook::polyline (g, { at (tuneX, rowB), at (triangleX, rowB) }, thin);
        under (g, tuneX, rowB + 48.0f, { "PORTAMENTO", AlisaText::portamento });
        bracket (g, { across (subharmonicX), across (pwmX) }, 212.0f, 239.0f, { "REGISTER", AlisaText::registers },
                 78.0f);
    }

    static void paintMixer (juce::Graphics& g)
    {
        box (g, across (35.0f), lowerTop, across (52.7f), frameBottom);
        boxTitle (g, across (35.0f), across (52.7f), frameBottom, { "MIXER", AlisaText::mixer });
        under (g, syncX, rowB + 48.0f, { "GEN 1", AlisaText::generator1 });
        under (g, intervalX, rowB + 48.0f, { "GEN 2", AlisaText::generator2 });
        under (g, wave2X, rowB + 48.0f, { "NOISE", AlisaText::noise });
    }

    static void paintFilter (juce::Graphics& g)
    {
        box (g, across (54.0f), frameTop, across (66.8f), frameBottom);
        boxTitle (g, across (54.0f), across (66.8f), frameBottom, { "FILTER", AlisaText::filter });
        under (g, cutoffX, rowA + 50.0f, { "CUTOFF", AlisaText::cutoff });
        under (g, resonanceX, rowA + 50.0f, { "RESONANCE", AlisaText::resonance });
        under (g, cutoffX, rowB + 48.0f, { "VIBRATION", AlisaText::vibration });
        under (g, resonanceX, rowB + 48.0f, { "TRACKING", AlisaText::tracking });
    }

    static void paintFilterContour (juce::Graphics& g)
    {
        box (g, across (68.0f), frameTop, across (91.3f), upperBottom);
        boxTitle (g, across (68.0f), across (91.3f), upperBottom, { "FILTER CONTOUR", AlisaText::filterContour });
        AlisaLook::contourSymbol (g, at (attackX, rowA + 37.0f), Contour::twoStages, 0);
        added (g, attackX, rowA + 57.0f, "ATTACK");
        AlisaLook::contourSymbol (g, at (decayX, rowA + 37.0f), Contour::twoStages, 1);
        added (g, decayX, rowA + 57.0f, "DECAY");
        AlisaLook::polyline (g, { at (amountX, rowA), at (contourOnX, rowA) }, thin);
        under (g, amountX, rowA + 45.0f, { "AMOUNT", AlisaText::amount });
    }

    static void paintSignalContour (juce::Graphics& g)
    {
        box (g, across (68.0f), lowerTop, across (91.3f), frameBottom);
        boxTitle (g, across (68.0f), across (91.3f), frameBottom, { "SIGNAL CONTOUR", AlisaText::signalContour });
        AlisaLook::contourSymbol (g, at (attackX, rowB + 37.0f), Contour::twoStages, 0);
        added (g, attackX, rowB + 57.0f, "ATTACK");
        AlisaLook::contourSymbol (g, at (decayX, rowB + 37.0f), Contour::twoStages, 1);
        added (g, decayX, rowB + 57.0f, "DECAY");
        AlisaLook::contourSymbol (g, at (contourOnX, rowB + 37.0f), Contour::held, 2);
        added (g, contourOnX, rowB + 57.0f, "RELEASE");
    }

    static void paintOutput (juce::Graphics& g)
    {
        box (g, across (92.4f), frameTop, across (100.0f), frameBottom);
        boxTitle (g, across (92.4f), across (100.0f), frameBottom, { "OUTPUT", AlisaText::output });
        under (g, outputX, rowA + 50.0f, { "LEVEL", AlisaText::level });
        paintPowerLamp (g, at (103.0f, 199.0f));
        under (g, 103.0f, 221.0f, { "POWER", AlisaText::power });
    }

    static void paintModulation (juce::Graphics& g)
    {
        box (g, 22.0f, bandTop, 268.0f, bandBottom);
        boxTitle (g, 22.0f, 268.0f, bandBottom, { "MODULATION", AlisaText::modulation });
        AlisaLook::polyline (g, { tempoCentre, lampCentre }, thin);
        AlisaLook::caption (g, { tempoCentre.x, 447.0f }, { "TEMPO", AlisaText::tempo });

        AlisaLook::caption (g, { 170.0f, 461.0f }, { "DEPTH", AlisaText::depth });
        AlisaLook::polyline (g, { { 160.0f, 476.0f }, { 173.0f, 476.0f }, { 179.0f, 480.0f }, { 173.0f, 484.0f },
                                  { 160.0f, 484.0f }, { 160.0f, 476.0f } }, 1.3f);
        // Escala en cuña impresa a la derecha de la rueda
        const Point corner { wheelX + 18.0f, wheelTop };
        AlisaLook::polyline (g, { corner, corner.translated (14.0f, 0.0f), corner.translated (0.0f, wheelHeight),
                                  corner }, 1.3f);
        LabelStyle digits;
        digits.size = 8.5f;
        AlisaLook::english (g, { wheelX + 40.0f, wheelTop + 4.0f }, "10", digits);
        AlisaLook::english (g, { wheelX + 27.0f, wheelTop + wheelHeight + 2.0f }, "0", digits);
    }

    // Corchete de los rótulos de la trasera, con las patas hacia abajo y las dos palabras una sobre otra
    static void rearBracket (juce::Graphics& g, float left, float right, float y, const Caption& words)
    {
        constexpr float halfGap = 62.0f;
        const auto middle = 0.5f * (left + right);
        AlisaLook::polyline (g, { { left, y + 8.0f }, { left, y }, { middle - halfGap, y } }, 1.3f);
        AlisaLook::polyline (g, { { middle + halfGap, y }, { right, y }, { right, y + 8.0f } }, 1.3f);
        connectorCaption (g, { middle, y + 1.0f }, words);
    }

    static void paintConnectors (juce::Graphics& g)
    {
        constexpr float row = bandTop + 98.0f;
        constexpr float captionY = row + 48.0f;
        constexpr float bracketY = bandTop + 52.0f;
        connectorBox (g, { rearLeft, bandTop, rearWidth, bandBottom - bandTop }, "REAR (DRAWN ONLY)");

        rearBracket (g, 690.0f, 960.0f, bracketY, { "MAINS 50 HZ", AlisaText::mains });
        paintRoundSwitch (g, { 700.0f, row });
        connectorCaption (g, { 700.0f, captionY }, { "ON", AlisaText::on });
        paintMains (g, { 805.0f, row });
        connectorCaption (g, { 805.0f, captionY }, { "220 V", AlisaText::mainsVolts });
        paintFuse (g, { 900.0f, row });
        connectorCaption (g, { 900.0f, captionY }, { "0.5 A", AlisaText::fuse });
        connectorCaption (g, { 965.0f, captionY }, { "SERIAL NO.", AlisaText::serial });

        paintDin (g, { 1040.0f, row });
        connectorCaption (g, { 1040.0f, captionY }, { "OUTPUT", AlisaText::output });
        paintDin (g, { 1150.0f, row });
        connectorCaption (g, { 1150.0f, captionY }, { "GENERATOR", AlisaText::generator });

        rearBracket (g, 1230.0f, 1490.0f, bracketY, { "EXTERNAL START", AlisaText::externalStart });
        paintDin (g, { 1255.0f, row });
        connectorCaption (g, { 1255.0f, captionY }, { "OUTPUT", AlisaText::output });
        paintDin (g, { 1360.0f, row });
        connectorCaption (g, { 1360.0f, captionY }, { "INPUT", AlisaText::input });
        paintRoundSwitch (g, { 1465.0f, row });
        connectorCaption (g, { 1465.0f, captionY }, { "ON", AlisaText::on });
        paintDin (g, { 1537.0f, row }, 15.0f);
        connectorCaption (g, { 1537.0f, captionY }, { "PHONES", AlisaText::phones });
    }
};
