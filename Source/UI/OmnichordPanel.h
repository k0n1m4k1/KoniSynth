// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (JUCE ya incluido). No es una cabecera independiente.
#pragma once

//==============================================================================
// UI: panel del motor Omnichord con la disposición de cada aparato, según Model (maqueta en User/Omnichord/Mockup; fotos y
// manuales en User/Omnichord):
// - OM-84 (1984): cuerpo crema con serigrafía azul. A la izquierda LEVEL / MODE SELECTION (SonicStrings, Sustain, Chords),
//   RHYTHM (pulsador azul de banco y 5 botones = 10 ritmos; Tempo, Volume) y CHORD MEMORY atenuado (no emulado). En el
//   centro los 36 botones (3 filas × 12 columnas, Db..F#); a la derecha la placa vertical de 13 zonas y el altavoz.
// - OM-27 (1981): cuerpo blanco roto; Harp Sustain, Harp Volume y Chord Volume arriba, RHYTHM con 6 botones, y 27 botones
//   (3 × 9, Eb..B).
// Lo que no tiene el aparato (desplegable con todos los ritmos y User 1-8, segundo ritmo a la vez con Play / Stop, Bass,
// Oct, Split) va bajo los botones, rotulado "Not on the original" (el segundo ritmo sí existe en el OM-27: dos teclas).
// Los botones y la placa envían notas por keyboardState con el mapa de teclas del motor
// (Engines/Omnichord.h: bajo Split, tecla = columna y octava = fila; desde Split, las 13 zonas), así que se comportan igual
// que el teclado MIDI y muestran también lo que llega por MIDI
class OmnichordPanel : public juce::Component, public RackSurface, private juce::Timer
{
public:
    explicit OmnichordPanel (KoniSynthProcessor& p)
        : koni (p), apvts (p.apvts),
          autoBass84 (p.apvts, "omniAutoBass", "AUTO BASS", {}, {}, PanelSwitch::Kind::button),
          autoBass27 (p.apvts, "omniAutoBass", "AUTO-BASS CHORD", {}, {}, PanelSwitch::Kind::button),
          memory (p.apvts, "omniMemory", "MEMORY", {}, {}, PanelSwitch::Kind::button),
          synchro (p.apvts, "omniSynchroStart", "SYNCHRO START", {}, {}, PanelSwitch::Kind::button),
          grid (*this), plate (*this), rhythms (*this)
    {
        const auto add = [this] (std::vector<std::unique_ptr<Knob>>& list, const char* id, const char* text)
        {
            list.push_back (std::make_unique<Knob> (apvts, id, text));
            list.back()->label.setColour (juce::Label::textColourId, ink);
            addChildComponent (*list.back());
        };
        // Rótulos de cada aparato: OM-84 (manual, pp. 2-3) y OM-27 (foto del panel); mismos parámetros
        add (levels84, "omniVoice1Level", "VOICE 1"); // mando concéntrico SonicStrings: VOICE 1 / VOICE 2
        add (levels84, "omniHarpLevel", "VOICE 2");
        add (levels84, "omniSustain", "SUSTAIN");
        add (levels84, "omniChordLevel", "CHORDS");
        add (levels27, "omniSustain", "HARP SUSTAIN");
        add (levels27, "omniHarpLevel", "HARP VOLUME");
        add (levels27, "omniChordLevel", "CHORD VOLUME");
        add (rhythmKnobs, "omniTempo", "TEMPO");
        add (rhythmKnobs, "omniRhythmLevel", "VOLUME");
        add (extras, "omniBassLevel", "BASS");
        add (extras, "omniHarpOctave", "OCT");
        add (extras, "omniSplit", "SPLIT");
        for (auto& k : rhythmKnobs) k->setVisible (true);
        for (auto* sw : { &autoBass84, &autoBass27, &memory, &synchro })
        {
            sw->ink = ink;
            sw->track = juce::Colour (0xffefe9d6);
            sw->rim = juce::Colour (0xff8a8576);
            sw->fontPx = 10.5f;
            addChildComponent (*sw);
        }
        for (auto& k : extras) k->setVisible (true);

        // Todos los ritmos (también los que no tiene el modelo elegido y User 1-8), en orden alfabético como antes en la cabecera
        rhythmCombo.alphabetical = true;
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("omniRhythm")))
            rhythmCombo.addItemList (choice->choices, 1); // los items deben existir antes del attachment
        rhythmCombo.setTooltip (paramTooltip (apvts, "omniRhythm"));
        rhythmAttachment = std::make_unique<APVTS::ComboBoxAttachment> (apvts, "omniRhythm", rhythmCombo);
        rhythmComboMenu = std::make_unique<ParamMenu> (apvts, "omniRhythm", rhythmCombo);
        rhythmsMenu = std::make_unique<ParamMenu> (apvts, "omniRhythm", rhythms);
        rhythms.setTooltip (paramTooltip (apvts, "omniRhythm")
                            + "\nCtrl-click (Cmd on macOS) a second button to play two rhythms at once, as on the OM-27.");
        // Segundo ritmo a la vez (+ Rhythm) y Play / Stop, junto al desplegable: no están en el aparato
        rhythm2Combo.alphabetical = true;
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("omniRhythm2")))
            rhythm2Combo.addItemList (choice->choices, 1);
        rhythm2Combo.setTooltip (paramTooltip (apvts, "omniRhythm2"));
        rhythm2Attachment = std::make_unique<APVTS::ComboBoxAttachment> (apvts, "omniRhythm2", rhythm2Combo);
        rhythm2ComboMenu = std::make_unique<ParamMenu> (apvts, "omniRhythm2", rhythm2Combo);
        playStop.setTooltip ("Play / Stop: stops the rhythm (or the two rhythms) and starts it again from the first beat. "
                             "After PANIC, Play brings the chosen rhythm back.");
        playStop.onClick = [this] { startStop(); };
        for (auto* c : std::initializer_list<juce::Component*> { &rhythm2Combo, &playStop })
            addAndMakeVisible (*c);
        grid.setTooltip ("Chord buttons: click one to hold its chord (click it again to release). On the OM-84, Ctrl-click "
                         "(Cmd on macOS) buttons of the same column to combine them: MAJOR + 7TH = maj7, MINOR + 7TH = m7, "
                         "MAJOR + MINOR = dim, all three = aug. They play the keys below Split, as your keyboard does.");
        plate.setTooltip ("SonicStrings plate: click or drag across the 13 zones to strum the held chord (low end at the "
                          "bottom). It plays the keys from Split up, as your keyboard does.");
        for (auto* c : std::initializer_list<juce::Component*> { &grid, &plate, &rhythms, &rhythmCombo })
            addAndMakeVisible (*c);
        timerCallback();
        startTimerHz (30); // luces de los botones (también lo que llega por MIDI) y destellos de la placa
    }

    ~OmnichordPanel() override { releaseAll(); }

    // Ancho mínimo: columna izquierda (300), 12 columnas de botones con sus rótulos (~600), placa (74) y altavoz mínimo
    static constexpr int minWidth = 1180;

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        const auto r = getLocalBounds().toFloat();
        // Carcasa: el OM-84 es crema con la serigrafía azul marino; el OM-27, blanco roto (fotos en User/Omnichord/Panel). El
        // extremo derecho, redondeado en semicírculo alrededor del altavoz, como en los dos aparatos
        const auto body = bodyShape (r.reduced (0.5f));
        g.setColour (model == 0 ? juce::Colour (0xffefece6) : juce::Colour (0xffe9e6dc));
        g.fillPath (body);
        g.setColour (juce::Colour (0xff9b9584));
        g.strokePath (body, juce::PathStrokeType (1.2f));
        const auto titleFont = juce::Font (juce::FontOptions ("Bahnschrift", 11.5f * ui, juce::Font::bold)).withExtraKerningFactor (0.08f);
        for (const auto& b : blocks)
        {
            g.setColour (ink.withAlpha (b.dimmed ? 0.35f : 1.0f));
            g.drawRoundedRectangle (b.area, 7.0f, 1.5f);
            g.setFont (titleFont);
            g.drawText (b.title, b.area.reduced (10.0f, 4.0f).withHeight (16.0f * ui), juce::Justification::centredLeft, false);
        }
        if (memoryBlock.getHeight() > 0.0f) // CHORD MEMORY del OM-84: dibujado, no emulado (atenuado)
        {
            static const char* names[] = { "ON / OFF", "PLAYBACK / RECORD", "REPEAT / DELETE", "ENTER" };
            auto row = memoryBlock.reduced (10.0f, 0.0f).withTrimmedTop (22.0f * ui);
            const auto w = row.getWidth() / 4.0f;
            g.setFont (juce::FontOptions ("Bahnschrift", 9.0f * ui, juce::Font::plain));
            for (auto* n : names)
            {
                auto cell = row.removeFromLeft (w);
                const auto b = juce::Rectangle<float> (24.0f * ui, 16.0f * ui).withCentre ({ cell.getCentreX(), cell.getY() + 10.0f * ui });
                g.setColour (juce::Colour (0xffefe9d6).withAlpha (0.45f));
                g.fillRoundedRectangle (b, 2.5f);
                g.setColour (ink.withAlpha (0.35f));
                g.drawRoundedRectangle (b, 2.5f, 1.0f);
                g.drawFittedText (n, cell.withTrimmedTop (22.0f * ui).toNearestInt(), juce::Justification::centredTop, 2);
            }
        }
        // Nombre y modelo, letra genérica
        g.setColour (ink);
        g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 30.0f * ui, juce::Font::bold | juce::Font::italic)).withExtraKerningFactor (0.02f));
        g.drawText ("OMNICHORD", logo.withTrimmedBottom (14.0f * ui), model == 0 ? juce::Justification::centredBottom : juce::Justification::bottomLeft, false);
        g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 10.5f * ui, juce::Font::bold)).withExtraKerningFactor (0.3f));
        g.drawText (model == 0 ? "OM-27" : "OM-84  SYSTEM TWO", logo.withTrimmedTop (logo.getHeight() - 14.0f * ui), model == 0 ? juce::Justification::centred : juce::Justification::centredLeft, false);
        g.setFont (juce::FontOptions ("Bahnschrift", 11.0f * ui, juce::Font::plain));
        g.setColour (ink.withAlpha (0.7f));
        g.drawText ("Not on the original:", extrasCaption, juce::Justification::centredLeft, false);
        g.drawText ("+", plusMark, juce::Justification::centred, false); // segundo ritmo, sumado al primero
        paintGrille (g);
        // Skin claro (Modern): la carcasa crema (#efece6 / #e9e6dc) casi se confunde con el crema del fondo (#e4ddcf); un velo
        // negro del 7 % dentro de su silueta la oscurece, como SNES y Famicom. Botones, teclas y mandos (hijos) no cambian
        if (Skin::lightSkin())
        {
            g.setColour (juce::Colours::black.withAlpha (0.07f));
            g.fillPath (body);
        }
    }

    void resized() override
    {
        blocks.clear();
        memoryBlock = {};
        // Escala de letras, botones y diales con el alto del panel (380 px = 1; hasta 1,8)
        ui = juce::jlimit (1.0f, 1.8f, (float) getHeight() / 380.0f);
        for (auto* sw : { &autoBass84, &autoBass27, &memory, &synchro })
            sw->fontPx = 10.5f * ui;
        for (auto& k : levels84) k->setVisible (model == 1);
        for (auto& k : levels27) k->setVisible (model == 0);
        autoBass84.setVisible (model == 1);
        for (auto* sw : { &autoBass27, &memory, &synchro })
            sw->setVisible (model == 0);
        auto area = getLocalBounds().reduced (pad);
        // Derecha, a todo el alto: el extremo en semicírculo con el altavoz (radio = medio alto) y, a su izquierda, la placa
        endW = juce::jlimit (70, 280, getHeight() / 2);
        const auto endX = (float) (getWidth() - endW);
        grille = juce::Rectangle<float> (endX, 16.0f, (float) endW - 16.0f, (float) getHeight() - 32.0f);
        area.removeFromRight (endW - pad + 18);
        plate.setBounds (area.removeFromRight (juce::roundToInt ((float) stripW * std::min (ui, 1.4f))).reduced (0, 6));
        area.removeFromRight (20);

        // Arriba, solo los botones de acorde (40 % del alto: son rectangulares, más bajos que anchos); abajo, en una fila, los
        // bloques de mandos y, al final, el nombre con lo que no tiene el aparato
        grid.setBounds (area.removeFromTop (area.getHeight() * 40 / 100));
        area.removeFromTop (18);
        constexpr int gap = 22;
        const auto nLevels = model == 0 ? 3 : 4;
        // Niveles en dos columnas (2 + 1 en el OM-27, 2 + 2 en el OM-84): el bloque pesa 3 en los dos modelos
        const auto totalWeight = 3.0f + 5.0f + (model == 1 ? 3.0f : 0.0f) + 4.5f;
        const auto unit = (float) (area.getWidth() - gap * (model == 1 ? 3 : 2)) / totalWeight;
        const auto take = [&] (float weight) { auto r = area.removeFromLeft (juce::roundToInt (unit * weight)); area.removeFromLeft (gap); return r; };

        auto& levels = model == 0 ? levels27 : levels84;
        auto levelBlock = take (3.0f);
        blocks.push_back ({ levelBlock.toFloat(), model == 0 ? "" : "LEVEL / MODE SELECTION", false });
        placeKnobRows (levelBlock.withTrimmedTop (juce::roundToInt (16 * ui)).reduced (6, 4), levels, nLevels, ui);

        auto rhythmBlock = take (5.0f);
        blocks.push_back ({ rhythmBlock.toFloat(), "RHYTHM", false });
        auto inner = rhythmBlock.withTrimmedTop (juce::roundToInt (18 * ui)).reduced (8, 4);
        rhythms.setBounds (inner.removeFromTop (juce::jmin (juce::roundToInt (54 * ui), inner.getHeight() / 2)));
        inner.removeFromTop (4);
        // Pulsadores (OM-84: AUTO BASS; OM-27: MEMORY, SYNCHRO START, AUTO-BASS CHORD) en columna y, a su derecha, TEMPO y VOLUME
        const std::vector<PanelSwitch*> column = model == 1 ? std::vector<PanelSwitch*> { &autoBass84 }
                                                            : std::vector<PanelSwitch*> { &memory, &synchro, &autoBass27 };
        // Columna de pulsadores con el ancho del texto más largo (AUTO-BASS CHORD entero), hasta el 60 % del bloque; el resto,
        // las dos perillas
        int switchW = 0;
        for (auto* sw : column)
            switchW = std::max (switchW, sw->preferredWidth());
        auto switches = inner.removeFromLeft (std::min (switchW + 6, inner.getWidth() * 60 / 100));
        const auto switchH = juce::roundToInt (26 * ui);
        auto stack = switches.withSizeKeepingCentre (switches.getWidth(), juce::jmin (switches.getHeight(), switchH * (int) column.size()));
        for (auto* sw : column)
            sw->setBounds (stack.removeFromTop (switchH).withWidth (juce::jmin (switches.getWidth(), sw->preferredWidth())));
        placeKnobs (inner, rhythmKnobs, 2, ui);

        if (model == 1) // CHORD MEMORY del OM-84: dibujado, no emulado
        {
            memoryBlock = take (3.0f).toFloat();
            blocks.push_back ({ memoryBlock, "CHORD MEMORY", true });
        }

        // Nombre y, debajo, lo que no tiene el aparato: el ritmo en lista, el segundo ritmo con Play / Stop, y BASS, OCT y
        // SPLIT. OM-27: nombre, rótulo y listas centrados sobre las tres perillas, y el grupo centrado en su hueco
        const auto knobsW = juce::jmin (area.getWidth(), 3 * juce::roundToInt (96 * std::min (ui, 1.5f)));
        auto extrasArea = model == 0 ? area.withSizeKeepingCentre (knobsW, area.getHeight()) : area;
        logo = extrasArea.removeFromTop (juce::roundToInt (46 * ui)).toFloat();
        extrasArea.removeFromTop (4);
        // Fila 1: "Not on the original:" y la lista de ritmos. Fila 2, en las mismas columnas: Play / Stop, "+" y el segundo
        // ritmo. Filas bajas: más alto para las perillas
        const auto rowH = juce::roundToInt (28 * std::min (ui, 1.3f));
        const auto captionW = juce::roundToInt (130 * ui);
        auto comboRow = extrasArea.removeFromTop (rowH).reduced (0, 2);
        extrasCaption = comboRow.removeFromLeft (captionW).toFloat();
        rhythmCombo.setBounds (comboRow.withWidth (juce::jmin (comboRow.getWidth(), 220)));
        extrasArea.removeFromTop (2);
        auto combo2Row = extrasArea.removeFromTop (rowH).reduced (0, 2);
        auto playArea = combo2Row.removeFromLeft (captionW);
        playStop.setBounds (playArea.removeFromLeft (juce::jmin (playArea.getWidth() - 16, juce::roundToInt (76 * std::min (ui, 1.3f)))));
        plusMark = playArea.toFloat();
        rhythm2Combo.setBounds (combo2Row.withWidth (juce::jmin (combo2Row.getWidth(), 220)));
        extrasArea.removeFromTop (4);
        placeKnobs (extrasArea.withWidth (knobsW), extras, 3, std::min (ui, 1.5f));
        repaint();
    }

