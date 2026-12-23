// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (JUCE ya incluido). No es una cabecera independiente.
#pragma once

//==============================================================================
// UI: teclado del Stylophone, en lugar del piano cuando el motor es Stylophone. Se toca con el ratón como con el stylus:
// pulsar toca la placa, arrastrar pasa de placa en placa (con el clic de cada contacto, como el original), soltar levanta el
// stylus. 1968 y S-1: 12 naturales y 8 alteraciones encima (20 placas) desde la nota más grave del registro. Gen X-2: dos filas tipo piano (teclas
// blancas abajo, negras arriba; 25 notas desde C3 + OCTAVE) y la tira de expresión encima, que actúa como en el aparato
// (Filter/Osc desde el centro, LFO solo la mitad derecha; es el parámetro genxStripPos, con MIDI Learn en su menú
// contextual). Con Range = Full keyboard el MIDI toca todo el teclado; el pad muestra la ventana del registro. Las notas van al procesador por el MidiKeyboardState del teclado en pantalla.
//==============================================================================
// Tira de expresión del Gen X-2 (parámetro genxStripPos, -1 .. +1): arrastrar la mueve; al soltar vuelve al centro, como el
// dedo que se levanta. Clic derecho: MIDI Learn, Set value y Reset (ParamMenu), para tocarla con un fader o una rueda.
// Sin deshacer: es un gesto de interpretación, como el pad del Theremin
class ExpressionStrip : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit ExpressionStrip (APVTS& s)
        : attachment (*s.getParameter ("genxStripPos"), [this] (float v) { value = v; repaint(); }, nullptr),
          menu (s, "genxStripPos", *this)
    {
        attachment.sendInitialUpdate();
        setTooltip (s.getParameter ("genxStripPos")->getName (64) + ": drag along it; it springs back to the centre on release. Right-click: MIDI Learn.");
        setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        const auto r = getLocalBounds().toFloat().reduced (0.0f, 2.0f);
        g.setColour (juce::Colour (0xff0c0c0c));
        g.fillRect (r);
        g.setColour (juce::Colours::white.withAlpha (0.8f));
        for (auto x = r.getX() + 4.0f; x < r.getRight() - 3.0f; x += 4.5f)
            g.fillRect (x, r.getY() + 4.0f, 1.2f, r.getHeight() - 8.0f);
        g.setColour (juce::Colour (0xffe33b3b));
        g.fillRect (r.getCentreX() - 2.0f, (float) getLocalBounds().getY(), 4.0f, (float) getHeight());
        if (held || std::abs (value) > 0.001f) // posición del dedo (o del CC asignado)
        {
            g.setColour (juce::Colour (0xff42a2c8));
            g.fillEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre ({ r.getCentreX() + value * 0.5f * r.getWidth(), r.getCentreY() }));
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
            return; // menú contextual (ParamMenu)
        held = true;
        attachment.beginGesture();
        set (e);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (held)
            set (e);
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (! held)
            return;
        held = false;
        attachment.setValueAsPartOfGesture (0.0f); // sin el dedo, la tira vuelve al centro
        attachment.endGesture();
    }

private:
    void set (const juce::MouseEvent& e)
    {
        const auto w = (float) getWidth();
        attachment.setValueAsPartOfGesture (juce::jlimit (-1.0f, 1.0f, (e.position.x - 0.5f * w) / (0.5f * w)));
    }

    juce::ParameterAttachment attachment;
    ParamMenu menu;
    float value = 0.0f;
    bool held = false;
};

