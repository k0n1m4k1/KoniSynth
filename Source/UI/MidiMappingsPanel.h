// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Ventana MIDI Mappings (menú MIDI): todas las asignaciones de MIDI learn con su fuente, el mando y el nivel (Global, un
// motor o el preset actual; se cambia en la propia fila) y Remove. Las que no cuentan ahora (de otro motor, o tapadas por
// una de nivel más alto para el mismo mando) salen atenuadas. También las teclas del teclado numérico.
// Debajo, los presets MIDI: ficheros con las asignaciones globales y de motor (las del preset van con el preset de sonido)
// en la carpeta de presets del usuario, MIDI/<nombre>.xml. Load sustituye las globales y de motor; las del preset se quedan.
// Se incluye desde KoniSynth.cpp (mismo TU), antes de Editor.h.
#pragma once

class MidiMappingsPanel : public juce::Component, private juce::TableListBoxModel, private juce::Timer
{
public:
    explicit MidiMappingsPanel (KoniSynthProcessor& p) : koni (p), learn (p.midiLearn)
    {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (koni.apvts.getParameter ("engine")))
            engineNames = choice->choices;

        auto& h = table.getHeader();
        const auto colFlags = juce::TableHeaderComponent::visible | juce::TableHeaderComponent::resizable;
        h.addColumn ("Source", colSource, 100, 70, 200, colFlags);
        h.addColumn ("Control", colControl, 320, 120, 700, colFlags);
        h.addColumn ("Level", colLevel, 240, 140, 400, colFlags);
        h.addColumn ({}, colRemove, 90, 90, 90, juce::TableHeaderComponent::visible);
        table.setModel (this);
        table.setRowHeight (26);
        table.setColour (juce::ListBox::backgroundColourId, Skin::c (0xff17171b));
        addAndMakeVisible (table);

        help.setText ("Learn: right-click a control > MIDI Learn > this preset, this engine or all engines. When several "
                      "levels map the same control, the preset wins, then the engine, then global. Buttons and "
                      "switches also take a pad (its note) or a numpad key. Dimmed rows don't act now.",
                      juce::dontSendNotification);
        help.setJustificationType (juce::Justification::topLeft);
        help.setMinimumHorizontalScale (1.0f);
        addAndMakeVisible (help);

        removeAll.setTooltip ("Remove every MIDI assignment in this list (global, all engines and this preset).");
        removeAll.onClick = [this] { confirm ("Remove all MIDI assignments?", "Global, engine and preset assignments are removed.",
                                              [this] { learn.clearAllButPreset(); learn.clearScope (MidiLearn::scopePreset); }); };
        presetLabel.setText ("MIDI preset", juce::dontSendNotification);
        presetCombo.setTooltip ("Saved MIDI maps: the global and engine assignments, independent of the sound presets. "
                                "Folder: KoniSynth/Presets/MIDI.");
        loadButton.setTooltip ("Load the chosen MIDI preset: replaces the global and engine assignments (the preset ones stay).");
        saveButton.setTooltip ("Save the global and engine assignments as a MIDI preset.");
        deleteButton.setTooltip ("Delete the chosen MIDI preset file.");
        loadButton.onClick = [this] { loadPreset(); };
        saveButton.onClick = [this] { savePreset(); };
        deleteButton.onClick = [this] { deletePreset(); };
        for (auto* c : std::initializer_list<juce::Component*> { &removeAll, &presetLabel, &presetCombo, &loadButton, &saveButton, &deleteButton, &status })
            addAndMakeVisible (*c);

        refreshPresets();
        rebuild();
        startTimerHz (5); // asignaciones aprendidas o cambiadas en otro sitio (version)
    }

    ~MidiMappingsPanel() override { table.setModel (nullptr); }

    void paint (juce::Graphics& g) override { g.fillAll (Skin::c (0xff202026)); }

    void resized() override
    {
        auto r = getLocalBounds().reduced (12);
        help.setBounds (r.removeFromTop (40));
        r.removeFromTop (6);
        auto bottom = r.removeFromBottom (30);
        removeAll.setBounds (bottom.removeFromLeft (110));
        bottom.removeFromLeft (20);
        presetLabel.setBounds (bottom.removeFromLeft (80));
        presetCombo.setBounds (bottom.removeFromLeft (220));
        bottom.removeFromLeft (6);
        for (auto* b : { &loadButton, &saveButton, &deleteButton })
        {
            b->setBounds (bottom.removeFromLeft (90));
            bottom.removeFromLeft (6);
        }
        // Estado en su propia línea, a todo el ancho: en lo que sobraba a la derecha de los botones (~110 px) se cortaba
        // ("No MIDI assig...", y más aún "Can't write <ruta>")
        status.setBounds (r.removeFromBottom (22));
        r.removeFromBottom (6);
        table.setBounds (r);
    }

