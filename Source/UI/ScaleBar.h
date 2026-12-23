// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Pie del teclado: Transpose, Key (raíz), Scale, Mode (Off / Round / Filter) y Rounding, como parámetros (preset,
// automatización, menú de parámetro con MIDI Learn) y, a la derecha, las notas de la escala. Lo aplica Midi/ScaleQuantizer.h.
// A la izquierda, bajo las baldosas ARP / SEQ / CHORD, el interruptor que las conserva al cambiar de preset (ajuste global).
// Va siempre con el teclado: bajo él acoplado, plegado con él y en su ventana si flota (otra instancia, Editor.h). Se incluye desde KoniSynth.cpp (mismo TU)
class ScaleBar : public juce::Component, private juce::Timer
{
    // KEYS / PAD: qué hay encima del pie, el piano o el pad X/Y
    struct SurfaceSwitch : juce::ToggleButton
    {
        void paintButton (juce::Graphics& g, bool over, bool) override
        {
            SlideSwitch::drawSlide (g, getLocalBounds().toFloat(), { "KEYS", "PAD" }, getToggleState() ? 1 : 0, -1, over);
        }
    };

public:
    // Columna bajo las tres baldosas de PLAY: Transpose empieza donde la rueda PITCH (comprobado en UI/PlayDock.h)
    static constexpr int playColumn = 330;
    static constexpr int minWidth = playColumn + 834; // con los cinco controles de la escala enteros

    explicit ScaleBar (APVTS& st) : s (st)
    {
        keep.setButtonText ("Keep ARP, SEQ and CHORD across presets");
        keep.setTooltip ("On: loading another preset (or engine) changes the sound but leaves your arpeggiator, sequencer, chord and "
                         "tempo settings as they are. Saving a preset stores the ones you hear.\n"
                         "Off: each preset brings its own.\n"
                         "It is a global setting, not part of the preset. Default: off.");
        keep.setToggleState (PresetManager::keepPlaySetup.load(), juce::dontSendNotification);
        keep.onClick = [this]
        {
            PresetManager::keepPlaySetup = keep.getToggleState();
            if (auto config = openConfig())
                config->setValue ("keepPlaySetup", keep.getToggleState());
        };
        addAndMakeVisible (keep);
        transpose.setSliderStyle (juce::Slider::IncDecButtons);
        transpose.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 40, 20);
        transpose.setIncDecButtonsMode (juce::Slider::incDecButtonsDraggable_Horizontal);
        transpose.setViewportIgnoreDragFlag (true);
        transposeAttachment = std::make_unique<APVTS::SliderAttachment> (s, "keyTranspose", transpose);
        decorate ("keyTranspose", transpose);
        addAndMakeVisible (transpose);
        for (auto* c : { &root, &type, &mode, &rounding }) c->getProperties().set ("classic", true); // barra de escala: aspecto V4
        addCombo (root, "scaleRoot", rootAttachment);
        addCombo (type, "scaleType", typeAttachment);
        addCombo (mode, "scaleMode", modeAttachment);
        addCombo (rounding, "scaleRound", roundAttachment);
        for (auto* l : { &transposeLabel, &rootLabel, &typeLabel, &modeLabel, &roundLabel })
        {
            l->setFont (juce::FontOptions (11.0f, juce::Font::bold));
            l->setJustificationType (juce::Justification::centredRight);
            addAndMakeVisible (*l);
        }
        surfaceSwitch.setTooltip ("KEYS: the piano. PAD: an X/Y pad in its place, for any engine. The Theremin and the DDSP Neural Network show "
                                  "their own pad; in the other engines X plays notes and Y moves the mod wheel or a macro (right-click the pad).");
        addChildComponent (surfaceSwitch);
        startTimerHz (8);
    }

    // Solo en el pie del teclado acoplado: el flotante es siempre un piano
    void enableSurfaceSwitch (std::function<void (bool padWanted)> onChange)
    {
        surfaceSwitch.onClick = [this, onChange = std::move (onChange)] { onChange (surfaceSwitch.getToggleState()); };
        surfaceSwitch.setVisible (true);
        resized();
    }
    void showPadSelected (bool padShown) { surfaceSwitch.setToggleState (padShown, juce::dontSendNotification); }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour (Skin::c (0xff1b1f24));
        g.fillRoundedRectangle (r, 0.0f);
        g.setColour (Skin::c (0xff3a434d));
        g.drawRoundedRectangle (r.reduced (0.5f), 0.0f, 1.0f);
        g.drawVerticalLine (playColumn - 3, 5.0f, r.getBottom() - 5.0f); // separa el interruptor de la escala
        // Notas de la escala (o "every note" con Mode Off), en su raíz
        const auto sounds = CommonControls::keysPickSounds (s); // Drum Machine y partes de ritmo: no se transpone ni se ajusta
        const auto on = ! sounds && (int) s.getRawParameterValue ("scaleMode")->load() != ScaleQuantizer::off;
        juce::String text = sounds ? "KEYS PICK SOUNDS" : "ALL NOTES";
        if (on)
        {
            static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            const auto rootPc = (int) s.getRawParameterValue ("scaleRoot")->load();
            const auto m = ScaleQuantizer::mask ((int) s.getRawParameterValue ("scaleType")->load());
            juce::StringArray notes;
            for (int d = 0; d < 12; ++d)
                if ((m >> d) & 1u) notes.add (names[(rootPc + d) % 12]);
            text = notes.joinIntoString (" ");
        }
        g.setColour (Skin::white().withAlpha (on ? 0.85f : 0.45f));
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::plain));
        g.drawText (text, notesArea.toFloat(), juce::Justification::centredRight, true);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (6, 3);
        keep.setBounds (r.removeFromLeft (playColumn - 6).withTrimmedRight (8));
        const auto put = [&r] (juce::Label& l, int labelW, juce::Component& c, int w)
        {
            l.setBounds (r.removeFromLeft (labelW));
            r.removeFromLeft (6);
            c.setBounds (r.removeFromLeft (w));
            r.removeFromLeft (14);
        };
        put (transposeLabel, 70, transpose, 96);
        put (rootLabel, 30, root, 64);
        put (typeLabel, 42, type, 150);
        put (modeLabel, 40, mode, 80);
        put (roundLabel, 66, rounding, 90);
        if (surfaceSwitch.isVisible())
        {
            surfaceSwitch.setBounds (r.removeFromRight (surfaceSwitchWidth));
            r.removeFromRight (8);
        }
        notesArea = r;
    }

