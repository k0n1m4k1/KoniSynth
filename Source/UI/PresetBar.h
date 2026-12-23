// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

// Etiquetas en un diálogo: las propias se renombran o se borran al momento (en todos los presets) y la lista se rehace
// conservando lo marcado
static void hookTagPicker (TagPicker& picker, PresetManager& presets)
{
    picker.isCustom = [&presets] (const juce::String& t) { return presets.isCustomTag (t); };
    const auto redraw = [&picker, &presets] (juce::StringArray sel)
    {
        picker.setTags (presets.allTags(), sel);
        if (auto* p = picker.getParentComponent()) { p->resized(); p->repaint(); }
    };
    picker.onRename = [&picker, &presets, redraw] (const juce::String& from, const juce::String& to)
    {
        auto sel = picker.selected();
        if (presets.renameTag (from, to).failed()) return;
        if (const auto at = sel.indexOf (from); at >= 0) sel.set (at, to);
        sel.removeDuplicates (false);
        redraw (sel);
    };
    picker.onDelete = [&picker, &presets, redraw] (const juce::String& tag)
    {
        auto sel = picker.selected();
        if (presets.removeTag (tag).failed()) return;
        sel.removeString (tag);
        redraw (sel);
    };
}

// Diálogo Edit preset (barra de presets y navegador): nombre, categoría y etiquetas de un preset ya guardado, sin tocar su
// sonido. De fábrica, solo las etiquetas. slot: el diálogo abierto del dueño (se vacía al cerrarse)
static void openPresetEditor (juce::Component& anchor, PresetManager& presets, size_t index, std::unique_ptr<Overlay>& slot,
                              std::function<void (const juce::Result&)> finished)
{
    if (index >= presets.getPresets().size()) return;
    const auto p = presets.getPresets()[index];
    auto categories = presetCategories();
    if (p.category != "Init") categories.removeString ("Init"); // como Save As; un preset que ya es Init lo conserva
    auto tags = std::make_shared<juce::StringArray> (p.tags);
    auto done = [&slot, &presets, index, categories, tags, p, finished] (bool accepted, const juce::String& name, int choice)
    {
        slot.reset();
        if (! accepted) return;
        const auto category = p.factory ? juce::String() : categories[juce::jmax (0, choice)];
        finished (presets.editPreset (index, p.factory ? p.name : name, category, *tags));
    };
    if (p.factory)
        slot = Overlay::create (anchor, "Edit tags", "\"" + p.name + "\" is a factory preset: only its tags can be changed.",
                                std::nullopt, "OK", "Cancel", done);
    else
    {
        slot = Overlay::create (anchor, "Edit preset", "Preset name:", p.name, "OK", "Cancel", done);
        slot->setChoices ("Category:", categories, categories.indexOf (p.category));
    }
    slot->onTags = [tags] (const juce::StringArray& t) { *tags = t; };
    hookTagPicker (slot->getTagPicker(), presets);
    slot->setTags (presets.allTags(), p.tags);
}

