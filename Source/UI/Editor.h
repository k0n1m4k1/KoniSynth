// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

// Editor escalable: todo se maqueta en 'content' a tamaño lógico fijo (kWidth × kHeight) y se escala con una
// transformación al tamaño de la ventana. Proporción fija; 50–125 %; arranca al 75 % (1152 × 735: en una pantalla
// de 1920 × 1200 con Windows al 125 % ocupa 1440 × 919 px).
// Orden de las filas = orden de la señal: generación -> forma (filtro y envolventes) -> entrada/vocoder y modulación ->
// efectos en el orden en que se aplican -> master. Flechas entre las secciones que forman cadena.
// Tooltips a los 2 s (regla del proyecto: todo control lleva ayuda y menú con "Reset to default").
#if JUCE_WINDOWS
// user32 (ya enlazada por JUCE), declarada aquí para no incluir <windows.h> en la unidad de compilación: traduce un código de
// escaneo (posición física de la tecla) a la tecla virtual de la distribución activa (NoteKeyboard::physicalKey)
extern "C" __declspec (dllimport) unsigned int __stdcall MapVirtualKeyW (unsigned int code, unsigned int mapType);
#endif
// Ventana del standalone maximizada con la barra de tareas a la izquierda o arriba (Source/WinMaximiseFix.cpp; vacías fuera de Windows)
void koniHookMaximiseFix (void* nativeHandle);
void koniUnhookMaximiseFix (void* nativeHandle);

class KoniSynthEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer, private juce::ComponentListener
{
public:
    static constexpr int kWidth = 1636, kHeight = 1050; // 1636: +100 px de ancho (2026-10-21) para las filas más llenas // 1050: perilla >= ~37 px en filas con cabecera (6 filas)

    explicit KoniSynthEditor (KoniSynthProcessor& p)
        : AudioProcessorEditor (p),
          koni (p),
          presetBar (p.presetManager),
          scope (p, [this] { openDisplayWindow(); }),
          keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard),
          pad (p, std::make_unique<ThereminFace> (p.apvts)),
          styloPad (p),
          engineAttachment (*p.apvts.getParameter ("engine"), [this] (float v) { engine = juce::roundToInt (v); updateMode(); })
    {
        WheelGate::retain(); // rueda de los mandos: solo tras 300 ms quieto encima (UI/WheelGate.h)
        setLookAndFeel (&lookAndFeel);
        auto& s = p.apvts;

        title.setText ("KoniSynth", juce::dontSendNotification);
        title.setJustificationType (juce::Justification::centredLeft);
        title.setFont (juce::FontOptions (22.0f));
        title.setMouseCursor (juce::MouseCursor::PointingHandCursor);
        title.setTooltip ("About KoniSynth (right-click: MIDI, tuning, randomness, skin, agent and MinimalDAW mode)");
        title.onRightClick = [this]
        {
            juce::PopupMenu m;
            addMainItems (m);
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&title));
        };
        title.onClick = [this] { openPanel ("About", std::make_unique<AboutBody> (koni.easterEgg), 640, 720); };
        content.addAndMakeVisible (title);
        version.setText (KONI_VERSION_LABEL, juce::dontSendNotification);
        version.setFont (juce::FontOptions (12.0f));
        version.setColour (juce::Label::textColourId, Skin::white().withAlpha (0.55f));
        version.setJustificationType (juce::Justification::bottomLeft);
        version.setInterceptsMouseClicks (false, false);
        content.addAndMakeVisible (version);
        // Motores agrupados (los ids son el índice del parámetro + 1: los presets y estados no cambian). El texto visible,
        // engineDisplayName (Widgets.h), el mismo que en el navegador de presets
        fillEngineCombo (engineCombo, s);
        engineCombo.setTooltip (paramTooltip (s, "engine"));
        // Elegir un motor en el desplegable carga su preset más representativo (Synth: Init)
        engineComboAttachment = std::make_unique<PickComboAttachment> (*s.getParameter ("engine"), engineCombo,
                                                                         [this] (int e) { loadRepresentative (e, -1); });
        engineMenu = std::make_unique<ParamMenu> (s, "engine", engineCombo);
        engineCombo.getProperties().set ("classic", true); // barra superior: aspecto V4 (el fósforo es para los bloques)
        content.addAndMakeVisible (engineCombo);
        panicButton.setTooltip ("Panic: silences everything at once: all notes off, effect tails cleared, ARP and SEQ released, the "
                                "transport paused, and the rhythm of the current engine (Drum Machine, Omnichord, VL-1) stopped "
                                "until Play, another rhythm or the next note. Also MIDI CC 120. "
                                "Right-click: MIDI Learn (any button of your controller).");
        panicButton.learn = &p.midiLearn;
        panicButton.action = MidiLearn::actionPanic;
        panicButton.onClick = [&p] { p.requestPanic(); };
        panicButton.setMouseCursor (juce::MouseCursor::PointingHandCursor);
        content.addAndMakeVisible (panicButton);
        // Deshacer / rehacer (Params/UndoHistory.h): botones y Ctrl+Z / Ctrl+Y (Ctrl+Shift+Z)
        undoButton.onClick = [this] { koni.undoHistory.undo(); };
        redoButton.onClick = [this] { koni.undoHistory.redo(); };
        content.addAndMakeVisible (undoButton);
        content.addAndMakeVisible (redoButton);
        koni.undoHistory.onChange = [safe = SafePointer<KoniSynthEditor> (this)] { if (safe != nullptr) safe->refreshUndoButtons(); };
        refreshUndoButtons();
        // AVX2: LED encendido = ruta SIMD permitida (unísono y oscilador complejo); se guarda en la configuración global
        avxButton.setToggleState (simdStatus().userEnabled.load(), juce::dontSendNotification);
        avxButton.onClick = [this]
        {
            simdStatus().userEnabled = avxButton.getToggleState();
            if (auto config = openConfig())
            {
                config->setValue ("useAvx2", avxButton.getToggleState());
                config->saveIfNeeded();
            }
            updateAvxTooltip();
        };
        updateAvxTooltip();
       #if JUCE_INTEL
        content.addAndMakeVisible (avxButton);
       #endif
        // Sin x86 (Apple Silicon, ARM) no hay AVX2: el botón no se muestra ni ocupa sitio en la barra (resized)
        // MCP: LED encendido = control por agente activo; el clic no conmuta, abre el diálogo Agent (MCP), donde se activa o
        // desactiva y se prepara la conexión (UI/AgentPanel.h). El LED sigue al estado con el temporizador del editor (2 Hz)
        mcpButton.setClickingTogglesState (false);
        mcpButton.onClick = [this] { openPanel ("Agent (MCP)", std::make_unique<AgentPanel> (koni), 920, 360); };
        updateMcpButton();
        content.addAndMakeVisible (mcpButton);
        midiButton.setTooltip ("MIDI input (all engines): MIDI channel, fine tune, bend range and controller profiles "
                               "(Arturia KeyLab 88 mk3, M-Audio Oxygen Pro Mini, Casio CT-S400, Yamaha PSR-EW425, Yamaha reface YC).");
        midiButton.onClick = [this] { midiMenu().showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&midiButton)); };
        content.addAndMakeVisible (midiButton);
        // Acciones del teclado en pantalla: barrita a su izquierda (acoplado) o franja inferior (oculto / en ventana)
        // Pestañas laterales de grupo: un clic pliega o despliega (el alto pasa a los grupos abiertos)
        const char* groupNames[5] = { "ENGINE", "PLAY/MOD/IN", "FX", "KEYS", "MACROS" };
        const char* groupTips[5] = { "Engine: sound sources, filter, envelopes and modulation of the selected engine. Click to fold or unfold; "
                                     "right-click: docked, folded or floating window.",
                                     "Performance (voice, arpeggiator, sequencer), modulation (LFOs) and audio input "
                                     "(input and vocoder). Click to fold or unfold.",
                                     "Effects chain and master. Click to fold or unfold.",
                                     "On-screen keyboard, with the ARP, SEQ and CHORD tiles at its left and MACROS at its right (their "
                                     "panels open above the keyboard). Click to fold or unfold; right-click: docked, folded or floating window.",
                                     "Performance macros: 8 knobs, each moving several parameters at once. Click to fold or unfold." };
        displayTab = std::make_unique<GroupTab> ("DISPLAY", [] {});
        attachDockTab (*displayTab, displayFoldId);
        displayTab->setTooltip ("Display (scope, spectrum, spectrogram, goniometer, VU). Click to fold or unfold; right-click: "
                                "docked, folded or floating window.");
        content.addAndMakeVisible (*displayTab);
        for (int g = 0; g < 5; ++g)
        {
            if (g != 0 && g != 3)
                continue; // PLAY/MOD/IN, FX y MACROS: bloques con pestaña propia (setupBlocks)
            groupTabs[(size_t) g] = std::make_unique<GroupTab> (groupNames[g], [] {});
            if (g == 0)
                attachDockTab (*groupTabs[0], engineFoldId);
            else
                attachModeTab (*groupTabs[3], [this] { return keyboardMode(); }, [this] (int m) { setKeyboardMode (m); });
            groupTabs[(size_t) g]->setTooltip (groupTips[g]);
            (g == 0 ? (juce::Component&) rows : (juce::Component&) content).addAndMakeVisible (*groupTabs[(size_t) g]);
        }
        setupBlocks();
        // PAD: superficie propia del motor (pad del Theremin, placas del Stylophone), con los mismos modos que KEYS
        padTab = std::make_unique<GroupTab> ("PAD", [] {});
        attachModeTab (*padTab, [this] { return padMode(); }, [this] (int m) { setPadMode (m); });
        padTab->setTooltip ("Pad of the engine (Theremin pad, Stylophone plates). Click to show or hide; right-click: Docked, Folded or "
                            "Floating window (resizable). MIDI and the keyboard keep playing the engine in any mode.");
        content.addChildComponent (*padTab);
        content.addAndMakeVisible (presetBar);
        presetBar.onBrowse = [this]
        {
            auto browser = std::make_unique<PresetBrowser> (koni);
            browser->onClose = [safe = SafePointer<KoniSynthEditor> (this)] { if (safe != nullptr) safe->panel.reset(); };
            openPanel ("Presets", std::move (browser), 1300, 760); // letra mayor (17 px en la tabla): más ancho y alto
        };
        keyboard.attachPlayRange (koni.apvts.state, [this] { editPlayHint(); });
        keyboard.onFavorite = [this] (int n) { loadFavorite (n); };
        keyboard.scaleInfo = [this] { return ScaleBar::info (koni.apvts); };
        scaleBar.enableSurfaceSwitch ([this] (bool padWanted) { setPadInKeys (padWanted); });
        scaleBar.onChanged = [this]
        {
            keyboard.repaint();
            if (floatingKeyboard != nullptr) floatingKeyboard->keys.repaint();
        };
        keyboard.onPcKeysChanged = [this] (const juce::String& line) { scope.showCaption ("PC keyboard", line); };
        bpmDisplay.statusText = [this] { return keyboard.pcStatus(); }; // octava y velocidad del teclado del PC, siempre visibles
        keyboard.onOctave = [this] (int octaves) { koni.fm1Octave (octaves); };
        // Al cambiar de preset, el display muestra cómo tocarlo si el preset lo indica (y quita el rótulo anterior si no)
        presetBar.onPresetChanged = [this] (int index)
        {
            const auto& p = koni.presetManager.getPresets()[(size_t) index];
            // La A del teclado del PC va al comienzo del rango recomendado (a la blanca si es negra); sin rango, a C4
            koni.apvts.state.setProperty (NoteKeyboard::pcBaseProp, p.playLow >= 0 ? p.playLow : 60, nullptr);
            // Vocoder encendido sin entrada de audio: sin moduladora no deja pasar la portadora (Mix 100 % = silencio); se avisa
            const auto vocoderMute = koni.apvts.getRawParameterValue ("vocoderOn")->load() > 0.5f && ! audioInputActive();
            const auto line = vocoderMute ? juce::String ("Vocoder needs an audio input: enable one in Audio/MIDI config "
                                                          "(in a host, route audio to the plugin's input)")
                                          : p.playHint;
            scope.showCaption (p.name, line);
            if (displayWindow != nullptr)
                displayWindow->view.showCaption (p.name, line);
        };

        // 1. Generación. En cada sección, las perillas que son destino de la matriz van juntas y primero: Section las enmarca
        // (grupo modulable, Section::layoutModFrame)
        osc.withCombo (s, "wave")
           .withKnob (s, "osc1Level", "Level").withKnob (s, "pulseWidth", "PW")
           .withKnob (s, "unisonVoices", "Voices").withKnob (s, "unisonDetune", "Detune").withKnob (s, "unisonSpread", "Spread")
           .withKnob (s, "unisonHumanize", "Human")
           .withUnisonFrame ({ "unisonVoices", "unisonDetune", "unisonSpread", "unisonHumanize" })
           .withKnob (s, "pwmDepth", "PWM").withKnob (s, "drift", "Drift")
           .withKnob (s, "pitchEnvAmount", "P.Env").withKnob (s, "pitchEnvDecay", "P.Decay")
           // Los dos últimos huecos, según la forma de onda: Tri Sym / Tri Round, o SS Detune / SS Mix con Super Saw (updateInert)
           .withKnob (s, "osc1TriSym", "Tri Sym").withAlternate (s, "superSawDetune", "SS Detune")
           .withKnob (s, "osc1TriRound", "Tri Round").withAlternate (s, "superSawMix", "SS Mix")
           .withSideBody (pitchEnvView, 120, true)
           .withControlRows (2); // 6 + 6 perillas: la fila del display es alta y así el display gana ancho
        // Mod Src y Sync no son perillas: son conexiones del panel PATCH (PatchBay, a la derecha de la sección)
        complexSection.withToggle (s, "complexOn").withCombo (s, "modWave")
                      .withExtraToggle (s, "modFixed", "Fixed Hz")
                      .withKnob (s, "fmIndex", "FM").withKnob (s, "timbre", "Timbre").withKnob (s, "amDepth", "AM/Ring")
                      .withKnob (s, "symmetry", "Symmetry").withKnob (s, "timbreMod", "T.Mod")
                      .withKnob (s, "modRatio", "Ratio").withAlternate (s, "modFixedHz", "Mod Hz") // según Fixed Hz (updateInert)
                      .withKnob (s, "modLp", "Mod LP").withKnob (s, "modPhase", "Phase")
                      .withKnob (s, "foldModel", "Folder").withKnob (s, "foldPerVoice", "Per Voice")
                      .withControlRows (2); // 2 filas de 5 (arriba, los destinos de la matriz): a su derecha, el panel PATCH
        {
            std::vector<double> ratios { 0.125, 0.25, 0.5, 0.75, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5 };
            for (int r = 4; r <= 16; ++r) ratios.push_back (r);
            complexSection.knobFor ("modRatio")->slider.magnets = std::move (ratios);
        }
        complexSection.knobFor ("foldModel")->key.upText = "259"; // "BUCHLA" no cabe en la placa de la palanca
        // Perillas en 460 px (5 de 92); el panel ocupa el resto: de x = 10 + 460 + 14 al borde, bajo la línea de título
        osc2SmpView.showInfo = osc3SmpView.showInfo = true; // su fichero, dentro del display
        complexSection.controlsWidth = 460;
        complexSection.addAndMakeVisible (complexBay);
        complexBay.dockFrom (484, 24, 8);
        // Segundo grupo de pestañas (Osc 2 | Osc 3 | Noise), con Mute/Solo como las fuentes de Osc 1. El Sync de Osc 2 y el de
        // Osc 3 no son botones: son conexiones del panel PATCH del Complex (OSC 1 -> SYNC 2 / SYNC 3)
        // Osc 2 y Osc 3: el oscilador; su Wavetable y su Sample (fuentes propias desde el formato 8), en sus pestañas como las de
        // Osc 1 (Wavetable, después Sample), con su desplegable de tabla y su editor
        // Módulo vertical: 3 filas de 3 perillas; la tercera columna, su unísono (Voices, Detune, Spread) en el recuadro UNISON
        // Edit... (formato 27): lo que no cabe en el módulo de 3×3, en un diálogo: el ancho de pulso de Osc 2; el de Osc 3, su
        // teclado (Track / Fixed, como OSC 3 CONTROL del Minimoog) y su registro (Audio / Low, como el rango LO)
        osc2Section.withCombo (s, "osc2Wave")
                   .withHeaderButton ("Edit...", "Oscillator 2 options: its own pulse width.",
                                      paramDialog ("Osc 2", [] (ParamPanel& p, APVTS& st) { p.add ("Pulse").withKnob (st, "osc2PulseWidth", "PW"); }))
                   .withKnob (s, "osc2Level", "Level").withKnob (s, "osc2Semi", "Semi").withKnob (s, "osc2UnisonVoices", "Voices")
                   .withKnob (s, "osc2Octave", "Oct").withKnob (s, "osc2Fine", "Fine").withKnob (s, "osc2UnisonDetune", "Detune")
                   .withKnob (s, "osc2TriSym", "Tri Sym").withAlternate (s, "osc2SuperSawDetune", "SS Detune")
                   .withKnob (s, "osc2TriRound", "Tri Round").withAlternate (s, "osc2SuperSawMix", "SS Mix").withKnob (s, "osc2UnisonSpread", "Spread")
                   .withUnisonFrame ({ "osc2UnisonVoices", "osc2UnisonDetune", "osc2UnisonSpread" })
                   .withControlRows (3);
        osc3Section.withCombo (s, "osc3Wave") // mismo orden que Osc 2 (las perillas con el mismo nombre, en el mismo sitio)
                   .withHeaderButton ("Edit...", "Oscillator 3 options: its own pulse width, Keyboard (Track or Fixed pitch, "
                                      "like OSC 3 CONTROL on a Minimoog) and Range (Audio or Low, four octaves down).",
                                      paramDialog ("Osc 3", [] (ParamPanel& p, APVTS& st)
                                          {
                                              p.add ("Pulse").withKnob (st, "osc3PulseWidth", "PW");
                                              p.add ("Pitch").withKnob (st, "osc3Keyboard", "Keyboard").withKnob (st, "osc3Range", "Range");
                                          }))
                   .withKnob (s, "subLevel", "Level").withKnob (s, "osc3Semi", "Semi").withKnob (s, "osc3UnisonVoices", "Voices")
                   .withKnob (s, "osc3Octave", "Oct").withKnob (s, "osc3Fine", "Fine").withKnob (s, "osc3UnisonDetune", "Detune")
                   .withKnob (s, "osc3TriSym", "Tri Sym").withAlternate (s, "osc3SuperSawDetune", "SS Detune")
                   .withKnob (s, "osc3TriRound", "Tri Round").withAlternate (s, "osc3SuperSawMix", "SS Mix").withKnob (s, "osc3UnisonSpread", "Spread")
                   .withUnisonFrame ({ "osc3UnisonVoices", "osc3UnisonDetune", "osc3UnisonSpread" })
                   .withControlRows (3);
        osc2WtSection.withCombo (s, "osc2WtTable")
                     .withHeaderButton ("Edit Table...", "Open the wavetable editor of Osc 2: its own table, independent of the Wavetable "
                                        "tab of Osc 1; see the frames, load your own file.",
                                        [this] { openWavetablePanel (KoniSynthProcessor::wtOsc2); }).withResetSource (panelParams ([this] { return std::make_unique<WavetablePanel> (koni, KoniSynthProcessor::wtOsc2, [] {}); }))
                     .withBody (osc2WtView, Section::bodyHalfAboveControls, 0) // módulo vertical: el display arriba
                     .withKnob (s, "osc2WtLevel", "Level").withKnob (s, "osc2WtPosition", "Position").withKnob (s, "osc2WtBreath", "Breath");
        osc3WtSection.withCombo (s, "osc3WtTable")
                     .withHeaderButton ("Edit Table...", "Open the wavetable editor of Osc 3: its own table, independent of the Wavetable "
                                        "tabs of Osc 1 and Osc 2; see the frames, load your own file.",
                                        [this] { openWavetablePanel (KoniSynthProcessor::wtOsc3); }).withResetSource (panelParams ([this] { return std::make_unique<WavetablePanel> (koni, KoniSynthProcessor::wtOsc3, [] {}); }))
                     .withBody (osc3WtView, Section::bodyHalfAboveControls, 0)
                     .withKnob (s, "osc3WtLevel", "Level").withKnob (s, "osc3WtPosition", "Position").withKnob (s, "osc3WtBreath", "Breath");
        osc2SmpSection.withHeaderButton ("Edit Sample...", "Open the sample editor of Osc 2: load its own file, see its waveform, set Root, "
                                         "Start, Length and Loop.",
                                         [this] { openSamplePanel (KoniSynthProcessor::osc2Sample); }).withResetSource (panelParams ([this] { return std::make_unique<SamplePanel> (koni, SampleIds::of (KoniSynthProcessor::osc2Sample), [] {}); }))
                      .withExtraToggle (s, "osc2SampleLoop", "Loop") // LED en la cabecera, como en Edit Sample...
                      .withBody (osc2SmpView, Section::bodyHalfAboveControls, 0)
                      .withKnob (s, "osc2SampleLevel", "Level").withKnob (s, "osc2SampleRoot", "Root").withKnob (s, "osc2SampleStart", "Start")
                      .withKnob (s, "osc2SampleLength", "Length").withControlRows (2);
        osc3SmpSection.withHeaderButton ("Edit Sample...", "Open the sample editor of Osc 3: load its own file, see its waveform, set Root, "
                                         "Start, Length and Loop.",
                                         [this] { openSamplePanel (KoniSynthProcessor::osc3Sample); }).withResetSource (panelParams ([this] { return std::make_unique<SamplePanel> (koni, SampleIds::of (KoniSynthProcessor::osc3Sample), [] {}); }))
                      .withExtraToggle (s, "osc3SampleLoop", "Loop")
                      .withBody (osc3SmpView, Section::bodyHalfAboveControls, 0)
                      .withKnob (s, "osc3SampleLevel", "Level").withKnob (s, "osc3SampleRoot", "Root").withKnob (s, "osc3SampleStart", "Start")
                      .withKnob (s, "osc3SampleLength", "Length").withControlRows (2);
        // Noise: bloque propio junto a las pestañas Osc 2 / Osc 3 (su Mute y su Solo, en el Mixer)
        // Módulo vertical: 3 filas de 2 (Level, Tone / Band, Width / Attack, Decay) y, junto al selector, el interruptor
        // deslizante Path (PRE <-> POST); el módulo no se mueve en el rack: la ruta la muestra la tira SIGNAL
        noiseSection.withCombo (s, "noiseColor").withHeaderControl ({}, noisePathSwitch, noisePathSwitch.compactWidth())
                    .withKnob (s, "noiseLevel", "Level").withKnob (s, "noiseTone", "Tone")
                    .withKnob (s, "noiseBand", "Band").withKnob (s, "noiseWidth", "Width")
                    .withKnob (s, "noiseAttack", "Attack").withKnob (s, "noiseDecay", "Decay")
                    .withControlRows (3);
        // Osc 2 y Osc 3: pestañas oscilador / Wavetable / Sample (su LED, Mute / Solo y Reset con el clic derecho), módulos
        // separados en el rack. WT y Sample son las fuentes srcOscNWt / srcOscNSample (índice explícito: no van seguidas)
        const auto noTable = [this] (int which) { return [this, which] { return ! koni.hasWavetable (which); }; };
        const auto noSample = [this] (int which) { return [this, which] { return ! koni.hasSample (which); }; };
        osc2Tabs = std::make_unique<SourceTabs> (s, std::vector<SourceTabs::Source> {
            { "Osc 2", &osc2Section, "osc2Level", "osc2Mute" },
            { "Wavetable", &osc2WtSection, "osc2WtLevel", "osc2WtMute", Params::srcOsc2Wt, noTable (KoniSynthProcessor::wtOsc2) },
            { "Sample", &osc2SmpSection, "osc2SampleLevel", "osc2SampleMute", Params::srcOsc2Sample, noSample (KoniSynthProcessor::osc2Sample) } },
            Params::srcOsc2, koni.getParams().soloSource);
        osc3Tabs = std::make_unique<SourceTabs> (s, std::vector<SourceTabs::Source> {
            { "Osc 3", &osc3Section, "subLevel", "osc3Mute" },
            { "Wavetable", &osc3WtSection, "osc3WtLevel", "osc3WtMute", Params::srcOsc3Wt, noTable (KoniSynthProcessor::wtOsc3) },
            { "Sample", &osc3SmpSection, "osc3SampleLevel", "osc3SampleMute", Params::srcOsc3Sample, noSample (KoniSynthProcessor::osc3Sample) } },
            Params::srcOsc3, koni.getParams().soloSource);
        // Sample y Wavetable: sección compacta + panel de edición propio (Edit Sample..., Edit Table...). El secuenciador, el
        // arpegiador y Chord Memory van en la zona PLAY del teclado (UI/PlayDock.h)
        sampleSection.withHeaderButton ("Edit Sample...", "Open the sample editor: load a file, see its waveform, set Start, Length and Loop.",
                                        [this] { openSamplePanel (KoniSynthProcessor::sourceSample); }).withResetSource (panelParams ([this] { return std::make_unique<SamplePanel> (koni, SampleIds::of (KoniSynthProcessor::sourceSample), [] {}); }))
                     .withExtraToggle (s, "sampleLoop", "Loop") // LED en la cabecera, como en Edit Sample...
                     .withRightBody (sampleWaveView, 160)      // la onda, en el sitio que dejan las perillas
                     .withKnob (s, "sampleLevel", "Level").withKnob (s, "sampleRoot", "Root").withKnob (s, "sampleStart", "Start")
                     .withKnob (s, "sampleLength", "Length");
        wavetableSection.withCombo (s, "wtTable")
                        .withHeaderButton ("Edit Table...", "Open the wavetable editor: see the frames, load your own table.", [this] { openWavetablePanel(); }).withResetSource (panelParams ([this] { return std::make_unique<WavetablePanel> (koni, KoniSynthProcessor::wtMain, [] {}); }))
                        .withRightBody (wtView, 160) // los fotogramas, en el sitio que dejan las perillas
                        .withKnob (s, "wtLevel", "Level").withKnob (s, "wtPosition", "Position").withKnob (s, "wtBreath", "Breath");
        // Math Models: cada modelo con el primer autor y el año del modelo publicado en que se basa (adaptado: Formula... y
        // docs/engines/synth.md)
        stringSection.withCombo (s, "stringExcite")
                     .withItemLabels ({ "None", "Noise Burst (Karplus 1983)", "Pick (Jaffe 1983)", "Bow (McIntyre 1983)", "Hammer (Hall 1992)",
                                        "E-Bow (Heet 1978)", "Modal (Adrien 1991)", "Reed (Guillemain 2005)", "Flute (Karjalainen 1991)",
                                        "Brass (Cook 1991)", "Banded (Essl 1999)", "Shaker (Cook 1997)", "Mallet (Avanzini 2001)" })
                     // El desplegable: None primero y después por año del modelo publicado (a igual año, en el orden del
                     // parámetro): E-Bow 1978; Noise Burst, Pick y Bow 1983; Modal, Flute y Brass 1991; Hammer 1992; Shaker 1997;
                     // Banded 1999; Mallet 2001; Reed 2005. El índice del parámetro (presets, automatización) no cambia
                     .withItemOrder ({ 0, 5, 1, 2, 3, 6, 8, 9, 4, 11, 10, 12, 7 })
                     .withHeaderButton ("Formula...", "Show the formula of the selected model, the published model it is based on, "
                                        "what KoniSynth adapts and the wave it gives with the current settings; with Modal, "
                                        "edit its modes.",
                                        [this] { openPanel ("Math Model: formulation", std::make_unique<MathModelPanel> (koni), 1100, 600); })
                     .withKnob (s, "stringLevel", "Level").withKnob (s, "stringDecay", "Decay")
                     .withKnob (s, "stringBright", "Bright").withKnob (s, "stringPick", "Position")
                     .withKnob (s, "stringDamping", "Damping").withKnob (s, "stringPickup", "Pickup")
                     .withKnob (s, "stringBowPressure", "Press").withKnob (s, "stringHammerFelt", "Felt").withKnob (s, "stringEbowDrive", "Drive")
                     .withKnob (s, "stringBuzz", "Buzz").withKnob (s, "stringHarmonic", "Harmonic")
                     .withKnob (s, "stringStiff", "Stiff").withKnob (s, "stringTension", "Tension")
                     .withKnob (s, "reedEmbouchure", "Embouch.").withKnob (s, "reedNoise", "Noise")
                     .withKnob (s, "fluteJet", "Jet").withKnob (s, "fluteNoise", "Noise")
                     .withKnob (s, "brassLip", "Lip").withKnob (s, "brassSlide", "Slide")
                     .withKnob (s, "bandedShape", "Shape").withKnob (s, "bandedExcite", "Excite")
                     .withKnob (s, "shakerType", "Type").withKnob (s, "shakerObjects", "Objects")
                     .withKnob (s, "shakerShake", "Shake").withKnob (s, "shakerTone", "Tone")
                     .withKnob (s, "malletHardness", "Hardness").withKnob (s, "malletMass", "Mass").withKnob (s, "malletDamp", "Damp")
                     // Solo las del modelo elegido (updateInert), en este orden fijo; como mucho 10 (Noise Burst y Pick): 2 filas de 5
                     // huecos, el mismo ancho con cualquier modelo
                     .withRightBody (mathView, 160) // la onda real con estos ajustes (MathMiniView)
                     .withSlotsPerRow (5).withControlRows (2);
        // Fuentes en pestañas: suenan sumadas; cada una con su nivel, LED y Mute/Solo
        sourceTabs = std::make_unique<SourceTabs> (s, std::vector<SourceTabs::Source> {
            { "Osc 1", &osc, "osc1Level", "osc1Mute" },
            { "Wavetable", &wavetableSection, "wtLevel", "wtMute", -1, noTable (KoniSynthProcessor::wtMain) },
            { "Sample", &sampleSection, "sampleLevel", "sampleMute", -1, noSample (KoniSynthProcessor::sourceSample) },
            { "Math Model", &stringSection, "stringLevel", "stringMute", -1, [this] { return koni.apvts.getRawParameterValue ("stringExcite")->load() < 0.5f; } } },
            Params::srcOsc1, koni.getParams().soloSource);
        // Display de onda: muestra la fuente de la pestaña elegida (vistas en el orden de Params::SourceIndex) y sus etiquetas
        // eligen la pestaña. 420 px de ancho mínimo: dos ciclos legibles y la lectura de una línea
        waveSection.withBody (waveView, 0, 725); // 725: las pastillas de su cabecera enteras (OSC 1 ... POST FILTER) y 165 px más de traza
        // Pin: Wave queda fijo a la izquierda del rack mientras el resto se desplaza (estado del panel, se guarda con él). Botón
        // pequeño en la línea del título, a la derecha (el cuerpo de Wave ocupa el marco entero: no lleva botones de cabecera)
        wavePin.setTooltip ("Pin the wave display: it stays on the left while the rest of the rack scrolls. Click again to release it.");
        wavePin.onClick = [this] { koni.apvts.state.setProperty ("wavePinned", ! (bool) koni.apvts.state.getProperty ("wavePinned", false), nullptr);
                                   updateMode(); };
        waveSection.addAndMakeVisible (wavePin);
        waveSection.stretchToFill = true; // el resto del ancho de la fila, para el display
        waveSection.bodyFlush = true;     // a ras del marco, como los displays de envolventes y LFO
        // Pestañas, vistas del display y fichas de la tira de señal van juntas: elegir en uno elige en los otros
        // src: fuente (Params::SourceIndex); también las vistas del display hasta NOISE (mismos índices). WT y Sample de Osc 2 /
        // Osc 3 no tienen vista propia: la de su oscilador, con su pestaña y su ficha
        const auto viewOf = [] (int src)
        {
            return src == Params::srcOsc2Wt || src == Params::srcOsc2Sample ? (int) Params::srcOsc2
                 : src == Params::srcOsc3Wt || src == Params::srcOsc3Sample ? (int) Params::srcOsc3 : src;
        };
        const auto pickSource = [this, viewOf] (int src)
        {
            const auto v = viewOf (src);
            waveView.setView (v);
            if (v < Params::srcOsc2) sourceTabs->show (v);
            if (v == Params::srcOsc2) osc2Tabs->show (src == Params::srcOsc2Wt ? 1 : src == Params::srcOsc2Sample ? 2 : 0);
            if (v == Params::srcOsc3) osc3Tabs->show (src == Params::srcOsc3Wt ? 1 : src == Params::srcOsc3Sample ? 2 : 0);
            signalStrip.setSelectedSource (v < WaveView::mix ? src : -1);
        };
        sourceTabs->onSelect = [pickSource] (int k) { pickSource (Params::srcOsc1 + k); };
        osc2Tabs->onSelect = [pickSource] (int k) { pickSource (k == 1 ? (int) Params::srcOsc2Wt : k == 2 ? (int) Params::srcOsc2Sample : (int) Params::srcOsc2); };
        osc3Tabs->onSelect = [pickSource] (int k) { pickSource (k == 1 ? (int) Params::srcOsc3Wt : k == 2 ? (int) Params::srcOsc3Sample : (int) Params::srcOsc3); };
        // Desde el display: OSC 2 / OSC 3 con la pestaña de la familia ya elegida (WT o Sample) no la cambian
        waveView.onViewPicked = [this, pickSource] (int v)
        {
            // MIX (vista 7) no es una fuente: el 7 de Params::SourceIndex es Osc 2 WT y pickSource lo llevaba a OSC 2
            if (v >= WaveView::mix)
            {
                waveView.setView (v);
                signalStrip.setSelectedSource (-1);
                return;
            }
            if ((v == Params::srcOsc2 && osc2Tabs->selected() != 0) || (v == Params::srcOsc3 && osc3Tabs->selected() != 0))
            {
                waveView.setView (v);
                return;
            }
            pickSource (v);
        };
        signalStrip.onSourcePicked = [this, pickSource, viewOf] (int src)
        {
            const auto v = viewOf (src);
            pickSource (src);
            // Desde la tira, además, el área con scroll sube (o baja) hasta las pestañas o el bloque de esa fuente
            scrollIntoView (v < Params::srcOsc2 ? static_cast<juce::Component*> (sourceTabs.get())
                          : v == Params::srcOsc2 ? static_cast<juce::Component*> (osc2Tabs.get())
                          : v == Params::srcOsc3 ? static_cast<juce::Component*> (osc3Tabs.get()) : &noiseSection);
        };
        // Mixer: el botón SIGNAL, en todos los motores. El Synth, con sus fuentes; los demás, solo Input y Master
        // Entrada de audio activa: en el standalone, canales de entrada encendidos en Audio/MIDI config; en un host, su bus
        signalStrip.inputActive = [this] { return audioInputActive(); };
        signalStrip.onMixer = [this]
        {
            const auto synth = engine == 0;
            auto mixer = std::make_unique<MixerPanel> (koni, synth);
            mixer->onVocoder = [this] { openVocoderPanel(); };
            openPanel ("Mixer", std::move (mixer), synth ? 1260 : 360, 460);
        };
        signalStrip.onSaturation = [this] { slideToComponent (&satSection); }; // módulo Saturation del rack
        signalStrip.onFxBlock = [this] (const juce::String& block) { slideToBlock (block); };
        signalStrip.onNavigate = [this] (const juce::String& anchor, const juce::StringArray& ids)
        {
            const auto id = anchor.isNotEmpty() ? anchor : ids[0];
            auto* c = id.isNotEmpty() ? revealParamControl (id) : nullptr;
            slideToComponent (c);
        };
        signalStrip.onShowControls = [this] (const juce::String& title, const juce::String& anchor, const juce::StringArray& ids,
                                             juce::Rectangle<int> area) { showStripControls (title, anchor, ids, area); };

        // 2. Forma: filtro + envolventes (sliders verticales, como en un panel de hardware)
        qualitySelector.addItemList ({ "Classic", "Balanced", "High Quality" }, 1);
        qualitySelector.setSelectedId (1, juce::dontSendNotification);
        qualitySelector.setTooltip ("Ladder quality (LP 24, LP 12, BP 12 and HP 12 only). Classic (default): the original filter. "
                                    "Balanced: 2x oversampling with antialiased drive: much less aliasing on high notes with Drive, moderate CPU. "
                                    "High Quality: 4x oversampling: the least aliasing, about twice the CPU of the Synth engine. "
                                    "Each mode has its own tone: the oversampled ones are brighter above the cutoff, Balanced a little less "
                                    "than High Quality. Saved with the project, not with presets. A change waits until all voices are silent "
                                    "(or use Apply now). Dimmed with the other filter modes: it can still be set, and applies to the ladder modes.");
        qualitySelector.onOpen = [this]
        {
            showQualityMenu (qualitySelector, "Ladder Quality", { "Classic (original, 1x)", "Balanced (2x + antialiased drive)", "High Quality (4x)" },
                             koni.getFilterQuality(), koni.isFilterQualityPending(),
                             [this] (int q) { koni.setFilterQuality (q); }, [this] { koni.applyFilterQualityNow(); });
        };
        filter.withToggle (s, "filterOn").withCombo (s, "filterMode")
              .withExtraToggle (s, "filterCleanDrive", "Clean") // Clean Filter Input (antes en el diálogo Saturation...)
              .withHeaderControl ("Ladder quality", qualitySelector, 190)
              .withKnob (s, "cutoff", "Cutoff").withKnob (s, "resonance", "Reso").withKnob (s, "filterDrive", "Drive")
              .withKnob (s, "filterEnv", "Env").withKnob (s, "filterKey", "Key").withKnob (s, "velToFilter", "Vel")
              .withKnob (s, "filterSpread", "Spread").withKnob (s, "filterBassComp", "Bass Comp")
              .withSideBody (filterView, 240).withControlRows (2) // respuesta del filtro a la izquierda; 4 + 3 perillas
              .withItemTooltips ({ "Ladder, 4 poles (24 dB/oct): the classic Moog low-pass.", "Ladder, 2 poles (12 dB/oct).",
                                   "Ladder band-pass.", "Ladder high-pass.", "State-variable low-pass (12 dB/oct), smooth like the Oberheim SEM.",
                                   "State-variable band-pass.", "State-variable high-pass.", "State-variable notch: removes a band.",
                                   "Korg35 low-pass of the MS-20: biting resonance that screams.", "Korg35 high-pass of the MS-20 (6 dB/oct, like the original).",
                                   "Comb resonator: all harmonics of Cutoff (metallic, plucked). Key 100 % to play in tune.",
                                   "Comb with negative feedback: odd harmonics only (hollow, like a closed pipe).",
                                   "Two band-pass filters in parallel, Spread apart: vowel-like formants.",
                                   "Two low-pass filters in series, Spread apart." });
        // Saturation: módulo propio (antes diálogo de Filter): en la cabecera la curva y Position (interruptor PRE <-> POST, como
        // Path de Noise); la curva de transferencia a la izquierda, a la altura del panel como las envolventes, con su punto de
        // Drive, y la perilla Drive. En el rack, sobre Amp Envelope / VCA (una fila cada uno, como Filter y Filter Envelope); la
        // tira SIGNAL dibuja la ruta (antes o después del filtro)
        satQualitySelector.addItemList ({ "Classic", "High", "Ultra" }, 1);
        satQualitySelector.setSelectedId (1, juce::dontSendNotification);
        satQualitySelector.setTooltip ("Saturation quality: how much the curve is oversampled against aliasing (inharmonic tones "
                                       "on high notes with a lot of Drive). Classic (default): 2x. High: 4x, about 20 dB less "
                                       "aliasing, about twice the CPU of the saturation. Ultra: 8x, about 40-60 dB less, about four "
                                       "times the CPU. The tone is the same; only the aliasing changes. Saved with the project, not "
                                       "with presets. A change waits until all voices are silent (or use Apply now).");
        satQualitySelector.onOpen = [this]
        {
            showQualityMenu (satQualitySelector, "Saturation Quality", { "Classic (2x)", "High (4x)", "Ultra (8x)" },
                             koni.getSatQuality(), koni.isSatQualityPending(),
                             [this] (int q) { koni.setSatQuality (q); }, [this] { koni.applyFilterQualityNow(); });
        };
        satSection.withCombo (s, "voiceSatMode").withHeaderControl ({}, satPosSwitch, satPosSwitch.compactWidth())
                  .withHeaderControl ("Quality", satQualitySelector, 120)
                  .withKnob (s, "voiceSatDrive", "Drive").withKnob (s, "voiceSatBias", "Bias").withKnob (s, "voiceSatTone", "Focus")
                  .withKnob (s, "voiceSatMix", "Mix").withKnob (s, "voiceSatOutput", "Output").withKnob (s, "voiceSatPlate", "Plate").withKnob (s, "voiceSatClipFreq", "RC")
                  .withControlRows (2)
                  .withSideBody (voiceSatView, 160, true);
        // Las dos envolventes con la misma caja: Env Curve en la cabecera (es una sola curva para las dos: Synth.h,
        // updateEnvelopes), display de 160 px y 4 faders; el paneo por voz y el VCA analógico (Click, Leak) van al diálogo VCA... de
        // Amp Envelope / VCA (el módulo del VCA)
        filterEnvSection.withCombo (s, "envCurve")
                        .withSlider (s, "filterAttack", "A").withSlider (s, "filterDecay", "D")
                        .withSlider (s, "filterSustain", "S").withSlider (s, "filterRelease", "R")
                        .withSideBody (filterEnvView, 160, true); // curva con asas A, D/S, R (UI/ModViews.h)
        ampEnvSection.withCombo (s, "envCurve")
                     .withHeaderButton ("VCA...", "The VCA: per-voice panning after it (V.Pan, Pan Mode), the analog VCA flaws (Click, "
                                        "Leak) and Feedback (its output back into the mixer).", paramDialog ("VCA", [] (ParamPanel& p, APVTS& st)
                         {
                             p.add ("Voice Pan").withKnob (st, "voicePan", "V.Pan").withKnob (st, "voicePanMode", "Pan Mode");
                             p.add ("Analog VCA").withKnob (st, "vcaClick", "Click").withKnob (st, "vcaLeak", "Leak");
                             p.add ("Feedback").withKnob (st, "voiceFeedback", "Feedback");
                         }))
                     .withSlider (s, "attack", "A").withSlider (s, "decay", "D")
                     .withSlider (s, "sustain", "S").withSlider (s, "release", "R")
                     .withSideBody (ampEnvView, 160, true);

        // Motores alternativos
        // Mandos en el panel del aparato (UI/ThereminPanel.h), con el LFO 1 dentro (vibrato / trémolo); Drift es el mismo
        // parámetro que el Drift de Oscillator. El pad va dentro, abajo y a todo el ancho: una sola pieza. FLOAT (franja de la
        // tapa derecha) abre además una copia en su ventana (padMode 2); la del panel sigue tocando
        thereminPanel.setPad (pad);
        connectTouchpad (pad);
        for (auto* b : { &thereminPanel.floatButton, &styloPanel.floatButton })
            b->onClick = [this] // al cerrar, vuelve al modo de antes (Docked u Hidden)
            {
                if (padMode() == 2)
                    setPadMode (padModeBeforeFloat);
                else
                {
                    padModeBeforeFloat = padMode();
                    setPadMode (2);
                }
            };
        thereminSection.withCombo (s, "thereminModel").withBody (thereminPanel, 0, ThereminPanel::minWidth);
        // Casio VL-1: un solo módulo con el panel del aparato (UI/Vl1Panel.h: pantalla, deslizadores, botonera con su
        // serigrafía PLAY / CAL, teclas de ritmo y el bloque ADSR; lo añadido, en recuadros discontinuos). Sin cabecera, como
        // el Polivoks; diseño de 1600 x 470 px, que se estira a lo ancho
        vl1Section.withBody (vl1Panel, 0, 1450);
        vl1Panel.make = [this] { return std::make_unique<Vl1Panel> (koni); };
        vl1Panel.setup = [this] (Vl1Panel& v) { v.onEditRhythms = [this] { openPanel ("VL-1 Rhythm Editor", std::make_unique<RhythmEditor> (koni, UserRhythms::Target::vl1), 1300, 400); }; };
        // Mandos en el panel de cada aparato (UI/StylophonePanel.h: 1968 / S-1, y el Gen X-2 con la disposición de su panel),
        // con las placas dentro, abajo y a todo el ancho: una sola pieza; FLOAT, a su derecha, como en el Theremin
        styloPanel.setPlates (styloPad);
        styloSection.withCombo (s, "styloModel").withBody (styloPanel, 0, StylophonePanel::minWidth);
        // Panel de cada aparato (UI/OmnichordPanel.h: OM-27 / OM-84), con los mandos, los ritmos, los botones de acorde y la
        // placa dentro; antes, la sección Omnichord Rhythm iba aparte. Modelo en la cabecera, como el del Stylophone; Edit
        // Rhythms... y Sync, también en la cabecera (no están en el aparato)
        omniSection.withHeaderButton ("Edit Rhythms...", "Open the rhythm editor: draw your own rhythms (User 1-8) with drum lanes and the "
                                      "automatic bass (root, low root, 5th, 3rd of the chord you hold). Each one is a MIDI file "
                                      "you can also edit elsewhere (drums on channel 10, bass on channel 2).",
                                      [this] { openPanel ("Omnichord Rhythm Editor", std::make_unique<RhythmEditor> (koni, UserRhythms::Target::omnichord), 1300, 560); })
                   .withCombo (s, "omniModel").withExtraToggle (s, "rhythmSync", "Sync")
                   .withHeaderControl ({}, omniFreeToggle, 90).withBody (omniPanel, 0, OmnichordPanel::minWidth);
        omniPanel.make = [this] { return std::make_unique<OmnichordPanel> (koni); };
        // Selector de kit: drumModel. drumKit, el de antes, no tiene control: su función la cubre este (Layout.h)
        drumSection.withCombo (s, "drumModel").withExtraToggle (s, "drumVelocity", "Velocity <-> Accent")
                   .withKnob (s, "drumTune", "Tune").withKnob (s, "drumDecay", "Decay").withKnob (s, "drumTone", "Tone")
                   .withKnob (s, "drumSnappy", "Snappy").withKnob (s, "drumAccent", "Accent")
                   // TR-606: sus seis mandos de nivel, en el orden del panel; solo visibles con ese kit (updateInert). Con el
                   // panel propio del 606 (UI/DrumKitPanel.h) esta sección no se muestra; quedan para su caso general
                   .withKnob (s, "d606Accent", "AC").withKnob (s, "d606BdLevel", "BD").withKnob (s, "d606SdLevel", "SD")
                   .withKnob (s, "d606TomLevel", "L/H Tom").withKnob (s, "d606CyLevel", "CY").withKnob (s, "d606HatLevel", "O/C Hat")
                   // TR-909: la fila de mandos de instrumento, en el orden del panel; solo con ese kit. Con su panel propio
                   // (UI/DrumKitPanel.h) esta sección no se muestra; quedan para su caso general, como los del 606
                   .withKnob (s, "d909BdTune", "BD Tune").withKnob (s, "d909BdLevel", "BD Lvl").withKnob (s, "d909BdAttack", "BD Att")
                   .withKnob (s, "d909BdDecay", "BD Dec").withKnob (s, "d909SdTune", "SD Tune").withKnob (s, "d909SdLevel", "SD Lvl")
                   .withKnob (s, "d909SdTone", "SD Tone").withKnob (s, "d909SdSnappy", "Snappy").withKnob (s, "d909LtTune", "LT Tune")
                   .withKnob (s, "d909LtLevel", "LT Lvl").withKnob (s, "d909LtDecay", "LT Dec").withKnob (s, "d909MtTune", "MT Tune")
                   .withKnob (s, "d909MtLevel", "MT Lvl").withKnob (s, "d909MtDecay", "MT Dec").withKnob (s, "d909HtTune", "HT Tune")
                   .withKnob (s, "d909HtLevel", "HT Lvl").withKnob (s, "d909HtDecay", "HT Dec").withKnob (s, "d909RsLevel", "RS Lvl")
                   .withKnob (s, "d909HcLevel", "HC Lvl").withKnob (s, "d909HhLevel", "HH Lvl").withKnob (s, "d909ChDecay", "CH Dec")
                   .withKnob (s, "d909OhDecay", "OH Dec").withKnob (s, "d909CrLevel", "CR Lvl").withKnob (s, "d909CrTune", "CR Tune")
                   .withKnob (s, "d909RdLevel", "RD Lvl").withKnob (s, "d909RdTune", "RD Tune")
                   // TR-909 / TR-707 / TR-727: carpeta de sus ROM (solo visible con esos kits, updateInert)
                   .withHeaderButton ("ROMs...", "TR-909 hi-hat, crash and ride ROMs (HN61256P PC43, PC42 and PC44) or the four "
                                      "TR-707 or TR-727 sound ROMs (IC34, IC35, IC19, IC22), 32 KiB each: they are not included, you "
                                      "provide them. Choose their folder, open it or rescan it. Without them those voices are "
                                      "silent.", [this] { drumRomMenu (nullptr); })
                   .withHeaderControl ({}, drumCh10Toggle, 120); // LED GM channel 10 (solo el canal de percusión GM)
        drumPatternSection.withHeaderButton ("Edit Rhythms...", "Open the rhythm editor: draw your own rhythms (User 1-8) on a grid of "
                                             "instrument lanes and steps. Each one is a MIDI file you can also edit elsewhere.",
                                             [this] { openPanel ("Rhythm Editor", std::make_unique<RhythmEditor> (koni, UserRhythms::Target::drums), 1300, 560); })
                          .withSortedCombo (s, "drumPattern").withExtraToggle (s, "rhythmSync", "Sync").withKnob (s, "drumPattern2", "+ Pattern")
                          .withKnob (s, "drumTempo", "Tempo").withKnob (s, "drumSwing", "Swing")
                          .withBody (drumLeds, 12, 0); // fila de LED de los pasos sobre las perillas
        fmSection.withHeaderButton ("Operators...", "Open the FM editor: ratio, level, envelope and keyboard scaling of the 6 operators.",
                                    [this] { openFmPanel(); }).withResetSource (panelParams ([this] { return std::make_unique<FmPanel> (koni); }))
                 .withHeaderButton ("Function...", "DX7 Function mode: route the mod wheel, foot controller, breath controller "
                                    "and aftertouch to LFO vibrato (Pitch), LFO tremolo (Amp) or EG Bias, each with its range; Mono and portamento.",
                                    [this] { openPanel ("FM Function", std::make_unique<FmFunctionPanel> (koni), 760, 560); })
                 .withHeaderButton ("Load .syx...", "Load a Yamaha DX7 voice or 32-voice bank (SysEx .syx file): operators, "
                                    "algorithm, LFO, pitch envelope, transpose and key sync, as stored in the voice.",
                                    [this] { chooseDx7Syx(); })
                 .withHeaderControl ("Voice", dx7VoiceBox, 190) // voces del .syx cargado (no es un parámetro)
                 .withCombo (s, "fmMode")
                 .withBody (dx7Panel, 0, 1400); // panel del DX7 (UI/Dx7Panel.h): 32 celdas, banda serigrafiada, LED + LCD
        // Teclas del panel que usan el editor: STORE = Save As; MEMORY SELECT INTERNAL = navegador de presets; CARTRIDGE = voces
        // del .syx cargado (o cargar uno); CARTRIDGE LOAD (FUNCTION 16) = cargar .syx
        dx7Panel.make = [this] { return std::make_unique<Dx7Panel> (koni); };
        dx7Panel.setup = [this] (Dx7Panel& d)
        {
            d.onStore = [this] { presetBar.askSaveAs(); };
            d.onInternal = [this] { if (presetBar.onBrowse) presetBar.onBrowse(); };
            d.onCartridge = [this] { if (dx7VoiceBox.isEnabled()) dx7VoiceBox.showPopup(); else chooseDx7Syx(); };
            d.onLoad = [this] { chooseDx7Syx(); };
        };
        dx7VoiceBox.onChange = [this] { if (const auto id = dx7VoiceBox.getSelectedId(); id > 0) koni.selectDx7Voice (id - 1); };
        fm1FirmwareBox.onChange = [this]
        {
            const auto id = fm1FirmwareBox.getSelectedId();
            if (id == fm1NoneId && koni.fm1Loaded() != juce::File())
                koni.chooseFm1 ({}); // None: para el aparato
            else if (id > 0 && id <= fm1BoxFiles.size() && fm1BoxFiles[id - 1] != koni.fm1Loaded())
                koni.chooseFm1 (fm1BoxFiles[id - 1]);
        };
        refreshDx7Voices();
        // 8-Bit/DPCM: un solo módulo con el panel de la consola elegida (UI/ChipPanel.h: Famicom, NES, Game Boy o Game Boy
        // Color, con los canales del chip en columnas; el driver del juego, en recuadro discontinuo). Sin cabecera, como el
        // VL-1; diseño de 1600 x 470 px, que se estira a lo ancho. Sample... (DPCM de usuario) y Frame Macros..., en el panel
        chipSection.withBody (chipPanel, 0, 1450)
                   .withResetSource (panelParams ([this] { return std::make_unique<SamplePanel> (koni, SampleIds::of (KoniSynthProcessor::dpcmSample), [] {}); }));
        chipPanel.make = [this] { return std::make_unique<ChipPanel> (koni); };
        chipPanel.setup = [this] (ChipPanel& c)
        {
            c.onModelPicked = [this] (int model) { loadRepresentative (7, model); };
            c.onSample = [this] { openSamplePanel (KoniSynthProcessor::dpcmSample); };
            c.onMacros = [this] { openChipMacros(); };
        };
        // Mega Drive: un solo módulo de 2U con el panel de la consola (UI/MegaDrivePanel.h, maqueta aprobada: User/Mega Drive/Panel); el diálogo Operators... (MdPanel) se conserva: mismo editor en una ventana aparte
        mdSection.withBody (megaDrivePanel, 0, 1450)
                 .withResetSource (panelParams ([this] { return std::make_unique<SamplePanel> (koni, SampleIds::of (KoniSynthProcessor::mdSample), [] {}); }));
        megaDrivePanel.make = [this] { return std::make_unique<MegaDrivePanel> (koni); };
        megaDrivePanel.setup = [this] (MegaDrivePanel& m)
        {
            m.onSample = [this] { openSamplePanel (KoniSynthProcessor::mdSample); };
            m.onMacros = [this] { openMdMacros(); };
            m.onOperators = [this] { openMdPanel(); };
        };
        // SNES: un solo módulo de 2U con el panel de la Super Famicom (UI/SnesPanel.h, maqueta aprobada: User/SNES/Panel); EJECT = Sample...
        snesSection.withBody (snesPanel, 0, 1450)
                   .withResetSource (panelParams ([this] { return std::make_unique<SamplePanel> (koni, SampleIds::of (KoniSynthProcessor::snesSample), [] {}); }));
        snesPanel.make = [this] { return std::make_unique<SnesPanel> (koni); };
        snesPanel.setup = [this] (SnesPanel& sn)
        {
            sn.onSample = [this] { openSamplePanel (KoniSynthProcessor::snesSample); };
            sn.onMacros = [this] { openSnesMacros(); };
        };
        // N64: un solo módulo de 2U con el panel de la consola (UI/N64Panel.h, maqueta aprobada: User/N64/Panel); Sample... en la
        // bahía de expansión
        n64Section.withBody (n64Panel, 0, 1450)
                  .withResetSource (panelParams ([this] { return std::make_unique<SamplePanel> (koni, SampleIds::of (KoniSynthProcessor::n64Sample), [] {}); }));
        n64Panel.make = [this] { return std::make_unique<N64Panel> (koni); };
        n64Panel.setup = [this] (N64Panel& n) { n.onSample = [this] { openSamplePanel (KoniSynthProcessor::n64Sample); }; };
        // OPL: un solo módulo de 2U con la placa del modelo (UI/OplBoardPanel.h, maqueta aprobada: User/OPL/Panel); el modelo y
        // OPERATORS... en la placa. El diálogo Operators... (OplPanel) se conserva: mismo editor en una ventana aparte
        oplSection.withBody (oplBoardPanel, 0, 1450)
                  .withResetSource (panelParams ([this] { return std::make_unique<OplPanel> (koni); }));
        oplBoardPanel.make = [this] { return std::make_unique<OplBoardPanel> (koni); };
        // GOLD... (OPL3): la etapa de salida TDA8425 y el módulo de surround SP2 (YM7128B) de la AdLib Gold 1000; el
        // interruptor GOLD va en la placa
        auto goldDialog = paramDialog ("AdLib Gold", [] (ParamPanel& p, APVTS& st)
            {
                p.add ("TDA8425 Output").withToggle (st, "oplGold")
                                        .withKnob (st, "oplGoldBass", "Bass").withKnob (st, "oplGoldTreble", "Treble")
                                        .withKnob (st, "oplGoldStereo", "Stereo"); // 4 posiciones: conmutador por pasos
                p.add ("SP2 Surround").withCombo (st, "oplGoldSurround").withKnob (st, "oplGoldLevel", "Level");
            });
        oplBoardPanel.setup = [this, gold = goldDialog.open] (OplBoardPanel& o) // copia: se usa en cada creación del panel
        {
            o.onOperators = [this] { openOplPanel(); };
            o.onGold = gold;
        };
        oplSection.withResetSource (std::move (goldDialog.ids)); // Reset del bloque: también los del diálogo
        // Polivoks: un solo módulo con el panel del aparato (UI/PolivoksPanel.h: cada mando en su sitio medido, rótulo en inglés
        // y el original ruso debajo; Drift y la tecla RANGE (Original por defecto / Extended), que no están en el aparato, en
        // la columna de СЕТЬ). Sin cabecera: el panel gana sus 28 px de alto y, para no deformarse, un 5,6 % de ancho
        // (cuerpo de ~497 px de alto en el rack: 1300 x 525 / 497 = 1373 -> 1375). La columna de СЕТЬ, ensanchada para RANGE,
        // DRIFT y el pedal ПЕДАЛЬ, lleva el diseño a 1577,2 px (1375 x 1577,2 / 1428 = 1518,6 -> 1520)
        pvSection.withBody (polivoksPanel, 0, 1520);
        polivoksPanel.make = [this] { return std::make_unique<PolivoksPanel> (koni); };
        // Drum Machine con un kit con panel (todos salvo el TR-727): un solo módulo con el panel del kit (UI/DrumKitPanel.h; cambia con
        // drumModel). Con el TR-727, las secciones Drum Kit y Pattern de siempre (drumKitPanelShown)
        // Selector de kit, Velocity <-> Accent, GM channel 10 y Edit Rhythms... van en el lateral auxiliar del panel
        // (DkSoftware), no en la cabecera. A ras del marco y estirada hasta el borde visible (placeRack): la cara crece
        drumKitSection.bodyFlush = true;
        drumKitSection.withBody (drumKitPanel, 0, (int) DrumKitPanel::designW);
        drumKitPanel.make = [this] { return std::make_unique<DrumKitPanel> (koni); };
        drumKitPanel.setup = [this] (DrumKitPanel& d)
        {
            d.onEditRhythms() = [this] { openPanel ("Rhythm Editor", std::make_unique<RhythmEditor> (koni, UserRhythms::Target::drums), 1300, 560); };
            // Locate... del lateral y la ranura del cartucho del 707 y el 727
            d.onRomMenu() = [this] (juce::Component& button) { drumRomMenu (&button); };
        };
        // MT-32: un solo módulo de 2U con el frontal del aparato (UI/Mt32Panel.h, maqueta aprobada: User/MT-32/Panel); ROMs... en
        // el juego de ROM del panel
        mt32Section.withBody (mt32Panel, 0, 1450);
        mt32Panel.make = [this] { return std::make_unique<Mt32Panel> (koni); };
        mt32Panel.setup = [this] (Mt32Panel& m) { m.onRoms = [this] { mt32RomMenu(); }; };
        // Gravis UltraSound: un solo módulo de 2U con la tarjeta (UI/GusPanel.h, maqueta aprobada: User/GUS/Panel); RAM, modelo,
        // voces, programa, PATCHES..., puentes del driver y el mapa de voces, dibujados sobre ella
        gusSection.withBody (gusPanel, 0, 1450);
        gusPanel.make = [this] { return std::make_unique<GusPanel> (koni); };
        gusPanel.setup = [this] (GusPanel& g) { g.onPatches = [this] { gusPatchMenu(); }; };
        fm1Section.withHeaderButton ("Load .fwsc...", "Load an M-VAVE FM-1 firmware package (.fwsc): M-VAVE's own or a community one. "
                                     "KoniSynth does not include any. The preset saves which firmware it uses, as with samples.",
                                     [this] { chooseFm1Fwsc(); })
                  .withHeaderControl ("Firmware", fm1FirmwareBox, 220) // los .fwsc de la carpeta de firmwares (no es un parámetro)
                  // la pantalla (240 px, a escala 2 si cabe) con los mandos del panel a los lados
                  .withBody (fm1Device, 0, Fm1Device::kLeftMin + Fm1Device::kRightMin + 240 + 40);
        fm1Missing = std::make_unique<MissingFrame> (*fm1Section.headerButton (0),
                                                     [this] { return fm1BoxFiles.isEmpty() && koni.fm1Loaded() == juce::File(); });
        fm1Section.stretchToFill = true; // todo el ancho de la fila: la pantalla llega a todo el alto y sobra para los mandos
        // Minimoog Model D: un solo módulo con el panel del aparato (UI/MinimoogPanel.h, maqueta aprobada: User/Minimoog/Panel):
        // cada mando en su sitio de la foto ortogonal; debajo, el controlador de la mano izquierda y el listón con la insignia.
        // El modelo (C 1970, D 1970, D 1978) es el desplegable de la cabecera y cambia la cara del panel. Diseño 1600 x 505: con
        // el cuerpo de ~469 px de alto en el rack, 469 x 1600 / 505 = 1486 -> 1490 px de ancho mínimo; se estira al ancho visible
        mmSection.withCombo (s, "mmModel").withBody (minimoogPanel, 0, 1490);
        minimoogPanel.make = [this] { return std::make_unique<MinimoogPanel> (koni); };
        // Aelita: un solo módulo con el panel del aparato (UI/AelitaPanel.h). Diseño de 1600 x 512: con el cuerpo de
        // ~469 px de alto en el rack, 469 x 1600 / 512 = 1466 -> 1470 px de ancho mínimo
        aelitaSection.withBody (aelitaPanel, 0, 1470);
        aelitaPanel.make = [this] { return std::make_unique<AelitaPanel> (koni); };
        // Alisa: igual, con el modelo (1377 o 1387) en el desplegable de la cabecera (UI/AlisaPanel.h). Diseño de
        // 1600 x 548: 469 x 1600 / 548 = 1369 -> 1370 px de ancho mínimo
        alisaSection.withCombo (s, "alModel").withBody (alisaPanel, 0, 1370);
        alisaPanel.make = [this] { return std::make_unique<AlisaPanel> (koni); };
        // Bass Station Rack: igual (UI/BassStationPanel.h)
        bassStationSection.withBody (bassStationPanel, 0, 1450);
        bassStationPanel.make = [this] { return std::make_unique<BassStationPanel> (koni); };
        // DDSP Neural Network: un módulo de 2U con sus cuatro tableros en pestañas a su izquierda (UI/DdspTabs.h)
        ddspSection.withBody (ddspPanel, 0, 1530).withResetSource ([] { return DdspUi::extraIds(); });
        ddspSection.bodyFlush = true;
        ddspPanel.make = [this] { return std::make_unique<DdspBoards> (ddspUi(), ddspActions()); };
        ddspPanel.setup = [this] (DdspBoards&) { ddspTabs.showSelected(); };
        // ANS: a todo el ancho de la fila (como los paneles de aparato); Speed, Emulsion, placa, registros y herramientas en
        // AnsRack. Los registros son barras, no mandos: entran en el Reset del bloque por su lista
        ansSection.withCombo (s, "ansScore").withExtraToggle (s, "ansHold", "Hold")
                  .withResetSource ([] { juce::StringArray ids; for (int b = 1; b <= 20; ++b) ids.add ("ansReg" + juce::String (b)); return ids; })
                  .withBody (ansRack, 0, AnsRack::minWidth);
        setPanelProportions(); // tras el último withBody: usa sus anchos mínimos
        ansRack.make = [this] { return std::make_unique<AnsRack> (koni); };
        ansSection.stretchToFill = true;
        // MOD FX: Phaser y Flanger en 2 × 2 (1U + 1U); Freq Shifter 2U, Shift solo en la primera fila
        flangerSection.withToggle (s, "flangerOn").withExtraToggle (s, "flangerMatrix", "Matrix")
                      .withKnob (s, "flangerRate", "Rate").withKnob (s, "flangerRange", "Range").withKnob (s, "flangerColor", "Color")
                      .withKnob (s, "flangerMix", "Mix").withControlRows (2).withControlUnit (80);
        // Freq Shifter: el espectro arriba y una columna de tres perillas centrada debajo (filas de 100 px: dial de 60 px)
        fshiftSection.withToggle (s, "fshiftOn")
                     .withKnob (s, "fshiftHz", "Shift").withKnob (s, "fshiftBalance", "Up/Down").withKnob (s, "fshiftMix", "Mix")
                     .withBody (fshiftView, Section::bodyAboveControls, fxScreenWidth).withControlRows (3)
                     .withControlRowHeight (100).withCentredRows().withControlUnit (90);
        leslieSection.withToggle (s, "leslieOn")
                     .withBody (leslieSpeedKeys, 30, leslieSpeedKeys.preferredWidth())
                     .withKnob (s, "leslieDrive", "Drive").withKnob (s, "leslieMix", "Mix").withControlUnit (90);
        // Spring: el tanque de muelles arriba y dos perillas grandes, una sobre otra (filas de 130 px: dial de 88 px)
        springSection.withToggle (s, "springOn").withKnob (s, "springDecay", "Decay").withKnob (s, "springMix", "Mix")
                     .withBody (springTankDecor, Section::bodyAboveControls, 0)
                     .withControlRows (2).withControlRowHeight (130).withCentredRows().withControlUnit (110).withDialMax (88);
        // 3. Entrada, vocoder y modulación
        // Input Gain y Monitor: en el Mixer (botón SIGNAL), con los medidores de la entrada; ya no hay módulo Input en el rack
        // Vocoder: diálogo desde el Mixer (botón Vocoder... sobre la tira Input, openVocoderPanel); no hay bloque IN en el rack
        // Destinos de LFO 1 y LFO 2: cables del panel MOD PATCH (lfoPatchSection), no desplegables
        lfo.withToggle (s, "lfoOn")
           .withBody (lfoView, Section::bodyAboveControls, 0) // forma, alcance en el destino, Depth y Rate arrastrables (UI/ModViews.h)
           .withKnob (s, "lfoRate", "Rate").withKnob (s, "lfoDepth", "Depth").withKnob (s, "lfoShape", "Shape").withKnob (s, "lfoSync", "Sync")
           .withControlRows (2); // módulo vertical: la forma arriba, 2 × 2 perillas
        lfoPatchSection.withBody (lfoBay, 0, lfoBay.preferredWidth()); // parrilla: columna de salidas + 7 columnas de 58 px
        lfoBay.onNotice = [this] (const juce::String& text) { lfoPatchSection.setNotice (text); }; // en la línea del título
        lfoBay.setZoom ([this] { openLfoPatchPanel(); }, "Open the Mod Patch in a larger panel: the same cables, easier to reach.");
        // El botón Matrix... está en la barra MOD (con las fuentes de la matriz y Random Fade), no en LFO 2
        modBar.onMatrix = [this] { openPanel ("Modulation Matrix", std::make_unique<MatrixPanel> (koni), 1100, 520); };
        modBar.matrixIds = panelParams ([this] { return std::make_unique<MatrixPanel> (koni); });
        lfo2Section.withToggle (s, "lfo2On")
                   .withBody (lfo2View, Section::bodyAboveControls, 0)
                   .withKnob (s, "lfo2Rate", "Rate").withKnob (s, "lfo2Depth", "Depth").withKnob (s, "lfo2Shape", "Shape").withKnob (s, "lfo2Sync", "Sync")
                   .withControlRows (2);
        formantSection.withToggle (s, "formantOn").withCombo (s, "formantVoice").withExtraToggle (s, "formantTune", "Tune F1")
                      .withKnob (s, "formantVowel", "Vowel").withKnob (s, "formantShift", "Shift").withKnob (s, "formantRate", "Morph")
                      .withKnob (s, "formantDepth", "Depth").withKnob (s, "formantMix", "Mix").withKnob (s, "formantModel", "Model")
                      .withSideBody (formantView, fxScreenWidth) // carta de vocales F1 / F2
                      .withRowBreak (3).withControlUnit (72); // 1U del grupo COLOR: 3 + 2 perillas
        // Voice MIDI Control: cómo responde el Synth a lo que se toca (modo de voz, glide, rueda, aftertouch, MPE) y cómo reparte
        // las voces (asignación, fase de los osciladores, tolerancias); antes, parte en el diálogo Voice... Un solo desplegable
        // por sección: el modo en la cabecera, las otras tres elecciones como perillas. Canal MIDI, afinación fina, rango de
        // bend y perfiles de controlador son globales (botón MIDI junto al selector de motor)
        controllerSection.withCombo (s, "voiceMode").withExtraToggle (s, "mpeOn", "MPE")
                         .withKnob (s, "glide", "Glide").withKnob (s, "modWheelDepth", "Mod Wheel").withKnob (s, "mpeBendRange", "MPE Bend")
                         .withKnob (s, "atFilter", "AT Filt").withKnob (s, "atVibrato", "AT Vib").withKnob (s, "atAmp", "AT Vol")
                         .withKnob (s, "voiceAssign", "Assign").withKnob (s, "oscPhase", "Phase").withKnob (s, "voiceTolerance", "Toler.")
                         .withKnob (s, "keyPriority", "Priority").withKnob (s, "unisonStack", "Stack").withKnob (s, "voiceDetune", "Detune")
                         .withKnob (s, "voiceCount", "Voices").withKnob (s, "glideMode", "Glide From")
                         .withControlRows (5); // módulo vertical: 5 filas de 3
        // Rótulos de palanca que distinguen las opciones (la primera palabra sería PER en las dos, o PER / LAST)
        controllerSection.knobFor ("voiceTolerance")->key.upText = "CARD"; // Per Voice Card
        controllerSection.knobFor ("voiceTolerance")->key.downText = "NOTE"; // Per Note
        controllerSection.knobFor ("glideMode")->key.upText = "VOICE";     // Per Voice; abajo, LAST (Last Note)
        // Arpegiador, secuenciador, Chord Memory y macros de interpretación: baldosas a la izquierda del teclado y capas por
        // delante del rack (UI/PlayDock.h); Assign... de las macros abre su diálogo de siempre
        playDock.setHome (content);
        playDock.model.openMacros = [this] { openPerfMacroPanel(); };

        // 4–5. Efectos en el orden de la cadena y master
        // COLOR: dos columnas 1U + 1U al 50 % (fxColumns), Crush / Tube y Formant / EQ, leídas de arriba abajo en el orden de la
        // cadena. Todas con la misma forma: pantalla de 160 px a la izquierda y perillas en rejilla de 72 px a la derecha
        crushSection.withToggle (s, "crushOn")
                    .withKnob (s, "crushBits", "Bits").withKnob (s, "crushRate", "Rate").withKnob (s, "crushDrive", "Drive")
                    .withKnob (s, "crushMix", "Mix").withSideBody (crushView, fxScreenWidth).withControlRows (2).withControlUnit (72);
        phaserSection.withToggle (s, "phaserOn")
                     .withKnob (s, "phaserRate", "Rate").withKnob (s, "phaserDepth", "Depth")
                     .withKnob (s, "phaserFeedback", "Color").withKnob (s, "phaserMix", "Mix").withControlRows (2).withControlUnit (80);
        tube.withToggle (s, "tubeOn")
            .withKnob (s, "tubeDrive", "Drive").withKnob (s, "tubeBias", "Bias").withSideBody (tubeView, fxScreenWidth)
            .withControlRows (2).withControlUnit (72); // una perilla debajo de otra, junto a la curva
        // EQ: en el panel, como el de un ampli (Bass / Mid / Treble); todo lo demás, curva y nodos en EQ Bands...
        eqSection.withToggle (s, "eqOn")
                 .withHeaderButton ("EQ Bands...", "Parametric EQ: low/high cuts, shelves, two mid bands with Q, and the response curve "
                                    "over the live spectrum (drag the nodes).", [this] { openPanel ("Equalizer", std::make_unique<EqPanel> (koni), 1180, 640); }).withResetSource (panelParams ([this] { return std::make_unique<EqPanel> (koni); }))
                 .withKnob (s, "eqLowGain", "Bass").withKnob (s, "eqMid1Gain", "Mid").withKnob (s, "eqHighGain", "Treble")
                 .withKnob (s, "eqOutput", "Output") // en el panel (antes en EQ Bands...)
                 .withSideBody (eqMiniCurve, fxScreenWidth).withRowBreak (3).withControlUnit (72); // curva (un clic abre EQ Bands...); 3 + 1 perillas
        eqMiniCurve.rate = [this] { return koni.getSampleRate(); };
        eqMiniCurve.onClick = [this] { openPanel ("Equalizer", std::make_unique<EqPanel> (koni), 1180, 640); };
        // Ampli: modelo y mandos de un ampli en el panel; Presence, Sag y Output en Cabinet...
        // Amp con su pantalla (la pantalla solo actúa con el ampli encendido): todo en el módulo, sin diálogo (antes Cabinet...),
        // a todo el alto del rack (rackFull): previo y tone stack, etapa de potencia, válvula y pantalla. Un solo desplegable por
        // sección (el modelo): el tipo de pantalla y la válvula, como perillas; Load IR... en la cabecera y el nombre de la IR
        // cargada en la cabecera (refreshCabIrInfo)
        ampSection.withToggle (s, "ampOn").withCombo (s, "ampModel")
                  .withHeaderButton ("Load IR...", "Load your own cabinet impulse response (WAV, AIFF, FLAC; up to 3 s) and select User "
                                     "IR in Cab Type. The file is referenced by user presets, like samples.", [this] { chooseCabIr(); })
                  .withKnob (s, "ampGain", "Gain").withKnob (s, "ampBass", "Bass").withKnob (s, "ampMid", "Mid").withKnob (s, "ampTreble", "Treble")
                  .withKnob (s, "ampMaster", "Master").withKnob (s, "ampPresence", "Presence").withKnob (s, "ampSag", "Sag").withKnob (s, "ampOutput", "Output")
                  .withKnob (s, "ampValve", "Valve").withKnob (s, "cabType", "Cab Type").withKnob (s, "cabMix", "Cab Mix")
                  .withControlRows (4); // 4 filas de 3 en el orden de la señal: previo, tone stack, potencia y pantalla
        // DYNAMICS, todo en el rack (antes, Sidechain... abría un diálogo que repetía el Transient, parte del compresor y el
        // limitador de OUTPUT): primero el Compressor a todo el alto, con su curva de transferencia y su medidor de reducción a
        // la izquierda (editable: codo = Threshold / Makeup, extremo = Ratio) y dos filas de mandos; después Transient (ataque y
        // cola de cada golpe, sin depender del nivel; mandos en columna) y, debajo, Sidechain: qué mueve al compresor, un
        // interruptor (apagado: el propio sonido; Audio In: la entrada de audio, ducking) y el paso alto del detector
        transSection.withToggle (s, "transOn").withKnob (s, "transAttack", "Attack").withKnob (s, "transSustain", "Sustain")
                    .withSideBody (transView, fxScreenWidth).withControlRows (2).withControlUnit (72);
        // De-esser / banda dinámica: tras el transient, antes del compresor (en el rack, a su derecha)
        deessSection.withToggle (s, "deessOn")
                    .withKnob (s, "deessFreq", "Freq").withKnob (s, "deessThreshold", "Thresh")
                    .withKnob (s, "deessRange", "Range").withKnob (s, "deessQ", "Q").withControlRows (2).withControlUnit (72);
        sidechainSection.withExtraToggle (s, "compSource", "Audio In").withKnob (s, "compScHpf", "SC HPF")
                        .withSideBody (scHpfView, fxScreenWidth); // respuesta del paso alto del detector y la llave
        compSection.withToggle (s, "compOn").withCombo (s, "compMode")
                   .withKnob (s, "compThreshold", "Thresh").withKnob (s, "compRatio", "Ratio").withKnob (s, "compKnee", "Knee")
                   .withKnob (s, "compMakeup", "Makeup").withKnob (s, "compAttack", "Attack").withKnob (s, "compRelease", "Release")
                   .withKnob (s, "compMix", "Mix").withControlRows (4).withControlUnit (80)
                   .withSideBody (compStack, fxScreenWidth); // curva de transferencia arriba y VU de aguja de la reducción debajo
        compCurve.hideCompMeter(); // la barra GR va en el VU (NeedleVu): la curva gana sus 45 px
        // ENSEMBLE: el modo, en teclas segmentadas sobre las perillas (chorusModeKeys / leslieSpeedKeys), no en la cabecera
        chorusSection.withToggle (s, "chorusOn")
                     .withBody (chorusModeKeys, 30, chorusModeKeys.preferredWidth())
                     .withKnob (s, "chorusMix", "Mix").withKnob (s, "chorusDepth", "Depth").withControlUnit (90);
        // SPACE: Echo, Plate y Spring, tres módulos 2U en el orden del audio (case fxSpace). Los parámetros de los diálogos
        // Tone/Wow... y Diffusion... vuelven al panel. Echo: tiempo (Time, Sync, Ping-Pong) y Mix arriba; el bucle (Feedback y
        // su Tone y Wow) debajo
        // Echo: repeticiones arriba; dos filas de tres perillas y, debajo en el centro, el interruptor Ping-Pong
        echo.withToggle (s, "echoOn").withCombo (s, "echoMode")
            .withKnob (s, "echoTime", "Time").withKnob (s, "echoSync", "Sync").withKnob (s, "echoMix", "Mix")
            .withKnob (s, "echoFeedback", "Feedback").withKnob (s, "echoTone", "Tone").withKnob (s, "echoWow", "Wow")
            .withKnob (s, "echoPingPong", "Ping-Pong")
            .withBody (echoView, Section::bodyAboveControls, 0).withControlRows (3).withSlotsPerRow (3)
            .withControlRowHeight (96).withCentredRows().withControlUnit (84);
        // Plate: la cola arriba y tres filas de hasta cuatro perillas, centradas (4 + 4 + 1)
        ambient.withToggle (s, "ambientOn").withExtraToggle (s, "reverbFreeze", "Freeze")
               .withKnob (s, "reverbDecay", "Decay").withKnob (s, "ambientSize", "Size").withKnob (s, "ambientMix", "Mix")
               .withKnob (s, "reverbPredelay", "Predelay").withKnob (s, "reverbDiffusion", "Diffusion").withKnob (s, "reverbDamp", "Damp")
               .withKnob (s, "reverbTone", "Tone").withKnob (s, "reverbMod", "Mod").withKnob (s, "reverbWidth", "Width")
               .withBody (plateView, Section::bodyAboveControls, 0).withControlRows (3).withSlotsPerRow (4)
               .withControlRowHeight (96).withCentredRows().withControlUnit (84);
        // Media: la casete arriba y una columna de cuatro perillas centrada debajo
        mediaSection.withToggle (s, "mediaOn").withCombo (s, "mediaType")
                    .withKnob (s, "mediaAge", "Age").withKnob (s, "mediaNoise", "Noise")
                    .withKnob (s, "mediaWow", "Wow").withKnob (s, "mediaDrive", "Drive")
                    .withControlRows (4).withControlRowHeight (90).withCentredRows().withControlUnit (90)
                    .withBody (cassetteDecor, Section::bodyAboveControls, 0);
        limiterSection.withToggle (s, "limOn").withCombo (s, "limLookahead")
                      .withKnob (s, "limCeiling", "Ceiling").withKnob (s, "limRelease", "Release");
        // Medidores de OUTPUT: pico L / R de la salida y reducción del limitador, a todo el alto junto a Master y Limiter
        meterSection.withBody (outputMeters, 0, 70);
        // Tempo: el reloj del motor activo, el mismo que muestra y edita el LED del BPM (BpmDisplay::clockParam): Drum Machine,
        // Omnichord y VL-1 tienen el suyo (también en su sección); el resto, el tempo interno (arpegiador, secuenciador, eco y
        // LFO sincronizados). Hay una perilla por reloj y updateInert deja visible solo la del motor elegido
        master.withKnob (s, "outputGain", "Gain").withKnob (s, "monoOut", "Mono")
              .withKnob (s, "monoBass", "Bass Mono").withKnob (s, "monoBassFreq", "Mono Freq")
              .withKnob (s, "arpBpm", "Tempo").withKnob (s, "drumTempo", "Tempo").withKnob (s, "omniTempo", "Tempo")
              .withKnob (s, "vl1Tempo", "Tempo");

        refreshSampleInfo();
        startTimerHz (2); // el host puede restaurar un estado con otro sample con el editor abierto
        ringTimer.tick = [this]
        {
            updateRings();
            numpadKeys.releaseStale();
        };
        addKeyListener (&numpadKeys);
        keyboard.addKeyListener (&numpadKeys); // antes que los favoritos 1-9 del teclado en pantalla
        ringTimer.startTimerHz (30);

        for (auto* c : { &master, &lfo, &lfoPatchSection, &echo, &ambient, &tube, &eqSection, &crushSection, &phaserSection, &lfo2Section, &formantSection, &chorusSection, &mediaSection, &controllerSection, &flangerSection, &fshiftSection, &leslieSection, &springSection,
                         &transSection, &deessSection, &sidechainSection, &compSection, &limiterSection, &meterSection, &ampSection })
            rows.addAndMakeVisible (*c);
        // Glifo de cada módulo de efectos en la banda del título (FxDeco::glyph, Widgets.h): dibujo de línea fina de lo que es
        for (const auto& [sec, kind] : std::initializer_list<std::pair<Section*, const char*>> {
                 { &crushSection, "bits" }, { &formantSection, "formant" }, { &tube, "valve" }, { &eqSection, "eqsl" },
                 { &ampSection, "valve2" }, { &transSection, "spike" }, { &deessSection, "deess" }, { &sidechainSection, "key" }, { &compSection, "needle" },
                 { &phaserSection, "phase" }, { &flangerSection, "comb" }, { &fshiftSection, "shift" }, { &chorusSection, "chorus" },
                 { &leslieSection, "rotor" }, { &echo, "reels" }, { &ambient, "plate" }, { &springSection, "coil" },
                 { &mediaSection, "cassette" }, { &master, "fader" }, { &limiterSection, "brick" }, { &meterSection, "meters" },
                })
            sec->withGlyph (kind);
        rows.addChildComponent (*sourceTabs);
        rows.addChildComponent (*osc2Tabs);
        rows.addChildComponent (*osc3Tabs);
        content.addChildComponent (modBar);
        for (auto* c : std::initializer_list<juce::Component*> { &signalStrip, &waveSection, &filter, &complexSection, &noiseSection, &thereminSection,
                                                                 &vl1Section, &styloSection, &omniSection,
                                                                 &drumSection, &drumPatternSection, &fmSection, &chipSection, &mdSection, &snesSection, &n64Section, &oplSection, &mt32Section, &gusSection, &fm1Section, &pvSection,
                                                                 &mmSection, &aelitaSection, &alisaSection, &bassStationSection, &ddspTabs,
                                                                 &ansSection, &filterEnvSection, &satSection,
                                                                 &ampEnvSection })
            rows.addChildComponent (*c);
        rows.addChildComponent (drumKitSection); // panel de los kits de la Drum Machine (DrumKitPanel)
        for (auto* c : std::initializer_list<juce::Component*> { &keyboard, &playDock.tiles, &playDock.macroTile }) // pad: en su sección; styloPad: en styloPanel
            content.addChildComponent (*c);
        rowsView.setViewedComponent (&rows, false);
        rowsView.horizontal = true;                // rack: módulos de izquierda a derecha (layoutRack)
        rowsView.wheelScroll = false;              // la rueda no mueve el rack: arrastre en zonas sin función y barra
        rowsView.setScrollBarsShown (false, true); // solo horizontal: el rack toma el alto disponible
        rowsView.setScrollBarThickness (rackScrollBar);
        // Desplazamiento solo con la barra y la rueda: arrastrar el fondo no mueve el panel (un arrastre que empieza en un
        // hueco, un marco o un cable no debe desplazar las filas)
        rowsView.setScrollOnDragMode (juce::Viewport::ScrollOnDragMode::never);
        // Salvo en lo que no hace nada: el fondo del rack, el marco y el título de una sección, la celda de una perilla fuera
        // del dial y los rótulos fijos; ahí,
        // arrastrar desplaza el rack (WheelGate.h, enableInertDrag)
        rowsView.enableInertDrag (rows, [this] (juce::Component* c, juce::Point<int> p)
        {
            if (c == &rows || dynamic_cast<Section*> (c) != nullptr || dynamic_cast<juce::GroupComponent*> (c) != nullptr
                || dynamic_cast<Knob*> (c) != nullptr) // la celda de una perilla fuera del dial y su caja (DialSlider)
                return true;
            if (const auto* surface = dynamic_cast<RackSurface*> (c)) // fondo de un panel de aparato (DX7, Polivoks...)
                return surface->inertAt (p);
            if (auto* l = dynamic_cast<juce::Label*> (c))
                return ! l->isEditableOnSingleClick() && ! l->isEditableOnDoubleClick() && l->getParentComponent() != nullptr
                    && dynamic_cast<juce::Slider*> (l->getParentComponent()) == nullptr;
            return false;
        });
        content.addAndMakeVisible (rowsView);
        // Ventana flotante del motor: el mismo rack con scroll horizontal (barra; arrastre en lo que no hace nada)
        engineFloatView.setViewedComponent (&engineFloatRows, false);
        engineFloatView.horizontal = true;
        engineFloatView.wheelScroll = false;
        engineFloatView.setScrollBarsShown (false, true);
        engineFloatView.setScrollBarThickness (rackScrollBar);
        engineFloatView.setScrollOnDragMode (juce::Viewport::ScrollOnDragMode::never);
        engineFloatView.enableInertDrag (engineFloatRows, [this] (juce::Component* c, juce::Point<int> p)
        {
            if (c == &engineFloatRows || dynamic_cast<Section*> (c) != nullptr || dynamic_cast<juce::GroupComponent*> (c) != nullptr
                || dynamic_cast<Knob*> (c) != nullptr)
                return true;
            if (const auto* surface = dynamic_cast<RackSurface*> (c))
                return surface->inertAt (p);
            return false;
        });
        engineFloatBody.addAndMakeVisible (engineFloatView);
        engineFloatBody.onResize = [this] { layoutEngineFloat(); };
        // Capas de PLAY justo por encima del rack en el orden de dibujo: por delante de él y por detrás de lo que se añade
        // después (diálogos, avisos). No se traen al frente: un diálogo abierto (PanelDialog) queda encima
        content.addChildComponent (playDock.layer);
        playDock.onLayerChanged = [this] { if (floatingKeyboard != nullptr) fitFloatingKeyboard(); };
        content.addAndMakeVisible (scaleBar);
        content.addAndMakeVisible (scope);
        // Modo y estilo del display: propiedades del estado del plugin
        scope.setMode ((int) koni.apvts.state.getProperty ("displayMode", 0));
        // Sin estilo guardado, el del skin (como al cambiarlo en el menú): Vintage 60s y Phosphor Green, verde; Modern y Amber,
        // ámbar (el oro de las pantallas de Modern); Brushed Metal, gris acero
        scope.setStyle ((int) koni.apvts.state.getProperty ("displayStyle", Skin::current() == Skin::green || Skin::current() == Skin::vintage ? 1
                                                                             : Skin::current() == Skin::metal ? 0 : 2));
        scope.onModeChange = [this] (int m, int st)
        {
            koni.apvts.state.setProperty ("displayMode", m, nullptr);
            koni.apvts.state.setProperty ("displayStyle", st, nullptr);
        };
        // Marco del display: displayBezelMode (Auto / Brass / None). Estados anteriores solo tienen displayBezel (latón sí/no):
        // apagado -> None, encendido -> Auto
        {
            const auto& st = koni.apvts.state;
            scope.setBezel (st.hasProperty ("displayBezelMode") ? (int) st.getProperty ("displayBezelMode")
                                                                : ((bool) st.getProperty ("displayBezel", true) ? Visualizer::bezelAuto : Visualizer::bezelNone));
        }
        scope.onBezelChange = [this] (int b) { koni.apvts.state.setProperty ("displayBezelMode", b, nullptr); };
        content.addAndMakeVisible (bpmDisplay);
        transportPanel.onError = [this] (const juce::String& title, const juce::String& message)
        {
            overlay = Overlay::create (*this, title, message, std::nullopt, "OK", {}, [this] (bool, const juce::String&, int) { overlay.reset(); });
        };
        transportPanel.onMidiPlayer = [this] { showMidiPlayer(); };
        content.addAndMakeVisible (transportPanel);

        content.setSize (kWidth, kHeight);
        addAndMakeVisible (content);
        // Sesión del agente (Agent/AgentSession.h): tarjeta central flotante y la única pregunta, la que abre la sesión
        addChildComponent (agentCard);
        koni.agentSession.askUser = [this] (const juce::String& task)
        {
            juce::StringArray lengths;
            for (const auto m : AgentSession::durations)
                lengths.add (m < 60 ? juce::String (m) + " min" : juce::String (m / 60) + " h");
            agentAsk = Overlay::create (*this, "The AI agent asks for control",
                "Task: " + task + "\nDuring the session it may record, stop and play the transport for any task without asking "
                "again. If you play, KoniSynth asks whether you want control back.", std::nullopt, "Allow", "Deny",
                [this] (bool accepted, const juce::String&, int choice)
                {
                    agentAsk.reset();
                    koni.agentSession.answer (accepted ? AgentSession::durations[juce::jlimit (0, 3, choice)] : 0);
                });
            agentAsk->setChoices ("Allow for:", lengths, 1); // 30 min por defecto
        };
        engineAttachment.sendInitialUpdate(); // decide qué se ve con cada motor (y maqueta)

        setResizable (true, true);
        // Ancho: escala (mínimo 70 %); alto: libre, las filas que no caben se desplazan (mínimo: una línea visible)
        setResizeLimits (kWidth * 7 / 10, 420, kWidth * 5 / 2, 4000); // máximo 2,5x: ventana maximizada en pantallas grandes
        setSize (kWidth * 3 / 4, kHeight * 3 / 4);
        if (keyboardMode() == 2) // el proyecto se guardó con el teclado en ventana propia
            setKeyboardMode (2);
    }

    // Motores agrupados (los ids son el índice del parámetro + 1: los presets y estados no cambian). El texto visible,
    // engineDisplayName (Widgets.h), el mismo que en el navegador de presets. También lo usa MinimalDAW (UI/MinimalEditor.h)
    static void fillEngineCombo (juce::ComboBox& combo, APVTS& s)
    {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter ("engine")))
        {
            // Synthesizers, por año: Minimoog 1970, VL-1 1979, Aelita 1980, Alisa hacia 1980, Polivoks 1982,
            // DX7 1983...
            const std::pair<const char*, std::vector<int>> groups[] = { { "Synthesizers", { 0, 17, 2, 19, 20, 8, 6, 21, 16 } },
                                                                        { "Instruments", { 1, 9, 3, 4, 5 } },
                                                                        { "Consoles", { 7, 10, 11, 12 } },
                                                                        { "Computers", { 13, 14, 15, 18 } } }; // por año: OPL 1984, MT-32 1987, GUS 1992, DDSP 2020
            for (const auto& [heading, items] : groups)
            {
                combo.addSectionHeading (heading);
                for (const auto k : items)
                    if (k < choice->choices.size())
                        combo.addItem (engineDisplayName (k, choice->choices), k + 1);
            }
        }
    }

    // Carga el preset representativo de un motor (también desde MinimalDAW); chipModel < 0: el modelo de Chip que ya tenía
    static void loadRepresentativeOf (KoniSynthProcessor& k, int engineIndex, int chipModel)
    {
        if (engineIndex == 7 && chipModel < 0)
            chipModel = 2; // elegido el motor desde el selector: Famicom con VRC6 en Poly (Famicom VRC6 Poly)
        const auto index = k.presetManager.factoryIndex (representativePreset (engineIndex, chipModel));
        if (index >= 0)
            k.presetManager.load (index);
    }

    // Lo instala el editor raíz (UI/MinimalEditor.h): pasar a MinimalDAW (menú principal). Sin él, la entrada no aparece
    std::function<void()> onMinimalMode;

    ~KoniSynthEditor() override
    {
        WheelGate::release();
        if (midiPlayer != nullptr) midiPlayer->setLookAndFeel (nullptr);
        midiPlayer.reset();
        koni.undoHistory.onChange = nullptr;
        koni.agentSession.askUser = nullptr;
        if (agentAsk != nullptr)
            koni.agentSession.answer (0); // ventana cerrada con la pregunta abierta: se deniega
        blockWindows.clear();
        panelWindows.clear();
        bpmWindow.reset();
        engineWindow.reset();
        displayWindow.reset();
        floatingKeyboard.reset();
        floatingPad.reset();
        if (auto* area = hookedNotification.getComponent())
            area->removeComponentListener (this);
        if (auto* window = hookedWindow.getComponent(); window != nullptr && window->getPeer() != nullptr)
            koniUnhookMaximiseFix (window->getPeer()->getNativeHandle());
        if (auto* original = hookedOptions.getComponent())
            original->setVisible (true); // el botón propio muere con el editor (p. ej. "Reset to default state")
        setLookAndFeel (nullptr);
    }

    // Ventana standalone de JUCE: su botón "Options" se sustituye por uno con las mismas entradas + "About KoniSynth...",
    // y el botón "Settings..." del aviso amarillo (entrada silenciada) pasa a "Audio/MIDI config". Sin modificar JUCE:
    // se localizan por texto entre los hijos de la ventana.
    void parentHierarchyChanged() override
    {
        AudioProcessorEditor::parentHierarchyChanged();
       #if JucePlugin_Build_Standalone
        if (koni.wrapperType != juce::AudioProcessor::wrapperType_Standalone)
            return;
        auto* window = findParentComponentOfClass<juce::StandaloneFilterWindow>();
        if (window == nullptr || window == hookedWindow.getComponent())
            return;
        hookedWindow = window;
        // Windows: ventana maximizada con la barra de tareas a la izquierda o arriba (Source/WinMaximiseFix.cpp); el HWND
        // existe cuando la ventana está en el escritorio: tras este cambio de jerarquía
        juce::MessageManager::callAsync ([w = juce::Component::SafePointer<juce::Component> (window)]
        {
            if (w != nullptr && w->getPeer() != nullptr) koniHookMaximiseFix (w->getPeer()->getNativeHandle());
        });
        window->setName (juce::String ("KoniSynth ") + KONI_VERSION_LABEL);
        window->setTitleBarButtonsRequired (juce::DocumentWindow::allButtons, false); // + maximizar (y doble clic en el título)

        for (auto* c : window->getChildren())
            if (auto* b = dynamic_cast<juce::TextButton*> (c); b != nullptr && b != &optionsButton && b->getButtonText() == "Options")
                hookedOptions = b;
        if (auto* original = hookedOptions.getComponent())
        {
            original->setVisible (false);
            optionsButton.setTriggeredOnMouseDown (true);
            optionsButton.setTooltip ("Audio/MIDI configuration, save or load the app state, and About KoniSynth.");
            optionsButton.onClick = [this] { showStandaloneOptions(); };
            window->Component::addAndMakeVisible (optionsButton);
            optionsButton.setBounds (original->getBounds());
        }

        if (auto* parent = getParentComponent())
            renameNotificationButton (*parent);
       #endif
    }

private:
    // Preset que carga el desplegable de motor (y el de modelo del Chip): el sonido más conocido de cada aparato.
    // Fuentes en el comentario de cada preset de fábrica. Synth (0): Init.
    static juce::String representativePreset (int engineIndex, int chipModel)
    {
        if (engineIndex == 7)
        {
            static const char* chip[] = { "NES Square Lead", "NES PAL Square Lead", "Famicom VRC6 Poly", "Game Boy Square", "Game Boy Color Lead",
                                          "NES PAL Unadapted Lead" };
            return chip[juce::jlimit (0, 5, chipModel)];
        }
        // VL-1: el piano, sin ritmo (un preset con ritmo lo arranca al cargarlo: al elegir el motor no debe sonar nada solo)
        static const char* names[] = { "Init", "Etheric Theremin", "VL-1 Piano", "Stylophone", "Omnichord 1981 Strum", "808 Kit",
                                       "DX7 E.Piano 1", "", "Polivoks Scream", "ANS Glissandi", "MD Electric Slap Bass", "SNES Echo Strings", "N64 Big Room Choir",
                                       "OPL2 E.Piano", "MT-32 Piano 1", "GUS Piano", "FM-1 Firmware", "Minimoog Bass",
                                       "Neural Soprano", "Aelita Original Synthesizer", "Alisa 1377 Foundry Brass",
                                       "Bass Station Round Bass" };
        return juce::isPositiveAndBelow (engineIndex, (int) std::size (names)) ? names[engineIndex] : "";
    }

    // chipModel < 0: elegido el motor Chip desde el selector de motor -> el modelo que ya tenía
    void loadRepresentative (int engineIndex, int chipModel) { loadRepresentativeOf (koni, engineIndex, chipModel); }

    // Control por agente (Agent/AgentServer.h): opción global, desactivada por defecto. En el standalone, en Options; en
    // cualquier formato, clic derecho en el título
    // Aleatoriedad (Dsp/RandomClock.h): reproducible (por defecto) o libre, y nueva semilla
    void addRandomItems (juce::PopupMenu& m)
    {
        const auto locked = koni.isRandomLocked();
        m.addItem ("Reproducible randomness (bounce = what you heard)", true, locked, [safe = SafePointer<KoniSynthEditor> (this), locked]
        {
            if (auto* ed = safe.getComponent()) ed->koni.setRandomLocked (! locked);
        });
        m.addItem ("New random seed (detune, drift, noise...)", locked, false, [safe = SafePointer<KoniSynthEditor> (this)]
        {
            if (auto* ed = safe.getComponent()) ed->koni.newRandomSeed();
        });
    }

    // Microafinación (Dsp/Tuning.h): Scala y MTS-ESP
    void addTuningItems (juce::PopupMenu& m)
    {
        const auto& tuning = koni.tuning;
        m.addSubMenu ("Tuning" + juce::String (tuning.mtsHasMaster() || tuning.hasScala() ? " (microtonal)" : ""), tuningMenu());
    }

    juce::PopupMenu tuningMenu()
    {
        juce::PopupMenu t;
        auto& tuning = koni.tuning;
        const auto status = tuning.mtsHasMaster() ? "MTS-ESP: " + tuning.mtsScaleName()
                          : tuning.hasScala() ? "Scala: " + tuning.getScaleName() : juce::String ("12-TET (standard)");
        t.addItem (status, false, false, [] {});
        // Theremin, Drum Machine, ANS, MT-32 y Gravis no aplican la microafinación (Visualizer::engineTunes)
        if (const auto e = (int) koni.apvts.getRawParameterValue ("engine")->load(); e == 1 || e == 5 || e == 9 || e == 14 || e == 15)
            t.addItem (koni.apvts.getParameter ("engine")->getCurrentValueAsText() + " ignores microtuning", false, false, [] {});
        t.addSeparator();
        t.addItem ("Load Scala scale (.scl)...", [this] { chooseTuning (false); });
        t.addItem ("Load keyboard mapping (.kbm)...", [this] { chooseTuning (true); });
        t.addItem ("Reset to 12-TET", tuning.hasScala(), false, [safe = SafePointer<KoniSynthEditor> (this)] { if (auto* ed = safe.getComponent()) ed->koni.resetTuning(); });
        t.addSeparator();
        t.addItem ("Follow MTS-ESP master when present", true, tuning.isMtsEnabled(), [safe = SafePointer<KoniSynthEditor> (this)]
        {
            if (auto* ed = safe.getComponent()) ed->koni.setMtsEnabled (! ed->koni.tuning.isMtsEnabled());
        });
        return t;
    }

    // ROM del MT-32: carpeta (global para todas las instancias), abrirla, volver a buscar y el estado de la última búsqueda
    void mt32RomMenu()
    {
        juce::PopupMenu m;
        const auto status = koni.getMt32Status();
        m.addSectionHeader (status.isEmpty() ? juce::String ("Not scanned yet") : status);
        m.addItem ("Choose ROM folder...", [this]
        {
            fileChooser = std::make_unique<juce::FileChooser> ("MT-32 / CM-32L ROM folder", mt32RomFolder());
            fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                [safe = SafePointer<KoniSynthEditor> (this)] (const juce::FileChooser& fc)
                {
                    if (safe != nullptr && fc.getResult() != juce::File())
                        safe->koni.setMt32Folder (fc.getResult());
                });
        });
        m.addItem ("Open ROM folder", [] { const auto f = mt32RomFolder(); f.createDirectory(); f.startAsProcess(); });
        m.addItem ("Rescan", [this] { koni.rebuildMt32(); });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&mt32Section));
    }

    // Modelos del DDSP Neural Network: carpeta (global para todas las instancias), abrirla, volver a leerla y el estado
    void ddspModelMenu()
    {
        juce::PopupMenu m;
        const auto status = koni.getDdspStatus();
        m.addSectionHeader (status.isEmpty() ? "Models folder: " + ddspModelFolder().getFullPathName() : status);
        m.addItem ("Choose models folder...", [this]
        {
            fileChooser = std::make_unique<juce::FileChooser> ("DDSP models folder (.safetensors)", ddspModelFolder());
            fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                [safe = SafePointer<KoniSynthEditor> (this)] (const juce::FileChooser& fc)
                {
                    if (safe != nullptr && fc.getResult() != juce::File())
                        safe->koni.setDdspFolder (fc.getResult());
                });
        });
        m.addItem ("Open models folder", [] { const auto f = ddspModelFolder(); f.createDirectory(); f.startAsProcess(); });
        m.addItem ("Rescan", [this] { koni.rebuildDdsp(); });
        m.showMenuAsync (juce::PopupMenu::Options());
    }
    // Load...: un fichero de modelo. El procesador decide la carpeta y la variante (fp16 o fp32) que ese fichero fija
    void loadDdspModel()
    {
        fileChooser = std::make_unique<juce::FileChooser> ("DDSP model (.safetensors)", ddspModelFolder(), "*.safetensors");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe = SafePointer<KoniSynthEditor> (this)] (const juce::FileChooser& fc)
            {
                const auto f = fc.getResult();
                if (safe == nullptr || ! f.existsAsFile()) return;
                safe->koni.chooseDdspFile (f);
            });
    }
    // Estado común de los tres módulos y sus diálogos: vive mientras lo use alguno
    std::shared_ptr<DdspUi::PanelState> ddspUi()
    {
        auto m = ddspShared.lock();
        if (m == nullptr) ddspShared = m = std::make_shared<DdspUi::PanelState> (koni);
        return m;
    }
    DdspUi::Actions ddspActions()
    {
        const auto open = [this] (const char* title, auto make, int w, int h) { return std::function<void()> ([this, title, make, w, h] { openPanel (title, make (ddspUi()), w, h); }); };
        return { [this] { loadDdspModel(); }, [this] { ddspModelMenu(); },
                 [] { juce::URL ("https://huggingface.co/collections/k0n1m4k1/konisynth-ddsp-neural-network-6b2c10a3ea31c1066d8dc6d4").launchInDefaultBrowser(); },
                 open ("DDSP Math", DdspUi::makeModelDialog, 650, 230), open ("DDSP Articulation", DdspUi::makeArtDialog, 1010, 480), open ("DDSP Pitch", DdspUi::makePitchDialog, 1010, 390),
                 open ("DDSP Loudness", DdspUi::makeLoudDialog, 730, 310), open ("DDSP Ensemble", DdspUi::makeEnsDialog, 1010, 430) };
    }

    // Patches del Gravis UltraSound: carpeta (global para todas las instancias), abrirla, volver a leerla y el estado
    void gusPatchMenu()
    {
        juce::PopupMenu m;
        const auto status = koni.getGusStatus();
        m.addSectionHeader (status.isEmpty() ? juce::String ("Not read yet") : status);
        m.addItem ("Choose patch folder...", [this]
        {
            fileChooser = std::make_unique<juce::FileChooser> ("Gravis UltraSound patch folder (.PAT + timidity.cfg or DEFAULT.CFG)", gusPatchFolder());
            fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                [safe = SafePointer<KoniSynthEditor> (this)] (const juce::FileChooser& fc)
                {
                    if (safe != nullptr && fc.getResult() != juce::File())
                        safe->koni.setGusFolder (fc.getResult());
                });
        });
        m.addItem ("Open patch folder", [] { const auto f = gusPatchFolder(); f.createDirectory(); f.startAsProcess(); });
        m.addItem ("Rescan", [this] { koni.rebuildGus(); });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&gusPanel));
    }

    // Menú de la carpeta de ROM del kit elegido
    void drumRomMenu (juce::Component* target)
    {
        const auto kit = koni.getDrumKit();
        if (kit == kitDmx)
            showRomMenu (target, dmxRoms());
        else if (kit == kitSdsv)
            showRomMenu (target, sdsvRoms());
        else if (isTr7x7 (kit))
            tr727RomMenu (target);
        else
            tr909RomMenu (target);
    }

    // Carpeta de ROM de un kit que solo se elige, se abre y se relee. Es global, para todas las instancias
    struct RomFolder
    {
        juce::String status;
        juce::String title; // del selector de carpeta
        juce::File folder;
        void (KoniSynthProcessor::*use) (const juce::File&);
        void (KoniSynthProcessor::*rescan)();
    };

    RomFolder dmxRoms() const
    {
        return { koni.getDmxRomStatus(), "DMX ROM folder (15 EPROM images of 4 KB)", dmxRomFolder(),
                 &KoniSynthProcessor::setDmxFolder, &KoniSynthProcessor::rebuildDmxRoms };
    }

    RomFolder sdsvRoms() const
    {
        return { koni.getSdsvRomStatus(), "SDS-V ROM folder (hihat.bin and cymbal.bin, 4 KB each)", sdsvRomFolder(),
                 &KoniSynthProcessor::setSdsvFolder, &KoniSynthProcessor::rebuildSdsvRoms };
    }

    void showRomMenu (juce::Component* target, const RomFolder& roms)
    {
        juce::PopupMenu menu;
        menu.addSectionHeader (roms.status.isEmpty() ? juce::String ("Not read yet") : roms.status);
        menu.addItem ("Choose ROM folder...", [this, roms] { chooseRomFolder (roms); });
        const auto openFolder = [folder = roms.folder]
        {
            folder.createDirectory();
            folder.startAsProcess();
        };
        menu.addItem ("Open ROM folder", openFolder);
        menu.addItem ("Rescan", [this, roms] { (koni.*roms.rescan)(); });
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target != nullptr ? target : &drumSection));
    }

    void chooseRomFolder (const RomFolder& roms)
    {
        const auto openFolder = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories;
        const SafePointer<KoniSynthEditor> safe (this);
        const auto useFolder = [safe, use = roms.use] (const juce::FileChooser& chooser)
        {
            if (safe != nullptr && chooser.getResult() != juce::File())
                (safe->koni.*use) (chooser.getResult());
        };
        fileChooser = std::make_unique<juce::FileChooser> (roms.title, roms.folder);
        fileChooser->launchAsync (openFolder, useFolder);
    }

    // ROM de charles y platillos del TR-909: carpeta (global para todas las instancias), abrirla, volver a leerla y el estado
    void tr909RomMenu (juce::Component* target = nullptr)
    {
        juce::PopupMenu m;
        const auto status = koni.getTr909RomStatus();
        m.addSectionHeader (status.isEmpty() ? juce::String ("Not read yet") : status);
        m.addItem ("Choose ROM folder...", [this]
        {
            fileChooser = std::make_unique<juce::FileChooser> ("TR-909 ROM folder (HN61256P PC42, PC43, PC44)", tr909RomFolder());
            fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                [safe = SafePointer<KoniSynthEditor> (this)] (const juce::FileChooser& fc)
                {
                    if (safe != nullptr && fc.getResult() != juce::File())
                        safe->koni.setTr909Folder (fc.getResult());
                });
        });
        m.addItem ("Open ROM folder", [] { const auto f = tr909RomFolder(); f.createDirectory(); f.startAsProcess(); });
        m.addItem ("Rescan", [this] { koni.rebuildTr909Roms(); });
        m.addSeparator();
        m.addItem ("Reload factory patterns (v1.0 ROM)...", koni.has909FactoryRom(), false, [this] { if (auto* d = drumKitPanel.get()) d->reload909Factory(); });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target != nullptr ? target : &drumSection));
    }

    // ROM de sonido del TR-727 o del TR-707 (IC34, IC35, IC19, IC22; cada uno su carpeta, global): carpeta, abrirla, volver a
    // leerla y el estado
    void tr727RomMenu (juce::Component* target = nullptr)
    {
        const auto is707 = kitFromModel (koni.apvts.getRawParameterValue ("drumModel")->load()) == kit707;
        juce::PopupMenu m;
        const auto status = koni.getTr7RomStatus (is707);
        m.addSectionHeader (status.isEmpty() ? juce::String ("Not read yet") : status);
        m.addItem ("Choose ROM folder...", [this, is707]
        {
            fileChooser = std::make_unique<juce::FileChooser> (juce::String (is707 ? "TR-707" : "TR-727") + " ROM folder (IC34, IC35, IC19, IC22)",
                                                               is707 ? tr707RomFolder() : tr727RomFolder());
            fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                [safe = SafePointer<KoniSynthEditor> (this), is707] (const juce::FileChooser& fc)
                {
                    if (safe != nullptr && fc.getResult() != juce::File())
                        safe->koni.setTr7Folder (is707, fc.getResult());
                });
        });
        m.addItem ("Open ROM folder", [is707] { const auto f = is707 ? tr707RomFolder() : tr727RomFolder(); f.createDirectory(); f.startAsProcess(); });
        m.addItem ("Rescan", [this, is707] { koni.rebuildTr7Roms (is707); });
        m.addSeparator();
        if (is707)
            m.addItem ("Reload factory patterns (program ROM)...", koni.has707FactoryRom(), false, [this] { if (auto* d = drumKitPanel.get()) d->reload707Factory(); });
        else
            m.addItem ("Reload factory patterns (OS v1.0 ROM)...", koni.has727FactoryRom(), false, [this] { if (auto* d = drumKitPanel.get()) d->reload727Factory(); });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target != nullptr ? target : &drumSection));
    }
    // FM-1: el firmware es un fichero, como el .syx del DX7 (el preset guarda su ruta). Load .fwsc... abre el selector en la
    // carpeta de firmwares; la lista Firmware muestra los .fwsc de esa carpeta y el cargado
    void chooseFm1Fwsc()
    {
        const auto loaded = koni.fm1Loaded();
        const auto start = loaded.existsAsFile() ? loaded.getParentDirectory() : fm1FirmwareFolder();
        fileChooser = std::make_unique<juce::FileChooser> ("Load M-VAVE FM-1 firmware (.fwsc)", start, "*.fwsc");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe = SafePointer<KoniSynthEditor> (this)] (const juce::FileChooser& fc)
            {
                if (safe != nullptr && fc.getResult() != juce::File())
                {
                    safe->koni.chooseFm1 (fc.getResult());
                    safe->fm1BoxTicks = 0; // la lista, al momento
                }
            });
    }

    // Lista Firmware: los .fwsc de la carpeta de firmwares (por subcarpeta: "M-VAVE / FM-1_016") y, si el cargado está en
    // otro sitio, también él. Se rehace cada ~2 s con el FM-1 elegido (el temporizador va a 2 Hz)
    void refreshFm1Firmwares()
    {
        if (const auto now = koni.fm1Loaded(); fm1BoxTicks-- > 0 && (now == juce::File() ? fm1FirmwareBox.getSelectedId() == fm1NoneId
                                                                                           : fm1BoxFiles.contains (now)))
            return;
        fm1BoxTicks = 4;
        const auto folder = fm1FirmwareFolder();
        const auto loaded = koni.fm1Loaded();
        auto files = koni.fm1Firmwares();
        if (loaded.existsAsFile() && ! files.contains (loaded))
            files.add (loaded);
        if (files != fm1BoxFiles)
        {
            fm1BoxFiles = files;
            fm1FirmwareBox.clear (juce::dontSendNotification);
            fm1FirmwareBox.addItem ("None", fm1NoneId); // sin firmware (por defecto: nada arranca solo)
            for (int i = 0; i < files.size(); ++i)
            {
                const auto& f = files.getReference (i);
                const auto dir = f.isAChildOf (folder) && f.getParentDirectory() != folder ? f.getParentDirectory().getRelativePathFrom (folder) + " / "
                                                                                          : juce::String();
                fm1FirmwareBox.addItem (dir + f.getFileNameWithoutExtension(), i + 1);
            }
            fm1FirmwareBox.setTextWhenNothingSelected (files.isEmpty() ? "Load a .fwsc" : "-");
            fm1FirmwareBox.setTooltip ("FM-1 firmwares in " + folder.getFullPathName() + " (and the loaded one). Pick one to start it; "
                                       "the preset saves which firmware it uses. None (default): no firmware runs, so nothing "
                                       "starts by itself when you choose the engine or a preset without one.");
        }
        const auto id = loaded == juce::File() ? fm1NoneId : fm1BoxFiles.indexOf (loaded) + 1;
        if (fm1FirmwareBox.getSelectedId() != id)
            fm1FirmwareBox.setSelectedId (id, juce::dontSendNotification);
    }

    // Skin (UI/Skin.h): ajuste global; se aplica al momento en esta ventana y en las flotantes (las demás instancias, al repintar)
    void addSkinItems (juce::PopupMenu& m)
    {
        juce::PopupMenu skins;
        for (int id = 0; id < Skin::count; ++id)
            skins.addItem (Skin::name (id), true, Skin::current() == id, [this, id] { setSkin (id); });
        m.addSubMenu ("Skin", skins);
    }

    void addProportionItem (juce::PopupMenu& m)
    {
        const auto isKept = PanelProportions::areKept();
        m.addItem ("Keep panel proportions", true, isKept, [safe = SafePointer<KoniSynthEditor> (this), isKept]
        {
            if (safe != nullptr)
                safe->keepPanelProportions (! isKept);
        });
    }

    void keepPanelProportions (bool shouldKeep) // al momento, también en el motor flotante
    {
        PanelProportions::keep (shouldKeep);
        for (auto* section : devicePanelSections())
            section->resized();
        if (auto* drums = drumKitPanel.get())
            drums->resized();
    }

    // Los módulos con un panel de aparato. El Synth no tiene uno, y el FM-1 está hecho para el ancho de la fila
    std::vector<Section*> devicePanelSections()
    {
        return { &thereminSection, &vl1Section, &styloSection, &omniSection, &fmSection, &chipSection, &mdSection,
                 &snesSection, &n64Section, &oplSection, &pvSection, &mt32Section, &gusSection, &mmSection,
                 &ddspSection, &ansSection };
    }

    void setPanelProportions()
    {
        for (auto* section : devicePanelSections())
            section->withBodyProportion (PanelProportions::maximized);
        // Los que reparten sus mandos según el hueco no los encogen: no bajan de su ancho mínimo
        for (auto* section : { &thereminSection, &styloSection, &omniSection, &fmSection, &ddspSection, &ansSection })
            section->withBodyProportion (PanelProportions::maximized, false);

        for (auto* section : { &thereminSection, &styloSection, &omniSection, &fmSection, &mmSection, &alisaSection,
                               &fm1Section, &ansSection })
            section->withControlsInTitle();
    }

    void setSkin (int id)
    {
        Skin::set (id);
        // El display toma el tono del skin (fósforo verde; ámbar en Modern y Amber; gris acero en Brushed Metal); luego se puede
        // cambiar a mano en su menú como siempre (sus colores no pasan por el skin)
        scope.setStyle (id == Skin::green || id == Skin::vintage ? 1 : id == Skin::metal ? 0 : 2); // Vintage: fósforo verde (osciloscopios de los 60)
        lookAndFeel.applySkin();
        sendLookAndFeelChange();
        auto& desktop = juce::Desktop::getInstance();
        for (int i = 0; i < desktop.getNumComponents(); ++i)
            if (auto* c = desktop.getComponent (i))
            {
                if (auto* w = dynamic_cast<juce::DocumentWindow*> (c)) // flotantes: su fondo y barra de título se fijan al crearlas
                    if (w != getTopLevelComponent())
                        w->setBackgroundColour (Skin::c (0xff1b1f24));
                c->sendLookAndFeelChange();
                c->repaint();
            }
    }

    void chooseTuning (bool mapping)
    {
        fileChooser = std::make_unique<juce::FileChooser> (mapping ? "Load Scala keyboard mapping" : "Load Scala scale",
                                                           juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), mapping ? "*.kbm" : "*.scl");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe = SafePointer<KoniSynthEditor> (this)] (const juce::FileChooser& fc)
            {
                if (safe == nullptr || fc.getResult() == juce::File())
                    return;
                if (const auto error = safe->koni.loadTuningFile (fc.getResult()); error.isNotEmpty())
                    safe->overlay = Overlay::create (*safe, "Tuning", error, std::nullopt, "OK", {},
                                                     [safe] (bool, const juce::String&, int) { if (safe != nullptr) safe->overlay.reset(); });
            });
    }

    // Menú principal (clic derecho en el título y Options del standalone, bajo sus entradas de ventana): configuración de la
    // entrada (MIDI, afinación), comportamiento (aleatoriedad), aspecto (skin), integración (agente) y About
    void addMainItems (juce::PopupMenu& m)
    {
        addMidiItems (m);
        addTuningItems (m);
        juce::PopupMenu random;
        addRandomItems (random);
        m.addSubMenu ("Randomness", random);
        addSkinItems (m);
        addProportionItem (m);
        m.addSeparator();
        addAgentItem (m);
        if (onMinimalMode) // ventana ligera: solo motor y presets (UI/MinimalEditor.h); se recuerda en config.settings
            m.addItem ("MinimalDAW mode (light window: engine and presets)", [safe = SafePointer<KoniSynthEditor> (this)]
            {
                if (auto* ed = safe.getComponent(); ed != nullptr && ed->onMinimalMode) ed->onMinimalMode();
            });
        m.addSeparator();
        m.addItem ("About KoniSynth...", [safe = SafePointer<KoniSynthEditor> (this)]
        {
            if (auto* ed = safe.getComponent())
                ed->openPanel ("About", std::make_unique<AboutBody> (ed->koni.easterEgg), 640, 720);
        });
    }

    // Agente: diálogo con el interruptor, el estado y la preparación de la conexión (UI/AgentPanel.h)
    void addAgentItem (juce::PopupMenu& m)
    {
        const auto on = koni.isAgentEnabled();
        m.addItem (on ? "Agent (MCP): on, port " + juce::String (koni.agentPort()) + "..." : juce::String ("Agent (MCP)..."), true, on,
                   [safe = SafePointer<KoniSynthEditor> (this)]
        {
            if (auto* ed = safe.getComponent())
                ed->openPanel ("Agent (MCP)", std::make_unique<AgentPanel> (ed->koni), 920, 360);
        });
    }

   #if JucePlugin_Build_Standalone
    void showStandaloneOptions()
    {
        juce::PopupMenu m;
        juce::Component::SafePointer<juce::StandaloneFilterWindow> w (dynamic_cast<juce::StandaloneFilterWindow*> (hookedWindow.getComponent()));
        m.addItem ("Audio/MIDI config...", [w] { if (w != nullptr) w->pluginHolder->showAudioSettingsDialog(); });
        m.addSeparator();
        m.addItem ("Save current state...", [w] { if (w != nullptr) w->pluginHolder->askUserToSaveState(); });
        m.addItem ("Load a saved state...", [w] { if (w != nullptr) w->pluginHolder->askUserToLoadState(); });
        m.addSeparator();
        m.addItem ("Reset to default state", [w] { if (w != nullptr) w->resetToDefaultState(); });
        m.addSeparator();
        addMainItems (m);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&optionsButton));
    }

    void renameNotificationButton (juce::Component& root)
    {
        for (auto* c : root.getChildren())
        {
            if (c == this)
                continue;
            if (auto* b = dynamic_cast<juce::TextButton*> (c); b != nullptr && b->getButtonText() == "Settings...")
            {
                b->setButtonText ("Audio/MIDI config");
                b->setTooltip ("Open the audio and MIDI device configuration (input is muted until you enable it there).");
                hookedNotification = b->getParentComponent();
                hookedNotification->addComponentListener (this);
                widenNotificationButton();
                return;
            }
            renameNotificationButton (*c);
        }
    }

    // El aviso reserva 70 px al botón (NotificationArea::resized): se ensancha a 130 tras cada maquetación
    void widenNotificationButton()
    {
        if (auto* area = hookedNotification.getComponent())
            for (auto* c : area->getChildren())
                if (auto* b = dynamic_cast<juce::TextButton*> (c))
                    b->setBounds (b->getBounds().withLeft (b->getRight() - 130));
    }

    void componentMovedOrResized (juce::Component&, bool, bool wasResized) override
    {
        if (wasResized)
            widenNotificationButton();
    }
   #endif

public:

    void paint (juce::Graphics& g) override
    {
        Skin::paintBackground (g, getLocalBounds(), juce::LookAndFeel_V4::getDarkColourScheme().getUIColour (juce::LookAndFeel_V4::ColourScheme::windowBackground));
    }

    void resized() override
    {
        if (getWidth() <= 0 || getHeight() <= 0)
            return;
        const auto scale = (float) getWidth() / (float) kWidth;
        content.setTransform (juce::AffineTransform::scale (scale));
        agentCard.place();
        const auto logicalHeight = juce::roundToInt ((float) getHeight() / scale);
        if (content.getHeight() != logicalHeight)
        {
            content.setSize (kWidth, logicalHeight);
            if (panel != nullptr)
                panel->setBounds (content.getLocalBounds());
            layoutContent();
        }
    }

private:
    // Motor: Synth (generación + forma), Theremin (pad en lugar del teclado) o Casio VL-1
    void updateMode()
    {
        const auto thereminMode = engine == 1, vl1Mode = engine == 2, synthMode = engine == 0;
        thereminSection.setVisible (thereminMode);
        vl1Section.setVisible (vl1Mode);
        styloSection.setVisible (engine == 3);
        shownStyloModel = (int) koni.apvts.getRawParameterValue ("styloModel")->load();
        omniSection.setVisible (engine == 4);
        drumSection.setVisible (engine == 5);
        drumPatternSection.setVisible (engine == 5);
        fmSection.setVisible (engine == 6);
        chipSection.setVisible (engine == 7);
        pvSection.setVisible (engine == 8);
        ansSection.setVisible (engine == 9);
        mdSection.setVisible (engine == 10);
        snesSection.setVisible (engine == 11);
        n64Section.setVisible (engine == 12);
        oplSection.setVisible (engine == 13);
        mt32Section.setVisible (engine == 14);
        gusSection.setVisible (engine == 15);
        fm1Section.setVisible (engine == 16);
        mmSection.setVisible (engine == 17);
        aelitaSection.setVisible (engine == 19);
        alisaSection.setVisible (engine == 20);
        bassStationSection.setVisible (engine == 21);
        ddspTabs.setVisible (engine == 18);
        ddspTabs.showSelected();
        // Drum Machine con panel de kit (TR-808, CR-78, Mini Pops 7): su módulo sustituye a Drum Kit y Pattern
        shownDrumPanel = drumKitPanelShown();
        drumKitSection.setVisible (shownDrumPanel);
        // Paneles de aparato: solo el del motor elegido existe; los demás se destruyen (mandos, timers, imágenes, memoria de
        // dibujo). Primero se liberan y luego se crea el nuevo: el pico de memoria no suma dos paneles
        const std::pair<std::function<void (bool)>, bool> lazy[] = {
            { [this] (bool on) { vl1Panel.setActive (on); }, engine == 2 },
            { [this] (bool on) { omniPanel.setActive (on); }, engine == 4 },
            { [this] (bool on) { drumKitPanel.setActive (on); }, shownDrumPanel },
            { [this] (bool on) { dx7Panel.setActive (on); }, engine == 6 },
            { [this] (bool on) { chipPanel.setActive (on); }, engine == 7 },
            { [this] (bool on) { polivoksPanel.setActive (on); }, engine == 8 },
            { [this] (bool on) { ansRack.setActive (on); }, engine == 9 },
            { [this] (bool on) { megaDrivePanel.setActive (on); }, engine == 10 },
            { [this] (bool on) { snesPanel.setActive (on); }, engine == 11 },
            { [this] (bool on) { n64Panel.setActive (on); }, engine == 12 },
            { [this] (bool on) { oplBoardPanel.setActive (on); }, engine == 13 },
            { [this] (bool on) { mt32Panel.setActive (on); }, engine == 14 },
            { [this] (bool on) { gusPanel.setActive (on); }, engine == 15 },
            { [this] (bool on) { minimoogPanel.setActive (on); }, engine == 17 },
            { [this] (bool on) { aelitaPanel.setActive (on); }, engine == 19 },
            { [this] (bool on) { alisaPanel.setActive (on); }, engine == 20 },
            { [this] (bool on) { bassStationPanel.setActive (on); }, engine == 21 },
            { [this] (bool on) { ddspPanel.setActive (on); }, engine == 18 } };
        for (const auto& [set, on] : lazy) if (! on) set (false);
        for (const auto& [set, on] : lazy) if (on) set (true);
        if (shownDrumPanel)
            for (auto* c : { &drumSection, &drumPatternSection })
                c->setVisible (false);
        keyboard.setVisible (keyboardMode() == 0); // el piano en todos los motores (el Theremin y el Stylophone lo doblan a su rango)
        padTab->setVisible (false); // el pad del Theremin y las placas del Stylophone van siempre en su panel
        syncFloatingPad();
        syncKeysPad();
        signalStrip.setVisible (true); // la tira SIGNAL, en todos los motores (layoutContent la oculta si ENGINE está plegado)
        for (auto* c : std::initializer_list<juce::Component*> { &waveSection, sourceTabs.get(), &filter, &complexSection, osc2Tabs.get(), osc3Tabs.get(), &noiseSection, &filterEnvSection, &satSection, &ampEnvSection,
                                                                 &lfo2Section, &controllerSection, &modBar })
            c->setVisible (synthMode); // layoutContent las vuelve a ocultar si su grupo está plegado
        lfo.setVisible (synthMode); // LFO 1 solo actúa en el Synth y el Theremin; en el Theremin, dentro de su panel
        lfoPatchSection.setVisible (synthMode);
        layoutContent();
    }

    // Paneles de edición: componentes hijos de 'content' (misma escala que el resto); uno a la vez
    void openPanel (const juce::String& panelTitle, std::unique_ptr<juce::Component> body, int w, int h)
    {
        // Pedido desde una ventana flotante (botón Edit... de un bloque desacoplado): se abre en esa ventana, que crece
        // para alojarlo y recupera su tamaño al cerrarlo
        if (auto* win = floatWindowUnderMouse())
        {
            win->showPanel (std::make_unique<PanelDialog> (panelTitle, std::move (body), w, h, [win] { win->closePanel(); }), w, h);
            return;
        }
        panel = std::make_unique<PanelDialog> (panelTitle, std::move (body), w, h, [this] { panel.reset(); });
        panel->allowDetach ([this, panelTitle, w, h] (std::unique_ptr<juce::Component> b) { floatPanel (panelTitle, std::move (b), w, h); });
        content.addAndMakeVisible (*panel);
        panel->setBounds (content.getLocalBounds());
        panel->grabKeyboardFocus();
    }

    // Diálogo desacoplado (botón de su cabecera, PanelDialog::allowDetach): el mismo cuerpo en una ventana propia, con la
    // chincheta de PinnableWindow, a su tamaño y redimensionable; el editor sigue usable. Varias a la vez; se cierran con su
    // X o con el editor. Si es el diálogo de parámetros, paramPanel (SafePointer) lo sigue atenuando mientras viva
    struct PanelWindow : PinnableWindow
    {
        struct Holder : juce::Component
        {
            std::unique_ptr<juce::Component> body;
            void paint (juce::Graphics& g) override { Skin::paintBackground (g, getLocalBounds(), juce::Colour (0xff22272e)); }
            void resized() override { if (body != nullptr) body->setBounds (getLocalBounds().reduced (12)); }
        };
        PanelWindow (const juce::String& name, std::unique_ptr<juce::Component> body, int w, int h, juce::LookAndFeel& laf,
                     std::function<void()> onClose)
            : PinnableWindow ("KoniSynth " + name, Skin::c (0xff1b1f24), juce::DocumentWindow::closeButton), closed (std::move (onClose))
        {
            auto* holder = new Holder();
            holder->setLookAndFeel (&laf); // fuera del editor no hereda su LookAndFeel
            holder->body = std::move (body);
            holder->addAndMakeVisible (*holder->body);
            holder->setSize (w, h);
            setContentOwned (holder, true);
            setResizable (true, true);
            setResizeLimits (240, 160, 3000, 2000);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }
        ~PanelWindow() override
        {
            if (auto* c = getContentComponent())
                c->setLookAndFeel (nullptr);
        }
        void closeButtonPressed() override { if (closed) closed(); }
        std::function<void()> closed;
    };

    // MIDI Music Player (menú del transporte): ventana propia, imantada a esta; si ya está abierta, al frente
    void showMidiPlayer()
    {
        if (midiPlayer != nullptr)
        {
            midiPlayer->toFront (false);
            return;
        }
        midiPlayer = std::make_unique<MidiMusicPlayer> (koni);
        midiPlayer->setLookAndFeel (&lookAndFeel); // selector de ficheros y menú de recientes
        midiPlayer->mainBounds = [safe = juce::Component::SafePointer<KoniSynthEditor> (this)]
        {
            auto* top = safe != nullptr ? safe->getTopLevelComponent() : nullptr;
            return top != nullptr ? top->getScreenBounds() : juce::Rectangle<int>();
        };
        midiPlayer->onPartSelected = [this] { scope.setMode (Visualizer::playAlong); }; // tu parte, en el display
        midiPlayer->onRenderStems = [this] (const juce::File& mid) { openPanel ("Render Stems", std::make_unique<StemRenderPanel> (koni, mid), 720, 460); };
        midiPlayer->onClose = [this]
        {
            juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<KoniSynthEditor> (this)]
            {
                if (auto* e = safe.getComponent(); e != nullptr && e->midiPlayer != nullptr)
                {
                    e->midiPlayer->setLookAndFeel (nullptr);
                    e->midiPlayer.reset();
                }
            });
        };
        midiPlayer->addToDesktop (juce::ComponentPeer::windowIsTemporary);
        midiPlayer->restorePlacement();
        midiPlayer->setVisible (true);
    }

    void floatPanel (const juce::String& panelTitle, std::unique_ptr<juce::Component> body, int w, int h)
    {
        auto* raw = new PanelWindow (panelTitle, std::move (body), w - 8, h - 30, lookAndFeel, nullptr); // sin la cabecera del panel
        raw->closed = [this, raw]
        {
            juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<KoniSynthEditor> (this), raw]
            {
                if (auto* e = safe.getComponent())
                    e->panelWindows.erase (std::remove_if (e->panelWindows.begin(), e->panelWindows.end(),
                                                           [raw] (const auto& p) { return p.get() == raw; }), e->panelWindows.end());
            });
        };
        panelWindows.emplace_back (raw);
    }

    // Fichas FX y Out de la tira SIGNAL: llevan el área con scroll a la línea de efectos o al bloque OUTPUT (la sección más
    // alta de esos bloques que esté a la vista en el panel; plegados y flotantes no cuentan). Si no hay ninguna, no hace nada
    void scrollToFx (const char* onlyBlock = nullptr)
    {
        for (const auto& place : rackPlaces) // rack: el primer bloque de efectos (o el pedido)
            if (place.block >= 0 && blocks[(size_t) place.block].fx
                && (onlyBlock == nullptr || juce::String (blocks[(size_t) place.block].name) == onlyBlock))
            {
                slideToPlace (place);
                return;
            }
    }

    // Si el componente está en el área con scroll y no se ve entero, la mueve para que quede arriba (8 px de margen)
    void scrollIntoView (juce::Component* c) { slideToComponent (c); } // rack: desliza hasta su módulo

    void openSamplePanel (int which)
    {
        const auto ids = SampleIds::of (which);
        openPanel (ids.title, std::make_unique<SamplePanel> (koni, ids, [this, which] { chooseSample (which); }), 1100, ids.edit != nullptr ? 710 : 560); // con la fila Edit, 150 px más
    }
    void openWavetablePanel (int which = KoniSynthProcessor::wtMain)
    {
        openPanel (WavetablePanel::titleOf (which),
                   std::make_unique<WavetablePanel> (koni, which, [this, which] { chooseWavetable (which); }), 1100, 620);
    }
    // Entrada de audio activa: en el standalone, canales de entrada encendidos en Audio/MIDI config; en un host, su bus de
    // entrada (si el host no le enruta audio no se puede saber)
    bool audioInputActive()
    {
       #if JucePlugin_Build_Standalone
        if (koni.wrapperType == juce::AudioProcessor::wrapperType_Standalone)
        {
            auto* w = dynamic_cast<juce::StandaloneFilterWindow*> (hookedWindow.getComponent());
            auto* device = w != nullptr && w->pluginHolder != nullptr ? w->pluginHolder->deviceManager.getCurrentAudioDevice() : nullptr;
            return device != nullptr && device->getActiveInputChannels().countNumberOfSetBits() > 0;
        }
       #endif
        return koni.getTotalNumInputChannels() > 0;
    }
    // Vocoder (portadora = el motor, moduladora = la entrada tras Input Gain): On y banco, Mix, Formant, Sibilance, Attack y
    // Release. Se abre desde el Mixer
    void openVocoderPanel()
    {
        openParamPanel ("Vocoder", [] (ParamPanel& p, APVTS& st)
        {
            p.add ("Vocoder").withToggle (st, "vocoderOn").withCombo (st, "vocoderBank")
             .withKnob (st, "vocoderMix", "Mix").withKnob (st, "vocoderFormant", "Formant").withKnob (st, "vocoderSibilance", "Sibilance")
             .withKnob (st, "vocoderAttack", "Attack").withKnob (st, "vocoderRelease", "Release");
        });
    }
    void openLfoPatchPanel()   { openPanel ("Mod Patch", std::make_unique<LfoPatchPanel> (koni.apvts, [this] { return engine == 0; }), 1120, 560); }
    void openSequencerPanel()  { openPanel ("Step Sequencer", std::make_unique<SequencerPanel> (koni), 1300, 560); }
    void openPerfMacroPanel()  { openPanel ("Macros", std::make_unique<PerfMacroPanel> (koni), 1100, 470); }
    // Diálogo "Edit..." de una sección: una fila de secciones; ~78 px por unidad de peso, alto de una fila del panel
    void openParamPanel (const juce::String& panelTitle, std::function<void (ParamPanel&, APVTS&)> build)
    {
        auto body = std::make_unique<ParamPanel>();
        build (*body, koni.apvts);
        paramPanel = body.get(); // updateInert atenúa también sus mandos
        const auto w = juce::jlimit (420, kWidth - 40, juce::roundToInt (body->weight() * 78.0f) + 52);
        openPanel (panelTitle, std::move (body), w, 230);
    }
    // Botón de cabecera que abre un diálogo Edit... de parámetros (Section::withHeaderButton con Dialog): sus parámetros entran
    // en el Reset de la sección; se averiguan construyendo el cuerpo en seco (ParamPanel (true)), sin abrirlo
    Section::Dialog paramDialog (const juce::String& panelTitle, std::function<void (ParamPanel&, APVTS&)> build)
    {
        return { [this, panelTitle, build] { openParamPanel (panelTitle, build); },
                 [this, build] { ParamPanel p (true); build (p, koni.apvts); juce::StringArray ids; collectParamIds (p, ids); return ids; } };
    }
    // Parámetros de un diálogo propio (Operators..., EQ Bands..., Matrix...): se construye sin mostrarlo y se recorren sus
    // mandos. Sus constructores no enganchan nada al procesador (solo temporizadores de repintado)
    static std::function<juce::StringArray()> panelParams (std::function<std::unique_ptr<juce::Component>()> make)
    {
        return [make] { const auto c = make(); juce::StringArray ids; collectParamIds (*c, ids); return ids; };
    }

    // Teclas 1-9 del PC: el favorito n (0-8) en el orden del usuario (se reordena en el navegador de presets)
    void loadFavorite (int n)
    {
        auto& pm = koni.presetManager;
        const auto favs = pm.favoriteIndices(); // en el orden del usuario (se reordena en el navegador)
        if (n >= (int) favs.size())
        {
            scope.showCaption ("Favorites", "No favorite " + juce::String (n + 1) + ": mark presets with the star in the browser");
            return;
        }
        pm.load ((int) favs[(size_t) n]); // el display la anuncia (PresetBar::onPresetChanged)
    }

    // Indicación de cómo tocar el preset actual (clic derecho en el teclado): se guarda con el preset (Save / Save As)
    void editPlayHint()
    {
        overlay = Overlay::create (*this, "Play hint", "How to play this preset. The display shows it when the preset loads, and the "
                                   "preset browser on hover. Save the preset to keep it.",
                                   koni.apvts.state.getProperty (PresetManager::playHintProp).toString(), "OK", "Cancel",
                                   [this] (bool accepted, const juce::String& text, int)
                                   {
                                       if (accepted)
                                           koni.apvts.state.setProperty (PresetManager::playHintProp, text.trim(), nullptr);
                                       juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<KoniSynthEditor> (this)]
                                                                        { if (safe != nullptr) safe->overlay.reset(); });
                                   });
    }

    // Modo del teclado en pantalla (propiedad del estado del plugin): 0 Docked, 1 Hidden, 2 Floating
    int keyboardMode() const { return juce::jlimit (0, 2, (int) koni.apvts.state.getProperty ("keyboardMode", 0)); }

    void setKeyboardMode (int mode)
    {
        koni.apvts.state.setProperty ("keyboardMode", mode, nullptr);
        if (mode == 2 && floatingKeyboard == nullptr)
        {
            floatingKeyboard = std::make_unique<KeyboardWindow> (koni.keyboardState, koni.apvts, lookAndFeel,
                                                                 [safe = juce::Component::SafePointer<KoniSynthEditor> (this)]
            {
                if (safe != nullptr) juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->setKeyboardMode (0); }); // al cerrar: vuelve abajo
            });
            floatingKeyboard->keys.scaleInfo = [this] { return ScaleBar::info (koni.apvts); };
            floatingKeyboard->keys.addKeyListener (&numpadKeys);
            keysWindowGrowth = 0;
            floatingKeyboard->bar.enableSurfaceSwitch ([this] (bool padWanted) { setPadInKeys (padWanted); });
            floatingKeyboard->bar.onChanged = [this]
            {
                keyboard.repaint();
                if (floatingKeyboard != nullptr) floatingKeyboard->keys.repaint();
            };
            floatingKeyboard->keys.attachPlayRange (koni.apvts.state, [this] { editPlayHint(); });
            floatingKeyboard->keys.onFavorite = [this] (int n) { loadFavorite (n); };
            floatingKeyboard->keys.onPcKeysChanged = [this] (const juce::String& line) { scope.showCaption ("PC keyboard", line); };
            floatingKeyboard->keys.onOctave = [this] (int octaves) { koni.fm1Octave (octaves); };
            // Zona PLAY con el teclado: baldosas a su izquierda y capas encima, dentro de su ventana (fitFloatingKeyboard)
            auto& body = floatingKeyboard->body;
            body.addAndMakeVisible (playDock.tiles);
            body.addAndMakeVisible (playDock.macroTile);
            body.addChildComponent (playDock.layer);
            body.onResize = [this] { layoutFloatingKeyboard(); };
            floatingKeyboard->setResizeLimits (juce::jmax (ScaleBar::minWidth, 400 + PlayDock::tilesWidth + PlayDock::macroWidth + 6), 110, 3000, 1000); // alto: capas SEQ + ARP (394 px) + teclado
            body.setSize (body.getWidth() + PlayDock::tilesWidth + PlayDock::macroWidth + 6, body.getHeight());
            fitFloatingKeyboard();
        }
        else if (mode != 2 && floatingKeyboard != nullptr)
        {
            // Vuelven al editor; la capa, justo encima del rack en el orden de dibujo (como en el constructor)
            content.addChildComponent (playDock.tiles);
            content.addChildComponent (playDock.macroTile);
            content.addChildComponent (playDock.layer, content.getIndexOfChildComponent (&rowsView) + 1);
            floatingKeyboard.reset();
        }
        playDock.setAvailable (mode != 1); // plegado: baldosas plegadas con el teclado y capas cerradas
        updateMode();
    }

    // Ventana del teclado flotante: capas arriba (su alto, 0 cerradas), y debajo las baldosas a la izquierda del teclado, con
    // el pie (Transpose y escala, 30 px) abajo
    void layoutFloatingKeyboard()
    {
        if (floatingKeyboard == nullptr)
            return;
        auto& w = *floatingKeyboard;
        auto r = w.body.getLocalBounds();
        playDock.setAnchor (r.removeFromTop (juce::jmin (playDock.wantedLayerHeight(), juce::jmax (0, r.getHeight() - 110))));
        w.bar.setBounds (r.removeFromBottom (30));
        playDock.tiles.setBounds (r.removeFromLeft (PlayDock::tilesWidth).withSizeKeepingCentre (PlayDock::tilesWidth, juce::jmin (100, r.getHeight())));
        r.removeFromLeft (6);
        playDock.macroTile.setBounds (r.removeFromRight (PlayDock::macroWidth).withSizeKeepingCentre (PlayDock::macroWidth, juce::jmin (100, r.getHeight())));
        r.removeFromRight (6);
        w.keys.setBounds (r);
        w.keys.setKeyWidth ((float) r.getWidth() / 52.0f); // ~4 octavas y media visibles
        if (keysPad != nullptr && keysPadFloats)
            keysPad->setBounds (r);
    }

    // Al abrir o cerrar una capa con el teclado flotante: la ventana crece o encoge en lo que cambia la capa (el teclado
    // conserva su alto)
    void fitFloatingKeyboard()
    {
        if (floatingKeyboard == nullptr)
            return;
        auto& body = floatingKeyboard->body;
        const auto keysH = body.getHeight() - playDock.anchorHeight();
        const auto wanted = keysH + playDock.wantedLayerHeight();
        if (wanted != body.getHeight())
            floatingKeyboard->setContentComponentSize (body.getWidth(), wanted);
        else
            layoutFloatingKeyboard();
    }

    // Modo de la superficie del motor (propiedad del estado del plugin): 0 Docked, 1 Hidden, 2 Floating
    int padMode() const { return juce::jlimit (0, 2, (int) koni.apvts.state.getProperty ("padMode", 0)); }

    int padModeBeforeFloat = 0; // modo del pad antes de FLOAT (0 Docked, 1 Hidden), al que vuelve al cerrar la ventana

    void setPadMode (int mode)
    {
        koni.apvts.state.setProperty ("padMode", mode, nullptr);
        updateMode();
    }

    // KEYS acoplado enseña el piano o un pad X/Y (propiedad del estado del plugin; interruptor del pie)
    bool padInKeys() const { return (bool) koni.apvts.state.getProperty ("padInKeys", false); }

    void setPadInKeys (bool padWanted)
    {
        koni.apvts.state.setProperty ("padInKeys", padWanted, nullptr);
        updateMode();
    }

    std::unique_ptr<juce::Component> makeKeysPad (int forEngine)
    {
        if (forEngine == 1)
            return withFold (makeXyPad (std::make_unique<ThereminFace> (koni.apvts)));
        return withFold (makeXyPad (std::make_unique<NoteFace> (koni)));
    }

    bool padFolded() const { return (bool) koni.apvts.state.getProperty ("padFolded", false); } // al alto del teclado

    std::unique_ptr<juce::Component> withFold (std::unique_ptr<XyPad> xyPad)
    {
        auto& controls = xyPad->getControls();
        controls.setFold ([this, &controls]
        {
            koni.apvts.state.setProperty ("padFolded", ! padFolded(), nullptr);
            controls.showFolded (padFolded());
            if (keysPadFloats)
                showPadInKeysWindow();
            layoutContent();
        });
        controls.showFolded (padFolded());
        return xyPad;
    }

    // Los pads X/Y no conocen el editor: aquí se les da cómo abrir el diálogo del panel táctil
    void connectTouchpad (XyPad& xyPad)
    {
        xyPad.getControls().onTouchpad = [this, &xyPad] { openTouchpadPanel (xyPad); };
    }

    std::unique_ptr<XyPad> makeXyPad (std::unique_ptr<PadFace> face)
    {
        auto xyPad = std::make_unique<XyPad> (koni, std::move (face));
        connectTouchpad (*xyPad);
        return xyPad;
    }

    void openTouchpadPanel (juce::Component& xyPad) // en las baterías, zonas; en lo demás, el área del pad que recorre
    {
        if (CommonControls::keysPickSounds (koni.apvts))
            openPanel ("Touchpad drum pads", std::make_unique<TouchpadDrumPanel> (koni),
                       TouchpadDrumPanel::preferredWidth, TouchpadDrumPanel::preferredHeight);
        else
            openPanel ("Touchpad on the pad", std::make_unique<TouchpadAreaPanel> (koni, xyPad),
                       TouchpadAreaPanel::preferredWidth, TouchpadAreaPanel::preferredHeight);
    }

    // El pad de KEYS es el del motor elegido: se rehace al cambiar de motor o al pasar a la ventana de KEYS, y se quita al volver
    // al piano o plegar
    void syncKeysPad()
    {
        const auto isFloating = floatingKeyboard != nullptr;
        scaleBar.showPadSelected (padInKeys());
        if (isFloating)
            floatingKeyboard->bar.showPadSelected (padInKeys());
        const auto wanted = padInKeys() && keyboardMode() != 1 ? engine : -1;
        if (wanted == keysPadEngine && isFloating == keysPadFloats)
            return;
        keysPad.reset();
        keysPadEngine = wanted;
        keysPadFloats = isFloating;
        if (wanted >= 0)
            keysPad = std::make_unique<KeysPad> (makeKeysPad (wanted));
        if (isFloating)
            showPadInKeysWindow();
        else if (keysPad != nullptr)
            content.addAndMakeVisible (*keysPad, content.getIndexOfChildComponent (&rowsView) + 1); // sobre el rack y bajo las capas de PLAY
    }

    // En su ventana, el pad tapa el teclado; si es bajo, la ventana crece y al volver al piano recupera su alto
    void showPadInKeysWindow()
    {
        auto& body = floatingKeyboard->body;
        auto growth = -keysWindowGrowth;
        if (keysPad != nullptr)
        {
            body.addAndMakeVisible (*keysPad);
            keysPad->setBounds (floatingKeyboard->keys.getBounds());
            if (! padFolded())
                growth = juce::jmax (0, KeysPad::preferredHeight - floatingKeyboard->keys.getHeight());
        }
        keysWindowGrowth += growth;
        if (growth != 0)
            floatingKeyboard->setContentComponentSize (body.getWidth(), body.getHeight() + growth);
    }

    // Ventana flotante del pad: se crea con la superficie del motor actual y se cierra si el motor no tiene, o al cambiar
    // El pad del Theremin y las placas del Stylophone van siempre en su panel; con padMode 2 (botón FLOAT) hay además una copia
    // en su ventana, del motor actual (1 Theremin, 3 Stylophone). Cerrar la ventana vuelve a padMode 0
    void syncFloatingPad()
    {
        const auto wanted = padMode() == 2 && (engine == 1 || engine == 3) ? engine : -1;
        for (auto* b : { &thereminPanel.floatButton, &styloPanel.floatButton })
            b->setToggleState (wanted >= 0, juce::dontSendNotification);
        if (wanted == floatingPadEngine)
            return;
        floatingPad.reset();
        floatingPadEngine = wanted;
        if (wanted < 0)
            return;
        std::unique_ptr<juce::Component> body;
        if (wanted == 1) body = makeXyPad (std::make_unique<ThereminFace> (koni.apvts));
        else             body = std::make_unique<StylophonePad> (koni);
        floatingPad = std::make_unique<SurfaceWindow> (wanted == 1 ? "KoniSynth Theremin" : "KoniSynth Stylophone", std::move (body),
                                                       wanted == 1 ? 900 : 1000, wanted == 1 ? 300 : 160,
                                                       [safe = juce::Component::SafePointer<KoniSynthEditor> (this)]
                                                       {
                                                           if (safe != nullptr) juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->setPadMode (safe->padModeBeforeFloat); });
                                                       });
    }

    // Alto según las filas (ControllerSetupPanel::resized): márgenes, título, notas y botones ocupan 172 px y cada fila 28;
    // 520 px dan 12 filas. El KeyLab 88 mk3 tiene 18: 184 + 28 · 18 = 688 px (12 px de holgura)
    void openControllerPanel (const ControllerProfile& profile)
    {
        const auto numRows = (int) profile.learnable().size();
        openPanel ("Controller Setup", std::make_unique<ControllerSetupPanel> (koni, profile), 720, juce::jmax (520, 184 + 28 * numRows));
    }

    // MIDI global (todos los motores): perfiles del controlador y canal, afinación fina y rango del bend. En el menú del
    // título y en Options, junto a Tuning (configuración de la entrada, no del sonido)
    void addMidiItems (juce::PopupMenu& m) { m.addSubMenu ("MIDI", midiMenu()); }

    juce::PopupMenu midiMenu()
    {
        juce::PopupMenu midi;
        midi.addItem ("MIDI channel, fine tune and bend range...", [this]
        {
            openParamPanel ("MIDI", [] (ParamPanel& p, APVTS& st)
            {
                p.add ("MIDI Input").withKnob (st, "midiInChannel", "MIDI Ch").withKnob (st, "fineTune", "Fine").withKnob (st, "bendRange", "Bend");
            });
        });
        midi.addItem ("MIDI Mappings...", [this] { openPanel ("MIDI Mappings", std::make_unique<MidiMappingsPanel> (koni), 860, 560); });
        midi.addSeparator();
        midi.addItem ("Controller: Arturia KeyLab 88 mk3...", [this] { openControllerPanel (arturiaKeyLab88Mk3()); });
        midi.addItem ("Controller: M-Audio Oxygen Pro Mini...", [this] { openControllerPanel (oxygenProMini()); });
        midi.addItem ("Controller: Casio CT-S400...", [this] { openControllerPanel (casioCtS400()); });
        midi.addItem ("Controller: Yamaha PSR-EW425...", [this] { openControllerPanel (yamahaPsrEw425()); });
        midi.addItem ("Controller: Yamaha reface YC...", [this] { openControllerPanel (yamahaRefaceYc()); });
        return midi;
    }
    void openFmPanel()         { openPanel ("Yamaha DX7 (FM 6-Op)", std::make_unique<FmPanel> (koni), 1480, 880); }
    void openMdPanel()         { openPanel ("Mega Drive", std::make_unique<MdPanel> (koni), 1180, 820); }
    void openOplPanel()        { openPanel ("OPL", std::make_unique<OplPanel> (koni), 1180, 820); }
    void openMdMacros()
    {
        openPanel ("Mega Drive Frame Macros", std::make_unique<MacroPanel> (koni, KoniSynthProcessor::mdMacrosProp,
                   std::array<juce::String, MacroSet::numKinds> { "Volume", "Arpeggio", "Pitch", "PSG Noise" },
                   "59.92 Hz, the sound driver's video-frame tick; FM pitch moves the F-number, PSG pitch the period N"), 1100, 640);
    }

    void openSnesMacros()
    {
        openPanel ("SNES Frame Macros (experimental)", std::make_unique<MacroPanel> (koni, KoniSynthProcessor::snesMacrosProp,
                   std::array<juce::String, MacroSet::numKinds> { "Volume", "Arpeggio", "Pitch", "Noise (NON)" },
                   "60.10 Hz; pitch moves the S-DSP pitch register 8 units per step, noise 1 = that voice plays the noise generator"), 1100, 640);
    }

    void openChipMacros()
    {
        openPanel ("8-Bit Frame Macros", std::make_unique<MacroPanel> (koni, KoniSynthProcessor::chipMacrosProp,
                   std::array<juce::String, MacroSet::numKinds> { "Volume", "Arpeggio", "Pitch", "Duty / Noise" },
                   "60.10 Hz on NES NTSC and Famicom, 50.01 Hz on PAL, 59.73 Hz on Game Boy"), 1100, 640);
    }

    void chooseWavetable (int which = KoniSynthProcessor::wtMain)
    {
        fileChooser = std::make_unique<juce::FileChooser> ("Load wavetable", juce::File(), "*.wav;*.aif;*.aiff;*.flac");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe = SafePointer<KoniSynthEditor> (this), which] (const juce::FileChooser& fc)
            {
                if (safe == nullptr || fc.getResult() == juce::File())
                    return;
                if (const auto error = safe->koni.loadWavetable (fc.getResult(), which); error.isNotEmpty())
                    safe->overlay = Overlay::create (*safe, "Wavetable", error, std::nullopt, "OK", {},
                                                     [safe] (bool, const juce::String&, int) { if (safe != nullptr) safe->overlay.reset(); });
            });
    }

    // which: KoniSynthProcessor::sourceSample (pestaña Sample), osc2Sample u osc3Sample (Osc 2 / Osc 3 en modo Sample) o el de un motor
    void chooseSample (int which)
    {
        fileChooser = std::make_unique<juce::FileChooser> ("Load sample, SoundFont (.sf2), SNES BRR or SPC, NES DMC",
                                                           // (el SNES empieza en ROMs/SNES, si existe)
                                                           which == KoniSynthProcessor::snesSample && romsFolder ("SNES").isDirectory()
                                                               ? romsFolder ("SNES") : juce::File(),
                                                           SampleImport::fileFilter);
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe = SafePointer<KoniSynthEditor> (this), which] (const juce::FileChooser& fc)
            {
                if (safe == nullptr || fc.getResult() == juce::File())
                    return;
                if (SampleImport::isBank (fc.getResult()))
                    safe->chooseSampleItem (fc.getResult(), which);
                else
                    safe->loadSampleItem (fc.getResult(), {}, which);
            });
    }

    void loadSampleItem (const juce::File& file, const juce::String& item, int which)
    {
        const auto ids = SampleIds::of (which);
        if (const auto error = koni.loadSample (file, item, which); error.isNotEmpty())
        {
            overlay = Overlay::create (*this, ids.title, error, std::nullopt, "OK", {}, [this] (bool, const juce::String&, int) { overlay.reset(); });
        }
        else
        {
            // Nota raíz y bucle del formato (SoundFont, BRR): pasan a Root y Loop de su panel, que siguen siendo editables
            const auto [root, loops] = koni.getSampleFormatInfo (which);
            const auto set = [this] (const char* id, float value)
            {
                if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (koni.apvts.getParameter (id)))
                {
                    p->beginChangeGesture();
                    p->setValueNotifyingHost (p->convertTo0to1 (value));
                    p->endChangeGesture();
                }
            };
            if (root >= 0) set (ids.root, (float) root);
            if (loops) set (ids.loop, 1.0f);
        }
        refreshSampleInfo();
    }

    // Bancos (.sf2, .spc): menú con su contenido. SoundFont: bancos -> presets -> zona (por defecto, la del Do central)
    void chooseSampleItem (const juce::File& file, int which)
    {
        juce::String error;
        auto items = std::make_shared<juce::StringArray>();
        juce::PopupMenu menu;
        if (file.hasFileExtension ("spc"))
        {
            const auto spc = SpcFile::load (file, error);
            if (spc != nullptr)
            {
                menu.addSectionHeader (spc->game.isNotEmpty() ? spc->game + (spc->song.isNotEmpty() ? " - " + spc->song : juce::String()) : file.getFileName());
                for (const auto& s : spc->samples)
                {
                    items->add ("sample=" + juce::String (s.index));
                    menu.addItem (items->size(), SpcFile::describe (s));
                }
            }
        }
        else
        {
            const auto sf = Sf2File::load (file, error);
            if (sf != nullptr)
            {
                std::map<int, juce::PopupMenu> banks;
                for (const auto& p : sf->presets)
                {
                    const auto key = "preset=" + juce::String (p.bank) + ":" + juce::String (p.program);
                    juce::PopupMenu zones;
                    items->add (key);
                    zones.addItem (items->size(), "Middle C zone: " + sf->describe (p.zones[(size_t) Sf2File::defaultZone (p)]));
                    zones.addSeparator();
                    for (size_t z = 0; z < p.zones.size(); ++z)
                    {
                        items->add (key + ";zone=" + juce::String ((int) z));
                        zones.addItem (items->size(), sf->describe (p.zones[z]));
                    }
                    banks[p.bank].addSubMenu (juce::String (p.program).paddedLeft ('0', 3) + "  " + p.name, zones);
                }
                for (auto& [bank, sub] : banks)
                    menu.addSubMenu ("Bank " + juce::String (bank), sub);
            }
        }
        if (error.isNotEmpty())
        {
            overlay = Overlay::create (*this, "Sample", error, std::nullopt, "OK", {}, [this] (bool, const juce::String&, int) { overlay.reset(); });
            return;
        }
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (which == KoniSynthProcessor::osc2Sample ? &osc2SmpSection
                                                                            : which == KoniSynthProcessor::osc3Sample ? &osc3SmpSection : &sampleSection),
            [safe = SafePointer<KoniSynthEditor> (this), file, items, which] (int result)
            {
                if (safe != nullptr && result > 0 && result <= items->size())
                    safe->loadSampleItem (file, (*items)[result - 1], which);
            });
    }

    // DX7: voz única o banco de 32 (SysEx) -> parámetros del FM 6-Op
    void chooseDx7Syx()
    {
        const auto dx7Dir = dx7BankFolder();
        fileChooser = std::make_unique<juce::FileChooser> ("Load DX7 voice or bank (SysEx)", dx7Dir.isDirectory() ? dx7Dir : juce::File(), "*.syx");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe = SafePointer<KoniSynthEditor> (this)] (const juce::FileChooser& fc)
            {
                if (safe == nullptr || fc.getResult() == juce::File())
                    return;
                if (const auto error = safe->koni.loadDx7Bank (fc.getResult()); error.isNotEmpty())
                {
                    safe->overlay = Overlay::create (*safe, "DX7 SysEx", error, std::nullopt, "OK", {},
                                                     [safe] (bool, const juce::String&, int) { if (safe != nullptr) safe->overlay.reset(); });
                    return;
                }
                const auto& voices = safe->koni.getDx7BankVoices();
                if (voices.size() == 1)
                {
                    safe->koni.selectDx7Voice (0); // voz suelta: sin número en el LED
                    return;
                }
                // Banco: suena ya la voz 01 (la lista Voice la muestra); las demás, desde la lista o con Program Change
                safe->koni.selectDx7Voice (0);
                safe->refreshDx7Voices();
            });
    }

    static juce::String dx7VoiceText (int index, const Dx7Syx::Voice& v)
    {
        return juce::String (index + 1).paddedLeft ('0', 2) + "  " + v.name;
    }

    // Lista Voice del bloque FM: las voces del banco cargado (se rehace si cambia el banco) y la elegida según la pantalla
    // ("dx7Voice": la elige la lista, el Program Change o el preset). Sin banco, desactivada
    void refreshDx7Voices()
    {
        const auto& voices = koni.getDx7BankVoices();
        if (koni.getDx7BankVersion() != shownDx7Bank)
        {
            shownDx7Bank = koni.getDx7BankVersion();
            dx7VoiceBox.clear (juce::dontSendNotification);
            for (size_t v = 0; v < voices.size(); ++v)
                dx7VoiceBox.addItem (dx7VoiceText ((int) v, voices[v]), (int) v + 1);
            dx7VoiceBox.setEnabled (! voices.empty());
            dx7VoiceBox.setTextWhenNothingSelected (voices.empty() ? "Load a .syx" : "-");
            // Botón Load .syx...: el nombre del fichero cargado (recortado a 22 caracteres), o su texto sin fichero
            if (auto* load = fmSection.headerButton (2))
            {
                const auto bank = juce::File (koni.apvts.state.getProperty (KoniSynthProcessor::dx7BankProp).toString());
                auto name = voices.empty() ? juce::String() : bank.getFileName();
                if (name.length() > 22) name = name.substring (0, 21) + "...";
                load->setButtonText (name.isEmpty() ? "Load .syx..." : name);
                fmSection.resized();
            }
            dx7VoiceBox.setTooltip (voices.empty() ? "Voices of the loaded DX7 bank: load a .syx first."
                                                   : "Voices of " + juce::File (koni.apvts.state.getProperty (KoniSynthProcessor::dx7BankProp).toString()).getFileName()
                                                     + ". Pick one to load it (one undo step); MIDI Program Change 0-31 also picks voice 1-32, "
                                                       "as on the DX7. The preset saves the bank file and the voice.");
        }
        const auto shown = koni.apvts.state.getProperty ("dx7Voice").toString();
        auto id = shown.upToFirstOccurrenceOf ("|", false, false).getIntValue();
        const auto name = shown.fromFirstOccurrenceOf ("|", false, false);
        if (id == 0 && voices.size() == 1 && voices[0].name == name) id = 1; // voz suelta
        if (id < 1 || id > (int) voices.size() || voices[(size_t) id - 1].name != name) id = 0; // otra voz o editada a mano
        if (dx7VoiceBox.getSelectedId() != id)
            dx7VoiceBox.setSelectedId (id, juce::dontSendNotification);
    }

    // Anillos de modulación (UI/MatrixPanel.h), 30 Hz: rango de cada destino según las ranuras activas y punto en vivo de la
    // última voz (oculto si no ha sonado ninguna voz con matriz en 0,2 s). Los mandos se buscan en el árbol una vez por segundo
    struct RingTimer : juce::Timer { std::function<void()> tick; void timerCallback() override { tick(); } };
    RingTimer ringTimer;
    std::vector<juce::Component::SafePointer<Knob>> ringKnobs;
    unsigned lastLiveTick = 0;
    int liveQuietFrames = 100, ringScanCountdown = 0, inertCountdown = 0, lastLearning = -1, shownRoutes = 0;
    int shownQuality = 0, shownQualityPending = 0; // selector Ladder quality (inicial: Classic, sin cambio pendiente)
    int shownSatQuality = 0, shownSatQualityPending = 0; // ídem, Quality de Saturation

    // Selector Ladder quality: aspecto de desplegable, pero abre un menú propio (los modos, el aviso de cambio pendiente y
    // Apply now). No es un parámetro: el modo es de la instancia (KoniSynth.cpp, setFilterQuality)
    struct QualitySelector : juce::ComboBox
    {
        std::function<void()> onOpen;
        void showPopup() override { if (onOpen) onOpen(); }
    };
    QualitySelector qualitySelector, satQualitySelector; // Ladder quality (Filter) y Quality (Saturation)

    // Texto del selector: el modo (su primer item, sin el detalle entre paréntesis) y, si espera, "(pending)"
    static void showQualityText (QualitySelector& box, int q, bool pending)
    {
        box.setSelectedId (q + 1, juce::dontSendNotification);
        if (pending)
            box.setText (box.getItemText (q) + " (pending)", juce::dontSendNotification);
    }

    // Menú de un selector de calidad: los tres modos y, si el cambio espera a que callen las voces, aplicarlo ya (corta el
    // sonido; Apply now es el mismo panic para los dos selectores: aplica a la vez lo pendiente de ambos)
    void showQualityMenu (QualitySelector& box, const juce::String& menuTitle, const juce::StringArray& items, int q, bool pending,
                          std::function<void (int)> set, std::function<void()> applyNow)
    {
        juce::PopupMenu m;
        m.addSectionHeader (menuTitle);
        for (int k = 0; k < items.size(); ++k)
            m.addItem (k + 1, items[k], true, q == k);
        if (pending)
        {
            m.addSeparator();
            m.addItem (100, "Pending: applies when all voices are silent", false, false);
            m.addItem (101, "Apply now (cuts the sound, like PANIC)");
        }
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&box).withMinimumWidth (box.getWidth()),
                         [&box, n = items.size(), set, applyNow] (int r)
        {
            box.hidePopup(); // el ComboBox marcó su menú como abierto antes de llamar a showPopup
            if (r >= 1 && r <= n) set (r - 1);
            else if (r == 101) applyNow();
        });
    }

    // Controles que no suenan con los ajustes actuales: atenuados al 35 % (se pueden seguir tocando). Condiciones tomadas
    // del DSP: Dsp/OscillatorCore.h (PW solo en Square), Engines/Synth.h (unísono, Osc 2, sub, ruido, P.Env), Params.h
    // (Rate con Sync), KoniSynth.cpp (Time del eco con Sync), PlateReverb.h (Decay con Freeze), Theremin.h (LFO seno fijo)
    void updateInert()
    {
        const auto v = [this] (const char* id) { return koni.apvts.getRawParameterValue (id)->load(); };
        const auto targeted = [this] (int dst) // alguna ranura de la matriz mueve ese destino
        {
            for (int i = 0; i < ModMatrix::numSlots; ++i)
                if (koni.getParams().mtxSrc[(size_t) i]->load() > 0.5f && (int) koni.getParams().mtxDst[(size_t) i]->load() == dst
                    && std::abs (koni.getParams().mtxAmt[(size_t) i]->load()) > 1.0e-5f)
                    return true;
            return false;
        };
        const auto dim = [] (juce::Component* c, bool inert)
        {
            if (c != nullptr && c->getAlpha() != (inert ? 0.35f : 1.0f)) c->setAlpha (inert ? 0.35f : 1.0f);
        };
        const auto osc1Sounds = v ("osc1Level") > 0.0f || targeted (ModMatrix::dstOsc1Level);
        // Complex con Osc 2, Osc 3 o el ruido de modulador: Mod Wave y Ratio no actúan, y esa fuente cuenta aunque su nivel sea 0
        const auto externalMod = (int) v ("complexModSource") != 0;
        const auto complexOn = v ("complexOn") > 0.5f;
        // Fuente de la matriz con cantidad (Osc 2, Osc 3, Noise): cuenta aunque su nivel sea 0
        const auto mtxUses = [this] (int source)
        {
            for (int i = 0; i < ModMatrix::numSlots; ++i)
                if ((int) koni.getParams().mtxSrc[(size_t) i]->load() == source && (int) koni.getParams().mtxDst[(size_t) i]->load() > 0
                    && std::abs (koni.getParams().mtxAmt[(size_t) i]->load()) > 1.0e-5f)
                    return true;
            return false;
        };
        const auto osc2Sounds = v ("osc2Level") > 0.0f || targeted (ModMatrix::dstOsc2Level) || (complexOn && (int) v ("complexModSource") == 1)
                             || mtxUses (ModMatrix::srcOsc2);
        const auto osc3Sounds = v ("subLevel") > 0.0f || targeted (ModMatrix::dstOsc3Level) || (complexOn && (int) v ("complexModSource") == 2)
                             || mtxUses (ModMatrix::srcOsc3);
        // Se oyen: su unísono, su Super Saw y la forma de su triángulo no llegan al modulador del Complex ni a la matriz, que leen el
        // oscilador de referencia (Synth.h, externalModulator)
        const auto osc2Heard = v ("osc2Level") > 0.0f || targeted (ModMatrix::dstOsc2Level);
        const auto osc3Heard = v ("subLevel") > 0.0f || targeted (ModMatrix::dstOsc3Level);
        const auto noiseSounds = v ("noiseLevel") > 0.0f || targeted (ModMatrix::dstNoiseLevel) || (complexOn && (int) v ("complexModSource") == 3);
        // Complex: nada actúa apagado o sin Osc 1. La forma del modulador (Mod Wave, Mod LP) solo cuenta con FM, AM o T.Mod; su
        // frecuencia (Ratio), también con Mod Sync. Symmetry, solo con el folder en marcha (Timbre o T.Mod; Synth.h, fold)
        {
            const auto live = complexOn && osc1Sounds;
            const auto src = (int) v ("complexModSource");
            // Wavetable sin tabla o Sample sin fichero de modulador: vale 0 (Synth.h, externalModulator) y solo queda la atenuación
            // de AM/Ring
            const auto silentMod = (src == 4 && ! koni.hasWavetable (KoniSynthProcessor::wtOsc2)) || (src == 5 && ! koni.hasSample (KoniSynthProcessor::osc2Sample))
                                || (src == 6 && ! koni.hasWavetable (KoniSynthProcessor::wtOsc3)) || (src == 7 && ! koni.hasSample (KoniSynthProcessor::osc3Sample));
            const auto tMod = v ("timbreMod") > 0.0f || targeted (ModMatrix::dstTimbreMod);
            const auto fold = live && (v ("timbre") > 0.0f || targeted (ModMatrix::dstTimbre) || (tMod && ! silentMod));
            const auto shape = live && ! silentMod && (tMod || v ("fmIndex") > 0.0f || targeted (ModMatrix::dstFmIndex)
                                                       || v ("amDepth") > 0.0f || targeted (ModMatrix::dstAmDepth));
            const auto sync = live && v ("modSync") > 0.5f && src != 3; // el ruido no tiene ciclo
            const auto fixed = v ("modFixed") > 0.5f;
            for (const auto* id : { "timbre", "amDepth" })
                dim (complexSection.knobFor (id), ! live);
            for (const auto* id : { "fmIndex", "timbreMod" })
                dim (complexSection.knobFor (id), ! live || silentMod);
            for (const auto* id : { "symmetry", "foldModel" })
                dim (complexSection.knobFor (id), ! fold);
            dim (complexSection.knobFor ("foldPerVoice"), ! fold || (v ("unisonVoices") < 1.5f && ! isSuperSaw ((int) v ("wave"))));
            dim (complexSection.knobFor ("modLp"), ! shape);
            dim (&complexSection.comboComponent(), ! shape || externalMod);
            complexSection.showAlternate ("modFixedHz", fixed);
            for (const auto* id : { "modRatio", "modFixedHz" })
                dim (complexSection.knobFor (id), externalMod || ! (shape || sync));
            complexSection.setExtraToggleAlpha (externalMod || ! (shape || sync) ? 0.35f : 1.0f);
            // Phase: una sola voz de Osc 1 (sin unísono ni Unison); con Mod Sync la fase vuelve a 0 en el primer ciclo
            dim (complexSection.knobFor ("modPhase"), ! shape || sync || src == 3 || v ("unisonVoices") > 1.5f || isSuperSaw ((int) v ("wave"))
                                                          || (int) v ("voiceMode") == 3);
        }
        const auto osc2Wave = osc2WaveFromChoice ((int) v ("osc2Wave")); // código del motor
        // Familias de Osc 2 / Osc 3: su WT y su Sample suenan con su nivel o como modulador del Complex (Mod Src 4..7); la
        // afinación (Oct, Semi, Fine) cuenta si suena cualquiera de la familia
        const auto modSrc = complexOn ? (int) v ("complexModSource") : 0;
        const auto wt2 = v ("osc2WtLevel") > 0.0f || modSrc == 4, smp2 = v ("osc2SampleLevel") > 0.0f || modSrc == 5;
        const auto wt3 = v ("osc3WtLevel") > 0.0f || modSrc == 6, smp3 = v ("osc3SampleLevel") > 0.0f || modSrc == 7;
        const auto family2 = osc2Sounds || wt2 || smp2, family3 = osc3Sounds || wt3 || smp3;
        // El modulador interno del Complex no cuenta: su pulso va siempre al 50 % (Synth.h, complexSample)
        // Ancho propio por oscilador (formato 27): PW del panel, solo Osc 1; PWM mueve el de Osc 1 y el de Osc 2
        const auto pw1Used = waveUsesPw (waveFromChoice ((int) v ("wave"))) && osc1Sounds;
        const auto pw2Used = waveUsesPw (osc2Wave) && osc2Sounds;
        const auto pw3Used = waveUsesPw (osc2WaveFromChoice ((int) v ("osc3Wave"))) && osc3Sounds;
        dim (osc.knobFor ("pulseWidth"), ! pw1Used);
        dim (osc.knobFor ("pwmDepth"), ! pw1Used && ! pw2Used);
        if (paramPanel != nullptr)
        {
            dim (paramPanel->knobFor ("osc2PulseWidth"), ! pw2Used);
            dim (paramPanel->knobFor ("osc3PulseWidth"), ! pw3Used);
        }
        // Super Saw: sus siete sierras sustituyen al unísono (Voices y Detune descansan; Spread la abre en estéreo)
        const auto ss1 = isSuperSaw ((int) v ("wave")), ss2 = isSuperSaw ((int) v ("osc2Wave")), ss3 = isSuperSaw ((int) v ("osc3Wave"));
        const auto unison = v ("unisonVoices") > 1.5f && ! ss1;
        dim (osc.knobFor ("unisonVoices"), ss1);
        dim (osc.knobFor ("unisonDetune"), ! unison);
        dim (osc.knobFor ("unisonSpread"), ! unison && ! ss1);
        // Humanize: actúa sobre cualquier unísono (Osc 1, 2 o 3) y sobre la Super Saw
        dim (osc.knobFor ("unisonHumanize"), ! unison && ! ss1 && v ("osc2UnisonVoices") < 1.5f && v ("osc3UnisonVoices") < 1.5f && ! ss2 && ! ss3);
        // SS Detune y SS Mix ocupan el hueco de Tri Sym y Tri Round (cada pareja solo actúa con su forma de onda); con las
        // demás formas se ven las del triángulo, atenuadas
        osc.showAlternate ("superSawDetune", ss1);             osc.showAlternate ("superSawMix", ss1);
        osc2Section.showAlternate ("osc2SuperSawDetune", ss2); osc2Section.showAlternate ("osc2SuperSawMix", ss2);
        osc3Section.showAlternate ("osc3SuperSawDetune", ss3); osc3Section.showAlternate ("osc3SuperSawMix", ss3);
        dim (osc.knobFor ("superSawDetune"), ! ss1 || ! osc1Sounds);
        dim (osc.knobFor ("superSawMix"), ! ss1 || ! osc1Sounds);
        for (auto* id : { "osc2SuperSawDetune", "osc2SuperSawMix" })
            dim (osc2Section.knobFor (id), ! ss2 || ! osc2Heard);
        for (auto* id : { "osc3SuperSawDetune", "osc3SuperSawMix" })
            dim (osc3Section.knobFor (id), ! ss3 || ! osc3Heard);
        dim (osc.knobFor ("pitchEnvDecay"), std::abs (v ("pitchEnvAmount")) < 1.0e-4f);
        for (const auto* id : { "voiceSatBias", "voiceSatTone", "voiceSatMix", "voiceSatOutput" }) // sin Drive, la saturación no está
            dim (satSection.knobFor (id), v ("voiceSatDrive") < 0.05f);
        dim (satSection.knobFor ("voiceSatPlate"), v ("voiceSatDrive") < 0.05f || (int) v ("voiceSatMode") != 4); // solo Triode
        dim (satSection.knobFor ("voiceSatClipFreq"), v ("voiceSatDrive") < 0.05f || (int) v ("voiceSatMode") != 5); // solo Diode Clipper
        for (auto* id : { "osc2Octave", "osc2Semi", "osc2Fine" })
            dim (osc2Section.knobFor (id), ! family2);
        // Unísono de Osc 2 / Osc 3: solo su forma (no su WT ni su Sample); Detune y Spread, con 2+ copias
        dim (osc2Section.knobFor ("osc2UnisonVoices"), ! osc2Heard || ss2);
        dim (osc3Section.knobFor ("osc3UnisonVoices"), ! osc3Heard || ss3);
        dim (osc2Section.knobFor ("osc2UnisonDetune"), ! osc2Heard || ss2 || v ("osc2UnisonVoices") < 1.5f);
        dim (osc2Section.knobFor ("osc2UnisonSpread"), ! osc2Heard || (! ss2 && v ("osc2UnisonVoices") < 1.5f));
        dim (osc3Section.knobFor ("osc3UnisonDetune"), ! osc3Heard || ss3 || v ("osc3UnisonVoices") < 1.5f);
        dim (osc3Section.knobFor ("osc3UnisonSpread"), ! osc3Heard || (! ss3 && v ("osc3UnisonVoices") < 1.5f));
        dim (&osc2Section.comboComponent(), ! osc2Sounds);
        for (const auto* id : { "osc3Octave", "osc3Semi", "osc3Fine" })
            dim (osc3Section.knobFor (id), ! family3);
        dim (&osc3Section.comboComponent(), ! osc3Sounds);
        // Noise: el color cuenta también si la matriz usa la fuente Noise; Tone, Band, envolvente y Path, solo si el ruido suena
        const auto noiseSource = mtxUses (ModMatrix::srcNoise);
        dim (&noiseSection.comboComponent(), ! noiseSounds && ! noiseSource);
        const auto noiseHeard = v ("noiseLevel") > 0.0f || targeted (ModMatrix::dstNoiseLevel);
        for (const auto* id : { "noiseTone", "noiseBand", "noiseAttack", "noiseDecay", "noisePath" })
            dim (noiseSection.knobFor (id), ! noiseHeard);
        dim (noiseSection.knobFor ("noiseWidth"), ! noiseHeard || v ("noiseBand") < -24.5f); // Width, solo con Band
        const auto osc3Wave = osc2WaveFromChoice ((int) v ("osc3Wave")); // mismos códigos que Osc 2
        dim (osc2WtSection.knobFor ("osc2WtPosition"), ! wt2); // solo si su WT suena
        dim (osc3WtSection.knobFor ("osc3WtPosition"), ! wt3);
        // Breath: solo con la tabla Glottal (LF), la única con flujo glotal
        const auto glottal = [&v] (const char* id) { return (int) v (id) == KoniSynthProcessor::wtGlottal; };
        dim (wavetableSection.knobFor ("wtBreath"), ! glottal ("wtTable"));
        dim (osc2WtSection.knobFor ("osc2WtBreath"), ! wt2 || ! glottal ("osc2WtTable"));
        dim (osc3WtSection.knobFor ("osc3WtBreath"), ! wt3 || ! glottal ("osc3WtTable"));
        // Forma del triángulo: solo con la forma Triangle (índice 1 en las tres listas); en Osc 1, no con el oscilador complejo
        const auto tri1 = (int) v ("wave") == 1 && osc1Sounds && ! complexOn;
        const auto tri2 = osc2Wave == triangle && osc2Heard;
        const auto tri3 = osc3Wave == triangle && osc3Heard;
        dim (osc.knobFor ("osc1TriSym"), ! tri1);         dim (osc.knobFor ("osc1TriRound"), ! tri1);
        dim (osc2Section.knobFor ("osc2TriSym"), ! tri2); dim (osc2Section.knobFor ("osc2TriRound"), ! tri2);
        dim (osc3Section.knobFor ("osc3TriSym"), ! tri3); dim (osc3Section.knobFor ("osc3TriRound"), ! tri3);
        // Root, Start, Length y Loop del Sample de Osc 2 / Osc 3: solo si su Sample suena
        for (const auto* id : { "osc2SampleRoot", "osc2SampleStart", "osc2SampleLength", "osc2SampleLoop" })
            dim (osc2SmpSection.knobFor (id), ! smp2);
        for (const auto* id : { "osc3SampleRoot", "osc3SampleStart", "osc3SampleLength", "osc3SampleLoop" })
            dim (osc3SmpSection.knobFor (id), ! smp3);
        const auto theremin = engine == 1; // el Theremin usa LFO 1 con seno fijo y su propia velocidad (sin Shape ni Sync)
        dim (lfo.knobFor ("lfoRate"), ! theremin && v ("lfoSync") > 0.5f);
        dim (lfo.knobFor ("lfoShape"), theremin);
        dim (lfo.knobFor ("lfoSync"), theremin);
        dim (lfo2Section.knobFor ("lfo2Rate"), v ("lfo2Sync") > 0.5f);
        dim (echo.knobFor ("echoTime"), v ("echoSync") > 0.5f);
        dim (controllerSection.knobFor ("keyPriority"), v ("voiceMode") < 0.5f || v ("voiceMode") > 3.5f); // Mono / Legato / Unison
        dim (controllerSection.knobFor ("voiceDetune"), v ("voiceMode") < 2.5f || v ("voiceMode") > 3.5f); // solo en Unison
        dim (controllerSection.knobFor ("unisonStack"), v ("voiceMode") < 2.5f || v ("voiceMode") > 3.5f);
        dim (controllerSection.knobFor ("glideMode"), v ("glide") <= 0.0f); // sin Glide no hay de dónde deslizar
        dim (ambient.knobFor ("reverbDecay"), v ("reverbFreeze") > 0.5f);
        dim (filter.knobFor ("filterSpread"), (int) v ("filterMode") < VoiceFilters::dualBp);
        dim (filter.knobFor ("filterBassComp"), (int) v ("filterMode") >= VoiceFilters::svfLp); // solo el ladder
        // Math Models: solo las perillas que usa el modelo elegido (en el orden fijo de la sección). Damping solo actúa en el lazo
        // de Noise Burst y Pick (la guía de Bow, Hammer y E-Bow tiene su propio filtro, Bright); Buzz, igual; Modal usa Level y
        // Decay; los vientos, Level y los suyos; Banded, Level, Decay, Press (atenuada al golpear) y los suyos; Shaker, Level y los
        // suyos; Mallet, Level, Decay y los suyos
        {
            const auto excite = (int) v ("stringExcite") - 1; // -1: None (solo Level)
            if (auto* formula = stringSection.headerButton (0)) // Formula...: None no tiene fórmula
                formula->setEnabled (excite >= 0);
            const auto pluck = excite == 0 || excite == 1, guide = excite >= 2 && excite <= 4, string = pluck || guide;
            const auto banded = excite == 9, shaker = excite == 10, mallet = excite == 11;
            const std::pair<const char*, bool> shown[] = {
                { "stringLevel", true }, { "stringDecay", string || excite == 5 || banded || mallet }, { "stringBright", string },
                { "stringPick", string }, { "stringDamping", pluck }, { "stringPickup", string },
                { "stringBowPressure", excite == 2 || banded }, { "stringHammerFelt", excite == 3 }, { "stringEbowDrive", excite == 4 },
                { "stringBuzz", pluck }, { "stringHarmonic", string }, { "stringStiff", string }, { "stringTension", string },
                { "reedEmbouchure", excite == 6 }, { "reedNoise", excite == 6 }, { "fluteJet", excite == 7 },
                { "fluteNoise", excite == 7 }, { "brassLip", excite == 8 }, { "brassSlide", excite == 8 },
                { "bandedShape", banded }, { "bandedExcite", banded }, { "shakerType", shaker }, { "shakerObjects", shaker },
                { "shakerShake", shaker }, { "shakerTone", shaker }, { "malletHardness", mallet }, { "malletMass", mallet },
                { "malletDamp", mallet } };
            dim (stringSection.knobFor ("stringBowPressure"), banded && v ("bandedExcite") < 0.5f);
            auto changed = false;
            for (const auto& [id, on] : shown)
                if (auto* k = stringSection.knobFor (id); k != nullptr && k->isVisible() != on)
                {
                    k->setVisible (on);
                    changed = true;
                }
            if (changed)
                stringSection.resized();
        }
        // Tempo de Master: solo la perilla del reloj del motor activo; atenuada si manda el tempo del host (en los ritmos de los
        // motores emulados, solo con Sync)
        {
            const auto eng = (int) v ("engine");
            const juce::String clock = eng == 5 ? "drumTempo" : eng == 4 ? "omniTempo" : eng == 2 ? "vl1Tempo" : "arpBpm";
            auto changed = false;
            for (const char* id : { "arpBpm", "drumTempo", "omniTempo", "vl1Tempo" })
                if (auto* k = master.knobFor (id); k != nullptr && k->isVisible() != (clock == id))
                {
                    k->setVisible (clock == id);
                    changed = true;
                }
            if (changed)
                master.resized();
            dim (master.knobFor (clock), koni.isDisplayBpmFromHost());
        }
        // Drum Machine: los mandos del TR-606 solo se ven con ese kit (DrumMachine.h kitFromModel); con
        // él, Tune / Decay / Tone / Snappy / Accent no actúan (el 606 no los tiene; su acento es AC) y se atenúan. Con el
        // TR-909, su fila de mandos; Tune / Decay / Tone / Snappy no actúan y se ocultan (dejan sitio a sus 19 perillas);
        // Accent es su TOTAL ACCENT. El TR-727 (todo ROM): el botón ROMs... con sus cuatro ROM
        {
            const auto kitNow = kitFromModel (v ("drumModel"));
            const auto tr606 = kitNow == kit606, tr909 = kitNow == kit909, tr727 = isTr7x7 (kitNow); // el 707, igual
            auto changed = false;
            const auto show = [&] (const char* id, bool on)
            {
                if (auto* k = drumSection.knobFor (id); k != nullptr && k->isVisible() != on)
                {
                    k->setVisible (on);
                    changed = true;
                }
            };
            for (const char* id : { "d606Accent", "d606BdLevel", "d606SdLevel", "d606TomLevel", "d606CyLevel", "d606HatLevel" })
                show (id, tr606);
            for (const char* id : { "d909BdTune", "d909BdLevel", "d909BdAttack", "d909BdDecay", "d909SdTune", "d909SdLevel",
                                    "d909SdTone", "d909SdSnappy", "d909LtTune", "d909LtLevel", "d909LtDecay", "d909MtTune",
                                    "d909MtLevel", "d909MtDecay", "d909HtTune", "d909HtLevel", "d909HtDecay", "d909RsLevel", "d909HcLevel",
                                    "d909HhLevel", "d909ChDecay", "d909OhDecay", "d909CrLevel", "d909CrTune", "d909RdLevel", "d909RdTune" })
                show (id, tr909);
            if (auto* b = drumSection.headerButton (0); b != nullptr && b->isVisible() != (tr909 || tr727))
            {
                b->setVisible (tr909 || tr727);
                changed = true;
            }
            // Sin ROM, los mandos de charles y platillos no actúan (atenuados) y el botón lo dice: "ROMs missing..." o cuántas hay
            const auto roms = tr909 ? koni.tr909RomCount() : 3;
            const auto romsNeeded = tr727 ? 4 : 3, romsHave = tr727 ? koni.tr7RomCount (kitNow == kit707) : roms;
            for (const char* id : { "d909HhLevel", "d909ChDecay", "d909OhDecay", "d909CrLevel", "d909CrTune", "d909RdLevel", "d909RdTune" })
                dim (drumSection.knobFor (id), roms == 0);
            if (auto* b = drumSection.headerButton (0))
            {
                const auto text = romsHave == romsNeeded ? juce::String ("ROMs...") : romsHave == 0 ? juce::String ("ROMs missing...")
                                  : "ROMs " + juce::String (romsHave) + "/" + juce::String (romsNeeded) + "...";
                if (b->getButtonText() != text)
                {
                    b->setButtonText (text);
                    changed = true;
                }
            }
            for (const char* id : { "drumTune", "drumDecay", "drumTone", "drumSnappy" })
                show (id, ! tr909);
            if (changed)
                drumSection.resized();
            for (const char* id : { "drumTune", "drumDecay", "drumTone", "drumSnappy", "drumAccent" })
                dim (drumSection.knobFor (id), tr606 || (tr727 && std::strcmp (id, "drumAccent") != 0)); // 727: Accent = su AC
        }
        // Ladder quality solo actúa en los modos ladder; es de la instancia y se puede elegir siempre: atenuación más suave
        filter.setHeaderControlAlpha ((int) v ("filterMode") < VoiceFilters::svfLp ? 1.0f : 0.6f);
        // MT-32: lo atenúa su panel (Mt32Panel::timerCallback)
        // OPL: lo atenúa su placa (OplBoardPanel::timerCallback)
        // Synth.h: sin V.Pan no hay paneo que repartir (Pan Mode está en el diálogo VCA... de Amp Envelope / VCA)
        dim (paramPanel != nullptr ? paramPanel->knobFor ("voicePanMode") : nullptr, std::abs (v ("voicePan")) < 1.0e-4f);
    }

    void updateRings()
    {
        if (const auto l = koni.midiLearn.learning.load(); l != lastLearning) { lastLearning = l; panicButton.repaint(); } // marco de MIDI learn
        if (++inertCountdown >= 3) { inertCountdown = 0; updateInert(); } // 10 Hz
        // Selector Ladder quality de Filter: modo pedido y si espera a que callen las voces
        if (const auto q = koni.getFilterQuality(), pending = koni.isFilterQualityPending() ? 1 : 0; q != shownQuality || pending != shownQualityPending)
        {
            shownQuality = q;
            shownQualityPending = pending;
            showQualityText (qualitySelector, q, pending != 0);
        }
        if (const auto q = koni.getSatQuality(), pending = koni.isSatQualityPending() ? 1 : 0; q != shownSatQuality || pending != shownSatQualityPending)
        {
            shownSatQuality = q;
            shownSatQualityPending = pending;
            showQualityText (satQualitySelector, q, pending != 0);
        }
        if (--ringScanCountdown <= 0)
        {
            ringScanCountdown = 30;
            ringKnobs.clear();
            std::function<void (juce::Component&)> walk = [&] (juce::Component& c)
            {
                if (auto* k = dynamic_cast<Knob*> (&c)) ringKnobs.emplace_back (k);
                for (auto* child : c.getChildren()) walk (*child);
            };
            walk (content);
        }
        const auto tick = koni.getParams().liveModTick.load (std::memory_order_relaxed);
        liveQuietFrames = tick != lastLiveTick ? 0 : liveQuietFrames + 1;
        lastLiveTick = tick;
        const auto live = liveQuietFrames < 6; // 0,2 s a 30 Hz
        // Voces vivas (su contador avanzó en los últimos 0,2 s): un punto por voz en cada mando destino
        std::array<bool, Params::liveVoices> voiceLive {};
        for (size_t v = 0; v < voiceLive.size(); ++v)
        {
            const auto t = koni.getParams().liveVoiceTick[v].load (std::memory_order_relaxed);
            voiceQuiet[v] = t != lastVoiceTick[v] ? 0 : voiceQuiet[v] + 1;
            lastVoiceTick[v] = t;
            voiceLive[v] = voiceQuiet[v] < 6;
        }
        std::array<float, ModMatrix::numDestinations> lo {}, hi {};
        std::array<bool, ModMatrix::numDestinations> used {};
        int routes = 0;
        for (int i = 0; i < ModMatrix::numSlots; ++i)
        {
            const auto src = (int) koni.getParams().mtxSrc[(size_t) i]->load(), dst = (int) koni.getParams().mtxDst[(size_t) i]->load();
            const auto amt = koni.getParams().mtxAmt[(size_t) i]->load();
            if (src <= 0 || dst <= 0 || std::abs (amt) < 1.0e-5f) continue;
            ++routes;
            const auto a = amt * ModMatrix::destinationRange (dst);
            used[(size_t) dst] = true;
            if (MatrixUi::bipolar (src)) { lo[(size_t) dst] -= std::abs (a); hi[(size_t) dst] += std::abs (a); }
            else { lo[(size_t) dst] += juce::jmin (0.0f, a); hi[(size_t) dst] += juce::jmax (0.0f, a); }
        }
        signalStrip.setRoutes (routes); // la tira de señal las lista entre las modulaciones
        if (routes != shownRoutes) // botón Matrix de la barra MOD con el número de rutas activas (ancho fijo: sin rehacer filas)
        {
            shownRoutes = routes;
            modBar.setRoutes (routes);
        }
        for (auto& sp : ringKnobs)
        {
            auto* k = sp.getComponent();
            if (k == nullptr) continue;
            int dst = -1;
            for (int d = 1; d < ModMatrix::numDestinations; ++d)
                if (const auto t = MatrixUi::targetFor (d); t.paramId != nullptr && k->paramId == t.paramId) { dst = d; break; }
            auto* p = dst > 0 ? koni.apvts.getParameter (k->paramId) : nullptr;
            if (p == nullptr || ! used[(size_t) dst]) { k->setRing (false, 0.0f, 0.0f, -1.0f); k->setModView ({}, {}); continue; }
            const auto t = MatrixUi::targetFor (dst);
            const auto a = MatrixUi::shifted (*p, t, lo[(size_t) dst]), b = MatrixUi::shifted (*p, t, hi[(size_t) dst]);
            const auto v = live ? MatrixUi::shifted (*p, t, koni.getParams().liveMod[(size_t) dst].load (std::memory_order_relaxed)) : -1.0f;
            k->setRing (true, juce::jmin (a, b), juce::jmax (a, b), v);
            std::vector<float> dots;
            for (size_t voice = 0; live && voice < voiceLive.size(); ++voice)
                if (voiceLive[voice])
                    dots.push_back (MatrixUi::shifted (*p, t, koni.getParams().liveModVoice[voice][(size_t) dst].load (std::memory_order_relaxed)));
            std::vector<Knob::Lamp> lamps; // una por ranura que mueve este mando, brillando con el valor de su fuente
            for (const auto slot : MatrixUi::slotsFor (koni.apvts, dst))
            {
                const auto src = (int) MatrixUi::slotValue (koni.apvts, "mtxSrc", slot);
                const auto glow = live ? juce::jlimit (0.0f, 1.0f, std::abs (koni.getParams().liveSrc[(size_t) src].load (std::memory_order_relaxed))) : 0.0f;
                lamps.push_back ({ MatrixUi::sourceColour (src), glow });
            }
            k->setModView (std::move (dots), std::move (lamps));
        }
    }

    void timerCallback() override
    {
        refreshSampleInfo();
        updateMcpButton();
        if (engine == 6)
            refreshDx7Voices();
        if (engine == 16)
            refreshFm1Firmwares();
        refreshCabIrInfo();
        if (engine == 3 && (int) koni.apvts.getRawParameterValue ("styloModel")->load() != shownStyloModel) // el Gen X-2 tiene sus propias secciones
            updateMode();
        if (engine == 5 && drumKitPanelShown() != shownDrumPanel) // kit con panel propio o sin él (DrumKitPanel)
            updateMode();
        if (overlay == nullptr) // un aviso a la vez
        {
            if (const auto m = koni.popMissing())
                showMissing (*m);
            else if (const auto cc = koni.midiLearn.rejectedCc.exchange (-1); cc >= 120)
                showRejectedCc (cc);
            else if (koni.midiLearn.learnFull.exchange (false))
                overlay = Overlay::create (*this, "MIDI Learn: no room",
                    "There are already " + juce::String (MidiLearn::maxSlots) + " MIDI assignments. Remove some in MIDI Mappings... "
                    "(MIDI menu) and try again.", std::nullopt, "OK", {}, [this] (bool, const juce::String&, int) { overlay.reset(); });
        }
    }

    // MIDI Learn recibió un CC 120-127 (mensajes de modo de canal): no se puede asignar
    void showRejectedCc (int cc)
    {
        static const char* names[8] = { "All Sound Off", "Reset All Controllers", "Local Control", "All Notes Off",
                                        "Omni Off", "Omni On", "Mono Mode", "Poly Mode" };
        overlay = Overlay::create (*this, "CC " + juce::String (cc) + " can't be learned",
            "CC " + juce::String (cc) + " is the MIDI channel mode message \"" + names[cc - 120] + "\", not a normal controller. "
            "Assign that knob to a CC between 0 and 119 on your controller (Oxygen Pro: Preset Editor) and try again.\n"
            "Non-zero values of CC 120-127 are ignored, so turning that knob won't cut the sound.",
            std::nullopt, "OK", {}, [this] (bool, const juce::String&, int) { overlay.reset(); });
    }

    // Aviso de fichero no encontrado (o ilegible) al cargar un preset o un proyecto: muestra la ruta esperada y ofrece buscarlo
    void showMissing (const KoniSynthProcessor::MissingFile& m)
    {
        using Kind = KoniSynthProcessor::MissingFile::Kind;
        const auto sampleWhich = KoniSynthProcessor::sampleWhichFor (m.kind);
        const juce::String what = sampleWhich >= 0 ? juce::String (SampleIds::of (sampleWhich).title)
                                : m.kind == Kind::dx7Bank ? "DX7 bank" : m.kind == Kind::fm1Firmware ? "FM-1 firmware"
                                : m.kind == Kind::cabIr ? "Cabinet IR" : m.kind == Kind::osc2Wavetable ? "Osc 2 wavetable"
                                : m.kind == Kind::osc3Wavetable ? "Osc 3 wavetable" : "Wavetable";
        const auto heading = what + (m.unreadable ? " file can't be read" : " file not found");
        const auto message = "\"" + m.file.getFileName() + "\" was expected at:\n" + m.file.getParentDirectory().getFullPathName()
                             + "\nLocate it to load it again, or ignore to continue without it.";
        overlay = Overlay::create (*this, heading, message, std::nullopt, "Locate...", "Ignore",
            [this, m] (bool accepted, const juce::String&, int)
            {
                overlay.reset();
                if (accepted)
                    locateMissing (m);
            });
    }

    void locateMissing (const KoniSynthProcessor::MissingFile& m)
    {
        if (m.kind == KoniSynthProcessor::MissingFile::Kind::fm1Firmware)
        {
            const auto start = m.file.getParentDirectory().isDirectory() ? m.file.getParentDirectory() : fm1FirmwareFolder();
            fileChooser = std::make_unique<juce::FileChooser> ("Locate FM-1 firmware: " + m.file.getFileName(), start, "*.fwsc");
            fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                [safe = SafePointer<KoniSynthEditor> (this)] (const juce::FileChooser& fc)
                {
                    if (safe != nullptr && fc.getResult() != juce::File())
                        safe->koni.chooseFm1 (fc.getResult());
                });
            return;
        }
        if (m.kind == KoniSynthProcessor::MissingFile::Kind::dx7Bank)
        {
            // Solo el banco: los parámetros de la voz ya vienen en el preset
            const auto start = m.file.getParentDirectory().isDirectory() ? m.file.getParentDirectory()
                                                                         : juce::File::getSpecialLocation (juce::File::userHomeDirectory);
            fileChooser = std::make_unique<juce::FileChooser> ("Locate DX7 bank: " + m.file.getFileName(), start, "*.syx");
            fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                [safe = SafePointer<KoniSynthEditor> (this)] (const juce::FileChooser& fc)
                {
                    if (safe == nullptr || fc.getResult() == juce::File())
                        return;
                    if (const auto error = safe->koni.loadDx7Bank (fc.getResult()); error.isNotEmpty())
                        safe->overlay = Overlay::create (*safe, "DX7 SysEx", error, std::nullopt, "OK", {},
                                                         [safe] (bool, const juce::String&, int) { if (safe != nullptr) safe->overlay.reset(); });
                });
            return;
        }
        if (m.kind == KoniSynthProcessor::MissingFile::Kind::cabIr)
        {
            chooseCabIr (m.file.getParentDirectory());
            return;
        }
        const auto isSample = KoniSynthProcessor::sampleWhichFor (m.kind) >= 0;
        const auto which = juce::jmax (0, KoniSynthProcessor::sampleWhichFor (m.kind));
        const auto table = m.kind == KoniSynthProcessor::MissingFile::Kind::osc2Wavetable ? KoniSynthProcessor::wtOsc2
                         : m.kind == KoniSynthProcessor::MissingFile::Kind::osc3Wavetable ? KoniSynthProcessor::wtOsc3 : KoniSynthProcessor::wtMain;
        const auto start = m.file.getParentDirectory().isDirectory() ? m.file.getParentDirectory()
                                                                     : juce::File::getSpecialLocation (juce::File::userHomeDirectory);
        fileChooser = std::make_unique<juce::FileChooser> (isSample ? "Locate sample: " + m.file.getFileName()
                                                                    : "Locate wavetable: " + m.file.getFileName(),
                                                           start, isSample ? SampleImport::fileFilter : "*.wav;*.aif;*.aiff;*.flac");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe = SafePointer<KoniSynthEditor> (this), isSample, which, table] (const juce::FileChooser& fc)
            {
                if (safe == nullptr || fc.getResult() == juce::File())
                    return;
                const auto error = isSample ? safe->koni.loadSample (fc.getResult(), {}, which) : safe->koni.loadWavetable (fc.getResult(), table);
                if (error.isNotEmpty())
                    safe->overlay = Overlay::create (*safe, isSample ? SampleIds::of (which).title : "Wavetable", error, std::nullopt, "OK", {},
                                                     [safe] (bool, const juce::String&, int) { if (safe != nullptr) safe->overlay.reset(); });
                safe->refreshSampleInfo();
            });
    }

    // IR de pantalla del usuario: la carga y elige "User IR"
    void chooseCabIr (juce::File start = {})
    {
        if (! start.isDirectory())
            start = juce::File::getSpecialLocation (juce::File::userHomeDirectory);
        fileChooser = std::make_unique<juce::FileChooser> ("Load cabinet impulse response", start, "*.wav;*.aif;*.aiff;*.flac");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe = SafePointer<KoniSynthEditor> (this)] (const juce::FileChooser& fc)
            {
                if (safe == nullptr || fc.getResult() == juce::File())
                    return;
                if (const auto error = safe->koni.loadCabIr (fc.getResult()); error.isNotEmpty())
                    safe->overlay = Overlay::create (*safe, "Cabinet IR", error, std::nullopt, "OK", {},
                                                     [safe] (bool, const juce::String&, int) { if (safe != nullptr) safe->overlay.reset(); });
                else if (auto* p = safe->koni.apvts.getParameter ("cabType"))
                {
                    p->beginChangeGesture();
                    p->setValueNotifyingHost (p->convertTo0to1 ((float) Amp::cabUserIr));
                    p->endChangeGesture();
                }
                safe->refreshCabIrInfo();
            });
    }

    // Nombre de la IR cargada en la cabecera de Amp (solo si hay una o ya se mostró: sin IR no ocupa sitio)
    void refreshCabIrInfo()
    {
        const auto text = koni.getCabIrInfo();
        if (text.isEmpty() && ! cabInfoShown)
            return;
        cabInfoShown = true;
        ampSection.setInfo (text.isEmpty() ? juce::String ("no IR") : "IR: " + text);
    }
    bool cabInfoShown = false;

    void refreshSampleInfo()
    {
        // Osc 2 / Osc 3: el nombre va dentro de su display (SampleWaveView::showInfo): la cabecera queda en dos columnas
        const auto text = koni.getSampleInfo();
        sampleSection.setInfo (text.isEmpty() ? juce::String ("(no sample)") : text);
    }

    // Maquetación en coordenadas lógicas (kWidth × kHeight). Synth: 5 filas; Theremin y VL-1: 4 (sin generación/forma).
    // Fila: secciones (nullptr = separador entre bloques no relacionados) y cadena de señal: flechas tras las secciones
    // chainStart .. chainStart + chain - 2 (índices de 'sections'), con rótulo opcional bajo la flecha
    struct RowSpec { float weight; std::vector<Section*> sections; int chain; int chainStart = 0; const char* arrowLabel = nullptr; };

    // Filas del grupo Engine: las del motor y, con ENGINE flotante o plegado (tira no fija), la tira SIGNAL como primera fila
    // (en el Synth ya la pone engineRowsOf, con la barra MOD)
    std::vector<RowSpec> engineRows()
    {
        auto r = engineRowsOf();
        if (engine != 0 && ! stripFixed())
            r.insert (r.begin(), RowSpec { 0.39f, { &signalStrip }, 0 });
        return r;
    }

    // Filas del grupo Engine según el motor (la de fuentes del Synth pesa 1,35: pestañas + controles)
    // Drum Machine con un kit que tiene panel propio (UI/DrumKitPanel.h: TR-808, CR-78, Mini Pops 7, TR-606, TR-909)
    bool drumKitPanelShown() const
    {
        return engine == 5 && DrumKitPanel::hasPanel ((int) koni.apvts.getRawParameterValue ("drumModel")->load());
    }

    std::vector<RowSpec> engineRowsOf()
    {
        if (drumKitPanelShown()) // un solo módulo con el panel del kit; los demás kits, las filas de siempre (case 5)
            return { { 1.0f, { &drumKitSection }, 0 } };
        switch (engine)
        {
            // Fuentes en dos filas: display de onda + pestañas A (Osc 1 / Wavetable / Sample / Math) y, debajo, Osc 2 / Osc 3 /
            // Noise + complejo, alineado bajo las pestañas de Osc 1 (alignComplex), con su panel PATCH.
            // Encima, la tira del recorrido de la señal (0,24: ~40 px). La fila del display, la más alta (1,85): con las perillas
            // de Osc 1 en dos filas, el display queda en ~2,5:1 en vez de ~3,5:1 con 1,5. Con ENGINE acoplado, la tira de señal y
            // las fuentes de la matriz van fijas sobre el scroll (synthBarsFixed, layoutContent); en su ventana flotante, como filas
            case 0:
            {
                const auto fixedBars = synthBarsFixed();
                std::vector<RowSpec> r;
                if (! stripFixed()) r.push_back ({ 0.39f, { &signalStrip }, 0 }); // tira SIGNAL (~64 px)
                if (! fixedBars) r.push_back ({ 0.21f, { &modBar }, 0 }); // barra MOD: fichas de las fuentes (~35 px)
                r.push_back ({ 1.85f, { &waveSection, sourceTabs.get() }, 0 });
                r.push_back ({ 1.35f, { osc2Tabs.get(), osc3Tabs.get(), &noiseSection, &complexSection }, 0 });
                r.push_back ({ 1.3f, { &filter, &satSection, &filterEnvSection, &ampEnvSection }, 0 }); // 1,3: el filtro, con display y 2 filas
                r.push_back ({ 1.0f, { &lfo, &lfo2Section, &lfoPatchSection, &controllerSection }, 0 }); // modulación y voz: solo en el Synth
                return r;
            }
            // Theremin: su panel con el pad y el LFO 1 (vibrato / trémolo) dentro (ThereminPanel)
            case 1:  return { { 1.0f, { &thereminSection }, 1 } };
            case 2:  return { { 1.0f, { &vl1Section }, 0 } };
            case 3:
            {
                std::vector<RowSpec> r;
                r.push_back ({ 1.0f, { &styloSection }, 1 }); // los tres modelos, en su panel (StylophonePanel), placas incluidas
                return r;
            }
            // Los dos modelos, en su panel (OmnichordPanel), ritmos incluidos; peso 2 (dos líneas): perillas, botones y letra grandes
            case 4:  return { { 2.0f, { &omniSection }, 1 } };
            case 5:  return { { 1.0f, { &drumSection, &drumPatternSection }, 1 } };
            case 6:  return { { 1.0f, { &fmSection }, 1 } }; // LFO y pantalla van dentro del panel del DX7
            case 7:  return { { 1.0f, { &chipSection }, 0 } };
            case 8:  return { { 1.0f, { &pvSection }, 0 } };
            case 10: return { { 1.0f, { &mdSection }, 0 } };
            case 11: return { { 1.0f, { &snesSection }, 0 } };
            case 12: return { { 1.0f, { &n64Section }, 0 } };
            case 13: return { { 1.0f, { &oplSection }, 0 } };
            case 14: return { { 1.0f, { &mt32Section }, 0 } };
            case 16: return { { 2.4f, { &fm1Section }, 1 } }; // la pantalla del aparato
            case 17: return { { 1.0f, { &mmSection }, 0 } };
            case 18: return { { 1.0f, { &ddspTabs }, 0 } };
            case 19: return { { 1.0f, { &aelitaSection }, 0 } };
            case 20: return { { 1.0f, { &alisaSection }, 0 } };
            case 21: return { { 1.0f, { &bassStationSection }, 0 } };
            case 15: return { { 1.0f, { &gusSection }, 0 } };
            default: return { { 1.0f, { &ansSection }, 1 } };
        }
    }

    // Bloques plegables bajo ENGINE, cada uno con su pestaña: se colocan de izquierda a derecha y bajan de línea solo si no
    // caben (60 px por unidad de peso de sección, 32 px por pestaña, 8 px entre bloques). Plegado, un bloque es una tira de
    // 26 px con su nombre; una línea con todos sus bloques plegados es una banda de 24 px con los nombres en horizontal.
    // Plegar bloques de líneas distintas puede juntarlos en menos líneas. Los de FX siguen el orden real de la cadena.
    struct Block
    {
        const char* name;
        const char* foldId;
        const char* tip;
        std::vector<Section*> sections;
        bool chain = false;              // flechas entre sus secciones
        const char* arrowLabel = nullptr;
        bool fx = false;                 // eslabón de la cadena de efectos: flecha desde el bloque FX anterior si es contiguo
    };
    std::vector<Block> blocks;

    void setupBlocks()
    {
        blocks = {
            { "COLOR", "foldColor", "Effects - color: crush, formant filter, tube and parametric equalizer.", { &crushSection, &formantSection, &tube, &eqSection }, true, nullptr, true },
            { "AMPLIFIER", "foldAmp", "Effects - tube amplifier and speaker cabinet (built-in or your impulse response, with Load IR...).", { &ampSection }, true, nullptr, true },
            // En el orden del procesado (case fxDynamics): transient y, con la llave (sidechain) justo antes, el compresor
            { "DYNAMICS", "foldDynamics", "Effects - dynamics: transient shaper, de-esser, then the compressor with its sidechain key.", { &transSection, &deessSection, &sidechainSection, &compSection }, true, nullptr, true },
            { "MOD FX", "foldModFx", "Effects - modulation: phaser, flanger and frequency shifter.", { &phaserSection, &flangerSection, &fshiftSection }, true, nullptr, true },
            { "ENSEMBLE", "foldEnsemble", "Effects - ensemble: chorus and Leslie.", { &chorusSection, &leslieSection }, true, nullptr, true },
            { "SPACE", "foldSpace", "Effects - space: echo (tape or BBD), plate reverb and spring reverb.", { &echo, &ambient, &springSection }, true, nullptr, true },
            // MEDIA FX: el soporte (cinta, vinilo...) graba la mezcla entera tras los 6 grupos y antes del Gain del máster
            // (KoniSynth.cpp): etapa fija, no se reordena con la cadena
            { "MEDIA FX", "foldMedia", "Effects - media: the whole mix recorded on tape, vinyl... after the effects chain and before the "
                                       "master. Its place is fixed.", { &mediaSection }, true, nullptr, true },
            { "OUTPUT", "foldOutput", "Output: master gain, mono, limiter and output meters.", { &master, &limiterSection, &meterSection }, true, nullptr, true } };
        // La entrada de audio (Input Gain, Monitor, medidores) y el Vocoder van en el Mixer (botón SIGNAL IN), no en el rack.
        // El arpegiador, el secuenciador, Chord Memory y las macros van en la zona PLAY del teclado (UI/PlayDock.h)

        // Plegados de la versión anterior (un grupo PLAY/MOD/IN y otro FX): se reparten entre sus bloques (el bloque PLAY ya no
        // existe: foldPlay y foldPlayFloat de estados anteriores se ignoran)
        auto& st = koni.apvts.state;
        const std::pair<const char*, std::vector<const char*>> legacy[] = {
            { "foldMod", { "foldLfo" } },
            { "foldFx", { "foldColor", "foldAmp", "foldDynamics", "foldModFx", "foldEnsemble", "foldSpace", "foldMedia", "foldOutput" } } };
        for (const auto& [old, ids] : legacy)
            if (st.hasProperty (old))
            {
                const auto v = (bool) st.getProperty (old);
                for (auto* id : ids)
                    if (! st.hasProperty (id)) st.setProperty (id, v, nullptr);
                st.removeProperty (old, nullptr);
            }
        // MEDIA FX salió de OUTPUT (1.1.0): hereda su plegado o ventana flotante
        for (const auto* id : { "foldOutput", "foldOutputFloat" })
        {
            const auto mediaId = juce::String (id).replace ("Output", "Media");
            if (st.hasProperty (id) && ! st.hasProperty (mediaId))
                st.setProperty (mediaId, st.getProperty (id), nullptr);
        }

        for (size_t b = 0; b < blocks.size(); ++b)
        {
            auto tab = std::make_unique<GroupTab> (blocks[b].name, [] {});
            const auto foldId = blocks[b].foldId;
            if (b < (size_t) KoniSynthProcessor::numFxGroups) // grupo de efectos: su lugar en la cadena se elige
            {
                const auto group = (int) b;
                tab->fxGroup = group;
                tab->onFxDrop = [this] (int from, int to) { dropFx (from, to); };
                attachModeTab (*tab, [this, foldId] { return dockMode (foldId); }, [this, foldId] (int m) { setDockMode (foldId, m); },
                    [this, group, b] (juce::PopupMenu& m)
                    {
                        const auto order = koni.getFxOrder();
                        const auto at = (int) (std::find (order.begin(), order.end(), group) - order.begin());
                        m.addSeparator();
                        m.addItem (100, "Move earlier in the chain", at > 0);
                        m.addItem (101, "Move later in the chain", at < KoniSynthProcessor::numFxGroups - 1);
                        m.addItem (102, "Reset chain order", order != std::array<int, 6> { 0, 1, 2, 3, 4, 5 });
                        addBlockResetItem (m, b);
                    },
                    [this, group, b] (int id)
                    {
                        if (id == 103) resetParamsToReference (koni.apvts, blockResetIds (b));
                        else if (id == 102) setFxOrder ({ 0, 1, 2, 3, 4, 5 });
                        else moveFx (group, id == 100 ? -1 : 1);
                    });
                tab->setTooltip (juce::String (blocks[b].tip) + " Click to fold or unfold; right-click: docked, folded or floating window, "
                                 "its place in the chain and reset (to the loaded preset, or to defaults without one). Drag it onto another effects block to change the order of the chain.");
            }
            else
            {
                attachModeTab (*tab, [this, foldId] { return dockMode (foldId); }, [this, foldId] (int m) { setDockMode (foldId, m); },
                               [this, b] (juce::PopupMenu& m) { addBlockResetItem (m, b); },
                               [this, b] (int id) { if (id == 103) resetParamsToReference (koni.apvts, blockResetIds (b)); });
                tab->setTooltip (juce::String (blocks[b].tip) + " Click to fold or unfold; right-click: docked, folded or floating window, "
                                 "and reset (to the loaded preset, or to defaults without one).");
            }
            rows.addAndMakeVisible (*tab);
            blockTabs.push_back (std::move (tab));
        }
        bpmTab = std::make_unique<GroupTab> ("BPM", [] {});
        attachDockTab (*bpmTab, bpmFoldId);
        bpmTab->setTooltip ("Tempo LED. Click to fold or unfold; right-click: docked, folded or floating window.");
        content.addAndMakeVisible (*bpmTab);
    }

    // Reset de un bloque desde su pestaña (al preset cargado o, sin él, a los valores por defecto): los parámetros de todas
    // sus secciones y de sus diálogos (id 103 del menú)
    juce::StringArray blockResetIds (size_t b) const
    {
        juce::StringArray ids;
        for (const auto* section : blocks[b].sections)
            for (const auto& id : section->resetIds())
                ids.addIfNotAlreadyThere (id);
        return ids;
    }
    void addBlockResetItem (juce::PopupMenu& m, size_t b)
    {
        const auto off = paramsOffReference (koni.apvts, blockResetIds (b));
        m.addSeparator();
        m.addItem (103, groupResetText (koni.apvts, blocks[b].name, off), off > 0);
    }

    bool blockFolded (size_t b) const { return (bool) koni.apvts.state.getProperty (blocks[b].foldId, false); }
    // Flotante: sus secciones viven en una ventana propia; en el panel cuenta como plegado (tira de 26 px)
    static juce::Identifier floatId (const char* foldId) { return juce::String (foldId) + "Float"; }
    bool blockFloating (size_t b) const { return (bool) koni.apvts.state.getProperty (floatId (blocks[b].foldId), false); }
    bool blockCollapsed (size_t b) const { return blockFolded (b) || blockFloating (b); }

    // Modo de un elemento desacoplable (bloque o LED de BPM): 0 acoplado, 1 plegado, 2 ventana flotante
    void setDockMode (const char* foldId, int mode)
    {
        auto& st = koni.apvts.state;
        st.setProperty (foldId, mode == 1, nullptr);
        st.setProperty (floatId (foldId), mode == 2, nullptr);
        updateMode();
    }

    int dockMode (const char* foldId) const
    {
        const auto& st = koni.apvts.state;
        return (bool) st.getProperty (floatId (foldId), false) ? 2 : (bool) st.getProperty (foldId, false) ? 1 : 0;
    }

    // Comportamiento común de todas las pestañas (DISPLAY, BPM, ENGINE, bloques, PAD, KEYS): clic = plegar / desplegar
    // (flotante: vuelve al panel); clic derecho = Docked / Folded / Floating window. get/set: modo 0/1/2 del elemento
    template <typename Tab> // GroupTab se declara más abajo en la clase
    // extraItems / extraPicked: opciones propias tras las de acoplado (ids desde 100)
    void attachModeTab (Tab& tab, std::function<int()> get, std::function<void (int)> set,
                        std::function<void (juce::PopupMenu&)> extraItems = {}, std::function<void (int)> extraPicked = {})
    {
        tab.onClick = [get, set] { set (get() == 0 ? 1 : 0); };
        tab.onRightClick = [this, get, set, extraItems, extraPicked, t = &tab]
        {
            juce::PopupMenu m;
            const auto mode = get();
            m.addItem (1, "Docked", true, mode == 0);
            m.addItem (2, "Folded", true, mode == 1);
            m.addItem (3, "Floating window", true, mode == 2);
            if (extraItems) extraItems (m);
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (t),
                             [safe = SafePointer<KoniSynthEditor> (this), set, extraPicked] (int id)
                             {
                                 if (safe == nullptr || id <= 0) return;
                                 if (id >= 100) { if (extraPicked) extraPicked (id); }
                                 else set (id - 1);
                             });
        };
    }

    // Orden de la cadena de efectos (KoniSynthProcessor::setFxOrder): los bloques COLOR..SPACE se recolocan en ese orden
    void setFxOrder (const std::array<int, 6>& order)
    {
        koni.setFxOrder (order);
        resized();
    }
    // Arrastre de un bloque sobre otro: 'from' pasa al lugar de 'to' y los de en medio se corren un puesto
    void dropFx (int from, int to)
    {
        auto order = koni.getFxOrder();
        std::vector<int> v (order.begin(), order.end());
        const auto src = std::find (v.begin(), v.end(), from) - v.begin(), dst = std::find (v.begin(), v.end(), to) - v.begin();
        if (src == dst || src >= (std::ptrdiff_t) v.size() || dst >= (std::ptrdiff_t) v.size())
            return;
        v.erase (v.begin() + src);
        v.insert (v.begin() + dst, from);
        std::copy (v.begin(), v.end(), order.begin());
        setFxOrder (order);
    }
    void moveFx (int group, int delta)
    {
        auto order = koni.getFxOrder();
        const auto at = (int) (std::find (order.begin(), order.end(), group) - order.begin());
        const auto to = at + delta;
        if (to < 0 || to >= KoniSynthProcessor::numFxGroups)
            return;
        std::swap (order[(size_t) at], order[(size_t) to]);
        setFxOrder (order);
    }
    // Orden en pantalla de los bloques, el de la señal: los grupos de efectos en el de la cadena (bloque g = grupo g), MEDIA FX
    // y OUTPUT
    static constexpr size_t mediaBlock = (size_t) KoniSynthProcessor::numFxGroups, outputBlock = mediaBlock + 1;
    std::vector<size_t> blockOrder() const
    {
        std::vector<size_t> out;
        for (const auto g : koni.getFxOrder()) out.push_back ((size_t) g);
        out.push_back (mediaBlock);
        out.push_back (outputBlock);
        return out;
    }

    template <typename Tab>
    void attachDockTab (Tab& tab, const char* foldId)
    {
        attachModeTab (tab, [this, foldId] { return dockMode (foldId); }, [this, foldId] (int m) { setDockMode (foldId, m); });
    }

    static constexpr const char* displayFoldId = "foldDisplay";
    static constexpr const char* engineFoldId = "foldEngine";
    bool engineCollapsed() const { return dockMode (engineFoldId) != 0; }
    // ENGINE acoplado o flotante: la tira SIGNAL (todos los motores) queda fija en la ventana principal, sobre el área con
    // scroll (flotante: no va a la ventana del motor). Plegado: es una fila del motor y no se ve
    bool stripFixed() const { return dockMode (engineFoldId) != 1; }
    // Wave fijado a la izquierda del rack (botón Pin de su cabecera): solo con el Synth y ENGINE acoplado
    bool wavePinned() const { return engine == 0 && dockMode (engineFoldId) == 0 && (bool) koni.apvts.state.getProperty ("wavePinned", false); }
    // Barra MOD del Synth: fija en la principal con ENGINE acoplado; flotante, va arriba de la ventana del motor (alto fijo)
    bool synthBarsFixed() const { return engine == 0 && dockMode (engineFoldId) == 0; }

    // Mando del parámetro id (el que lleva su ParamMenu, paramIdTag) dentro de c, fuera de la tira SIGNAL; solo los visibles
    juce::Component* findParamControl (juce::Component& c, const juce::String& id)
    {
        if (&c == &signalStrip || ! c.isVisible())
            return nullptr;
        if (const auto* v = c.getProperties().getVarPointer (paramIdTag); v != nullptr && v->toString() == id)
            return &c;
        for (auto* child : c.getChildren())
            if (auto* f = findParamControl (*child, id))
                return f;
        return nullptr;
    }

    // Ídem en el rack; si está en otra pestaña del DDSP, antes la abre
    juce::Component* revealParamControl (const juce::String& id)
    {
        ddspTabs.reveal (id);
        return findParamControl (rows, id);
    }

    // IDs de los mandos visibles de c (en su orden), sin la tira SIGNAL
    void visibleParamIds (juce::Component& c, juce::StringArray& ids)
    {
        if (&c == &signalStrip || ! c.isVisible())
            return;
        if (const auto* v = c.getProperties().getVarPointer (paramIdTag))
            ids.addIfNotAlreadyThere (v->toString());
        for (auto* child : c.getChildren())
            visibleParamIds (*child, ids);
    }

    // Etiqueta de una ficha de la tira SIGNAL: sus controles en una ventana anclada a la ficha (CallOutBox), con los mismos
    // parámetros que el panel. Sin lista propia (operadores), los de la sección que contiene el mando de anchor (en el
    // panel o en la ventana de ENGINE). Se cierra al pulsar fuera; no cambia el panel (salvo la
    // pestaña del DDSP, si el mando está en otra) ni el scroll
    void showStripControls (const juce::String& heading, const juce::String& anchor, juce::StringArray ids, juce::Rectangle<int> area)
    {
        if (ids.isEmpty() && anchor.isNotEmpty())
        {
            auto* c = revealParamControl (anchor);
            if (c == nullptr && engineWindow != nullptr)
                c = findParamControl (*engineWindow, anchor);
            while (c != nullptr && dynamic_cast<Section*> (c) == nullptr)
                c = c->getParentComponent();
            if (c != nullptr)
                visibleParamIds (*c, ids);
        }
        if (ids.isEmpty())
            return;
        auto* parent = content.isParentOf (&signalStrip) ? static_cast<juce::Component*> (&content) : signalStrip.getTopLevelComponent();
        if (parent == nullptr)
            return;
        juce::CallOutBox::launchAsynchronously (std::make_unique<StripControls> (koni.apvts, heading, ids), parent->getLocalArea (&signalStrip, area), parent);
    }


    // Ventana flotante de componentes del editor (secciones de un bloque, LED de BPM): los reparte en horizontal según su
    // peso; redimensionable y siempre encima. Al cerrar, el elemento vuelve al panel. Los componentes no son suyos: al
    // acoplar, el editor los devuelve a 'content' antes de destruir la ventana
    struct FloatHolder : juce::Component
    {
        std::vector<std::vector<std::pair<juce::Component*, float>>> rows; // en cada fila, ancho por peso
        std::vector<float> rowWeights; // alto de cada fila por peso (los de engineRows); vacío = filas del mismo alto
        juce::Component* overlay = nullptr; // diálogo abierto encima (ocupa todo)
        std::function<void()> afterLayout;   // ajuste tras repartir las filas (ENGINE del Synth: alignComplex)
        void paint (juce::Graphics& g) override { Skin::paintBackground (g, getLocalBounds(), juce::Colour (0xff22272e)); }
        juce::Point<int> design; // tamaño con el que nació la ventana: el contenido conserva esa proporción
        void resized() override
        {
            if (overlay != nullptr)
                overlay->setBounds (getLocalBounds()); // los diálogos ocupan la ventana entera, a su tamaño
            auto area = getLocalBounds().reduced (6);
            // Proporción fija: el contenido se escala hasta tocar el ancho o el alto y se centra; el resto queda de fondo
            // (estirar un panel en una sola dirección lo deforma)
            if (design.x > 12 && design.y > 12 && ! area.isEmpty())
            {
                const auto dw = (float) (design.x - 12), dh = (float) (design.y - 12);
                const auto s = juce::jmin ((float) area.getWidth() / dw, (float) area.getHeight() / dh);
                area = area.withSizeKeepingCentre (juce::roundToInt (dw * s), juce::roundToInt (dh * s));
            }
            const auto weighted = rowWeights.size() == rows.size();
            float totalWeight = 0.0f;
            for (size_t i = 0; i < rows.size(); ++i) totalWeight += weighted ? rowWeights[i] : 1.0f;
            const auto unitH = (float) area.getHeight() / juce::jmax (0.001f, totalWeight);
            for (size_t row = 0; row < rows.size(); ++row)
            {
                auto& items = rows[row];
                auto r = area.removeFromTop (juce::roundToInt (unitH * (weighted ? rowWeights[row] : 1.0f)));
                float total = 0.0f;
                for (auto& it : items) total += it.second;
                const auto unit = (float) r.getWidth() / juce::jmax (0.001f, total);
                for (auto& it : items)
                    it.first->setBounds (r.removeFromLeft (juce::roundToInt (unit * it.second)).reduced (items.size() > 1 ? 4 : 0, 2));
            }
            if (afterLayout)
                afterLayout();
        }
    };

    struct FloatWindow : PinnableWindow
    {
        FloatWindow (const juce::String& name, std::vector<std::pair<juce::Component*, float>> items, int w, int h,
                     juce::LookAndFeel& laf, std::function<void()> onClose)
            : FloatWindow (name, std::vector<std::vector<std::pair<juce::Component*, float>>> { std::move (items) }, w, h, laf, std::move (onClose)) {}

        FloatWindow (const juce::String& name, std::vector<std::vector<std::pair<juce::Component*, float>>> rows, int w, int h,
                     juce::LookAndFeel& laf, std::function<void()> onClose, std::vector<float> rowWeights = {})
            : PinnableWindow (name, Skin::c (0xff1b1f24), juce::DocumentWindow::closeButton), closed (std::move (onClose))
        {
            auto* holder = new FloatHolder();
            holder->setLookAndFeel (&laf); // fuera del editor no hereda su LookAndFeel
            holder->rows = std::move (rows);
            holder->rowWeights = std::move (rowWeights);
            for (auto& row : holder->rows)
                for (auto& it : row)
                    holder->addAndMakeVisible (it.first);
            holder->design = { w, h };
            holder->setSize (w, h);
            setContentOwned (holder, true);
            setResizable (true, true);
            setResizeLimits (160, 60, 3000, 1200);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }
        ~FloatWindow() override
        {
            if (auto* c = getContentComponent())
                c->setLookAndFeel (nullptr);
        }
        void closeButtonPressed() override { if (closed) closed(); }

        // Diálogo dentro de la ventana: el contenido crece a su tamaño (+24 px) y vuelve al anterior al cerrar
        void showPanel (std::unique_ptr<juce::Component> d, int w, int h)
        {
            auto* holder = dynamic_cast<FloatHolder*> (getContentComponent());
            if (holder == nullptr)
                return;
            if (dialog == nullptr)
                savedSize = { holder->getWidth(), holder->getHeight() };
            dialog = std::move (d);
            holder->overlay = dialog.get();
            holder->addAndMakeVisible (*dialog);
            setContentComponentSize (juce::jmax (w + 24, savedSize.x), juce::jmax (h + 24, savedSize.y));
            dialog->setBounds (holder->getLocalBounds());
            dialog->grabKeyboardFocus();
        }

        void closePanel()
        {
            if (auto* holder = dynamic_cast<FloatHolder*> (getContentComponent()))
                holder->overlay = nullptr;
            dialog.reset();
            if (savedSize.x > 0)
                setContentComponentSize (savedSize.x, savedSize.y);
        }

        // Ajuste tras cada reparto de filas (y ahora mismo)
        void setAfterLayout (std::function<void()> f)
        {
            if (auto* holder = dynamic_cast<FloatHolder*> (getContentComponent()))
            {
                holder->afterLayout = std::move (f);
                holder->resized();
            }
        }

        std::function<void()> closed;
        std::unique_ptr<juce::Component> dialog;
        juce::Point<int> savedSize;
    };

    FloatWindow* floatWindowUnderMouse() const
    {
        auto* c = juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse();
        if (c == nullptr)
            return nullptr;
        for (auto& w : blockWindows)
            if (w != nullptr && w->isParentOf (c)) return w.get();
        if (engineWindow != nullptr && engineWindow->isParentOf (c)) return engineWindow.get();
        return bpmWindow != nullptr && bpmWindow->isParentOf (c) ? bpmWindow.get() : nullptr;
    }

    // Crea o cierra las ventanas según el estado (constructor, cambios de modo, estado restaurado)
    void syncFloats()
    {
        blockWindows.resize (blocks.size());
        for (size_t b = 0; b < blocks.size(); ++b)
        {
            const auto want = blockFloating (b);
            if (want && blockWindows[b] == nullptr)
            {
                std::vector<std::pair<juce::Component*, float>> items;
                float units = 0.0f;
                int dockedW = 0, dockedH = 0; // tamaño del bloque en la ventana principal (si estaba a la vista)
                for (auto* sec : blocks[b].sections)
                {
                    items.push_back ({ sec, sec->layoutWeight() });
                    units += sec->layoutWeight();
                    dockedW += sec->getWidth() + (blocks[b].sections.size() > 1 ? 8 : 0);
                    dockedH = juce::jmax (dockedH, sec->getHeight() + 4);
                    sec->setVisible (true);
                }
                // Nace con la proporción que tenía acoplado (tope 1600 x 900); sin medida, la de siempre (72 px por unidad x 150)
                auto w = juce::roundToInt (units * 72.0f) + 12, h = 150;
                if (dockedW > 40 && dockedH > 40)
                {
                    const auto s = juce::jmin (1.0, 1588.0 / dockedW, 888.0 / dockedH);
                    w = juce::roundToInt (dockedW * s) + 12;
                    h = juce::roundToInt (dockedH * s) + 12;
                }
                blockWindows[b] = std::make_unique<FloatWindow> ("KoniSynth " + juce::String (blocks[b].name), std::move (items),
                                                                 w, h, lookAndFeel,
                                                                 [this, id = blocks[b].foldId] { closeFloat (id); });
                blockWindows[b]->addKeyListener (&numpadKeys);
            }
            else if (! want && blockWindows[b] != nullptr)
            {
                for (auto* sec : blocks[b].sections) rows.addChildComponent (sec);
                blockWindows[b].reset();
            }
        }
        // DISPLAY flotante = la ventana del visualizador (también la abre el clic derecho en el display)
        const auto wantDisplay = dockMode (displayFoldId) == 2;
        if (wantDisplay && displayWindow == nullptr)
            displayWindow = std::make_unique<VisualizerWindow> (koni, scope.getMode(), scope.getStyle(), scope.getBezel(), [this] { closeFloat (displayFoldId); });
        else if (! wantDisplay && displayWindow != nullptr)
            displayWindow.reset();

        // ENGINE flotante: sus filas (las del motor actual) en una ventana; si cambian (otro motor, modelo Gen X-2, OPLL), se
        // rehace conservando la posición
        std::vector<Section*> engineSecs;
        const auto rowsNow = engineRows();
        for (const auto& row : rowsNow)
            for (auto* sec : row.sections) if (sec != nullptr) engineSecs.push_back (sec);
        const auto wantEngine = dockMode (engineFoldId) == 2;
        if (engineWindow != nullptr && (! wantEngine || engineSecs != engineWindowSecs))
        {
            engineWindowPos = engineWindow->getPosition();
            for (auto* sec : engineWindowSecs) rows.addChildComponent (sec);
            engineWindow.reset();
            engineWindowSecs.clear();
        }
        if (wantEngine && engineWindow == nullptr)
        {
            for (auto* sec : engineSecs)
                if (sec != &modBar) // la barra MOD la cuelga layoutEngineFloat encima del rack
                    engineFloatRows.addChildComponent (sec);
            // Nace con el tamaño del rack de la principal (más la barra MOD del Synth); tope 1600 px de ancho
            const auto w = juce::jlimit (480, 1600, rowsView.getWidth() > 0 ? rowsView.getWidth() : 1400);
            const auto h = juce::jlimit (300, 1000, (rowsView.getHeight() > 0 ? rowsView.getHeight() : 520) + (engine == 0 ? 38 : 0));
            engineWindow = std::make_unique<FloatWindow> ("KoniSynth ENGINE", std::vector<std::pair<juce::Component*, float>> { { &engineFloatBody, 1.0f } },
                                                          w, h, lookAndFeel, [this] { closeFloat (engineFoldId); });
            engineWindow->addKeyListener (&numpadKeys);
            if (engineWindowPos.x != 0 || engineWindowPos.y != 0)
                engineWindow->setTopLeftPosition (engineWindowPos);
            engineWindowSecs = engineSecs;
            layoutEngineFloat();
        }

        const auto wantBpm = dockMode (bpmFoldId) == 2;
        if (wantBpm && bpmWindow == nullptr)
        {
            bpmDisplay.setVisible (true);
            bpmWindow = std::make_unique<FloatWindow> ("KoniSynth BPM", std::vector<std::pair<juce::Component*, float>> { { &bpmDisplay, 1.0f } },
                                                       260, 100, lookAndFeel, [this] { closeFloat (bpmFoldId); });
        }
        else if (! wantBpm && bpmWindow != nullptr)
        {
            content.addChildComponent (bpmDisplay);
            bpmWindow.reset();
        }
    }

    // Cierre de una ventana flotante: vuelve acoplado (asíncrono: no destruir la ventana dentro de su propio callback)
    void closeFloat (const char* foldId)
    {
        juce::MessageManager::callAsync ([safe = SafePointer<KoniSynthEditor> (this), foldId] { if (safe != nullptr) safe->setDockMode (foldId, 0); });
    }

    static constexpr const char* bpmFoldId = "foldBpm";

    // Coloca los bloques abiertos en 'area' (incluye la columna de pestañas), una línea de alto unitHeight cada una. Los
    // plegados o flotantes no ocupan sitio aquí: su pestaña va a la barra inferior (layoutStatusBar)
    int chainPosition (size_t block) const
    {
        const auto order = blockOrder();
        return (int) (std::find (order.begin(), order.end(), block) - order.begin());
    }

    void layoutBlocks (juce::Rectangle<int> area, int unitHeight)
    {
        for (size_t b = 0; b < blocks.size(); ++b)
            if (blockCollapsed (b) && ! blockFloating (b))
                for (auto* sec : blocks[b].sections) sec->setVisible (false);

        for (const auto& line : blockLines (area.getWidth()))
        {
            const auto row = area.removeFromTop (unitHeight);
            float units = 0.0f;
            int fixedPx = 0;
            for (size_t i = 0; i < line.size(); ++i)
            {
                fixedPx += tabStrip + 6 + (i > 0 ? blockGap : 0);
                for (auto* sec : blocks[line[i]].sections) units += sec->layoutWeight();
            }
            const auto unit = units > 0.0f ? (float) (row.getWidth() - fixedPx) / units : 0.0f;
            const auto cellsRow = row.reduced (0, 3);
            int x = row.getX();
            for (size_t i = 0; i < line.size(); ++i)
            {
                const auto b = line[i];
                if (i > 0)
                {
                    // Flecha de la cadena de efectos entre bloques FX consecutivos de la cadena (con uno plegado en medio
                    // no se dibuja: el audio pasa por él y la flecha no debe saltárselo)
                    if (blocks[b].fx && blocks[line[i - 1]].fx && chainPosition (line[i - 1]) + 1 == chainPosition (b))
                        rows.arrows.push_back ({ (float) x + blockGap * 0.5f, (float) cellsRow.getY() + 24.0f });
                    x += blockGap;
                }
                reparent (rows, *blockTabs[b]);
                blockTabs[b]->setFolded (false);
                blockTabs[b]->setFloating (false);
                blockTabs[b]->setBounds (juce::Rectangle<int> (x, cellsRow.getY(), tabStrip, cellsRow.getHeight()));
                x += tabStrip + 6;
                const auto& secs = blocks[b].sections;
                for (size_t k = 0; k < secs.size(); ++k)
                {
                    const auto w = juce::roundToInt (unit * secs[k]->layoutWeight());
                    const juce::Rectangle<int> cell (x, cellsRow.getY(), w, cellsRow.getHeight());
                    secs[k]->setVisible (true);
                    secs[k]->setBounds (cell.reduced (7, 0));
                    x += w;
                    if (blocks[b].chain && k + 1 < secs.size())
                    {
                        const juce::Point<float> at ((float) cell.getRight(), (float) cell.getY() + 24.0f);
                        rows.arrows.push_back (at);
                        if (blocks[b].arrowLabel != nullptr)
                            rows.arrowLabels.push_back ({ at, blocks[b].arrowLabel });
                    }
                }
            }
        }
    }

    // Reparto en líneas de los bloques abiertos, en su orden: pestaña + 6 + 60 px por unidad de peso; baja de línea si no cabe
    // y también al pasar de la cadena de efectos a los demás bloques (IN, MACROS: siempre en línea aparte, debajo)
    std::vector<std::vector<size_t>> blockLines (int width) const
    {
        std::vector<std::vector<size_t>> lines;
        int used = 0;
        bool prevFx = false;
        for (const auto b : blockOrder())
        {
            if (blockCollapsed (b))
                continue;
            float units = 0.0f;
            for (auto* sec : blocks[b].sections) units += sec->layoutWeight();
            const auto own = tabStrip + 6 + juce::roundToInt (units * 60.0f);
            const auto leavesChain = prevFx && ! blocks[b].fx;
            prevFx = blocks[b].fx;
            if (lines.empty() || leavesChain || used + blockGap + own > width)
            {
                lines.emplace_back();
                used = own;
            }
            else
                used += blockGap + own;
            lines.back().push_back (b);
        }
        return lines;
    }

    // Barra inferior: las pestañas de todo lo plegado o flotante (DISPLAY, BPM, ENGINE, bloques, PAD, KEYS), en horizontal,
    // en ese orden y una detrás de otra; si no caben, siguen en otra línea. Ancho de cada una: su texto + 40 px, mínimo
    // 110. Con el display plegado, PANIC y el LED de BPM (si está acoplado) van al extremo derecho de la primera línea.
    // Devuelve el alto usado (0 si no hay nada)
    int layoutStatusBar (juce::Rectangle<int> area, bool measureOnly)
    {
        struct Chip { GroupTab* tab; bool floating; };
        std::vector<Chip> chips;
        const auto displayFolded = dockMode (displayFoldId) != 0;
        const auto bpmMode = dockMode (bpmFoldId);
        if (displayFolded) chips.push_back ({ displayTab.get(), dockMode (displayFoldId) == 2 });
        if (bpmMode != 0) chips.push_back ({ bpmTab.get(), bpmMode == 2 });
        if (engineCollapsed()) chips.push_back ({ groupTabs[0].get(), dockMode (engineFoldId) == 2 });
        for (const auto b : blockOrder())
            if (blockCollapsed (b)) chips.push_back ({ blockTabs[b].get(), blockFloating (b) });
        if (keyboardMode() != 0) chips.push_back ({ groupTabs[3].get(), keyboardMode() == 2 });

        const auto rightPx = displayFolded ? transportCompactW + 8 + 70 + 8 + (bpmMode == 0 ? tabStrip + 4 + 110 + 8 : 0) : 0;
        if (chips.empty() && rightPx == 0)
            return 0;
        constexpr int lineH = 24, lineGap = 4, chipGap = 6;
        const juce::Font font (juce::FontOptions (12.0f, juce::Font::bold));
        int lines = 1, x = 0;
        std::vector<juce::Rectangle<int>> places;
        for (auto& c : chips)
        {
            const auto w = juce::jmax (110, juce::roundToInt (juce::GlyphArrangement::getStringWidth (font, c.tab->getButtonText())) + 40);
            const auto avail = area.getWidth() - (lines == 1 ? rightPx : 0);
            if (x > 0 && x + w > avail) { ++lines; x = 0; }
            places.push_back ({ area.getX() + x, area.getY() + (lines - 1) * (lineH + lineGap), w, lineH });
            x += w + chipGap;
        }
        const auto height = lines * lineH + (lines - 1) * lineGap;
        if (measureOnly)
            return height;
        for (size_t i = 0; i < chips.size(); ++i)
        {
            reparent (content, *chips[i].tab); // ENGINE y bloques viven en 'rows' mientras están acoplados
            chips[i].tab->setFolded (true);
            chips[i].tab->setFloating (chips[i].floating);
            chips[i].tab->setVisible (true);
            chips[i].tab->setBounds (places[i]);
        }
        if (displayFolded)
        {
            auto right = juce::Rectangle<int> (area.getRight() - rightPx, area.getY(), rightPx, lineH);
            right.removeFromLeft (8);
            if (bpmMode == 0)
            {
                bpmTab->setFolded (false);
                bpmTab->setFloating (false);
                bpmTab->setBounds (right.removeFromLeft (tabStrip));
                right.removeFromLeft (4);
                bpmDisplay.setVisible (true);
                bpmDisplay.setBounds (right.removeFromLeft (110));
                right.removeFromLeft (8);
            }
            transportPanel.setBounds (right.removeFromLeft (transportCompactW));
            right.removeFromLeft (8);
            panicButton.setBounds (right);
        }
        return height;
    }

    static constexpr int tabStrip = 26, blockGap = 8, transportCompactW = 210;

    // Mueve una pestaña al contenedor que corresponde a su estado (solo si cambia: re-emparentar repinta)
    static void reparent (juce::Component& parent, juce::Component& c)
    {
        if (c.getParentComponent() != &parent)
            parent.addAndMakeVisible (c);
    }

    // Grupos plegables (propiedades del estado del plugin): 0 Engine; 3 Keys = modo del teclado
    bool folded (int group) const
    {
        static const char* ids[5] = { "foldEngine", "foldMod", "foldFx", "", "foldMacros" };
        return (bool) koni.apvts.state.getProperty (ids[group], false);
    }

    void toggleGroup (int group)
    {
        if (group == 3) { setKeyboardMode (keyboardMode() == 0 ? 1 : 0); return; }
        static const char* ids[5] = { "foldEngine", "foldMod", "foldFx", "", "foldMacros" };
        koni.apvts.state.setProperty (ids[group], ! folded (group), nullptr);
        updateMode();
    }

    // Maquetación en coordenadas lógicas (kWidth × kHeight): barra superior, osciloscopio, columna de pestañas de grupo a
    // la izquierda y los grupos Engine / Mod / FX / Keys. Un grupo plegado queda en una banda de 24 px; el alto libre se
    // reparte entre las filas abiertas según su peso
    void layoutContent()
    {
        syncFloats();
        content.arrows.clear();
        content.arrowLabels.clear();
        content.dividers.clear();
        rows.arrows.clear();
        rows.arrowLabels.clear();
        rows.dividers.clear();
        auto r = content.getLocalBounds().reduced (10);
        auto top = r.removeFromTop (30);
        title.setBounds (top.removeFromLeft (112));
        version.setBounds (top.removeFromLeft (72).withTrimmedBottom (6));
       #if JUCE_INTEL
        avxButton.setBounds (top.removeFromLeft (70));
       #endif
        mcpButton.setBounds (top.removeFromLeft (64));
        top.removeFromLeft (20); // hueco de 20 px ante el motor
        // Orden del flujo: entrada MIDI -> motor | edición (deshacer) | presets; 15 px entre grupos
        midiButton.setBounds (top.removeFromLeft (34).withTrimmedRight (4));
        engineCombo.setBounds (top.removeFromLeft (290)); // los nombres largos (marca, modelo y año), con holgura
        top.removeFromLeft (15);
        undoButton.setBounds (top.removeFromLeft (34).withTrimmedRight (4));
        redoButton.setBounds (top.removeFromLeft (30));
        top.removeFromLeft (15);
        presetBar.setBounds (top.removeFromLeft (juce::jmin (top.getWidth(), PresetBar::preferredWidth()))); // a la derecha queda espacio libre
        r.removeFromTop (8);
        auto tabColumn = r.removeFromLeft (26);
        r.removeFromLeft (6);
        const auto full = [&tabColumn] (juce::Rectangle<int> band) { return band.withLeft (tabColumn.getX()); }; // ancho con la columna

        // Barra inferior con todo lo plegado o flotante (layoutStatusBar)
        if (const auto barH = layoutStatusBar (full (r), true); barH > 0)
        {
            layoutStatusBar (full (r.removeFromBottom (barH)), false);
            r.removeFromBottom (8);
        }

        const auto displayFolded = dockMode (displayFoldId) != 0; // plegado o en su ventana
        scope.setVisible (! displayFolded);
        if (! displayFolded)
        {
            // DISPLAY: visualizador, PANIC y LED de tempo con su pestaña (BPM: plegarlo o sacarlo a una ventana)
            auto scopeRow = r.removeFromTop (100); // 100 px: 4 filas de anunciadores legibles a la izquierda del display (80 antes)
            displayTab->setFolded (false);
            displayTab->setFloating (false);
            displayTab->setBounds (tabColumn.withY (scopeRow.getY()).withHeight (scopeRow.getHeight()));
            // Grupo a la derecha, de izquierda a derecha: BPM (con su pestaña), REC / STOP / PLAY y PANIC (mismo orden que
            // en la barra inferior con el display plegado)
            panicButton.setBounds (scopeRow.removeFromRight (96));
            scopeRow.removeFromRight (8);
            transportPanel.setBounds (scopeRow.removeFromRight (170));
            const auto bpmMode = dockMode (bpmFoldId);
            if (bpmMode == 0)
            {
                scopeRow.removeFromRight (8);
                bpmDisplay.setVisible (true);
                bpmDisplay.setBounds (scopeRow.removeFromRight (220));
                scopeRow.removeFromRight (4);
                bpmTab->setFolded (false);
                bpmTab->setFloating (false);
                bpmTab->setBounds (scopeRow.removeFromRight (tabStrip));
            }
            else if (bpmMode == 1)
                bpmDisplay.setVisible (false);
            scopeRow.removeFromRight (12); // separación algo mayor: el osciloscopio no es parte del grupo
            scope.setBounds (scopeRow);
            r.removeFromTop (8);
        }
        else if (dockMode (bpmFoldId) == 1)
            bpmDisplay.setVisible (false);

        // Keys: teclado acoplado (100 px) con su pie (Transpose y escala, 30 px) debajo; el pie va siempre con el teclado:
        // plegado, se pliega con él; flotante, va en su ventana (KeyboardWindow). Su pestaña, en la barra. A la izquierda del
        // teclado, las baldosas de PLAY y las ruedas de pitch y mod (394 px, UI/PlayDock.h); a su derecha, la de MACROS (83 px).
        // Siguen al teclado en los tres modos
        const auto mode = keyboardMode();
        groupTabs[3]->setVisible (true);
        scaleBar.setVisible (mode == 0);
        playDock.setAvailable (mode != 1);
        juce::Rectangle<int> keysBand; // banda del teclado acoplado (vacía si no): la capa de PLAY se ancla encima
        if (mode == 0)
        {
            scaleBar.setBounds (r.removeFromBottom (30));
            r.removeFromBottom (6);
            auto band = r.removeFromBottom (100);
            keysBand = band;
            groupTabs[3]->setFolded (false);
            groupTabs[3]->setFloating (false);
            groupTabs[3]->setBounds (tabColumn.withY (band.getY()).withHeight (band.getHeight()));
            playDock.tiles.setVisible (true);
            playDock.tiles.setBounds (band.removeFromLeft (PlayDock::tilesWidth));
            band.removeFromLeft (6);
            playDock.macroTile.setVisible (true);
            playDock.macroTile.setBounds (band.removeFromRight (PlayDock::macroWidth));
            band.removeFromRight (6);
            if (keysPad != nullptr)
            {
                const auto padTop = juce::jmax (r.getY(), band.getBottom() - KeysPad::preferredHeight);
                keysPad->setBounds (padFolded() ? band : band.withTop (padTop));
            }
            keyboard.setBounds (band);
            keyboard.setKeyWidth ((float) band.getWidth() / 75.0f); // 128 notas MIDI = 75 teclas blancas: llena el ancho
            r.removeFromBottom (8);
        }

        // ENGINE acoplado: tira SIGNAL (64 px, todos los motores) y, en el Synth, barra MOD con las fichas de las fuentes
        // (34 px), fijas fuera del scroll; con las mismas sangrías laterales que las filas (7 px) y 1 px arriba y abajo. Si no
        // (ENGINE en su ventana o plegado), son filas del motor: vuelven a 'rows' solo si estaban fijas (en la ventana
        // flotante ya están en ella)
        const auto fixedStrip = stripFixed(), fixedBars = synthBarsFixed();
        for (auto* bar : std::initializer_list<juce::Component*> { &signalStrip, &modBar })
        {
            if (bar == &signalStrip ? fixedStrip : fixedBars)
            {
                reparent (content, *bar);
                bar->setVisible (true);
            }
            else if (bar->getParentComponent() == &content)
                rows.addChildComponent (*bar);
        }
        // Volver a colgar una barra de 'content' la deja la última en el orden de apilado, encima de un diálogo abierto
        // (cargar un preset del Synth desde el navegador desde otro motor): los diálogos vuelven al frente
        const auto children = content.getChildren(); // copia: toFront reordena la lista
        for (auto* child : children)
            if (dynamic_cast<PanelDialog*> (child) != nullptr)
                child->toFront (false);
        // Desde el borde de la columna de pestañas (como el rack): sin la sangría de las secciones a la izquierda
        if (fixedStrip)
            signalStrip.setBounds (full (r.removeFromTop (SignalStrip::preferredHeight)).reduced (0, 1));
        if (fixedBars)
            modBar.setBounds (full (r.removeFromTop (34)).reduced (0, 1));
        if (fixedStrip)
            r.removeFromTop (4);

        // RACK (layoutRack): ENGINE y los bloques abiertos de izquierda a derecha, en el orden de la señal, en dos filas;
        // el Viewport solo se desplaza en horizontal (la tira SIGNAL lleva a cada módulo con un deslizamiento animado)
        // Alto del rack: todo el disponible hasta el margen del teclado (sin barra vertical), con el reparto 58 / 42 de las
        // dos filas (la proporción de la captura del autor)
        const auto viewH = r.getHeight();
        const auto rackH = viewH - rackScrollBar - 2;
        juce::Rectangle<int> viewArea (tabColumn.getX(), r.getY(), r.getRight() - tabColumn.getX(), viewH);
        // Wave fijado (Pin): fuera del rack, a la izquierda, con el alto del rack; el rack empieza a su derecha
        const auto pinned = wavePinned();
        wavePin.setToggleState (pinned, juce::dontSendNotification); // icono: tumbada = suelto; vertical y de acento = fijado
        if (pinned)
        {
            reparent (content, waveSection);
            waveSection.setVisible (true);
            const auto w = juce::roundToInt (waveSection.naturalWidth()) + 14;
            waveSection.setBounds (viewArea.removeFromLeft (w).withHeight (rackH).reduced (7, 3));
            viewArea.removeFromLeft (4);
        }
        else if (waveSection.getParentComponent() == &content)
            rows.addChildComponent (waveSection);
        rowsView.setBounds (viewArea);
        // Capa de PLAY: por delante del rack, del ancho del teclado con sus baldosas y anclada al borde de abajo del rack (no
        // tapa el teclado ni el pad del motor); con Wave fijado, empieza a la derecha de Wave (que se dibuja encima). Plegado:
        // baldosas ocultas; flotante: las coloca layoutFloatingKeyboard
        if (mode == 0)
            playDock.setAnchor (juce::Rectangle<int>::leftTopRightBottom (juce::jmax (keysBand.getX(), rowsView.getX()), rowsView.getY(),
                                                                          keysBand.getRight(), rowsView.getBottom()));
        else if (mode == 1)
        {
            playDock.tiles.setVisible (false);
            playDock.macroTile.setVisible (false);
        }
        layoutRack (rackH);
        wavePin.setBounds (waveSection.getWidth() - 44, 3, 20, 18); // en la línea del título, antes del punto de plegar (3 px
                                                                     // abajo: a 0 se salía del marco en algunos skins)
        content.repaint();
        rows.repaint();
    }

    //==========================================================================
    // Rack, como un Eurorack: cada módulo (con su pestaña a la izquierda: ENGINE o la del bloque) es una o varias columnas.
    // Columna 2U: una sección con el alto entero (displays grandes: GUS, FM-1, la placa del ANS, la curva del EQ, el patch).
    // Columna 1U + 1U: fila alta arriba (58 % del alto) y fila baja debajo; en cada fila, una o varias secciones. Los
    // displays van arriba del bloque (Wave, DX7, MT-32, VL-1) y sus mandos debajo. Ancho de columna: el mayor de sus dos
    // filas a ancho natural (Section::naturalWidth); el sobrante de la fila corta va a sus secciones elásticas (o se
    // reparte). Los bloques plegados o flotantes no ocupan sitio (barra inferior)
    // full: top ocupa el alto entero (2U); split: fracción del alto para top (0 = la del rack, 58 %)
    struct RackColumn { std::vector<Section*> top, bottom; bool full = false; float split = 0.0f; };
    // tab: su GroupTab; flush: paneles casi a tope (3 px de margen, 6 px entre paneles) con los vecinos que también lo son
    struct RackModule { std::vector<RackColumn> columns; juce::Component* tab = nullptr; int block = -1; bool flush = false; };
    struct RackPlace { juce::Rectangle<int> bounds; std::vector<Section*> sections; int block = -1; };
    std::vector<RackPlace> rackPlaces;
    static constexpr int rackScrollBar = 14, rackGap = 10;

    // Secciones que ocupan las dos filas (2U) si van solas en su columna (los bloques de efectos tienen columnas propias:
    // fxColumns)
    bool rackFull (const Section* s) const
    {
        return s == &gusSection || s == &fm1Section || s == &ansSection || s == &lfoPatchSection || s == &lfo || s == &lfo2Section;
    }

    // Ancho de las pantallas de los módulos de efectos (px): el mismo en todos (maqueta User/UI/FX)
    static constexpr int fxScreenWidth = 160;

    // Columnas de cada bloque de efectos, de la maqueta aprobada (User/UI/FX): 1U + 1U al 50 % o 2U. IN: Input arriba (42 %)
    // y Vocoder debajo
    std::vector<RackColumn> fxColumns (size_t b)
    {
        const auto half = [] (Section& top, Section& bottom, float split = 0.5f) { return RackColumn { { &top }, { &bottom }, false, split }; };
        const auto full = [] (Section& s) { return RackColumn { { &s }, {}, true }; };
        switch (b)
        {
            case 0: return { half (crushSection, tube),
                             half (formantSection, eqSection) };
            case 1: return { full (ampSection) };
            // Transient y De-esser lado a lado arriba (en el orden del audio), la llave debajo y el compresor a todo el alto
            case 2: return { RackColumn { { &transSection, &deessSection }, { &sidechainSection }, false, 0.5f }, full (compSection) };
            case 3: return { half (phaserSection, flangerSection), full (fshiftSection) };
            case 4: return { half (chorusSection, leslieSection) };
            case 5: return { full (echo), full (ambient), full (springSection) };
            case mediaBlock: return { full (mediaSection) };
            case outputBlock: return { half (master, limiterSection), full (meterSection) };
            default: return pairColumns (blocks[b].sections);
        }
    }
    // Displays que van arriba de su bloque, con la primera sección de mandos debajo
    bool rackDisplay (const Section* s) const
    {
        juce::ignoreUnused (s); // ninguno desde que el LCD del MT-32 está en su panel (Mt32Panel)
        return false;
    }

    // Columnas de una lista de secciones en orden: el display primero (arriba) con la sección siguiente debajo; las 2U
    // solas; el resto de dos en dos (arriba y abajo); una suelta al final, arriba
    std::vector<RackColumn> pairColumns (std::vector<Section*> secs) const
    {
        std::stable_partition (secs.begin(), secs.end(), [this] (const Section* s) { return rackDisplay (s); });
        std::vector<RackColumn> cols;
        for (size_t k = 0; k < secs.size();)
        {
            if (rackFull (secs[k]))
            {
                cols.push_back ({ { secs[k] }, {}, true });
                ++k;
                continue;
            }
            RackColumn c;
            c.top = { secs[k++] };
            if (k < secs.size() && ! rackFull (secs[k]))
                c.bottom = { secs[k++] };
            cols.push_back (c);
        }
        return cols;
    }

    // Módulos en el orden de la señal. Synth: OSCILLATORS (Wave + Osc 1 arriba, el Complex debajo; Osc 2 / Osc 3 arriba y
    // Noise debajo), FILTER (el filtro con su display / Filter Env), VCA (Amp Env / Voice), MODULATION (LFO 1 / LFO 2 y el
    // patch, 2U). Los demás motores: con dos filas, las dos tal cual; con una, pairColumns. Después, los bloques en el
    // orden de la cadena (pairColumns), MEDIA FX y OUTPUT
    std::vector<RackModule> rackModules()
    {
        std::vector<RackModule> m;
        if (! engineCollapsed())
        {
            m = engineModules();
            if (! m.empty())
                m.front().tab = groupTabs[0].get();
        }
        for (const auto b : blockOrder())
            if (! blockCollapsed (b))
            {
                RackModule mod;
                mod.columns = fxColumns (b);
                mod.tab = blockTabs[b].get();
                mod.block = (int) b;
                m.push_back (mod);
            }
        return m;
    }

    // Módulos del motor actual (sin pestaña): el rack principal y la ventana flotante del motor usan los mismos
    std::vector<RackModule> engineModules()
    {
        std::vector<RackModule> m;
        {
            if (engine == 0)
            {
                // OSCILLATOR 1: Wave a la izquierda (2U) y, a su derecha, Osc 1 (pestañas) con el Complex debajo; después Osc 2,
                // Osc 3 y Noise, cada uno su módulo vertical (2U), en el orden de la tira SIGNAL
                RackModule osc1;
                if (! wavePinned()) // fijado, Wave está fuera del rack
                    osc1.columns.push_back ({ { &waveSection }, {}, true });
                osc1.columns.push_back ({ { sourceTabs.get() }, { &complexSection } });
                m.push_back (osc1);
                m.push_back ({ { { { osc2Tabs.get() }, {}, true } } });
                m.push_back ({ { { { osc3Tabs.get() }, {}, true } } });
                // Noise: sitio fijo entre las fuentes, también con Path = Post. El rack es dónde están los mandos; la ruta la
                // cuenta la tira SIGNAL (y el interruptor PRE / POST de su cabecera): un parámetro no mueve módulos
                m.push_back ({ { { { &noiseSection }, {}, true } } });
                // Filter con Saturation debajo (sitio fijo, pre o post: la tira) y a su derecha las dos envolventes, una
                // sobre otra; las dos columnas al 50 % del alto
                m.push_back ({ { { { &filter }, { &satSection }, false, 0.5f }, { { &filterEnvSection }, { &ampEnvSection }, false, 0.5f } } });
                // Modulación: LFO 1 y LFO 2 verticales, uno al lado del otro, y el patch en horizontal debajo de los dos
                m.push_back ({ { { { &lfo, &lfo2Section }, { &lfoPatchSection } } } });
                m.push_back ({ { { { &controllerSection }, {}, true } } }); // Voice MIDI Control: al final del bloque ENGINE
                for (auto& mod : m)
                    mod.flush = true; // prueba: el Synth con márgenes estrechos entre paneles
            }
            else if (engine == 2)
            {
                // VL-1: un solo módulo de 2U con el panel del aparato (Vl1Panel)
                m.push_back ({ { { { &vl1Section }, {}, true } } });
            }
            else if (engine == 7)
            {
                // 8-Bit/DPCM: un solo módulo de 2U con el panel de la consola (ChipPanel)
                m.push_back ({ { { { &chipSection }, {}, true } } });
            }
            else if (engine == 10)
            {
                // Mega Drive: un solo módulo de 2U con el panel de la consola (MegaDrivePanel)
                m.push_back ({ { { { &mdSection }, {}, true } } });
            }
            else if (engine == 11)
            {
                // SNES: un solo módulo de 2U con el panel de la consola (SnesPanel)
                m.push_back ({ { { { &snesSection }, {}, true } } });
            }
            else if (engine == 12)
            {
                // N64: un solo módulo de 2U con el panel de la consola (N64Panel)
                m.push_back ({ { { { &n64Section }, {}, true } } });
            }
            else if (engine == 6)
            {
                // FM 6-Op: un solo módulo de 2U con el panel del DX7 (Dx7Panel: LFO, pantalla y las 32 teclas en su sitio)
                m.push_back ({ { { { &fmSection }, {}, true } } });
            }
            else if (engine == 8)
            {
                // Polivoks: un solo módulo de 2U con el panel del aparato (PolivoksPanel)
                m.push_back ({ { { { &pvSection }, {}, true } } });
            }
            else if (engine == 1 || engine == 3 || engine == 4)
            {
                // Theremin, Stylophone y Omnichord: un solo módulo de 2U con el panel del aparato y su pad o sus placas
                // dentro (ThereminPanel, StylophonePanel, OmnichordPanel)
                m.push_back ({ { { { engine == 1 ? &thereminSection : engine == 3 ? &styloSection : &omniSection }, {}, true } } });
            }
            else if (drumKitPanelShown())
            {
                // Drum Machine con TR-808, CR-78 o Mini Pops 7: un solo módulo de 2U con el panel del kit (DrumKitPanel)
                m.push_back ({ { { { &drumKitSection }, {}, true } } });
            }
            else if (engine == 13)
            {
                // OPL: un solo módulo de 2U con la placa del modelo (OplBoardPanel)
                m.push_back ({ { { { &oplSection }, {}, true } } });
            }
            else if (engine == 15)
            {
                // Gravis UltraSound: un solo módulo de 2U con la tarjeta (GusPanel)
                m.push_back ({ { { { &gusSection }, {}, true } } });
            }
            else if (engine == 17)
            {
                // Minimoog Model D: un solo módulo de 2U con el panel del aparato (MinimoogPanel)
                m.push_back ({ { { { &mmSection }, {}, true } } });
            }
            else if (engine == 18)
            {
                // DDSP Neural Network: un solo módulo de 2U con pestañas (DdspTabs)
                m.push_back ({ { { { &ddspTabs }, {}, true } } });
            }
            else if (engine == 19)
            {
                // Aelita: un solo módulo de 2U con el panel del aparato (AelitaPanel)
                m.push_back ({ { { { &aelitaSection }, {}, true } } });
            }
            else if (engine == 20)
            {
                // Alisa: un solo módulo de 2U con el panel del modelo elegido (AlisaPanel)
                m.push_back ({ { { { &alisaSection }, {}, true } } });
            }
            else if (engine == 21)
            {
                // Bass Station Rack: un solo módulo de 2U con el panel del aparato (BassStationPanel)
                m.push_back ({ { { { &bassStationSection }, {}, true } } });
            }
            else if (engine == 9)
            {
                // ANS: un solo módulo de 2U con la placa (AnsRack), al ancho visible
                m.push_back ({ { { { &ansSection }, {}, true } } });
            }
            else if (engine == 14)
            {
                // MT-32: un solo módulo de 2U con el frontal del aparato (Mt32Panel)
                m.push_back ({ { { { &mt32Section }, {}, true } } });
            }
            else
            {
                const auto er = engineRowsOf();
                std::vector<Section*> first, second;
                for (auto* s : er[0].sections) if (s != nullptr) first.push_back (s);
                if (er.size() > 1)
                {
                    for (auto* s : er[1].sections) if (s != nullptr) second.push_back (s);
                    m.push_back ({ { { first, second } } });
                }
                else
                    m.push_back ({ pairColumns (first) });
            }
        }
        return m;
    }

    void layoutRack (int height)
    {
        for (size_t b = 0; b < blocks.size(); ++b)
            if (blockCollapsed (b) && ! blockFloating (b))
                for (auto* sec : blocks[b].sections) sec->setVisible (false);
        if (dockMode (engineFoldId) == 1) // ENGINE plegado: sus secciones no se ven (flotante: están en su ventana)
            for (const auto& row : engineRows()) // engineRows: también la tira SIGNAL (sin fijar, es una fila del motor)
                for (auto* sec : row.sections) if (sec != nullptr) sec->setVisible (false);

        if (! engineCollapsed()) // con ENGINE flotante, las uniones las pone su ventana (layoutEngineFloat)
        {
            setOscJoined (false); // con el Complex bajo Osc 1
            setLfoJoined (false); // LFO 1 y LFO 2 sobre el patch
        }
        rackPlaces = placeRack (rows, rackModules(), height, rowsView.getWidth());
        const auto right = rackPlaces.empty() ? 0 : rackPlaces.back().bounds.getRight();
        rows.setSize (juce::jmax (right, rowsView.getWidth()), height);
        if (engineWindow != nullptr) // los módulos del motor pueden cambiar sin cambiar sus secciones (p. ej. el kit)
            layoutEngineFloat();
    }

    // Coloca los módulos de izquierda a derecha en host (el contenido de un Viewport horizontal de ancho visible viewWidth),
    // con el alto height; devuelve dónde quedó cada módulo
    std::vector<RackPlace> placeRack (juce::Component& host, const std::vector<RackModule>& mods, int height, int viewWidth)
    {
        std::vector<RackPlace> places;
        const auto topH = juce::roundToInt ((float) height * 0.58f);
        const auto natural = [] (const std::vector<Section*>& v) { float w = 0.0f; for (auto* s : v) w += s->naturalWidth(); return w; };
        int x = 0;
        bool prevFlush = false;
        for (const auto& mod : mods)
        {
            if (x > 0 && ! (mod.flush && prevFlush))
                x += rackGap;
            prevFlush = mod.flush;
            const auto inset = mod.flush ? juce::Point<int> { 3, 3 } : juce::Point<int> { 7, 3 };
            const auto start = x;
            if (auto* tab = static_cast<GroupTab*> (mod.tab))
            {
                reparent (host, *tab);
                tab->setFolded (false);
                tab->setFloating (false);
                tab->setVisible (true);
                tab->setBounds (x, 3, tabStrip, height - 6);
                x += tabStrip + 6;
            }
            RackPlace place;
            place.block = mod.block;
            for (const auto& col : mod.columns)
            {
                auto w = juce::roundToInt (juce::jmax (natural (col.top), natural (col.bottom))) - (mod.flush ? 8 : 0);
                // FM-1: su columna llega hasta el borde derecho de lo visible (los bloques de efectos siguen a su derecha, con
                // el scroll); con ese ancho la pantalla del aparato ocupa todo el alto
                // DX7: igual, para ganar el hueco de la derecha (rejilla y serigrafía más anchas)
                // Theremin, Stylophone y Omnichord: igual, su panel y el pad (debajo) al ancho visible de la ventana, sin scroll
                // VL-1, 8-Bit, Mega Drive, SNES, N64, OPL, MT-32, Gravis y Minimoog: igual, el panel del aparato al ancho visible (Vl1Panel y ChipPanel colocan con sx / sy y se estiran)
                if ((col.full && col.top.size() == 1 && (col.top[0] == &fm1Section || col.top[0] == &fmSection || col.top[0] == &vl1Section
                                                         || col.top[0] == &chipSection || col.top[0] == &mdSection
                                                         || col.top[0] == &snesSection || col.top[0] == &n64Section
                                                         || col.top[0] == &oplSection || col.top[0] == &mt32Section
                                                         || col.top[0] == &gusSection || col.top[0] == &ansSection
                                                         || col.top[0] == &drumKitSection || col.top[0] == &mmSection
                                                         || col.top[0] == &aelitaSection || col.top[0] == &alisaSection
                                                         || col.top[0] == &bassStationSection))
                    || (col.top.size() == 1 && (col.top[0] == &thereminSection || col.top[0] == &styloSection || col.top[0] == &omniSection)))
                    w = juce::jmax (w, viewWidth - x);
                const auto colTopH = col.split > 0.0f ? juce::roundToInt ((float) height * col.split) : topH;
                placeRackRow ({ x, 0, w, col.full ? height : colTopH }, col.top, inset);
                if (! col.full && ! col.bottom.empty())
                    placeRackRow ({ x, colTopH, w, height - colTopH }, col.bottom, inset);
                // Complex bajo Osc 1: un solo bloque (canto de unión sin esquinas ni sombra, Widgets.h): empieza donde acaban las
                // pestañas
                if (col.bottom.size() == 1 && col.bottom[0] == &complexSection && col.top.size() == 1 && col.top[0] == sourceTabs.get())
                {
                    setOscJoined (true);
                    complexSection.setBounds (complexSection.getBounds().withTop (sourceTabs->getBottom()));
                }
                // LFO 1 y LFO 2 sobre el patch: un solo módulo de rack con tres paneles de mandos independientes (sin los 14 px
                // entre LFO 1 y LFO 2 ni los 6 px hasta el patch; el canto común, a mitad del hueco)
                if (! col.full && col.top.size() == 2 && col.top[0] == &lfo && col.top[1] == &lfo2Section
                    && col.bottom.size() == 1 && col.bottom[0] == &lfoPatchSection)
                {
                    setLfoJoined (true);
                    const auto mid = (lfo.getRight() + lfo2Section.getX()) / 2;
                    lfo.setBounds (lfo.getBounds().withRight (mid));
                    lfo2Section.setBounds (lfo2Section.getBounds().withLeft (mid));
                    lfoPatchSection.setBounds (lfoPatchSection.getBounds().withTop (lfo.getBottom()));
                }
                x += w;
                place.sections.insert (place.sections.end(), col.top.begin(), col.top.end());
                place.sections.insert (place.sections.end(), col.bottom.begin(), col.bottom.end());
            }
            place.bounds = { start, 0, x - start, height };
            places.push_back (place);
        }
        return places;
    }

    // ENGINE flotante: el mismo rack que en la principal (engineModules, sin la tira SIGNAL), con scroll horizontal; en el
    // Synth, la barra MOD arriba con su alto fijo (34 px, como acoplada)
    void layoutEngineFloat()
    {
        auto r = engineFloatBody.getLocalBounds();
        if (r.isEmpty())
            return;
        if (engine == 0)
        {
            reparent (engineFloatBody, modBar);
            modBar.setVisible (true);
            modBar.setBounds (r.removeFromTop (34).reduced (7, 1));
            r.removeFromTop (4);
        }
        engineFloatView.setBounds (r);
        const auto height = juce::jmax (60, r.getHeight() - rackScrollBar - 2);
        setOscJoined (false);
        setLfoJoined (false);
        const auto places = placeRack (engineFloatRows, engineModules(), height, r.getWidth());
        const auto right = places.empty() ? 0 : places.back().bounds.getRight();
        engineFloatRows.setSize (juce::jmax (right, r.getWidth()), height);
    }

    // Unión de marcos (Widgets.h, drawGroupComponentOutline): pone o quita la propiedad de cada canto y repinta si cambia
    static void setJoin (juce::Component& sec, std::initializer_list<const char*> sides, bool on)
    {
        bool changed = false;
        for (const auto* side : sides)
            if (sec.getProperties().contains (side) != on)
            {
                if (on) sec.getProperties().set (side, true); else sec.getProperties().remove (side);
                changed = true;
            }
        if (changed)
            sec.repaint();
    }

    // Osc 1 (sus cuatro pestañas) y el Complex como un solo bloque: propiedades joinBottom / joinTop del marco
    void setOscJoined (bool on)
    {
        for (auto* sec : { &osc, &wavetableSection, &sampleSection, &stringSection })
            setJoin (*sec, { "joinBottom" }, on);
        setJoin (complexSection, { "joinTop" }, on);
    }

    // LFO 1 | LFO 2 arriba y el patch debajo como un solo módulo de rack
    void setLfoJoined (bool on)
    {
        setJoin (lfo, { "joinBottom", "joinRight" }, on);
        setJoin (lfo2Section, { "joinBottom", "joinLeft" }, on);
        setJoin (lfoPatchSection, { "joinTop" }, on);
    }

    void placeRackRow (juce::Rectangle<int> row, const std::vector<Section*>& secs, juce::Point<int> inset = { 7, 3 })
    {
        float naturalW = 0.0f;
        int stretchers = 0;
        for (auto* s : secs) { naturalW += s->naturalWidth(); if (s->stretchToFill) ++stretchers; }
        const auto extra = juce::jmax (0.0f, (float) row.getWidth() - naturalW);
        for (size_t k = 0; k < secs.size(); ++k)
        {
            auto* s = secs[k];
            auto w = s->naturalWidth() + (stretchers > 0 ? (s->stretchToFill ? extra / (float) stretchers : 0.0f) : extra / (float) secs.size());
            const auto cell = k + 1 == secs.size() ? row : row.removeFromLeft (juce::roundToInt (w)); // el último, hasta el final
            s->setVisible (true);
            s->setBounds (cell.reduced (inset.x, inset.y));
        }
    }

    // Desliza el rack hasta un módulo (a la izquierda de la vista, 8 px de margen) y lo resalta
    void slideToPlace (const RackPlace& place)
    {
        rowsView.animateTo (place.bounds.getX() - 8);
        rows.flash (place.bounds.toFloat().reduced (1.0f));
    }
    void slideToComponent (juce::Component* c)
    {
        if (c == nullptr)
            return;
        for (const auto& place : rackPlaces)
            for (auto* s : place.sections)
                if (s == c || s->isParentOf (c)) { slideToPlace (place); return; }
    }
    void slideToBlock (const juce::String& name)
    {
        for (const auto& place : rackPlaces)
            if (place.block >= 0 && juce::String (blocks[(size_t) place.block].name) == name) { slideToPlace (place); return; }
    }

    // Synth en la ventana flotante de ENGINE: el complejo, bajo las pestañas de Osc 1 (misma x y ancho); a su izquierda,
    // Noise con su ancho natural y Osc 2 / Osc 3 a medias con el resto (14 px entre bloques)
    void alignComplex()
    {
        const auto top = sourceTabs->getBounds();
        complexSection.setBounds (complexSection.getBounds().withX (top.getX()).withWidth (top.getWidth()));
        const auto left = osc2Tabs->getX();
        const auto room = top.getX() - 14 - left - 14;
        const auto wNoise = noiseSection.layoutWeight(), wTabs = osc2Tabs->layoutWeight() + osc3Tabs->layoutWeight();
        const auto noiseW = juce::jmin (juce::roundToInt (noiseSection.naturalWidth()) - 14, // sin el margen de celda (layoutRow)
                                        juce::roundToInt ((float) room * wNoise / juce::jmax (0.01f, wNoise + wTabs)));
        noiseSection.setBounds (noiseSection.getBounds().withX (top.getX() - 14 - noiseW).withWidth (noiseW));
        const auto tabsW = (noiseSection.getX() - 14 - left - 14) / 2;
        osc2Tabs->setBounds (osc2Tabs->getBounds().withX (left).withWidth (tabsW));
        osc3Tabs->setBounds (osc3Tabs->getBounds().withX (left + tabsW + 14).withWidth (tabsW));
    }

    // Ancho de cada sección proporcional a su peso (≈ número de controles). Las primeras chainLength secciones forman
    // cadena de señal: flecha en el hueco de 14 px entre ellas.
    // Separador entre bloques: 16 px con una línea de 1 px en el centro
    // Si todas caben con su ancho natural (controles a Section::maxControlUnit como mucho), cada una toma ese ancho y el
    // hueco queda al final de la fila: con pocos controles el marco no se estira hasta el borde
    void layoutRow (juce::Rectangle<int> row, const RowSpec& spec)
    {
        constexpr int gap = 16;
        float total = 0.0f, natural = 0.0f;
        for (auto* s : spec.sections)
            if (s != nullptr) { total += s->layoutWeight(); natural += s->naturalWidth(); }
            else row.removeFromRight (gap); // el ancho de los separadores sale del total antes de repartir
        const auto fitsNatural = natural <= (float) row.getWidth();
        // Si caben a su ancho natural, el sobrante va a las secciones elásticas (display de onda); sin ellas, al final
        int stretchers = 0;
        for (auto* s : spec.sections)
            if (s != nullptr && s->stretchToFill) ++stretchers;
        const auto extra = fitsNatural && stretchers > 0 ? ((float) row.getWidth() - natural) / (float) stretchers : 0.0f;

        const auto unit = (float) row.getWidth() / total;
        for (int index = 0; index < (int) spec.sections.size(); ++index)
        {
            auto* s = spec.sections[(size_t) index];
            if (s == nullptr)
            {
                const auto g = row.removeFromLeft (gap);
                rows.dividers.push_back (juce::Rectangle<float> ((float) g.getCentreX() - 0.5f, (float) g.getY() + 6.0f,
                                                                    1.0f, (float) g.getHeight() - 12.0f));
                continue;
            }
            const auto cell = row.removeFromLeft (juce::roundToInt (fitsNatural ? s->naturalWidth() + (s->stretchToFill ? extra : 0.0f)
                                                                                : unit * s->layoutWeight()));
            s->setBounds (cell.reduced (7, 0));            if (index >= spec.chainStart && index < spec.chainStart + spec.chain - 1)
            {
                const juce::Point<float> at ((float) cell.getRight(), (float) cell.getY() + 24.0f);
                rows.arrows.push_back (at);
                if (spec.arrowLabel != nullptr)
                    rows.arrowLabels.push_back ({ at, spec.arrowLabel });
            }
        }
    }

    KoniLookAndFeel lookAndFeel; // primero: se destruye el último, cuando ningún componente lo usa
    juce::TooltipWindow tooltipWindow { this, 2000 }; // tooltips a los 2 s de reposo del ratón
    KoniSynthProcessor& koni;
    FlowContent content; // contenedor a tamaño lógico; se escala en resized()
    // Filas de parámetros (ENGINE y bloques) con scroll vertical: cada línea tiene un alto mínimo (minLineHeight) y, si no
    // caben todas, se desplazan. Fuera del scroll: barra superior, DISPLAY/BPM, PAD/KEYS y la barra de plegados
    SmoothViewport rowsView; // rueda suave (UI/WheelGate.h)
    FlowContent rows;
    static constexpr int minLineHeight = 165; // px lógicos por línea de peso 1 (antes ~114 con 7 líneas en 1050 px)
    // Título clicable: abre el About (cursor de mano al pasar por encima). Dibujado a juego con cada skin:
    //  Modern: "Koni" blanco y "Synth" en el acento. Phosphor Green / Amber: monoespaciada en el fósforo con halo (tres
    //  pasadas desplazadas, tenues), como el texto de un tubo. Brushed Metal: estampado en la chapa (sombra oscura encima y
    //  luz debajo). Vintage 60s: mayúsculas espaciadas en crema, en negrita, con un filete ámbar debajo, como las placas de
    //  nombre de los equipos de los 60. Todo cabe en los 112 px del sitio (drawFittedText comprime hasta el 70 %)
    struct TitleLabel : juce::Label
    {
        void paint (juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat();
            const auto fit = [&] (const juce::String& t, juce::Rectangle<float> box)
                             { g.drawFittedText (t, box.toNearestInt(), juce::Justification::centredLeft, 1, 0.7f); };
            switch (Skin::current())
            {
                case Skin::green: case Skin::amber:
                {
                    g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 21.0f, juce::Font::bold));
                    const auto phosphor = Skin::accent();
                    g.setColour (phosphor.withAlpha (0.18f));
                    for (const auto [dx, dy] : { std::pair<float, float> { -1.2f, 0.0f }, { 1.2f, 0.0f }, { 0.0f, 1.2f } })
                        fit ("KoniSynth", r.translated (dx, dy));
                    g.setColour (phosphor.brighter (0.3f));
                    fit ("KoniSynth", r);
                    break;
                }
                case Skin::metal:
                    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
                    g.setColour (juce::Colours::white.withAlpha (0.35f)); // luz en el canto inferior del estampado
                    fit ("KoniSynth", r.translated (0.0f, 1.0f));
                    g.setColour (juce::Colour (0xff23272c));
                    fit ("KoniSynth", r);
                    break;
                case Skin::vintage:
                {
                    g.setFont (juce::Font (juce::FontOptions (16.0f, juce::Font::bold)).withExtraKerningFactor (0.16f));
                    g.setColour (juce::Colour (0xfff0e2c0));
                    fit ("KONISYNTH", r.withTrimmedBottom (4.0f));
                    g.setColour (Skin::accent());
                    g.fillRect (juce::Rectangle<float> (r.getX() + 1.0f, r.getCentreY() + 8.0f, r.getWidth() - 8.0f, 1.5f));
                    break;
                }
                default:
                {
                    const juce::Font bold (juce::FontOptions (22.0f, juce::Font::bold));
                    g.setFont (bold);
                    const auto koniW = juce::GlyphArrangement::getStringWidth (bold, "Koni");
                    g.setColour (Skin::white());
                    g.drawText ("Koni", r, juce::Justification::centredLeft, false);
                    g.setColour (Skin::accent());
                    g.drawText ("Synth", r.withTrimmedLeft (koniW), juce::Justification::centredLeft, false);
                    break;
                }
            }
        }

        std::function<void()> onClick, onRightClick;
        void mouseUp (const juce::MouseEvent& e) override
        {
            if (! contains (e.getPosition()))
                return;
            if (e.mods.isPopupMenu()) { if (onRightClick) onRightClick(); }
            else if (onClick) onClick();
        }
    };
    TitleLabel title;
    juce::Label version; // KONI_VERSION_LABEL junto al título
    juce::ComboBox engineCombo;
    std::unique_ptr<PickComboAttachment> engineComboAttachment; // declarado tras engineCombo: muere antes
    std::unique_ptr<ParamMenu> engineMenu;
    MidiActionButton<juce::TextButton> panicButton { "PANIC" };
    TransportPanel transportPanel { koni };
    PresetBar::IconButton undoButton { PresetBar::IconButton::Icon::undo, "Undo" }, redoButton { PresetBar::IconButton::Icon::redo, "Redo" },
                          midiButton { PresetBar::IconButton::Icon::midi, "MIDI" };

    void refreshUndoButtons()
    {
        auto& h = koni.undoHistory;
        undoButton.setEnabled (h.canUndo());
        redoButton.setEnabled (h.canRedo());
        undoButton.setTooltip (h.canUndo() ? "Undo: " + h.undoName() + " (Ctrl+Z)" : juce::String ("Nothing to undo (Ctrl+Z)"));
        redoButton.setTooltip (h.canRedo() ? "Redo: " + h.redoName() + " (Ctrl+Y / Ctrl+Shift+Z)" : juce::String ("Nothing to redo (Ctrl+Y)"));
    }

    bool keyPressed (const juce::KeyPress& k) override
    {
        const auto cmd = k.getModifiers().isCommandDown();
        const auto code = k.getKeyCode();
        if (cmd && (code == 'Z' || code == 'z') && ! k.getModifiers().isShiftDown()) { koni.undoHistory.undo(); return true; }
        if (cmd && ((code == 'Y' || code == 'y') || ((code == 'Z' || code == 'z') && k.getModifiers().isShiftDown())))
        {
            koni.undoHistory.redo();
            return true;
        }
        // Esc: cierra las capas de PLAY abiertas sin chincheta (UI/PlayDock.h)
        if (k == juce::KeyPress::escapeKey && playDock.closeLayers())
            return true;
        // 1-9 sin modificadores: favoritos, también sin el foco en el teclado en pantalla (los campos de texto se las quedan)
        if (! k.getModifiers().isAnyModifierKeyDown() && k.getTextCharacter() >= '1' && k.getTextCharacter() <= '9')
        {
            loadFavorite ((int) (k.getTextCharacter() - '1'));
            return true;
        }
        // Z / X / N / M sin el foco en el teclado: se lo da y las aplica
        if (auto* kb = pcKeyboardTarget(); kb != nullptr && NoteKeyboard::isControlKey (k))
        {
            kb->grabKeyboardFocus();
            return kb->keyPressed (k);
        }
        return false;
    }

    // Una tecla de nota del teclado del PC sin el foco en el teclado en pantalla: se lo da y la toca, sin tener que hacer clic
    bool keyStateChanged (bool isKeyDown) override
    {
        if (auto* kb = pcKeyboardTarget(); kb != nullptr && isKeyDown && kb->anyPcNoteKeyDown())
        {
            kb->grabKeyboardFocus();
            return kb->keyStateChanged (isKeyDown);
        }
        return false;
    }
    juce::ToggleButton avxButton { "AVX2" }, mcpButton { "MCP" };

    void updateMcpButton()
    {
        const auto on = koni.isAgentEnabled();
        mcpButton.setToggleState (on, juce::dontSendNotification);
        const auto clients = koni.agentClients();
        mcpButton.setTooltip (on ? "Agent control (MCP): on, localhost:" + juce::String (koni.agentPort()) + ", "
                                       + juce::String (clients) + (clients == 1 ? " agent connected" : " agents connected")
                                       + ". Click to open the Agent dialog (turn it off, set up your agent)."
                                 : juce::String ("Agent control (MCP): off, no port open. Click to open the Agent dialog (turn it on, "
                                                 "set up your agent)."));
    }

    void updateAvxTooltip()
    {
        auto& st = simdStatus();
        juce::String text ("AVX2 acceleration (unison and complex oscillator; the sound is the same). ");
        text << "CPU support: " << (st.cpuHasAvx2.load() ? "yes" : (st.tested.load() ? "no" : "unknown"));
        if (st.tested.load() && st.cpuHasAvx2.load())
            text << ", self-test " << (st.selfTestPassed.load() ? "passed" : "FAILED");
        text << ". Active path: " << (simdActive() ? "AVX2" : "scalar (SSE2)") << ".";
        avxButton.setTooltip (text);
        const auto usable = st.cpuHasAvx2.load() || ! st.tested.load();
        avxButton.setEnabled (usable);
        // Sin AVX2 en la CPU, el LED se ve apagado (solo la vista: la preferencia guardada no cambia)
        avxButton.setToggleState (usable && st.userEnabled.load(), juce::dontSendNotification);
    }
    // Pestaña lateral vertical de un grupo plegable: nombre girado (o abreviado si está plegada) y triángulo de estado
    // Las de los grupos de efectos (fxGroup >= 0) se arrastran sobre otra para cambiar el orden de la cadena (onFxDrop)
    struct GroupTab : juce::Button, juce::DragAndDropTarget
    {
        GroupTab (const juce::String& name, std::function<void()> click) : juce::Button (name) { onClick = std::move (click); }
        std::function<void()> onRightClick;
        int fxGroup = -1;
        std::function<void (int from, int to)> onFxDrop;
        void mouseDown (const juce::MouseEvent& e) override
        {
            dragged = false;
            if (e.mods.isPopupMenu()) { if (onRightClick) onRightClick(); }
            else juce::Button::mouseDown (e);
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            juce::Button::mouseDrag (e);
            if (fxGroup < 0 || dragged || e.getDistanceFromDragStart() < 8 || e.mods.isPopupMenu())
                return;
            if (auto* c = juce::DragAndDropContainer::findParentDragContainerFor (this))
            {
                dragged = true;
                c->startDragging ("fxgroup:" + juce::String (fxGroup), this);
            }
        }
        void mouseUp (const juce::MouseEvent& e) override
        {
            if (! dragged) { juce::Button::mouseUp (e); return; }
            dragged = false; // un arrastre no pliega el bloque
            setState (juce::Button::buttonNormal);
        }
        bool isInterestedInDragSource (const SourceDetails& d) override
        {
            return fxGroup >= 0 && d.description.toString().startsWith ("fxgroup:");
        }
        void itemDragEnter (const SourceDetails&) override { dropTarget = true; repaint(); }
        void itemDragExit (const SourceDetails&) override { dropTarget = false; repaint(); }
        void itemDropped (const SourceDetails& d) override
        {
            dropTarget = false;
            repaint();
            const auto from = d.description.toString().fromFirstOccurrenceOf (":", false, false).getIntValue();
            if (onFxDrop && from != fxGroup)
                juce::MessageManager::callAsync ([safe = SafePointer<GroupTab> (this), from]
                                                 { if (safe != nullptr && safe->onFxDrop) safe->onFxDrop (from, safe->fxGroup); });
        }
        bool dragged = false, dropTarget = false;
        void setFolded (bool f) { if (f != isFolded) { isFolded = f; repaint(); } }
        void setFloating (bool f) { if (f != isFloating) { isFloating = f; repaint(); } }
        void paintButton (juce::Graphics& g, bool highlighted, bool) override
        {
            const auto r = getLocalBounds().toFloat();
            g.setColour (Skin::c (isFolded ? 0xff1b1f24 : 0xff2c333b).brighter (highlighted ? 0.12f : 0.0f));
            g.fillRoundedRectangle (r, 0.0f);
            g.setColour (Skin::c (0xff42a2c8).withAlpha (isFolded ? 0.5f : 1.0f));
            g.fillRect (r.withWidth (2.0f));
            // Triángulo: abajo = abierto, derecha = plegado (plegada: a la izquierda, con el nombre en horizontal)
            juce::Path tri;
            const auto horizontal = r.getHeight() <= 70.0f;
            const auto c = horizontal ? juce::Point<float> (13.0f, r.getCentreY()) : juce::Point<float> (r.getCentreX() + 1.0f, r.getY() + 10.0f);
            if (isFolded) tri.addTriangle (c.x - 3, c.y - 4, c.x - 3, c.y + 4, c.x + 4, c.y);
            else          tri.addTriangle (c.x - 4, c.y - 3, c.x + 4, c.y - 3, c.x, c.y + 4);
            g.setColour (Skin::white().withAlpha (0.8f));
            g.fillPath (tri);
            g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
            if (horizontal)
            {
                g.drawText (getButtonText(), r.withTrimmedLeft (24.0f), juce::Justification::centredLeft);
                if (isFloating) // en ventana propia: dos ventanitas superpuestas a la derecha
                {
                    const auto w = juce::Rectangle<float> (9.0f, 7.0f).withCentre ({ r.getRight() - 12.0f, r.getCentreY() + 1.5f });
                    g.setColour (Skin::c (0xff42a2c8));
                    g.drawRect (w, 1.2f);
                    g.drawRect (w.translated (3.0f, -3.0f), 1.0f);
                }
            }
            else // nombre girado, de abajo arriba; 12,5 pt con un 15 % de espacio entre letras (sin espaciar se leía mal)
            {
                juce::Graphics::ScopedSaveState save (g);
                g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)).withExtraKerningFactor (0.15f));
                g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, r.getCentreX(), r.getCentreY()));
                const auto t = juce::Rectangle<float> (r.getHeight() - 24.0f, r.getWidth()).withCentre (r.getCentre().translated (0.0f, 0.0f));
                g.drawText (getButtonText(), t, juce::Justification::centred);
            }
        }
        void paintOverChildren (juce::Graphics& g) override
        {
            if (! dropTarget)
                return;
            g.setColour (Skin::accent());
            g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 0.0f, 2.0f); // destino del arrastre
        }
        bool isFolded = false, isFloating = false;
    };
    std::array<std::unique_ptr<GroupTab>, 5> groupTabs;
    std::vector<std::unique_ptr<GroupTab>> blockTabs; // una por bloque (setupBlocks)
    std::unique_ptr<GroupTab> bpmTab;
    std::unique_ptr<GroupTab> displayTab;

    // Display en ventana propia (clic derecho en el display): mismo modo y estilo; doble clic = pantalla completa
    void openDisplayWindow()
    {
        if (displayWindow != nullptr) { displayWindow->toFront (true); return; }
        setDockMode (displayFoldId, 2); // mismo estado que "Floating window" en la pestaña DISPLAY
    }
    // Teclado en pantalla que nombra la tecla bajo el ratón ("E6 - MIDI 88"), para encontrar la nota que pide un preset.
    // C4 = MIDI 60, como en los manuales y en las indicaciones de los presets (JUCE rotula por defecto C3 = 60)
    struct NoteKeyboard : juce::MidiKeyboardComponent, juce::TooltipClient, private juce::ValueTree::Listener
    {
        NoteKeyboard (juce::MidiKeyboardState& state, Orientation o) : juce::MidiKeyboardComponent (state, o) { setOctaveForMiddleC (4); }
        juce::String getTooltip() override
        {
            const auto n = getNoteAndVelocityAtPosition (getMouseXYRelative().toFloat()).note;
            return n < 0 ? juce::String() : juce::MidiMessage::getMidiNoteName (n, true, true, 4) + " - MIDI " + juce::String (n);
        }
        // Rango recomendado del preset (propiedades playLow / playHigh del estado): fuera de él, blancas en gris claro y negras
        // aclaradas. Clic derecho: fijar el rango o editar la indicación (onEditHint lo abre el editor)
        void attachPlayRange (juce::ValueTree s, std::function<void()> editHint)
        {
            state = std::move (s);
            onEditHint = std::move (editHint);
            state.addListener (this);
            remapPcKeys();
            repaint();
        }

        // Teclado del PC (solo el de escribir; el MIDI no cambia). Fila A = blancas desde pcKeyBase (propiedad del estado;
        // C4 por defecto), fila Q = las negras que hay entre ellas, como en un piano. Z / X: octava abajo / arriba; N / M:
        // velocidad -/+ 10 (pcKeyVelocity, 1-127); 1-9: favoritos (onFavorite). Clic derecho: "PC keyboard starts at"
        std::function<void (int index)> onFavorite;
        std::function<void (const juce::String& line)> onPcKeysChanged; // rótulo en el display tras Z / X / N / M
        std::function<void (int octaves)> onOctave;                     // Z / X movió la octava (-1 / +1; no en los topes)
        static inline const juce::Identifier pcBaseProp { "pcKeyBase" }, pcVelocityProp { "pcKeyVelocity" };

        int pcBase() const { return juce::jlimit (0, 120, (int) state.getProperty (pcBaseProp, 60)); }
        // Alguna tecla con nota está pulsada (el editor lo usa para dar el foco al teclado sin hacer clic en él)
        bool anyPcNoteKeyDown() const
        {
            return std::any_of (pcKeys.begin(), pcKeys.end(), [] (const juce::KeyPress& k) { return k.isCurrentlyDown(); });
        }
        static bool isControlKey (const juce::KeyPress& k)
        {
            const auto c = juce::CharacterFunctions::toLowerCase (k.getTextCharacter());
            return ! k.getModifiers().isAnyModifierKeyDown() && (c == 'z' || c == 'x' || c == 'n' || c == 'm');
        }
        // 127 por defecto: JUCE usa la misma velocidad como tope de la del ratón, que así queda como antes
        int pcVelocity() const { return juce::jlimit (1, 127, (int) state.getProperty (pcVelocityProp, 127)); }
        // Forma corta para la fila de abajo del LED del BPM: nota de la tecla A y velocidad
        juce::String pcStatus() const
        {
            return "PC " + juce::MidiMessage::getMidiNoteName (firstWhite (pcBase()), true, true, 4) + "  VEL " + juce::String (pcVelocity());
        }
        juce::String pcSummary() const
        {
            return "A = " + juce::MidiMessage::getMidiNoteName (firstWhite (pcBase()), true, true, 4) + ", velocity " + juce::String (pcVelocity());
        }

        bool keyPressed (const juce::KeyPress& k) override
        {
            if (state.isValid() && ! k.getModifiers().isAnyModifierKeyDown())
            {
                const auto c = juce::CharacterFunctions::toLowerCase (k.getTextCharacter());
                if (c == 'z' || c == 'x')
                {
                    const auto before = firstWhite (pcBase());
                    const auto after = juce::jlimit (0, 108, before + (c == 'z' ? -12 : 12));
                    state.setProperty (pcBaseProp, after, nullptr);
                    if (onPcKeysChanged) onPcKeysChanged (pcSummary());
                    if (onOctave && after != before) onOctave (after > before ? 1 : -1);
                    return true;
                }
                if (c == 'n' || c == 'm') // velocidad: N / M, lejos de Z / X para no bajarla sin querer
                {
                    state.setProperty (pcVelocityProp, juce::jlimit (1, 127, pcVelocity() + (c == 'n' ? -10 : 10)), nullptr);
                    if (onPcKeysChanged) onPcKeysChanged (pcSummary());
                    return true;
                }
                if (c >= '1' && c <= '9' && onFavorite)
                {
                    onFavorite ((int) (c - '1'));
                    return true;
                }
            }
            return juce::MidiKeyboardComponent::keyPressed (k);
        }
        ~NoteKeyboard() override { state.removeListener (this); }

        bool outsideRange (int note) const
        {
            const int low = state.getProperty (PresetManager::playLowProp, -1), high = state.getProperty (PresetManager::playHighProp, -1);
            return low >= 0 && high >= low && (note < low || note > high);
        }

        bool mouseDownOnKey (int note, const juce::MouseEvent& e) override
        {
            if (! e.mods.isPopupMenu() || ! state.isValid())
                return juce::MidiKeyboardComponent::mouseDownOnKey (note, e);
            const auto name = juce::MidiMessage::getMidiNoteName (note, true, true, 4);
            const int low = state.getProperty (PresetManager::playLowProp, -1), high = state.getProperty (PresetManager::playHighProp, -1);
            juce::PopupMenu m;
            m.addSectionHeader ("Recommended range" + (low >= 0 && high >= low ? ": " + juce::MidiMessage::getMidiNoteName (low, true, true, 4) + " - "
                                                                              + juce::MidiMessage::getMidiNoteName (high, true, true, 4) : juce::String()));
            m.addItem (1, "Range starts at " + name);
            m.addItem (2, "Range ends at " + name);
            m.addItem (3, "Only " + name);
            m.addItem (4, "Clear range", low >= 0);
            m.addSeparator();
            m.addItem (5, "Edit play hint...", (bool) onEditHint);
            m.addSeparator();
            m.addSectionHeader ("PC keyboard: " + pcSummary());
            m.addItem (6, "PC keyboard starts at " + juce::MidiMessage::getMidiNoteName (firstWhite (note), true, true, 4) + " (key A)");
            m.addItem (7, "Keys: A row = white, Q row = black, Z/X octave, N/M velocity, 1-9 favorites", false, false);
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(),
                             [safe = juce::Component::SafePointer<NoteKeyboard> (this), note, low, high] (int id)
                             {
                                 if (safe == nullptr || id == 0) return;
                                 auto set = [&] (int lo, int hi)
                                 {
                                     safe->state.setProperty (PresetManager::playLowProp, lo, nullptr);
                                     safe->state.setProperty (PresetManager::playHighProp, hi, nullptr);
                                 };
                                 // Un extremo nuevo conserva el otro; si queda al revés, el rango se reduce a esa tecla
                                 if (id == 1) set (note, high >= note ? high : note);
                                 else if (id == 2) set (low >= 0 && low <= note ? low : note, note);
                                 else if (id == 3) set (note, note);
                                 else if (id == 4) set (-1, -1);
                                 else if (id == 5 && safe->onEditHint) safe->onEditHint();
                                 else if (id == 6)
                                 {
                                     safe->state.setProperty (pcBaseProp, firstWhite (note), nullptr);
                                     if (safe->onPcKeysChanged) safe->onPcKeysChanged (safe->pcSummary());
                                 }
                             });
            return false; // el clic derecho no toca la nota
        }

        // Además, la tecla bajo el ratón muestra su nombre al momento, como los Do (que JUCE rotula siempre)
        void drawWhiteNote (int note, juce::Graphics& g, juce::Rectangle<float> area, bool isDown, bool isOver,
                            juce::Colour lineColour, juce::Colour textColour) override
        {
            if (outsideRange (note))
            {
                g.setColour (juce::Colour (0xffd8d8d8)); // gris claro sobre el blanco de la tecla
                g.fillRect (area);
            }
            juce::MidiKeyboardComponent::drawWhiteNote (note, g, area, isDown, isOver, lineColour, textColour);
            scaleMark (note, g, area.withTrimmedBottom (16.0f));
            if (isOver && getWhiteNoteText (note).isEmpty())
            {
                g.setColour (textColour);
                g.setFont (labelFont());
                g.drawText (juce::MidiMessage::getMidiNoteName (note, true, true, 4), area.withTrimmedLeft (1.0f).withTrimmedBottom (2.0f),
                            juce::Justification::centredBottom, false);
            }
        }
        // Negras: en blanco dentro de la propia tecla (fuera de ella quedaría sobre las blancas vecinas, que no se repintan al
        // salir el ratón), ajustado a su ancho y en dos líneas si no cabe ("C#" / "4")
        void drawBlackNote (int note, juce::Graphics& g, juce::Rectangle<float> area, bool isDown, bool isOver, juce::Colour fill) override
        {
            juce::MidiKeyboardComponent::drawBlackNote (note, g, area, isDown, isOver, outsideRange (note) ? fill.brighter (0.5f) : fill);
            scaleMark (note, g, area.withTrimmedBottom (4.0f));
            if (isOver)
            {
                g.setColour (juce::Colours::white);
                g.setFont (labelFont());
                const auto name = juce::MidiMessage::getMidiNoteName (note, true, false, 4) + "\n"
                                + juce::String (note / 12 - 1); // octava con C4 = 60
                g.drawFittedText (name, area.reduced (1.0f, 3.0f).toNearestInt(), juce::Justification::centredBottom, 2, 0.6f);
            }
        }
        juce::Font labelFont() const
        {
            return juce::Font (juce::FontOptions (juce::jmin (12.0f, getKeyWidth() * 0.9f))).withHorizontalScale (0.8f);
        }

        // Teclas de la escala (pie del teclado, Mode Round o Filter): un punto al pie de cada tecla de la escala, mayor en la
        // raíz. Colores fijos, como el teclado (no se tiñe con el skin). scaleInfo: máscara de 12 bits por clase de nota
        // absoluta (bit 0 = C; 0 = sin escala) y clase de la raíz
        std::function<std::pair<int, int>()> scaleInfo;
        void scaleMark (int note, juce::Graphics& g, juce::Rectangle<float> area)
        {
            if (! scaleInfo) return;
            const auto [mask, rootPc] = scaleInfo();
            if (mask == 0 || ((mask >> (note % 12)) & 1) == 0) return;
            const auto isRoot = note % 12 == rootPc;
            const auto d = juce::jmin (area.getWidth() * (isRoot ? 0.55f : 0.4f), isRoot ? 8.0f : 6.0f);
            g.setColour (isRoot ? juce::Colour (0xffe08a20) : juce::Colour (0xff42a2c8));
            g.fillEllipse (juce::Rectangle<float> (d, d).withCentre ({ area.getCentreX(), area.getBottom() - d }));
        }

    private:
        void valueTreePropertyChanged (juce::ValueTree&, const juce::Identifier& id) override
        {
            if (id == PresetManager::playLowProp || id == PresetManager::playHighProp)
                repaint();
            else if (id == pcBaseProp || id == pcVelocityProp)
                remapPcKeys();
        }

        // Tecla blanca de la nota, o la blanca anterior si es negra
        static int firstWhite (int note)
        {
            while (note > 0 && juce::MidiMessage::isMidiNoteBlack (note)) --note;
            return note;
        }

        // Tecla por su posición física (código de escaneo de un teclado PC: 0x27 y 0x28 tras la L, 0x1A tras la P). En Windows,
        // JUCE traduce un carácter con VkKeyScan según la distribución activa (juce_Windowing_windows.cpp, isKeyCurrentlyDown):
        // ';' en un teclado español es Mayús + coma y sonaría con la tecla de la coma. Con la tecla virtual de esa posición
        // (marca extendedKeyModifier = 0x10000, juce_Windowing_windows.cpp:681) suena la tecla que hay ahí: Ñ y ´ en español,
        // ; y ' en inglés. Fuera de Windows, el carácter de la distribución inglesa
        static juce::KeyPress physicalKey (int scanCode, char fallback)
        {
           #if JUCE_WINDOWS
            if (const auto vk = MapVirtualKeyW ((unsigned int) scanCode, 1 /* MAPVK_VSC_TO_VK */); vk != 0)
                return juce::KeyPress ((int) vk | 0x10000, 0, 0);
           #else
            juce::ignoreUnused (scanCode);
           #endif
            return juce::KeyPress (fallback, 0, 0);
        }

        void remapPcKeys()
        {
            // Suelta las notas del teclado del PC antes de cambiar el mapa (JUCE buscaría la nota en el mapa nuevo y la antigua
            // se quedaría sonando); focusLost es la vía pública a resetAnyKeysInUse
            juce::MidiKeyboardComponent::focusLost (juce::Component::focusChangedDirectly);
            clearKeyMappings();
            pcKeys.clear();
            setKeyPressBaseOctave (0); // la "posición" de cada tecla es directamente su nota MIDI
            // Blancas: A S D F G H J K L y las dos siguientes (Ñ y ´ en español); negras: la tecla de arriba entre cada par
            const std::array<juce::KeyPress, 11> whites { juce::KeyPress ('a', 0, 0), { 's', 0, 0 }, { 'd', 0, 0 }, { 'f', 0, 0 }, { 'g', 0, 0 },
                                                          { 'h', 0, 0 }, { 'j', 0, 0 }, { 'k', 0, 0 }, { 'l', 0, 0 }, physicalKey (0x27, ';'),
                                                          physicalKey (0x28, '\'') };
            const std::array<juce::KeyPress, 10> gaps { juce::KeyPress ('w', 0, 0), { 'e', 0, 0 }, { 'r', 0, 0 }, { 't', 0, 0 }, { 'y', 0, 0 },
                                                        { 'u', 0, 0 }, { 'i', 0, 0 }, { 'o', 0, 0 }, { 'p', 0, 0 }, physicalKey (0x1A, '[') };
            auto note = firstWhite (pcBase());
            int prev = -1;
            for (size_t i = 0; i < whites.size() && note < 128; ++i)
            {
                setKeyPressForNote (whites[i], note);
                pcKeys.push_back (whites[i]);
                if (prev >= 0 && note - prev == 2)
                {
                    setKeyPressForNote (gaps[i - 1], prev + 1);
                    pcKeys.push_back (gaps[i - 1]);
                }
                prev = note;
                note += juce::MidiMessage::isMidiNoteBlack (note + 1) ? 2 : 1;
            }
            setVelocity ((float) pcVelocity() / 127.0f, true); // el ratón sigue dando velocidad por la altura del clic
        }
        std::vector<juce::KeyPress> pcKeys; // teclas con nota en el mapa actual
        juce::ValueTree state;
        std::function<void()> onEditHint;
    };
    // Teclado en ventana propia (modo Floating): otro teclado sobre el mismo MidiKeyboardState del procesador, con su pie
    // (Transpose y escala: otra ScaleBar sobre los mismos parámetros) debajo, como acoplado
    struct KeyboardWindow : PinnableWindow
    {
        KeyboardWindow (juce::MidiKeyboardState& state, APVTS& s, juce::LookAndFeel& laf, std::function<void()> onClose)
            : PinnableWindow ("KoniSynth Keyboard", Skin::c (0xff1b1f24), juce::DocumentWindow::closeButton),
              keys (state, juce::MidiKeyboardComponent::horizontalKeyboard), bar (s), closed (std::move (onClose))
        {
            body.setLookAndFeel (&laf); // fuera del editor no hereda su LookAndFeel
            body.addAndMakeVisible (keys);
            body.addAndMakeVisible (bar);
            body.onResize = [this]
            {
                auto r = body.getLocalBounds();
                bar.setBounds (r.removeFromBottom (30));
                keys.setBounds (r);
                keys.setKeyWidth ((float) keys.getWidth() / 52.0f); // ~4 octavas y media visibles
            };
            body.setSize (1100, 140);
            setContentNonOwned (&body, true);
            setResizable (true, true);
            setResizeLimits (400, 110, 3000, 430);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }
        ~KeyboardWindow() override { body.setLookAndFeel (nullptr); }
        void closeButtonPressed() override { if (closed) closed(); }
        struct Body : juce::Component
        {
            std::function<void()> onResize;
            void resized() override { if (onResize) onResize(); }
        };
        Body body;
        NoteKeyboard keys;
        ScaleBar bar;
        std::function<void()> closed;
    };
    NumpadKeys numpadKeys { koni }; // la escuchan el editor y sus ventanas flotantes, que se destruyen antes
    std::unique_ptr<KeyboardWindow> floatingKeyboard;

    // Teclado que recibe el teclado del PC (el flotante si está abierto) cuando no tiene el foco; nadie si se está escribiendo
    // en un campo de texto o si ya lo tiene
    NoteKeyboard* pcKeyboardTarget()
    {
        if (dynamic_cast<juce::TextEditor*> (juce::Component::getCurrentlyFocusedComponent()) != nullptr)
            return nullptr;
        auto* kb = floatingKeyboard != nullptr ? &floatingKeyboard->keys : (keyboard.isShowing() ? &keyboard : nullptr);
        return kb != nullptr && ! kb->hasKeyboardFocus (false) ? kb : nullptr;
    }

    // Superficie del motor en ventana propia (modo Floating de PAD): redimensionable, encima solo con la chincheta; al
    // cerrar vuelve abajo
    struct SurfaceWindow : PinnableWindow
    {
        SurfaceWindow (const juce::String& name, std::unique_ptr<juce::Component> body, int w, int h, std::function<void()> onClose)
            : PinnableWindow (name, Skin::c (0xff1b1f24), juce::DocumentWindow::closeButton), closed (std::move (onClose))
        {
            body->setSize (w, h);
            setContentOwned (body.release(), true);
            setResizable (true, true);
            setResizeLimits (300, 80, 3000, 1200);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }
        void closeButtonPressed() override { if (closed) closed(); }
        std::function<void()> closed;
    };
    // Pad de KEYS: la banda no crece, el pad flota por arriba sobre el rack, como las capas de PLAY. Fondo opaco: el piano sigue
    // debajo, tapado, y así el teclado del PC conserva a quién tocar
    struct KeysPad : juce::Component
    {
        static constexpr int preferredHeight = 200 + PadControls::stripHeight;

        explicit KeysPad (std::unique_ptr<juce::Component> surface) : pad (std::move (surface))
        {
            setOpaque (true);
            addAndMakeVisible (*pad);
            shadow.setOwner (this);
        }
        void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
        void resized() override { pad->setBounds (getLocalBounds()); }
        std::unique_ptr<juce::Component> pad;
        juce::DropShadower shadow { juce::DropShadow (juce::Colours::black.withAlpha (0.7f), 12, { 0, -3 }) };
    };
    std::unique_ptr<KeysPad> keysPad; // nulo: se ve el piano
    int keysPadEngine = -1;
    bool keysPadFloats = false;
    int keysWindowGrowth = 0; // px que creció la ventana de KEYS para el pad
    std::unique_ptr<SurfaceWindow> floatingPad;
    int floatingPadEngine = -1;
    std::unique_ptr<GroupTab> padTab;
    juce::TextButton optionsButton { "Options" }; // solo standalone: sustituye al de la ventana de JUCE
    juce::Component::SafePointer<juce::Component> hookedWindow, hookedOptions, hookedNotification;
    PresetBar presetBar;
    std::unique_ptr<SourceTabs> sourceTabs; // contiene osc, wavetableSection, sampleSection y stringSection (se crea en el constructor)
    std::unique_ptr<SourceTabs> osc2Tabs, osc3Tabs; // oscilador, Wavetable y Sample de Osc 2 / Osc 3 (Noise es un bloque aparte)
    Visualizer scope;
    std::unique_ptr<VisualizerWindow> displayWindow;
    BpmDisplay bpmDisplay { koni };
    WaveView waveView { koni }; // antes que waveSection (cuerpo de la sección): se destruye después
    // Displays de las pestañas Wavetable, Sample y Math Model (cuerpo de sus secciones; antes que ellas: se destruyen después)
    WavetableView wtView { koni, KoniSynthProcessor::wtMain }, osc2WtView { koni, KoniSynthProcessor::wtOsc2 },
                  osc3WtView { koni, KoniSynthProcessor::wtOsc3 };
    SampleWaveView sampleWaveView { koni, SampleIds::of (KoniSynthProcessor::sourceSample) }, // showInfo: Osc 2 / Osc 3 (constructor)
                   osc2SmpView { koni, SampleIds::of (KoniSynthProcessor::osc2Sample) },
                   osc3SmpView { koni, SampleIds::of (KoniSynthProcessor::osc3Sample) };
    MathMiniView mathView { koni };
    SignalStrip signalStrip { koni }; // tira del recorrido de la señal (todos los motores)
    PresetBar::IconButton wavePin { PresetBar::IconButton::Icon::pin, "Pin" }; // fija Wave a la izquierda del rack (wavePinned)
    FilterView filterView { koni };   // antes que filter (cuerpo lateral de la sección): se destruye después
    EnvView filterEnvView { koni.apvts, "filterAttack", "filterDecay", "filterSustain", "filterRelease" }; // ídem, envolventes
    EnvView ampEnvView { koni.apvts, "attack", "decay", "sustain", "release" };
    StageEnvView pitchEnvView { koni.apvts, EngineEnv::synthPitch() };
    // Envolventes de los motores emulados (ModViews.h, EngineEnv)

    // Curvas de transferencia: saturación por voz (módulo Saturation), Crush y Tube
    ShaperView voiceSatView { koni.apvts, Shapers::voiceSat() }, crushView { koni.apvts, Shapers::crush() }, tubeView { koni.apvts, Shapers::tube() };
    EqCurve eqMiniCurve { koni.apvts, true }; // curva del EQ en su bloque (UI/EqPanel.h)
    TransferCurve compCurve { koni, false };  // curva y medidor del compresor en su bloque (UI/DynamicsPanel.h), sin el limitador
    // ENSEMBLE: modo del chorus y velocidad del Leslie como teclas en el panel (Juno-60: Chorus I / II; Leslie: conmutador
    // Stop / Chorale / Tremolo), no como desplegable
    SegmentedChoice chorusModeKeys { koni.apvts, "chorusMode", { "I", "II", "I+II", "ENS" } };
    SegmentedChoice leslieSpeedKeys { koni.apvts, "leslieSpeed", { "STOP", "CHORALE", "TREMOLO" } };
    // Pantallas de los módulos de efectos (UI/FxViews.h)
    FormantView formantView { koni };
    TransientView transView { koni };
    ScHpfView scHpfView { koni };
    NeedleVu compVu { koni, [this] { return koni.compressor.meterGr.load (std::memory_order_relaxed); } };
    FxStack compStack { compCurve, compVu, 0.58f };
    EchoView echoView { koni };
    PlateView plateView { koni };
    FshiftView fshiftView { koni };
    OutputMeters outputMeters { koni };
    Section meterSection { "Meters" };
    FxDecor springTankDecor { FxDecor::Kind::springTank }, cassetteDecor { FxDecor::Kind::cassette };
    // Voices del VL-1 (cabecera, a la derecha de Poly): slider horizontal de 2 a 16, con su menú (reset, valor, MIDI Learn)
    SlideSwitch noisePathSwitch { koni.apvts, "noisePath", "Pre", "Post" };         // Path de Noise: 0 = Pre, a la izquierda
    SlideSwitch satPosSwitch { koni.apvts, "voiceSatPos", "Pre-filter", "Post-filter", true };     // Position de Saturation: 1 = Pre-filter, a la izquierda
    ParamToggle drumCh10Toggle { koni.apvts, "drumCh10", "GM channel 10" };     // antes que drumSection
    ParamToggle omniFreeToggle { koni.apvts, "rhythmFree", "Free run" };        // antes que omniSection
    // Paneles de aparato: solo existen mientras su motor está elegido (LazyPanel, Widgets.h; los crea y destruye updateMode)
    LazyPanel<AnsRack> ansRack; // el ANS en su bloque: mandos, placa, registros y herramientas (UI/AnsPanel.h)
    // Paneles de conexiones (UI/PatchBay.h): el del complejo (dentro de su sección) y el de los destinos de los LFO
    PatchBay complexBay { koni.apvts, complexPatch (koni.apvts) };
    PatchBay lfoBay { koni.apvts, lfoPatch (koni.apvts, [this] { return engine == 0; }) };
    Section lfoPatchSection { "Mod Patch" };
    ModSourceBar modBar { koni.apvts }; // barra MOD de fuentes: fija con el Synth acoplado, fila en la ventana flotante
    std::array<unsigned, Params::liveVoices> lastVoiceTick {}; // updateRings: contador de cada voz en el fotograma anterior
    std::array<int, Params::liveVoices> voiceQuiet {};         // fotogramas seguidos sin avanzar
    LfoView lfoView { koni.apvts, false }, lfo2View { koni.apvts, true }; // ídem, LFO 1 y LFO 2
    LazyPanel<GusPanel> gusPanel; // antes que gusSection (componente de la sección): se destruye después
    Fm1Device fm1Device { koni }; // antes que fm1Section (cuerpo de la sección): se destruye después
    juce::ComboBox dx7VoiceBox; // igual, antes que fmSection
    juce::ComboBox fm1FirmwareBox; // ídem, antes que fm1Section
    static constexpr int fm1NoneId = 100000; // "None" en fm1FirmwareBox (los firmwares van de 1 a n)
    juce::Array<juce::File> fm1BoxFiles;
    std::unique_ptr<MissingFrame> fm1Missing; // sin ningún .fwsc que elegir
    int fm1BoxTicks = 0;
    int shownDx7Bank = -1;
    LazyPanel<Dx7Panel> dx7Panel; // ídem con fmSection (cuerpo de la sección)
    LazyPanel<PolivoksPanel> polivoksPanel; // ídem con pvSection
    LazyPanel<DrumKitPanel> drumKitPanel;   // ídem con drumKitSection
    LazyPanel<Vl1Panel> vl1Panel; // ídem con vl1Section
    LazyPanel<ChipPanel> chipPanel; // ídem con chipSection
    LazyPanel<MegaDrivePanel> megaDrivePanel; // ídem con mdSection
    LazyPanel<SnesPanel> snesPanel;           // ídem con snesSection
    LazyPanel<N64Panel> n64Panel;             // ídem con n64Section
    LazyPanel<MinimoogPanel> minimoogPanel;   // ídem con mmSection
    LazyPanel<AelitaPanel> aelitaPanel;       // ídem con aelitaSection
    LazyPanel<AlisaPanel> alisaPanel;         // ídem con alisaSection
    LazyPanel<BassStationPanel> bassStationPanel; // ídem con bassStationSection
    LazyPanel<DdspBoards> ddspPanel; // ídem con el del DDSP
    std::weak_ptr<DdspUi::PanelState> ddspShared;
    LazyPanel<OplBoardPanel> oplBoardPanel;   // ídem con oplSection
    LazyPanel<Mt32Panel> mt32Panel;           // ídem con mt32Section
    DrumStepLeds drumLeds { koni }; // ídem con drumPatternSection
    std::vector<std::unique_ptr<FloatWindow>> blockWindows; // tras las secciones y el LED: se destruyen antes que ellos
    std::vector<std::unique_ptr<PanelWindow>> panelWindows; // diálogos desacoplados (floatPanel); se cierran con el editor
    std::unique_ptr<MidiMusicPlayer> midiPlayer;               // reproductor flotante (UI/MidiMusicPlayer.h); se cierra con el editor
    // Contenido de la ventana flotante del motor: barra MOD (Synth) + rack con scroll horizontal (layoutEngineFloat)
    struct EngineFloatBody : juce::Component
    {
        std::function<void()> onResize;
        void resized() override { if (onResize) onResize(); }
    };
    EngineFloatBody engineFloatBody;
    SmoothViewport engineFloatView;
    juce::Component engineFloatRows;
    std::unique_ptr<FloatWindow> bpmWindow, engineWindow;
    std::vector<Section*> engineWindowSecs; // secciones que tiene la ventana del motor (para detectar cambio de motor)
    juce::Point<int> engineWindowPos;
    Section osc { "Oscillator" }, filter { "Filter" }, master { "Master" }, lfo { "LFO 1" },
            echo { "Echo" }, crushSection { "Crush" }, phaserSection { "Phaser" }, lfo2Section { "LFO 2" },
            formantSection { "Formant" }, ambient { "Plate Reverb" }, tube { "Tube" }, thereminSection { "Theremin" },
            chorusSection { "Chorus" }, mediaSection { "Media" }, complexSection { "Complex Oscillator" },
            osc2Section { "Osc 2" }, osc3Section { "Osc 3" }, osc2WtSection { "Osc 2 Wavetable" }, osc3WtSection { "Osc 3 Wavetable" },
            osc2SmpSection { "Osc 2 Sample" }, osc3SmpSection { "Osc 3 Sample" }, noiseSection { "Noise" }, vl1Section { "Casio VL-1" },
            sampleSection { "Sample" },
            filterEnvSection { "Filter Envelope" }, ampEnvSection { "Amp Envelope / VCA" }, controllerSection { "Voice MIDI Control" },
            satSection { "Saturation" },
            stringSection { "Math Model" }, wavetableSection { "Wavetable" },
            styloSection { "Dubreq Stylophone" }, omniSection { "Suzuki Omnichord" },
            drumSection { "Drum Kit" }, drumPatternSection { "Rhythm Library" },
            fmSection { "Yamaha DX7 (FM 6-Op)" }, chipSection { "Nintendo 8-Bit/DPCM" },
            pvSection { "Polivoks" }, ansSection { "ANS" },
            mdSection { "Sega Mega Drive" }, snesSection { "Nintendo SNES" },
            n64Section { "Nintendo 64" }, oplSection { "Yamaha OPL" }, mt32Section { "Roland MT-32" }, gusSection { "Gravis UltraSound" }, fm1Section { "M-VAVE FM-1" },
            mmSection { "Minimoog Model D" }, aelitaSection { "Aelita" }, alisaSection { "Alisa" },
            bassStationSection { "Novation Bass Station Rack" }, ddspSection { "DDSP Neural Network" },
            flangerSection { "Flanger" }, fshiftSection { "Freq Shifter" }, leslieSection { "Leslie" }, springSection { "Spring Reverb" }, eqSection { "Equalizer" },
            transSection { "Transient" }, deessSection { "De-esser" }, sidechainSection { "Sidechain" }, compSection { "Compressor" }, limiterSection { "Limiter" },
            ampSection { "Amplifier" }, waveSection { "Wave" };
    DdspTabs ddspTabs { koni.apvts.state, ddspSection, ddspPanel }; // contiene ddspSection
    Section drumKitSection { "Drum Machine" }; // Drum Machine con panel de kit (TR-808, CR-78, Mini Pops 7): ver drumKitPanelShown
    std::unique_ptr<PanelDialog> panel;
    juce::Component::SafePointer<ParamPanel> paramPanel; // el último diálogo de parámetros abierto (nulo al cerrarse)
    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<Overlay> overlay;
    std::unique_ptr<Overlay> agentAsk;                              // pregunta que abre la sesión del agente
    AgentCard agentCard { koni.agentSession, koni.midiLearn };      // tarjeta central de la sesión (UI/AgentCard.h)
    NoteKeyboard keyboard;
    ScaleBar scaleBar { koni.apvts }; // pie del teclado: Transpose y escala (UI/ScaleBar.h)
    PlayDock playDock { koni, [this] { openSequencerPanel(); } }; // baldosas ARP / SEQ / CHORD y sus capas (UI/PlayDock.h)
    XyPad pad; // el del panel del Theremin
    StylophonePad styloPad;
    ThereminPanel thereminPanel { koni.apvts };   // mandos del Theremin con la estética del aparato
    StylophonePanel styloPanel { koni.apvts };    // 1968 / S-1 / Gen X-2
    LazyPanel<OmnichordPanel> omniPanel;          // OM-27 / OM-84 (solo con el Omnichord elegido)
    int shownStyloModel = -1;
    bool shownDrumPanel = false; // updateMode: la Drum Machine mostraba el panel de kit
    int engine = 0; // 0 Synth, 1 Theremin, 2 Casio VL-1, 3 Stylophone, 4 Omnichord, 5 Drum Machine, 6 FM 6-Op, 7 8-Bit/DPCM, 8 Polivoks, 9 ANS
    juce::ParameterAttachment engineAttachment; // declarado al final: su callback usa todo lo anterior

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KoniSynthEditor)
};
