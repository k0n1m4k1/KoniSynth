// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

// UI: diálogo superpuesto al editor (oscurece el fondo; panel con mensaje, campo de texto opcional y 1–2 botones).
// Es un componente hijo del editor: funciona igual en standalone y en cualquier host, con la UI escalada.
// Return = aceptar, Escape = cancelar. Lo posee quien lo abre (unique_ptr): si ese componente se destruye, el diálogo
// también. Al cerrar avisa de forma asíncrona (nunca dentro de su propio onClick), y el dueño puede destruirlo entonces.

// Etiquetas de un preset (diálogo Edit preset / Save As): un botón por etiqueta que se enciende y se apaga, en filas que
// se reparten el ancho, y un campo "New tag" para crear una. Clic derecho en una etiqueta propia: renombrarla o borrarla en
// todos los presets (onRename / onDelete, al momento: no esperan al OK del diálogo)
class TagPicker : public juce::Component
{
public:
    std::function<bool (const juce::String&)> isCustom;            // las propias se pueden renombrar y borrar
    std::function<void (const juce::String& from, const juce::String& to)> onRename;
    std::function<void (const juce::String& tag)> onDelete;

    TagPicker()
    {
        newTag.setTextToShowWhenEmpty ("New tag", Skin::white().withAlpha (0.4f));
        newTag.onReturnKey = [this] { addTyped(); };
        addButton.setButtonText ("Add");
        addButton.onClick = [this] { addTyped(); };
        addAndMakeVisible (newTag);
        addAndMakeVisible (addButton);
    }

    void setTags (const juce::StringArray& all, const juce::StringArray& selected)
    {
        buttons.clear();
        for (const auto& t : all)
            add (t, selected.contains (t));
        for (const auto& t : selected) // las del preset que no están en la lista (no debería pasar: allTags las recoge)
            if (! all.contains (t)) add (t, true);
        resized();
    }

    juce::StringArray selected() const
    {
        juce::StringArray out;
        for (const auto& b : buttons)
            if (b->getToggleState()) out.add (b->getButtonText());
        return out;
    }

    // Alto que necesita con ese ancho (filas de botones + campo)
    int heightFor (int width) const { return layout (width, false) + 8 + 26; }

    void resized() override
    {
        const auto h = layout (getWidth(), true);
        auto row = juce::Rectangle<int> (0, h + 8, getWidth(), 26);
        addButton.setBounds (row.removeFromRight (60));
        row.removeFromRight (6);
        newTag.setBounds (row);
    }

    void styleField (juce::TextEditor& f) const
    {
        f.setColour (juce::TextEditor::backgroundColourId, Skin::black());
        f.setColour (juce::TextEditor::textColourId, Skin::white());
        f.setColour (juce::TextEditor::outlineColourId, Skin::white().withAlpha (0.35f));
        f.setColour (juce::TextEditor::focusedOutlineColourId, Skin::accent());
        f.setColour (juce::CaretComponent::caretColourId, Skin::white());
        f.applyColourToAllText (Skin::white());
    }
    void style() { styleField (newTag); }

private:
    // Coloca los botones en filas (doLayout) y devuelve el alto ocupado
    int layout (int width, bool doLayout) const
    {
        const juce::Font font (juce::FontOptions (13.0f));
        int x = 0, y = 0;
        constexpr int h = 24, gap = 5;
        for (const auto& b : buttons)
        {
            const auto w = juce::roundToInt (juce::GlyphArrangement::getStringWidth (font, b->getButtonText())) + 20;
            if (x > 0 && x + w > width) { x = 0; y += h + gap; }
            if (doLayout) b->setBounds (x, y, std::min (w, width), h);
            x += w + gap;
        }
        return buttons.empty() ? 0 : y + h;
    }

    void add (const juce::String& tag, bool on)
    {
        auto b = std::make_unique<TagButton> (*this);
        b->setButtonText (tag);
        b->setClickingTogglesState (true);
        b->setToggleState (on, juce::dontSendNotification);
        b->setColour (juce::TextButton::buttonOnColourId, Skin::accent());
        b->setTooltip (isCustom && isCustom (tag) ? "Your own tag. Right-click to rename it or delete it from every preset."
                                                  : "Predefined tag.");
        addAndMakeVisible (*b);
        buttons.push_back (std::move (b));
    }