// UI: selector de presets + Save / Save As / Edit / Delete. "*" tras el nombre = modificado sin guardar;
// volver a elegir el mismo preset en la lista descarta los cambios.
class PresetBar : public juce::Component, private juce::Timer
{
public:
    // canSave = false: sin Save, Save As, Rename ni Delete (MinimalDAW, UI/MinimalEditor.h, solo elige presets)
    explicit PresetBar (PresetManager& pm, bool canSave = true) : presets (pm), saving (canSave)
    {
        combo.setTextWhenNothingSelected ("(no preset)");
        for (auto* c : { &combo, &filterCombo }) c->getProperties().set ("classic", true); // barra superior: aspecto V4
        combo.onChange = [this]
        {
            if (const auto id = combo.getSelectedId(); id > 0)
            {
                if (auto r = presets.load (id - 1); r.failed())
                    showError (r.getErrorMessage());
                else if (presets.lastLoadNote.isNotEmpty())
                    showError (presets.lastLoadNote); // formato posterior o ajustes desconocidos
                refreshDisplay();
            }
        };

        combo.setTooltip ("Presets of the current engine: factory sounds and your own, grouped by category. A \"*\" after the "
                          "name means unsaved changes; choosing the same preset again discards them. Presets of every engine: "
                          "the preset browser (magnifier).");
        // Filtro: All, User (solo los presets de usuario, de cualquier categoría) y las categorías (Init y el resto alfabético)
        filterCombo.addItem ("All", 1);
        filterCombo.addItem ("User", kUserFilterId);
        for (int i = 0; i < presetCategories().size(); ++i)
            filterCombo.addItem (presetCategories()[i], i + 2);
        filterCombo.setSelectedId (1, juce::dontSendNotification);
        filterCombo.setTooltip ("Show only your own presets (User) or the presets of one category (Bass, Lead, Pad, Drums...).");
        filterCombo.onChange = [this] { rebuild(); };
        saveButton.setTooltip ("Save: overwrite the current user preset with the current settings.");
        saveAsButton.setTooltip ("Save As: save the current settings as a new user preset.");
        renameButton.setTooltip ("Edit the current preset: name, category and tags (factory presets: only the tags).");
        deleteButton.setTooltip ("Delete the current user preset.");
        prevButton.setTooltip ("Previous preset of the current engine (in the list order, within the category filter).");
        nextButton.setTooltip ("Next preset of the current engine (in the list order, within the category filter).");
        browseButton.setTooltip ("Preset browser: search, filter by category, engine or favorites, and listen with the arrow keys.");
        prevButton.onClick = [this] { step (-1); };
        nextButton.onClick = [this] { step (1); };
        browseButton.onClick = [this] { if (onBrowse) onBrowse(); };
        saveButton.onClick   = [this] { finish (presets.save()); };
        saveAsButton.onClick = [this] { saveAs(); };
        renameButton.onClick = [this] { rename(); };
        deleteButton.onClick = [this] { remove(); };

        for (auto* c : std::initializer_list<juce::Component*> { &filterCombo, &combo, &prevButton, &nextButton, &browseButton })
            addAndMakeVisible (*c);
        if (saving)
            for (auto* c : std::initializer_list<juce::Component*> { &saveButton, &saveAsButton, &renameButton, &deleteButton })
                addAndMakeVisible (*c);

        lastAnnounced = presets.currentIndex(); // el preset que ya estaba al abrir el editor no se anuncia
        rebuild();
        startTimerHz (5); // detecta cambios de potenciómetros para el "*"
    }

    // Lo instala el editor: el preset actual ha cambiado (desde la barra, el navegador, MIDI, el agente o el host); se
    // detecta en el temporizador, como mucho 200 ms después
    std::function<void (int index)> onPresetChanged;

    void resized() override
    {
        auto r = getLocalBounds();
        if (saving)
        for (auto* b : { &deleteButton, &renameButton, &saveAsButton, &saveButton })
        {
            b->setBounds (r.removeFromRight (34));
            r.removeFromRight (6);
        }
        browseButton.setBounds (r.removeFromLeft (30)); // lupa a la izquierda de la categoría
        r.removeFromLeft (4);
        filterCombo.setBounds (r.removeFromLeft (110));
        r.removeFromLeft (6);
        nextButton.setBounds (r.removeFromRight (26));
        prevButton.setBounds (r.removeFromRight (26));
        r.removeFromRight (4);
        combo.setBounds (r);
    }

    std::function<void()> onBrowse; // lo instala el editor: abre el navegador (UI/PresetBrowser.h)
    void askSaveAs() { saveAs(); } // Save As desde otro sitio (STORE del panel del DX7)

    // Ancho que necesita: 4 botones de icono (34 + 6) + lupa y categoría (30 + 4 + 110 + 6) + anterior / siguiente (4 + 26 + 26)
    // + selector de 280 px (el nombre de fábrica más largo, 25 caracteres con " *", mide ~205 px). El resto queda libre
    static constexpr int comboWidth = 280;
    static int preferredWidth() { return 4 * 40 + 150 + 56 + comboWidth; }

private:
    void timerCallback() override
    {
        if (presets.currentEngine() != shownEngine) // cambio de motor (selector, preset, host, agente): su lista, sin releer
            rebuild (false);                        // el disco (lo cargado no cambia los ficheros)
        else
            refreshDisplay();
    }