private:
    static constexpr int surfaceSwitchWidth = 124;

    void addCombo (juce::ComboBox& c, const char* id, std::unique_ptr<APVTS::ComboBoxAttachment>& att)
    {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter (id)))
            c.addItemList (choice->choices, 1);
        att = std::make_unique<APVTS::ComboBoxAttachment> (s, id, c);
        c.setViewportIgnoreDragFlag (true);
        decorate (id, c);
        addAndMakeVisible (c);
    }
    void decorate (const char* id, juce::Component& c)
    {
        if (auto* tc = dynamic_cast<juce::SettableTooltipClient*> (&c))
            tc->setTooltip (paramTooltip (s, id));
        menus.push_back (std::make_unique<ParamMenu> (s, id, c));
    }

    void timerCallback() override
    {
        // Otra instancia o el teclado flotante pueden haberlo cambiado
        keep.setToggleState (PresetManager::keepPlaySetup.load(), juce::dontSendNotification);
        // Rounding solo actúa en Round; las notas de la derecha siguen a raíz, escala y modo
        const auto m = (int) s.getRawParameterValue ("scaleMode")->load();
        const auto sounds = CommonControls::keysPickSounds (s); // toda la barra descansa
        const auto dim = [] (juce::Component& c, bool inert) { if (c.getAlpha() != (inert ? 0.35f : 1.0f)) c.setAlpha (inert ? 0.35f : 1.0f); };
        for (auto* c : std::initializer_list<juce::Component*> { &transpose, &root, &type, &mode, &transposeLabel, &rootLabel, &typeLabel, &modeLabel })
            dim (*c, sounds);
        dim (rounding, sounds || m != ScaleQuantizer::round);
        dim (roundLabel, sounds || m != ScaleQuantizer::round);
        const auto key = (sounds ? 100000 : 0) + m * 10000 + (int) s.getRawParameterValue ("scaleRoot")->load() * 100 + (int) s.getRawParameterValue ("scaleType")->load();
        if (key != lastKey) { lastKey = key; repaint(); if (onChanged) onChanged(); }
    }

public:
    std::function<void()> onChanged; // raíz, escala o modo cambiados: el editor repinta las marcas del teclado
    // Máscara de 12 bits por clase de nota absoluta (bit 0 = C) y raíz; máscara 0 con Mode Off
    static std::pair<int, int> info (APVTS& s)
    {
        if ((int) s.getRawParameterValue ("scaleMode")->load() == ScaleQuantizer::off || CommonControls::keysPickSounds (s)) return { 0, 0 };
        const auto rootPc = (int) s.getRawParameterValue ("scaleRoot")->load();
        const auto m = (int) ScaleQuantizer::mask ((int) s.getRawParameterValue ("scaleType")->load());
        const auto abs = ((m << rootPc) | (m >> (12 - rootPc))) & 0xfff; // rotación de los grados a la raíz
        return { abs, rootPc };
    }

private:

    APVTS& s;
    juce::ToggleButton keep;
    SurfaceSwitch surfaceSwitch;
    juce::Slider transpose;
    juce::ComboBox root, type, mode, rounding;
    juce::Label transposeLabel { {}, "TRANSPOSE" }, rootLabel { {}, "KEY" }, typeLabel { {}, "SCALE" }, modeLabel { {}, "MODE" },
                roundLabel { {}, "ROUNDING" };
    std::unique_ptr<APVTS::SliderAttachment> transposeAttachment;
    std::unique_ptr<APVTS::ComboBoxAttachment> rootAttachment, typeAttachment, modeAttachment, roundAttachment;
    std::vector<std::unique_ptr<ParamMenu>> menus; // tras los attachments: se destruyen antes
    juce::Rectangle<int> notesArea;
    int lastKey = -1;
};
