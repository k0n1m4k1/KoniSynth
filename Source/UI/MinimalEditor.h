// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, tras UI/Editor.h, dentro de la misma unidad de compilación; usa sus declaraciones previas
// (KoniSynthEditor, PresetBar, PresetBrowser, Skin, KoniLookAndFeel). No es una cabecera independiente.
#pragma once

// MinimalDAW: ventana ligera para el DAW y el directo. Solo una cabecera: motor, preset (categoría, lista, anterior y
// siguiente), el navegador de presets desplegado bajo ella, PANIC y vuelta al editor completo. Sin edición y sin nada animado:
// no hay display, perillas ni teclado que repintar. El sonido, el estado, los presets y los ajustes son los mismos que con el
// editor completo (mismo procesador); lo que se carga de ficheros (ROM, samples, firmware) se prepara en el completo.
class MinimalDawView : public juce::Component
{
public:
    static constexpr int headerHeight = 56, browserHeight = 540, minBrowserHeight = 360, minWidth = 860, maxWidth = 2400;

    std::function<void()> onFullEditor;
    juce::ComponentBoundsConstrainer limits; // el editor raíz lo da al host: alto fijo sin navegador, libre con él

    explicit MinimalDawView (KoniSynthProcessor& p) : koni (p), presetBar (p.presetManager, false)
    {
        setLookAndFeel (&lookAndFeel);
        auto& s = p.apvts;
        title.setText ("KoniSynth", juce::dontSendNotification);
        title.setFont (juce::FontOptions (22.0f));
        title.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (title);
        version.setText (KONI_VERSION_LABEL, juce::dontSendNotification);
        version.setFont (juce::FontOptions (12.0f));
        version.setColour (juce::Label::textColourId, Skin::white().withAlpha (0.55f));
        version.setJustificationType (juce::Justification::bottomLeft);
        version.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (version);

        // Motor: el mismo desplegable agrupado que el editor completo; elegir un motor carga su preset representativo
        KoniSynthEditor::fillEngineCombo (engineCombo, s);
        engineCombo.setTooltip (paramTooltip (s, "engine"));
        engineCombo.getProperties().set ("classic", true);
        engineAttachment = std::make_unique<PickComboAttachment> (*s.getParameter ("engine"), engineCombo,
                                                                  [this] (int e) { KoniSynthEditor::loadRepresentativeOf (koni, e, -1); });
        addAndMakeVisible (engineCombo);

        presetBar.onBrowse = [this] { showBrowser (browser == nullptr); };
        addAndMakeVisible (presetBar);

        panicButton.setTooltip ("Panic: silences everything at once: all notes off, effect tails cleared, ARP and SEQ released, the "
                                "transport paused, and the rhythm of the current engine (Drum Machine, Omnichord, VL-1) stopped "
                                "until Play, another rhythm or the next note. Also MIDI CC 120. "
                                "Right-click: MIDI Learn (any button of your controller).");
        panicButton.learn = &p.midiLearn;
        panicButton.action = MidiLearn::actionPanic;
        panicButton.onClick = [&p] { p.requestPanic(); };
        addAndMakeVisible (panicButton);

        fullButton.setTooltip ("Full editor: every control of KoniSynth. The choice is remembered for the next windows.");
        fullButton.onClick = [this] { if (onFullEditor) onFullEditor(); };
        addAndMakeVisible (fullButton);

        limits.setSizeLimits (minWidth, headerHeight, maxWidth, headerHeight);
        setSize (1100, headerHeight);
    }

    ~MinimalDawView() override
    {
        browser.reset();
        engineAttachment.reset();
        setLookAndFeel (nullptr);
    }

    void paint (juce::Graphics& g) override
    {
        Skin::paintBackground (g, getLocalBounds(), juce::LookAndFeel_V4::getDarkColourScheme().getUIColour (juce::LookAndFeel_V4::ColourScheme::windowBackground));
        if (browser != nullptr)
        {
            g.setColour (Skin::white().withAlpha (0.12f));
            g.fillRect (0, headerHeight - 1, getWidth(), 1);
        }
    }