    void addTyped()
    {
        const auto t = newTag.getText().removeCharacters (";\t\r\n").trim().substring (0, 40);
        newTag.clear();
        if (t.isEmpty()) return;
        for (const auto& b : buttons)
            if (b->getButtonText().equalsIgnoreCase (t)) { b->setToggleState (true, juce::dontSendNotification); return; }
        add (t, true);
        resized();
        if (auto* p = getParentComponent()) p->resized();
    }

    // Clic derecho en una propia: Rename (pasa al campo; Add la renombra en todos los presets) o Delete
    struct TagButton : juce::TextButton
    {
        explicit TagButton (TagPicker& o) : owner (o) {}
        void mouseDown (const juce::MouseEvent& e) override
        {
            if (! e.mods.isPopupMenu() || ! owner.isCustom || ! owner.isCustom (getButtonText()))
                return juce::TextButton::mouseDown (e);
            juce::PopupMenu m;
            m.addItem (1, "Rename \"" + getButtonText() + "\"...");
            m.addItem (2, "Delete \"" + getButtonText() + "\" from every preset");
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                             [safe = juce::Component::SafePointer<TagButton> (this)] (int r)
                             {
                                 if (safe == nullptr) return;
                                 auto& o = safe->owner;
                                 const auto tag = safe->getButtonText();
                                 if (r == 1) o.startRename (tag);
                                 else if (r == 2 && o.onDelete) o.onDelete (tag);
                             });
        }
        TagPicker& owner;
    };

    void startRename (const juce::String& tag)
    {
        renaming = tag;
        newTag.setText (tag, false);
        newTag.grabKeyboardFocus();
        newTag.selectAll();
        addButton.setButtonText ("Rename");
        addButton.onClick = newTag.onReturnKey = [this]
        {
            const auto to = newTag.getText().removeCharacters (";\t\r\n").trim().substring (0, 40);
            const auto from = renaming;
            renaming.clear();
            newTag.clear();
            addButton.setButtonText ("Add");
            addButton.onClick = newTag.onReturnKey = [this] { addTyped(); };
            if (to.isNotEmpty() && to != from && onRename) onRename (from, to);
        };
    }

    std::vector<std::unique_ptr<TagButton>> buttons;
    juce::TextEditor newTag;
    juce::TextButton addButton;
    juce::String renaming;
};

class Overlay : public juce::Component
{
public:
    using Done = std::function<void (bool accepted, const juce::String& text, int choice)>;

    // anchor: cualquier componente del editor. text: valor inicial del campo (sin valor = sin campo de texto).
    // cancelText vacío = solo botón de aceptar.
    static std::unique_ptr<Overlay> create (juce::Component& anchor, const juce::String& title, const juce::String& message,
                                            std::optional<juce::String> text, const juce::String& okText,
                                            const juce::String& cancelText, Done done)
    {
        auto* editor = dynamic_cast<juce::AudioProcessorEditor*> (&anchor);
        if (editor == nullptr)
            editor = anchor.findParentComponentOfClass<juce::AudioProcessorEditor>();
        auto* parent = editor != nullptr ? static_cast<juce::Component*> (editor) : anchor.getTopLevelComponent();
        std::unique_ptr<Overlay> o (new Overlay (title, message, std::move (text), okText, cancelText, std::move (done)));
        parent->addAndMakeVisible (*o);
        o->setBounds (parent->getLocalBounds());
        o->styleField();
        o->focusInitial();
        return o;
    }

    // Campo de valor (Set value...): corto y alto, número en 26 px centrado y la unidad a su derecha en 20 px negrita.
    // unitText vacío = sin unidad (etiquetas, notas)
    void setValueField (const juce::String& unitText)
    {
        valueStyle = true;
        field.setFont (juce::FontOptions (26.0f));
        field.applyFontToAllText (juce::FontOptions (26.0f));
        field.setJustification (juce::Justification::centred);
        unit.setText (unitText, juce::dontSendNotification);
        unit.setFont (juce::FontOptions (20.0f, juce::Font::bold));
        unit.setColour (juce::Label::textColourId, Skin::white());
        unit.setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (unit);
        resized();
        repaint();
    }

