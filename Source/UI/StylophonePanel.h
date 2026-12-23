// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (JUCE ya incluido). No es una cabecera independiente.
#pragma once

//==============================================================================
// UI: panel del motor Stylophone con la estética de cada aparato (fotos en User/Stylophone/Panel), según Model:
// - 1968 y S-1: cuerpo negro; los mandos a la izquierda (VIBRATO como interruptor deslizante, como en el aparato; Range,
//   Register, Depth, Tuning, Output y Click, que no tiene el original) y la rejilla del altavoz rellenando el resto, con la
//   placa del modelo encima.
// - Gen X-2: cuerpo azul marino; X / -1 / -2 en el canto izquierdo (pulsadores del aparato) y OCTAVE y STRIP sobre la
//   rejilla de la derecha (en el aparato van en el canto de arriba; aquí dejan todo el alto al panel serigrafiado); el panel serigrafiado, rodeado de rejilla, con ENVELOPE y LFO arriba y DELAY y FILTER abajo,
//   cada perilla con su nombre al lado; a su derecha la envolvente y lo que no tiene el aparato (Range, Output, Click), y la
//   rejilla del altavoz al final con la placa del modelo.
// Las placas (StylophonePad, del editor) van dentro, abajo y a todo el ancho: el aparato es una sola pieza
class StylophonePanel : public juce::Component, public RackSurface, private juce::Timer
{
public:
    explicit StylophonePanel (APVTS& s)
        : apvts (s),
          vibrato (s, "styloVibrato", "VIBRATO", { "OFF", "ON" }),
          octave (s, "genxOctave", "OCTAVE", { "-1", "0", "+1" }, { -1, 0, 1 }),
          strip (s, "genxStrip", "STRIP", { "FILT", "OSC", "LFO" }),
          pwm (s, "genxPwm", "X", {}, {}, PanelSwitch::Kind::button),
          sub1 (s, "genxSub1", "-1", {}, {}, PanelSwitch::Kind::button),
          sub2 (s, "genxSub2", "-2", {}, {}, PanelSwitch::Kind::button),
          wave (s, "genxLfoWave", "WAVE", { "~sq", "~tri" }, { 1, 0 }), // en el aparato: cuadrada a la izquierda
          delayOn (s, "genxDelay", "DELAY", { "OFF", "ON" }),
          envView (s, EngineEnv::genx())
    {
        const auto add = [this, &s] (std::vector<std::unique_ptr<Knob>>& list, const char* id, const char* text)
        {
            list.push_back (std::make_unique<Knob> (s, id, text));
            addChildComponent (*list.back());
        };
        // Comunes (en el Gen X-2, solo Range, Output y Click: el resto no actúa en él)
        add (common, "styloRange", "RANGE");
        add (common, "styloRegister", "REGISTER");
        add (common, "styloVibDepth", "DEPTH");
        add (common, "styloTuning", "TUNING");
        add (common, "styloOutput", "OUTPUT");
        add (common, "styloClick", "CLICK");
        static const char* ids[] = { "genxAttack", "genxPitch", "genxDecay", "genxLfoRate", "genxLfoDepth", "genxTime", "genxRepeats", "genxLevel", "genxCutoff", "genxRes" };
        static const char* names[] = { "ATTACK", "PITCH", "DECAY", "RATE", "DEPTH", "TIME", "REPEATS", "LEVEL", "CUTOFF", "RES" };
        for (int i = 0; i < 10; ++i)
        {
            add (genx, ids[i], names[i]);
            genx.back()->labelLeft = true;
            genx.back()->labelLeftWidth = 62;
        }
        for (auto* c : std::initializer_list<juce::Component*> { &vibrato, &octave, &strip, &pwm, &sub1, &sub2, &wave, &delayOn, &envView, &floatButton })
            addChildComponent (*c);
        for (auto* sw : { &octave, &strip, &pwm, &sub1, &sub2, &wave, &delayOn })
        {
            sw->ink = juce::Colour (0xffe8ebf5);
            sw->track = juce::Colour (0xff0d1330);
            sw->rim = juce::Colour (0xff7c86ad);
        }
        getProperties().set ("darkSurface", true); // cuerpo negro / azul marino: rótulos de las perillas en blanco (Knob)
        timerCallback();
        startTimerHz (10);
    }

