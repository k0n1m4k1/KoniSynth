// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Asistente Controller Setup: recorre los controles asignables de un perfil (Midi/Controllers) y pide moverlos uno a uno;
// cada movimiento se asigna con el MIDI Learn de siempre (mismo almacenamiento, mismo aviso de CC 120-127 del editor), en
// el nivel global: el mapa del aparato vale para todos los motores (un preset o un motor pueden tener el suyo encima).
// Destinos: un parámetro, una acción ("action:record", stop, play, panic) o "tempo": el reloj interno (arpBpm) y, en los
// motores con reloj propio (VL-1, Omnichord, Drum Machine), el suyo, con la misma fuente a nivel de motor (manda sobre la
// global); es lo que muestra el visor BPM con cada motor.
// Se incluye desde KoniSynth.cpp (mismo TU), tras los demás paneles.
#pragma once

class ControllerSetupPanel : public juce::Component, private juce::Timer
{
public:
    ControllerSetupPanel (KoniSynthProcessor& p, const ControllerProfile& prof) : koni (p), profile (prof)
    {
        title.setText (profile.name, juce::dontSendNotification);
        title.setFont (juce::FontOptions (20.0f));
        addAndMakeVisible (title);
        notes.setText (profile.notes, juce::dontSendNotification);
        notes.setJustificationType (juce::Justification::topLeft);
        notes.setMinimumHorizontalScale (1.0f);
        addAndMakeVisible (notes);
        for (const auto* c : profile.learnable())
        {
            const juce::String id (c->paramId);
            auto& r = rows.emplace_back (std::make_unique<Row>());
            r->tempo = id == "tempo";
            juce::String name;
            if (id.startsWith ("action:"))
            {
                for (int k = 0; k < MidiLearn::numActions; ++k)
                    if (id.fromFirstOccurrenceOf (":", false, false) == MidiLearn::actionId (k))
                        r->paramIndex = MidiLearn::actionBase + k, name = MidiLearn::actionName (k);
            }
            else if (auto* param = koni.apvts.getParameter (r->tempo ? juce::String ("arpBpm") : id))
                r->paramIndex = param->getParameterIndex(), name = r->tempo ? juce::String ("Tempo (each engine's clock)") : param->getName (40);
            jassert (r->paramIndex >= 0);
            r->control.setText (c->name, juce::dontSendNotification);
            r->target.setText (name, juce::dontSendNotification);
            for (auto* l : { &r->control, &r->target, &r->cc })
                addAndMakeVisible (*l);
        }
        start.setTooltip ("Start: move each control when it is highlighted. Its MIDI CC is learned and assigned to the parameter or action shown.");
        skip.setTooltip ("Skip this control (keeps its current assignment).");
        clear.setTooltip ("Remove the global MIDI assignments of the parameters and actions in this list.");
        start.onClick = [this] { step = 0; arm(); };
        skip.onClick = [this] { if (step >= 0) { ++step; arm(); } };
        clear.onClick = [this]
        {
            stopLearning();
            step = -1;
            for (auto& r : rows)
            {
                koni.midiLearn.removeTarget (MidiLearn::scopeGlobal, r->paramIndex);
                if (r->tempo)
                    for (const auto& [engine, index] : engineClocks())
                        koni.midiLearn.removeTarget (MidiLearn::engineScope (engine), index);
            }
        };
        for (auto* b : { &start, &skip, &clear })
            addAndMakeVisible (*b);
        if (rows.empty()) // perfil sin controles asignables (Casio CT-S400): solo la configuración recomendada
            for (auto* b : { &start, &skip, &clear })
                b->setVisible (false);
        status.setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (status);
        startTimerHz (10);
        timerCallback();
    }

    ~ControllerSetupPanel() override { stopLearning(); }

