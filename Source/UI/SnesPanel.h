// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, tras UI/MegaDrivePanel.h y antes de UI/Editor.h, dentro de la misma unidad de
// compilación; usa las declaraciones previas (JUCE, Params, ChipPanel: ChipControl, ChipButton, ChipTheme, ChipLook,
// RackSurface). No es una cabecera independiente.
#pragma once

//==============================================================================
// Panel del motor SNES con el aspecto de la Super Famicom / SNES PAL (maqueta aprobada: User/SNES/Panel/mockup-rack.html).
// Diseño de 1600 x 470 px, escalado al módulo como el del 8-Bit. Carcasa gris clara de dos tonos; cada bloque lleva el
// color de un botón del mando (un círculo, sin la letra): A rojo (fuente y voz), B amarillo (envolvente), X azul (salida), Y verde (eco).
//  - Arriba: la fuente BRR como una fila de cartuchos con el dibujo de su onda; la consola vista desde arriba (el cartucho
//    insertado muestra la fuente; POWER, decoración; RESET = PANIC; EJECT = Sample...) y las salidas traseras.
//  - Abajo, en el orden de la señal: la voz, la envolvente ADSR / GAIN y la placa del módulo de sonido con el eco.
// Recuadros discontinuos: lo que no está en el aparato. Emblema propio (rombo de cuatro círculos), no el logotipo;
// "SUPER FAMICOM" y "NINTENDO" en texto plano. Colores fijos: no siguen el skin.

namespace SnesLook
{
    using C = juce::Colour;
    inline const C caseTop { 0xffd9d7d2 }, caseLow { 0xffbcbab6 }, edge { 0xff8f8d89 }, blockTop { 0xffe8e6e2 }, blockLow { 0xffd2d0cc },
                   blockEdge { 0xffa9a7a2 }, housing { 0xffcbc9c4 }, silk { 0xff38363c }, silk2 { 0xff5e5b62 }, dark2 { 0xff45434b },
                   pcb { 0xff1f5a3b }, pcbTrace { 0xff2f7a52 }, pcbSilk { 0xffeef3ee }, pcbSilk2 { 0xffb9cfc0 }, chip { 0xff1c1c1f },
                   addition { 0xff8a6420 }, screen { 0xff1b1c22 }, screenText { 0xfff2c94c },
                   btnA { 0xffd22630 }, btnB { 0xfff0b400 }, btnX { 0xff2b55c0 }, btnY { 0xff1e9a4c };

    // Tema de los mandos de una sección: el acento es el color de su botón del mando; sobre la placa, serigrafía clara
    inline ChipTheme make (C accent, bool onPcb = false)
    {
        // body, body2, edge, block, blockEdge, trim, accent, silk, silk2, cap1, cap2, btn, btnSel, btnText, screen,
        // screenText, led, vent, ventDark, lcd, lcdInk, addition
        return { caseLow, caseTop, edge, blockTop, blockEdge, C (0xff2a2930), accent, onPcb ? pcbSilk : silk, onPcb ? pcbSilk2 : silk2,
                 C (0xff7a7782), C (0xff3a3840), C (0xfff1f0ed), accent, silk, dark2, onPcb ? pcbSilk : silk, C (0xffff3b2f), C (0xffcfcdc8),
                 C (0xff6f6d70), screen, screenText, addition };
    }
    inline const ChipTheme& themeA() { static const auto t = make (btnA); return t; }
    inline const ChipTheme& themeB() { static const auto t = make (btnB); return t; }
    inline const ChipTheme& themeX() { static const auto t = make (btnX); return t; }
    inline const ChipTheme& themeY() { static const auto t = make (btnY, true); return t; }
    // Botones oscuros de la consola (RESET, EJECT, FRAME MACROS...)
    inline const ChipTheme& themeDark()
    {
        static const ChipTheme t { caseLow, caseTop, edge, blockTop, blockEdge, C (0xff1d1c21), btnA, silk, silk2, C (0xff77737f),
                                   C (0xff46434c), C (0xff5d5a66), btnA, C (0xfff1f0ed), dark2, screenText, C (0xffff3b2f),
                                   C (0xffcfcdc8), C (0xff6f6d70), screen, screenText, addition };
        return t;
    }

    // Silueta de cartucho: hombros redondeados arriba, base recta (forma genérica)
    inline juce::Path cartridge (juce::Rectangle<float> r, float corner)
    {
        juce::Path p;
        const auto sh = r.getWidth() * 0.18f, notch = r.getHeight() * 0.06f;
        p.startNewSubPath (r.getX(), r.getBottom());
        p.lineTo (r.getX(), r.getY() + corner);
        p.quadraticTo (r.getX(), r.getY(), r.getX() + corner, r.getY());
        p.lineTo (r.getX() + sh, r.getY());
        p.lineTo (r.getX() + sh + notch, r.getY() + notch);
        p.lineTo (r.getRight() - sh - notch, r.getY() + notch);
        p.lineTo (r.getRight() - sh, r.getY());
        p.lineTo (r.getRight() - corner, r.getY());
        p.quadraticTo (r.getRight(), r.getY(), r.getRight(), r.getY() + corner);
        p.lineTo (r.getRight(), r.getBottom());
        p.closeSubPath();
        return p;
    }

