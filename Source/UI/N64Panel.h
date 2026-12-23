// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, tras UI/SnesPanel.h y antes de UI/Editor.h, dentro de la misma unidad de compilación;
// usa las declaraciones previas (JUCE, Params, ModViews: StageEnvView, ChipPanel: ChipControl, ChipButton, ChipTheme,
// ChipLook, RackSurface). No es una cabecera independiente.
#pragma once

//==============================================================================
// Panel del motor N64 con el aspecto de la consola (maqueta aprobada: User/N64/Panel/mockup-rack.html). Diseño de
// 1600 x 470 px, escalado al módulo como el del 8-Bit. La consola no tiene chip de sonido ni panel: el RSP mezcla por
// microcódigo y la interfaz de audio (AI) saca PCM estéreo de 16 bits. El panel toma su aspecto (carcasa gris carbón, ranura
// del cartucho, tapa de la bahía de expansión, interruptores deslizantes y LED, los cuatro puertos de mando al frente) y pone
// los mandos en el orden de la señal: cartucho (fuente) -> envolvente -> efecto -> salida, cada etapa con su color.
// Recuadros discontinuos: lo que no está en el aparato. Emblema propio (cubo isométrico), no el logotipo; "NINTENDO 64" en
// texto plano. LED: POWER rojo (función encendida, fijo); ACTIVITY verde (monitor: el motor suena). Colores fijos.

namespace N64Look
{
    using C = juce::Colour;
    inline const C caseTop { 0xff3c3d42 }, caseLow { 0xff2c2d31 }, caseEdge { 0xff55565c }, plateTop { 0xff35363b }, plateLow { 0xff2e2f33 },
                   plateEdge { 0xff4a4b50 }, silk { 0xffc9c9ce }, silk2 { 0xff9d9ea5 }, head { 0xffe4e4e8 }, addition { 0xffc8913a },
                   additionText { 0xffd9a24a }, red { 0xffd8262e }, yellow { 0xfff2b705 }, green { 0xff1a9b49 }, blue { 0xff2a6fd6 };

    // Tema de los mandos de una etapa: el acento es su color (arcos, capuchón elegido); los LED de función, rojos
    inline ChipTheme make (C accent)
    {
        // body, body2, edge, block, blockEdge, trim, accent, silk, silk2, cap1, cap2, btn, btnSel, btnText, screen,
        // screenText, led, vent, ventDark, lcd, lcdInk, addition
        return { caseLow, caseTop, caseEdge, plateTop, C (0xff4b4c51), C (0xff111113), accent, silk, silk2, C (0xff5e5f65), C (0xff2a2b2f),
                 C (0xff4a4b51), accent, C (0xffe2e2e6), C (0xff141416), C (0xfff2c94c), C (0xffff3b2f), C (0xff3a3b40), C (0xff18181b),
                 C (0xff141416), C (0xfff2c94c), addition };
    }
    inline const ChipTheme& source()   { static const auto t = make (red); return t; }
    inline const ChipTheme& envelope() { static const auto t = make (yellow); return t; }
    inline const ChipTheme& effect()   { static const auto t = make (green); return t; }
    inline const ChipTheme& output()   { static const auto t = make (blue); return t; }
}

class N64Panel : public juce::Component, public RackSurface, private juce::Timer
{
public:
    static constexpr float designW = 1600.0f, designH = 470.0f;

    std::function<void()> onSample; // lo pone el editor: Sample... (bahía de expansión)