    void paint (juce::Graphics& g) override
    {
        if (juce::isPositiveAndBelow (step, (int) rows.size()))
        {
            g.setColour (Skin::c (0xff42a2c8).withAlpha (0.3f));
            g.fillRoundedRectangle (rows[(size_t) step]->control.getBounds().getUnion (rows[(size_t) step]->cc.getBounds()).toFloat(), 0.0f);
        }
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (12);
        title.setBounds (r.removeFromTop (30));
        notes.setBounds (r.removeFromTop (70));
        r.removeFromTop (8);
        auto buttons = r.removeFromBottom (32);
        for (auto* b : { &start, &skip, &clear })
            b->setBounds (buttons.removeFromLeft (110).withTrimmedRight (10));
        status.setBounds (buttons);
        r.removeFromBottom (8);
        for (auto& row : rows)
        {
            auto line = r.removeFromTop (28);
            row->control.setBounds (line.removeFromLeft (180));
            row->target.setBounds (line.removeFromLeft (260));
            row->cc.setBounds (line);
        }
    }

private:
    struct Row
    {
        int paramIndex = -1; // índice del parámetro o destino de acción (MidiLearn::actionBase + k)
        bool tempo = false;  // la fuente aprendida se copia a los relojes propios de cada motor (engineClocks)
        juce::Label control, target, cc;
    };

    // Motores con reloj propio y el índice de su parámetro de tempo (el resto usa arpBpm; Displays.h, visor BPM)
    std::vector<std::pair<int, int>> engineClocks() const
    {
        std::vector<std::pair<int, int>> list;
        for (const auto& [engine, id] : { std::pair<int, const char*> { 2, "vl1Tempo" }, { 4, "omniTempo" }, { 5, "drumTempo" } })
            if (auto* param = koni.apvts.getParameter (id))
                list.push_back ({ engine, param->getParameterIndex() });
        return list;
    }

    // Tempo aprendido: la misma fuente, a nivel de cada motor con reloj propio
    void copyTempo (const Row& r)
    {
        const auto e = koni.midiLearn.find (MidiLearn::scopeGlobal, r.paramIndex);
        if (e.scope < 0)
            return;
        for (const auto& [engine, index] : engineClocks())
        {
            auto copy = e;
            copy.scope = MidiLearn::engineScope (engine);
            copy.target = index;
            koni.midiLearn.assign (copy);
        }
    }

    void arm()
    {
        if (juce::isPositiveAndBelow (step, (int) rows.size()))
            koni.midiLearn.startLearn (rows[(size_t) step]->paramIndex, MidiLearn::levelGlobal);
        else
            stopLearning();
        repaint();
    }

    void stopLearning()
    {
        // Solo cancela si el aprendizaje pendiente es de esta lista (no pisa un MIDI Learn pedido desde otro control)
        for (auto& r : rows)
        {
            auto expected = r->paramIndex;
            koni.midiLearn.learning.compare_exchange_strong (expected, -1);
        }
    }

    void timerCallback() override
    {
        // El hilo de audio pone learning a -1 al asignar: entonces pasa al siguiente control
        if (juce::isPositiveAndBelow (step, (int) rows.size()) && koni.midiLearn.learning.load() != rows[(size_t) step]->paramIndex)
        {
            if (rows[(size_t) step]->tempo)
                copyTempo (*rows[(size_t) step]);
            ++step;
            arm();
        }
        for (auto& r : rows)
        {
            const auto e = koni.midiLearn.find (MidiLearn::scopeGlobal, r->paramIndex);
            r->cc.setText (e.scope >= 0 ? MidiLearn::sourceText (e) : juce::String ("-"), juce::dontSendNotification);
        }
        const auto text = juce::isPositiveAndBelow (step, (int) rows.size()) ? "Move " + rows[(size_t) step]->control.getText() + " on the controller..."
                        : step >= (int) rows.size() ? juce::String ("Done. Assignments are saved with the plugin state.")
                                                    : juce::String ("Press Start to learn the controls in order.");
        status.setText (text, juce::dontSendNotification);
    }

    KoniSynthProcessor& koni;
    const ControllerProfile& profile;
    juce::Label title, notes, status;
    std::vector<std::unique_ptr<Row>> rows;
    juce::TextButton start { "Start" }, skip { "Skip" }, clear { "Clear" };
    int step = -1; // control pedido; -1 = parado; >= rows.size() = terminado
};