    void resized() override
    {
        auto row = getLocalBounds().removeFromTop (headerHeight).reduced (12, 12);
        title.setBounds (row.removeFromLeft (104));
        version.setBounds (row.removeFromLeft (64).withTrimmedBottom (6));
        row.removeFromLeft (8);
        fullButton.setBounds (row.removeFromRight (100));
        row.removeFromRight (8);
        panicButton.setBounds (row.removeFromRight (72));
        row.removeFromRight (14);
        engineCombo.setBounds (row.removeFromLeft (juce::jlimit (220, 300, row.getWidth() / 3)));
        row.removeFromLeft (14);
        presetBar.setBounds (row);
        if (browser != nullptr)
            browser->setBounds (getLocalBounds().withTrimmedTop (headerHeight).reduced (8, 6));
    }

private:
    // Navegador de presets bajo la cabecera (la ventana crece); se recoge con la lupa, Escape o al elegir con Enter
    void showBrowser (bool show)
    {
        if (show)
        {
            browser = std::make_unique<PresetBrowser> (koni);
            browser->onClose = [safe = SafePointer<MinimalDawView> (this)] { if (safe != nullptr) safe->showBrowser (false); };
            addAndMakeVisible (*browser);
            limits.setSizeLimits (minWidth, headerHeight + minBrowserHeight, maxWidth, headerHeight + 1400);
            setSize (getWidth(), headerHeight + browserHeight);
            browser->grabKeyboardFocus();
        }
        else
        {
            browser.reset();
            limits.setSizeLimits (minWidth, headerHeight, maxWidth, headerHeight);
            setSize (getWidth(), headerHeight);
        }
        repaint();
    }

    KoniSynthProcessor& koni;
    KoniLookAndFeel lookAndFeel; // primero: se destruye el último, cuando ningún componente lo usa
    juce::Label title, version;
    juce::ComboBox engineCombo;
    std::unique_ptr<PickComboAttachment> engineAttachment;
    PresetBar presetBar;
    MidiActionButton<juce::TextButton> panicButton { "PANIC" };
    juce::TextButton fullButton { "Full editor" };
    std::unique_ptr<PresetBrowser> browser;
};

// Editor raíz que da el plugin: contiene el editor completo (KoniSynthEditor) o MinimalDAW y cambia de uno a otro sin cerrar
// la ventana (en un host no se puede sustituir el editor que tiene abierto). La elección es global: clave minimalDaw de
// config.settings. Su tamaño y sus límites son los del contenido; el escalado del host se aplica aquí y lo heredan los dos.
class KoniEditorHost : public juce::AudioProcessorEditor, private juce::ComponentListener
{
public:
    explicit KoniEditorHost (KoniSynthProcessor& p) : AudioProcessorEditor (p), koni (p)
    {
        setResizable (true, false); // el contenido decide: el completo lleva su esquina de redimensionar
        show (openConfig()->getBoolValue ("minimalDaw", false));
    }

    ~KoniEditorHost() override
    {
        setConstrainer (&fallback); // antes de destruir el contenido: el host no debe ver sus límites ya destruidos
        if (body != nullptr) body->removeComponentListener (this);
        body.reset();
    }

    void resized() override
    {
        if (body != nullptr) body->setBounds (getLocalBounds());
    }

private:
    void show (bool minimal)
    {
        setConstrainer (&fallback);
        if (body != nullptr) body->removeComponentListener (this);
        body.reset(); // el anterior se destruye antes de crear el nuevo: no coinciden en memoria
        if (minimal)
        {
            auto view = std::make_unique<MinimalDawView> (koni);
            view->onFullEditor = [this] { switchTo (false); };
            setConstrainer (&view->limits);
            body = std::move (view);
        }
        else
        {
            auto editor = std::make_unique<KoniSynthEditor> (koni);
            editor->onMinimalMode = [this] { switchTo (true); };
            setConstrainer (editor->getConstrainer());
            body = std::move (editor);
        }
        addAndMakeVisible (*body);
        body->addComponentListener (this);
        setSize (body->getWidth(), body->getHeight());
        body->setTopLeftPosition (0, 0);
    }

    // Desde un botón o menú del propio contenido: se cambia después, fuera de su evento (no se destruye dentro de él)
    void switchTo (bool minimal)
    {
        if (auto config = openConfig())
        {
            config->setValue ("minimalDaw", minimal);
            config->saveIfNeeded();
        }
        juce::MessageManager::callAsync ([safe = SafePointer<KoniEditorHost> (this), minimal] { if (safe != nullptr) safe->show (minimal); });
    }

    // El contenido cambió de tamaño (su esquina, su menú de zoom o el navegador de MinimalDAW): la ventana lo sigue
    void componentMovedOrResized (juce::Component& c, bool, bool wasResized) override
    {
        if (&c == body.get() && wasResized && (c.getWidth() != getWidth() || c.getHeight() != getHeight()))
            setSize (c.getWidth(), c.getHeight());
    }

    KoniSynthProcessor& koni;
    juce::ComponentBoundsConstrainer fallback; // mientras se cambia de contenido
    std::unique_ptr<juce::Component> body;
};