//==============================================================================
class StylophonePad : public juce::Component, private juce::Timer
{
public:
    explicit StylophonePad (KoniSynthProcessor& p) : koni (p), strip (p.apvts)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        addChildComponent (strip);
        startTimerHz (15);
    }

    ~StylophonePad() override { release(); }

    void resized() override { strip.setBounds (stripArea().toNearestInt()); }

    // Dentro del panel del motor (StylophonePanel) el cuerpo lo pinta el panel: una sola pieza, sin costura de degradado
    bool drawBody = true;

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        const auto r = getLocalBounds().toFloat();
        const auto g2 = genx;
        // Cuerpo del aparato: negro (1968, S-1) o azul marino (Gen X-2)
        if (drawBody)
        {
            if (g2) g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2b3a73), 0.0f, r.getY(), juce::Colour (0xff1d2853), 0.0f, r.getBottom(), false));
            else    g.setColour (juce::Colour (0xff1a1a1a));
            g.fillRoundedRectangle (r, 6.0f);
        }
        // Ranura del stylus con el stylus dentro (decorado, como en los tres aparatos)
        const auto slot = slotArea();
        g.setColour (g2 ? juce::Colour (0xff18214a) : juce::Colour (0xff0c0c0c));
        g.fillRoundedRectangle (slot, 3.0f);
        g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 11.0f, juce::Font::plain)).withExtraKerningFactor (0.2f));
        g.setColour (g2 ? juce::Colour (0xffaab0c8) : juce::Colour (0xff8a8a8a));
        g.drawText (juce::String::fromUTF8 ("STYLUS \xe2\x96\xb7"), slot.withTrimmedLeft (12.0f), juce::Justification::centredLeft, false);
        const auto rod = juce::Rectangle<float> (slot.getX() + 110.0f, slot.getCentreY() - 4.0f, juce::jmax (0.0f, slot.getWidth() * 0.55f), 8.0f);
        g.setColour (juce::Colour (0xff222222));
        g.fillRoundedRectangle (rod, 4.0f);
        juce::Path tip;
        tip.addTriangle (rod.getX(), rod.getCentreY(), rod.getX() + 14.0f, rod.getY(), rod.getX() + 14.0f, rod.getBottom());
        g.setColour (juce::Colour (0xffc9a24a));
        g.fillPath (tip);
        if (g2)
        {
            // Modo de la tira (la tira es un componente: ExpressionStrip), en el rótulo de debajo
            static const char* modes[3] = { "STRIP: FILTER (wah)", "STRIP: OSC (pitch)", "STRIP: LFO (vibrato, right half)" };
            const auto s = stripArea();
            g.setFont (juce::FontOptions (10.5f));
            g.setColour (juce::Colour (0xffaab0c8));
            g.drawText (modes[juce::jlimit (0, 2, stripMode)], s.translated (0.0f, s.getHeight() + 1.0f).withHeight (13.0f),
                        juce::Justification::centredLeft, false);
        }
        // Placa blanca serigrafiada con las teclas (numeradas en el S-1, como el aparato; en el 1968 y el Gen X-2, la nota).
        // Primero las naturales y encima las alteraciones, que las tapan por arriba como en el aparato
        g.setColour (juce::Colour (0xffefefef));
        g.fillRect (plateArea());
        g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 11.0f, juce::Font::plain)));
        const auto list = keys();
        for (const auto sharpPass : { false, true })
            for (const auto& k : list)
            {
                if (k.sharp != sharpPass)
                    continue;
                const auto active = k.note >= 0 && k.note == touchedNote;
                auto top = active ? juce::Colour (0xfff2eee4) : juce::Colour (0xffd9d3c4);
                auto bottom = active ? juce::Colour (0xffcfc6b0) : juce::Colour (0xffa89f8c);
                if (k.filler) { top = juce::Colour (0xff4a4740); bottom = juce::Colour (0xff2e2c28); }
                const auto shape = keyShape (k);
                g.setGradientFill (juce::ColourGradient (top, 0.0f, k.area.getY(), bottom, 0.0f, k.area.getBottom(), false));
                g.fillPath (shape);
                g.setColour (juce::Colour (0xff6f6a60));
                g.strokePath (shape, juce::PathStrokeType (1.0f));
                g.setColour (juce::Colour (0xff222222));
                if (k.sharp)
                    g.drawText (k.label, k.area.withHeight (13.0f).translated (0.0f, -14.0f), juce::Justification::centred, false);
                else
                    g.drawText (k.label, k.area.withY (k.area.getBottom() + 1.0f).withHeight (13.0f), juce::Justification::centred, false);
            }
    }

    void mouseDown (const juce::MouseEvent& e) override { touch (e.position); }
    void mouseDrag (const juce::MouseEvent& e) override { touch (e.position); }
    void mouseUp (const juce::MouseEvent&) override { release(); }