private:
    enum { colSource = 1, colControl, colLevel, colRemove };
    static constexpr int levelGlobalId = 1, levelPresetId = 2, levelEngineBase = 10; // ids del selector de nivel

    //==========================================================================
    // Filas: todas las asignaciones, ordenadas por nivel (preset, motor actual, global, otros motores) y mando

    void rebuild()
    {
        shownVersion = learn.version.load();
        rows = learn.entries();
        const auto engine = MidiLearn::engineScope (learn.currentEngine());
        const auto order = [engine] (int scope) { return scope == MidiLearn::scopePreset ? 0 : scope == engine ? 1 : scope == MidiLearn::scopeGlobal ? 2 : 3 + scope; };
        std::sort (rows.begin(), rows.end(), [&] (const MidiLearn::Entry& a, const MidiLearn::Entry& b)
        {
            if (order (a.scope) != order (b.scope)) return order (a.scope) < order (b.scope);
            return targetName (a.target).compareNatural (targetName (b.target)) < 0;
        });
        table.updateContent();
        table.repaint();
        status.setText (rows.empty() ? juce::String ("No MIDI assignments.")
                                     : juce::String (rows.size()) + " assignment" + (rows.size() == 1 ? "" : "s"), juce::dontSendNotification);
    }

    void timerCallback() override
    {
        const auto kit = learn.drumModelParam != nullptr ? (int) learn.drumModelParam->load() : 0;
        if (learn.version.load() != shownVersion || learn.currentEngine() != shownEngine || kit != shownKit)
        {
            shownEngine = learn.currentEngine();
            shownKit = kit; // los pulsadores de los demás kits salen atenuados
            rebuild();
        }
    }

    juce::String targetName (int t) const
    {
        if (MidiLearn::isAction (t))
            return MidiLearn::actionName (t - MidiLearn::actionBase);
        if (MidiLearn::isWheel (t))
            return MidiLearn::wheelName (t - MidiLearn::wheelBase);
        if (MidiLearn::isPanel (t))
            return MidiLearn::panelName (t - MidiLearn::panelBase);
        if (MidiLearn::isButton (t))
            return LearnButtons::displayName (learn.buttons.idOf (t - MidiLearn::buttonBase));
        if (MidiLearn::isFm1 (t))
        {
            const auto k = t - MidiLearn::fm1Base;
            return k < 14 ? "FM-1 key " + juce::String (k + 1)
                 : k < MidiLearn::fm1Master ? "FM-1 encoder " + juce::String (k - MidiLearn::fm1EncFirst + 1) : juce::String ("FM-1 MASTER");
        }
        const auto& all = koni.getParameters();
        return juce::isPositiveAndBelow (t, all.size()) ? all[t]->getName (80) : juce::String ("?");
    }

    juce::String scopeName (int scope) const
    {
        if (scope == MidiLearn::scopePreset) return "This preset";
        if (scope == MidiLearn::scopeGlobal) return "Global (all engines)";
        return "Engine: " + engineDisplayName (scope - 1, engineNames); // el nombre del selector de motor (Widgets.h)
    }

    // ¿Actúa ahora? (no es de otro motor ni de otro kit, y no la tapa otra de nivel más alto para el mismo mando)
    bool isActive (const MidiLearn::Entry& e) const { return learn.showing (e.target, MidiLearn::isNumpad (e)) == e; }

    int getNumRows() override { return (int) rows.size(); }

    void paintRowBackground (juce::Graphics& g, int row, int, int, bool selected) override
    {
        g.fillAll (Skin::c (selected ? 0xff2e4a5a : (row % 2 == 0 ? 0xff1b1b20 : 0xff17171b)));
    }

    void paintCell (juce::Graphics& g, int row, int column, int w, int h, bool) override
    {
        if (! juce::isPositiveAndBelow (row, (int) rows.size()))
            return;
        const auto& e = rows[(size_t) row];
        const auto alpha = isActive (e) ? 0.9f : 0.4f;
        g.setColour (juce::Colours::white.withAlpha (alpha));
        g.setFont (juce::FontOptions (14.0f));
        const auto text = column == colSource ? MidiLearn::sourceText (e) : column == colControl ? targetName (e.target) : juce::String();
        g.drawText (text, 6, 0, w - 8, h, juce::Justification::centredLeft, true);
    }

    juce::Component* refreshComponentForCell (int row, int column, bool, juce::Component* existing) override
    {
        if (column != colLevel && column != colRemove)
        {
            delete existing;
            return nullptr;
        }
        if (! juce::isPositiveAndBelow (row, (int) rows.size()))
        {
            delete existing;
            return nullptr;
        }
        const auto e = rows[(size_t) row];
        if (column == colRemove)
        {
            auto* b = dynamic_cast<juce::TextButton*> (existing);
            if (b == nullptr) { delete existing; b = new juce::TextButton ("Remove"); }
            b->setTooltip ("Remove this assignment.");
            b->onClick = [this, e] { learn.remove (e); };
            return b;
        }
        auto* c = dynamic_cast<juce::ComboBox*> (existing);
        if (c == nullptr)
        {
            delete existing;
            c = new juce::ComboBox();
        }
        c->onChange = nullptr;
        c->clear (juce::dontSendNotification);
        c->addItem (scopeName (MidiLearn::scopePreset), levelPresetId);
        c->addItem (scopeName (MidiLearn::scopeGlobal), levelGlobalId);
        c->addSeparator();
        for (int i = 0; i < engineNames.size() && i < MidiLearn::maxEngines; ++i)
            c->addItem (scopeName (i + 1), levelEngineBase + i);
        c->setSelectedId (e.scope == MidiLearn::scopePreset ? levelPresetId : e.scope == MidiLearn::scopeGlobal ? levelGlobalId
                                                                                                               : levelEngineBase + e.scope - 1,
                          juce::dontSendNotification);
        c->setTooltip ("Level of this assignment: this preset (saved with it), one engine, or all engines.");
        c->onChange = [this, c, e]
        {
            const auto id = c->getSelectedId();
            auto moved = e;
            moved.scope = id == levelPresetId ? MidiLearn::scopePreset : id == levelGlobalId ? MidiLearn::scopeGlobal : id - levelEngineBase + 1;
            if (moved.scope == e.scope)
                return;
            // Mover = quitar y asignar en el nivel nuevo (sustituye lo que allí tuviera ese mando o esa fuente)
            learn.remove (e);
            if (! learn.assign (moved))
            {
                learn.assign (e);
                status.setText ("No room for more assignments.", juce::dontSendNotification);
            }
        };
        return c;
    }

    //==========================================================================
    // Presets MIDI (KoniSynth/Presets/MIDI/<nombre>.xml): <KONIMIDIMAP formatVersion="1" pluginVersion="..."> con los MAP del
    // estado (KoniSynthProcessor::writeLearnMaps / readLearnMaps)

    static juce::File presetFolder() { return PresetManager::userDirectory().getChildFile ("MIDI"); }
    static constexpr const char* rootTag = "KONIMIDIMAP";

    void refreshPresets()
    {
        const auto current = presetCombo.getText();
        presetFiles = presetFolder().findChildFiles (juce::File::findFiles, false, "*.xml");
        std::sort (presetFiles.begin(), presetFiles.end(), [] (const juce::File& a, const juce::File& b)
                   { return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0; });
        presetCombo.clear (juce::dontSendNotification);
        for (int i = 0; i < presetFiles.size(); ++i)
            presetCombo.addItem (presetFiles[i].getFileNameWithoutExtension(), i + 1);
        for (int i = 0; i < presetFiles.size(); ++i)
            if (presetFiles[i].getFileNameWithoutExtension() == current)
                presetCombo.setSelectedId (i + 1, juce::dontSendNotification);
        presetCombo.setTextWhenNothingSelected (presetFiles.isEmpty() ? "(none saved)" : "Choose...");
        for (auto* b : { &loadButton, &deleteButton })
            b->setEnabled (! presetFiles.isEmpty());
    }

    juce::File chosenPreset() const
    {
        const auto i = presetCombo.getSelectedId() - 1;
        return juce::isPositiveAndBelow (i, presetFiles.size()) ? presetFiles[i] : juce::File();
    }

    void loadPreset()
    {
        const auto file = chosenPreset();
        if (file == juce::File())
            return status.setText ("Choose a MIDI preset first.", juce::dontSendNotification);
        const auto xml = juce::XmlDocument::parse (file);
        if (xml == nullptr || ! xml->hasTagName (rootTag))
            return status.setText ("Can't read " + file.getFileName() + ".", juce::dontSendNotification);
        learn.clearAllButPreset();
        const auto full = koni.readLearnMaps (*xml);
        status.setText ("Loaded " + file.getFileNameWithoutExtension() + (full > 0 ? " (" + juce::String (full) + " didn't fit)" : juce::String()),
                        juce::dontSendNotification);
    }

    void savePreset()
    {
        overlay = Overlay::create (*this, "Save MIDI preset", "Name of the MIDI map (global and engine assignments):",
                                   presetCombo.getText().isNotEmpty() ? presetCombo.getText() : juce::String ("My controller"), "Save", "Cancel",
            [this] (bool ok, const juce::String& text, int)
            {
                overlay.reset();
                const auto name = juce::File::createLegalFileName (text.trim());
                if (! ok || name.isEmpty())
                    return;
                const auto file = presetFolder().getChildFile (name + ".xml");
                const auto write = [this, file, name]
                {
                    juce::XmlElement xml (rootTag);
                    xml.setAttribute ("formatVersion", 1);
                    xml.setAttribute ("pluginVersion", JucePlugin_VersionString);
                    koni.writeLearnMaps (xml);
                    presetFolder().createDirectory();
                    const auto saved = xml.writeTo (file);
                    refreshPresets();
                    for (int i = 0; i < presetFiles.size(); ++i)
                        if (presetFiles[i] == file) presetCombo.setSelectedId (i + 1, juce::dontSendNotification);
                    status.setText (saved ? "Saved " + name : "Can't write " + file.getFullPathName(), juce::dontSendNotification);
                };
                if (file.existsAsFile())
                    confirm ("Replace " + name + "?", "A MIDI preset with that name exists.", write);
                else
                    write();
            });
    }

    void deletePreset()
    {
        const auto file = chosenPreset();
        if (file == juce::File())
            return;
        confirm ("Delete " + file.getFileNameWithoutExtension() + "?", "The MIDI preset file is deleted (the current assignments stay).",
                 [this, file]
                 {
                     file.deleteFile();
                     presetCombo.setSelectedId (0, juce::dontSendNotification);
                     refreshPresets();
                     status.setText ("Deleted " + file.getFileNameWithoutExtension(), juce::dontSendNotification);
                 });
    }

    void confirm (const juce::String& title, const juce::String& message, std::function<void()> then)
    {
        // (Overlay llama a una copia de este callback: cerrar el diálogo dentro de él es seguro)
        overlay = Overlay::create (*this, title, message, std::nullopt, "OK", "Cancel",
                                   [this, then = std::move (then)] (bool ok, const juce::String&, int)
                                   {
                                       overlay.reset();
                                       if (ok) then();
                                   });
    }

    KoniSynthProcessor& koni;
    MidiLearn& learn;
    juce::StringArray engineNames;
    std::vector<MidiLearn::Entry> rows;
    int shownVersion = -1, shownEngine = -1, shownKit = -1;
    juce::TableListBox table;
    juce::Label help, presetLabel, status;
    juce::TextButton removeAll { "Remove all" }, loadButton { "Load" }, saveButton { "Save As..." }, deleteButton { "Delete" };
    juce::ComboBox presetCombo;
    juce::Array<juce::File> presetFiles;
    std::unique_ptr<Overlay> overlay;
};
