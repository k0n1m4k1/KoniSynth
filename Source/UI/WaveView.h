// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Display de onda del Synth, a la izquierda de las pestañas de fuentes. Dibuja la fuente de la pestaña elegida con las
// funciones del propio motor (oscillator y TriShape de Dsp/OscillatorCore.h, el resumen de la wavetable y del sample del
// procesador) y lleva asas sobre la traza que mueven parámetros: PW, Tri Sym, Tri Round, WT Position, Sample Start / Length /
// Loop, String Pick / Pickup. Cada asa es un componente con tooltip, menú de parámetro (MIDI Learn, Set value, Reset),
// doble clic = valor por defecto y gesto de automatización. Las perillas siguen en sus secciones: el display no sustituye
// ningún control (Tests/test_ui_reach.py). Vistas: una por fuente, en el orden de las pestañas, y MIX
// Se incluye desde KoniSynth.cpp (mismo TU), tras UI/SourceTabs.h.
#pragma once

// Render de Math Models con los ajustes actuales: el mismo que Formula... (KoniSynthProcessor::renderMathPreview, Do4,
// velocidad 100, MathModelPanel). Duraciones como allí: E-Bow, 1,5 s con la tecla pulsada; Banded con arco, 2 s con la tecla
// soltada a 1,5 s; los demás, 0,7 s soltada a 0,5 s. Detalle desde 0,1 s (E-Bow y Banded con arco: 1,2 s). update recalcula
// solo si cambia la clave (modelo, sus parámetros y la receta Modal) y dice si lo ha hecho. Hilo de mensajes (el render usa
// la voz de vista previa del procesador)
class MathPreviewCache
{
public:
    static constexpr double note = 261.625565; // Do4
    std::vector<float> wave;
    double seconds = 0.7, gate = 0.5, detail = 0.1;
    float peak = 1.0e-9f;
    int model = -1; // índice de stringExcite menos None (-1 = None)

    bool update (KoniSynthProcessor& koni)
    {
        const auto value = [&koni] (const char* id) { return koni.apvts.getRawParameterValue (id)->load(); };
        const auto m = (int) value ("stringExcite") - 1;
        juce::String k (m);
        for (const auto* id : { "stringDecay", "stringBright", "stringPick", "stringDamping", "stringPickup", "stringBowPressure",
                                "stringHammerFelt", "stringEbowDrive", "stringBuzz", "stringHarmonic", "stringStiff", "stringTension",
                                "reedEmbouchure", "reedNoise", "fluteJet", "fluteNoise", "brassLip", "brassSlide", "bandedShape",
                                "bandedExcite", "shakerType", "shakerObjects", "shakerShake", "shakerTone", "malletHardness",
                                "malletMass", "malletDamp" })
            k << ' ' << value (id);
        if (m == 5 || m == 11)
            k << ' ' << koni.getModalRecipe();
        if (k == key)
            return false;
        key = k;
        model = m;
        wave.clear();
        peak = 1.0e-9f;
        if (m < 0) // None: sin modelo, nada que calcular
            return true;
        const auto ebow = m == 4, bowedBanded = m == 9 && value ("bandedExcite") > 0.5f;
        seconds = ebow ? 1.5 : bowedBanded ? 2.0 : 0.7;
        gate = ebow ? seconds : bowedBanded ? 1.5 : 0.5;
        detail = ebow || bowedBanded ? 1.2 : 0.1;
        const auto rate = KoniSynthProcessor::mathPreviewRate;
        wave.assign ((size_t) std::round (seconds * rate), 0.0f);
        koni.renderMathPreview (wave, note, 100.0f / 127.0f, (int) std::round (gate * rate));
        for (auto v : wave)
            peak = juce::jmax (peak, std::abs (v));
        return true;
    }

private:
    juce::String key { "-" };
};

class WaveView : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    enum View { osc1, wavetable, sample, string, osc2, osc3, noise, mix, numViews };

    explicit WaveView (KoniSynthProcessor& p) : koni (p), s (p.apvts)
    {
        setTooltip ("The selected source, drawn with the engine's own waveform. Drag the markers on the trace (right-click: "
                    "MIDI Learn, Set value, Reset); the knobs stay in the sections. The labels on top choose the view; double-click "
                    "MIX to pin it (the final wave stays on screen while you switch tabs), double-click again to release it.");
        // Asas: parámetro, forma y vista en la que aparecen
        addHandle ("pulseWidth", Handle::circle);
        addHandle ("osc1TriSym", Handle::circle);
        addHandle ("osc1TriRound", Handle::diamond);
        addHandle ("osc2TriSym", Handle::circle);
        addHandle ("osc2TriRound", Handle::diamond);
        addHandle ("osc3TriSym", Handle::circle);
        addHandle ("osc3TriRound", Handle::diamond);
        addHandle ("wtPosition", Handle::circle);
        addHandle ("osc2WtPosition", Handle::circle);
        addHandle ("osc3WtPosition", Handle::circle);
        addHandle ("sampleStart", Handle::bar);
        addHandle ("sampleLength", Handle::bar);
        addHandle ("sampleLoop", Handle::button);
        addHandle ("stringPick", Handle::circle);
        addHandle ("stringPickup", Handle::bar);
        addHandle ("stringDecay", Handle::level);
        // Más mandos sobre la traza: nivel de cada fuente (borde izquierdo, arrastre vertical), Spread del unísono (el punto
        // de la derecha), profundidad de PWM (borde de la banda) y el semitono de Osc 2 / Osc 3 (fin del primer ciclo)
        for (const auto* id : { "osc1Level", "wtLevel", "sampleLevel", "stringLevel", "osc2Level", "subLevel", "noiseLevel",
                                "osc2WtLevel", "osc3WtLevel" })
            addHandle (id, Handle::level);
        addHandle ("unisonSpread", Handle::bar);
        addHandle ("pwmDepth", Handle::bar);
        addHandle ("osc2Semi", Handle::bar);
        addHandle ("osc3Semi", Handle::bar);
        startTimerHz (20);
    }

    ~WaveView() override { koni.liveEngineWanted.store (false); }

    // El editor sincroniza la vista con las pestañas: la pestaña elegida cambia la vista y una etiqueta de la vista elige
    // la pestaña (onViewPicked)
    std::function<void (int view)> onViewPicked;
    void setView (int v)
    {
        if (v == view || (mixPinned && v != mix)) return; // MIX fijado: las pestañas y la tira de señal no cambian la vista
        view = v;
        sampleWidth = -1; // el resumen del sample se pide de nuevo para la vista que lo use
        resized(); // asas y traza tras el filtro
        repaint();
    }
    int currentView() const { return view; }

    void paint (juce::Graphics& g) override
    {
        const auto accent = Skin::accent();
        // Etiquetas de vista y, tras MIX, los interruptores POST FILTER y LIVE, y el punto de captura de LIVE
        for (int v = 0; v <= liveChip + 1; ++v)
        {
            const auto r = chipBounds (v).toFloat();
            const auto on = v == numViews ? showPost && ! live : v == liveChip ? live : v == liveChip + 1 ? live : v == view && ! live;
            g.setColour (on ? accent : accent.withAlpha (0.35f));
            if (on) g.fillRoundedRectangle (r, 0.0f);
            else    g.drawRoundedRectangle (r.reduced (0.5f), 0.0f, 1.0f);
            g.setColour (on ? juce::Colours::black : Skin::white().withAlpha (0.8f));
            g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain));
            if (v == mix && mixPinned)
            {
                // Fijado: punto de chincheta a la derecha y el rótulo desplazado para dejarle sitio
                g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ r.getRight() - 6.0f, r.getCentreY() }));
                g.drawText (viewName (v), r.withTrimmedRight (8.0f), juce::Justification::centred);
            }
            else
                g.drawText (v == liveChip + 1 ? juce::String (liveOutput ? "OUTPUT" : "ENGINE") : juce::String (viewName (v)), r,
                            juce::Justification::centred);
        }

        // Pantalla: fondo, retícula y la vista
        const auto screen = plot().toFloat();
        const Skin::ScreenScope screenScope; // pantalla: colores oscuros también en el skin claro
        Skin::screen (g, screen);
        g.saveState();
        g.reduceClipRegion (screen.toNearestInt());
        grid (g, screen);
        if (live)
        {
            paintLive (g, screen);
            g.restoreState();
            Skin::glass (g, screen, 8.0f);
            return;
        }
        switch (view)
        {
            case osc1: case osc2: case osc3: paintOsc (g, screen); break;
            case wavetable: paintTable (g, screen, "wtPosition", KoniSynthProcessor::wtMain); break;
            case sample: paintSample (g, screen); break;
            case string: paintString (g, screen); break;
            case noise: paintNoise (g, screen); break;
            default: paintMix (g, screen); break;
        }
        paintPost (g);
        readout (g, screen);
        g.restoreState();
        Skin::glass (g, screen, 8.0f);
    }

    void resized() override { placeHandles(); updatePost(); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (chipBounds (liveChip).contains (e.getPosition()) || chipBounds (liveChip + 1).contains (e.getPosition()))
        {
            // LIVE: encender / apagar; la pastilla del punto alterna ENGINE / OUTPUT (y enciende LIVE)
            if (chipBounds (liveChip + 1).contains (e.getPosition()))
            {
                liveOutput = live ? ! liveOutput : liveOutput;
                live = true;
            }
            else
                live = ! live;
            koni.liveEngineWanted.store (live && ! liveOutput);
            startTimerHz (live ? 30 : 20);
            placeHandles();
            repaint();
            return;
        }
        if (chipBounds (numViews).contains (e.getPosition()))
        {
            showPost = ! showPost;
            updatePost();
            repaint();
            return;
        }
        for (int v = 0; v < numViews; ++v)
            if (chipBounds (v).contains (e.getPosition()))
            {
                if (live) // elegir una vista vuelve a la simulación
                {
                    live = false;
                    koni.liveEngineWanted.store (false);
                    startTimerHz (20);
                }
                if (v != mix) mixPinned = false; // elegir otra vista aquí mismo suelta MIX
                setView (v);
                if (onViewPicked) onViewPicked (v);
                return;
            }
    }

    // Doble clic en MIX: la fija (o la suelta). Fijada, se sigue viendo la onda final mientras se cambian pestañas y bloques.
    // Solo para la sesión de la ventana: no es un parámetro ni un ajuste
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        if (! chipBounds (mix).contains (e.getPosition()))
            return;
        mixPinned = ! mixPinned;
        setView (mix);
        repaint();
    }