    // Icono de la onda de cada fuente (0 Square ... 5 Bass, 6 User) dentro de r
    inline juce::Path waveIcon (int source, juce::Rectangle<float> r)
    {
        juce::Path p;
        const auto x0 = r.getX(), x1 = r.getRight(), yt = r.getY(), yb = r.getBottom(), ym = r.getCentreY(), h = r.getHeight() * 0.5f;
        const auto curve = [&] (int n, auto f)
        {
            for (int k = 0; k <= n; ++k)
            {
                const auto px = x0 + (x1 - x0) * (float) k / (float) n, py = ym - h * f ((float) k / (float) n);
                if (k == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
            }
        };
        const auto tau = juce::MathConstants<float>::twoPi;
        switch (source)
        {
            case 0: p.startNewSubPath (x0, yb); p.lineTo (x0, yt); p.lineTo (0.5f * (x0 + x1), yt); p.lineTo (0.5f * (x0 + x1), yb);
                    p.lineTo (x1, yb); p.lineTo (x1, yt); break;
            case 1: p.startNewSubPath (x0, yb); p.lineTo (0.5f * (x0 + x1), yt); p.lineTo (0.5f * (x0 + x1), yb); p.lineTo (x1, yt);
                    p.lineTo (x1, yb); break;
            case 2: curve (20, [tau] (float u) { return std::sin (tau * u); }); break;
            case 3:
                for (auto o : { -0.45f, 0.0f, 0.45f })
                    for (int k = 0; k <= 20; ++k)
                    {
                        const auto u = (float) k / 20.0f;
                        const auto px = x0 + (x1 - x0) * u, py = ym + o * h - 0.28f * h * std::sin (tau * (2.0f * u + o));
                        if (k == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
                    }
                break;
            case 4: curve (24, [tau] (float u) { return std::sin (tau * u) * (0.6f + 0.4f * std::cos (3.0f * tau * u)); }); break;
            case 5: curve (20, [tau] (float u) { return 0.75f * std::sin (tau * u) + 0.25f * std::sin (2.0f * tau * u); }); break;
            default: // fichero: hoja con la esquina doblada
                p.startNewSubPath (x0 + 4, yb); p.lineTo (x0 + 4, yt); p.lineTo (x1 - 8, yt); p.lineTo (x1 - 4, yt + 4); p.lineTo (x1 - 4, yb);
                p.closeSubPath(); p.startNewSubPath (x0 + 8, ym + 2); p.lineTo (x1 - 8, ym + 2); break;
        }
        return p;
    }
}

class SnesPanel : public juce::Component, public RackSurface, private juce::Timer
{
public:
    static constexpr float designW = 1600.0f, designH = 470.0f;

    std::function<void()> onSample, onMacros; // los pone el editor: Sample... (EJECT) y Frame Macros...

    explicit SnesPanel (KoniSynthProcessor& p) : koni (p)
    {
        using K = ChipControl::Kind;
        const auto add = [this] (const juce::String& id, K k, const ChipTheme& th, float x, float y, float w, float h,
                                 const juce::String& tip = {}) -> ChipControl&
        {
            auto& c = *controls.emplace_back (std::make_unique<ChipControl> (koni, id, k, tip.isNotEmpty() ? tip : paramTooltip (koni.apvts, id)));
            c.theme = &th;
            c.pointer = juce::Colour (0xfff4f3f0);
            addAndMakeVisible (c);
            places.push_back ({ x, y, w, h });
            return c;
        };
        const auto addition = [this] (const juce::String& id) { return paramTooltip (koni.apvts, id) + " Not on the original."; };
        const auto& A = SnesLook::themeA();
        const auto& B = SnesLook::themeB();
        const auto& X = SnesLook::themeX();
        const auto& Y = SnesLook::themeY();
        const auto white = juce::Colours::white;

        // ---- A: fuente (cartuchos) e interpolación / velocidad de la muestra de usuario (rectángulos en px de diseño)
        auto& source = add ("snesSource", K::segH, A, 24, 46, 386, 102);
        source.drawItem = [this] (juce::Graphics& g, juce::Rectangle<float> b, int i, bool sel) { drawCartridge (g, b, i, sel); };
        add ("snesInterp", K::segH, A, 30, 182, 204, 26, addition ("snesInterp")).labels = { "GAUSSIAN", "LINEAR", "NONE" };
        add ("snesUserRate", K::segH, A, 262, 182, 140, 26, addition ("snesUserRate")).labels = { "32", "16", "8" };
        for (auto* c : { controls[1].get(), controls[2].get() })
            c->selectedText = white;

        // ---- X: salidas traseras (los conectores son los botones), DAC y filtro
        auto& output = add ("snesOutput", K::segH, X, 1190, 58, 228, 92,
                            paramTooltip (koni.apvts, "snesOutput") + " The connectors are the console's; choosing one here is not on the original.");
        output.drawItem = [this] (juce::Graphics& g, juce::Rectangle<float> b, int i, bool sel) { drawJack (g, b, i, sel); };
        auto& dac = add ("snesDac", K::segV, X, 1440, 86, 126, 58, addition ("snesDac"));
        dac.labels = { "HOLD", "SMOOTH" };
        dac.selectedText = white;
        add ("snesFilter", K::toggle, X, 1440, 186, 110, 22,
             paramTooltip (koni.apvts, "snesFilter") + " The filter is the console's own; switching it off is not on the original.");
        add ("snesCleanMix", K::toggle, X, 1300, 185, 110, 22, addition ("snesCleanMix"));

        // ---- A: voz
        auto& volume = add ("snesVolume", K::knob, A, 26, 272, 88, 98);
        volume.title = "VOLUME";
        auto& noiseRate = add ("snesNoiseRate", K::knob, A, 132, 272, 100, 98);
        noiseRate.title = "NOISE RATE";
        // Ruido del S-DSP: un paso del LFSR cada period[rate] muestras a 32 kHz (Snes.h:462): 28 -> 32000 / 4 = 8 kHz
        noiseRate.format = [this]
        {
            static const int period[32] = { 0, 2048, 1536, 1280, 1024, 768, 640, 512, 384, 320, 256, 192, 160, 128, 96, 80,
                                            64, 48, 40, 32, 24, 20, 16, 12, 10, 8, 6, 5, 4, 3, 2, 1 };
            const auto r = juce::jlimit (0, 31, juce::roundToInt (raw ("snesNoiseRate")));
            if (r == 0)
                return juce::String::fromUTF8 ("0 \xc2\xb7 off");
            const auto hz = 32000.0 / period[r];
            return juce::String (r) + juce::String::fromUTF8 (" \xc2\xb7 ")
                   + (hz >= 1000.0 ? juce::String (hz / 1000.0, hz < 10000.0 ? 1 : 0) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz");
        };
        add ("snesNoise", K::toggle, A, 28, 428, 110, 22);
        add ("snesVelocity", K::toggle, A, 258, 304, 110, 22, addition ("snesVelocity"));
        auto& pan = add ("snesPan", K::knob, A, 258, 366, 68, 78, addition ("snesPan"));
        pan.title = "PAN";
        pan.format = [this]
        {
            const auto v = juce::roundToInt (100.0f * raw ("snesPan"));
            return v == 0 ? juce::String ("C") : (v < 0 ? "L " : "R ") + juce::String (std::abs (v));
        };
        auto& spread = add ("snesSpread", K::knob, A, 338, 366, 68, 78, addition ("snesSpread"));
        spread.title = "SPREAD";

        // ---- B: envolvente
        auto& mode = add ("snesEnvMode", K::segH, B, 442, 266, 214, 102);
        mode.columns = 2;
        mode.labels = { "ADSR", "DIRECT GAIN", "LINEAR DOWN", "EXP DOWN", "LINEAR UP", "BENT UP" };
        mode.selectedText = juce::Colour (0xff3a2e00);
        static const char* adsr[] = { "snesAttack", "snesDecay", "snesSustainLevel", "snesSustainRate" };
        static const char* adsrTitles[] = { "A", "D", "SL", "SR" };
        for (int i = 0; i < 4; ++i)
        {
            auto& c = add (adsr[i], K::vslider, B, 672.0f + 48.0f * (float) i, 288, 40, 146);
            c.title = adsrTitles[i];
            adsrControls.push_back (&c);
        }
        auto& gainRate = add ("snesGainRate", K::vslider, B, 878, 288, 40, 146);
        gainRate.title = "RATE";
        auto& gainLevel = add ("snesDirectGain", K::vslider, B, 930, 288, 40, 146);
        gainLevel.title = "LEVEL";
        gainControls = { &gainRate, &gainLevel };

        // ---- Y: eco y volumen principal, sobre la placa
        add ("snesEcho", K::toggle, Y, 1012, 360, 110, 22);
        add ("snesFir", K::segH, Y, 1044, 388, 152, 24).labels = { "FLAT", "LOW-PASS" };
        controls.back()->selectedText = white;
        const auto signedText = [this] (const char* id)
        {
            return [this, id]
            {
                const auto v = juce::roundToInt (raw (id));
                return (v > 0 ? "+" : "") + juce::String (v);
            };
        };
        auto& edl = add ("snesEdl", K::knob, Y, 1194, 341, 76, 84);
        edl.title = "EDL";
        // EDL: 16 ms por paso (512 muestras a 32 kHz; Help.h snesEdl)
        edl.format = [this] { const auto v = juce::roundToInt (raw ("snesEdl")); return juce::String (v) + juce::String::fromUTF8 (" \xc2\xb7 ") + juce::String (16 * v) + " ms"; };
        auto& efb = add ("snesEfb", K::knob, Y, 1282, 341, 76, 84);
        efb.title = "EFB";
        efb.format = signedText ("snesEfb");
        auto& evol = add ("snesEvol", K::knob, Y, 1366, 341, 76, 84);
        evol.title = "EVOL";
        evol.format = signedText ("snesEvol");
        auto& mvol = add ("snesMainVolume", K::knob, Y, 1474, 341, 76, 84);
        mvol.title = "MVOL";

        // ---- Botones oscuros
        const auto& D = SnesLook::themeDark();
        resetButton.text = {};
        resetButton.setTooltip ("RESET: on the console it restarts the game, which silences the sound chip. Here it is PANIC: silences "
                                "everything at once (all notes off and effect tails cleared). Right-click: MIDI Learn.");
        resetButton.learn = &koni.midiLearn;
        resetButton.action = MidiLearn::actionPanic;
        resetButton.onClick = [this] { koni.requestPanic(); };
        ejectButton.text = "EJECT";
        ejectButton.setTooltip ("EJECT = Sample...: this engine's own user sample for SOURCE = User: load a sound (WAV, AIFF, FLAC, OGG, .sf2) "
                                "to encode to BRR, or a .brr / .spc file to play as it is. Not on the original.");
        ejectButton.onClick = [this] { if (onSample) onSample(); };
        macrosButton.text = juce::String::fromUTF8 ("FRAME MACROS\xe2\x80\xa6");
        macrosButton.setTooltip ("Experimental per-frame macros (60.10 Hz): volume, arpeggio, pitch and noise per voice. Nintendo's N-SPC "
                                 "driver stepped by tempo ticks, not video frames. Not on the original (the game's sound driver).");
        macrosButton.onClick = [this] { if (onMacros) onMacros(); };
        for (auto* b : { &resetButton, &ejectButton, &macrosButton })
        {
            b->theme = &D;
            addAndMakeVisible (*b);
        }

        applyState();
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        using namespace SnesLook;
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
        // Círculo del color del botón del mando de la sección (sin la letra)
        const auto badge = [&] (float cx, float cy, juce::Colour c)
        {
            g.setColour (c);
            g.fillEllipse (juce::Rectangle<float> (20.0f * s, 20.0f * s).withCentre ({ cx * sx, cy * sy }));
        };
        const auto block = [&] (float x, float y, float w, float h, const juce::String& title, juce::Colour c,
                                const juce::String& sub = {}, bool low = false)
        {
            g.setColour (low ? blockLow : blockTop);
            g.fillRoundedRectangle (box (x, y, w, h), 8.0f * s);
            g.setColour (blockEdge);
            g.drawRoundedRectangle (box (x, y, w, h), 8.0f * s, 1.0f);
            badge (x + 20, y + 18, c);
            text (title, x + 36, y + 18, 14, silk, w * 0.6f);
            if (sub.isNotEmpty())
                text (sub, x + w - 12, y + 18, 12, silk2, w * 0.5f, juce::Justification::centredRight);
        };
        // Recuadro discontinuo de lo añadido, con su rótulo sobre el borde de arriba, a la derecha
        const auto dashed = [&] (float x, float y, float w, float h, juce::Colour tagBg, bool tag = true)
        {
            juce::Path p;
            p.addRoundedRectangle (box (x, y, w, h), 5.0f * s);
            juce::Path d;
            const float dash[] = { 6.0f * s, 3.0f * s };
            juce::PathStrokeType (1.6f * s).createDashedStroke (d, p, dash, 2);
            g.setColour (addition);
            g.fillPath (d);
            if (! tag)
                return;
            g.setFont (ChipLook::font (11.0f * s));
            const auto caption = juce::String ("NOT ON THE ORIGINAL");
            const auto cw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), caption) + 10.0f * s;
            const auto r = juce::Rectangle<float> (cw, 15.0f * s).withPosition ((x + w - 8.0f) * sx - cw, y * sy - 7.5f * s);
            g.setColour (tagBg);
            g.fillRoundedRectangle (r, 3.0f * s);
            g.setColour (addition);
            g.drawText (caption, r, juce::Justification::centred, false);
        };
        const auto slot = [&] (float cx, float top, float bot)
        {
            g.setColour (juce::Colour (0xff2d2c31));
            g.fillRoundedRectangle (box (cx - 9, top, 18, bot - top), 9.0f * s);
        };

        // ---- Carcasa de dos tonos: cubierta clara arriba, cuerpo más oscuro abajo, con la junta
        const auto all = getLocalBounds().toFloat();
        g.setColour (caseLow);
        g.fillRoundedRectangle (all, 14.0f * s);
        g.setColour (caseTop);
        g.fillRoundedRectangle (box (0, 0, designW, 228), 14.0f * s);
        g.fillRect (box (0, 200, designW, 27));
        g.setColour (juce::Colour (0xff9f9d98));
        g.fillRect (box (0, 226, designW, 2));
        g.setColour (juce::Colour (0xffe4e2de));
        g.fillRect (box (0, 228, designW, 1.5f));
        g.setColour (edge);
        g.drawRoundedRectangle (all.reduced (0.75f), 14.0f * s, 1.5f);

        // ---- A: fuente
        block (14, 14, 406, 208, u8 ("SOURCE \xc2\xb7 BRR SAMPLE"), btnA, "8 voices");
        dashed (20, 154, 394, 62, blockTop);
        text ("INTERPOLATION", 30, 172, 13, silk, 200);
        text (u8 ("USER RATE \xc2\xb7 kHz"), 262, 172, 13, silk, 150);

        // ---- Consola vista desde arriba
        g.setColour (caseTop);
        g.fillRoundedRectangle (box (430, 14, 740, 208), 10.0f * s);
        g.setColour (blockEdge);
        g.drawRoundedRectangle (box (430, 14, 740, 208), 10.0f * s, 1.0f);
        // Estrías a los lados y rejillas traseras
        for (auto rx : { 436.0f, 1046.0f })
        {
            g.setColour (juce::Colour (0xffb2b0ab));
            for (float yy = 48; yy < 162; yy += 7)
                g.fillRect (box (rx, yy, 118, 1.6f));
        }
        for (auto vx : { 442.0f, 1008.0f })
        {
            g.setColour (juce::Colour (0xffcfcdc8));
            g.fillRoundedRectangle (box (vx, 22, 150, 14), 3.0f * s);
            g.setColour (juce::Colour (0xff6f6d70));
            for (float xx = vx + 2; xx < vx + 148; xx += 10)
                g.fillRoundedRectangle (box (xx, 22, 5, 14), 2.5f * s);
        }
        // Alojamiento elevado, ranura y cartucho insertado (su etiqueta: la fuente elegida)
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd0cec9), 0.0f, 38.0f * sy, juce::Colour (0xffbebcb7), 0.0f, 166.0f * sy, false));
        g.fillRoundedRectangle (box (560, 38, 480, 128), 16.0f * s);
        g.setColour (juce::Colour (0xff9e9c97));
        g.drawRoundedRectangle (box (560, 38, 480, 128), 16.0f * s, 1.0f);
        g.setColour (juce::Colour (0xff2a292e));
        g.fillRoundedRectangle (box (602, 46, 396, 16), 5.0f * s);
        {
            const auto r = box (640, 24, 320, 130);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd6d4cf), 0.0f, r.getY(), juce::Colour (0xffb9b7b2), 0.0f, r.getBottom(), false));
            const auto shape = SnesLook::cartridge (r, 10.0f * s);
            g.fillPath (shape);
            g.setColour (juce::Colour (0xff7f7d79));
            g.strokePath (shape, juce::PathStrokeType (1.2f * s));
            const auto label = box (670, 40, 260, 83);
            g.setColour (juce::Colour (0xfff5f2ea));
            g.fillRoundedRectangle (label, 3.0f * s);
            const juce::Colour stripe[] = { btnA, btnB, btnY, btnX };
            for (int k = 0; k < 4; ++k)
            {
                g.setColour (stripe[k]);
                g.fillRect (box (670.0f + 65.0f * (float) k, 40, 65, 8));
            }
            text ("SOURCE", 800, 60, 12, silk2, 200, juce::Justification::centred);
            text (sourceName(), 800, 88, 28, juce::Colour (0xff2a2930), 250, juce::Justification::centred);
            text (u8 ("BRR \xc2\xb7 32 000 Hz \xc2\xb7 8 VOICES"), 800, 112, 12, silk2, 250, juce::Justification::centred);
        }
        // POWER (decoración: siempre encendida) con su piloto, y RESET = PANIC
        text ("POWER", 500, 48, 13, silk, 80, juce::Justification::centred);
        slot (500, 62, 134);
        {
            const auto cap = box (478, 64, 44, 28);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff77737f), 0.0f, cap.getY(), juce::Colour (0xff46434c), 0.0f, cap.getBottom(), false));
            g.fillRoundedRectangle (cap, 6.0f * s);
        }
        text ("ON", 530, 78, 12, silk2, 30);
        {
            const auto c = juce::Point<float> (472.0f * sx, 150.0f * sy);
            g.setColour (juce::Colour (0xffff3b2f)); // piloto de encendido: rojo (función encendida)
            g.fillEllipse (juce::Rectangle<float> (9.0f * s, 9.0f * s).withCentre (c));
        }
        text ("POWER", 484, 150, 12, silk2, 60);
        text ("RESET", 1100, 48, 13, silk, 80, juce::Justification::centred);
        slot (1100, 62, 134);
        text ("= PANIC", 1100, 148, 13, btnA, 90, juce::Justification::centred);
        // Frente: emblema propio, nombre en texto plano y EJECT
        g.setColour (housing);
        g.fillRoundedRectangle (box (436, 170, 728, 46), 6.0f * s);
        paintEmblem (g, { 466.0f * sx, 193.0f * sy });
        text ("SUPER FAMICOM", 496, 186, 20, juce::Colour (0xff3a3840), 280);
        text (u8 ("NINTENDO \xc2\xb7 SNES \xc2\xb7 1990"), 497, 205, 12, silk2, 280);
        dashed (778, 175, 384, 37, housing, false);
        text (u8 ("= SAMPLE\xe2\x80\xa6"), 880, 194, 13, silk, 120);
        text ("NOT ON THE ORIGINAL", 1154, 194, 12, addition, 200, juce::Justification::centredRight);

        // ---- X: salidas traseras
        block (1180, 14, 406, 208, u8 ("AUDIO OUT \xc2\xb7 REAR"), btnX);
        text ("OUTPUT = the cable you use", 1190, 158, 12, silk2, 230);
        // Clean Mix (no está en la consola): las sumas del S-DSP sin recorte
        dashed (1188, 176, 232, 40, blockTop);
        text ("CLEAN MIX", 1198, 196, 13, silk, 100);
        dashed (1428, 50, 150, 164, blockTop);
        text ("DAC", 1440, 74, 13, silk, 100);
        text ("FILTER", 1440, 174, 13, silk, 100);

        // ---- A: voz
        block (14, 232, 406, 224, "VOICE", btnA, {}, true);
        text ("VxVOL 0-127", 70, 384, 12, silk2, 100, juce::Justification::centred);
        text ("FLG 0-31", 182, 384, 12, silk2, 100, juce::Justification::centred);
        text ("NOISE (NON)", 28, 416, 13, silk, 120);
        dashed (246, 266, 166, 182, blockLow);
        text ("VELOCITY", 258, 292, 13, silk, 120);

        // ---- B: envolvente
        block (430, 232, 550, 224, u8 ("ENVELOPE \xc2\xb7 ADSR / GAIN"), btnB, u8 ("release \xe2\x88\x92" "8 per sample"), true);
        paintEnvelopeScreen (g, box (442, 378, 214, 68));
        g.setColour (juce::Colour (0xff5c5a60));
        text ("ADSR", 764, 270, 13, silk, 80, juce::Justification::centred);
        g.setColour (juce::Colour (0xff5c5a60));
        g.fillRect (box (674, 279, 182, 2));
        text ("GAIN", 924, 270, 13, silk, 80, juce::Justification::centred);
        g.setColour (juce::Colour (0xff5c5a60));
        g.fillRect (box (876, 279, 96, 2));
        static const char* ranges[] = { "0-15", "0-7", "0-7", "0-31", "0-31", "0-127" };
        static const float rangeX[] = { 692, 740, 788, 836, 898, 950 };
        for (int i = 0; i < 6; ++i)
            text (ranges[i], rangeX[i], 446, 11, silk2.withAlpha ((i < 4) == (shownMode == 0) ? 1.0f : 0.35f), 46, juce::Justification::centred);

        // ---- Y: placa del módulo de sonido
        block (990, 232, 596, 224, u8 ("ECHO \xc2\xb7 SOUND MODULE"), btnY, u8 ("8-tap FIR \xc2\xb7 16 ms per EDL step, max 240 ms"), true);
        g.setColour (pcb);
        g.fillRoundedRectangle (box (998, 264, 580, 184), 6.0f * s);
        g.setColour (pcbTrace);
        for (const auto& l : { juce::Line<float> (1062, 314, 1062, 330), juce::Line<float> (1184, 314, 1184, 324), juce::Line<float> (1190, 343, 1440, 343),
                               juce::Line<float> (1460, 343, 1560, 343) })
            g.drawLine (l.getStartX() * sx, l.getStartY() * sy, l.getEndX() * sx, l.getEndY() * sy, 2.0f * s);
        for (auto hp : { juce::Point<float> (1008, 274), juce::Point<float> (1568, 274), juce::Point<float> (1568, 438) })
        {
            g.setColour (juce::Colour (0xffc9c4a0));
            g.fillEllipse (juce::Rectangle<float> (8.0f * s, 8.0f * s).withCentre ({ hp.x * sx, hp.y * sy }));
            g.setColour (juce::Colour (0xff123a25));
            g.fillEllipse (juce::Rectangle<float> (3.6f * s, 3.6f * s).withCentre ({ hp.x * sx, hp.y * sy }));
        }
        const auto chipBox = [&] (float cx, float cy, float w, float h, const juce::String& l1, const juce::String& l2)
        {
            g.setColour (juce::Colour (0xffb8b8b0));
            const auto n = (int) (w / 9.0f);
            for (int k = 0; k < n; ++k)
            {
                const auto px = cx + 5.0f + (float) k * (w - 10.0f) / (float) juce::jmax (1, n - 1) - 1.5f;
                g.fillRect (box (px, cy - 4, 3, 4));
                g.fillRect (box (px, cy + h, 3, 4));
            }
            g.setColour (chip);
            g.fillRoundedRectangle (box (cx, cy, w, h), 2.0f * s);
            text (l1, cx + 0.5f * w, cy + 12, 13, juce::Colour (0xffe6e6e2), w, juce::Justification::centred);
            text (l2, cx + 0.5f * w, cy + 27, 11, juce::Colour (0xffa9a9a4), w, juce::Justification::centred);
        };
        chipBox (1016, 278, 96, 36, "SPC700", "CPU");
        chipBox (1128, 278, 116, 36, "S-DSP", "8 VOICES");
        chipBox (1260, 278, 176, 36, "64 KB AUDIO RAM", "BRR + ECHO");
        g.setColour (juce::Colour (0xffc8c8c2));
        g.fillRoundedRectangle (box (1466, 284, 44, 22), 11.0f * s);
        // Eco: 2 KB por paso de EDL = 512 muestras x 2 canales x 16 bit (Snes.h:112, :618)
        text ("ECHO BUFFER: 2 KB PER EDL STEP", 1260, 327, 12, pcbSilk, 300);
        text ("ECHO (EON)", 1012, 350, 13, pcbSilk, 120);
        text ("FIR", 1012, 400, 13, pcbSilk, 30);
        text ("FF 08 17 24 24 17 08 FF", 1014, 436, 12, screenText, 180, juce::Justification::centredLeft, true); // Snes.h:619
        g.setColour (pcbSilk.withAlpha (0.35f));
        for (float yy = 350; yy < 444; yy += 6)
            g.drawLine (1450.0f * sx, yy * sy, 1450.0f * sx, (yy + 3.0f) * sy, 1.0f);
        text ("DELAY", 1232, 436, 11, pcbSilk2, 80, juce::Justification::centred);
        text ("FEEDBACK", 1320, 436, 11, pcbSilk2, 80, juce::Justification::centred);
        text ("ECHO VOL", 1404, 436, 11, pcbSilk2, 80, juce::Justification::centred);
        text ("MAIN VOL", 1512, 436, 11, pcbSilk2, 80, juce::Justification::centred);
        // Skin claro (Modern): la carcasa gris clara (#d9d7d2) casi se confunde con el crema del fondo (#e4ddcf); un velo negro
        // del 7 % la baja a #cac8c3 (y el resto del dibujo en proporción). Las perillas y mandos (hijos) no cambian
        if (Skin::lightSkin())
        {
            g.setColour (juce::Colours::black.withAlpha (0.07f));
            g.fillRoundedRectangle (getLocalBounds().toFloat(), 14.0f * s);
        }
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
        for (auto* b : { &resetButton, &ejectButton, &macrosButton })
            b->s = s;
        resetButton.setBounds (scaled (1078, 64, 44, 28));
        ejectButton.setBounds (scaled (786, 180, 84, 27));
        macrosButton.setBounds (scaled (258, 336, 146, 28));
    }