private:
    // filler: bloque oscuro en la fila de arriba donde no hay alteración (B-C, E-F), solo en el 1968; no suena (note -1)
    struct Key { int note; juce::Rectangle<float> area; juce::String label; bool sharp = false; bool filler = false; };

    // Alteración: punta abajo (cantos achaflanados), como las placas del S-1 y del Gen X-2; natural: rectángulo
    static juce::Path keyShape (const Key& k)
    {
        juce::Path shape;
        const auto a = k.area;
        if (! k.sharp)
        {
            shape.addRectangle (a);
            return shape;
        }
        const auto cut = juce::jmin (a.getHeight() * 0.35f, a.getWidth() * 0.22f);
        shape.startNewSubPath (a.getX(), a.getY());
        shape.lineTo (a.getRight(), a.getY());
        shape.lineTo (a.getRight(), a.getBottom() - cut);
        shape.lineTo (a.getRight() - cut, a.getBottom());
        shape.lineTo (a.getX() + cut, a.getBottom());
        shape.lineTo (a.getX(), a.getBottom() - cut);
        shape.closeSubPath();
        return shape;
    }

    juce::Rectangle<float> slotArea() const { return getLocalBounds().toFloat().reduced (10.0f, 6.0f).removeFromTop (22.0f); }
    juce::Rectangle<float> stripArea() const
    {
        return getLocalBounds().toFloat().reduced (10.0f, 0.0f).withTrimmedTop (6.0f + 22.0f + 6.0f).withHeight (24.0f).reduced (60.0f, 0.0f);
    }
    // Placa blanca: bajo la ranura (y la tira del Gen X-2 con su rótulo)
    juce::Rectangle<float> plateArea() const
    {
        auto a = getLocalBounds().toFloat().reduced (10.0f, 6.0f).withTrimmedTop (22.0f + 6.0f);
        if (genx) a.removeFromTop (24.0f + 16.0f);
        return a;
    }

    // Placas visibles según el modelo, dentro de la placa blanca (con sitio arriba y abajo para la serigrafía). En los tres
    // modelos las naturales ocupan todo el alto y cada alteración tapa su mitad de arriba (55 %), centrada entre sus dos
    // naturales y del ancho de una, como en las fotos de User/Stylophone/Panel
    std::vector<Key> keys() const
    {
        std::vector<Key> list;
        auto area = plateArea().reduced (16.0f, 16.0f);
        const auto sharpH = area.getHeight() * 0.55f;
        const auto sharpRect = [&area, sharpH] (float x, float w) { return juce::Rectangle<float> (x + 1.0f, area.getY(), w - 2.0f, sharpH); };
        if (! genx)
        {
            // 1968 y S-1: 12 naturales La-Mi y las 8 alteraciones encima, a caballo entre sus naturales (foto del S-1,
            // User/Stylophone/Panel). Del 1968 no hay fuente que dé otra disposición (Horniman 2012.136: "a strip of metal
            // engraved with key shapes and note names"), así que se supone la misma. Serigrafía: el S-1, numerado 1-12 y
            // 1.5, 3.5, 4.5, 6.5, 7.5, 8.5, 10.5, 11.5 (foto); el 1968, con el nombre de la nota (Horniman)
            const auto numbered = shownModel == 1;
            const auto name = [] (int note) { return juce::MidiMessage::getMidiNoteName (note, true, true, 4); };
            static const int naturals[12] = { 0, 2, 3, 5, 7, 8, 10, 12, 14, 15, 17, 19 }; // semitonos desde La
            const auto w = area.getWidth() / 12.0f;
            for (int i = 0; i < 12; ++i)
            {
                const auto note = lowNote + naturals[i];
                list.push_back ({ note, juce::Rectangle<float> (area.getX() + i * w, area.getY(), w, area.getHeight()),
                                  numbered ? juce::String (i + 1) : name (note) });
                if (i < 11 && naturals[i + 1] - naturals[i] == 2) // alteración entre esta natural y la siguiente
                    list.push_back ({ note + 1, sharpRect (area.getX() + (i + 0.5f) * w, w),
                                      numbered ? juce::String (i + 1) + ".5" : name (note + 1), true });
                else if (i < 11 && ! numbered) // 1968, sin alteración (B-C, E-F): bloque oscuro que no suena (el S-1 no lo tiene: foto)
                    list.push_back ({ -1, sharpRect (area.getX() + (i + 0.5f) * w, w), {}, true, true });
            }
            return list;
        }
        // Gen X-2: 15 teclas blancas (C..C, dos octavas) y las 10 negras encima, centradas entre sus blancas
        static const int whiteSteps[7] = { 0, 2, 4, 5, 7, 9, 11 };
        const auto w = area.getWidth() / 15.0f;
        for (int i = 0; i < 15; ++i)
        {
            const auto note = lowNote + 12 * (i / 7) + whiteSteps[i % 7];
            list.push_back ({ note, juce::Rectangle<float> (area.getX() + i * w, area.getY(), w, area.getHeight()),
                              juce::MidiMessage::getMidiNoteName (note, true, true, 4) });
            const auto degree = i % 7;
            if (i < 14 && degree != 2 && degree != 6) // E-F y B-C no tienen negra
                list.push_back ({ note + 1, sharpRect (area.getX() + (i + 0.5f) * w, w), {}, true });
        }
        return list;
    }

    // Nota bajo el stylus: primero las alteraciones (están encima), luego las naturales
    int noteAt (juce::Point<float> pos) const
    {
        const auto list = keys();
        for (const auto sharpPass : { true, false })
            for (const auto& k : list)
                if (k.note >= 0 && k.sharp == sharpPass && (k.sharp ? keyShape (k).contains (pos) : k.area.expanded (1.5f, 0.0f).contains (pos)))
                    return k.note;
        return -1;
    }

    void touch (juce::Point<float> pos)
    {
        const auto note = noteAt (pos);
        if (note == touchedNote || note < 0) return; // entre placas: el stylus sigue en la última
        if (touchedNote >= 0) koni.keyboardState.noteOff (1, touchedNote, 0.0f);
        touchedNote = note;
        koni.keyboardState.noteOn (1, note, 0.8f);
        repaint();
    }

    void release()
    {
        if (touchedNote >= 0) koni.keyboardState.noteOff (1, touchedNote, 0.0f);
        touchedNote = -1;
        repaint();
    }

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        auto& s = koni.apvts;
        const auto model = juce::jlimit (0, 2, (int) s.getRawParameterValue ("styloModel")->load()); // 0 1968, 1 S-1, 2 Gen X-2
        const auto g = model == 2;
        const auto reg = juce::jlimit (0, 2, (int) s.getRawParameterValue ("styloRegister")->load());
        const auto low = g ? 48 + 12 * juce::jlimit (-1, 1, (int) s.getRawParameterValue ("genxOctave")->load())
                           : 45 + 12 * (reg == 2) - 12 * (reg == 1);
        const auto mode = (int) s.getRawParameterValue ("genxStrip")->load();
        if (g != genx || model != shownModel || low != lowNote || mode != stripMode)
        {
            if (low != lowNote) release();
            genx = g; shownModel = model; lowNote = low; stripMode = mode;
            strip.setVisible (genx);
            repaint();
        }
    }

    KoniSynthProcessor& koni;
    ExpressionStrip strip;
    bool genx = false;
    int shownModel = 0; // 0 1968, 1 S-1, 2 Gen X-2
    int lowNote = 45, stripMode = 1, touchedNote = -1;
};