    explicit N64Panel (KoniSynthProcessor& p) : koni (p), cartLabel (p)
    {
        using K = ChipControl::Kind;
        const auto add = [this] (const juce::String& id, K k, const ChipTheme& th, float x, float y, float w, float h,
                                 const juce::String& tip = {}) -> ChipControl&
        {
            auto& c = *controls.emplace_back (std::make_unique<ChipControl> (koni, id, k, tip.isNotEmpty() ? tip : paramTooltip (koni.apvts, id)));
            c.theme = &th;
            c.pointer = juce::Colour (0xffececec);
            addAndMakeVisible (c);
            places.push_back ({ x, y, w, h });
            return c;
        };
        const auto addition = [this] (const juce::String& id) { return paramTooltip (koni.apvts, id) + " Not on the original."; };
        const auto knob = [&] (const char* id, const ChipTheme& th, float cx, float cy, const char* title, const juce::String& tip = {}) -> ChipControl&
        {
            auto& c = add (id, K::knob, th, cx - 44.0f, cy - 44.0f, 88.0f, 102.0f, tip);
            c.title = title;
            c.valueArc = true;
            return c;
        };
        const auto& S = N64Look::source();
        const auto& E = N64Look::envelope();
        const auto& F = N64Look::effect();
        const auto& O = N64Look::output();

        // ---- 1 Cartucho: la etiqueta es el selector de la fuente; tasa del sample; VADPCM
        cartLabel.setTooltip (paramTooltip (koni.apvts, "n64Source") + " Click the cartridge label to choose.");
        addAndMakeVisible (cartLabel);
        add ("n64SourceRate", K::hslide, S, 310, 73, 238, 48).labels = { "8", "11", "16", "22", "32" };
        // n64Adpcm: el índice 0 es Off (16 bits sin comprimir), así que RAW 16 va a la izquierda
        add ("n64Adpcm", K::hslide, S, 318, 197, 112, 48, addition ("n64Adpcm")).labels = { "RAW 16", "VADPCM" };
        // Bahía de expansión: la muestra del usuario (Sample...) y sus mandos
        auto& root = knob ("n64SampleRoot", S, 262, 326, "ROOT", addition ("n64SampleRoot"));
        auto& start = knob ("n64SampleStart", S, 344, 326, "START", addition ("n64SampleStart"));
        auto& length = knob ("n64SampleLength", S, 426, 326, "LENGTH", addition ("n64SampleLength"));
        auto& loop = add ("n64SampleLoop", K::segH, S, 466, 318, 70, 32, addition ("n64SampleLoop"));
        loop.ledButtons = true;
        loop.labels = { "LOOP" };
        bayControls = { &root, &start, &length, &loop };

        // ---- 2 Envolvente (libultra): pantalla con los puntos arrastrables, perillas y VELOCITY
        addAndMakeVisible (envView);
        knob ("n64Attack", E, 632, 278, "ATTACK");
        knob ("n64Decay", E, 720, 278, "DECAY");
        knob ("n64Release", E, 808, 278, "RELEASE");
        knob ("n64AttackVolume", E, 896, 278, "ATTACK VOL");
        knob ("n64DecayVolume", E, 986, 278, "DECAY VOL");
        auto& velocity = add ("n64Velocity", K::segH, E, 600, 347, 130, 32, addition ("n64Velocity"));
        velocity.ledButtons = true;
        velocity.labels = { "VELOCITY" };

        // ---- 3 Efecto de libultra: seis botones con LED (elige uno) y la mezcla. Echo: 179 ms (N64.h:606, drvrnew.c)
        auto& fx = add ("n64Fx", K::segV, F, 1068, 52, 190, 198);
        fx.ledButtons = true;
        fx.labels = { "NONE", "SMALL ROOM", "BIG ROOM", "ECHO 179 ms", "CHORUS", "FLANGE" };
        knob ("n64FxMix", F, 1163, 314, "MIX");

        // ---- 4 Salida (interfaz de audio)
        knob ("n64Volume", O, 1330, 108, "VOLUME");
        auto& pan = knob ("n64Pan", O, 1412, 108, "PAN");
        // Pan de libultra 0-127, 64 al centro (eqpower)
        pan.format = [this]
        {
            const auto v = juce::roundToInt (raw ("n64Pan"));
            return v == 64 ? juce::String ("C 64") : (v < 64 ? "L " : "R ") + juce::String (v);
        };
        knob ("n64Spread", O, 1513, 130, "SPREAD", addition ("n64Spread"));
        add ("n64OutputRate", K::hslide, O, 1300, 189, 270, 48).labels = { "22.05", "32", "44.1" };
        add ("n64Dac", K::hslide, O, 1338, 283, 114, 48, addition ("n64Dac")).labels = { "HOLD", "SMOOTH" };

        sampleButton.text = juce::String::fromUTF8 ("SAMPLE\xe2\x80\xa6");
        sampleButton.theme = &S;
        sampleButton.setTooltip ("Sample...: this engine's own user sample for SOURCE = User Sample: load a sound (WAV, AIFF, FLAC, OGG, .sf2) "
                                 "to encode to VADPCM. Not on the original.");
        sampleButton.onClick = [this] { if (onSample) onSample(); };
        addAndMakeVisible (sampleButton);

        applyState();
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        using namespace N64Look;
        const auto box = [this] (float x, float y, float w, float h) { return juce::Rectangle<float> (x * sx, y * sy, w * sx, h * sy); };
        // Texto con la línea base en y (como en la maqueta SVG); x según j: borde izquierdo, centro o borde derecho
        const auto text = [&] (const juce::String& str, float x, float baseline, float px, juce::Colour c, float width,
                               juce::Justification j = juce::Justification::centredLeft, bool mono = false)
        {
            g.setColour (c);
            g.setFont (mono ? ChipLook::mono (px * s) : ChipLook::font (px * s));
            const auto w = width * sx, h = px * s * 1.5f, y = (baseline - 0.36f * px) * sy;
            const auto left = j == juce::Justification::centred ? x * sx - 0.5f * w : j == juce::Justification::centredRight ? x * sx - w : x * sx;
            g.drawFittedText (str, juce::Rectangle<float> (left, y - 0.5f * h, w, h).toNearestInt(), j, 1, 0.7f);
        };
        const auto u8 = [] (const char* str) { return juce::String::fromUTF8 (str); };
        const auto plate = [&] (float x, float y, float w, float h)
        {
            const auto r = box (x, y, w, h);
            g.setGradientFill (juce::ColourGradient (plateTop, 0.0f, r.getY(), plateLow, 0.0f, r.getBottom(), false));
            g.fillRoundedRectangle (r, 12.0f * s);
            g.setColour (plateEdge);
            g.drawRoundedRectangle (r, 12.0f * s, 1.0f);
        };
        const auto header = [&] (float x, float y, juce::Colour c, const juce::String& title)
        {
            g.setColour (c);
            g.fillRoundedRectangle (box (x, y - 13, 8, 16), 2.0f * s);
            text (title, x + 16, y, 14, head, 420);
        };
        // Recuadro discontinuo de lo añadido, con su rótulo dentro (una o dos líneas)
        const auto dashed = [&] (float x, float y, float w, float h, const juce::StringArray& lines = {}, float tx = -1, float ty = -1)
        {
            juce::Path p;
            p.addRoundedRectangle (box (x, y, w, h), 5.0f * s);
            juce::Path d;
            const float dash[] = { 6.0f * s, 4.0f * s };
            juce::PathStrokeType (1.3f * s).createDashedStroke (d, p, dash, 2);
            g.setColour (addition);
            g.fillPath (d);
            for (int i = 0; i < lines.size(); ++i)
                text (lines[i], tx < 0 ? x + 10 : tx, (ty < 0 ? y + 16 : ty) + 14.0f * (float) i, 12, additionText, w - 14);
        };
        const auto led = [&] (float cx, float cy, bool on, juce::Colour c, juce::Colour offColour)
        {
            const auto centre = juce::Point<float> (cx * sx, cy * sy);
            if (on)
            {
                g.setColour (c.withAlpha (0.3f));
                g.fillEllipse (juce::Rectangle<float> (22.0f * s, 22.0f * s).withCentre (centre));
            }
            g.setColour (on ? c : offColour);
            g.fillEllipse (juce::Rectangle<float> (14.0f * s, 14.0f * s).withCentre (centre));
            g.setColour (juce::Colours::black);
            g.drawEllipse (juce::Rectangle<float> (14.0f * s, 14.0f * s).withCentre (centre), 1.0f);
        };

        // ---- Carcasa
        const auto all = getLocalBounds().toFloat();
        g.setGradientFill (juce::ColourGradient (caseTop, 0.0f, 0.0f, caseLow, 0.0f, all.getBottom(), false));
        g.fillRoundedRectangle (all, 14.0f * s);
        g.setColour (caseEdge);
        g.drawRoundedRectangle (all.reduced (0.5f), 14.0f * s, 1.0f);

        // ---- 1 Cartucho
        plate (14, 14, 550, 382);
        header (28, 38, red, u8 ("1 \xc2\xb7 CARTRIDGE \xc2\xb7 SAMPLE SOURCE"));
        g.setColour (juce::Colour (0xff0f0f11));
        g.fillRoundedRectangle (box (34, 182, 252, 24), 6.0f * s);
        g.setColour (juce::Colour (0xff4b4c51));
        g.drawRoundedRectangle (box (34, 182, 252, 24), 6.0f * s, 1.0f);
        {
            juce::Path cart;
            cart.startNewSubPath (60.0f * sx, 56.0f * sy);
            cart.lineTo (250.0f * sx, 56.0f * sy);
            cart.lineTo (254.0f * sx, 62.0f * sy);
            cart.lineTo (254.0f * sx, 192.0f * sy);
            cart.lineTo (56.0f * sx, 192.0f * sy);
            cart.lineTo (56.0f * sx, 62.0f * sy);
            cart.closeSubPath();
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff7d7e83), 56.0f * sx, 0.0f, juce::Colour (0xff7a7b80), 254.0f * sx, 0.0f, false));
            g.fillPath (cart);
            g.setColour (juce::Colour (0xff55565b));
            g.strokePath (cart, juce::PathStrokeType (1.0f));
            g.setColour (juce::Colour (0xff6c6d72));
            for (int k = 0; k < 5; ++k)
                g.fillRect (box (66, 61.0f + 4.0f * (float) k, 178, 1.5f));
        }
        text (u8 ("SQUARE \xc2\xb7 SAW \xc2\xb7 SINE \xc2\xb7 STRINGS"), 160, 228, 12, silk2, 260, juce::Justification::centred);
        text (u8 ("CHOIR \xc2\xb7 BASS \xc2\xb7 USER SAMPLE"), 160, 244, 12, silk2, 260, juce::Justification::centred);
        text ("SAMPLE RATE  kHz", 310, 66, 13, silk, 238);
        text ("games stored low rates to save", 310, 146, 12, silk2, 238);
        text ("cartridge space", 310, 161, 12, silk2, 238);
        dashed (302, 170, 254, 82, { "NOT ON THE ORIGINAL" });
        text ("4 bit / sample", 438, 206, 12, silk2, 116);
        text ("16-sample frames", 438, 221, 12, silk2, 116);
        text ("order-2 predictor", 438, 236, 12, silk2, 116);
        // Bahía de expansión (tapa) con la muestra del usuario
        g.setColour (juce::Colour (0xff27282c));
        g.fillRoundedRectangle (box (26, 262, 526, 124), 10.0f * s);
        g.setColour (juce::Colour (0xff3a3b40));
        for (int k = 0; k < 4; ++k)
            g.drawLine ((36.0f + 6.0f * (float) k) * sx, 300.0f * sy, (36.0f + 6.0f * (float) k) * sx, 350.0f * sy, 2.5f * s);
        dashed (26, 262, 526, 124, { u8 ("EXPANSION BAY \xc2\xb7 USER SAMPLE \xc2\xb7 NOT ON THE ORIGINAL") }, 70, 280);
        text ("WAV AIFF FLAC OGG", 70, 352, 12, silk2, 140);
        text (".sf2 (instrument)", 70, 368, 12, silk2, 140);

        // ---- 2 Envolvente
        plate (576, 14, 466, 382);
        header (590, 38, yellow, u8 ("2 \xc2\xb7 ENVELOPE \xc2\xb7 LIBULTRA"));
        dashed (590, 340, 438, 46, { "NOT ON THE ORIGINAL" }, 744, 368);
        text ("KoniSynth driver", 900, 368, 12, silk2, 120);

        // ---- 3 Efecto
        plate (1054, 14, 218, 382);
        header (1068, 38, green, u8 ("3 \xc2\xb7 EFFECT"));
        text ("effect return: mono", 1163, 384, 12, silk2, 190, juce::Justification::centred);

        // ---- 4 Salida
        plate (1284, 14, 302, 382);
        header (1298, 38, blue, u8 ("4 \xc2\xb7 OUTPUT \xc2\xb7 AUDIO INTERFACE"));
        dashed (1450, 48, 126, 142, { "NOT ON THE", "ORIGINAL" });
        text ("OUTPUT RATE  kHz", 1300, 186, 13, silk, 270);
        dashed (1294, 252, 282, 84, { "NOT ON THE ORIGINAL" });
        text ("DAC", 1306, 304, 13, silk, 40);
        text ("Hold = console", 1462, 296, 12, silk2, 110);
        text ("non-oversampling", 1462, 311, 12, silk2, 110);
        // POWER: piloto rojo fijo (función encendida); ACTIVITY: monitor verde, encendido mientras el motor suena
        led (1308, 352, true, juce::Colour (0xffff3b2f), juce::Colour (0xff3a0d0a));
        text ("POWER", 1322, 357, 13, silk, 70);
        led (1308, 378, activity, MonitorLed::on, MonitorLed::off);
        text ("ACTIVITY", 1322, 383, 13, silk, 76);
        text (u8 ("16 voices \xc2\xb7 RSP mix"), 1400, 360, 12, silk2, 180);
        text ("AI: 16-bit stereo PCM", 1400, 376, 12, silk2, 180);

        // ---- Frente: emblema propio, nombre y los cuatro puertos de mando (marcas de las etapas)
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff26272a), 0.0f, 404.0f * sy, juce::Colour (0xff1d1e21), 0.0f, 460.0f * sy, false));
        g.fillRoundedRectangle (box (14, 404, 1572, 56), 10.0f * s);
        paintEmblem (g);
        g.setColour (head);
        g.setFont (ChipLook::font (17.0f * s).italicised());
        g.drawText ("NINTENDO 64", juce::Rectangle<float> (86.0f * sx, (432.0f - 18.0f) * sy, 200.0f * sx, 22.0f * s), juce::Justification::centredLeft, false);
        text ("AUDIO", 86, 449, 12, silk2, 80);
        const std::tuple<float, juce::Colour, const char*> ports[] = { { 260.0f, red, "1 SOURCE" }, { 740.0f, yellow, "2 ENVELOPE" },
                                                                       { 1100.0f, green, "3 EFFECT" }, { 1360.0f, blue, "4 OUTPUT" } };
        for (const auto& [x, c, label] : ports)
        {
            g.setColour (juce::Colour (0xff0c0c0e));
            g.fillRoundedRectangle (box (x - 2, 418, 64, 28), 7.0f * s);
            g.setColour (juce::Colour (0xff4a4b50));
            g.drawRoundedRectangle (box (x - 2, 418, 64, 28), 7.0f * s, 1.0f);
            g.setColour (juce::Colour (0xff5e5f64));
            for (int k = 0; k < 3; ++k)
                g.fillEllipse (juce::Rectangle<float> (4.4f * s, 4.4f * s).withCentre ({ (x + 14.0f + 12.0f * (float) k) * sx, 434.0f * sy }));
            g.setColour (c);
            g.fillRoundedRectangle (box (x - 4, 450, 60, 3), 1.5f * s);
            text (label, x + 72, 438, 13, silk, 160);
        }
        for (auto x : { 600.0f, 1048.0f, 1278.0f })
            text (u8 ("\xe2\x86\x92"), x, 438, 13, silk, 30, juce::Justification::centred);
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
        sampleButton.s = s;
        sampleButton.setBounds (scaled (70, 292, 124, 36));
        cartLabel.s = s;
        cartLabel.setBounds (juce::Rectangle<float> (70.0f * sx, 84.0f * sy, 170.0f * sx, 98.0f * sy).toNearestInt());
        envView.setBounds (juce::Rectangle<float> (590.0f * sx, 50.0f * sy, 438.0f * sx, 164.0f * sy).toNearestInt());
    }

    // Fondo sin función (arrastrar desplaza el rack): todo lo que no es un mando
    bool inertAt (juce::Point<int>) const override { return true; }