    // Selector bajo el campo de texto (p. ej. la categoría del preset); el índice elegido llega a Done
    void setChoices (const juce::String& label, const juce::StringArray& items, int initialIndex)
    {
        choiceLabel.setText (label, juce::dontSendNotification);
        choice.addItemList (items, 1);
        choice.setSelectedItemIndex (juce::jlimit (0, items.size() - 1, initialIndex), juce::dontSendNotification);
        addAndMakeVisible (choiceLabel);
        addAndMakeVisible (choice);
        resized();
        repaint();
    }

    // Etiquetas del preset bajo el selector (TagPicker); las elegidas llegan a onTags justo antes de Done
    TagPicker& setTags (const juce::StringArray& all, const juce::StringArray& selected)
    {
        tagPicker.setTags (all, selected);
        tagPicker.style();
        tagLabel.setColour (juce::Label::textColourId, Skin::white());
        addAndMakeVisible (tagLabel);
        addAndMakeVisible (tagPicker);
        resized();
        repaint();
        return tagPicker;
    }
    std::function<void (const juce::StringArray&)> onTags;
    TagPicker& getTagPicker() { return tagPicker; } // para instalar isCustom / onRename / onDelete antes de setTags

    // Tercer botón, entre aceptar y cancelar (p. ej. Overwrite / Skip / Cancel): cierra con accepted = false y choice = -2
    void setExtraButton (const juce::String& text)
    {
        extra.setButtonText (text);
        extra.onClick = [this] { close (false, true); };
        addAndMakeVisible (extra);
        resized();
    }

    ~Overlay() override
    {
        if (auto* parent = getParentComponent())
            parent->removeChildComponent (this);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black.withAlpha (0.55f)); // negro fijo: en Modern, Skin::black() es el crema y aclaraba
        const auto p = panel().toFloat();
        Skin::dialogFace (g, p, 8.0f, getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId).brighter (0.15f));
        g.setColour (Skin::white().withAlpha (0.25f));
        g.drawRoundedRectangle (p, 0.0f, 1.0f);
        auto r = panel().reduced (16);
        g.setColour (Skin::white());
        g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
        g.drawText (title, r.removeFromTop (24), juce::Justification::left);
        g.setFont (juce::FontOptions (14.0f));
        if (valueStyle) // Set value: la línea del rango, centrada bajo el título, en 28 px (el doble del mensaje normal)
        {
            g.setFont (juce::FontOptions (28.0f));
            g.drawFittedText (message, r.removeFromTop (40), juce::Justification::centred, 1, 0.6f);
        }
        else
            g.drawFittedText (message, r.removeFromTop (60), juce::Justification::topLeft, 4); // hasta 4 líneas (aviso con ruta)
    }

    void resized() override
    {
        auto r = panel().reduced (16);
        r.removeFromTop (valueStyle ? 76 : 84); // Set value: título 24 + rango 40 + 12
        if (field.isVisible() && valueStyle)
        {
            // Número y unidad centrados como grupo: campo de 190 × 50 px y la unidad (su ancho + 8) a 10 px
            auto row = r.removeFromTop (50);
            const auto unitW = unit.getText().isEmpty() ? 0
                             : juce::roundToInt (juce::GlyphArrangement::getStringWidth (unit.getFont(), unit.getText())) + 8;
            const auto groupW = 190 + (unitW > 0 ? 10 + unitW : 0);
            auto group = row.withSizeKeepingCentre (groupW, 50);
            field.setBounds (group.removeFromLeft (190));
            if (unitW > 0)
                unit.setBounds (group.withTrimmedLeft (10));
            r.removeFromTop (14);
        }
        else if (field.isVisible())
        {
            field.setBounds (r.removeFromTop (28));
            r.removeFromTop (12);
        }
        if (choice.isVisible())
        {
            auto row = r.removeFromTop (28);
            choiceLabel.setBounds (row.removeFromLeft (80));
            choice.setBounds (row);
            r.removeFromTop (12);
        }
        if (tagPicker.isVisible())
        {
            tagLabel.setBounds (r.removeFromTop (20));
            tagPicker.setBounds (r.removeFromTop (tagPicker.heightFor (r.getWidth())));
            r.removeFromTop (12);
        }
        auto buttons = r.removeFromBottom (30);
        if (cancel.isVisible())
        {
            cancel.setBounds (buttons.removeFromRight (100));
            buttons.removeFromRight (8);
        }
        if (extra.isVisible())
        {
            extra.setBounds (buttons.removeFromRight (100));
            buttons.removeFromRight (8);
        }
        ok.setBounds (buttons.removeFromRight (100));
    }

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) { close (false); return true; }
        if (k == juce::KeyPress::returnKey) { close (true);  return true; }
        // (Return en el campo New tag lo atiende el campo: añade la etiqueta, no cierra)
        return true; // modal: no deja pasar teclas al teclado MIDI de pantalla
    }

    void mouseDown (const juce::MouseEvent&) override {} // bloquea clics al fondo