    static constexpr int minWidth = 1180;
    FloatPadButton floatButton; // a la derecha de las placas (lo conecta el editor)

    // Placas del editor (StylophonePad): abajo, a todo el ancho, sin separación con los mandos
    void setPlates (StylophonePad& p)
    {
        plates = &p;
        p.drawBody = false;
        addAndMakeVisible (p);
        resized();
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        const auto r = getLocalBounds().toFloat();
        if (model == 2) paintGenx (g, r);
        else            paintClassic (g, r);
    }

    void resized() override
    {
        // Alto de las placas: 42 % (antes, su sección aparte era 0,8 / 1,8 = 44 % del módulo), entre 170 y 280 px
        const auto platesH = plates != nullptr ? juce::jlimit (170, 280, getHeight() * 42 / 100) : 0;
        controlsArea = getLocalBounds().withTrimmedBottom (platesH);
        if (plates != nullptr)
        {
            // FLOAT: franja vertical de 40 px a la derecha de las placas, a su altura
            auto bottom = getLocalBounds().removeFromBottom (platesH);
            floatButton.setBounds (bottom.removeFromRight (40).reduced (2, 8));
            plates->setBounds (bottom);
        }
        floatButton.setVisible (plates != nullptr);
        for (auto& k : common) k->setVisible (false);
        for (auto& k : genx) k->setVisible (model == 2);
        for (auto* c : std::initializer_list<juce::Component*> { &octave, &strip, &pwm, &sub1, &sub2, &wave, &delayOn, &envView })
            c->setVisible (model == 2);
        vibrato.setVisible (model != 2);
        if (model == 2) layoutGenx();
        else            layoutClassic();
        repaint();
    }

private:
    // ---- 1968 y S-1 ----
    void layoutClassic()
    {
        auto area = controlsArea.reduced (pad);
        auto left = area.removeFromLeft (juce::jmin (area.getWidth() - 160, 6 * cellW + 20)); // rejilla 100 px más estrecha que con 104
        vibrato.setBounds (left.removeFromTop (30).withTrimmedLeft (10).withWidth (vibrato.preferredWidth()).withSizeKeepingCentre (vibrato.preferredWidth(), vibrato.preferredHeight()));
        const auto dial = juce::jlimit (40, 84, left.getHeight() - 18 - 22 - 24);
        auto row = left.reduced (10, 6);
        for (auto& k : common)
        {
            k->maxDialPx = dial;
            k->setVisible (true);
            k->setBounds (row.removeFromLeft (cellW));
        }
        area.removeFromLeft (16);
        grille = area.toFloat();
    }

    void paintClassic (juce::Graphics& g, juce::Rectangle<float> r)
    {
        g.setColour (juce::Colour (0xff1a1a1a));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
        paintGrille (g, grille, juce::Colour (0xff141414), juce::Colour (0xffcfc8bb), 11.0f);
        paintPlate (g, grille, model == 1 ? "S-1" : "1968", juce::Colour (0xff111111), juce::Colour (0xff3a3a3a), juce::Colour (0xffe0e0e0));
    }