private:
    struct Place { float x, y, w, h; };

    // Posición con sx / sy; tamaño con s, centrado en el rectángulo de diseño (los mandos no se deforman)
    juce::Rectangle<int> scaled (float x, float y, float w, float h) const
    {
        const auto c = juce::Point<float> ((x + 0.5f * w) * sx, (y + 0.5f * h) * sy);
        return juce::Rectangle<float> (w * s, h * s).withCentre (c).toNearestInt();
    }

    float raw (const char* id) const { return koni.apvts.getRawParameterValue (id)->load(); }

    juce::String sourceName() const
    {
        static const char* names[] = { "SQUARE", "SAW", "SINE", "STRINGS", "CHOIR", "BASS", "USER" };
        return names[juce::jlimit (0, 6, shownSource)];
    }

    // Cartucho de la fila SOURCE: el elegido, más alto y con el filete rojo; su onda en la etiqueta y el nombre debajo
    void drawCartridge (juce::Graphics& g, juce::Rectangle<float> b, int i, bool sel) const
    {
        static const char* names[] = { "SQUARE", "SAW", "SINE", "STRINGS", "CHOIR", "BASS", "USER" };
        auto nameArea = b.removeFromBottom (22.0f * s);
        auto r = b.withTrimmedTop (sel ? 0.0f : 6.0f * s).withHeight (66.0f * s);
        const auto shape = SnesLook::cartridge (r, 6.0f * s);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd6d4cf), 0.0f, r.getY(), juce::Colour (0xffb9b7b2), 0.0f, r.getBottom(), false));
        g.fillPath (shape);
        g.setColour (sel ? SnesLook::btnA : juce::Colour (0xff7f7d79));
        g.strokePath (shape, juce::PathStrokeType ((sel ? 3.0f : 1.2f) * s));
        const auto label = juce::Rectangle<float> (r.getX() + 6.0f * s, r.getY() + 9.0f * s, r.getWidth() - 12.0f * s, r.getHeight() * 0.46f);
        g.setColour (juce::Colour (0xfff5f2ea));
        g.fillRoundedRectangle (label, 3.0f * s);
        g.setColour (sel ? SnesLook::btnA : juce::Colour (0xff9b9994));
        g.fillRoundedRectangle (label.withHeight (6.0f * s), 2.0f * s);
        g.setColour (sel ? SnesLook::btnA : juce::Colour (0xff4a484e));
        g.strokePath (SnesLook::waveIcon (i, label.withTrimmedTop (10.0f * s).reduced (4.0f * s, 3.0f * s)),
                      juce::PathStrokeType (1.8f * s, juce::PathStrokeType::curved));
        g.setColour (juce::Colour (0xff8c8a86));
        for (int k = 0; k < 4; ++k)
            for (auto gx : { r.getX() + 4.0f * s, r.getRight() - 10.0f * s })
                g.fillRoundedRectangle (gx, r.getY() + r.getHeight() * 0.62f + 5.0f * s * (float) k, 6.0f * s, 2.0f * s, 1.0f);
        g.setColour (sel ? SnesLook::btnA : SnesLook::silk);
        g.setFont (ChipLook::font (10.5f * s));
        g.drawFittedText (names[juce::jlimit (0, 6, i)], nameArea.toNearestInt(), juce::Justification::centred, 1, 0.6f);
    }

    // Conector trasero: MULTI OUT (estéreo) o RF OUT (mono); el elegido, con el borde azul
    void drawJack (juce::Graphics& g, juce::Rectangle<float> b, int i, bool sel) const
    {
        g.setColour (juce::Colour (0xfff1f0ed));
        g.fillRoundedRectangle (b, 8.0f * s);
        g.setColour (sel ? SnesLook::btnX : juce::Colour (0xff9b9994));
        g.drawRoundedRectangle (b.reduced (sel ? 1.5f * s : 0.5f), 8.0f * s, sel ? 3.0f * s : 1.0f);
        const auto c = juce::Point<float> (b.getCentreX(), b.getY() + 28.0f * s);
        if (i == 0)
        {
            juce::Path p;
            const auto w = 70.0f * s, h = 26.0f * s;
            p.startNewSubPath (c.x - 0.5f * w, c.y - 0.5f * h);
            p.lineTo (c.x + 0.5f * w - 7.0f * s, c.y - 0.5f * h);
            p.lineTo (c.x + 0.5f * w, c.y - 0.5f * h + 10.0f * s);
            p.lineTo (c.x + 0.5f * w, c.y + 0.5f * h);
            p.lineTo (c.x - 0.5f * w, c.y + 0.5f * h);
            p.closeSubPath();
            g.setColour (juce::Colour (0xff2a292e));
            g.fillPath (p);
            g.setColour (juce::Colour (0xffc9c7c2));
            for (int k = 0; k < 6; ++k)
                g.fillEllipse (juce::Rectangle<float> (4.4f * s, 4.4f * s).withCentre ({ c.x - 25.0f * s + 10.0f * s * (float) k, c.y }));
        }
        else
        {
            g.setColour (juce::Colour (0xff8d8b87));
            g.fillEllipse (juce::Rectangle<float> (30.0f * s, 30.0f * s).withCentre (c));
            g.setColour (juce::Colour (0xffbdbbb6));
            g.fillEllipse (juce::Rectangle<float> (18.0f * s, 18.0f * s).withCentre (c));
            g.setColour (juce::Colour (0xff2a292e));
            g.fillEllipse (juce::Rectangle<float> (6.0f * s, 6.0f * s).withCentre (c));
        }
        g.setColour (SnesLook::silk);
        g.setFont (ChipLook::font (12.0f * s));
        g.drawFittedText (i == 0 ? "MULTI OUT" : "RF OUT", juce::Rectangle<float> (b.getX(), b.getY() + 56.0f * s, b.getWidth(), 16.0f * s).toNearestInt(),
                          juce::Justification::centred, 1, 0.7f);
        g.setColour (i == 0 && sel ? SnesLook::btnX : SnesLook::silk2);
        g.setFont (ChipLook::font (11.0f * s));
        g.drawFittedText (i == 0 ? "STEREO AV" : "MONO (L+R)", juce::Rectangle<float> (b.getX(), b.getY() + 72.0f * s, b.getWidth(), 16.0f * s).toNearestInt(),
                          juce::Justification::centred, 1, 0.7f);
    }

    // Emblema propio: rombo de cuatro círculos con los colores del mando (X arriba, A derecha, B abajo, Y izquierda)
    void paintEmblem (juce::Graphics& g, juce::Point<float> c) const
    {
        g.setColour (SnesLook::dark2);
        g.fillEllipse (juce::Rectangle<float> (40.0f * s, 40.0f * s).withCentre (c));
        const std::pair<juce::Point<float>, juce::Colour> dots[] = { { { 0, -10 }, SnesLook::btnX }, { { 10, 0 }, SnesLook::btnA },
                                                                      { { 0, 10 }, SnesLook::btnB }, { { -10, 0 }, SnesLook::btnY } };
        for (const auto& [d, col] : dots)
        {
            const auto p = c + d * s;
            g.setColour (col);
            g.fillEllipse (juce::Rectangle<float> (14.0f * s, 14.0f * s).withCentre (p));
            g.setColour (juce::Colours::white.withAlpha (0.45f));
            g.fillEllipse (juce::Rectangle<float> (4.6f * s, 4.6f * s).withCentre (p - juce::Point<float> (2.0f, 2.5f) * s));
        }
    }

    // Pantalla de la envolvente (indicación): ADSR con sus valores, o el modo GAIN elegido, en ámbar
    void paintEnvelopeScreen (juce::Graphics& g, juce::Rectangle<float> r) const
    {
        g.setColour (SnesLook::screen);
        g.fillRoundedRectangle (r, 5.0f * s);
        const auto ink = SnesLook::screenText;
        g.setColour (ink);
        g.setFont (ChipLook::mono (11.5f * s));
        const auto a = (int) raw ("snesAttack"), d = (int) raw ("snesDecay"), sl = (int) raw ("snesSustainLevel"), sr = (int) raw ("snesSustainRate");
        static const char* modes[] = { "ADSR", "DIRECT GAIN", "LINEAR DOWN", "EXP DOWN", "LINEAR UP", "BENT UP" };
        const auto label = shownMode == 0 ? "A" + juce::String (a) + " D" + juce::String (d) + " SL" + juce::String (sl) + " SR" + juce::String (sr)
                                          : juce::String (modes[juce::jlimit (0, 5, shownMode)]) + " " + juce::String ((int) raw (shownMode == 1 ? "snesDirectGain" : "snesGainRate"));
        g.drawText (label, r.reduced (10.0f * s, 4.0f * s).withHeight (16.0f * s), juce::Justification::centredLeft, false);
        // Forma aproximada (dibujo, no medida): ataque más corto con A alto; caída hasta SL ((SL + 1) / 8); SR inclina la meseta
        const auto plot = r.reduced (10.0f * s, 6.0f * s).withTrimmedTop (16.0f * s);
        juce::Path p;
        const auto y0 = plot.getBottom(), top = plot.getY();
        const auto level = [&] (float f) { return y0 - (y0 - top) * f; };
        const auto x = [&] (float f) { return plot.getX() + plot.getWidth() * f; };
        p.startNewSubPath (x (0.0f), y0);
        if (shownMode == 0)
        {
            const auto atk = 0.02f + 0.18f * (1.0f - (float) a / 15.0f), dec = 0.04f + 0.03f * (float) (7 - d);
            const auto sus = (float) (sl + 1) / 8.0f;
            p.lineTo (x (atk), level (1.0f));
            p.lineTo (x (atk + dec), level (sus));
            p.lineTo (x (0.72f), level (sus * (1.0f - 0.025f * (float) sr)));
            p.lineTo (x (0.78f), level (0.0f));
            p.lineTo (x (1.0f), level (0.0f));
        }
        else
        {
            const auto rising = shownMode == 4 || shownMode == 5;
            const auto start = shownMode == 1 ? raw ("snesDirectGain") / 127.0f : rising ? 0.0f : 1.0f;
            const auto end = shownMode == 1 ? start : rising ? 1.0f : 0.0f;
            p.startNewSubPath (x (0.0f), level (start));
            if (shownMode == 3) p.quadraticTo (x (0.1f), level (0.1f), x (0.7f), level (end));
            else if (shownMode == 5) { p.lineTo (x (0.4f), level (0.75f)); p.lineTo (x (0.7f), level (end)); }
            else p.lineTo (x (0.7f), level (end));
            p.lineTo (x (0.78f), level (0.0f));
            p.lineTo (x (1.0f), level (0.0f));
        }
        g.strokePath (p, juce::PathStrokeType (2.0f * s));
        g.setColour (ink.withAlpha (0.6f));
        g.setFont (ChipLook::mono (10.5f * s));
        g.drawText ("KEY UP", juce::Rectangle<float> (x (0.74f), plot.getY(), plot.getWidth() * 0.26f, 14.0f * s), juce::Justification::centredLeft, false);
    }

    // Lo que depende del estado: fuente (cartucho insertado), modo de envolvente (atenuación de ADSR / GAIN)
    void applyState()
    {
        shownSource = (int) raw ("snesSource");
        shownMode = (int) raw ("snesEnvMode");
        // Mandos sin efecto con el modo actual al 35 % (como updateInert): ADSR solo en modo ADSR; GAIN en los demás, y de los
        // dos, LEVEL solo con Direct Gain y RATE con los modos que cambian el nivel
        for (auto* c : adsrControls)
            c->setAlpha (shownMode == 0 ? 1.0f : 0.35f);
        gainControls[0]->setAlpha (shownMode >= 2 ? 1.0f : 0.35f);
        gainControls[1]->setAlpha (shownMode == 1 ? 1.0f : 0.35f);
        repaint();
    }

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        for (auto& c : controls)
            c->refresh();
        const auto state = (int) raw ("snesSource") | ((int) raw ("snesEnvMode") << 3) | ((int) raw ("snesAttack") << 6)
                         | ((int) raw ("snesDecay") << 10) | ((int) raw ("snesSustainLevel") << 13) | ((int) raw ("snesSustainRate") << 16)
                         | ((int) raw ("snesGainRate") << 21) | ((int) raw ("snesDirectGain") << 26);
        if (state != shownState)
        {
            shownState = state;
            applyState();
        }
    }

    KoniSynthProcessor& koni;
    std::vector<std::unique_ptr<ChipControl>> controls;
    std::vector<Place> places;
    std::vector<ChipControl*> adsrControls;
    std::array<ChipControl*, 2> gainControls {};
    ChipButton resetButton, ejectButton, macrosButton;
    float sx = 1.0f, sy = 1.0f, s = 1.0f;
    int shownSource = 0, shownMode = 0, shownState = -1;
};
