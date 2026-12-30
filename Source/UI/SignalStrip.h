// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (JUCE, Skin, Widgets, AlgorithmDiagram y el
// procesador ya incluidos), justo antes del editor. No es una cabecera independiente.
#pragma once

//==============================================================================
// Tira SIGNAL: el recorrido de la señal del motor elegido (los 17), de sus capas a la salida, fija sobre el scroll con
// ENGINE acoplado (en su ventana flotante, la primera fila del motor). Nombres y orden: los del aparato o su documentación
// (revisión en User/UI/signal-strip-naming-review.md). Una regla para todas las fichas:
// - LED: estado. Si la ficha tiene interruptor, el clic en el LED lo conmuta (fuentes del Synth: Mute; Ctrl+clic, Solo).
// - Etiqueta: muestra sus controles (onShowControls: ventana anclada a la ficha con los mandos de su sección o de su
//   operador; en el Synth, las fuentes eligen su pestaña y Mixer / Sat abren su diálogo). Fichas de efectos: ese bloque
//   abierto y los demás plegados (onFxBlock; otro clic, vuelve el plegado anterior).
// - Barra bajo la ficha: solo niveles reales. Relleno normal (nivel), invertido (atenuación: TL) o desde el centro
//   (bipolar: Balance, EVOL); arrastre vertical como un campo de DAW (200 px el recorrido), rueda con la espera de
//   WheelGate, doble clic = valor por defecto, clic derecho = menú del parámetro (Reset, Set value, MIDI Learn). Es un
//   Slider real del mismo parámetro que el mando de su sección.
// - → serie; [ ] grupo en paralelo (contorno discontinuo); ⇒ disparo (patrón -> kit); "~" moduladores, a la derecha y
//   sin flecha: no están en el camino de la señal.
// El modelo se rehace a 10 Hz desde los parámetros; si cambia, se recoloca y se repinta. Las barras se crean al aparecer
// su parámetro y se reutilizan (std::map por ID)
class SignalStrip : public Section, public juce::TooltipClient, private juce::Timer
{
public:
    explicit SignalStrip (KoniSynthProcessor& p) : Section ({}), koni (p), s (p.apvts)
    {
        hideFrame();
        stretchToFill = true;
        startTimerHz (10);
    }

    // Alto en el panel (px lógicos): los grupos de fuentes del Synth (oscilador 18 + capas 18 + barras 14) y, centradas, las
    // fichas (26) con su barra debajo (18)
    static constexpr int preferredHeight = 64;

    std::function<void (int source)> onSourcePicked;           // Synth: Params::SourceIndex
    std::function<void()> onMixer, onSaturation;               // diálogo Mixer (botón SIGNAL) y módulo Saturation (Synth)
    std::function<bool()> inputActive;                         // hay entrada de audio (standalone: canales de entrada activos en
                                                               // Audio/MIDI config; plugin: el bus de entrada del host)
    // Mostrar los controles de una ficha: los de la sección que contiene el mando de anchorId, o la lista ids si la hay;
    // area = la ficha (coordenadas de esta tira)
    std::function<void (const juce::String& title, const juce::String& anchorId, const juce::StringArray& ids,
                        juce::Rectangle<int> area)> onShowControls;
    std::function<void (const juce::String& block)> onFxBlock; // ficha de efectos u OUTPUT: el rack desliza hasta ese bloque
    // Clic en la etiqueta de una ficha: el rack desliza hasta el módulo con el mando de anchor (o de ids[0])
    std::function<void (const juce::String& anchor, const juce::StringArray& ids)> onNavigate;
    void setRoutes (int n) { if (n != routes) { routes = n; refresh (true); } }
    void setSelectedSource (int k) { if (k != selectedSource) { selectedSource = k; repaint(); } }
    void setFocusedFx (const juce::String& block) { if (block != focusedFx) { focusedFx = block; refresh (true); } }

    float layoutWeight() const override { return 1.3f; }
    float naturalWidth() const override { return 300.0f; }

    void resized() override { refresh (true); }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (0.0f, 1.0f);
        g.setColour (Skin::c (0xff14171b).withAlpha (0.85f));
        g.fillRoundedRectangle (r, 0.0f);
        g.setColour (Skin::c (0xff3a434d));
        g.drawRoundedRectangle (r.reduced (0.5f), 0.0f, 1.0f);

        for (const auto& it : items)
        {
            if (it.type == Item::glyph)
            {
                g.setFont (juce::FontOptions (14.0f));
                g.setColour (Skin::white().withAlpha (0.5f));
                g.drawText (it.text, it.chip, juce::Justification::centred);
            }
            else if (it.type == Item::groupEnd)
            {
                g.setColour (Skin::white().withAlpha (0.3f));
                const float dash[] = { 3.0f, 3.0f };
                juce::Path p; p.addRoundedRectangle (it.chip, 0.0f);
                juce::Path dashed; juce::PathStrokeType (1.0f).createDashedStroke (dashed, p, dash, 2);
                g.fillPath (dashed);
            }
            else if (it.type == Item::divider)
            {
                g.setFont (juce::FontOptions (12.5f));
                g.setColour (Skin::white().withAlpha (0.45f));
                g.drawText (it.text, it.chip, juce::Justification::centredRight);
            }
            else if (it.type == Item::node)
                paintChip (g, it);
        }

        if (modsText.isNotEmpty() && modsArea.getWidth() > 60.0f)
        {
            g.setFont (juce::FontOptions (12.5f));
            g.setColour (Skin::white().withAlpha (0.6f));
            g.drawFittedText (modsText, modsArea.toNearestInt(), juce::Justification::centredRight, 2, 0.8f);
        }
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
            return;
        for (const auto& it : items)
        {
            if (it.type != Item::node || ! it.chip.contains (e.position))
                continue;
            if (ledArea (it).contains (e.position) && (it.ledToggle.isNotEmpty() || it.muteSource >= 0))
            {
                if (it.muteSource >= 0 && (e.mods.isCtrlDown() || e.mods.isCommandDown()))
                {
                    auto& solo = koni.getParams().soloSource; // Solo: estado de la sesión (no es parámetro)
                    solo.store (solo.load() == it.muteSource ? -1 : it.muteSource);
                    refresh (true);
                }
                else
                    toggleParam (it.muteSource >= 0 ? juce::String (mutes[(size_t) it.muteSource]) : it.ledToggle);
                return;
            }
            switch (it.action)
            {
                case pickSource:
                    selectedSource = it.source;
                    if (onSourcePicked) onSourcePicked (it.source);
                    repaint();
                    break;
                case mixer:      if (onMixer) onMixer(); break;
                case saturation: if (onSaturation) onSaturation(); break;
                case controls:
                    if (onNavigate) onNavigate (it.anchor, it.ids);
                    break;
                case fxBlock:    if (onFxBlock) onFxBlock (it.anchor); break;
                default: break;
            }
            return;
        }
    }

    // Doble clic en la etiqueta: los controles de la ficha en una ventana anclada a ella (sin mover el rack)
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        for (const auto& it : items)
            if (it.type == Item::node && it.chip.contains (e.position) && ! ledArea (it).contains (e.position)
                && (it.action == controls || it.action == pickSource) && onShowControls)
            {
                const auto anchor = it.action == pickSource ? juce::String (levelsOf (it.source)) : it.anchor;
                onShowControls (it.title.isNotEmpty() ? it.title : it.text, anchor, it.ids, it.chip.toNearestInt());
                return;
            }
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        auto hand = false;
        for (const auto& it : items)
            if (it.type == Item::node && it.chip.contains (e.position)
                && (it.action != none || ((it.ledToggle.isNotEmpty() || it.muteSource >= 0) && ledArea (it).contains (e.position))))
                hand = true;
        setMouseCursor (hand ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    }
    void mouseExit (const juce::MouseEvent&) override { setMouseCursor (juce::MouseCursor::NormalCursor); }

    juce::String getTooltip() override
    {
        const auto p = getMouseXYRelative().toFloat();
        for (const auto& it : items)
            if (it.type == Item::node && it.chip.contains (p))
            {
                juce::String t = it.tip;
                if (it.muteSource >= 0)
                    t << " LED: lit while it plays, with its level above 0 (amber = Solo, M = muted). Click it to turn the source off (M) or on again, at any level; Ctrl+click to solo.";
                else if (it.ledToggle.isNotEmpty())
                    t << " Click the LED to turn it on or off.";
                if (it.action == controls || it.action == pickSource) t << " Click the name: go to its module; double-click: its controls here.";
                if (it.action == fxBlock) t << " Click: go to this block.";
                return t;
            }
        return "SIGNAL: the path of the sound in this engine. LED = on/off (click it to switch), name = go to its module "
               "(double-click: its controls), bar = its level.";
    }