    // ---- Gen X-2 ----
    void layoutGenx()
    {
        auto area = controlsArea.reduced (pad);
        // OCTAVE y STRIP van sobre la rejilla de la derecha (al final): el alto entero es para el panel serigrafiado
        // Canto izquierdo: X, -1, -2
        auto edge = area.removeFromLeft (56);
        const auto bh = juce::jmin (40, edge.getHeight() / 3);
        auto buttons = edge.withSizeKeepingCentre (edge.getWidth(), bh * 3);
        for (auto* b : { &pwm, &sub1, &sub2 })
            b->setBounds (buttons.removeFromTop (bh).withSizeKeepingCentre (b->preferredWidth(), b->preferredHeight()).withX (edge.getX() + 6));
        // Panel serigrafiado con su marco de rejilla (14 px), dos filas de recuadros
        const auto panelW = juce::jlimit (720, 980, area.getWidth() - 260 - 140);
        printed = area.removeFromLeft (panelW).toFloat();
        const auto face = printed.reduced (14.0f).toNearestInt();
        const auto rowH = (face.getHeight() - 30) / 2;
        auto row1 = face.withTrimmedTop (16).withHeight (rowH);
        auto row2 = face.withTrimmedTop (16 + rowH + 14).withHeight (rowH);
        boxes[0] = row1.removeFromLeft (row1.getWidth() * 47 / 100).reduced (6, 0);
        boxes[1] = row1.reduced (6, 0);
        boxes[2] = row2.removeFromLeft (row2.getWidth() * 60 / 100).reduced (6, 0);
        boxes[3] = row2.reduced (6, 0);
        const auto dial = juce::jlimit (30, 72, rowH - 22 - 20);
        const auto place = [this, dial] (juce::Rectangle<int> box, std::initializer_list<juce::Component*> items)
        {
            auto in = box.reduced (8, 0).withTrimmedTop (12);
            const auto w = in.getWidth() / (int) items.size();
            for (auto* c : items)
            {
                auto cell = in.removeFromLeft (w);
                if (auto* k = dynamic_cast<Knob*> (c))
                {
                    k->maxDialPx = dial;
                    k->setBounds (cell);
                }
                else if (auto* sw = dynamic_cast<PanelSwitch*> (c))
                    sw->setBounds (cell.withSizeKeepingCentre (sw->preferredWidth(), sw->preferredHeight()));
            }
        };
        place (boxes[0], { genx[0].get(), genx[1].get(), genx[2].get() });
        place (boxes[1], { &wave, genx[3].get(), genx[4].get() });
        place (boxes[2], { &delayOn, genx[5].get(), genx[6].get(), genx[7].get() });
        delayOn.setBounds (delayOn.getBounds().withX (boxes[2].getX() + 10)); // más ancho que su celda: desde el borde del recuadro
        place (boxes[3], { genx[8].get(), genx[9].get() });
        area.removeFromLeft (16);
        // Envolvente y lo que no tiene el aparato (Range, Output, Click)
        auto extras = area.removeFromLeft (260);
        envView.setBounds (extras.removeFromTop (extras.getHeight() * 45 / 100).reduced (0, 4));
        extrasCaption = extras.removeFromTop (16).toFloat();
        const auto extraDial = juce::jlimit (30, 44, extras.getHeight() - 18 - 22 - 4);
        for (int i : { 0, 4, 5 })
        {
            common[(size_t) i]->maxDialPx = extraDial;
            common[(size_t) i]->setVisible (true);
            common[(size_t) i]->setBounds (extras.removeFromLeft (86));
        }
        area.removeFromLeft (16);
        grille = area.toFloat();
        // OCTAVE y STRIP sobre la rejilla, bajo la placa del modelo (que acaba 74 px por debajo de su borde), cada uno en una
        // chapa azul para que se lea sobre el alambre
        auto y = area.getY() + 96;
        int k = 0;
        for (auto* sw : { &octave, &strip })
        {
            const auto w = sw->preferredWidth(), h = sw->preferredHeight();
            const auto b = juce::Rectangle<int> (w, h).withCentre ({ area.getCentreX(), y + h / 2 });
            sw->setBounds (b);
            switchPlates[k++] = b.expanded (12, 8).toFloat();
            y += h + 28;
        }
    }