private:
    Overlay (const juce::String& t, const juce::String& m, std::optional<juce::String> text,
             const juce::String& okText, const juce::String& cancelText, Done d)
        : title (t), message (m), done (std::move (d))
    {
        setWantsKeyboardFocus (true);
        ok.setButtonText (okText);
        ok.onClick = [this] { close (true); };
        addAndMakeVisible (ok);
        if (cancelText.isNotEmpty())
        {
            cancel.setButtonText (cancelText);
            cancel.onClick = [this] { close (false); };
            addAndMakeVisible (cancel);
        }
        if (text.has_value())
        {
            field.setText (*text, false);
            field.onReturnKey = [this] { close (true); };
            field.onEscapeKey = [this] { close (false); };
            addAndMakeVisible (field);
        }
    }

    juce::Rectangle<int> panel() const
    {
        if (valueStyle)
            return getLocalBounds().withSizeKeepingCentre (460, 230);
        const auto w = tagPicker.isVisible() ? 580 : 480;
        const auto tags = tagPicker.isVisible() ? 32 + tagPicker.heightFor (w - 32) : 0;
        return getLocalBounds().withSizeKeepingCentre (w, (field.isVisible() ? 210 : 170) + (choice.isVisible() ? 40 : 0) + tags);
    }

    // Colores del campo, ya colgado del editor (en el constructor tomaba los del LookAndFeel por defecto de JUCE y el texto
    // salía blanco sobre el crema): fondo y texto del skin, borde y selección en el acento; se reaplican al texto ya escrito
    void styleField()
    {
        if (! field.isVisible())
            return;
        field.setColour (juce::TextEditor::backgroundColourId, Skin::black());
        field.setColour (juce::TextEditor::textColourId, Skin::white());
        field.setColour (juce::TextEditor::outlineColourId, Skin::white().withAlpha (0.35f));
        field.setColour (juce::TextEditor::focusedOutlineColourId, Skin::accent());
        field.setColour (juce::TextEditor::highlightColourId, Skin::accent().withAlpha (0.35f));
        field.setColour (juce::CaretComponent::caretColourId, Skin::white());
        field.applyColourToAllText (Skin::white());
    }

    void focusInitial()
    {
        if (field.isVisible())
        {
            field.grabKeyboardFocus();
            field.selectAll();
        }
        else
        {
            grabKeyboardFocus();
        }
    }

    void close (bool accepted, bool extraButton = false)
    {
        if (closing)
            return;
        closing = true;
        setVisible (false);
        const auto value = field.getText().trim();
        const auto chosen = extraButton ? -2 : choice.getSelectedItemIndex();
        if (accepted && tagPicker.isVisible() && onTags)
            onTags (tagPicker.selected());
        // Diferido: este método se llama desde el onClick de un botón propio y el dueño destruirá el diálogo
        juce::MessageManager::callAsync ([safe = SafePointer<Overlay> (this), accepted, value, chosen]
        {
            if (auto* o = safe.getComponent())
            {
                auto d = o->done; // copia: d puede destruir 'o'
                if (d)
                    d (accepted, value, chosen);
            }
        });
    }

    juce::String title, message;
    Done done;
    juce::TextEditor field;
    juce::Label unit;          // unidad junto al campo de valor (setValueField)
    bool valueStyle = false;   // Set value: campo corto y alto
    juce::Label choiceLabel;
    juce::ComboBox choice;
    juce::Label tagLabel { {}, "Tags:" };
    TagPicker tagPicker;
    juce::TextButton ok, cancel, extra;
    bool closing = false;
};