private:
    enum Action { none, pickSource, mixer, saturation, controls, fxBlock };
    enum BarKind { level = 0, attenuation = 1, bipolar = 2, vertical = 3 };

    struct Item
    {
        enum Type { node, glyph, groupBegin, groupEnd, divider } type = node;
        juce::String text, tip, title;
        int led = -1;             // -1 sin LED, 0 apagado, 1 encendido, 2 solo (ámbar)
        juce::String ledToggle;   // interruptor que conmuta el LED
        int muteSource = -1;      // Synth: fuente cuyo Mute conmuta el LED (Ctrl: Solo)
        bool muted = false;       // con Mute: una "M" en el sitio del LED y el nombre atenuado, como en las pestañas
        int action = none;
        int source = -1;          // Synth: Params::SourceIndex (pickSource)
        juce::String anchor;      // controls: mando cuya sección se muestra; fxBlock: nombre del bloque
        juce::StringArray ids;    // controls: lista explícita (operadores)
        juce::StringArray levels; // barras bajo la ficha (varias: los 20 registros del ANS)
        int barKind = level;
        float dbPerStep = 0.0f;   // atenuación con pasos de dB conocidos: el texto de la barra en dB
        bool carrier = false;     // operador portador: borde de acento
        bool raised = false;      // ficha de acción con relieve
        bool small = false;       // letra menor (efectos, moduladores)
        bool underLabel = false;  // fuera de la cadena: bajo el rótulo SIGNAL
        bool atLabel = false;     // el botón "SIGNAL (LED) IN" del Mixer, al principio de la tira (desde x = 8 px)
        bool belowPrev = false;   // bajo la ficha anterior, en la fila de las barras (el modulador del Complex: son una unidad)
        bool badge = false;       // modulador: borde de puntos
        bool focused = false;     // ficha de efectos con su bloque en primer plano
        int stack = -1;           // fichas seguidas con el mismo número: una pila vertical (fuentes de un oscilador), con
                                  // la barra de nivel a la derecha del nombre
        juce::Rectangle<float> chip, bar;
    };

    struct Bar
    {
        juce::Slider slider;
        std::unique_ptr<APVTS::SliderAttachment> attachment;
        std::unique_ptr<ParamMenu> menu;
    };

    // Fichas con barra debajo, centradas en el alto (84: 18 + 26 + 4 + 18 + 18); pilas, del borde superior al inferior
    static constexpr float chipTop = 8.0f, chipH = 26.0f, barGap = 4.0f, barH = 18.0f;
    // Grupo de un oscilador del Synth (stack): arriba, el oscilador con su barra a la derecha (el protagonista); debajo, sus
    // capas (WT, SMP, MATH) una al lado de otra, cada una con su barra debajo
    static constexpr float stackTop = 5.0f, stackMainH = 18.0f, stackRowH = 18.0f, stackBarH = 14.0f, stackGap = 2.0f;
    // Parámetro de nivel de una fuente del Synth (Params::SourceIndex): ancla de su ventana de controles
    static const char* levelsOf (int k)
    {
        static const char* ids[] = { "osc1Level", "wtLevel", "sampleLevel", "stringLevel", "osc2Level", "subLevel", "noiseLevel",
                                     "osc2WtLevel", "osc2SampleLevel", "osc3WtLevel", "osc3SampleLevel" };
        return ids[juce::jlimit (0, 10, k)];
    }
    static inline const char* mutes[] = { "osc1Mute", "wtMute", "sampleMute", "stringMute", "osc2Mute", "osc3Mute", "noiseMute",
                                          "osc2WtMute", "osc2SampleMute", "osc3WtMute", "osc3SampleMute" };

    float value (const juce::String& id) const
    {
        auto* v = s.getRawParameterValue (id);
        jassert (v != nullptr); // ID de la tira que no existe en Layout.h
        return v != nullptr ? v->load() : 0.0f;
    }
    juce::String text (const juce::String& id) const { auto* p = s.getParameter (id); return p != nullptr ? p->getCurrentValueAsText() : juce::String(); }
    bool on (const juce::String& id) const { return value (id) > 0.5f; }

    void toggleParam (const juce::String& id)
    {
        if (auto* p = s.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f);
            p->endChangeGesture();
        }
    }

    // Parámetros cuyo ID empieza por prefix seguido de una letra (operadores: "fm3" -> fm3Coarse..., no fm30), en el orden
    // de Layout.h
    juce::StringArray withPrefix (const juce::String& prefix) const
    {
        juce::StringArray ids;
        for (auto* p : koni.getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            {
                const auto id = rp->getParameterID();
                if (id.startsWith (prefix) && id.length() > prefix.length() && juce::CharacterFunctions::isLetter (id[prefix.length()]))
                    ids.add (id);
            }
        return ids;
    }

    //==========================================================================
    // Modelo
    std::vector<Item> build()
    {
        std::vector<Item> v;
        modsText = {};
        const auto arrow = juce::String::fromUTF8 ("\xe2\x86\x92"), trigger = juce::String::fromUTF8 ("\xe2\x87\x92");
        const auto glyph = [&] (const juce::String& t) { Item i; i.type = Item::glyph; i.text = t; v.push_back (i); };
        const auto begin = [&] { Item i; i.type = Item::groupBegin; v.push_back (i); };
        const auto end = [&] { Item i; i.type = Item::groupEnd; v.push_back (i); };
        // Ficha: etiqueta que muestra los controles de la sección de 'anchor' (vacío: sin acción); LED; barras opcionales
        const auto chip = [&] (const juce::String& label, int led, const juce::String& anchor, const juce::String& tip) -> Item&
        {
            Item i; i.text = label; i.led = led; i.tip = tip; i.anchor = anchor;
            i.action = anchor.isNotEmpty() ? controls : none;
            v.push_back (i);
            return v.back();
        };
        // Ficha con interruptor: LED = el interruptor (clic en él, lo conmuta)
        const auto switched = [&] (const juce::String& label, const juce::String& id, const juce::String& anchor, const juce::String& tip) -> Item&
        {
            auto& i = chip (label, on (id) ? 1 : 0, anchor, tip);
            i.ledToggle = id;
            return i;
        };
        const auto withBar = [] (Item& i, const juce::String& id, int kind = level, float dbStep = 0.0f) -> Item&
        {
            i.levels.add (id); i.barKind = kind; i.dbPerStep = dbStep;
            return i;
        };
        // Moduladores: a la derecha, tras "MOD", sin flecha
        std::vector<Item> mods;
        const auto modBadge = [&] (const juce::String& label, const juce::String& toggleId, const juce::String& anchor, const juce::String& tip)
        {
            Item i; i.text = juce::String ("~") + label; i.badge = true; i.small = true; i.tip = tip; i.anchor = anchor;
            i.action = anchor.isNotEmpty() ? controls : none;
            if (toggleId.isNotEmpty()) { i.led = on (toggleId) ? 1 : 0; i.ledToggle = toggleId; }
            mods.push_back (i);
        };
        const auto opList = [&] (const juce::String& prefix, int n, const juce::String& title) -> Item&
        {
            auto& i = chip ("OP" + juce::String (n), -1, {}, title);
            i.action = controls; i.ids = withPrefix (prefix + juce::String (n)); i.title = "OP" + juce::String (n);
            return i;
        };

        // "SIGNAL (LED) IN": el botón del Mixer (todos los motores: Input, las fuentes del Synth y Master, con sus medidores).
        // LED encendido solo si hay entrada de audio activa y Monitor > 0 (la entrada se oye por la cadena de efectos); en
        // ningún otro caso (el vocoder o la llave del compresor no lo encienden)
        {
            Item i;
            i.text = "SIGNAL";
            i.led = inputActive != nullptr && inputActive() && value ("inputMonitor") > 0.0f ? 1 : 0;
            i.action = mixer; i.raised = true; i.small = true; i.atLabel = true;
            i.tip = "Mixer: input gain and monitor, the sources (Synth) and the master, with input and output meters. LED: the audio "
                    "input is active (Audio/MIDI config, or the host's input) and Monitor is above 0 %.";
            v.push_back (i);
        }
        glyph (arrow);

        const auto engine = (int) value ("engine");
        switch (engine)
        {
            case 0: buildSynth (v, glyph, begin, end); break;
            case 1: // Theremin: osciladores fijo + variable -> mezclador heterodino (Tone) -> VCA de la antena de volumen
                chip ("Oscillators " + text ("thereminModel"), -1, "thereminModel",
                      "Fixed and variable oscillators beating together (heterodyne), model shown; Tone shapes the waveform (" + text ("thereminTone") + ").");
                glyph (arrow);
                {
                    auto& vol = withBar (chip ("Volume", value ("thereminVolume") > 0.0f ? 1 : 0, "thereminModel",
                                               "The volume antenna: played with the pad, the keys or MIDI. The bar shows it (read-only)."),
                                         "thereminVolume");
                    vol.title = "Theremin";
                }
                modBadge ("LFO", "lfoOn", "lfoRate", "LFO 1: vibrato or tremolo (" + text ("lfoTarget") + ").");
                break;
            case 2: // Casio VL-1: melodía y ritmo -> Balance -> filtro de salida
                begin();
                chip ("Melody " + text ("vl1Sound"), 1, "vl1Sound", "Melody voice (sound shown).");
                chip ("Rhythm " + text ("vl1Rhythm"), on ("vl1Rhythm") ? 1 : 0, "vl1Rhythm", "Rhythm (pattern shown): LED lit when one is chosen.");
                end();
                glyph (arrow);
                withBar (chip ("Balance", -1, "vl1Balance", "Balance between melody and rhythm, as on the VL-1 (centre = equal)."), "vl1Balance", bipolar);
                glyph (arrow);
                chip ("Output filter", -1, {}, "The VL-1's fixed output filter (RC and 800 Hz low-pass).");
                break;
            case 3:
                if ((int) value ("styloModel") == 2) // Gen X-2: OSC, -1, -2 -> FILTER -> DELAY; ENV y LFO modulan
                {
                    begin();
                    chip (on ("genxPwm") ? "OSC X" : "OSC", -1, "genxPwm", "Main oscillator (X = pulse-width modulation on).");
                    switched ("-1", "genxSub1", "genxPwm", "Sub-oscillator one octave down.");
                    switched ("-2", "genxSub2", "genxPwm", "Sub-oscillator two octaves down.");
                    end();
                    glyph (arrow);
                    chip ("FILTER", -1, "genxCutoff", "Resonant low-pass filter (" + text ("genxCutoff") + ").");
                    glyph (arrow);
                    withBar (switched ("DELAY", "genxDelay", "genxLevel", "Delay; the bar is its level."), "genxLevel");
                    modBadge ("ENV", {}, "genxCutoff", "Attack / decay envelope (pitch and filter).");
                    modBadge ("LFO", {}, "genxCutoff", "LFO.");
                }
                else
                {
                    chip ("Oscillator", 1, "styloModel", (int) value ("styloModel") == 1 ? "Pulse oscillator of the S-1 (40 % pulse, measured)."
                                                                                       : "Stylus oscillator of the 1968 Stylophone.");
                    glyph (arrow);
                    chip ("Output: " + text ("styloOutput"), -1, "styloOutput", "The built-in speaker or the line output.");
                    modBadge ("Vibrato", "styloVibrato", "styloModel", "Vibrato switch.");
                }
                break;
            case 4: // Omnichord: ritmo, bajo, acorde y la placa (strumplate) en paralelo
                begin();
                withBar (chip ("Rhythm", (on ("omniRhythm") || on ("omniRhythm2")) && value ("omniRhythmLevel") > 0.0f ? 1 : 0, "omniRhythm",
                               "Rhythm (" + text ("omniRhythm") + (on ("omniRhythm2") ? " + " + text ("omniRhythm2") : juce::String())
                                   + "); the bar is its level."), "omniRhythmLevel");
                withBar (chip ("Bass", value ("omniBassLevel") > 0.0f ? 1 : 0, "omniBassLevel", "Auto bass; the bar is its level."), "omniBassLevel");
                withBar (chip ("Chord", value ("omniChordLevel") > 0.0f ? 1 : 0, "omniChordLevel", "Chord; the bar is its level."), "omniChordLevel");
                withBar (chip ("Strumplate", value ("omniHarpLevel") > 0.0f ? 1 : 0, "omniHarpLevel", "The touch plate (strumplate); the bar is its level."), "omniHarpLevel");
                end();
                break;
            case 5: // Drum Machine: el patrón dispara el kit
                chip ("Pattern " + text ("drumPattern"), on ("drumPattern") ? 1 : 0, "drumPattern", "Rhythm pattern: LED lit while one runs.");
                if (on ("drumPattern2"))
                {
                    glyph ("+");
                    chip ("Pattern 2 " + text ("drumPattern2"), 1, "drumPattern2", "Second pattern, played on top.");
                }
                glyph (trigger);
                chip (text ("drumModel"), 1, "drumModel", "The drum kit: the pattern and the keys trigger its instruments (Accent in its controls).");
                break;
            case 6: // DX7: OP6..OP1 según el algoritmo -> DAC
            {
                const auto alg = juce::jlimit (1, 32, (int) value ("fmAlgorithm"));
                const auto graph = AlgorithmGraph::dx7 (alg - 1);
                begin();
                for (int op = 6; op >= 1; --op)
                {
                    const auto carrier = std::find (graph.carriers.begin(), graph.carriers.end(), op) != graph.carriers.end();
                    auto& i = withBar (opList ("fm", op, juce::String ("Operator ") + juce::String (op) + (carrier ? ": carrier, OUTPUT LEVEL is its volume."
                                                                                                                   : ": modulator, OUTPUT LEVEL is its brightness.")),
                                       "fm" + juce::String (op) + "Level");
                    i.carrier = carrier;
                }
                end();
                glyph (arrow);
                chip ("ALG " + juce::String (alg) + "  FB " + text ("fmFeedback"), -1, "fmAlgorithm", "Algorithm (carriers have an accent border) and feedback.");
                glyph (arrow);
                chip ("DAC " + text ("fmMode"), -1, "fmMode", "Output: DX7 (12-bit DAC) or Clean.");
                break;
            }
            case 7: buildChip (v, glyph, begin, end, chip, switched); break;
            case 8: // Polivoks: rótulos del panel de exportación (rusynth/polivoks.htm): OSC 1, OSC 2, MIXER, FILTER,
                    // AMPLIFIER, MODULATOR
                begin();
                withBar (chip ("OSC 1", value ("pvMix1") > 0.0f ? 1 : 0, "pvMix1", "Oscillator 1; the bar is its mix level (above 50 % it drives the filter)."), "pvMix1");
                withBar (chip ("OSC 2", value ("pvMix2") > 0.0f ? 1 : 0, "pvMix2", "Oscillator 2; the bar is its mix level (above 50 % it drives the filter)."), "pvMix2");
                withBar (chip ("Noise", value ("pvNoise") > 0.0f ? 1 : 0, "pvNoise", "Noise; the bar is its mix level."), "pvNoise");
                end();
                glyph (arrow);
                chip ("FILTER " + text ("pvFilterMode"), -1, "pvCutoff", "Filter, low-pass or band-pass.");
                glyph (arrow);
                chip ("AMPLIFIER", -1, "pvAAttack", "Amplifier with its envelope.");
                modBadge ("MODULATOR", {}, "pvLfoRate", "The modulator (LFO).");
                modBadge ("EG", {}, "pvFAttack", "Filter and amp envelopes.");
                break;
            case 9: // ANS: discos de tonos -> partitura -> 20 registros
            {
                chip ("Tone discs", -1, {}, "The optical generator: 720 pure tones.");
                glyph (arrow);
                chip ("Score " + text ("ansScore"), 1, "ansScore", "The glass plate (score) that masks the tones.");
                glyph (arrow);
                auto& regs = chip ("Registers", -1, "ansReg1", "The 20 register amplifiers (half-octave bands): the bars are their levels.");
                for (int k = 1; k <= 20; ++k) regs.levels.add ("ansReg" + juce::String (k));
                regs.barKind = vertical;
                break;
            }
            case 10: buildMegaDrive (v, glyph, begin, end, chip, opList, withBar); break;
            case 11: // SNES: BRR -> ADSR/GAIN -> VOL -> [MVOL || ECHO] -> DAC -> filtro
                chip (on ("snesNoise") ? juce::String ("Noise") : "BRR " + text ("snesSource"), 1, "snesSource",
                      "Voice source: a BRR sample, or the noise generator (NON).");
                glyph (arrow);
                chip (text ("snesEnvMode") == "ADSR" ? juce::String ("ADSR") : "GAIN " + text ("snesEnvMode"), -1, "snesEnvMode", "Envelope: ADSR or GAIN.");
                glyph (arrow);
                withBar (chip ("VOL", -1, "snesVolume", "Voice volume."), "snesVolume");
                glyph (arrow);
                begin();
                withBar (chip ("MVOL", -1, "snesMainVolume", "Main volume (dry)."), "snesMainVolume");
                withBar (switched ("ECHO", "snesEcho", "snesEvol", "Echo (EON, EDL, EFB, FIR); the bar is EVOL, the echo volume (negative inverts)."),
                         "snesEvol", bipolar);
                end();
                glyph (arrow);
                chip ("DAC " + text ("snesDac"), -1, "snesDac", "Digital-to-analog stage.");
                glyph (arrow);
                switched ("Filter", "snesFilter", "snesDac", "The console's analog output filter.");
                break;
            case 12: // N64: onda -> envolvente -> volumen -> [seco || FX] -> AI -> DAC
                chip ("Wave " + text ("n64Source") + (on ("n64Adpcm") ? " VADPCM" : ""), 1, "n64Source", "Wavetable source (VADPCM when lit in its section).");
                glyph (arrow);
                chip ("Envelope", -1, "n64Attack", "Volume envelope.");
                glyph (arrow);
                withBar (chip ("Volume", -1, "n64Volume", "Voice volume."), "n64Volume");
                glyph (arrow);
                withBar (chip ("FX " + text ("n64Fx"), on ("n64Fx") ? 1 : 0, "n64Fx", "Effect bus (libultra); the bar is the send (fxMix)."), "n64FxMix");
                glyph (arrow);
                chip ("AI " + text ("n64OutputRate") + " " + text ("n64Dac"), -1, "n64OutputRate", "Audio interface: output rate and DAC.");
                break;
            case 13: buildOpl (v, glyph, begin, end, chip, switched, opList, withBar); break;
            case 14: // MT-32: partes -> reverb -> DAC
                chip (on ("mt32Multi") ? juce::String ("Parts 1-8 + Rhythm")
                                       : (on ("mt32Mode") ? juce::String ("Rhythm Part") : "Part " + text ("mt32Part") + ": " + text ("mt32Program")),
                      -1, "mt32Mode", "LA synthesis: the parts that play (Multitimbral: all parts by MIDI channel).");
                glyph (arrow);
                switched ("Reverb", "mt32Reverb", "mt32Reverb", "The MT-32's own reverb.");
                glyph (arrow);
                chip ("DAC " + text ("mt32Dac"), -1, "mt32Dac", "DAC emulation.");
                break;
            case 15: // GUS: patches en RAM -> GF1 (voces activas, frecuencia de salida) -> filtro de salida
            {
                chip ("Patches " + text ("gusRam"), 1, "gusRam", "The patches (.PAT) loaded in the card's RAM.");
                glyph (arrow);
                // Frecuencia de salida del GF1: 1 000 000 / (1,619695497 · voces activas) Hz (SDK 2.01, ULTRADOC/LOWSRC.DOC:322-341):
                // 14 voces = 44,1 kHz, 32 = 19,3 kHz
                const auto voices = juce::jlimit (14, 32, (int) value ("gusVoices"));
                const auto khz = 1000.0 / (1.619695497 * voices);
                chip ("GF1 " + juce::String (voices) + " voices " + juce::String (khz, 1) + " kHz", -1, "gusVoices",
                      "The GF1 chip: the number of active voices sets its output rate.");
                glyph (arrow);
                chip ("Output filter", -1, {}, "The card's output filter.");
                break;
            }
            case 17: // Minimoog Model D: rótulos del panel (OSCILLATOR BANK, MIXER, MODIFIERS: FILTER y LOUDNESS CONTOUR)
                begin();
                for (int o = 1; o <= 3; ++o)
                {
                    const juce::String n (o), vol ("mmVol" + n);
                    withBar (chip ("OSC " + n, on ("mmOn" + n) && value (vol) > 0.0f ? 1 : 0, vol,
                                   "Oscillator " + n + "; the bar is its mixer volume (two sources above 5 overdrive the filter)."), vol);
                }
                withBar (chip ("Noise", on ("mmNoiseOn") && value ("mmNoise") > 0.0f ? 1 : 0, "mmNoise", "Noise; the bar is its mixer volume."), "mmNoise");
                withBar (chip ("Ext", on ("mmExtOn") && value ("mmExt") > 0.0f ? 1 : 0, "mmExt",
                               "External input (or the output, with Output Feedback); the bar is its volume."), "mmExt");
                end();
                glyph (arrow);
                chip ("FILTER", -1, "mmCutoff", "The 24 dB/oct transistor ladder filter, with its contour.");
                glyph (arrow);
                chip ("LOUDNESS", -1, "mmLAttack", "The amplifier with the loudness contour.");
                modBadge ("MOD", "mmOscMod", "mmModMix", "Modulation: oscillator 3 and noise through the MOD wheel.");
                break;
            case 19: // Aelita: las tres voces (o las octavas del unísono) -> filtro -> volumen
            {
                const auto isUnison = on ("aeUnison");
                static constexpr std::array<const char*, 3> octaves { "2'", "4'", "8'" };
                begin();
                for (size_t voice = 0; voice < octaves.size(); ++voice)
                {
                    const auto volume = AelitaParams::voiceId ("Vol", voice);
                    const auto sounds = on (AelitaParams::voiceId ("On", voice)) && value (volume) > 0.0f;
                    const auto label = isUnison ? juce::String (octaves[voice])
                                                : "VOICE " + juce::String ((int) voice + 1);
                    withBar (chip (label, sounds ? 1 : 0, volume, "The bar is its volume in the mix."), volume);
                }
                if (isUnison)
                    withBar (chip ("16'", value ("aeVol16") > 0.0f ? 1 : 0, "aeVol16",
                                   "The bar is its volume in the mix."), "aeVol16");
                end();
                glyph (arrow);
                chip ("FILTER", -1, "aeCutoff", "The 24 dB/oct transistor ladder filter, with the timbre envelope.");
                glyph (arrow);
                chip ("VOLUME", -1, "aeAttack", "The amplifier with the volume envelope and the pedal.");
                break;
            }
            case 20: // Alisa: generadores -> filtro -> volumen. La 1377 tiene uno, sin mezclador; la 1387, dos y ruido
            {
                begin();
                if (value ("alModel") == (float) Alisa::Model::alisa1377)
                    chip ("GENERATOR", -1, "alTune", "One oscillator: the waves pressed are averaged.");
                else
                {
                    const auto source = [&] (const char* label, const char* id)
                    {
                        const auto tooltip = "The bar is its level in the mixer.";
                        withBar (chip (label, value (id) > 0.0f ? 1 : 0, id, tooltip), id);
                    };
                    source ("GEN 1", "alMix1");
                    source ("GEN 2", "alMix2");
                    source ("NOISE", "alNoise");
                }
                end();
                glyph (arrow);
                chip ("FILTER", -1, "alCutoff", "The low-pass filter, with its contour.");
                glyph (arrow);
                chip ("OUTPUT", -1, "alAAttack", "The amplifier with its contour.");
                break;
            }
            case 21: // Bass Station: mezcla de los dos osciladores -> filtro -> volumen
                begin();
                chip ("OSC 1", -1, "bsOsc1Wave", "Oscillator 1. Mix sets how much of each one sounds.");
                chip ("OSC 2", -1, "bsOsc2Wave", "Oscillator 2. Mix sets how much of each one sounds.");
                chip ("EXT", on ("bsExternal") ? 1 : 0, "bsExternal", "The audio input, with Mix towards 0.");
                end();
                glyph (arrow);
                chip ("FILTER", -1, "bsCutoff", "The low-pass filter, moved by the LFO and envelope 2.");
                glyph (arrow);
                chip ("AMP", -1, "bsEnv1Attack", "The amplifier with envelope 1.");
                break;
            case 18: // DDSP: familia -> red (articulación) -> [armónicos || ruido] -> salida
                chip (text ("ddspFamily"), 1, "ddspFamily", "Family of the loaded model that plays.");
                glyph (arrow);
                chip ("NETWORK", -1, "ddspEffort", "The neural network: pitch, loudness and articulation in, 80 harmonics and 65 noise bands out, 50 times per second.");
                glyph (arrow);
                begin();
                withBar (chip ("Harmonics", -1, "ddspHarmonics", "Harmonic oscillator bank; the bar is the number of harmonics."), "ddspHarmonics");
                withBar (chip ("Noise", -1, "ddspNoise", "Filtered noise (breath, bow, air); the bar is its level."), "ddspNoise");
                end();
                glyph (arrow);
                switched ("Ensemble", "ddspEnsOn", "ddspEnsSize", "Several performers per note, or SATB parts.");
                break;
            default:
                chip ("Firmware", 1, {}, "The emulated FM-1: its firmware makes the sound.");
                break;
        }

        // Cola común: efectos en el orden de la cadena y OUTPUT con el Gain
        glyph (arrow);
        static const char* groupNames[] = { "COLOR", "AMPLIFIER", "DYNAMICS", "MOD FX", "ENSEMBLE", "SPACE" };
        static const char* groupShort[] = { "CLR", "AMP", "DYN", "MOD", "ENS", "SPC" };
        static const std::vector<std::vector<const char*>> groupOn = { { "crushOn", "formantOn", "tubeOn", "eqOn" }, { "ampOn" },
            { "transOn", "compOn" }, { "phaserOn", "flangerOn", "fshiftOn" }, { "chorusOn", "leslieOn" }, { "echoOn", "ambientOn", "springOn" } };
        for (const auto grp : koni.getFxOrder())
        {
            Item i;
            i.text = shortFx ? groupShort[grp] : groupNames[grp];
            i.led = 0;
            for (const auto* id : groupOn[(size_t) grp]) if (on (id)) i.led = 1;
            i.action = fxBlock; i.anchor = groupNames[grp]; i.raised = true; i.small = true; i.focused = focusedFx == groupNames[grp];
            i.tip = juce::String (groupNames[grp]) + " effects: LED lit when one of them is on. The order of the chain changes by "
                    "dragging an effects block tab (or right-clicking it).";
            v.push_back (i);
        }
        glyph (arrow);
        {
            // MEDIA FX: etapa fija tras la cadena, antes del máster
            Item i;
            i.text = shortFx ? "MED" : "MEDIA FX";
            i.led = on ("mediaOn") ? 1 : 0;
            i.action = fxBlock; i.anchor = "MEDIA FX"; i.raised = true; i.small = true; i.focused = focusedFx == "MEDIA FX";
            i.tip = "MEDIA FX: the whole mix recorded on tape, vinyl... after the effects chain. Its place is fixed. LED lit when on.";
            v.push_back (i);
        }
        glyph (arrow);
        {
            Item i;
            i.text = "OUTPUT"; i.levels.add ("outputGain");
            i.action = fxBlock; i.anchor = "OUTPUT"; i.raised = true; i.small = true; i.focused = focusedFx == "OUTPUT";
            i.tip = "Output: master gain, mono and limiter. The bar is the master Gain.";
            v.push_back (i);
        }
        if (! mods.empty())
        {
            Item d; d.type = Item::divider; d.text = "MOD";
            v.push_back (d);
            for (auto& m : mods) v.push_back (m);
        }
        return v;
    }

    template <typename Glyph, typename Begin, typename End>
    void buildSynth (std::vector<Item>& v, Glyph&& glyph, Begin&& begin, End&& end)
    {
        static const char* names[] = { "Osc 1", "Wavetable", "Sample", "Math Model", "Osc 2", "Osc 3", "Noise", "Osc 2 Wavetable", "Osc 2 Sample",
                                       "Osc 3 Wavetable", "Osc 3 Sample" };
        // Nombre dentro de su pila (la pila ya dice de qué oscilador es)
        static const char* stackNames[] = { "Osc 1", "WT", "SMP", "MATH", "Osc 2", "Osc 3", "Noise", "WT", "SMP", "WT", "SMP" };
        static const char* levels[] = { "osc1Level", "wtLevel", "sampleLevel", "stringLevel", "osc2Level", "subLevel", "noiseLevel",
                                        "osc2WtLevel", "osc2SampleLevel", "osc3WtLevel", "osc3SampleLevel" };
        const auto solo = koni.getParams().soloSource.load();
        const auto arrow = juce::String::fromUTF8 ("\xe2\x86\x92"), back = juce::String::fromUTF8 ("\xe2\x86\x90");
        // Capa vacía, sea cual sea su nivel: Wavetable sin tabla (None, o User File sin fichero), Sample sin fichero cargado,
        // Math Model en None
        const auto empty = [&] (int k)
        {
            switch (k)
            {
                case Params::srcWavetable:  return ! koni.hasWavetable (KoniSynthProcessor::wtMain);
                case Params::srcOsc2Wt:     return ! koni.hasWavetable (KoniSynthProcessor::wtOsc2);
                case Params::srcOsc3Wt:     return ! koni.hasWavetable (KoniSynthProcessor::wtOsc3);
                case Params::srcSample:     return ! koni.hasSample (KoniSynthProcessor::sourceSample);
                case Params::srcOsc2Sample: return ! koni.hasSample (KoniSynthProcessor::osc2Sample);
                case Params::srcOsc3Sample: return ! koni.hasSample (KoniSynthProcessor::osc3Sample);
                case Params::srcString:     return value ("stringExcite") < 0.5f;
                default:                    return false;
            }
        };
        // LED de una fuente, la regla de las pestañas (SourceTabs::sounding): encendido si suena, con nivel > 0 y sin Mute; con
        // Solo, ámbar la del Solo y apagadas las demás; apagado si la capa está vacía. El clic conmuta el Mute con cualquier
        // nivel: a nivel 0 el LED sigue apagado y lo que se ve es la "M"
        const auto source = [&] (int k, const juce::String& tipText, int stack = -1)
        {
            Item i; i.text = stack >= 0 ? stackNames[k] : names[k]; i.action = pickSource; i.source = k; i.levels.add (levels[k]);
            i.muteSource = k; i.tip = tipText; i.stack = stack; i.small = stack >= 0;
            const auto isEmpty = empty (k);
            i.muted = value (mutes[k]) > 0.5f;
            i.led = isEmpty ? 0 : solo >= 0 ? (solo == k ? 2 : 0) : (! i.muted && value (levels[k]) > 0.0f ? 1 : 0);
            if (isEmpty)
                i.tip << (k == Params::srcString ? " Off: no model chosen (None)."
                          : k == Params::srcSample || k == Params::srcOsc2Sample || k == Params::srcOsc3Sample ? " Off: no sample loaded."
                          : " Off: no table (None, or User File without a file).");
            v.push_back (i);
        };
        const auto sourceTip = [] (int k) { return juce::String (names[k]) + ": the bar is its level. Click the name: its tab and its view on the wave display."; };
        const auto action = [&] (const juce::String& t, int led, int act, const juce::String& tipText, const juce::String& ledToggle = {},
                                 const juce::String& anchor = {}) -> Item&
        {
            Item i; i.text = t; i.led = led; i.action = act; i.raised = true; i.tip = tipText; i.ledToggle = ledToggle; i.anchor = anchor;
            v.push_back (i);
            return v.back();
        };

        // Grupo A: pila Osc 1 / Wavetable / Sample / Math Model (el orden de las pestañas de Osc 1)
        begin();
        for (int k = 0; k < 4; ++k) source (k, sourceTip (k), 0);
        end();
        if (value ("complexOn") > 0.5f)
        {
            // Con el Complex encendido, Osc 1 ES el oscilador complejo: su modulador (interno, Osc 2, Osc 3 o el ruido, con el
            // Mod LP si está puesto) entra por la izquierda
            const auto src = (int) value ("complexModSource");
            const auto lp = value ("modLp") < 19999.0f;
            static const int modSourceIndex[] = { -1, Params::srcOsc2, Params::srcOsc3, Params::srcNoise,
                                                  Params::srcOsc2Wt, Params::srcOsc2Sample, Params::srcOsc3Wt, Params::srcOsc3Sample };
            const auto extSource = modSourceIndex[juce::jlimit (0, 7, src)];
            const juce::String extName = extSource >= 0 ? names[extSource] : "";
            glyph (back);
            Item c; c.text = "Complex"; c.led = 1; c.ledToggle = "complexOn"; c.action = controls; c.anchor = "complexOn";
            c.tip = "Osc 1 is the complex oscillator: FM / AM / ring and wavefolder on its own carrier, modulated by "
                    + (src == 0 ? juce::String ("its internal modulator") : extName) + (lp ? " through the Mod LP filter (" + text ("modLp") + ")." : ".");
            v.push_back (c);
            // Su modulador, debajo de la ficha Complex (una unidad: no ocupa sitio en la cadena)
            Item m; m.text = (src == 0 ? juce::String ("Mod ") + text ("modWave") : extName) + (lp ? " LP" : "");
            m.action = extSource >= 0 ? pickSource : none; m.source = extSource; m.small = true; m.belowPrev = true;
            m.tip = "Modulator of the Complex" + juce::String (lp ? ", low-passed by Mod LP." : ".");
            v.push_back (m);
        }
        // Grupo B: pilas Osc 2 y Osc 3 (oscilador, Wavetable, Sample: el orden de Osc 1) y Noise
        glyph ("+");
        begin();
        const auto noisePost = value ("noisePath") > 0.5f;
        for (const auto k : { (int) Params::srcOsc2, (int) Params::srcOsc2Wt, (int) Params::srcOsc2Sample }) source (k, sourceTip (k), 1);
        for (const auto k : { (int) Params::srcOsc3, (int) Params::srcOsc3Wt, (int) Params::srcOsc3Sample }) source (k, sourceTip (k), 2);
        if (! noisePost) source (Params::srcNoise, sourceTip (Params::srcNoise));
        end();
        glyph (arrow);
        // La suma de las fuentes la dice el grupo de fichas; su Mixer, el botón SIGNAL del principio de la tira
        const auto filterChip = [&]
        {
            action ("Filter " + text ("filterMode"), value ("filterOn") > 0.5f ? 1 : 0, controls,
                    "Filter (off = the sound goes straight through).", "filterOn", "cutoff");
            if (noisePost)
            {
                glyph ("+");
                source (Params::srcNoise, "Noise, added after the filter (Path: Post Filter): the bar is its level. Click the name: "
                                          "its block and its view on the wave display.");
            }
        };
        const auto pre = value ("voiceSatPos") > 0.5f;
        const auto satChip = [&] { action ("Sat", value ("voiceSatDrive") > 0.0f ? 1 : 0, saturation,
                                           juce::String ("Per-voice saturation ") + (pre ? "before" : "after") + " the filter: LED lit "
                                           "above 0. Click: the Saturation module (drive, curve and position)."); };
        if (pre) { satChip(); glyph (arrow); filterChip(); }
        else     { filterChip(); glyph (arrow); satChip(); }
        glyph (arrow);
        action ("VCA " + text ("envCurve"), -1, controls, "Amplifier with the Amp Envelope (curve shown).", {}, "attack");

        juce::StringArray mods;
        if (value ("filterOn") > 0.5f && std::abs (value ("filterEnv")) > 0.0f) mods.add ("F.Env > Cutoff");
        if (value ("lfoOn") > 0.5f && value ("lfoDepth") > 0.0f) mods.add ("LFO 1 > " + text ("lfoTarget"));
        if (value ("lfo2On") > 0.5f && value ("lfo2Depth") > 0.0f) mods.add ("LFO 2 > " + text ("lfo2Target"));
        if (value ("pwmDepth") > 0.0f) mods.add ("LFO 1 > PW");
        if (routes > 0) mods.add ("Matrix: " + juce::String (routes) + (routes == 1 ? " route" : " routes"));
        modsText = "MOD: " + (mods.isEmpty() ? juce::String ("none") : mods.joinIntoString ("  |  "));
    }

    // 8-Bit: los canales del chip (2A03: Pulse 1, Pulse 2, Triangle, Noise, DMC; VRC6: Pulse 1, Pulse 2, Sawtooth; Game Boy:
    // CH1-CH4); LED = canal que tocan las teclas según Voice (y en Game Boy, con su paneo NR51 distinto de Off)
    template <typename Glyph, typename Begin, typename End, typename Chip, typename Switched>
    void buildChip (std::vector<Item>&, Glyph&& glyph, Begin&& begin, End&& end, Chip&& chip, Switched&& switched)
    {
        const auto arrow = juce::String::fromUTF8 ("\xe2\x86\x92");
        const auto model = (int) value ("chipModel");
        const auto gb = model == 3 || model == 4;
        const auto voice = (int) value ("chipVoice"); // Pulse, Triangle / Wave, Noise, Poly, MIDI Channels, DPCM, VRC6 Pulse, VRC6 Saw, Poly + VRC6
        const auto vrc6 = ! gb && on ("chipExpansion");
        const auto all = voice == 4;
        const auto uses = [&] (int ch) // 0 P1, 1 P2, 2 Tri/Wave, 3 Noise, 4 DMC, 5 VRC6 P1, 6 VRC6 P2, 7 Saw
        {
            switch (ch)
            {
                case 0: return voice == 0 || voice == 3 || all || voice == 8;
                case 1: return voice == 3 || all || voice == 8;
                case 2: return voice == 1 || voice == 3 || all || voice == 8;
                case 3: return voice == 2 || all;
                case 4: return voice == 5 || all;
                case 5: case 6: return voice == 6 || all || voice == 8;
                default: return voice == 7 || all || voice == 8;
            }
        };
        const auto tip = juce::String ("LED lit when the keys play this channel (Voice: ") + text ("chipVoice") + ").";
        begin();
        if (gb)
        {
            static const char* names[] = { "CH1 Pulse", "CH2 Pulse", "CH3 Wave", "CH4 Noise" };
            for (int k = 0; k < 4; ++k)
            {
                const auto panned = (int) value ("chipPan" + juce::String (k + 1)) != 3; // Off = fuera de NR51
                chip (names[k], uses (k) && panned ? 1 : 0, "chipVoice", juce::String (tip) + " Its NR51 pan: " + text ("chipPan" + juce::String (k + 1)) + ".");
            }
        }
        else
        {
            static const char* names[] = { "Pulse 1", "Pulse 2", "Triangle", "Noise", "DMC" };
            for (int k = 0; k < 5; ++k) chip (names[k], uses (k) ? 1 : 0, "chipVoice", tip);
        }
        end();
        if (vrc6)
        {
            glyph ("+");
            begin();
            static const char* names[] = { "VRC6 Pulse 1", "VRC6 Pulse 2", "VRC6 Saw" };
            for (int k = 0; k < 3; ++k) chip (names[k], uses (5 + k) ? 1 : 0, "chipExpansion", juce::String ("Konami VRC6 expansion. ") + tip);
            end();
        }
        glyph (arrow);
        if (gb)
            chip ("Output " + text ("chipOutput").upToFirstOccurrenceOf (" (", false, false), -1, "chipOutput", "Game Boy output: headphones (stereo) or speaker (mono).");
        else
            switched ("Filter", "chipFilter", "chipFilter", "The console's output filter.");
    }

    template <typename Glyph, typename Begin, typename End, typename Chip, typename OpList, typename WithBar>
    void buildMegaDrive (std::vector<Item>& v, Glyph&& glyph, Begin&& begin, End&& end, Chip&& chip, OpList&& opList, WithBar&& withBar)
    {
        juce::ignoreUnused (v);
        const auto arrow = juce::String::fromUTF8 ("\xe2\x86\x92");
        const auto voice = (int) value ("mdVoice"); // FM (6 ch), FM + PSG, PSG Tone, PSG Noise, DAC Sample (ch 6), FM Ch3 Special
        const auto fm = voice == 0 || voice == 1 || voice == 5;
        if (fm) // YM2612: OP1-OP4 -> algoritmo; TL es una atenuación (0,75 dB por paso)
        {
            const auto alg = juce::jlimit (0, 7, (int) value ("mdAlgorithm"));
            const auto graph = AlgorithmGraph::ym2612 (alg);
            begin();
            for (int op = 1; op <= 4; ++op)
            {
                const auto carrier = std::find (graph.carriers.begin(), graph.carriers.end(), op) != graph.carriers.end();
                auto& i = withBar (opList ("md", op, juce::String ("Operator ") + juce::String (op) + (carrier ? ", carrier" : ", modulator")
                                                     + ". The bar is its Total Level: an attenuation (full = loudest)."),
                                   "md" + juce::String (op) + "Tl", attenuation, 0.75f);
                i.carrier = carrier;
            }
            end();
            glyph (arrow);
            chip ("ALG " + juce::String (alg), -1, "mdAlgorithm", "YM2612 algorithm (carriers have an accent border); feedback on OP1.");
            glyph (arrow);
        }
        begin();
        chip ("FM", fm ? 1 : 0, "mdVoice", "YM2612 FM channels (" + text ("mdVoice") + ").");
        chip ("PSG", voice == 1 || voice == 2 || voice == 3 ? 1 : 0, "mdVoice", "SN76489 PSG: 3 tone channels and noise.");
        chip ("DAC", voice == 4 ? 1 : 0, "mdVoice", "DAC on channel 6: your sample.");
        end();
        glyph (arrow);
        chip (text ("mdModel").upToFirstOccurrenceOf (" (", false, false), -1, "mdModel",
              "Console model: the DAC and the analog output stage (" + text ("mdModel") + ").");
    }

    template <typename Glyph, typename Begin, typename End, typename Chip, typename Switched, typename OpList, typename WithBar>
    void buildOpl (std::vector<Item>& v, Glyph&& glyph, Begin&& begin, End&& end, Chip&& chip, Switched&& switched, OpList&& opList, WithBar&& withBar)
    {
        juce::ignoreUnused (v);
        const auto arrow = juce::String::fromUTF8 ("\xe2\x86\x92");
        const auto model = (int) value ("oplModel"); // OPL, OPL2, OPL3, OPLL, VRC7
        if (model >= 3) // OPLL / VRC7: instrumento de la ROM (+ ritmo) -> DAC
        {
            withBar (chip (text ("opllInstrument"), 1, "opllInstrument", "OPLL instrument from the chip's ROM. The bar is its volume: an attenuation (full = loudest)."),
                     "opllVolume", attenuation);
            if (model == 3)
            {
                glyph ("+");
                switched ("Rhythm", "opllRhythm", "opllRhythm", "YM2413 rhythm mode.");
            }
            glyph (arrow);
            chip ("DAC", -1, "oplOutput", "Digital-to-analog stage.");
            return;
        }
        const auto fourOp = model == 2 && on ("oplFourOp");
        const auto alg = juce::jlimit (0, 3, (int) value ("oplAlgorithm"));
        const auto graph = AlgorithmGraph::opl (fourOp, alg);
        begin();
        for (int op = 1; op <= (fourOp ? 4 : 2); ++op)
        {
            const auto carrier = std::find (graph.carriers.begin(), graph.carriers.end(), op) != graph.carriers.end();
            auto& i = withBar (opList ("opl", op, juce::String ("Operator ") + juce::String (op) + (carrier ? ", carrier" : ", modulator")
                                                  + ". The bar is its Total Level: an attenuation (full = loudest)."),
                               "opl" + juce::String (op) + "Tl", attenuation, 0.75f);
            i.carrier = carrier;
        }
        end();
        glyph (arrow);
        chip (fourOp ? "ALG " + juce::String (alg) : juce::String ((alg & 1) == 0 ? "FM" : "AM"), -1, "oplAlgorithm",
              "Connection of the operators (carriers have an accent border); feedback on OP1 (" + text ("oplFeedback") + ").");
        glyph ("+");
        switched ("Rhythm", "oplRhythm", "oplRhythm", "Rhythm mode (BD, SD, TOM, CY, HH).");
        glyph (arrow);
        chip ("DAC", -1, "oplOutput", "YM3014 DAC.");
        if (model == 2)
        {
            glyph (arrow);
            switched ("AdLib Gold", "oplGold", "oplGold", "AdLib Gold stage (OPL3 card): tone, stereo and surround.");
        }
    }

    //==========================================================================
    // Disposición: x de izquierda a derecha; ancho de ficha = texto + LED; con barra, al menos minBar
    float layoutItems (std::vector<Item>& v, float minBar) const
    {
        const juce::Font font (juce::FontOptions (14.0f)), small (juce::FontOptions (12.5f));
        auto x = 68.0f; // tras el botón SIGNAL (8-66 px), pegado
        juce::Rectangle<float> groupBox;
        bool inGroup = false;
        const auto addToGroup = [&] (juce::Rectangle<float> b) { if (inGroup) groupBox = groupBox.isEmpty() ? b : groupBox.getUnion (b); };
        for (size_t i = 0; i < v.size(); ++i)
        {
            auto& it = v[i];
            switch (it.type)
            {
                case Item::glyph:
                    it.chip = { x, chipTop, 16.0f, chipH };
                    x += 18.0f;
                    break;
                case Item::divider:
                    it.chip = { x + 6.0f, chipTop, 34.0f, chipH };
                    x += 44.0f;
                    break;
                case Item::groupBegin:
                    x += 4.0f;
                    groupBox = {};
                    inGroup = true;
                    break;
                case Item::groupEnd:
                    it.chip = groupBox.expanded (3.0f);
                    inGroup = false;
                    x += 4.0f;
                    break;
                case Item::node:
                {
                    if (it.atLabel) // "SIGNAL" / "(LED) IN" en dos líneas, del alto de ficha + barra; la cadena empieza a continuación
                    {
                        const auto w = juce::GlyphArrangement::getStringWidth (small, it.text) + 18.0f;
                        it.chip = { 8.0f, chipTop, w, chipH + barGap + barH };
                        x = 8.0f + w + 4.0f;
                        break;
                    }
                    if (it.underLabel) // bajo SIGNAL (x 10-64 px), a la altura de las barras
                    {
                        it.chip = { 10.0f, chipTop + chipH + barGap, 54.0f, barH + 2.0f };
                        break;
                    }
                    if (it.belowPrev && i > 0 && v[i - 1].type == Item::node) // bajo la ficha anterior; la columna toma el ancho mayor
                    {
                        auto& above = v[i - 1];
                        const auto w = juce::jmax (above.chip.getWidth(), juce::GlyphArrangement::getStringWidth (small, it.text) + 16.0f);
                        above.chip.setWidth (w);
                        it.chip = { above.chip.getX(), chipTop + chipH + barGap, w, barH + 2.0f };
                        addToGroup (above.chip.getUnion (it.chip));
                        x = juce::jmax (x, above.chip.getX() + w + 4.0f);
                        break;
                    }
                    if (it.stack >= 0) // grupo de un oscilador: el primero arriba con su barra a la derecha; el resto debajo
                    {
                        size_t n = 0;
                        while (i + n < v.size() && v[i + n].type == Item::node && v[i + n].stack == it.stack)
                            ++n;
                        // Capas: una al lado de otra, cada una del ancho de su nombre + LED (al menos 44 px)
                        auto membersW = 0.0f;
                        for (size_t k = 1; k < n; ++k)
                            membersW += juce::jmax (44.0f, juce::GlyphArrangement::getStringWidth (small, v[i + k].text) + 24.0f) + (k > 1 ? 3.0f : 0.0f);
                        const auto mainNameW = juce::GlyphArrangement::getStringWidth (small, it.text) + 26.0f;
                        const auto width = juce::jmax (membersW, mainNameW + 3.0f + 56.0f);
                        it.chip = { x, stackTop, mainNameW, stackMainH };
                        it.bar = { x + mainNameW + 3.0f, stackTop + 1.0f, width - mainNameW - 3.0f, stackMainH - 2.0f };
                        const auto rowY = stackTop + stackMainH + stackGap, barY = rowY + stackRowH + stackGap;
                        auto mx = x;
                        const auto stretch = n > 1 ? (width - membersW) / (float) (n - 1) : 0.0f; // el sobrante, repartido
                        for (size_t k = 1; k < n; ++k)
                        {
                            auto& member = v[i + k];
                            const auto w = juce::jmax (44.0f, juce::GlyphArrangement::getStringWidth (small, member.text) + 24.0f) + stretch;
                            member.chip = { mx, rowY, w, stackRowH };
                            member.bar = { mx, barY, w, stackBarH };
                            mx += w + 3.0f;
                        }
                        addToGroup (juce::Rectangle<float> (x, stackTop, width, (n > 1 ? barY + stackBarH : stackTop + stackMainH) - stackTop));
                        x += width + 6.0f;
                        i += n - 1;
                        break;
                    }
                    auto w = juce::GlyphArrangement::getStringWidth (it.small ? small : font, it.text) + (it.led >= 0 ? 26.0f : 16.0f);
                    if (it.barKind == vertical)
                        w = juce::jmax (w, 11.0f * (float) it.levels.size());
                    else if (! it.levels.isEmpty())
                        w = juce::jmax (w, minBar);
                    it.chip = { x, chipTop, w, chipH };
                    it.bar = it.levels.isEmpty() ? juce::Rectangle<float>() : juce::Rectangle<float> (x, chipTop + chipH + barGap, w, barH);
                    addToGroup (it.levels.isEmpty() ? it.chip : it.chip.getUnion (it.bar));
                    x += w + 4.0f;
                    break;
                }
            }
        }
        return x;
    }

    void refresh (bool force)
    {
        auto v = build();
        const auto avail = (float) getWidth() - 10.0f;
        auto right = layoutItems (v, 64.0f);
        if (right > avail && ! shortFx) // no cabe: nombres cortos de los grupos de efectos y barras más estrechas
        {
            shortFx = true;
            v = build();
            right = layoutItems (v, 56.0f);
        }
        else if (shortFx && right + 160.0f < avail)
        {
            shortFx = false; // vuelve a caber con los nombres largos (con margen, para no oscilar)
            v = build();
            right = layoutItems (v, 64.0f);
        }
        modsArea = juce::Rectangle<float>::leftTopRightBottom (right + 12.0f, chipTop, avail, chipTop + chipH + barGap + barH);

        juce::String sig;
        for (const auto& it : v)
            sig << (int) it.type << it.text << '|' << it.led << (int) it.muted << '|' << it.levels.joinIntoString (",") << '|' << (int) it.carrier
                << (int) it.focused << '|' << it.chip.toString() << ';';
        sig << modsText << selectedSource;
        if (! force && sig == signature)
            return;
        signature = sig;
        items = std::move (v);
        syncBars();
        repaint();
    }

    void syncBars()
    {
        std::set<juce::String> used;
        for (const auto& it : items)
        {
            if (it.type != Item::node || it.levels.isEmpty())
                continue;
            const auto n = it.levels.size();
            for (int k = 0; k < n; ++k)
            {
                const auto& id = it.levels[k];
                used.insert (id);
                auto& b = bars[id];
                if (b == nullptr)
                    b = makeBar (id, it.barKind, it.dbPerStep);
                auto area = it.bar;
                if (it.barKind == vertical) // registros del ANS: una barra vertical por registro
                {
                    const auto w = area.getWidth() / (float) n;
                    area = area.withX (area.getX() + w * (float) k).withWidth (w - 1.0f);
                }
                b->slider.setBounds (area.toNearestInt());
                b->slider.setVisible (true);
            }
        }
        for (auto& [id, b] : bars)
            if (used.count (id) == 0)
                b->slider.setVisible (false);
    }

    // Barra: Slider de arrastre vertical relativo (RotaryVerticalDrag, 200 px el recorrido) que KoniLookAndFeel dibuja como
    // barra por la propiedad "stripBar" (0 nivel, 1 atenuación, 2 bipolar, 3 vertical); el texto, el del parámetro (o dB
    // de atenuación si se conoce el paso)
    std::unique_ptr<Bar> makeBar (const juce::String& id, int kind, float dbPerStep)
    {
        auto b = std::make_unique<Bar>();
        auto& sl = b->slider;
        sl.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        sl.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        sl.setMouseDragSensitivity (200);
        sl.getProperties().set ("stripBar", kind);
        sl.setTooltip (paramTooltip (s, id));
        addAndMakeVisible (sl);
        b->attachment = std::make_unique<APVTS::SliderAttachment> (s, id, sl);
        if (auto* p = s.getParameter (id))
            sl.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        if (dbPerStep > 0.0f)
            sl.textFromValueFunction = [dbPerStep] (double v)
            {
                return v < 0.5 ? juce::String ("0 dB") : "-" + juce::String (v * dbPerStep, 1) + " dB";
            };
        if (id == "thereminVolume")
            sl.setInterceptsMouseClicks (false, false); // lo toca el pad: aquí solo se ve
        else
            b->menu = std::make_unique<ParamMenu> (s, id, sl);
        return b;
    }

    void timerCallback() override { if (! isShowing()) return; refresh (false); }

    // Zona del LED: los 20 px de la izquierda de la ficha
    static juce::Rectangle<float> ledArea (const Item& it) { return it.chip.withWidth (juce::jmin (20.0f, it.chip.getWidth())); }

    void paintChip (juce::Graphics& g, const Item& it) const
    {
        const auto b = it.chip;
        const auto selected = (it.action == pickSource && it.source >= 0 && it.source == selectedSource) || it.focused;
        if (it.raised) // fichas de acción: botón con relieve (sombra, cara en degradado y canto iluminado)
        {
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillRoundedRectangle (b.translated (0.0f, 1.5f), 0.0f);
            g.setGradientFill (juce::ColourGradient (Skin::c (0xff59616b), 0.0f, b.getY(), Skin::c (0xff262a30), 0.0f, b.getBottom(), false));
            g.fillRoundedRectangle (b, 0.0f);
            g.setColour (juce::Colours::white.withAlpha (0.18f));
            g.drawHorizontalLine (juce::roundToInt (b.getY() + 1.0f), b.getX() + 3.0f, b.getRight() - 3.0f);
            g.setColour (selected ? Skin::accent() : juce::Colours::black.withAlpha (0.7f));
            g.drawRoundedRectangle (b, 0.0f, selected ? 1.4f : 1.0f);
        }
        else if (it.badge) // modulador: borde de puntos
        {
            g.setColour (Skin::c (0xff20262c));
            g.fillRoundedRectangle (b, 0.0f);
            g.setColour (Skin::white().withAlpha (0.4f));
            const float dash[] = { 1.5f, 2.5f };
            juce::Path p; p.addRoundedRectangle (b, 0.0f);
            juce::Path dashed; juce::PathStrokeType (1.0f).createDashedStroke (dashed, p, dash, 2);
            g.fillPath (dashed);
        }
        else // capas: borde fino; la elegida (Synth) y los operadores portadores, de acento
        {
            g.setColour (Skin::c (0xff2c333b));
            g.fillRoundedRectangle (b, 0.0f);
            const auto accent = selected || it.carrier;
            g.setColour (accent ? Skin::accent() : Skin::c (0xff8e989b).withAlpha (0.6f));
            g.drawRoundedRectangle (b, 0.0f, accent ? 1.4f : 1.0f);
        }
        auto textArea = b.withTrimmedLeft (8.0f);
        if (it.atLabel) // dos líneas centradas: "SIGNAL" arriba; LED + "IN" abajo
        {
            const auto font = juce::Font (juce::FontOptions (12.5f));
            g.setFont (font);
            g.setColour (Skin::white().withAlpha (0.9f));
            auto top = b.withTrimmedTop (5.0f).withHeight (b.getHeight() * 0.5f - 3.0f);
            const auto bottom = b.withTrimmedTop (b.getHeight() * 0.5f + 1.0f).withTrimmedBottom (4.0f);
            g.drawText (it.text, top, juce::Justification::centred);
            const auto inW = juce::GlyphArrangement::getStringWidth (font, "IN");
            const auto x0 = bottom.getCentreX() - (9.0f + 5.0f + inW) * 0.5f; // LED 9 px + 5 px + "IN", centrados
            paintLed (g, juce::Rectangle<float> (9.0f, 9.0f).withCentre ({ x0 + 4.5f, bottom.getCentreY() }), it.led > 0, false);
            g.drawText ("IN", juce::Rectangle<float> (x0 + 14.0f, bottom.getY(), inW + 2.0f, bottom.getHeight()), juce::Justification::centredLeft);
            return;
        }
        if (it.muted && it.led != 2) // la "M" de las pestañas, en el sitio del LED (la del Solo suena aunque tenga Mute)
        {
            const auto tag = juce::Rectangle<float> (13.0f, 13.0f).withCentre ({ b.getX() + 10.0f, b.getCentreY() });
            g.setColour (Skin::c (0xffc8a020).withAlpha (0.85f));
            g.fillRect (tag);
            g.setColour (juce::Colours::black);
            g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
            g.drawText ("M", tag, juce::Justification::centred, false);
            textArea = b.withTrimmedLeft (18.0f);
        }
        else if (it.led >= 0)
        {
            const auto d = 9.0f;
            const auto l = juce::Rectangle<float> (d, d).withCentre ({ b.getX() + 10.0f, b.getCentreY() });
            const auto amber = it.led == 2;
            const auto hot = amber ? juce::Colour (0xffffd060) : juce::Colour (0xffff8a80);
            const auto core = amber ? juce::Colour (0xffd08a10) : juce::Colour (0xffd01010);
            if (it.led > 0) { g.setColour ((amber ? core : juce::Colour (0xffff3030)).withAlpha (0.35f)); g.fillEllipse (l.expanded (2.5f)); }
            g.setGradientFill (juce::ColourGradient (it.led > 0 ? hot : juce::Colour (0xff5a1e1e), l.getX(), l.getY(),
                                                     it.led > 0 ? core : juce::Colour (0xff2a0c0c), l.getRight(), l.getBottom(), true));
            g.fillEllipse (l);
            if (it.ledToggle.isNotEmpty() || it.muteSource >= 0) // LED que se pulsa: aro fino
            {
                g.setColour (Skin::white().withAlpha (0.35f));
                g.drawEllipse (l.expanded (1.5f), 0.8f);
            }
            textArea = b.withTrimmedLeft (18.0f);
        }
        g.setFont (juce::FontOptions (it.small ? 12.5f : 14.0f));
        g.setColour (Skin::white().withAlpha (it.muted && it.led != 2 ? 0.45f : 0.9f));
        g.drawFittedText (it.text, textArea.toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
    }

    // LED rojo de función encendida (mismo dibujo que el de las fichas)
    static void paintLed (juce::Graphics& g, juce::Rectangle<float> l, bool lit, bool amber)
    {
        const auto hot = amber ? juce::Colour (0xffffd060) : juce::Colour (0xffff8a80);
        const auto core = amber ? juce::Colour (0xffd08a10) : juce::Colour (0xffd01010);
        if (lit) { g.setColour ((amber ? core : juce::Colour (0xffff3030)).withAlpha (0.35f)); g.fillEllipse (l.expanded (2.5f)); }
        g.setGradientFill (juce::ColourGradient (lit ? hot : juce::Colour (0xff5a1e1e), l.getX(), l.getY(),
                                                 lit ? core : juce::Colour (0xff2a0c0c), l.getRight(), l.getBottom(), true));
        g.fillEllipse (l);
    }

    KoniSynthProcessor& koni;
    APVTS& s;
    std::vector<Item> items;
    std::map<juce::String, std::unique_ptr<Bar>> bars;
    juce::String signature, modsText, focusedFx;
    juce::Rectangle<float> modsArea;
    int routes = 0, selectedSource = 0;
    bool shortFx = false;
};

// Controles de una ficha de la tira SIGNAL, en una ventana anclada a ella (CallOutBox): una sección con una perilla por
// parámetro (los mismos parámetros que en el panel: se mueven a la vez), hasta 8 por fila
struct StripControls : juce::Component
{
    StripControls (APVTS& s, const juce::String& title, const juce::StringArray& ids) : section (title)
    {
        int n = 0;
        for (const auto& id : ids)
            if (auto* p = s.getParameter (id))
            {
                section.withKnob (s, id, shortName (p->getName (64)));
                ++n;
            }
        const auto cols = juce::jlimit (1, 8, n);
        const auto rowsNeeded = (n + cols - 1) / cols;
        section.controlRows = juce::jmax (1, rowsNeeded);
        addAndMakeVisible (section);
        setSize (cols * 82 + 24, rowsNeeded * 118 + 44);
    }

    void resized() override { section.setBounds (getLocalBounds()); }

    // Nombre del parámetro sin el prefijo del motor ("SNES Echo Volume" -> "Echo Volume", "FM OP3 Coarse" -> "Coarse")
    static juce::String shortName (const juce::String& name)
    {
        static const juce::StringArray engineWords { "Theremin", "VL-1", "Stylophone", "Gen", "X-2", "Omnichord", "Drum", "FM", "8-Bit/DPCM",
                                                     "GB", "Polivoks", "ANS", "MD", "SNES", "N64", "OPL", "OPLL", "MT-32", "GUS", "Minimoog", "DDSP" };
        auto words = juce::StringArray::fromTokens (name, " ", "");
        while (words.size() > 1 && (engineWords.contains (words[0])
                                    || (words[0].startsWith ("OP") && words[0].substring (2).containsOnly ("0123456789") && words[0].length() > 2)))
            words.remove (0);
        return words.joinIntoString (" ");
    }

    Section section;
};