    // rescan: vuelve a leer los presets de usuario del disco (PresetManager::refresh); sin él, solo rellena la lista
    void rebuild (bool rescan = true)
    {
        if (rescan)
            presets.refresh();
        combo.clear (juce::dontSendNotification);

        // Solo los presets del motor actual (todos los motores: el navegador). Una sección por categoría (en el orden de
        // presetCategories): primero los de fábrica y después los de usuario, que llevan "(U)" tras el nombre. El filtro de
        // categoría deja una
        shownEngine = presets.currentEngine();
        const auto userOnly = filterCombo.getSelectedId() == kUserFilterId;
        const auto filter = filterCombo.getSelectedId() <= 1 || userOnly ? juce::String() : filterCombo.getText();
        const auto& list = presets.getPresets();
        for (const auto& category : presetCategories())
        {
            if (filter.isNotEmpty() && category != filter)
                continue;
            bool heading = false;
            for (const auto factory : { true, false })
            {
                if (userOnly && factory)
                    continue;
                // Orden alfabético dentro de cada grupo (natural: "Pad 2" antes que "Pad 10"); el id sigue siendo el índice
                std::vector<size_t> group;
                for (size_t i = 0; i < list.size(); ++i)
                    if (list[i].factory == factory && list[i].category == category && list[i].engine == shownEngine)
                        group.push_back (i);
                std::stable_sort (group.begin(), group.end(), [&list] (size_t a, size_t b)
                                  { return list[a].name.compareNatural (list[b].name) < 0; });
                if (! group.empty() && ! heading)
                {
                    combo.addSectionHeading (category);
                    heading = true;
                }
                for (const auto i : group) // id = índice + 1 (0 = sin selección)
                    combo.addItem (shownName ((int) i), (int) i + 1);
            }
        }

        lastIndex = -2; // fuerza el refresco
        refreshDisplay();
    }

    // Nombre en la lista: el de usuario con "(U)" detrás
    juce::String shownName (int index) const
    {
        const auto& p = presets.getPresets()[(size_t) index];
        return p.displayName() + (p.factory ? "" : " (U)");
    }

    void refreshDisplay()
    {
        const auto index = presets.currentIndex();
        if (index != lastAnnounced)
        {
            lastAnnounced = index;
            if (index >= 0 && onPresetChanged)
                onPresetChanged (index);
        }
        const auto dirty = presets.isDirty();
        if (index == lastIndex && dirty == lastDirty)
            return;
        lastIndex = index;
        lastDirty = dirty;

        if (index < 0)
            combo.setSelectedId (0, juce::dontSendNotification);
        else if (combo.indexOfItemId (index + 1) < 0) // oculto por el filtro de categoría
            combo.setText (shownName (index) + (dirty ? " *" : ""), juce::dontSendNotification);
        else if (dirty)
            combo.setText (shownName (index) + " *", juce::dontSendNotification);
        else
            combo.setSelectedId (index + 1, juce::dontSendNotification);

        const auto user = presets.currentIsUser();
        saveButton.setEnabled (user && dirty);
        renameButton.setEnabled (index >= 0); // de fábrica: solo las etiquetas
        deleteButton.setEnabled (user);
    }

    // Anterior / siguiente en el orden de la lista (con el filtro de categoría), con vuelta al principio
    void step (int delta)
    {
        std::vector<int> ids;
        for (int i = 0; i < combo.getNumItems(); ++i)
            if (const auto id = combo.getItemId (i); id > 0) ids.push_back (id);
        if (ids.empty()) return;
        const auto cur = presets.currentIndex() + 1;
        auto it = std::find (ids.begin(), ids.end(), cur);
        const auto pos = it == ids.end() ? (delta > 0 ? -1 : 0) : (int) (it - ids.begin());
        const auto next = ids[(size_t) ((pos + delta + (int) ids.size()) % (int) ids.size())];
        if (auto r = presets.load (next - 1); r.failed()) showError (r.getErrorMessage());
        else if (presets.lastLoadNote.isNotEmpty()) showError (presets.lastLoadNote);
        refreshDisplay();
    }

    juce::String currentName() const
    {
        const auto index = presets.currentIndex();
        return index >= 0 ? presets.getPresets()[(size_t) index].name : juce::String();
    }