private:
    //==========================================================================
    // Botones de acorde: 3 filas (MAJOR, MINOR, 7TH) por columna (la raíz). Columnas en el orden del aparato (círculo de
    // quintas): OM-84 Db..F# (12), OM-27 Eb..B (9; C#, F# y G# no tienen botón). Fuente: fotos de los paneles y manuales
    struct ChordGrid : juce::Component, juce::SettableTooltipClient
    {
        explicit ChordGrid (OmnichordPanel& o) : owner (o) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }

        juce::Rectangle<float> button (int column, int row) const
        {
            const auto cols = (int) owner.columns().size();
            auto r = getLocalBounds().toFloat().withTrimmedLeft (rowLabelW * owner.ui).withTrimmedTop (22.0f * owner.ui);
            const auto cw = r.getWidth() / (float) cols, rh = r.getHeight() / 3.0f;
            // Rectangulares, más anchos que altos (hasta 2:1), con aire entre columnas
            const auto h = juce::jmin (rh - 12.0f, 46.0f * owner.ui);
            const auto w = juce::jmin (cw - 14.0f, 2.0f * h);
            return juce::Rectangle<float> (w, h).withCentre ({ r.getX() + cw * ((float) column + 0.5f), r.getY() + rh * ((float) row + 0.5f) });
        }

        void paint (juce::Graphics& g) override
        {
            const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
            static const char* rowNames[] = { "MAJOR", "MINOR", "7TH" };
            static const char* pcNames[] = { "C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }; // ASCII: Bahnschrift no trae los signos musicales
            const auto& cols = owner.columns();
            g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 12.5f * owner.ui, juce::Font::bold)).withExtraKerningFactor (0.06f));
            g.setColour (owner.ink);
            for (int row = 0; row < 3; ++row)
            {
                const auto b = button (0, row);
                g.drawText (rowNames[row], juce::Rectangle<float> (0.0f, b.getY(), rowLabelW * owner.ui - 8.0f, b.getHeight()), juce::Justification::centredRight, false);
            }
            for (int c = 0; c < (int) cols.size(); ++c)
            {
                const auto top = button (c, 0);
                g.setColour (owner.ink);
                g.drawText (pcNames[cols[(size_t) c]], top.withY (0.0f).withHeight (20.0f * owner.ui).expanded (6.0f, 0.0f),
                            juce::Justification::centred, false);
                for (int row = 0; row < 3; ++row)
                {
                    const auto on = owner.lit[(size_t) (cols[(size_t) c] * 3 + row)];
                    auto b = button (c, row);
                    g.setColour (juce::Colour (0xff9b9584)); // canto del botón
                    g.fillRoundedRectangle (b.translated (0.0f, on ? 1.0f : 3.0f), 3.0f);
                    if (on) b.translate (0.0f, 2.0f);
                    g.setColour (on ? juce::Colour (0xffffd84a) : juce::Colour (0xffefe9d6));
                    g.fillRoundedRectangle (b, 3.0f);
                    g.setColour (juce::Colour (0xff8a8576));
                    g.drawRoundedRectangle (b, 3.0f, 1.0f);
                }
            }
            // Línea de la serigrafía bajo los botones
            const auto last = button (0, 2);
            g.setColour (owner.ink);
            g.fillRect (juce::Rectangle<float> (0.0f, last.getBottom() + 10.0f, (float) getWidth(), 1.5f));
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            const auto& cols = owner.columns();
            for (int c = 0; c < (int) cols.size(); ++c)
                for (int row = 0; row < 3; ++row)
                    if (button (c, row).expanded (4.0f).contains (e.position))
                    {
                        if (! e.mods.isPopupMenu())
                            owner.click (cols[(size_t) c], row, e.mods.isCtrlDown() || e.mods.isCommandDown());
                        return;
                    }
        }

        static constexpr float rowLabelW = 64.0f;
        OmnichordPanel& owner;
    };

    //==========================================================================
    // Placa SonicStrings: 13 zonas en vertical, la grave abajo (decidido con la maqueta). Cada zona que se toca o se cruza al
    // arrastrar suena una vez, como al rasguear el aparato; las marcas de la izquierda señalan la raíz de cada octava
    struct StrumPlate : juce::Component, juce::SettableTooltipClient
    {
        explicit StrumPlate (OmnichordPanel& o) : owner (o) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }

        int zoneAt (float y) const
        {
            const auto zh = (float) getHeight() / 13.0f;
            return juce::jlimit (0, 12, 12 - (int) std::floor (y / zh));
        }

        void paint (juce::Graphics& g) override
        {
            const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
            const auto r = getLocalBounds().toFloat();
            g.setColour (juce::Colour (0xff7a5a3c));
            g.fillRoundedRectangle (r, 4.0f);
            const auto zh = r.getHeight() / 13.0f;
            for (int z = 0; z < 13; ++z)
            {
                const auto band = juce::Rectangle<float> (r.getX(), r.getY() + (float) (12 - z) * zh, r.getWidth(), zh);
                if (const auto f = owner.flash[(size_t) z]; f > 0.01f)
                {
                    g.setColour (juce::Colour (0xffffd84a).withAlpha (0.6f * f));
                    g.fillRect (band);
                }
                g.setColour (juce::Colours::white.withAlpha (0.18f));
                g.fillRect (band.getX(), band.getY(), band.getWidth(), 1.0f);
                if (z % 3 == 0) // raíz de cada octava
                {
                    g.setColour (juce::Colour (0xfff3e6d0).withAlpha (0.8f));
                    g.fillRect (band.getX() + 4.0f, band.getCentreY() - 1.0f, 10.0f, 2.0f);
                }
            }
            g.setColour (juce::Colour (0xff4d3824));
            g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu())
                return;
            last = zoneAt (e.position.y);
            owner.strike (last);
        }

        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (last < 0)
                return;
            const auto z = zoneAt (e.position.y);
            while (last != z) // las zonas cruzadas entre dos eventos también suenan
            {
                last += z > last ? 1 : -1;
                owner.strike (last);
            }
        }

        void mouseUp (const juce::MouseEvent&) override { last = -1; }

        OmnichordPanel& owner;
        int last = -1;
    };

    //==========================================================================
    // Botones de ritmo de cada aparato. OM-84: pulsador azul de banco (hundido = fila de abajo) y 5 botones = 10 ritmos;
    // OM-27: 6 botones. Pulsar un ritmo lo elige y lo pone en marcha; pulsar el que suena lo para (Off). Los ritmos que no
    // tiene el modelo y User 1-8, en el desplegable de los extras
    struct RhythmButtons : juce::Component, juce::SettableTooltipClient
    {
        explicit RhythmButtons (OmnichordPanel& o) : owner (o) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }

        static constexpr int count = 6; // OM-27: 6 ritmos; OM-84: banco + 5
        juce::Rectangle<float> cell (int i) const
        {
            const auto w = (float) getWidth() / (float) count;
            return { w * (float) i, 0.0f, w, (float) getHeight() };
        }

        void paint (juce::Graphics& g) override
        {
            const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
            const auto current = owner.currentRhythm(), current2 = owner.currentRhythm2();
            g.setFont (juce::FontOptions ("Bahnschrift", 10.0f * owner.ui, juce::Font::bold));
            for (int i = 0; i < count; ++i)
            {
                const auto c = cell (i);
                auto b = juce::Rectangle<float> (juce::jmin (c.getWidth() - 10.0f, 42.0f * owner.ui), 19.0f * owner.ui).withCentre ({ c.getCentreX(), c.getY() + 12.0f * owner.ui });
                juce::Colour face (0xffefe9d6);
                juce::String text;
                bool on = false;
                if (owner.model == 1 && i == 0)
                {
                    face = juce::Colour (0xff3d79c9);
                    on = owner.bank == 1;
                    text = on ? "LOWER" : "UPPER";
                }
                else
                {
                    const auto k = owner.model == 1 ? i - 1 : i;
                    const auto& set = owner.rhythmSet();
                    on = current == set[(size_t) k].index || current2 == set[(size_t) k].index;
                    text = set[(size_t) k].label;
                }
                g.setColour (juce::Colour (0xff9b9584));
                g.fillRoundedRectangle (b.translated (0.0f, on ? 1.0f : 2.5f), 2.5f);
                if (on) b.translate (0.0f, 1.5f);
                g.setColour (on && ! (owner.model == 1 && i == 0) ? juce::Colour (0xffffd84a) : face);
                g.fillRoundedRectangle (b, 2.5f);
                g.setColour (juce::Colour (0xff8a8576));
                g.drawRoundedRectangle (b, 2.5f, 1.0f);
                g.setColour (owner.ink);
                g.drawFittedText (text, c.withTrimmedTop (26.0f * owner.ui).reduced (1.0f, 0.0f).toNearestInt(), juce::Justification::centredTop, 2, 0.8f);
            }
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu())
                return;
            for (int i = 0; i < count; ++i)
                if (cell (i).contains (e.position))
                {
                    if (owner.model == 1 && i == 0)
                        owner.toggleBank();
                    else
                        owner.clickRhythm (owner.rhythmSet()[(size_t) (owner.model == 1 ? i - 1 : i)].index,
                                           e.mods.isCtrlDown() || e.mods.isCommandDown());
                    return;
                }
        }

        OmnichordPanel& owner;
    };

    struct RhythmButton { int index; const char* label; };
    using RhythmSet = std::array<RhythmButton, 6>;

    // Índices de omniRhythm (Layout.h: 0 Off, 1 Rock 1, 2 Rock 2, 3 Slow Rock, 4 Swing, 5 Waltz, 6 Latin, 7 Foxtrot,
    // 8 Country, 9 Disco, 10 March, 11 Blues, 12 Tango). Botones del OM-84 por banco (manual, pp. 2-3) y del OM-27 (foto del
    // panel: Rock, Waltz, Slow Rock, Latin, Fox Trot, Swing). Los patrones son los propios de KoniSynth (Engines/Omnichord.h)
    static const RhythmSet& om84Bank (int b)
    {
        static const RhythmSet upper { { { 1, "ROCK 1" }, { 2, "ROCK 2" }, { 9, "DISCO" }, { 6, "LATIN" }, { 8, "COUNTRY" }, { 0, "" } } };
        static const RhythmSet lower { { { 10, "MARCH" }, { 12, "TANGO" }, { 11, "BLUES" }, { 4, "SWING" }, { 5, "WALTZ" }, { 0, "" } } };
        return b == 0 ? upper : lower;
    }

    // Posición (0-4) del ritmo index en un banco del OM-84, o -1
    static int positionIn (const RhythmSet& set, int index)
    {
        for (int k = 0; k < 5; ++k)
            if (set[(size_t) k].index == index)
                return k;
        return -1;
    }

    const RhythmSet& rhythmSet() const
    {
        static const RhythmSet om27 { { { 1, "ROCK" }, { 5, "WALTZ" }, { 3, "SLOW ROCK" }, { 6, "LATIN" }, { 7, "FOX TROT" }, { 4, "SWING" } } };
        return model == 0 ? om27 : om84Bank (bank);
    }

    int currentRhythm() const { return (int) apvts.getRawParameterValue ("omniRhythm")->load(); }
    int currentRhythm2() const { return (int) apvts.getRawParameterValue ("omniRhythm2")->load(); }

    void setRhythm (int index, const char* id = "omniRhythm")
    {
        auto* p = apvts.getParameter (id);
        if ((int) p->convertFrom0to1 (p->getValue()) == index)
            return; // sin cambio: no crea un paso de deshacer vacío
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) index));
        p->endChangeGesture();
    }

    // Tecla de ritmo. Clic: ese ritmo solo (si ya era el único, lo para). Ctrl+clic (Cmd en macOS): suma o quita esa tecla,
    // dos como máximo, como en el OM-27 ("press any 2 rhythms simultaneously"); en el OM-84 es un extra. Con dos sonando,
    // la tercera sustituye a la segunda. Quitar la primera deja la segunda como único ritmo
    void clickRhythm (int index, bool combine)
    {
        const auto r1 = currentRhythm(), r2 = currentRhythm2();
        if (! combine)
        {
            const auto only = r1 == index && r2 == 0;
            setRhythm (0, "omniRhythm2");
            setRhythm (only ? 0 : index);
        }
        else if (index == r1)
        {
            setRhythm (r2);
            setRhythm (0, "omniRhythm2");
        }
        else if (index == r2)
            setRhythm (0, "omniRhythm2");
        else if (r1 == 0)
            setRhythm (index);
        else
            setRhythm (index, "omniRhythm2");
        rhythms.repaint();
    }

    // Play / Stop. Tras un PANIC (botón, CC 120 o el agente) el ritmo elegido no suena: Play lo reanuda desde el principio.
    // Parar = los dos ritmos a Off, guardados aquí; arrancar = los guardados (como Play / Stop de la Drum Machine)
    bool rhythmPlays() const { return ! koni.isOmniRhythmStopped() && (currentRhythm() > 0 || currentRhythm2() > 0); }

    void startStop()
    {
        const auto chosen = currentRhythm() > 0 || currentRhythm2() > 0;
        if (chosen && koni.isOmniRhythmStopped())
            koni.resumeOmniRhythm();
        else if (chosen)
        {
            parked = { currentRhythm(), currentRhythm2() };
            setRhythm (0, "omniRhythm2");
            setRhythm (0);
        }
        else if (parked[0] > 0 || parked[1] > 0)
        {
            setRhythm (parked[0]);
            setRhythm (parked[1], "omniRhythm2");
        }
        timerCallback();
    }

    // Banco del OM-84: cambia la fila de ritmos; si suena uno, pasa al de la misma posición en la otra fila (supuesto: así
    // funciona un pulsador de banco; el manual no lo detalla)
    void toggleBank()
    {
        const auto position = positionIn (om84Bank (bank), currentRhythm());
        bank = 1 - bank;
        if (position >= 0)
            setRhythm (om84Bank (bank)[(size_t) position].index);
        rhythms.repaint();
    }

    // Columnas de botones (clase de altura de la raíz), en el orden del panel
    const std::vector<int>& columns() const
    {
        static const std::vector<int> om84 { 1, 8, 3, 10, 5, 0, 7, 2, 9, 4, 11, 6 };
        static const std::vector<int> om27 { 3, 10, 5, 0, 7, 2, 9, 4, 11 };
        return model == 0 ? om27 : om84;
    }

    // Tecla del botón (raíz pc, fila row) en el mapa del motor: octava row + 1 por debajo de Split (fila 0 = MAJOR, justo
    // bajo Split). Split >= 36: la fila 7TH empieza en Split - 36 >= 0
    int noteFor (int pc, int row) const
    {
        const auto base = split - 12 * (row + 1);
        return base + ((pc - base % 12) % 12 + 12) % 12;
    }

    // Clic en un botón: ese acorde solo (si ya era el único, lo suelta). Ctrl+clic (Cmd en macOS) en el OM-84: suma o quita
    // esa fila en su columna (hasta las tres: combinaciones, como pulsar varios botones de una columna en el aparato); en
    // otra columna, ese acorde solo. Con el modificador, cambiar de fila sin él no acumula botones por error. Los botones se
    // quedan pulsados hasta otro clic: con el ratón no se pueden mantener varios a la vez mientras se rasguea
    void click (int pc, int row, bool combine)
    {
        const auto idx = (size_t) (pc * 3 + row);
        const auto wasHeld = held[idx] >= 0;
        if (combine && model == 1)
        {
            for (size_t i = 0; i < held.size(); ++i)
                if ((int) i / 3 != pc)
                    release (i);
            if (wasHeld) release (idx);
            else         press (idx, noteFor (pc, row));
        }
        else
        {
            const auto heldCount = std::count_if (held.begin(), held.end(), [] (int n) { return n >= 0; });
            releaseAll(); // primero soltar: el acorde nuevo arranca la voz de acorde, como tras un silencio
            if (! (wasHeld && heldCount == 1))
                press (idx, noteFor (pc, row));
        }
        timerCallback();
    }

    void press (size_t idx, int note)
    {
        koni.keyboardState.noteOn (1, note, velocity);
        held[idx] = note;
    }

    void release (size_t idx)
    {
        if (held[idx] >= 0)
            koni.keyboardState.noteOff (1, held[idx], 0.0f);
        held[idx] = -1;
    }

    void releaseAll()
    {
        for (size_t i = 0; i < held.size(); ++i)
            release (i);
    }

    // Zona z de la placa: la tecla Split + z, pulsada y soltada (el motor la pulsa al recibirla; la nota no se sostiene)
    void strike (int z)
    {
        koni.keyboardState.noteOn (1, split + z, velocity);
        koni.keyboardState.noteOff (1, split + z, 0.0f);
        flash[(size_t) z] = 1.0f;
        plate.repaint();
    }

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        const auto m = juce::jlimit (0, 1, (int) apvts.getRawParameterValue ("omniModel")->load());
        const auto s = (int) apvts.getRawParameterValue ("omniSplit")->load();
        if (m != model || s != split)
        {
            releaseAll(); // las teclas de los botones cambian con Split; en el OM-27 hay columnas sin botón
            model = m;
            split = s;
            resized();
        }
        // Luces de los botones: la tecla de cada uno pulsada (por el panel, el teclado en pantalla o MIDI en cualquier canal)
        bool changed = false;
        for (int pc = 0; pc < 12; ++pc)
            for (int row = 0; row < 3; ++row)
            {
                const auto on = koni.keyboardState.isNoteOnForChannels (0xffff, noteFor (pc, row));
                if (lit[(size_t) (pc * 3 + row)] != on)
                {
                    lit[(size_t) (pc * 3 + row)] = on;
                    changed = true;
                }
            }
        if (changed)
            grid.repaint();
        // Destello de las zonas de la placa: cae a 1/e en ~0,1 s (factor 0,72 por tick de 33 ms)
        bool flashing = false;
        for (auto& f : flash)
            if (f > 0.01f)
            {
                f *= 0.72f;
                flashing = true;
            }
        if (flashing)
            plate.repaint();
        // Banco del OM-84: sigue al ritmo elegido (también si llega por el desplegable, un preset o la automatización)
        const auto current = currentRhythm();
        if (current != shownRhythm)
        {
            shownRhythm = current;
            if (positionIn (om84Bank (0), current) >= 0)      bank = 0;
            else if (positionIn (om84Bank (1), current) >= 0) bank = 1; // Off, Slow Rock, Foxtrot, User: el banco no cambia
            rhythms.repaint();
        }
        if (const auto current2 = currentRhythm2(); current2 != shownRhythm2)
        {
            shownRhythm2 = current2;
            rhythms.repaint();
        }
        if (const auto plays = rhythmPlays(); plays != shownPlays || playStop.getButtonText().isEmpty())
        {
            shownPlays = plays;
            playStop.setButtonText (plays ? "Stop" : "Play");
        }
    }

    // Perillas en celdas iguales, el dial según el alto disponible (hasta 64 px por la escala: 115 px con ui = 1,8)
    static void placeKnobs (juce::Rectangle<int> area, std::vector<std::unique_ptr<Knob>>& list, int n, float scale)
    {
        const auto dial = juce::jlimit (28, juce::roundToInt (64.0f * scale), area.getHeight() - 18 - 22 - 4);
        const auto w = area.getWidth() / n;
        for (auto& k : list)
        {
            k->maxDialPx = dial;
            k->setBounds (area.removeFromLeft (w));
        }
    }

    // Contorno de la carcasa: esquinas redondeadas a la izquierda y el extremo derecho en semiélipse (semicírculo cuando
    // endW = medio alto), con el centro en el borde izquierdo de la zona del altavoz
    juce::Path bodyShape (juce::Rectangle<float> r) const
    {
        constexpr float rad = 26.0f;
        const auto cx = r.getRight() - juce::jmin ((float) endW, 0.5f * r.getHeight());
        juce::Path p;
        p.startNewSubPath (r.getX() + rad, r.getY());
        p.lineTo (cx, r.getY());
        p.addCentredArc (cx, r.getCentreY(), r.getRight() - cx, 0.5f * r.getHeight(), 0.0f, 0.0f, juce::MathConstants<float>::pi, false);
        p.lineTo (r.getX() + rad, r.getBottom());
        p.quadraticTo (r.getX(), r.getBottom(), r.getX(), r.getBottom() - rad);
        p.lineTo (r.getX(), r.getY() + rad);
        p.quadraticTo (r.getX(), r.getY(), r.getX() + rad, r.getY());
        p.closeSubPath();
        return p;
    }

    // Perillas en filas de dos (la última, sola y centrada si n es impar), el dial según el alto de cada fila
    static void placeKnobRows (juce::Rectangle<int> area, std::vector<std::unique_ptr<Knob>>& list, int n, float scale)
    {
        const auto rows = (n + 1) / 2;
        const auto rowH = area.getHeight() / rows;
        for (int row = 0; row < rows; ++row)
        {
            auto line = area.removeFromTop (rowH);
            const auto inRow = juce::jmin (2, n - 2 * row);
            if (inRow == 1)
                line = line.withSizeKeepingCentre (line.getWidth() / 2, line.getHeight());
            const auto dial = juce::jlimit (28, juce::roundToInt (64.0f * scale), line.getHeight() - 18 - 22 - 4);
            const auto w = line.getWidth() / inRow;
            for (int k = 0; k < inRow; ++k)
            {
                auto& knob = list[(size_t) (2 * row + k)];
                knob->maxDialPx = dial;
                knob->setBounds (line.removeFromLeft (w));
            }
        }
    }

    // Altavoz en semicírculo, concéntrico con el extremo de la carcasa: OM-84 con ranuras verticales; OM-27 con agujeros en
    // retícula (fotos de los paneles)
    void paintGrille (juce::Graphics& g) const
    {
        if (grille.getWidth() < 30.0f)
            return;
        juce::Path shape;
        shape.startNewSubPath (grille.getX(), grille.getY());
        shape.addCentredArc (grille.getX(), grille.getCentreY(), grille.getWidth(), 0.5f * grille.getHeight(), 0.0f, 0.0f,
                             juce::MathConstants<float>::pi, false);
        shape.closeSubPath();
        g.saveState();
        g.reduceClipRegion (shape);
        if (model == 1)
        {
            g.setColour (juce::Colour (0xffd9d5cb));
            g.fillRect (grille);
            g.setColour (juce::Colour (0xffc4bfb3));
            for (auto x = grille.getX() + 3.0f; x < grille.getRight(); x += 6.0f)
                g.fillRect (x, grille.getY(), 3.0f, grille.getHeight());
        }
        else
        {
            g.setColour (juce::Colour (0xffcdc8bd));
            for (auto y = grille.getY() + 4.0f; y < grille.getBottom(); y += 7.0f)
                for (auto x = grille.getX() + 4.0f; x < grille.getRight(); x += 7.0f)
                    g.fillEllipse (x - 1.4f, y - 1.4f, 2.8f, 2.8f);
        }
        g.restoreState();
        g.setColour (juce::Colour (0xff9b9584));
        g.strokePath (shape, juce::PathStrokeType (1.2f));
    }

    struct Block { juce::Rectangle<float> area; juce::String title; bool dimmed; };

    static constexpr int pad = 14, leftW = 300, stripW = 74;
    float ui = 1.0f; // escala con el alto (resized)
    int endW = 200;  // ancho del extremo en semicírculo (resized)
    static constexpr float velocity = 100.0f / 127.0f; // velocidad 100, como las medidas de los presets
    const juce::Colour ink { 0xff1d2350 };              // serigrafía azul marino
    KoniSynthProcessor& koni;
    APVTS& apvts;
    int model = -1, split = 60, bank = 0, shownRhythm = -1, shownRhythm2 = -1;
    bool shownPlays = false;
    std::array<int, 2> parked {}; // ritmos parados con Stop (Play los devuelve)
    std::array<int, 36> held = [] { std::array<int, 36> a {}; a.fill (-1); return a; }(); // tecla pulsada por el panel, por pc × 3 + fila
    std::array<bool, 36> lit {};
    std::array<float, 13> flash {};
    std::vector<std::unique_ptr<Knob>> levels84, levels27, rhythmKnobs, extras;
    PanelSwitch autoBass84, autoBass27, memory, synchro; // pulsadores con LED; AUTO BASS con el rótulo de cada aparato
    ChordGrid grid;
    StrumPlate plate;
    RhythmButtons rhythms;
    SortableComboBox rhythmCombo, rhythm2Combo;
    juce::TextButton playStop;
    std::unique_ptr<APVTS::ComboBoxAttachment> rhythmAttachment, rhythm2Attachment;
    std::unique_ptr<ParamMenu> rhythmComboMenu, rhythmsMenu, rhythm2ComboMenu;
    std::vector<Block> blocks;
    juce::Rectangle<float> memoryBlock, logo, extrasCaption, plusMark, grille;
};
