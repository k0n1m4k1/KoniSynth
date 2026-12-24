// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (tras UI/DdspPanel.h y UI/SourceTabs.h). No es una
// cabecera independiente.
#pragma once

//==============================================================================
// Los tres tableros del DDSP Neural Network en el mismo sitio. Existen los tres a la vez, para que el Reset del módulo y MIDI Learn
// alcancen todos sus mandos; solo se ve, y solo se refresca, el elegido
class DdspBoards : public juce::Component
{
public:
    DdspBoards (std::shared_ptr<DdspUi::PanelState> panelState, const DdspUi::Actions& actions)
        : boards { DdspUi::makeModelBoard (panelState, actions), DdspUi::makeArtBoard (panelState, actions), DdspUi::makePitchBoard (panelState, actions) }
    {
        for (auto& board : boards)
            addChildComponent (*board);
    }

    void show (int chosen)
    {
        for (size_t index = 0; index < boards.size(); ++index)
            boards[index]->setVisible ((int) index == chosen);
    }

    int indexOf (const juce::String& parameterId) const // el tablero que tiene su mando; -1, ninguno
    {
        for (size_t index = 0; index < boards.size(); ++index)
        {
            juce::StringArray ids;
            collectParamIds (*boards[index], ids);
            if (ids.contains (parameterId))
                return (int) index;
        }
        return -1;
    }

    void resized() override
    {
        for (auto& board : boards)
            board->setBounds (getLocalBounds());
    }

private:
    std::array<std::unique_ptr<DdspUi::Board>, 3> boards;
};

//==============================================================================
// Módulo del DDSP con una pestaña por tablero en su lado izquierdo, dibujadas como las de las fuentes del Synth (SourceTabs) y con
// el nombre en vertical, como las de los bloques. La elegida se guarda con el proyecto
class DdspTabs : public Section
{
public:
    DdspTabs (juce::ValueTree& projectState, Section& boardsModule, LazyPanel<DdspBoards>& lazyBoards)
        : Section ({}), state (projectState), module (boardsModule), panel (lazyBoards)
    {
        hideFrame();
        addAndMakeVisible (module);
        for (const auto* name : { "Model, Voice", "Articulation, Tone", "Pitch, Loudness, Ensemble" }) // tras el módulo: por encima
        {
            const auto index = (int) tabs.size();
            auto& tab = tabs.emplace_back (std::make_unique<Tab> (name));
            tab->setTooltip (juce::String (name) + ": click to show its controls. The three tabs play together.");
            tab->onClick = [this, index] { select (index); };
            addAndMakeVisible (*tab);
        }
        showSelected();
    }

    void showSelected() // también al crearse los tableros o cargarse un proyecto
    {
        const auto chosen = juce::jlimit (0, (int) tabs.size() - 1, (int) state.getProperty (tabProp, 0));
        for (size_t index = 0; index < tabs.size(); ++index)
            tabs[index]->setToggleState ((int) index == chosen, juce::dontSendNotification);
        module.setTitle ("DDSP Neural Network: " + tabs[(size_t) chosen]->getButtonText());
        if (auto* boards = panel.get())
            boards->show (chosen);
    }

    void reveal (const juce::String& parameterId) // abre la pestaña que tiene su mando, si alguna lo tiene
    {
        const auto* boards = panel.get();
        if (const auto index = boards != nullptr ? boards->indexOf (parameterId) : -1; index >= 0)
            select (index);
    }

    float layoutWeight() const override { return module.layoutWeight(); }
    float naturalWidth() const override { return module.naturalWidth() + (float) frameLeft; }

    void resized() override
    {
        module.setBounds (getLocalBounds().withTrimmedLeft (frameLeft));
        auto column = getLocalBounds().removeFromLeft (columnWidth).reduced (0, 8);
        const auto length = juce::jmin (longestTab, column.getHeight() / (int) tabs.size());
        for (auto& tab : tabs)
            tab->setBounds (column.removeFromTop (length).reduced (0, 1));
    }

private:
    static constexpr int columnWidth = 24, frameLeft = 16, longestTab = 190; // px; el marco empieza bajo la columna, como en SourceTabs
    static inline const juce::Identifier tabProp { "ddspTab" };

    struct Tab : juce::Button
    {
        explicit Tab (const juce::String& name) : juce::Button (name) {}

        void paintButton (juce::Graphics& g, bool isHighlighted, bool) override
        {
            constexpr float frameEdge = (float) frameLeft + 1.5f; // donde empieza la tarjeta del marco
            const auto isSelected = getToggleState();
            const juce::Rectangle<float> lying (0.0f, 0.0f, (float) getHeight(), (float) getWidth()); // tumbada; el giro la pone de pie
            g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi).translated (0.0f, (float) getHeight()));
            const auto shape = paintFolderTab (g, lying, frameEdge, isSelected, isHighlighted);
            g.setColour (Skin::white().withAlpha (isSelected ? 1.0f : 0.6f));
            g.setFont (juce::FontOptions (isSelected ? 14.0f : 13.0f));
            g.drawText (getButtonText(), shape, juce::Justification::centred, true);
        }
    };

    void select (int index)
    {
        state.setProperty (tabProp, index, nullptr);
        showSelected();
    }

    juce::ValueTree& state;
    Section& module;
    LazyPanel<DdspBoards>& panel;
    std::vector<std::unique_ptr<Tab>> tabs;
};
