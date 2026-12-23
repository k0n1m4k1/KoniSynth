// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, tras UI/ChipPanel.h y antes de UI/Editor.h, dentro de la misma unidad de compilación;
// usa las declaraciones previas (JUCE, Params, MegaDriveEngine, ModViews: StageEnvView, ChipPanel: ChipControl, ChipButton,
// ChipLook, RackSurface). No es una cabecera independiente.
#pragma once

//==============================================================================
// Panel del motor Mega Drive con el aspecto de la consola (maqueta aprobada: User/Mega Drive/Panel/mockup-rack.html).
// Diseño de 1600 x 500 px, escalado al módulo como el del 8-Bit (posiciones con sx y sy; tamaños con la menor, s).
//  - Columna de la consola vista desde arriba: POWER (decoración), LED de actividad (monitor verde: encendido mientras el motor suena),
//    RESET = PANIC, ranura con el cartucho = la muestra del DAC del canal 6 (Sample...), y en recuadros discontinuos lo que
//    no está en la consola: el DAC del driver (velocidad, raíz, inicio, duración, bucle), el modelo y la salida.
//  - Placa del chip FM (YM2612 / YM3438): los 8 algoritmos dibujados, feedback, LFO, paneo y la rejilla de los 4 operadores
//    con sus registros (filas de las portadoras en rojo; CH3 SPECIAL da a OP1-OP3 su propia altura).
//  - Placa del PSG SN76489 (ruido y su velocidad) y, en discontinuo, el driver de sonido: voces, envolvente del PSG,
//    velocity y Frame Macros...
// El diálogo Operators... (MdPanel) se conserva en la cabecera: los mismos parámetros en una ventana aparte.
// Colores fijos de la consola (negro, serigrafía plata, acento rojo): no siguen el skin. Marca en texto plano, sin logotipo.

namespace MdLook
{
    inline const ChipTheme& theme()
    {
        using C = juce::Colour;
        // body, body2, edge, block, blockEdge, trim, accent, silk, silk2, cap1, cap2, btn, btnSel, btnText, screen, screenText,
        // led, vent, ventDark, lcd, lcdInk, addition (colores de gen_mockup.py)
        static const ChipTheme t { C (0xff1a1a1c), C (0xff121214), C (0xff3a3a3d), C (0xff161618), C (0xff333336), C (0xff000000),
                                   C (0xffd8262e), C (0xffc8c8cc), C (0xff8c8c92), C (0xff8e8e96), C (0xff2e2e33), C (0xff2b2b2f),
                                   C (0xff3a1416), C (0xfff2f2f2), C (0xff08090b), C (0xfff2f2f2), C (0xffe8282e), C (0xff050506),
                                   C (0xff1d1d21), C (0xff000000), C (0xff000000), C (0xffe3b04b) };
        return t;
    }

    // Disposición de cada algoritmo del YM2612 en su celda (cajas de 15 px en 74 x 60) y sus conexiones; las portadoras,
    // de MegaDriveEngine::carriers. Mismo dibujo que la maqueta (AlgorithmDiagram.h / MegaDriveEngine::describe)
    struct Alg { juce::Point<float> pos[4]; std::vector<std::pair<int, int>> edges; };
    inline const Alg& alg (int n)
    {
        static const Alg algs[8] = {
            { { { 0, 22 }, { 20, 22 }, { 40, 22 }, { 60, 22 } }, { { 1, 2 }, { 2, 3 }, { 3, 4 } } },
            { { { 8, 8 }, { 8, 36 }, { 36, 22 }, { 60, 22 } }, { { 1, 3 }, { 2, 3 }, { 3, 4 } } },
            { { { 30, 4 }, { 2, 36 }, { 30, 36 }, { 60, 22 } }, { { 1, 4 }, { 2, 3 }, { 3, 4 } } },
            { { { 2, 4 }, { 30, 4 }, { 30, 36 }, { 60, 22 } }, { { 1, 2 }, { 2, 4 }, { 3, 4 } } },
            { { { 12, 6 }, { 46, 6 }, { 12, 36 }, { 46, 36 } }, { { 1, 2 }, { 3, 4 } } },
            { { { 8, 22 }, { 50, 0 }, { 50, 22 }, { 50, 44 } }, { { 1, 2 }, { 1, 3 }, { 1, 4 } } },
            { { { 6, 6 }, { 6, 40 }, { 32, 40 }, { 58, 40 } }, { { 1, 2 } } },
            { { { 0, 22 }, { 20, 22 }, { 40, 22 }, { 60, 22 } }, {} } };
        return algs[juce::jlimit (0, 7, n)];
    }
}

class MegaDrivePanel : public juce::Component, public RackSurface, private juce::Timer
{
public:
    static constexpr float designW = 1600.0f, designH = 500.0f;