    void paintGenx (juce::Graphics& g, juce::Rectangle<float> r)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2b3a73), 0.0f, r.getY(), juce::Colour (0xff1d2853), 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (juce::Colour (0xff0f1632));
        g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.2f);
        // Marco de rejilla alrededor del panel serigrafiado y su cara
        paintGrille (g, printed, juce::Colour (0xff1b244c), juce::Colour (0xff8f97b5), 10.0f);
        const auto face = printed.reduced (14.0f);
        g.setColour (juce::Colour (0xff24305f));
        g.fillRoundedRectangle (face, 4.0f);
        g.setColour (juce::Colour (0xff7c86ad));
        g.drawRoundedRectangle (face, 4.0f, 1.0f);
        static const char* titles[] = { "ENVELOPE", "LFO", "DELAY", "FILTER" };
        const auto font = juce::Font (juce::FontOptions ("Bahnschrift", 12.5f, juce::Font::bold)).withExtraKerningFactor (0.12f);
        g.setFont (font);
        for (int i = 0; i < 4; ++i)
        {
            const auto b = boxes[i].toFloat();
            g.setColour (juce::Colour (0xffc7cce0));
            g.drawRect (b, 1.2f);
            const auto tw = (float) juce::GlyphArrangement::getStringWidth (font, titles[i]) + 16.0f;
            const auto title = juce::Rectangle<float> (tw, 16.0f).withCentre ({ b.getCentreX(), b.getY() });
            g.setColour (juce::Colour (0xff24305f));
            g.fillRect (title);
            g.setColour (juce::Colour (0xffeef0fa));
            g.drawText (titles[i], title, juce::Justification::centred, false);
        }
        g.setFont (juce::FontOptions ("Bahnschrift", 11.0f, juce::Font::plain));
        g.setColour (juce::Colour (0xffaab0c8));
        g.drawText ("Not on the original:", extrasCaption, juce::Justification::centredLeft, false);
        paintGrille (g, grille, juce::Colour (0xff141b3a), juce::Colour (0xff8f97b5), 11.0f);
        paintPlate (g, grille, "GEN X-2", juce::Colour (0xff141b3a), juce::Colour (0xff7c86ad), juce::Colour (0xffdde2f2));
        for (const auto& b : switchPlates) // chapas de OCTAVE y STRIP sobre la rejilla
        {
            g.setColour (juce::Colours::black.withAlpha (0.4f));
            g.fillRoundedRectangle (b.translated (0.0f, 2.0f), 4.0f);
            g.setColour (juce::Colour (0xff24305f));
            g.fillRoundedRectangle (b, 4.0f);
            g.setColour (juce::Colour (0xff7c86ad));
            g.drawRoundedRectangle (b, 4.0f, 1.0f);
        }
    }

    // Rejilla de alambre: verticales finas y horizontales más gruesas, como la del altavoz de los tres aparatos
    static void paintGrille (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour back, juce::Colour wire, float step)
    {
        if (a.getWidth() < 30.0f || a.getHeight() < 30.0f)
            return;
        g.setColour (back);
        g.fillRect (a);
        g.setColour (wire.withAlpha (0.85f));
        for (auto x = a.getX() + 3.0f; x < a.getRight(); x += step)
            g.fillRect (x, a.getY(), 1.4f, a.getHeight());
        for (auto y = a.getY() + 3.0f; y < a.getBottom(); y += step * 0.62f)
            g.fillRect (a.getX(), y, a.getWidth(), 2.0f);
    }

    // Placa del modelo sobre la rejilla, arriba a la derecha (como la del aparato), letra genérica
    static void paintPlate (juce::Graphics& g, juce::Rectangle<float> grilleArea, const juce::String& text, juce::Colour fill,
                            juce::Colour edge, juce::Colour ink)
    {
        if (grilleArea.getWidth() < 120.0f)
            return;
        const auto w = juce::jmin (360.0f, grilleArea.getWidth() - 40.0f);
        const auto plate = juce::Rectangle<float> (w, 52.0f).withPosition (grilleArea.getRight() - w - 20.0f, grilleArea.getY() + 22.0f);
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.fillRoundedRectangle (plate.translated (0.0f, 2.0f), 4.0f);
        g.setColour (fill);
        g.fillRoundedRectangle (plate, 4.0f);
        g.setColour (edge);
        g.drawRoundedRectangle (plate, 4.0f, 1.0f);
        g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 28.0f, juce::Font::bold | juce::Font::italic)).withExtraKerningFactor (0.04f));
        g.setColour (ink);
        g.drawText (text, plate, juce::Justification::centred, false);
    }

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        const auto m = juce::jlimit (0, 2, (int) apvts.getRawParameterValue ("styloModel")->load());
        if (m != model)
        {
            model = m;
            resized();
        }
    }

    static constexpr int pad = 10, cellW = 120; // 6 × (120 - 104) = 96 px más para las perillas del 1968 / S-1
    APVTS& apvts;
    int model = -1;
    PanelSwitch vibrato, octave, strip, pwm, sub1, sub2, wave, delayOn;
    StageEnvView envView;
    std::vector<std::unique_ptr<Knob>> common, genx;
    juce::Rectangle<float> grille, printed, extrasCaption, switchPlates[2];
    juce::Rectangle<int> controlsArea; // zona de los mandos (sin las placas)
    StylophonePad* plates = nullptr;
    juce::Rectangle<int> boxes[4];
};