private:
    struct Place { float x, y, w, h; };

    // Etiqueta del cartucho: muestra la fuente; un clic abre la lista (n64Source); clic derecho, el menú del parámetro
    struct CartLabel : juce::Component, juce::SettableTooltipClient
    {
        explicit CartLabel (KoniSynthProcessor& p) : param (p.apvts.getParameter ("n64Source"))
        {
            menu = std::make_unique<ParamMenu> (p.apvts, "n64Source", *this);
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
        }

        void paint (juce::Graphics& g) override
        {
            const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
            const auto r = getLocalBounds().toFloat();
            g.setColour (juce::Colour (0xff17181c));
            g.fillRoundedRectangle (r, 4.0f * s);
            g.setColour (juce::Colour (0xff0b0b0d));
            g.drawRoundedRectangle (r, 4.0f * s, 1.0f);
            const auto row = [&] (float y, float h) { return juce::Rectangle<float> (r.getX() + 12.0f * s, r.getY() + y * s, r.getWidth() - 24.0f * s, h * s); };
            g.setColour (N64Look::silk2);
            g.setFont (ChipLook::font (12.0f * s));
            g.drawText ("SOURCE", row (8, 16), juce::Justification::centredLeft, false);
            g.setColour (juce::Colour (0xfff2c94c));
            g.drawText (juce::String::fromUTF8 ("\xe2\x96\xbe"), row (8, 16), juce::Justification::centredRight, false);
            g.setColour (juce::Colour (0xfff0f0f2));
            g.setFont (ChipLook::font (24.0f * s));
            g.drawFittedText (param->getCurrentValueAsText().toUpperCase(), row (32, 34).toNearestInt(), juce::Justification::centred, 1, 0.6f);
            g.setColour (N64Look::silk2);
            g.setFont (ChipLook::font (12.0f * s));
            g.drawText ("click the label", row (72, 16), juce::Justification::centred, false);
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu())
                return; // ParamMenu
            auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param);
            if (choice == nullptr)
                return;
            juce::PopupMenu m;
            for (int i = 0; i < choice->choices.size(); ++i)
                m.addItem (i + 1, choice->choices[i], true, i == choice->getIndex());
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe = SafePointer<CartLabel> (this)] (int id)
            {
                if (safe != nullptr && id > 0)
                    VlLook::setGesture (*safe->param, (float) (id - 1) / (float) juce::jmax (1, safe->param->getNumSteps() - 1));
            });
        }

        juce::RangedAudioParameter* param;
        std::unique_ptr<ParamMenu> menu;
        float s = 1.0f;
    };

    // Posición con sx / sy; tamaño con s, centrado en el rectángulo de diseño (los mandos no se deforman)
    juce::Rectangle<int> scaled (float x, float y, float w, float h) const
    {
        const auto c = juce::Point<float> ((x + 0.5f * w) * sx, (y + 0.5f * h) * sy);
        return juce::Rectangle<float> (w * s, h * s).withCentre (c).toNearestInt();
    }

    float raw (const char* id) const { return koni.apvts.getRawParameterValue (id)->load(); }

    // Emblema propio: cubo isométrico con la cara de arriba en cuatro rombos de los colores de las etapas
    void paintEmblem (juce::Graphics& g) const
    {
        const auto cx = 54.0f, cy = 411.0f, e = 14.0f;
        const auto iso = [&] (float u, float v, float w)
        {
            return juce::Point<float> ((cx + (u - v) * e * 0.87f) * sx, (cy + (u + v) * e * 0.5f + w * e) * sy);
        };
        const auto poly = [&] (std::initializer_list<juce::Point<float>> pts, juce::Colour c)
        {
            juce::Path p;
            bool first = true;
            for (const auto& q : pts) { if (first) p.startNewSubPath (q); else p.lineTo (q); first = false; }
            p.closeSubPath();
            g.setColour (c);
            g.fillPath (p);
            g.setColour (juce::Colour (0xff0c0c0e));
            g.strokePath (p, juce::PathStrokeType (1.0f));
        };
        const std::tuple<float, float, juce::Colour> faces[] = { { 0.0f, 0.0f, N64Look::red }, { 1.0f, 0.0f, N64Look::yellow },
                                                                 { 0.0f, 1.0f, N64Look::blue }, { 1.0f, 1.0f, N64Look::green } };
        for (const auto& [u, v, c] : faces)
            poly ({ iso (u, v, 0), iso (u + 1, v, 0), iso (u + 1, v + 1, 0), iso (u, v + 1, 0) }, c);
        poly ({ iso (0, 2, 0), iso (2, 2, 0), iso (2, 2, 1), iso (0, 2, 1) }, juce::Colour (0xff1f5e33));
        poly ({ iso (2, 0, 0), iso (2, 2, 0), iso (2, 2, 1), iso (2, 0, 1) }, juce::Colour (0xff7a2020));
    }

    // La bahía de expansión solo actúa con Source = User Sample: sus mandos al 35 % (como updateInert)
    void applyState()
    {
        shownSource = (int) raw ("n64Source");
        const auto alpha = shownSource == 6 ? 1.0f : 0.35f;
        for (auto* c : bayControls)
            c->setAlpha (alpha);
        sampleButton.setAlpha (alpha);
        cartLabel.repaint();
    }

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        for (auto& c : controls)
            c->refresh();
        if ((int) raw ("n64Source") != shownSource)
            applyState();
        // ACTIVITY: retención de 4 lecturas (133 ms a 30 Hz) para que una nota corta se vea
        const auto count = koni.engineSoundCount();
        activityHold = count != soundSeen ? 4 : juce::jmax (0, activityHold - 1);
        soundSeen = count;
        if ((activityHold > 0) != activity)
        {
            activity = activityHold > 0;
            repaint (juce::Rectangle<float> (1290.0f * sx, 336.0f * sy, 120.0f * sx, 56.0f * sy).toNearestInt());
        }
    }

    KoniSynthProcessor& koni;
    std::vector<std::unique_ptr<ChipControl>> controls;
    std::vector<Place> places;
    std::vector<ChipControl*> bayControls;
    CartLabel cartLabel;
    StageEnvView envView { koni.apvts, EngineEnv::n64() };
    ChipButton sampleButton;
    float sx = 1.0f, sy = 1.0f, s = 1.0f;
    int shownSource = -1, activityHold = 0;
    juce::uint32 soundSeen = 0;
    bool activity = false;
};