    void saveAs()
    {
        // Categoría propuesta: la del preset actual (Init -> la del filtro, o Lead)
        auto categories = presetCategories();
        categories.removeString ("Init");
        const auto index = presets.currentIndex();
        auto current = index >= 0 ? presets.getPresets()[(size_t) index].category : juce::String();
        if (! categories.contains (current))
            current = categories.contains (filterCombo.getText()) ? filterCombo.getText() : juce::String ("Lead");

        // Etiquetas propuestas: las de síntesis del sonido actual (reglas de Factory.h) y las demás del preset del que parte
        auto suggested = presets.currentSynthesisTags();
        if (index >= 0)
            for (const auto& t : presets.getPresets()[(size_t) index].tags)
                if (! synthesisTagNames().contains (t)) suggested.addIfNotAlreadyThere (t);
        auto tags = std::make_shared<juce::StringArray> (suggested);
        open ("Save preset as", "Preset name:", presets.currentIsUser() ? currentName() : juce::String ("My Preset"), "OK", "Cancel",
              [this, categories, tags] (const juce::String& name, int choice)
              {
                  const auto category = categories[juce::jmax (0, choice)];
                  if (auto r = presets.validateName (name); r.failed())
                      return showError (r.getErrorMessage());
                  if (! presets.userPresetExists (name))
                      return finish (presets.saveAs (name, category, *tags));
                  confirm ("Overwrite \"" + name + "\"?", "Overwrite", [this, name, category, tags] { finish (presets.saveAs (name, category, *tags)); });
              });
        if (overlay != nullptr)
        {
            overlay->setChoices ("Category:", categories, categories.indexOf (current));
            overlay->onTags = [tags] (const juce::StringArray& t) { *tags = t; };
            hookTagPicker (overlay->getTagPicker(), presets);
            overlay->setTags (presets.allTags(), suggested);
        }
    }

    void rename()
    {
        if (const auto index = presets.currentIndex(); index >= 0)
            openPresetEditor (*this, presets, (size_t) index, overlay, [this] (const juce::Result& r) { finish (r); });
    }

    void remove()
    {
        confirm ("Delete \"" + currentName() + "\"? This cannot be undone.", "Delete", [this] { finish (presets.remove()); });
    }

    void finish (const juce::Result& r)
    {
        if (r.failed())
            showError (r.getErrorMessage());
        rebuild();
    }

    // Diálogos dentro del editor (Overlay), no ventanas modales del sistema. Antes: AlertWindow con
    // deleteWhenDismissed = false que nunca se ocultaba -> tras OK/Cancel el diálogo seguía en pantalla.
    void confirm (const juce::String& message, const juce::String& okText, std::function<void()> onOk)
    {
        open ("Preset", message, std::nullopt, okText, "Cancel", [onOk] (const juce::String&, int) { onOk(); });
    }

    void showError (const juce::String& message)
    {
        open ("Preset", message, std::nullopt, "OK", {}, nullptr);
    }

    // Un diálogo a la vez. Al cerrarse se destruye y, si se aceptó, se ejecuta onOk (que puede abrir otro diálogo)
    void open (const juce::String& title, const juce::String& message, std::optional<juce::String> text,
               const juce::String& okText, const juce::String& cancelText, std::function<void (const juce::String&, int)> onOk)
    {
        overlay = Overlay::create (*this, title, message, std::move (text), okText, cancelText,
            [this, onOk] (bool accepted, const juce::String& value, int choice)
            {
                overlay.reset();
                if (accepted && onOk)
                    onOk (value, choice);
            });
    }

    PresetManager& presets;
    const bool saving;
    juce::ComboBox filterCombo, combo;
    static constexpr int kUserFilterId = 1000; // "User" en filterCombo (las categorías usan 2..n + 1)
public:
    // Botones de icono (dibujados con Path): disquete, disquete con +, lápiz, papelera; flechas curvas de deshacer y
    // rehacer (también en la barra superior del editor)
    struct IconButton : juce::Button
    {
        enum class Icon { save, saveAs, rename, remove, undo, redo, prev, next, browse, midi, pin };
        IconButton (Icon i, const juce::String& name) : juce::Button (name), icon (i) {}