private:
    //==========================================================================
    // Asa: arrastre según la vista (la conversión posición -> valor la hace el WaveView), tooltip y menú del parámetro
    struct Handle : juce::Component, juce::SettableTooltipClient
    {
        enum Shape { circle, diamond, bar, button, level }; // bar: arrastre horizontal; level: vertical
        Handle (WaveView& o, const juce::String& id, Shape sh) : owner (o), paramId (id), shape (sh), param (o.s.getParameter (id))
        {
            setTooltip (paramTooltip (o.s, id) + "\nDrag on the display; right-click: MIDI Learn, Set value, Reset.");
            setMouseCursor (sh == bar ? juce::MouseCursor::LeftRightResizeCursor : sh == level ? juce::MouseCursor::UpDownResizeCursor
                          : sh == button ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::DraggingHandCursor);
            menu = std::make_unique<ParamMenu> (o.s, id, *this);
            setViewportIgnoreDragFlag (true); // arrastrar el asa no desplaza el panel
        }

        void paint (juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat().reduced (2.0f);
            const auto accent = Skin::accent();
            const auto c = r.getCentre();
            if (shape == button)
            {
                const auto on = param->getValue() > 0.5f;
                g.setColour (on ? accent : juce::Colours::black.withAlpha (0.7f));
                g.fillRoundedRectangle (r, 0.0f);
                g.setColour (on ? juce::Colours::black : accent);
                g.drawRoundedRectangle (r, 0.0f, 1.2f);
                g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::bold));
                g.drawText ("LOOP", r, juce::Justification::centred);
                return;
            }
            juce::Path p;
            if (shape == circle) p.addEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre (c));
            else if (shape == diamond)
            {
                p.startNewSubPath (c.x, c.y - 7.0f); p.lineTo (c.x + 7.0f, c.y); p.lineTo (c.x, c.y + 7.0f); p.lineTo (c.x - 7.0f, c.y);
                p.closeSubPath();
            }
            else if (shape == level) p.addRoundedRectangle (juce::Rectangle<float> (18.0f, 10.0f).withCentre (c), 0.0f);
            else p.addRoundedRectangle (juce::Rectangle<float> (10.0f, 18.0f).withCentre (c), 0.0f);
            g.setColour (juce::Colours::black.withAlpha (0.8f));
            g.fillPath (p);
            g.setColour (dragging || isMouseOver() ? accent.brighter (0.4f) : accent);
            g.strokePath (p, juce::PathStrokeType (2.0f));
        }

        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }

        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu()) return; // menú del parámetro (ParamMenu)
            if (shape == button)
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (param->getValue() > 0.5f ? 0.0f : 1.0f);
                param->endChangeGesture();
                return;
            }
            dragging = true;
            param->beginChangeGesture();
            drag (e);
        }
        void mouseDrag (const juce::MouseEvent& e) override { if (dragging) drag (e); }
        void mouseUp (const juce::MouseEvent&) override
        {
            if (! dragging) return;
            dragging = false;
            param->endChangeGesture();
            repaint();
        }
        void mouseDoubleClick (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu() || shape == button) return;
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->getDefaultValue());
            param->endChangeGesture();
        }

        void drag (const juce::MouseEvent& e)
        {
            const auto at = e.getEventRelativeTo (&owner).position;
            const auto v = owner.valueAt (paramId, at);
            if (v >= 0.0f)
                param->setValueNotifyingHost (param->convertTo0to1 (v));
        }

        WaveView& owner;
        const juce::String paramId;
        const Shape shape;
        juce::RangedAudioParameter* param;
        std::unique_ptr<ParamMenu> menu;
        bool dragging = false;
    };

    void addHandle (const char* id, Handle::Shape shape)
    {
        auto& h = handles.emplace_back (std::make_unique<Handle> (*this, id, shape));
        addChildComponent (*h);
    }

    Handle* handle (const juce::String& id)
    {
        for (auto& h : handles)
            if (h->paramId == id) return h.get();
        return nullptr;
    }

    float value (const char* id) const { return s.getRawParameterValue (id)->load(); }
    int choice (const char* id) const { return (int) value (id); }

    //==========================================================================
    // Geometría
    static constexpr int chipH = 18, chipGap = 3;
    static const char* viewName (int v)
    {
        static const char* names[] = { "OSC 1", "WT", "SMP", "MATH", "OSC 2", "OSC 3", "NOISE", "MIX", "POST FILTER", "LIVE", "" };
        return names[v];
    }
    static constexpr int liveChip = numViews + 1; // tras POST FILTER (numViews): LIVE y, después, su punto (ENGINE / OUTPUT)
    juce::Rectangle<int> chipBounds (int v) const // v = numViews: el interruptor POST FILTER; liveChip, LIVE; liveChip + 1, el punto
    {
        static const int widths[] = { 46, 30, 36, 42, 46, 46, 50, 36, 90, 40, 60 }; // MATH: Math Models
        int x = 0;
        for (int i = 0; i < v; ++i) x += widths[i] + chipGap + (i == 3 || i == 6 ? 6 : i == 7 || i == 8 ? 14 : 0); // grupos A, B, MIX, POST y LIVE
        return { x, 0, widths[v], chipH };
    }

    //==========================================================================
    // LIVE: el audio real, animado (30 Hz), del punto ENGINE (salida del motor, antes del vocoder y los efectos) o OUTPUT
    // (salida del plugin; KoniSynthProcessor::readLive). Encuadre: dos ciclos de la nota más grave que suena (las que
    // llegan por MIDI y el teclado en pantalla, keyboardState), afinación de 12-TET; sin nota, la última. Disparo: el paso
    // por cero ascendente más reciente que deja ver los dos ciclos enteros, para que la onda no tiemble. Escala: el pico del
    // trozo con caída lenta (1,5 dB por cuadro), con el pico en dBFS en la lectura
    void paintLive (juce::Graphics& g, juce::Rectangle<float> screen)
    {
        for (int n = 0; n < 128; ++n)
            if (koni.keyboardState.isNoteOnForChannels (0xffff, n))
            {
                liveFreq = 440.0 * std::exp2 ((n - 69) / 12.0);
                liveNote = n;
                break;
            }
        const auto sr = koni.getSampleRate() > 0.0 ? koni.getSampleRate() : 48000.0;
        const auto period = juce::jlimit (8.0, 1800.0, sr / liveFreq);
        const auto window = juce::jlimit (16, 3600, juce::roundToInt (2.0 * period));
        const auto total = juce::jmin (KoniSynthProcessor::scopeSize - 1, window + juce::roundToInt (period) + 4);
        liveBuf.resize ((size_t) total);
        koni.readLive (liveOutput, liveBuf.data(), total);
        // Disparo: el paso por cero ascendente más reciente que deja window muestras después
        auto start = total - window;
        for (int i = total - window; i > 0 && i > total - window - juce::roundToInt (period) - 2; --i)
            if (liveBuf[(size_t) i - 1] < 0.0f && liveBuf[(size_t) i] >= 0.0f) { start = i; break; }
        float peak = 0.0f;
        for (int i = start; i < start + window && i < total; ++i)
            peak = juce::jmax (peak, std::abs (liveBuf[(size_t) i]));
        livePeak = juce::jmax (peak, livePeak * 0.84f); // 1,5 dB por cuadro
        const auto r = inner();
        const auto scale = livePeak > 1.0e-5f ? 0.92f / livePeak : 0.0f;
        juce::Path path;
        for (int i = 0; i < window && start + i < total; ++i)
        {
            const auto x = r.getX() + r.getWidth() * (float) i / (float) (window - 1);
            const auto y = r.getCentreY() - liveBuf[(size_t) (start + i)] * scale * r.getHeight() * 0.5f;
            if (i == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
        }
        strokeTrace (g, path, 1.0f);
        // Lectura: punto, nota y pico
        const auto noteName = juce::MidiMessage::getMidiNoteName (liveNote, true, true, 4);
        const auto peakDb = livePeak > 1.0e-5f ? juce::String (juce::Decibels::gainToDecibels (livePeak), 1) + " dBFS" : juce::String ("silence");
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain));
        g.setColour (Skin::white().withAlpha (0.85f));
        g.drawText (juce::String ("LIVE ") + (liveOutput ? "OUTPUT" : "ENGINE") + " | " + noteName + " " + juce::String (liveFreq, 1)
                        + " Hz, 2 cycles | PEAK " + peakDb,
                    screen.reduced (10.0f, 6.0f).removeFromTop (14.0f), juce::Justification::topRight);
    }
    juce::Rectangle<int> plot() const { return getLocalBounds().withTrimmedTop (chipH + 5); }
    juce::Rectangle<float> inner() const { return plot().toFloat().reduced (14.0f, 16.0f); }

    // Onda de cada oscilador: código de forma del motor, ancho de pulso, triángulo, nivel y relación de frecuencia con Osc 1
    struct OscSpec { int wave; float pw; TriShape tri; float level; double ratio; const char *symId, *roundId; float sign = 1.0f; }; // sign: Saw Down
    OscSpec spec (int v) const
    {
        OscSpec o {};
        if (v == osc2)
        {
            o.wave = osc2WaveFromChoice (choice ("osc2Wave")); // códigos del motor (mezclas 6..11)
            o.sign = waveSign (choice ("osc2Wave"));
            o.pw = value ("pulseWidth");
            o.tri.set (value ("osc2TriSym"), value ("osc2TriRound"));
            o.level = value ("osc2Level");
            o.ratio = std::exp2 ((double) value ("osc2Octave") + ((double) value ("osc2Semi") + (double) value ("osc2Fine") / 100.0) / 12.0);
            o.symId = "osc2TriSym"; o.roundId = "osc2TriRound";
        }
        else if (v == osc3)
        {
            o.wave = osc2WaveFromChoice (choice ("osc3Wave")); // mismos códigos que Osc 2
            o.sign = waveSign (choice ("osc3Wave"));
            o.pw = 0.5f; // la cuadrada de Osc 3 va siempre al 50 % (Synth.h)
            o.tri.set (value ("osc3TriSym"), value ("osc3TriRound"));
            o.level = value ("subLevel");
            o.ratio = std::exp2 ((double) value ("osc3Octave")) * std::exp2 (((double) value ("osc3Semi") + (double) value ("osc3Fine") / 100.0) / 12.0);
            o.symId = "osc3TriSym"; o.roundId = "osc3TriRound";
        }
        else
        {
            o.wave = waveFromChoice (choice ("wave"));
            o.sign = waveSign (choice ("wave"));
            o.pw = value ("pulseWidth");
            o.tri.set (value ("osc1TriSym"), value ("osc1TriRound"));
            o.level = value ("osc1Level");
            o.ratio = 1.0;
            o.symId = "osc1TriSym"; o.roundId = "osc1TriRound";
        }
        return o;
    }
    // Miembro de la familia de Osc 2 / Osc 3 que muestra su vista: el oscilador si tiene nivel (o si nadie lo tiene); si no, su
    // Wavetable o, si tampoco, su Sample. 0 oscilador, 1 Wavetable, 2 Sample
    int familyShown (int v) const
    {
        if (v != osc2 && v != osc3) return 0;
        const auto two = v == osc2;
        if (value (two ? "osc2Level" : "subLevel") > 0.0f) return 0;
        if (value (two ? "osc2WtLevel" : "osc3WtLevel") > 0.0f) return 1;
        return value (two ? "osc2SampleLevel" : "osc3SampleLevel") > 0.0f ? 2 : 0;
    }

    static float sampleOsc (const OscSpec& o, double t) // t: fase en [0, 1)
    {
        const auto x = o.sign * oscillator (o.wave, t, 0.0, o.pw, false);
        return o.tri.active && o.wave == triangle ? o.tri (x) : x;
    }

    // Dos ciclos de Osc 1 a lo ancho; amplitud a ±0,42 del alto (el triángulo con Sym llega a +1,15)
    static constexpr double cycles = 2.0;
    float yOf (const juce::Rectangle<float>& r, float v) const { return r.getCentreY() - v * r.getHeight() * 0.42f; }

    //==========================================================================
    // Vistas
    void grid (juce::Graphics& g, juce::Rectangle<float> r)
    {
        const auto trace = Skin::trace();
        for (int i = 1; i < 8; ++i)
        {
            g.setColour (trace.withAlpha (i == 4 ? 0.20f : 0.08f));
            g.drawVerticalLine (juce::roundToInt (r.getX() + r.getWidth() * (float) i / 8.0f), r.getY(), r.getBottom());
        }
        for (int i = 1; i < 6; ++i)
        {
            g.setColour (trace.withAlpha (i == 3 ? 0.20f : 0.08f));
            g.drawHorizontalLine (juce::roundToInt (r.getY() + r.getHeight() * (float) i / 6.0f), r.getX(), r.getRight());
        }
    }

    static void strokeTrace (juce::Graphics& g, const juce::Path& p, float alpha = 1.0f)
    {
        const auto trace = Skin::trace();
        g.setColour (trace.withAlpha (0.18f * alpha));
        g.strokePath (p, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); // halo del fósforo
        g.setColour (trace.withAlpha (alpha));
        g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void paintOsc (juce::Graphics& g, juce::Rectangle<float> screen)
    {
        const auto o = spec (view);
        const auto r = inner();
        const auto shown = familyShown (view); // Osc 2 / Osc 3 sin nivel y con su WT o su Sample: se ve ese
        if (view == osc2 && shown == 1) { paintTable (g, screen, "osc2WtPosition", KoniSynthProcessor::wtOsc2); return; }
        if (view == osc2 && shown == 2) { paintSampleOverview (g, KoniSynthProcessor::osc2Sample, false); return; }
        if (view == osc3 && shown == 1) { paintTable (g, screen, "osc3WtPosition", KoniSynthProcessor::wtOsc3); return; }
        if (view == osc3 && shown == 2) { paintSampleOverview (g, KoniSynthProcessor::osc3Sample, false); return; }
        const auto alpha = o.level > 0.0f ? 1.0f : 0.45f;

        // PWM (LFO 1 ± PWM Depth alrededor de PW, acotado a 5-95 %, Synth.h): banda de la zona que barre el flanco
        const auto usesPw = view != osc3 && waveUsesPw (o.wave);
        const auto cycleW = r.getWidth() / (float) cycles;
        if (usesPw && view == osc1 && value ("pwmDepth") > 0.0f)
        {
            const auto lo = juce::jlimit (0.05f, 0.95f, o.pw - value ("pwmDepth")), hi = juce::jlimit (0.05f, 0.95f, o.pw + value ("pwmDepth"));
            for (int c = 0; c < (int) cycles; ++c)
            {
                const auto x0 = r.getX() + cycleW * ((float) c + edgeOf (o.wave, lo)), x1 = r.getX() + cycleW * ((float) c + edgeOf (o.wave, hi));
                g.setColour (Skin::trace().withAlpha (0.10f));
                g.fillRect (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (x0, x1), r.getY(), juce::jmax (x0, x1), r.getBottom()));
            }
        }

        if (view == osc1 && value ("complexOn") > 0.5f) { paintComplex (g, r, o, alpha); return; }

        // Traza a la amplitud de su nivel; debajo, la forma a nivel 100 % muy tenue (se lee aunque el nivel sea bajo)
        juce::Path p, full;
        const int n = juce::jmax (64, (int) r.getWidth());
        for (int i = 0; i <= n; ++i)
        {
            const auto t = cycles * (double) i / (double) n * o.ratio;
            const auto x = r.getX() + r.getWidth() * (float) i / (float) n;
            const auto v = sampleOsc (o, t - std::floor (t));
            if (i == 0) { p.startNewSubPath (x, yOf (r, o.level * v)); full.startNewSubPath (x, yOf (r, v)); }
            else        { p.lineTo (x, yOf (r, o.level * v)); full.lineTo (x, yOf (r, v)); }
        }
        g.setColour (Skin::trace().withAlpha (0.16f));
        g.strokePath (full, juce::PathStrokeType (1.0f));
        strokeTrace (g, p, alpha);

        // Unísono de Osc 1 (y de Osc 2 / Osc 3, sus propios mandos): un punto por oscilador en su posición de panorama (±Spread, Synth.h)
        const auto* voicesId = view == osc1 ? "unisonVoices" : view == osc2 ? "osc2UnisonVoices" : view == osc3 ? "osc3UnisonVoices" : nullptr;
        const auto* spreadId = view == osc1 ? "unisonSpread" : view == osc2 ? "osc2UnisonSpread" : "osc3UnisonSpread";
        if (voicesId != nullptr && (int) value (voicesId) > 1)
        {
            const auto n1 = (int) value (voicesId);
            const auto spread = value (spreadId);
            const auto y = screen.getBottom() - 30.0f; // por encima del nombre de la forma (abajo a la derecha)
            g.setColour (Skin::trace().withAlpha (0.25f));
            g.drawHorizontalLine (juce::roundToInt (y), r.getX(), r.getRight());
            g.setColour (Skin::trace().withAlpha (0.9f));
            for (int u = 0; u < n1; ++u)
            {
                const auto pos = 2.0f * (float) u / (float) (n1 - 1) - 1.0f;
                g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ r.getCentreX() + pos * spread * r.getWidth() * 0.5f, y }));
            }
            g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::plain));
            g.drawText ("L", juce::Rectangle<float> (screen.getX() + 3.0f, y - 6.0f, 10.0f, 12.0f), juce::Justification::centred);
            g.drawText ("R", juce::Rectangle<float> (screen.getRight() - 13.0f, y - 6.0f, 10.0f, 12.0f), juce::Justification::centred);
        }
    }

    // Osc 1 con el Complex encendido: los dos primeros ciclos de la nota con la recursión de Synth::complexSample (fases desde
    // 0 como al empezar la nota; FM lineal que atraviesa cero, AM / ring, sync duro) y el plegador de Synth::fold (Timbre más
    // Timbre Mod por el modulador, Symmetry). Modulador interno (Mod Wave a Mod Ratio) u Osc 2 / Osc 3 con su forma y su
    // relación; sus Wavetable o Sample y el ruido (Noise) no se dibujan como modulador (queda a 0). Mod LP con la
    // nota en C4 (261,63 Hz). Sin minBLEP ni el bloqueo de continua del plegador. Debajo, tenue, el modulador
    void paintComplex (juce::Graphics& g, juce::Rectangle<float> r, const OscSpec& o, float alpha)
    {
        const int n = juce::jmax (256, 2 * (int) r.getWidth());
        const auto dtP = cycles / (double) n;
        const auto source = choice ("complexModSource");
        const auto ext = source == 1 ? spec (osc2) : spec (osc3);
        const auto extUsable = source == 1 || source == 2;
        const auto modWave = waveFromChoice (choice ("modWave"));
        const auto modSign = waveSign (choice ("modWave"));
        const auto ratio = source != 0 ? ext.ratio : value ("modFixed") > 0.5f ? (double) value ("modFixedHz") / 261.63 : (double) value ("modRatio");
        const auto dtM = dtP * ratio;
        const auto fm = (double) value ("fmIndex");
        const auto am = value ("amDepth"), timbre = value ("timbre"), sym = value ("symmetry"), tMod = value ("timbreMod");
        const auto sync = value ("modSync") > 0.5f;
        const auto fc = value ("modLp");
        const auto lpCoef = fc >= 19999.0f ? 0.0 : 1.0 - std::exp (-juce::MathConstants<double>::twoPi * fc / (261.63 * (double) n / cycles));
        const auto folder259 = choice ("foldModel") == 1; // Synth::foldBuchla, con su paso bajo y la nota en C4
        const auto foldCoef = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * Buchla259::filterHz / (261.63 * (double) n / cycles)));
        float foldLp = 0.0f;
        double phase = juce::jmax (0.0, (double) value ("modPhase") / 360.0), modPhase = 0.0, lp = 0.0; // Free se dibuja desde 0
        phase -= std::floor (phase);
        juce::Path p, mod;
        for (int i = 0; i <= n; ++i)
        {
            float m = source == 0 ? modSign * oscillator (modWave, modPhase, 0.0) : extUsable ? sampleOsc (ext, modPhase) : 0.0f;
            if (source == 0 && lpCoef > 0.0) { lp += lpCoef * ((double) m - lp); m = (float) lp; }
            const auto dtInst = dtP + fm * dtM * (double) m;
            auto y = o.sign * oscillator (o.wave, phase, 0.0, o.pw, false);
            y *= (1.0f - am) + am * m;
            const auto t = juce::jlimit (0.0f, 1.0f, timbre + tMod * 0.5f * m);
            if (folder259)
            {
                const auto w = juce::jmin (1.0f, t * 10.0f);
                foldLp += foldCoef * (w * 0.5f * (float) Buchla259::shape (0.6 * (1.0 + 9.0 * (double) t) * ((double) y + 0.5 * (double) sym)) - foldLp);
                y = y * (1.0f - w) + foldLp;
            }
            else if (t > 0.0f)
            {
                const auto a = juce::MathConstants<float>::halfPi * (1.0f + 9.0f * t);
                y += juce::jmin (1.0f, t * 10.0f) * (std::sin (a * (y + 0.5f * sym)) - y);
            }
            modPhase += dtM;
            const auto wrapped = modPhase >= 1.0;
            if (wrapped) modPhase -= std::floor (modPhase); // Fixed Hz: hasta 27 ciclos por ciclo de la nota
            phase += dtInst;
            phase -= std::floor (phase);
            if (sync && wrapped) phase = modPhase / dtM * std::abs (dtInst);
            const auto x = r.getX() + r.getWidth() * (float) i / (float) n;
            if (i == 0) { p.startNewSubPath (x, yOf (r, o.level * y)); mod.startNewSubPath (x, yOf (r, m)); }
            else        { p.lineTo (x, yOf (r, o.level * y)); mod.lineTo (x, yOf (r, m)); }
        }
        g.setColour (Skin::trace().withAlpha (0.16f));
        g.strokePath (mod, juce::PathStrokeType (1.0f));
        strokeTrace (g, p, alpha);
        g.setColour (Skin::trace().withAlpha (0.7f));
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::plain));
        g.drawText (juce::String ("CPLX ") + (source == 0 ? "INT" : source == 1 ? "OSC 2" : source == 2 ? "OSC 3" : "NOISE")
                        + (extUsable || source == 0 ? "" : " (not drawn)"),
                    r.withHeight (12.0f).translated (0.0f, -12.0f), juce::Justification::topRight, false);
    }

    // Flanco del pulso dentro del ciclo: la cuadrada sube a 0 y baja en t = d; las mezclas con pulso, alto desde t = 1 - d
    static float edgeOf (int wave, float d) { return wave == square ? d : 1.0f - d; }

    // Fotogramas de la tabla 'which' (KoniSynthProcessor::wtMain o wtOsc2), releídos si cambia la tabla
    const std::vector<std::vector<float>>& tableFrames (int which)
    {
        auto& f = frames[(size_t) which];
        const auto name = koni.getWavetableName (which);
        if (name != tableName[(size_t) which] || f.empty())
        {
            tableName[(size_t) which] = name;
            f = koni.getWavetableOverview (32, 256, which);
        }
        return f;
    }

    void paintTable (juce::Graphics& g, juce::Rectangle<float>, const char* posId, int which)
    {
        const auto& table = tableFrames (which);
        const auto r = inner().withTrimmedRight (40.0f);
        if (table.empty())
        {
            g.setColour (Skin::trace().withAlpha (0.6f));
            g.drawText ("Generating wavetable...", r, juce::Justification::centred);
            return;
        }
        const auto n = (int) table.size();
        const auto depthX = r.getWidth() * 0.22f, depthY = r.getHeight() * 0.35f;
        const auto w = r.getWidth() - depthX, h = r.getHeight() - depthY;
        const auto position = value (posId);
        const auto current = juce::roundToInt (position * (float) (n - 1));
        auto drawFrame = [&] (int k, float alpha, float thickness)
        {
            const auto t = n > 1 ? (float) k / (float) (n - 1) : 0.0f;
            const auto x0 = r.getX() + t * depthX, y0 = r.getBottom() - h * 0.5f - t * depthY;
            juce::Path path;
            const auto& f = table[(size_t) k];
            for (size_t i = 0; i < f.size(); ++i)
            {
                const auto x = x0 + w * (float) i / (float) (f.size() - 1);
                const auto y = y0 - f[i] * h * 0.42f;
                if (i == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
            }
            if (thickness > 1.5f) strokeTrace (g, path);
            else { g.setColour (Skin::trace().withAlpha (alpha)); g.strokePath (path, juce::PathStrokeType (thickness)); }
        };
        for (int k = n - 1; k >= 0; --k)
            if (k != current) drawFrame (k, 0.16f, 1.0f);
        drawFrame (current, 1.0f, 2.2f);
        // Raíl de Position a la derecha
        const auto rail = railBounds();
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (rail, 0.0f);
        g.setColour (Skin::trace().withAlpha (0.45f));
        g.drawRoundedRectangle (rail, 0.0f, 1.0f);
    }
    juce::Rectangle<float> railBounds() const { const auto r = inner(); return { r.getRight() - 14.0f, r.getY(), 12.0f, r.getHeight() }; }

    void paintSample (juce::Graphics& g, juce::Rectangle<float> screen) { paintSampleOverview (g, KoniSynthProcessor::sourceSample, true); juce::ignoreUnused (screen); }

    void paintSampleOverview (juce::Graphics& g, int which, bool marks)
    {
        const auto r = inner();
        const auto w = juce::jmax (1, (int) r.getWidth());
        if (w != sampleWidth || which != sampleWhich || koni.getSampleInfo (which) != sampleInfo)
        {
            sampleWidth = w;
            sampleWhich = which;
            sampleInfo = koni.getSampleInfo (which);
            overview = koni.getSampleOverview (w, sampleLength, sampleRate, which);
        }
        if (overview.empty() || sampleLength <= 0)
        {
            g.setColour (Skin::trace().withAlpha (0.6f));
            g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::plain));
            g.drawText ("NO SAMPLE LOADED: Edit Sample... > Load", r, juce::Justification::centred);
            return;
        }
        // Fichero entero en el tiempo (mín/máx por columna), no un ciclo: un sample no es periódico. Con la edición del sample
        // (SamplePanel.h, shapedOverview), lo que suena: Reverse, Normalize, rampas y X-Fade, con las marcas del bucle
        SampleShape sh;
        const auto ids = SampleIds::of (which);
        const auto shaped = shapedOverview (overview, s, ids, sampleLength, sampleRate, sh);
        juce::Path env;
        const auto mid = r.getCentreY(), half = r.getHeight() * 0.46f;
        for (size_t c = 0; c < shaped.size(); ++c)
        {
            const auto x = r.getX() + (float) c * r.getWidth() / (float) shaped.size();
            if (c == 0) env.startNewSubPath (x, mid - shaped[c].second * half); else env.lineTo (x, mid - shaped[c].second * half);
        }
        for (size_t c = shaped.size(); c-- > 0;)
            env.lineTo (r.getX() + (float) c * r.getWidth() / (float) shaped.size(), mid - shaped[c].first * half);
        env.closeSubPath();
        g.setColour (Skin::trace().withAlpha (0.35f));
        g.fillPath (env);
        strokeTrace (g, env, 0.8f);
        if (sh.edited)
            paintSampleShapeMarks (g, r, sh, Skin::accent());
        if (! marks) return;
        // Fuera de Start .. fin, oscurecido; con Loop, la zona del bucle en el acento
        const auto [x0, x1] = sampleSpan();
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (r.getX() - 14.0f, r.getY() - 16.0f, x0, r.getBottom() + 16.0f));
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (x1, r.getY() - 16.0f, r.getRight() + 14.0f, r.getBottom() + 16.0f));
        g.setColour (Skin::accent());
        g.fillRect (x0 - 1.0f, r.getY() - 16.0f, 2.0f, r.getHeight() + 32.0f);
        g.fillRect (x1 - 1.0f, r.getY() - 16.0f, 2.0f, r.getHeight() + 32.0f);
    }
    // x de Start y del fin (Length en ms; 0 = el sample entero) sobre el resumen
    std::pair<float, float> sampleSpan() const
    {
        const auto r = inner();
        const auto start = value ("sampleStart"), lengthMs = value ("sampleLength");
        auto endFrac = 1.0f;
        if (lengthMs >= 0.5f && sampleLength > 0)
            endFrac = juce::jmin (1.0f, start + (float) (0.001 * lengthMs * sampleRate / sampleLength));
        return { r.getX() + start * r.getWidth(), r.getX() + endFrac * r.getWidth() };
    }

    void paintString (juce::Graphics& g, juce::Rectangle<float>)
    {
        const auto r = inner();
        // Arriba, la cuerda en el instante del ataque: con Pick, un triángulo con el vértice en Position (Help.h); con Noise
        // Burst, una ráfaga de ruido; con Bow, Hammer y E-Bow, la cuerda en reposo y una marca en Position (arco, martillo o
        // bobina). Abajo, la onda real con los ajustes actuales (mathPreview)
        const auto top = r.withHeight (r.getHeight() * 0.4f);
        const auto yRest = top.getBottom() - 6.0f;
        const auto pick = value ("stringPick");
        g.setColour (Skin::trace().withAlpha (0.25f));
        g.drawHorizontalLine (juce::roundToInt (yRest), top.getX(), top.getRight());
        juce::Path str;
        const auto excite = mathModel();
        if (excite < 0) // None: sin modelo
        {
            g.setColour (Skin::trace().withAlpha (0.6f));
            g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain));
            g.drawText ("NONE: NO MODEL, THE LAYER IS OFF", r, juce::Justification::centred);
            return;
        }
        const auto wind = excite >= 6 && excite <= 8;
        if (wind)
        {
            // Viento: el tubo (dos paredes) y, a la izquierda, la boquilla: lengüeta (Reed), bisel del chorro (Flute) o labios (Brass)
            const auto bore = top.withTrimmedLeft (18.0f).reduced (0.0f, top.getHeight() * 0.25f);
            str.startNewSubPath (bore.getX(), bore.getY());
            str.lineTo (bore.getRight(), bore.getY());
            str.startNewSubPath (bore.getX(), bore.getBottom());
            str.lineTo (bore.getRight(), bore.getBottom());
            g.setColour (Skin::trace().withAlpha (0.8f));
            const auto mx = top.getX() + 4.0f, my = bore.getCentreY();
            if (excite == 6)      g.drawLine (mx, bore.getY(), bore.getX(), my - 2.0f, 2.0f);           // lengüeta
            else if (excite == 7) g.drawLine (mx, my, bore.getX() + 10.0f, bore.getY() + 2.0f, 1.5f);   // chorro al bisel
            else                  g.fillEllipse (mx, my - 5.0f, 10.0f, 10.0f);                        // labios
        }
        else if (excite == 9)
        {
            // Banded: la barra (Uniform y Tuned Bar) con la baqueta o el arco en el centro, o la copa y el cuenco con el arco
            // en el borde
            const auto bowed = choice ("bandedExcite") == 1;
            g.setColour (Skin::trace().withAlpha (0.8f));
            if (choice ("bandedShape") <= 1)
            {
                str.addRectangle (top.getX() + 6.0f, yRest - 8.0f, top.getWidth() - 12.0f, 8.0f);
                const auto cx = top.getCentreX();
                if (bowed) g.fillRect (cx - 1.5f, top.getY() + 4.0f, 3.0f, yRest - top.getY() - 12.0f);
                else       g.fillEllipse (cx - 5.0f, yRest - 22.0f, 10.0f, 10.0f);
            }
            else
            {
                const auto x0 = top.getX() + top.getWidth() * 0.25f, x1 = top.getRight() - top.getWidth() * 0.25f;
                str.startNewSubPath (x0, top.getY() + 8.0f);
                str.quadraticTo (top.getCentreX(), 2.0f * yRest - top.getY() - 8.0f, x1, top.getY() + 8.0f);
                if (bowed) g.fillRect (x0 - 9.0f, top.getY() + 2.0f, 3.0f, yRest - top.getY() - 8.0f);
                else       g.fillEllipse (x0 - 14.0f, top.getY() + 4.0f, 10.0f, 10.0f);
            }
        }
        else if (excite == 11)
        {
            // Mallet: la superficie y la baqueta (cabeza y mango) sobre ella
            str.startNewSubPath (top.getX(), yRest);
            str.lineTo (top.getRight(), yRest);
            const auto cx = top.getCentreX(), size = 6.0f + 10.0f * value ("malletMass");
            g.setColour (Skin::trace().withAlpha (0.8f));
            g.fillEllipse (cx - size * 0.5f, yRest - size - 2.0f, size, size);
            g.drawLine (cx + size * 0.3f, yRest - size, cx + 40.0f, top.getY() + 4.0f, 1.5f);
        }
        else if (excite == 10)
        {
            // Shaker: la carcasa y sus piezas (posiciones fijas)
            const auto shell = top.withSizeKeepingCentre (top.getWidth() * 0.5f, top.getHeight() * 0.8f);
            str.addEllipse (shell);
            juce::Random beads (11);
            g.setColour (Skin::trace().withAlpha (0.8f));
            for (int i = 0; i < 14; ++i)
                g.fillEllipse (shell.getX() + shell.getWidth() * (0.25f + 0.5f * beads.nextFloat()) - 2.0f,
                               shell.getY() + shell.getHeight() * (0.3f + 0.4f * beads.nextFloat()) - 2.0f, 4.0f, 4.0f);
        }
        else if (excite == 5)
        {
            // Modal: los modos de la receta como en Formula... (x = Ratio en escala logarítmica de 0,25 a 32, alto = Level)
            str.startNewSubPath (top.getX(), yRest);
            str.lineTo (top.getRight(), yRest);
            juce::String error;
            if (const auto recipe = ModalRecipe::parse (koni.getModalRecipe(), error))
            {
                auto most = 1.0e-6f;
                for (int k = 0; k < recipe->count; ++k) most = juce::jmax (most, std::abs (recipe->amp[(size_t) k]));
                g.setColour (Skin::trace().withAlpha (0.8f));
                for (int k = 0; k < recipe->count; ++k)
                {
                    const auto u = std::log (juce::jlimit (0.25f, 32.0f, recipe->ratio[(size_t) k]) / 0.25f) / std::log (128.0f);
                    const auto x = top.getX() + 6.0f + u * (top.getWidth() - 12.0f);
                    const auto h = std::abs (recipe->amp[(size_t) k]) / most * (yRest - top.getY() - 6.0f);
                    g.fillRect (x - 1.5f, yRest - h, 3.0f, h);
                }
            }
        }
        else
        {
            // Cuerda (Noise Burst, Pick, Bow, Hammer, E-Bow): esquema fijo, la cuerda del puente (izquierda) a la cejuela, con el
            // excitador en Position y la pastilla en Pickup (las dos asas). La forma no se dibuja aquí: es la onda real de abajo
            const auto yS = juce::jmin (yRest, top.getCentreY() + 6.0f);
            str.startNewSubPath (top.getX() + 3.0f, yS);
            str.lineTo (top.getRight() - 3.0f, yS);
            g.setColour (Skin::trace().withAlpha (0.55f));
            g.fillRect (top.getX(), yS - 7.0f, 3.0f, 14.0f);          // puente
            g.fillRect (top.getRight() - 3.0f, yS - 7.0f, 3.0f, 14.0f); // cejuela
            const auto x = top.getX() + pick * top.getWidth();
            g.setColour (Skin::trace().withAlpha (0.85f));
            if (excite == 0) // Noise Burst: una ráfaga (rayos) sobre el punto
            {
                for (int k = 0; k < 7; ++k)
                {
                    const auto a = juce::MathConstants<float>::pi * (0.15f + 0.7f * (float) k / 6.0f);
                    g.drawLine (x + 5.0f * std::cos (a), yS - 4.0f - 5.0f * std::sin (a), x + 12.0f * std::cos (a), yS - 4.0f - 12.0f * std::sin (a), 1.3f);
                }
            }
            else if (excite == 1) // Pick: púa con la punta en la cuerda
            {
                juce::Path plectrum;
                plectrum.addTriangle (x - 6.0f, yS - 18.0f, x + 6.0f, yS - 18.0f, x, yS - 2.0f);
                g.fillPath (plectrum);
            }
            else if (excite == 2) g.fillRect (x - 1.5f, yS - 22.0f, 3.0f, 30.0f);         // arco
            else if (excite == 3) g.fillEllipse (x - 5.0f, yS - 15.0f, 10.0f, 10.0f);     // martillo
            else                  g.drawRect (x - 7.0f, yS - 20.0f, 14.0f, 12.0f, 1.5f);   // bobina del E-Bow
            // Pastilla: bajo la cuerda; Off, atenuada en el puente
            const auto pu = value ("stringPickup");
            const auto xp = top.getX() + pu * top.getWidth();
            g.setColour (Skin::trace().withAlpha (pu > 0.005f ? 0.85f : 0.3f));
            g.drawRect (xp - 7.0f, yS + 5.0f, 14.0f, 7.0f, 1.2f);
            g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 9.0f, juce::Font::plain));
            g.drawText (pu > 0.005f ? "PICKUP" : "PICKUP OFF", juce::Rectangle<float> (xp + 10.0f, yS + 3.0f, 80.0f, 11.0f), juce::Justification::left);
        }
        strokeTrace (g, str, value ("stringLevel") > 0.0f ? 1.0f : 0.45f);

        // Abajo, la onda real (el mismo render que Formula...: mathPreview): a la izquierda, 2 periodos de Do4 a escala propia; a
        // la derecha, la nota entera (envolvente mín./máx.) con la ventana del detalle y, si la hay, la tecla soltada
        const auto bottom = r.withTrimmedTop (r.getHeight() * 0.46f);
        const auto& mp = mathPreview();
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::plain));
        if (excite < 0 || mp.wave.empty())
        {
            g.setColour (Skin::trace().withAlpha (0.6f));
            g.drawText ("NONE: NO MODEL, THE LAYER IS OFF", bottom, juce::Justification::centred);
            return;
        }
        const auto alpha = value ("stringLevel") > 0.0f ? 1.0f : 0.45f;
        auto rest = bottom;
        const auto detailBox = rest.removeFromLeft (rest.getWidth() * 0.42f).reduced (4.0f, 2.0f);
        const auto overBox = rest.reduced (4.0f, 2.0f);
        const auto rate = KoniSynthProcessor::mathPreviewRate;
        const auto i0 = (size_t) (mp.detail * rate), count = (size_t) (2.0 / MathPreviewCache::note * rate);
        if (i0 + count <= mp.wave.size())
        {
            auto local = 1.0e-9f;
            for (size_t i = 0; i < count; ++i) local = juce::jmax (local, std::abs (mp.wave[i0 + i]));
            juce::Path p;
            for (size_t i = 0; i < count; ++i)
            {
                const auto x = detailBox.getX() + detailBox.getWidth() * (float) i / (float) (count - 1);
                const auto y = detailBox.getCentreY() - mp.wave[i0 + i] / local * 0.46f * detailBox.getHeight();
                if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            strokeTrace (g, p, alpha);
        }
        {
            const auto n = mp.wave.size();
            const auto columns = juce::jmax (2, (int) overBox.getWidth());
            const auto scale = 0.46f * overBox.getHeight() / mp.peak;
            g.setColour (Skin::trace().withAlpha (0.45f * alpha));
            for (int x = 0; x < columns; ++x)
            {
                const auto a0 = n * (size_t) x / (size_t) columns, a1 = juce::jmax (a0 + 1, n * (size_t) (x + 1) / (size_t) columns);
                auto lo = mp.wave[a0], hi = mp.wave[a0];
                for (auto i = a0; i < a1 && i < n; ++i) lo = juce::jmin (lo, mp.wave[i]), hi = juce::jmax (hi, mp.wave[i]);
                g.drawVerticalLine ((int) (overBox.getX() + (float) x), overBox.getCentreY() - hi * scale, overBox.getCentreY() - lo * scale + 1.0f);
            }
            g.setColour (Skin::trace().withAlpha (0.14f));
            g.fillRect (overBox.getX() + overBox.getWidth() * (float) (mp.detail / mp.seconds), overBox.getY(),
                        juce::jmax (2.0f, overBox.getWidth() * (float) (2.0 / MathPreviewCache::note / mp.seconds)), overBox.getHeight());
            g.setColour (Skin::trace().withAlpha (0.6f));
            if (mp.gate < mp.seconds)
            {
                const auto xUp = overBox.getX() + overBox.getWidth() * (float) (mp.gate / mp.seconds);
                g.drawVerticalLine (juce::roundToInt (xUp), overBox.getY(), overBox.getBottom());
                g.drawText ("KEY UP", juce::Rectangle<float> (xUp + 3.0f, overBox.getY(), 50.0f, 12.0f), juce::Justification::left);
            }
            g.drawText (juce::String (mp.seconds, 1) + " S", overBox.withHeight (12.0f), juce::Justification::right);
            g.drawText ("2 PERIODS C4", detailBox.withHeight (12.0f), juce::Justification::left);
        }
    }

    // Onda real de Math Models (MathPreviewCache), recalculada solo si cambian sus ajustes
    const MathPreviewCache& mathPreview() const { mathCache.update (koni); return mathCache; }
    mutable MathPreviewCache mathCache;

    void paintNoise (juce::Graphics& g, juce::Rectangle<float>)
    {
        // Los generadores del motor (Synth.h): blanco uniforme, rosa (filtro de Paul Kellet), LFSR de 15 bits largo o corto
        // a la frecuencia de Do4 (261,63 Hz) y 48 kHz, o Crackle; semilla fija: la imagen no cambia. Tone y Band, con los mismos
        // filtros que la voz a la tasa de las columnas (12 kHz: 4 muestras por columna, como el reloj del LFSR); la ganancia de
        // Tone y Band, aproximada (la imagen no busca medir nivel)
        const auto r = inner();
        const auto color = choice ("noiseColor");
        const auto tone = value ("noiseTone"), band = value ("noiseBand"), q = juce::jmax (0.5f, value ("noiseWidth"));
        constexpr double colRate = 12000.0;
        const auto pi = juce::MathConstants<double>::pi;
        const auto fcTone = tone < 0.0f ? 50.0 * std::pow (4000.0, 1.0 + (double) tone) : 20.0 * std::pow (250.0, (double) tone);
        const auto toneC = tone < 0.0f ? (float) (1.0 - std::exp (-2.0 * pi * fcTone / colRate))
                                       : (float) (std::tan (pi * std::min (fcTone, 0.49 * colRate) / colRate) / (1.0 + std::tan (pi * std::min (fcTone, 0.49 * colRate) / colRate)));
        const auto toneOn = color != 4 && color != 9 && std::abs (tone) >= 1.0e-4f; // Crackle y Velvet: Tone es la densidad
        const auto toneLp = (fcTone * std::atan (6000.0 / fcTone)) / 6000.0;
        const auto toneGain = (float) (1.0 / std::sqrt (std::max (1.0e-3, tone < 0.0f ? toneLp : 1.0 - toneLp)));
        const auto bandOn = band > -24.5f;
        const auto f0 = std::min (0.45, FilterSim::f0 * std::exp2 ((double) band / 12.0) / colRate);
        const auto bg = (float) std::tan (pi * f0), bk = 1.0f / q;
        const auto bGain = (float) std::min (100.0, std::sqrt (6000.0 * 2.0 * q / (pi * f0 * colRate)));
        const auto crackleProb = (float) (2.0 * std::pow (1000.0, 0.5 * (tone + 1.0f)) / colRate);
        float toneZ = 0.0f, ic1 = 0.0f, ic2 = 0.0f, crackle = 0.0f;
        juce::Random rng (0x5EED);
        float pink[7] {}, bluePrev = 0.0f, brownZ = 0.0f, violetPrev = 0.0f, greyZ = 0.0f, velvetRemain = 0.0f;
        int velvetHit = -1;
        const auto velvetTd = (float) (colRate / std::min (0.5 * colRate, 2000.0 * std::pow (20.0, (double) tone)));
        const auto brownA = (float) std::exp (-2.0 * pi * 20.0 / colRate);
        std::uint32_t lfsr = 1;
        double lfsrPhase = 0.0;
        const auto dt = FilterSim::f0 / FilterSim::fs;
        juce::Path p;
        const int n = juce::jmax (64, (int) r.getWidth());
        for (int i = 0; i <= n; ++i)
        {
            const auto w = 2.0f * rng.nextFloat() - 1.0f;
            auto v = w;
            if (color == 2 || color == 3)
            {
                const auto shortMode = color == 3;
                lfsrPhase += dt * (shortMode ? 93.0 : 8.0) * 4.0; // 4 muestras por columna
                while (lfsrPhase >= 1.0)
                {
                    lfsrPhase -= 1.0;
                    const auto fb = (lfsr ^ (lfsr >> (shortMode ? 6 : 1))) & 1u;
                    lfsr = (lfsr >> 1) | (fb << 14);
                }
                v = (lfsr & 1u) ? 0.577f : -0.577f;
            }
            else if (color == 1 || color == 6)
            {
                pink[0] = 0.99886f * pink[0] + w * 0.0555179f; pink[1] = 0.99332f * pink[1] + w * 0.0750759f;
                pink[2] = 0.96900f * pink[2] + w * 0.1538520f; pink[3] = 0.86650f * pink[3] + w * 0.3104856f;
                pink[4] = 0.55000f * pink[4] + w * 0.5329522f; pink[5] = -0.7616f * pink[5] - w * 0.0168980f;
                v = 0.3277f * (pink[0] + pink[1] + pink[2] + pink[3] + pink[4] + pink[5] + pink[6] + w * 0.5362f);
                pink[6] = w * 0.115926f;
                if (color == 6) { const auto d = 1.6825f * (v - bluePrev); bluePrev = v; v = d; } // Blue: diferencia del rosa
            }
            else if (color == 5) // Brown: integrador con fuga, polo a 20 Hz (a la tasa de las columnas)
            {
                brownZ = brownA * brownZ + std::sqrt (1.0f - brownA * brownA) * w;
                v = brownZ;
            }
            else if (color == 7) // Violet: diferencia del blanco
            {
                v = 0.70711f * (w - violetPrev);
                violetPrev = w;
            }
            else if (color == 8) // Grey (imagen aproximada): el blanco con sus graves realzados (un polo a 20 Hz)
            {
                greyZ = brownA * greyZ + (1.0f - brownA) * w;
                v = 0.5f * w + 18.0f * greyZ;
            }
            else if (color == 9) // Velvet: un impulso +1 / -1 por celda (densidad con Tone, a la tasa de las columnas)
            {
                v = velvetHit == 0 ? (rng.nextFloat() < 0.5f ? -1.0f : 1.0f) : 0.0f;
                --velvetHit;
                velvetRemain -= 1.0f;
                if (velvetRemain <= 0.0f)
                {
                    velvetRemain += velvetTd;
                    velvetHit = (int) (rng.nextFloat() * velvetTd);
                }
            }
            else if (color == 4)
            {
                if (rng.nextFloat() < crackleProb) { const auto u = rng.nextFloat(); crackle = 0.25f + 1.25f * u * u; }
                v = crackle * w;
                crackle *= 0.264f; // caída de 0,25 ms a 12 kHz: e^(-1/3)
            }
            if (toneOn)
            {
                if (tone < 0.0f) { toneZ += toneC * (v - toneZ); v = toneZ * toneGain; }
                else { const auto d = (v - toneZ) * toneC, lp = d + toneZ; toneZ = lp + d; v = (v - lp) * toneGain; }
            }
            if (bandOn)
            {
                const auto a1 = 1.0f / (1.0f + bg * (bg + bk)), a2 = bg * a1;
                const auto v3 = v - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + bg * v1;
                ic1 = 2.0f * v1 - ic1;
                ic2 = 2.0f * v2 - ic2;
                v = bk * v1 * bGain;
            }
            v = juce::jlimit (-1.2f, 1.2f, v);
            const auto x = r.getX() + r.getWidth() * (float) i / (float) n;
            const auto y = yOf (r, value ("noiseLevel") * v); // a la amplitud de su nivel, como los osciladores
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        strokeTrace (g, p, value ("noiseLevel") > 0.0f ? 0.9f : 0.4f);
    }

    // Fuente periódica de una vista, a su nivel, en función del tiempo t en ciclos de Osc 1 (Do4); vacía si la vista no es
    // periódica (sample, cuerda, ruido; Osc 2 en modo Sample). MIX: los osciladores que suenan (nivel > 0 y audibles con
    // Mute / Solo) y la wavetable con su fotograma actual
    std::function<float (double)> sourceFn (int v)
    {
        const auto frameAt = [this] (const char* posId, int which)
        {
            const auto& f = tableFrames (which);
            return f.empty() ? std::vector<float>() : f[(size_t) juce::roundToInt (value (posId) * (float) (f.size() - 1))];
        };
        const auto table = [] (const std::vector<float>& f, double t)
        {
            const auto ph = t - std::floor (t);
            return f.empty() ? 0.0f : f[(size_t) juce::jmin ((int) f.size() - 1, (int) (ph * (double) f.size()))];
        };
        if (v == osc1 || v == osc2 || v == osc3)
        {
            const auto o = spec (v);
            const auto shown = familyShown (v);
            if (shown == 2) return {};
            if (v == osc2 && shown == 1)
                return [f = frameAt ("osc2WtPosition", KoniSynthProcessor::wtOsc2), table, level = value ("osc2WtLevel"), ratio = o.ratio] (double t) { return level * table (f, t * ratio); };
            if (v == osc3 && shown == 1)
                return [f = frameAt ("osc3WtPosition", KoniSynthProcessor::wtOsc3), table, level = value ("osc3WtLevel"), ratio = o.ratio] (double t) { return level * table (f, t * ratio); };
            return [o] (double t) { const auto ph = t * o.ratio; return o.level * sampleOsc (o, ph - std::floor (ph)); };
        }
        if (v == wavetable)
            return [f = frameAt ("wtPosition", KoniSynthProcessor::wtMain), table, level = value ("wtLevel")] (double t) { return level * table (f, t); };
        if (v != mix) return {};
        const auto solo = koni.getParams().soloSource.load();
        const auto audible = [&] (int src, const char* muteId) { return solo >= 0 ? solo == src : value (muteId) < 0.5f; };
        std::array<OscSpec, 3> o { spec (osc1), spec (osc2), spec (osc3) };
        // Los Samples (de Osc 1, Osc 2 y Osc 3) quedan fuera: no son periódicos
        const std::array<bool, 3> on { o[0].level > 0.0f && audible (Params::srcOsc1, "osc1Mute"),
                                       o[1].level > 0.0f && audible (Params::srcOsc2, "osc2Mute"),
                                       o[2].level > 0.0f && audible (Params::srcOsc3, "osc3Mute") };
        const auto levelIf = [&] (const char* levelId, int src, const char* muteId) { return value (levelId) > 0.0f && audible (src, muteId) ? value (levelId) : 0.0f; };
        const auto wtLevel = levelIf ("wtLevel", Params::srcWavetable, "wtMute");
        const auto wt2Level = levelIf ("osc2WtLevel", Params::srcOsc2Wt, "osc2WtMute");
        const auto wt3Level = levelIf ("osc3WtLevel", Params::srcOsc3Wt, "osc3WtMute");
        const auto mathLevel = levelIf ("stringLevel", Params::srcString, "stringMute");
        return [o, on, wtLevel, f = frameAt ("wtPosition", KoniSynthProcessor::wtMain), wt2Level, f2 = frameAt ("osc2WtPosition", KoniSynthProcessor::wtOsc2),
                wt3Level, f3 = frameAt ("osc3WtPosition", KoniSynthProcessor::wtOsc3), table, mathLevel, math = mathModelShape()] (double t)
        {
            float y = 0.0f;
            for (size_t k = 0; k < 3; ++k)
                if (on[k]) { const auto ph = t * o[k].ratio; y += o[k].level * sampleOsc (o[k], ph - std::floor (ph)); }
            y += wt2Level > 0.0f ? wt2Level * table (f2, t * o[1].ratio) : 0.0f;
            y += wt3Level > 0.0f ? wt3Level * table (f3, t * o[2].ratio) : 0.0f;
            return y + wtLevel * table (f, t) + (mathLevel > 0.0f ? mathLevel * math (t) : 0.0f);
        };
    }

    // Math Models en MIX: no es periódico (cambia nota a nota y se apaga); se dibuja la forma de su primer periodo, como
    // aproximación: Pick y Hammer, el triángulo con el vértice en Position; Noise Burst, una ráfaga con semilla fija; Bow, el
    // diente de sierra del movimiento de Helmholtz ideal; E-Bow, un seno; Modal, la suma de sus modos sin caída; Banded, su
    // primer modo (el que dura); Shaker, ruido como Noise Burst. t en periodos
    // Modelo de Math Models: el índice de stringExcite menos None (-1 = None)
    int mathModel() const { return choice ("stringExcite") - 1; }

    std::function<float (double)> mathModelShape() const
    {
        const auto excite = mathModel();
        if (excite < 0) // None: capa apagada
            return [] (double) { return 0.0f; };
        // La onda real (mathPreview): 4 periodos de Do4 desde el detalle, a pico 0,8; t en periodos, se repite cada 4
        const auto& mp = mathPreview();
        const auto rate = KoniSynthProcessor::mathPreviewRate;
        const auto i0 = (size_t) (mp.detail * rate), count = (size_t) (4.0 / MathPreviewCache::note * rate);
        if (i0 + count > mp.wave.size())
            return [] (double) { return 0.0f; };
        auto cycle = std::make_shared<std::vector<float>> (mp.wave.begin() + (std::ptrdiff_t) i0, mp.wave.begin() + (std::ptrdiff_t) (i0 + count));
        auto local = 1.0e-9f;
        for (auto v : *cycle) local = juce::jmax (local, std::abs (v));
        for (auto& v : *cycle) v *= 0.8f / local;
        return [cycle] (double t)
        {
            const auto u = (t / 4.0 - std::floor (t / 4.0)) * (double) cycle->size();
            const auto k = juce::jmin ((size_t) u, cycle->size() - 1), k1 = (k + 1) % cycle->size();
            const auto f = (float) (u - std::floor (u));
            return (*cycle)[k] + f * ((*cycle)[k1] - (*cycle)[k]);
        };
    }

    // Traza tras el filtro: la fuente de la vista por el VoiceFilter del motor (FilterSim), en estado estable
    void updatePost()
    {
        post.clear();
        postLo.clear();
        postHi.clear();
        postSettings = FilterSim::read (s);
        if (! showPost || ! postSettings.on || inner().getWidth() < 8.0f) return;
        if (auto fn = sourceFn (view))
        {
            const auto columns = (int) inner().getWidth();
            post = FilterSim::steady (postSettings, fn, columns);
            // LFO con destino Filter: ±2·Depth octavas cada uno (Synth.h); los extremos del barrido, como trazas tenues
            if (const auto oct = lfoFilterOctaves(); oct > 0.01f)
                for (const auto sign : { -1.0f, 1.0f })
                {
                    auto st = postSettings;
                    st.fc = juce::jlimit (20.0f, 0.45f * (float) FilterSim::fs, st.fc * std::exp2 (sign * oct));
                    (sign < 0.0f ? postLo : postHi) = FilterSim::steady (st, fn, columns);
                }
        }
    }

    float lfoFilterOctaves() const
    {
        auto oct = 0.0f;
        if (value ("lfoOn") > 0.5f && choice ("lfoTarget") == 2) oct += 2.0f * value ("lfoDepth");
        if (value ("lfo2On") > 0.5f && choice ("lfo2Target") == 2) oct += 2.0f * value ("lfo2Depth");
        return oct;
    }
    float tremoloDepth() const // reducción máxima de amplitud de los LFO con destino Tremolo (se multiplican)
    {
        auto gain = 1.0f;
        if (value ("lfoOn") > 0.5f && choice ("lfoTarget") == 1) gain *= 1.0f - value ("lfoDepth");
        if (value ("lfo2On") > 0.5f && choice ("lfo2Target") == 1) gain *= 1.0f - value ("lfo2Depth");
        return 1.0f - gain;
    }

    void paintPost (juce::Graphics& g)
    {
        const auto r = inner();
        // Tremolo de los LFO: la amplitud baja hasta (1 - Depth); líneas discontinuas en ±ese nivel del pico de la fuente
        if (const auto trem = tremoloDepth(); trem > 0.001f && view != sample && view != string)
        {
            const auto lv = levelId (view) != nullptr ? value (levelId (view)) : 1.0f;
            const float dash[] = { 4.0f, 4.0f };
            g.setColour (Skin::accent().withAlpha (0.6f));
            for (const auto sign : { -1.0f, 1.0f })
            {
                const auto y = yOf (r, sign * lv * (1.0f - trem));
                g.drawDashedLine ({ r.getX(), y, r.getRight(), y }, dash, 2, 1.0f);
            }
        }
        if (post.empty()) return;
        const auto scale = view == mix ? 1.0f / juce::jmax (1.0f, mixPeak) : 1.0f; // MIX va normalizada a su pico
        const auto pathOf = [&] (const std::vector<float>& ys)
        {
            juce::Path p;
            for (size_t i = 0; i < ys.size(); ++i)
            {
                const auto x = r.getX() + r.getWidth() * (float) i / (float) (ys.size() - 1);
                const auto y = yOf (r, ys[i] * scale);
                if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            return p;
        };
        for (const auto* range : { &postLo, &postHi }) // extremos del barrido del LFO sobre el corte
            if (! range->empty())
            {
                g.setColour (Skin::accent().withAlpha (0.35f));
                g.strokePath (pathOf (*range), juce::PathStrokeType (1.0f));
            }
        const auto p = pathOf (post);
        const auto c = Skin::accent();
        g.setColour (c.withAlpha (0.2f));
        g.strokePath (p, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void paintMix (juce::Graphics& g, juce::Rectangle<float>)
    {
        // Sample y Noise no son periódicos: no entran (lo dice la lectura). Math Models entra con la forma de su primer periodo
        const auto r = inner();
        const auto fn = sourceFn (mix);
        juce::Path p;
        const int n = juce::jmax (64, (int) r.getWidth());
        float peak = 1.0e-6f;
        std::vector<float> ys ((size_t) n + 1);
        for (int i = 0; i <= n; ++i)
        {
            const auto y = fn (cycles * (double) i / (double) n);
            ys[(size_t) i] = y;
            peak = juce::jmax (peak, std::abs (y));
        }
        // Normalizada a su pico (la lectura da el pico real)
        for (int i = 0; i <= n; ++i)
        {
            const auto x = r.getX() + r.getWidth() * (float) i / (float) n;
            const auto y = yOf (r, ys[(size_t) i] / juce::jmax (1.0f, peak));
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        mixPeak = peak;
        strokeTrace (g, p);
    }

    //==========================================================================
    // Lecturas numéricas arriba a la derecha y el nombre de la forma abajo a la derecha
    void readout (juce::Graphics& g, juce::Rectangle<float> screen)
    {
        juce::StringArray lines;
        juce::String info;
        const auto pct = [this] (const char* id) { return juce::String (juce::roundToInt (value (id) * 100.0f)) + "%"; };
        const auto text = [this] (const char* id) { auto* p = s.getParameter (id); return p != nullptr ? p->getCurrentValueAsText() : juce::String(); };
        switch (view)
        {
            case osc1:
                lines.add ("VOICES " + juce::String ((int) value ("unisonVoices")) + " | DETUNE " + text ("unisonDetune") + " | SPREAD " + pct ("unisonSpread"));
                lines.add ((waveUsesPw (spec (osc1).wave) ? "PW " + pct ("pulseWidth") + " +/- " + pct ("pwmDepth") + " | " : juce::String())
                           + "DRIFT " + pct ("drift") + " | LEVEL " + pct ("osc1Level"));
                if (spec (osc1).wave == triangle) lines.add ("TRI SYM " + pct ("osc1TriSym") + " | ROUND " + pct ("osc1TriRound"));
                info = text ("wave");
                break;
            case osc2:
                lines.add ("OCT " + text ("osc2Octave") + " | SEMI " + text ("osc2Semi") + " | FINE " + text ("osc2Fine"));
                lines.add ("RATIO x" + juce::String (spec (osc2).ratio, 3) + " | LEVEL " + pct ("osc2Level"));
                if ((int) value ("osc2UnisonVoices") > 1)
                    lines.add ("VOICES " + juce::String ((int) value ("osc2UnisonVoices")) + " | DETUNE " + text ("osc2UnisonDetune") + " | SPREAD " + pct ("osc2UnisonSpread"));
                if (value ("osc2WtLevel") > 0.0f || value ("osc2SampleLevel") > 0.0f)
                    lines.add ("WT " + pct ("osc2WtLevel") + " (POS " + pct ("osc2WtPosition") + ") | SMP " + pct ("osc2SampleLevel"));
                info = text ("osc2Wave");
                break;
            case osc3:
                lines.add ("OCT " + text ("osc3Octave") + " | SEMI " + text ("osc3Semi") + " | FINE " + text ("osc3Fine"));
                lines.add ("RATIO x" + juce::String (spec (osc3).ratio, 3) + " | LEVEL " + pct ("subLevel"));
                if ((int) value ("osc3UnisonVoices") > 1)
                    lines.add ("VOICES " + juce::String ((int) value ("osc3UnisonVoices")) + " | DETUNE " + text ("osc3UnisonDetune") + " | SPREAD " + pct ("osc3UnisonSpread"));
                if (value ("osc3WtLevel") > 0.0f || value ("osc3SampleLevel") > 0.0f)
                    lines.add ("WT " + pct ("osc3WtLevel") + " (POS " + pct ("osc3WtPosition") + ") | SMP " + pct ("osc3SampleLevel"));
                info = text ("osc3Wave");
                break;
            case wavetable:
                lines.add ("POSITION " + pct ("wtPosition") + " | LEVEL " + pct ("wtLevel"));
                info = koni.getWavetableName (KoniSynthProcessor::wtMain);
                break;
            case sample:
                lines.add ("START " + text ("sampleStart") + " | LENGTH " + text ("sampleLength") + " | LOOP " + juce::String (value ("sampleLoop") > 0.5f ? "ON" : "OFF"));
                lines.add ("ROOT " + text ("sampleRoot") + " | LEVEL " + pct ("sampleLevel"));
                info = sampleInfo.isEmpty() ? juce::String ("WHOLE FILE, TIME DOMAIN") : sampleInfo;
                break;
            case string:
                if (const auto excite = mathModel(); excite < 0)
                {
                    lines.add ("MODEL NONE: THE LAYER IS OFF");
                    info = "EXCITE NONE";
                    break;
                }
                else if (excite == 9)
                {
                    lines.add ("DECAY " + text ("stringDecay") + " | LEVEL " + pct ("stringLevel"));
                    lines.add ("SHAPE " + text ("bandedShape") + " | " + text ("bandedExcite")
                               + (choice ("bandedExcite") == 1 ? " | PRESS " + pct ("stringBowPressure") : juce::String()));
                    info = "EXCITE " + text ("stringExcite");
                    break;
                }
                else if (excite == 11)
                {
                    lines.add ("DECAY " + text ("stringDecay") + " | LEVEL " + pct ("stringLevel"));
                    lines.add ("HARDNESS " + pct ("malletHardness") + " | MASS " + pct ("malletMass") + " | DAMP " + pct ("malletDamp"));
                    info = "EXCITE " + text ("stringExcite") + " | MODES: MODAL RECIPE";
                    break;
                }
                else if (excite == 10)
                {
                    lines.add ("TYPE " + text ("shakerType") + " | LEVEL " + pct ("stringLevel"));
                    lines.add ("OBJECTS " + pct ("shakerObjects") + " | SHAKE " + pct ("shakerShake") + " | TONE " + pct ("shakerTone"));
                    info = "EXCITE " + text ("stringExcite");
                    break;
                }
                else if (excite >= 6 && excite <= 8)
                {
                    // Viento: Level y sus dos mandos propios
                    lines.add ("LEVEL " + pct ("stringLevel") + " | BREATH: VELOCITY");
                    lines.add (excite == 6 ? "EMBOUCHURE " + pct ("reedEmbouchure") + " | NOISE " + pct ("reedNoise")
                               : excite == 7 ? "JET " + pct ("fluteJet") + " | NOISE " + pct ("fluteNoise")
                               : "LIP " + pct ("brassLip") + " | SLIDE " + pct ("brassSlide"));
                    info = "EXCITE " + text ("stringExcite");
                    break;
                }
                lines.add ("DECAY " + text ("stringDecay") + " (T60) | DAMPING " + pct ("stringDamping") + " | BRIGHT " + pct ("stringBright"));
                lines.add ("POSITION " + pct ("stringPick") + " | PICKUP " + text ("stringPickup") + " | LEVEL " + pct ("stringLevel")
                           + (value ("stringStiff") > 0.0f || value ("stringTension") > 0.0f
                              ? " | STIFF " + pct ("stringStiff") + " | TENSION " + pct ("stringTension") : juce::String()));
                lines.add ("BUZZ " + pct ("stringBuzz") + " | HARMONIC " + text ("stringHarmonic")
                           + (mathModel() == 2 ? " | PRESS " + pct ("stringBowPressure")
                              : mathModel() == 3 ? " | FELT " + pct ("stringHammerFelt")
                              : mathModel() == 4 ? " | DRIVE " + pct ("stringEbowDrive") : juce::String()));
                info = "EXCITE " + text ("stringExcite");
                break;
            case noise:
                lines.add ("LEVEL " + pct ("noiseLevel"));
                info = text ("noiseColor");
                break;
            default:
                lines.add ("PEAK " + juce::String (mixPeak, 2) + " (before the filter) | OSC 1-3 + WAVETABLE + MATH");
                info = "MATH: FIRST PERIOD (APPROX.); SAMPLE AND NOISE NOT DRAWN";
                break;
        }
        if (! post.empty())
        {
            const auto fc = postSettings.fc;
            lines.add ("POST FILTER " + text ("filterMode") + " " + (fc >= 1000.0f ? juce::String (fc / 1000.0f, 2) + " kHz" : juce::String (juce::roundToInt (fc)) + " Hz")
                       + " (C4, vel 100, sustain)");
        }
        // Cada línea sobre una franja oscura: la traza pasa por debajo sin tapar el texto
        const juce::Font font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain));
        g.setFont (font);
        auto area = screen.reduced (10.0f, 6.0f);
        for (const auto& l : lines)
        {
            const auto line = area.removeFromTop (14.0f);
            const auto w = juce::GlyphArrangement::getStringWidth (font, l) + 8.0f;
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.fillRect (line.withLeft (line.getRight() - w).withTrimmedRight (-4.0f));
            g.setColour (Skin::trace().withAlpha (0.9f));
            g.drawText (l, line, juce::Justification::topRight, false);
        }
        g.setColour (Skin::trace().withAlpha (0.7f));
        g.drawText (info.toUpperCase(), screen.reduced (10.0f, 5.0f), juce::Justification::bottomRight, false);
    }

    //==========================================================================
    // Posición de cada asa en la vista actual (ocultas las que no aplican) y su conversión inversa
    void placeHandles()
    {
        for (auto& h : handles) h->setVisible (false);
        const auto r = inner();
        if (r.isEmpty() || live) return; // LIVE: sin asas (es el audio real, no la simulación)
        const auto show = [this] (const char* id, juce::Point<float> c, int w = 22, int h = 22)
        {
            if (auto* hd = handle (id))
            {
                hd->setBounds (juce::Rectangle<int> (w, h).withCentre (c.roundToInt()));
                hd->setVisible (true);
            }
        };
        const auto cycleW = r.getWidth() / (float) cycles;
        if (view == osc1 || view == osc2 || view == osc3)
        {
            const auto o = spec (view);
            const auto shown = familyShown (view);
            if (shown == 1) // Osc 2 / Osc 3 sin nivel con su Wavetable: la posición y el nivel de la tabla
            {
                const auto rail = railBounds();
                const auto* posId = view == osc2 ? "osc2WtPosition" : "osc3WtPosition";
                const auto* wtLevelId = view == osc2 ? "osc2WtLevel" : "osc3WtLevel";
                show (posId, { rail.getCentreX(), rail.getBottom() - value (posId) * rail.getHeight() });
                show (wtLevelId, { r.getX() - 6.0f, yOf (r, value (wtLevelId)) }, 22, 16);
                return;
            }
            if (shown == 2) // su Sample: la vista general del fichero, sin asas
                return;
            if (view != osc3 && waveUsesPw (o.wave))
                show ("pulseWidth", { r.getX() + cycleW * edgeOf (o.wave, o.pw), r.getY() - 2.0f });
            if (o.wave == triangle && o.ratio > 0.0)
            {
                // Sym: en el pico del primer ciclo (fase 0,5); Rnd: en el valle al final de ese ciclo (fase 1). Arrastre vertical
                const auto xPeak = r.getX() + (float) (0.5 / o.ratio) * cycleW, xValley = r.getX() + (float) (1.0 / o.ratio) * cycleW;
                show (o.symId, { juce::jmin (xPeak, r.getRight()), yOf (r, o.level * sampleOsc (o, 0.5)) });
                show (o.roundId, { juce::jmin (xValley, r.getRight()), yOf (r, o.level * sampleOsc (o, 0.0)) + 18.0f });
            }
            show (levelId (view), { r.getX() - 6.0f, yOf (r, o.level) }, 22, 16);
            if (view == osc1 && (int) value ("unisonVoices") > 1)
                show ("unisonSpread", { r.getCentreX() + value ("unisonSpread") * r.getWidth() * 0.5f, plot().toFloat().getBottom() - 30.0f }, 16, 22);
            if (view == osc1 && waveUsesPw (o.wave))
                show ("pwmDepth", { r.getX() + cycleW * edgeOf (o.wave, juce::jlimit (0.05f, 0.95f, o.pw + value ("pwmDepth"))), r.getBottom() + 2.0f }, 16, 22);
            if ((view == osc2 || view == osc3) && o.ratio > 0.0)
                show (view == osc2 ? "osc2Semi" : "osc3Semi", { juce::jmin (r.getRight(), r.getX() + cycleW / (float) o.ratio), r.getBottom() + 2.0f }, 16, 22);
        }
        else if (view == wavetable)
        {
            const auto rail = railBounds();
            show ("wtPosition", { rail.getCentreX(), rail.getBottom() - value ("wtPosition") * rail.getHeight() });
        }
        else if (view == sample && sampleLength > 0)
        {
            const auto [x0, x1] = sampleSpan();
            show ("sampleStart", { x0, r.getY() - 4.0f }, 16, 24);
            show ("sampleLength", { x1, r.getBottom() + 4.0f }, 16, 24);
            show ("sampleLoop", { plot().toFloat().getX() + 34.0f, plot().toFloat().getY() + 16.0f }, 50, 20);
        }
        else if (view == string)
        {
            if (const auto m = mathModel(); m >= 0 && m <= 4) // Position y Pickup: solo los modelos de cuerda
            {
                const auto top = r.withHeight (r.getHeight() * 0.4f);
                const auto yS = juce::jmin (top.getBottom() - 6.0f, top.getCentreY() + 6.0f);
                show ("stringPick", { top.getX() + value ("stringPick") * top.getWidth(), yS - 28.0f });
                show ("stringPickup", { top.getX() + value ("stringPickup") * top.getWidth(), yS + 8.0f }, 16, 24);
            }
        }
        // Nivel de las vistas que no son osciladores: en el borde izquierdo, todo el alto = 0..100 % (en las de oscilador va a
        // la altura del pico de la traza, arriba)
        if (view == wavetable || view == sample || view == string || view == noise)
            if (auto* lv = levelId (view))
                show (lv, { r.getX() - 6.0f, view == noise ? yOf (r, value (lv)) : r.getBottom() - value (lv) * r.getHeight() }, 22, 16);
    }

    // Nivel de cada vista (nullptr en MIX)
    static const char* levelId (int v)
    {
        static const char* ids[] = { "osc1Level", "wtLevel", "sampleLevel", "stringLevel", "osc2Level", "subLevel", "noiseLevel", nullptr };
        return ids[juce::jlimit (0, (int) numViews - 1, v)];
    }
    // Decay de la cuerda (T60, 0,1-20 s) en escala logarítmica sobre el alto de la mitad inferior: arriba = largo
    static float decayY (juce::Rectangle<float> b, float t60)
    {
        return b.getBottom() - b.getHeight() * std::log (juce::jlimit (0.1f, 20.0f, t60) / 0.1f) / std::log (200.0f);
    }

    // Valor real del parámetro para la posición del ratón (coordenadas del WaveView); < 0 = sin cambio
    float valueAt (const juce::String& id, juce::Point<float> at) const
    {
        const auto r = inner();
        const auto cycleW = r.getWidth() / (float) cycles;
        if (id == "pulseWidth")
        {
            const auto e = juce::jlimit (0.0f, 1.0f, (at.x - r.getX()) / cycleW);
            return juce::jlimit (0.05f, 0.95f, spec (view).wave == square ? e : 1.0f - e);
        }
        if (id.endsWith ("TriSym") || id.endsWith ("TriRound")) // arriba = más; todo el alto del área = 0..100 %
            return juce::jlimit (0.0f, 1.0f, (r.getBottom() - at.y) / r.getHeight());
        if (id == "wtPosition" || id == "osc2WtPosition" || id == "osc3WtPosition")
        {
            const auto rail = railBounds();
            return juce::jlimit (0.0f, 1.0f, (rail.getBottom() - at.y) / rail.getHeight());
        }
        if (id == "sampleStart")
            return juce::jlimit (0.0f, 0.99f, (at.x - r.getX()) / r.getWidth());
        if (id == "sampleLength")
        {
            // Al borde derecho: 0 (el sample entero); si no, ms desde Start, dentro del rango del parámetro
            const auto frac = (at.x - r.getX()) / r.getWidth();
            if (frac >= 0.995f || sampleLength <= 0) return 0.0f;
            const auto ms = (frac - value ("sampleStart")) * (float) sampleLength / (float) sampleRate * 1000.0f;
            return juce::jlimit (1.0f, 2000.0f, ms);
        }
        if (levelId (view) != nullptr && id == levelId (view))
        {
            if (view == wavetable || view == sample || view == string)
                return juce::jlimit (0.0f, 1.0f, (r.getBottom() - at.y) / r.getHeight());
            return juce::jlimit (0.0f, 1.0f, (r.getCentreY() - at.y) / (r.getHeight() * 0.42f));
        }
        if (id == "unisonSpread")
            return juce::jlimit (0.0f, 1.0f, (at.x - r.getCentreX()) / (r.getWidth() * 0.5f));
        if (id == "pwmDepth") // solo el lado de arriba de PW: la banda es simétrica
        {
            const auto o = spec (view);
            const auto e = juce::jlimit (0.0f, 1.0f, (at.x - r.getX()) / cycleW);
            return juce::jlimit (0.0f, 0.45f, (o.wave == square ? e : 1.0f - e) - o.pw);
        }
        if (id == "osc2Semi" || id == "osc3Semi")
        {
            // Largo del primer ciclo -> relación con Osc 1 -> semitonos, quitando octava y Fine
            const auto semis = 12.0f * std::log2 (cycleW / juce::jmax (4.0f, at.x - r.getX()));
            const auto osc2 = id == "osc2Semi";
            return juce::jlimit (-12.0f, 12.0f, (float) juce::roundToInt (semis - 12.0f * value (osc2 ? "osc2Octave" : "osc3Octave")
                                                                          - value (osc2 ? "osc2Fine" : "osc3Fine") / 100.0f));
        }
        if (id == "stringDecay")
        {
            const auto b = r.withTrimmedTop (r.getHeight() * 0.5f);
            return juce::jlimit (0.1f, 20.0f, 0.1f * std::pow (200.0f, (b.getBottom() - at.y) / b.getHeight()));
        }
        if (id == "stringPick")
            return juce::jlimit (0.02f, 0.5f, (at.x - r.getX()) / r.getWidth());
        if (id == "stringPickup")
            return juce::jlimit (0.0f, 0.5f, (at.x - r.getX()) / r.getWidth());
        return -1.0f;
    }

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        if (live) // LIVE: un cuadro nuevo en cada tic (30 Hz)
            repaint (plot());
        // Repinta y recoloca las asas si cambia algún valor que se dibuja (automatización, perillas, presets)
        auto h = (std::uint64_t) view;
        for (const auto* id : watched)
            if (auto* v = s.getRawParameterValue (id))
                h = h * 1000003u ^ (std::uint64_t) (std::hash<float>{} (v->load()));
        h ^= (std::uint64_t) std::hash<juce::String>{} (koni.getWavetableName() + "|" + koni.getWavetableName (KoniSynthProcessor::wtOsc2)
                                                        + "|" + koni.getWavetableName (KoniSynthProcessor::wtOsc3))
           ^ (std::uint64_t) std::hash<juce::String>{} (koni.getSampleInfo (KoniSynthProcessor::sourceSample)) * 31u;
        h ^= (std::uint64_t) (koni.getParams().soloSource.load() + 2) << 56;
        if (h != lastHash)
        {
            lastHash = h;
            placeHandles();
            updatePost();
            repaint();
        }
    }

    static constexpr const char* watched[] = {
        "wave", "osc1Level", "unisonVoices", "unisonDetune", "unisonSpread", "pulseWidth", "pwmDepth", "drift", "osc1TriSym", "osc1TriRound",
        "osc2Wave", "osc2Level", "osc2Octave", "osc2Semi", "osc2Fine", "osc2WtPosition", "osc2WtTable", "osc2TriSym", "osc2TriRound",
        "osc3Wave", "subLevel", "osc3Octave", "osc3Semi", "osc3Fine", "osc3WtPosition", "osc3WtTable", "osc3TriSym", "osc3TriRound", "noiseColor", "noiseLevel",
        "osc2UnisonVoices", "osc2UnisonDetune", "osc2UnisonSpread", "osc3UnisonVoices", "osc3UnisonDetune", "osc3UnisonSpread",
        "noiseTone", "noiseBand", "noiseWidth",
        "wtTable", "wtLevel", "wtPosition", "sampleLevel", "sampleStart", "sampleLength", "sampleLoop", "sampleRoot",
        "stringLevel", "stringDecay", "stringBright", "stringPick", "stringPickup", "stringExcite", "stringDamping", "stringHarmonic",
        "stringBowPressure", "stringHammerFelt", "stringEbowDrive", "stringBuzz", "stringStiff", "stringTension", "reedEmbouchure", "reedNoise", "fluteJet", "fluteNoise",
        "brassLip", "brassSlide", "bandedShape", "bandedExcite", "shakerType", "shakerObjects", "shakerShake", "shakerTone", "malletHardness", "malletMass", "malletDamp",
        "osc1Mute", "wtMute", "sampleMute", "stringMute", "osc2Mute", "osc3Mute", "noiseMute",
        "osc2WtLevel", "osc2SampleLevel", "osc3WtLevel", "osc3SampleLevel", "osc2WtMute", "osc2SampleMute", "osc3WtMute", "osc3SampleMute",
        "filterOn", "filterMode", "cutoff", "resonance", "filterDrive", "filterCleanDrive", "filterSpread", "filterKey", "filterEnv",
        "filterSustain", "velToFilter", "lfoOn", "lfoTarget", "lfoDepth", "lfo2On", "lfo2Target", "lfo2Depth",
        "complexOn", "complexModSource", "modWave", "modRatio", "fmIndex", "amDepth", "timbre", "symmetry", "timbreMod", "modSync", "modLp", "modPhase", "modFixed", "modFixedHz", "foldModel" };

    KoniSynthProcessor& koni;
    APVTS& s;
    std::vector<std::unique_ptr<Handle>> handles;
    int view = osc1;
    std::array<std::vector<std::vector<float>>, KoniSynthProcessor::numWavetableSlots> frames; // por tabla: wtMain, wtOsc2, wtOsc3
    std::array<juce::String, KoniSynthProcessor::numWavetableSlots> tableName;
    juce::String sampleInfo;
    std::vector<std::pair<float, float>> overview;
    int sampleWidth = -1, sampleWhich = -1, sampleLength = 0;
    double sampleRate = 44100.0;
    float mixPeak = 0.0f;
    std::uint64_t lastHash = 0;
    bool showPost = true;                // interruptor POST FILTER (estado de la vista, no se guarda)
    bool mixPinned = false;              // MIX fijada con doble clic (estado de la vista, no se guarda)
    bool live = false, liveOutput = false; // vista LIVE y su punto (OUTPUT / ENGINE); estado de la vista, no se guarda
    std::vector<float> liveBuf;
    double liveFreq = 261.63;            // Do4 hasta la primera nota
    int liveNote = 60;
    float livePeak = 0.0f;
    std::vector<float> post;             // traza tras el filtro (vacía: sin filtro o vista no periódica)
    std::vector<float> postLo, postHi;   // la misma en los extremos del barrido de los LFO sobre el corte
    FilterSim::Settings postSettings;
};

// Mini display de la pestaña Math Model (a la derecha de sus mandos): la onda real con los ajustes actuales
// (MathPreviewCache): 2 periodos de Do4 a escala propia y la nota entera (envolvente mín./máx.), lado a lado si es ancho o
// uno sobre otro si es alto. Comprueba los ajustes a 10 Hz y repinta solo si cambian
class MathMiniView : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit MathMiniView (KoniSynthProcessor& p) : koni (p)
    {
        setTooltip ("The Math Model as it sounds with these settings (C4, velocity 100): two periods on the left, the whole "
                    "note on the right. Formula... shows the formula and a larger view.");
        startTimerHz (10);
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla: colores oscuros también en el skin claro
        const auto r = getLocalBounds().toFloat();
        g.setColour (Skin::black().withAlpha (0.55f));
        g.fillRoundedRectangle (r, 0.0f);
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::plain));
        if (cache.model < 0 || cache.wave.empty())
        {
            g.setColour (Skin::white().withAlpha (0.4f));
            g.drawText ("None: no model", r, juce::Justification::centred);
            return;
        }
        auto area = r.reduced (6.0f).withTrimmedTop (12.0f);
        g.setColour (Skin::white().withAlpha (0.6f));
        g.drawText ("C4  " + juce::String (cache.seconds, 1) + " S", r.reduced (6.0f, 2.0f).withHeight (12.0f), juce::Justification::left);
        const auto wide = area.getWidth() > area.getHeight() * 1.6f;
        const auto detailBox = (wide ? area.removeFromLeft (area.getWidth() * 0.4f) : area.removeFromTop (area.getHeight() * 0.5f)).reduced (2.0f);
        const auto overBox = area.reduced (2.0f);
        const auto trace = Skin::c (0xff42a2c8);
        const auto rate = KoniSynthProcessor::mathPreviewRate;
        const auto i0 = (size_t) (cache.detail * rate), count = (size_t) (2.0 / MathPreviewCache::note * rate);
        if (i0 + count <= cache.wave.size())
        {
            auto local = 1.0e-9f;
            for (size_t i = 0; i < count; ++i) local = juce::jmax (local, std::abs (cache.wave[i0 + i]));
            juce::Path p;
            for (size_t i = 0; i < count; ++i)
            {
                const auto x = detailBox.getX() + detailBox.getWidth() * (float) i / (float) (count - 1);
                const auto y = detailBox.getCentreY() - cache.wave[i0 + i] / local * 0.46f * detailBox.getHeight();
                if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            g.setColour (trace);
            g.strokePath (p, juce::PathStrokeType (1.6f));
        }
        const auto n = cache.wave.size();
        const auto columns = juce::jmax (2, (int) overBox.getWidth());
        const auto scale = 0.46f * overBox.getHeight() / cache.peak;
        g.setColour (trace.withAlpha (0.7f));
        for (int x = 0; x < columns; ++x)
        {
            const auto a0 = n * (size_t) x / (size_t) columns, a1 = juce::jmax (a0 + 1, n * (size_t) (x + 1) / (size_t) columns);
            auto lo = cache.wave[a0], hi = cache.wave[a0];
            for (auto i = a0; i < a1 && i < n; ++i) lo = juce::jmin (lo, cache.wave[i]), hi = juce::jmax (hi, cache.wave[i]);
            g.drawVerticalLine ((int) (overBox.getX() + (float) x), overBox.getCentreY() - hi * scale, overBox.getCentreY() - lo * scale + 1.0f);
        }
        if (cache.gate < cache.seconds)
        {
            g.setColour (Skin::white().withAlpha (0.35f));
            g.drawVerticalLine (juce::roundToInt (overBox.getX() + overBox.getWidth() * (float) (cache.gate / cache.seconds)), overBox.getY(), overBox.getBottom());
        }
    }

private:
    void timerCallback() override
    {
        if (isShowing() && cache.update (koni))
            repaint();
    }

    KoniSynthProcessor& koni;
    MathPreviewCache cache;
};