    std::function<void()> onSample, onMacros, onOperators; // los pone el editor: Sample..., Frame Macros... y Operators...

    explicit MegaDrivePanel (KoniSynthProcessor& p) : koni (p)
    {
        using K = ChipControl::Kind;
        const auto add = [this] (const juce::String& id, K k, float x, float y, float w, float h, const juce::String& tip = {}) -> ChipControl&
        {
            auto& c = *controls.emplace_back (std::make_unique<ChipControl> (koni, id, k, tip.isNotEmpty() ? tip : paramTooltip (koni.apvts, id)));
            c.theme = &MdLook::theme();
            c.pointer = MdLook::theme().accent;
            addAndMakeVisible (c);
            places.push_back ({ x, y, w, h });
            return c;
        };
        const auto addition = [this] (const juce::String& id) { return paramTooltip (koni.apvts, id) + " Not on the original."; };
        const auto ledRow = [&] (const juce::String& id, float x, float y, float w, float h, juce::StringArray labels,
                                 ChipControl::Kind k, const juce::String& tip = {}) -> ChipControl&
        {
            auto& c = add (id, k, x, y, w, h, tip);
            c.ledButtons = true;
            c.labels = std::move (labels);
            return c;
        };

        // ---- Consola: DAC del canal 6 (driver), modelo y salida (rectángulos en px de diseño: x, y, ancho, alto)
        dacControls.push_back (&ledRow ("mdDacRate", 96, 264, 266, 22, { "6.5k", "8k", "11k", "16k", "22k" }, K::segH, addition ("mdDacRate")));
        for (auto [id, x] : std::initializer_list<std::pair<const char*, float>> { { "mdSampleRoot", 24.0f }, { "mdSampleStart", 110.0f }, { "mdSampleLength", 196.0f } })
        {
            auto& c = add (id, K::cell, x, 314, 76, 30, addition (id));
            c.showBar = false; // como en el diálogo Sample: el valor, sin barra
            dacControls.push_back (&c);
        }
        dacControls.push_back (&ledRow ("mdSampleLoop", 282, 314, 80, 30, { "LOOP" }, K::segH, addition ("mdSampleLoop")));
        // Datos de cada modelo: Nuked-OPN2 (ladder), Genesis Plus GX y ajustes del Mega Sg (filtro), Wikipedia "Yamaha YM2612"
        ledRow ("mdModel", 80, 394, 284, 26, { "MODEL 1", "MODEL 2", "CLEAN" }, K::segH,
                "MODEL: " + paramTooltip (koni.apvts, "mdModel") + " Not on the original (the board revision).").itemTips = {
            "Model 1: discrete Yamaha YM2612 (first Mega Drive / Genesis boards). FM at 53,267 Hz (master clock / 1008). Its 9-bit DAC "
            "outputs each channel 1 cycle in 4 and the sign the rest: a jump of ~1.6 % of full scale at every zero crossing "
            "(the 'ladder effect') that adds grit to quiet notes. Analog output low-pass ~3.4 kHz.",
            "Model 2: Yamaha YM3438 (OPN2C) core inside the later ASIC: no ladder effect and a cleaner low end; some early games "
            "that relied on the ladder sound quieter. Same ~3.4 kHz FM low-pass as the emulators' Model 2 setting.",
            "Clean: YM3438 core without the analog low-pass filter: the raw digital output, brighter than any real console. "
            "Not on the original." };
        output = &ledRow ("mdOutput", 80, 438, 284, 30, { "PHONES \xc2\xb7 STEREO", "A/V \xc2\xb7 MONO" }, K::segH,
                          paramTooltip (koni.apvts, "mdOutput") + " The jacks are the console's; choosing one here is not on the original.");

        // ---- Chip FM: algoritmo (8 diagramas), feedback, LFO, paneo
        auto& algorithm = add ("mdAlgorithm", K::segH, 396, 68, 406, 142);
        algorithm.columns = 4;
        algorithm.drawItem = [this] (juce::Graphics& g, juce::Rectangle<float> b, int n, bool sel) { drawAlgorithm (g, b, n, sel); };
        add ("mdFeedback", K::knob, 806, 80, 80, 100).title = "FEEDBACK";
        add ("mdLfo", K::knob, 888, 78, 80, 104).title = "RATE";
        add ("mdPms", K::knob, 958, 78, 80, 104).title = "PMS";
        add ("mdAms", K::knob, 1028, 78, 80, 104).title = "AMS";
        ledRow ("mdPan", 1116, 70, 98, 132, { "CENTER", "LEFT", "RIGHT", "ALT L/R", "SPREAD" }, K::segV,
                paramTooltip (koni.apvts, "mdPan") + " Center, Left and Right are the chip's B4h register; Alternate and Spread, the driver's.");

        // ---- Rejilla de operadores: TL MUL DT AR DR SR SL RR KS AM SSG-EG y CH3 SPECIAL (OP1-OP3)
        static const char* fields[] = { "Tl", "Mul", "Dt", "Ar", "Dr", "Sr", "Sl", "Rr", "Ks", "Am", "Ssg" };
        for (int op = 1; op <= 4; ++op)
        {
            const auto y = rowY (op);
            auto x = gridX + colW[0];
            for (int f = 0; f < 11; ++f)
            {
                const auto w = colW[(size_t) f + 1];
                const auto id = "md" + juce::String (op) + fields[f];
                if (f == 9) // AM: el LED del bit
                    add (id, K::led, x + 0.5f * w - 13.0f, y + 9.0f, 26, 26);
                else
                {
                    auto& c = add (id, K::cell, x + 3, y + 2, w - 6, 40);
                    c.barInverted = f == 0;  // TL: atenuación; la barra, el nivel
                    c.showBar = f != 10;      // SSG-EG: modo, sin barra
                    if (f == 10)
                        c.format = [this, id] { return shortSsg (koni.apvts.getParameter (id)->getCurrentValueAsText()); };
                }
                x += w;
            }
            if (op <= 3)
            {
                static const char* ch3[] = { "mdCh3Op1", "mdCh3Op2", "mdCh3Op3" }; // IDs literales (Tests/test_ui_reach.py)
                const juce::String ch3Id (ch3[op - 1]);
                auto& c = add (ch3Id, K::cell, x + 3, y + 2, colW[12] - 6, 40,
                               paramTooltip (koni.apvts, ch3Id)
                                   + " The chip's CH3 special mode gives OP1-OP3 their own frequency; setting it in semitones is the driver's.");
                c.format = [this, ch3Id]
                {
                    const auto v = juce::roundToInt (koni.apvts.getRawParameterValue (ch3Id)->load());
                    return (v >= 0 ? "+" : "") + juce::String (v) + " st";
                };
                ch3Controls.push_back (&c);
            }
        }

        // ---- PSG y driver
        ledRow ("mdPsgNoise", 1312, 64, 264, 24, { "WHITE", "PERIODIC" }, K::segH);
        ledRow ("mdPsgNoiseRate", 1312, 96, 264, 24, { "KEY", "6991", "3496", "1748" }, K::segH);
        auto& voice = ledRow ("mdVoice", 1248, 174, 328, 80, { "FM (6 CH)", "FM + PSG", "PSG TONE (3 CH)", "PSG NOISE", "DAC SAMPLE (CH 6)", "FM CH3 SPECIAL" },
                              K::segH, addition ("mdVoice"));
        voice.columns = 2;
        static const char* env[] = { "mdPsgAttack", "mdPsgDecay", "mdPsgSustain", "mdPsgRelease" };
        static const char* envTitles[] = { "A", "D", "S", "R" };
        for (int i = 0; i < 4; ++i)
            add (env[i], K::vslider, 1418.0f + 42.0f * (float) i, 282, 38, 140, addition (env[i])).title = envTitles[i];
        ledRow ("mdVelocity", 1248, 444, 130, 30, { "VELOCITY" }, K::segH, addition ("mdVelocity"));

        addAndMakeVisible (psgEnv);

        // ---- Botones
        sampleButton.text = juce::String::fromUTF8 ("SAMPLE\xe2\x80\xa6");
        sampleButton.setTooltip ("The cartridge is the sample of channel 6's DAC (Voice = DAC Sample): load a sound (WAV, AIFF, FLAC, OGG, "
                                 ".sf2); it is converted to the 8-bit DAC at the DAC Rate. Not on the original.");
        sampleButton.onClick = [this] { if (onSample) onSample(); };
        macrosButton.text = juce::String::fromUTF8 ("FRAME MACROS\xe2\x80\xa6");
        macrosButton.setTooltip ("Per-frame macros of the sound driver (59.92 Hz): volume, arpeggio and pitch for FM and PSG, and the PSG "
                                 "noise type. Not on the original (the game's sound driver).");
        macrosButton.onClick = [this] { if (onMacros) onMacros(); };
        operatorsButton.text = juce::String::fromUTF8 ("OPERATORS\xe2\x80\xa6");
        operatorsButton.setTooltip ("Open the Mega Drive editor: the 4 operators with the YM2612's own registers, in a window of their own "
                                    "(the same parameters as the grid).");
        operatorsButton.onClick = [this] { if (onOperators) onOperators(); };
        // RESET de la consola: reinicia el juego y con él calla el chip. Aquí, el PANIC del editor (mismas acción y MIDI Learn)
        resetButton.text = "RESET";
        resetButton.setTooltip ("RESET: on the console it restarts the game, which silences the chips. Here it is PANIC: silences "
                                "everything at once (all notes off and effect tails cleared). Right-click: MIDI Learn.");
        resetButton.learn = &koni.midiLearn;
        resetButton.action = MidiLearn::actionPanic;
        resetButton.onClick = [this] { koni.requestPanic(); };
        for (auto* b : { &sampleButton, &macrosButton, &operatorsButton, &resetButton })
        {
            b->theme = &MdLook::theme();
            addAndMakeVisible (*b);
        }

        applyState();
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        const auto& t = MdLook::theme();
        const auto model = shownModel;
        const auto box = [this] (float x, float y, float w, float h) { return juce::Rectangle<float> (x * sx, y * sy, w * sx, h * sy); };
        // Texto: y es el centro de la línea; x el borde izquierdo (o el centro / el borde derecho según j)
        const auto text = [&] (const juce::String& str, float x, float y, float px, juce::Colour c, float width,
                               juce::Justification j = juce::Justification::centredLeft, bool mono = false)
        {
            g.setColour (c);
            g.setFont (mono ? ChipLook::mono (px * s) : ChipLook::font (px * s));
            const auto w = width * sx, h = px * s * 1.5f;
            const auto left = j == juce::Justification::centred ? x * sx - 0.5f * w : j == juce::Justification::centredRight ? x * sx - w : x * sx;
            g.drawFittedText (str, juce::Rectangle<float> (left, y * sy - 0.5f * h, w, h).toNearestInt(), j, 1, 0.7f);
        };
        const auto u8 = [] (const char* str) { return juce::String::fromUTF8 (str); };
        // Recuadro discontinuo de lo añadido, con su rótulo sobre el borde de arriba, a la izquierda (como la maqueta)
        const auto dashed = [&] (float x, float y, float w, float h, const juce::String& caption)
        {
            juce::Path p;
            p.addRoundedRectangle (box (x, y, w, h), 5.0f * s);
            juce::Path d;
            const float dash[] = { 6.0f * s, 4.0f * s };
            juce::PathStrokeType (1.3f * s).createDashedStroke (d, p, dash, 2);
            g.setColour (t.addition);
            g.fillPath (d);
            g.setFont (ChipLook::font (10.0f * s));
            const auto cw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), caption) + 10.0f * s;
            const auto tag = juce::Rectangle<float> (cw, 15.0f * s).withPosition ((x + 6.0f) * sx, y * sy - 7.5f * s);
            g.setColour (t.body2);
            g.fillRoundedRectangle (tag, 2.0f * s);
            g.setColour (t.addition);
            g.drawText (caption, tag, juce::Justification::centred, false);
        };
        const auto plate = [&] (float x, float y, float w, float h)
        {
            g.setColour (t.block);
            g.fillRoundedRectangle (box (x, y, w, h), 6.0f * s);
            g.setColour (t.blockEdge);
            g.drawRoundedRectangle (box (x, y, w, h), 6.0f * s, 1.0f);
        };
        // Cabecera de una placa con las patillas del chip
        const auto chipHeader = [&] (float x, float w, float pinsFrom, int pins, float pitch)
        {
            g.setColour (juce::Colour (0xff202023));
            g.fillRoundedRectangle (box (x, 10, w, 30), 6.0f * s);
            g.setColour (juce::Colour (0xff6e6e74));
            for (int i = 0; i < pins; ++i)
                g.fillRect (box (x + pinsFrom + pitch * (float) i, 6, 6, 5));
        };

        // Caja negra con su degradado
        const auto all = getLocalBounds().toFloat();
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1e1e20), 0.0f, 0.0f, juce::Colour (0xff0e0e0f), 0.0f, all.getBottom(), false));
        g.fillRoundedRectangle (all, 12.0f * s);
        g.setColour (t.edge);
        g.drawRoundedRectangle (all.reduced (0.75f), 12.0f * s, 1.5f);

        // ---- Consola vista desde arriba
        text ("SEGA", 18, 23, 15, juce::Colour (0xff3f7fe0), 66);
        text ("MEGA DRIVE", 88, 23, 15, t.btnText, 136);
        text (model == 0 ? "MODEL 1" : model == 1 ? "MODEL 2" : "CLEAN", 226, 23, 13, t.accent, 90);
        g.setColour (juce::Colour (0xff050506));
        for (int i = 0; i < 9; ++i)
            g.fillRoundedRectangle (box (318, 44.0f + 9.0f * (float) i, 46, 4), 2.0f * s);
        const auto centre = juce::Point<float> (198.0f * sx, 136.0f * sy);
        const auto ring = [&] (float r, juce::Colour c, float width)
        {
            g.setColour (c);
            g.drawEllipse (juce::Rectangle<float> (2.0f * r * s, 2.0f * r * s).withCentre (centre), width * s);
        };
        if (model == 0)
        {
            // Model 1: anillo con estrías alrededor de la ranura e interruptor POWER deslizante
            for (auto r : { 96.0f, 88.0f, 80.0f, 72.0f })
                ring (r, juce::Colour (0xff2e2e31), 3.0f);
            g.setColour (juce::Colour (0xff121214));
            g.fillEllipse (juce::Rectangle<float> (132.0f * s, 132.0f * s).withCentre (centre));
            g.setColour (juce::Colour (0xff050506));
            g.fillRoundedRectangle (box (26, 66, 60, 18), 9.0f * s);
            g.setColour (juce::Colour (0xff5a5a60));
            g.fillRoundedRectangle (box (56, 68, 28, 14), 7.0f * s); // en ON: siempre encendida
            text ("OFF", 30, 96, 11, t.silk2, 40);
            text ("ON", 82, 96, 11, t.silk2, 40, juce::Justification::centredRight);
        }
        else
        {
            // Model 2 / Clean: caja compacta, botón redondo de POWER, sin el anillo con estrías
            ring (80, juce::Colour (0xff28282b), 2.0f);
            g.setColour (juce::Colour (0xff121214));
            g.fillEllipse (juce::Rectangle<float> (140.0f * s, 140.0f * s).withCentre (centre));
            g.setGradientFill (juce::ColourGradient (t.cap1, 50.0f * sx, 72.0f * sy, t.cap2, 70.0f * sx, 95.0f * sy, false));
            g.fillEllipse (juce::Rectangle<float> (30.0f * s, 30.0f * s).withCentre ({ 56.0f * sx, 80.0f * sy }));
        }
        text ("POWER", 56, 54, 12, t.silk, 80, juce::Justification::centred);
        // LED de actividad: monitor verde (el rojo es "función encendida" en el resto del programa), encendido mientras el
        // motor suena (su salida antes de los efectos)
        {
            const auto c = juce::Point<float> (56.0f * sx, 124.0f * sy);
            if (activity)
            {
                g.setColour (MonitorLed::on.withAlpha (0.25f));
                g.fillEllipse (juce::Rectangle<float> (20.0f * s, 20.0f * s).withCentre (c));
            }
            g.setColour (activity ? MonitorLed::on : MonitorLed::off);
            g.fillEllipse (juce::Rectangle<float> (12.0f * s, 12.0f * s).withCentre (c));
            text ("ACTIVITY", 56, 144, 11, t.silk2, 80, juce::Justification::centred);
        }
        text ("= PANIC", 56, 222, 11, t.silk2, 80, juce::Justification::centred);
        // Ranura y cartucho = la muestra del DAC
        g.setColour (juce::Colour (0xff030303));
        g.fillRoundedRectangle (box (118, 120, 160, 30), 3.0f * s);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2c2c2f), 0.0f, 62.0f * sy, juce::Colour (0xff18181a), 0.0f, 134.0f * sy, false));
        g.fillRoundedRectangle (box (126, 62, 144, 72), 4.0f * s);
        g.setColour (juce::Colour (0xffd9d9dc));
        g.fillRoundedRectangle (box (134, 68, 128, 40), 2.0f * s);
        text ("DAC SAMPLE", 198, 80, 11, juce::Colour (0xff111111), 120, juce::Justification::centred);
        text (sampleName.isEmpty() ? juce::String ("no sample") : sampleName, 198, 97, 11, juce::Colour (0xff333333), 120, juce::Justification::centred, true);

        dashed (14, 250, 356, 112, "DAC CH 6 " + u8 ("\xc2\xb7") + " DRIVER " + u8 ("\xc2\xb7") + " NOT ON THE ORIGINAL");
        text ("DAC RATE", 24, 274, 12, t.silk, 70);
        text ("ROOT", 62, 304, 12, t.silk, 76, juce::Justification::centred);
        text ("START", 148, 304, 12, t.silk, 76, juce::Justification::centred);
        text ("LENGTH", 234, 304, 12, t.silk, 76, juce::Justification::centred);
        text ("LOOP", 322, 304, 12, t.silk, 76, juce::Justification::centred);
        dashed (14, 378, 356, 108, "MODEL / OUTPUT " + u8 ("\xc2\xb7") + " NOT ON THE ORIGINAL");
        text ("MODEL", 24, 406, 12, t.silk, 56);
        text ("OUTPUT", 24, 452, 12, t.silk, 56);

        // ---- Chip FM
        const float bx = 384, bw = 840;
        plate (bx, 10, bw, 480);
        chipHeader (bx, bw, 300, 40, 13);
        text (model == 0 ? "YM2612  FM" : "YM3438 (OPN2C)  FM", bx + 12, 26, 15, t.btnText, 210);
        text (u8 ("6 CH \xc3\x97 4 OP \xc2\xb7 53,267 Hz"), model == 0 ? bx + 200 : bx + 232, 26, 12, t.silk, 200);
        text (model == 0 ? u8 ("9-BIT DAC \xc2\xb7 LADDER EFFECT \xc2\xb7 LOW-PASS 3.39 kHz")
                         : model == 1 ? u8 ("NO LADDER \xc2\xb7 LOW-PASS 3.39 kHz") : u8 ("NO LADDER \xc2\xb7 NO ANALOG LOW-PASS"),
              bx + bw - 12, 26, 12, t.accent, 330, juce::Justification::centredRight);
        text ("ALGORITHM", bx + 12, 56, 12, t.silk, 90);
        text (juce::String (shownAlg) + u8 (" \xc2\xb7 ") + juce::String (MegaDriveEngine::describe (shownAlg)),
              bx + 104, 56, 11, t.silk2, 190);
        g.setColour (t.blockEdge);
        g.drawRoundedRectangle (box (888, 46, 220, 160), 4.0f * s, 1.0f);
        text ("LFO", 900, 58, 12, t.accent, 60);
        text ("PAN (B4h)", 1118, 58, 12, t.silk, 98);
        // Rejilla de operadores
        g.setColour (t.blockEdge);
        g.drawRoundedRectangle (box (bx + 8, 214, bw - 16, 270), 4.0f * s, 1.0f);
        static const char* heads[] = { "", "TL", "MUL", "DT", "AR", "DR", "SR", "SL", "RR", "KS", "AM", "SSG-EG", "CH3 SPECIAL" };
        static const char* ranges[] = { "", "0-127", "0-15", "\xc2\xb1" "3", "0-31", "0-31", "0-31", "0-15", "0-15", "0-3", "on/off", "off, 0-7", "semitones" };
        {
            auto x = gridX;
            for (size_t c = 0; c < colW.size(); ++c)
            {
                if (c > 0)
                {
                    text (heads[c], x + 0.5f * colW[c], 242, 12, t.btnText, colW[c], juce::Justification::centred);
                    text (u8 (ranges[c]), x + 0.5f * colW[c], 258, 11, t.silk2, colW[c], juce::Justification::centred);
                }
                x += colW[c];
            }
            text ("FREQUENCY", gridX + 64 + 64 + 54 + 27, 228, 11, t.accent, 120, juce::Justification::centred);
            text ("ENVELOPE", gridX + 64 + 64 + 108 + 135, 228, 11, t.accent, 120, juce::Justification::centred);
        }
        const auto total = std::accumulate (colW.begin(), colW.end(), 0.0f);
        const auto carriers = MegaDriveEngine::carriers (shownAlg);
        for (int op = 1; op <= 4; ++op)
        {
            const auto y = rowY (op);
            const auto car = ((carriers >> (op - 1)) & 1) != 0;
            if (car)
            {
                g.setColour (juce::Colour (0xff3a1416));
                g.fillRoundedRectangle (box (gridX - 4, y - 3, total + 4, 50), 3.0f * s);
            }
            text ("OP" + juce::String (op), gridX + 6, y + 16, 14, t.btnText, 56);
            text (car ? "CARRIER" : "MOD", gridX + 6, y + 34, 11, car ? t.accent : t.silk2, 56);
        }
        // CH3 SPECIAL de OP4: sigue la tecla (no es un parámetro)
        {
            const auto x = gridX + total - colW[12] + 3, y = rowY (4) + 2;
            g.setColour (t.screen.withAlpha (shownVoice == 5 ? 1.0f : 0.4f));
            g.fillRoundedRectangle (box (x, y, colW[12] - 6, 40), 2.0f * s);
            text ("KEY", x + 0.5f * (colW[12] - 6), y + 20, 12.5f, t.screenText.withAlpha (shownVoice == 5 ? 1.0f : 0.4f), colW[12] - 6,
                  juce::Justification::centred, true);
        }
        text ("active with Voice = CH3", gridX + total - 0.5f * colW[12], 480, 11, t.silk2, 140, juce::Justification::centred);

        // ---- PSG
        const float cx0 = 1236;
        plate (cx0, 10, 352, 118);
        chipHeader (cx0, 352, 150, 16, 12);
        text ("SN76489  PSG", cx0 + 12, 26, 15, t.btnText, 180);
        text (u8 ("3 SQUARE + NOISE \xc2\xb7 3,579,545 Hz"), cx0 + 340, 50, 11, t.silk2, 240, juce::Justification::centredRight);
        text ("NOISE", cx0 + 12, 76, 12, t.silk, 60);
        text ("RATE", cx0 + 12, 108, 12, t.silk, 60);
        dashed (cx0, 140, 352, 348, "SOUND DRIVER " + u8 ("\xc2\xb7") + " NOT ON THE ORIGINAL");
        text ("VOICE", cx0 + 12, 162, 12, t.accent, 80);
        text ("PSG ENVELOPE", cx0 + 12, 274, 12, t.accent, 120);
        text (u8 ("2 dB steps \xc2\xb7 59.92 Hz"), cx0 + 340, 274, 11, t.silk2, 150, juce::Justification::centredRight);
    }

    void resized() override
    {
        sx = (float) getWidth() / designW;
        sy = (float) getHeight() / designH;
        s = juce::jmin (sx, sy);
        for (size_t i = 0; i < controls.size(); ++i)
        {
            const auto& pl = places[i];
            controls[i]->s = s;
            controls[i]->setBounds (scaled (pl.x, pl.y, pl.w, pl.h));
        }
        // La pantalla de la envolvente se estira con el módulo (no es un mando)
        psgEnv.setBounds (juce::Rectangle<float> (1248.0f * sx, 288.0f * sy, 160.0f * sx, 118.0f * sy).toNearestInt());
        for (auto* b : { &sampleButton, &macrosButton, &operatorsButton, &resetButton })
            b->s = s;
        resetButton.setBounds (scaled (30, 184, 52, 26));
        sampleButton.setBounds (scaled (150, 112, 96, 22));
        macrosButton.setBounds (scaled (1392, 444, 184, 30));
        operatorsButton.setBounds (scaled (bxOperators, 45, 118, 21));
    }