        void paintButton (juce::Graphics& g, bool highlighted, bool down) override
        {
            const auto r = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (Skin::c (0xff2c333b).brighter (down ? 0.2f : highlighted ? 0.1f : 0.0f));
            g.fillRoundedRectangle (r, 0.0f);
            // pin con el estado activo (getToggleState): en el color de acento
            const auto ink = icon == Icon::pin && getToggleState() ? Skin::accent() : Skin::white().withAlpha (isEnabled() ? 0.85f : 0.3f);
            const auto s = juce::jmin (r.getWidth(), r.getHeight()) * 0.55f;
            const auto b = juce::Rectangle<float> (s, s).withCentre (r.getCentre());
            g.setColour (ink);
            juce::Path p;
            switch (icon)
            {
                case Icon::save:
                case Icon::saveAs:
                {
                    // Disquete: cuerpo con esquina cortada, ventana de la chapa arriba y etiqueta abajo
                    p.startNewSubPath (b.getX(), b.getY());
                    p.lineTo (b.getRight() - s * 0.2f, b.getY());
                    p.lineTo (b.getRight(), b.getY() + s * 0.2f);
                    p.lineTo (b.getRight(), b.getBottom());
                    p.lineTo (b.getX(), b.getBottom());
                    p.closeSubPath();
                    g.strokePath (p, juce::PathStrokeType (1.4f));
                    g.fillRect (juce::Rectangle<float> (b.getX() + s * 0.25f, b.getY(), s * 0.42f, s * 0.3f));
                    g.drawRect (juce::Rectangle<float> (b.getX() + s * 0.18f, b.getY() + s * 0.55f, s * 0.64f, s * 0.38f), 1.2f);
                    if (icon == Icon::saveAs) // "+" en la esquina
                    {
                        const auto c = b.getBottomRight().translated (s * 0.1f, s * 0.05f);
                        g.setColour (Skin::c (0xff42a2c8));
                        g.fillRect (juce::Rectangle<float> (s * 0.5f, s * 0.14f).withCentre (c));
                        g.fillRect (juce::Rectangle<float> (s * 0.14f, s * 0.5f).withCentre (c));
                    }
                    break;
                }
                case Icon::rename:
                {
                    // Lápiz en diagonal: cuerpo y punta
                    p.addRectangle (-s * 0.12f, -s * 0.55f, s * 0.24f, s * 0.8f);
                    p.addTriangle (-s * 0.12f, s * 0.25f, s * 0.12f, s * 0.25f, 0.0f, s * 0.48f);
                    p.applyTransform (juce::AffineTransform::rotation (juce::MathConstants<float>::pi * 0.25f).translated (b.getCentreX(), b.getCentreY()));
                    g.fillPath (p);
                    break;
                }
                case Icon::remove:
                {
                    // Papelera: tapa con asa, cubeta y tres ranuras
                    g.fillRect (juce::Rectangle<float> (b.getX(), b.getY() + s * 0.12f, s, s * 0.1f));
                    g.fillRect (juce::Rectangle<float> (b.getCentreX() - s * 0.15f, b.getY(), s * 0.3f, s * 0.12f));
                    p.startNewSubPath (b.getX() + s * 0.1f, b.getY() + s * 0.28f);
                    p.lineTo (b.getX() + s * 0.2f, b.getBottom());
                    p.lineTo (b.getRight() - s * 0.2f, b.getBottom());
                    p.lineTo (b.getRight() - s * 0.1f, b.getY() + s * 0.28f);
                    g.strokePath (p, juce::PathStrokeType (1.4f));
                    for (int k = -1; k <= 1; ++k)
                        g.fillRect (juce::Rectangle<float> (b.getCentreX() + k * s * 0.2f - 0.6f, b.getY() + s * 0.42f, 1.2f, s * 0.45f));
                    break;
                }
                case Icon::undo:
                case Icon::redo:
                {
                    // Flecha curva: arco de 0,55·π a 1,75·π (abierto arriba a la izquierda) y punta en su extremo, que
                    // apunta a la izquierda; rehacer = espejo horizontal
                    const auto pi = juce::MathConstants<float>::pi;
                    const auto rad = s * 0.42f;
                    const auto c = b.getCentre().translated (0.0f, s * 0.06f);
                    p.addCentredArc (c.x, c.y, rad, rad, 0.0f, -0.55f * pi, 0.75f * pi, true);
                    const auto tip = c.translated (-rad * std::sin (0.55f * pi), -rad * std::cos (0.55f * pi));
                    juce::Path head;
                    head.addTriangle (tip.x - s * 0.24f, tip.y, tip.x + s * 0.08f, tip.y - s * 0.22f, tip.x + s * 0.08f, tip.y + s * 0.22f);
                    if (icon == Icon::redo)
                    {
                        const auto mirror = juce::AffineTransform::scale (-1.0f, 1.0f, b.getCentreX(), b.getCentreY());
                        p.applyTransform (mirror);
                        head.applyTransform (mirror);
                    }
                    g.strokePath (p, juce::PathStrokeType (1.6f));
                    g.fillPath (head);
                    break;
                }
                case Icon::prev:
                case Icon::next:
                {
                    // Triángulo: anterior a la izquierda, siguiente a la derecha
                    const auto l = icon == Icon::prev;
                    p.addTriangle (l ? b.getRight() - s * 0.2f : b.getX() + s * 0.2f, b.getY() + s * 0.1f,
                                   l ? b.getRight() - s * 0.2f : b.getX() + s * 0.2f, b.getBottom() - s * 0.1f,
                                   l ? b.getX() + s * 0.15f : b.getRight() - s * 0.15f, b.getCentreY());
                    g.fillPath (p);
                    break;
                }
                case Icon::pin:
                {
                    // Chincheta: cabeza, collar y aguja; suelta, tumbada 45°; fijada (toggle), vertical
                    p.addRoundedRectangle (-s * 0.22f, -s * 0.5f, s * 0.44f, s * 0.22f, 0.0f); // cabeza
                    p.addRectangle (-s * 0.12f, -s * 0.28f, s * 0.24f, s * 0.3f);                    // cuerpo
                    p.addRoundedRectangle (-s * 0.3f, 0.0f, s * 0.6f, s * 0.1f, 0.0f);          // collar
                    p.addRectangle (-s * 0.035f, s * 0.1f, s * 0.07f, s * 0.42f);                    // aguja
                    p.applyTransform (juce::AffineTransform::rotation (getToggleState() ? 0.0f : juce::MathConstants<float>::pi * 0.25f)
                                          .translated (b.getCentreX(), b.getCentreY()));
                    g.fillPath (p);
                    break;
                }
                case Icon::midi:
                {
                    // Conector DIN de 5 pines (MIDI): aro, cinco pines en arco de 180° y la muesca abajo
                    g.drawEllipse (b.reduced (0.5f), 1.4f);
                    const auto c = b.getCentre();
                    const auto rad = s * 0.3f, dot = juce::jmax (2.0f, s * 0.16f);
                    for (int k = 0; k < 5; ++k)
                    {
                        const auto a = juce::MathConstants<float>::pi * (1.0f + (float) k / 4.0f); // 180°..360°: arco superior
                        g.fillEllipse (juce::Rectangle<float> (dot, dot).withCentre ({ c.x + rad * std::cos (a), c.y + rad * std::sin (a) + s * 0.06f }));
                    }
                    g.fillRect (juce::Rectangle<float> (s * 0.18f, s * 0.12f).withCentre ({ c.x, b.getBottom() - s * 0.08f }));
                    break;
                }
                case Icon::browse:
                {
                    // Lupa: aro y mango
                    const auto rad = s * 0.32f;
                    const auto c = b.getCentre().translated (-s * 0.1f, -s * 0.1f);
                    g.drawEllipse (juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (c), 1.6f);
                    const auto d = rad * 0.7071f;
                    g.drawLine (c.x + d, c.y + d, b.getRight(), b.getBottom(), 2.2f);
                    break;
                }
            }
        }
        Icon icon;
    };

private:
    IconButton saveButton { IconButton::Icon::save, "Save" }, saveAsButton { IconButton::Icon::saveAs, "Save As" },
               renameButton { IconButton::Icon::rename, "Rename" }, deleteButton { IconButton::Icon::remove, "Delete" },
               prevButton { IconButton::Icon::prev, "Previous preset" }, nextButton { IconButton::Icon::next, "Next preset" },
               browseButton { IconButton::Icon::browse, "Browse presets" };
    std::unique_ptr<Overlay> overlay;
    int lastIndex = -2, lastAnnounced = -1, shownEngine = -1;
    bool lastDirty = false;
};