private:
    struct Place { float x, y, w, h; };
    static constexpr float gridX = 396.0f, bxOperators = 684.0f;
    // Anchos de las columnas de la rejilla: OP, TL, MUL, DT, AR, DR, SR, SL, RR, KS, AM, SSG-EG, CH3 SPECIAL
    static constexpr std::array<float, 13> colW { 64, 64, 54, 54, 54, 54, 54, 54, 54, 50, 50, 110, 98 };
    static float rowY (int op) { return 270.0f + 52.0f * (float) (op - 1); }

    // Posición con sx / sy; tamaño con s, centrado en el rectángulo de diseño (los mandos no se deforman)
    juce::Rectangle<int> scaled (float x, float y, float w, float h) const
    {
        const auto c = juce::Point<float> ((x + 0.5f * w) * sx, (y + 0.5f * h) * sy);
        return juce::Rectangle<float> (w * s, h * s).withCentre (c).toNearestInt();
    }

    // "5 Once Inv, High" -> "5 ONCE INV HI": cabe en la celda
    static juce::String shortSsg (const juce::String& v)
    {
        return v.replace (", High", " Hi").replace ("Alternate", "Alt").toUpperCase();
    }

    // Celda de un algoritmo: número, cajas de los operadores (portadoras en rojo), conexiones, salida y feedback en OP1
    void drawAlgorithm (juce::Graphics& g, juce::Rectangle<float> b, int n, bool sel) const
    {
        const auto& t = MdLook::theme();
        g.setColour (sel ? juce::Colour (0xff232326) : juce::Colour (0xff0c0c0e));
        g.fillRoundedRectangle (b, 3.0f * s);
        g.setColour (sel ? t.accent : t.blockEdge);
        g.drawRoundedRectangle (b, 3.0f * s, sel ? 2.0f : 1.0f);
        g.setColour (sel ? t.accent : t.silk);
        g.setFont (ChipLook::font (13.0f * s));
        g.drawText (juce::String (n), juce::Rectangle<float> (b.getX() + 6.0f * s, b.getY() + 3.0f * s, 16.0f * s, 16.0f * s),
                    juce::Justification::centredLeft, false);
        // El dibujo es de 74 x 60 px de diseño, escalado a la celda
        const auto k = juce::jmin ((b.getWidth() - 30.0f * s) / 76.0f, (b.getHeight() - 10.0f * s) / 60.0f);
        const auto ox = b.getX() + 24.0f * s, oy = b.getY() + 6.0f * s, box = 15.0f * k;
        const auto& a = MdLook::alg (n);
        const auto carriers = MegaDriveEngine::carriers (n);
        const auto centre = [&] (int op) { return juce::Point<float> (ox + (a.pos[op - 1].x + 7.5f) * k, oy + (a.pos[op - 1].y + 7.5f) * k); };
        g.setColour (t.silk);
        for (const auto& [from, to] : a.edges)
            g.drawLine (juce::Line<float> (centre (from), centre (to)), 1.4f * s);
        const auto outY = b.getBottom() - 4.0f * s;
        g.setColour (t.accent.withAlpha (0.8f));
        for (int op = 1; op <= 4; ++op)
            if ((carriers >> (op - 1)) & 1)
                g.drawLine (centre (op).x, centre (op).y, centre (op).x, outY, 1.4f * s);
        g.drawLine (ox, outY, b.getRight() - 6.0f * s, outY, 1.4f * s);
        // Realimentación de OP1
        {
            const auto p = juce::Point<float> (ox + a.pos[0].x * k, oy + a.pos[0].y * k);
            juce::Path fb;
            fb.startNewSubPath (p.x + box, p.y + 4.0f * k);
            fb.lineTo (p.x + box + 4.0f * k, p.y + 4.0f * k);
            fb.lineTo (p.x + box + 4.0f * k, p.y - 3.0f * k);
            fb.lineTo (p.x - 4.0f * k, p.y - 3.0f * k);
            fb.lineTo (p.x - 4.0f * k, p.y + 4.0f * k);
            fb.lineTo (p.x, p.y + 4.0f * k);
            g.setColour (t.silk2);
            g.strokePath (fb, juce::PathStrokeType (1.2f * s));
        }
        for (int op = 1; op <= 4; ++op)
        {
            const auto car = ((carriers >> (op - 1)) & 1) != 0;
            const auto r = juce::Rectangle<float> (box, box).withCentre (centre (op));
            g.setColour (car ? t.accent : juce::Colour (0xffd6d6da));
            g.fillRoundedRectangle (r, 2.0f * s);
            g.setColour (juce::Colours::black);
            g.drawRoundedRectangle (r, 2.0f * s, 1.0f);
            g.setColour (car ? juce::Colours::white : juce::Colour (0xff111111));
            g.setFont (ChipLook::font (9.5f * k));
            g.drawText (juce::String (op), r, juce::Justification::centred, false);
        }
    }

    float raw (const char* id) const { return koni.apvts.getRawParameterValue (id)->load(); }

    // Lo que depende del estado: modelo (rótulos de la salida), algoritmo, voz (atenuación del DAC y del CH3)
    void applyState()
    {
        shownModel = juce::jlimit (0, 2, (int) raw ("mdModel"));
        shownAlg = juce::jlimit (0, 7, (int) raw ("mdAlgorithm"));
        shownVoice = (int) raw ("mdVoice");
        // Model 1: auriculares en estéreo, A/V en mono; Model 2 (y Clean): A/V en estéreo, RF en mono
        output->labels = shownModel == 0 ? juce::StringArray { juce::String::fromUTF8 ("PHONES \xc2\xb7 STEREO"), juce::String::fromUTF8 ("A/V \xc2\xb7 MONO") }
                                         : juce::StringArray { juce::String::fromUTF8 ("A/V \xc2\xb7 STEREO"), juce::String::fromUTF8 ("RF \xc2\xb7 MONO") };
        output->repaint();
        // Mandos sin efecto con la voz actual al 35 % (como updateInert): el DAC solo con DAC Sample; CH3 solo con CH3 Special
        for (auto* c : dacControls)
            c->setAlpha (shownVoice == 4 ? 1.0f : 0.35f);
        sampleButton.setAlpha (shownVoice == 4 ? 1.0f : 0.35f);
        for (auto* c : ch3Controls)
            c->setAlpha (shownVoice == 5 ? 1.0f : 0.35f);
        repaint();
    }

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        for (auto& c : controls)
            c->refresh();
        const auto state = (int) raw ("mdModel") | ((int) raw ("mdAlgorithm") << 2) | ((int) raw ("mdVoice") << 5);
        if (state != shownState)
        {
            shownState = state;
            applyState();
        }
        const auto name = koni.getSampleInfo (KoniSynthProcessor::mdSample);
        // Retención de 4 lecturas (133 ms a 30 Hz): una nota corta se ve
        const auto count = koni.engineSoundCount();
        activityHold = count != soundSeen ? 4 : juce::jmax (0, activityHold - 1);
        soundSeen = count;
        const auto act = activityHold > 0;
        if (name != sampleName || act != activity)
        {
            sampleName = name;
            activity = act;
            repaint (scaled (0, 0, 370, 240)); // columna de la consola
        }
    }

    KoniSynthProcessor& koni;
    std::vector<std::unique_ptr<ChipControl>> controls;
    std::vector<Place> places;
    std::vector<ChipControl*> dacControls, ch3Controls;
    ChipControl* output = nullptr;
    StageEnvView psgEnv { koni.apvts, EngineEnv::mdPsg() };
    ChipButton sampleButton, macrosButton, operatorsButton, resetButton;
    juce::String sampleName;
    float sx = 1.0f, sy = 1.0f, s = 1.0f;
    int shownModel = 0, shownAlg = 0, shownVoice = 0, shownState = -1;
    bool activity = false;
    int activityHold = 0;
    juce::uint32 soundSeen = 0;
};
