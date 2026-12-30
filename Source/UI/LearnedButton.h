// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (tras UI/Widgets.h: addMidiLearnItems). No
// es una cabecera independiente.
#pragma once

//==============================================================================
// Lado de la interfaz de un pulsador asignable (Midi/LearnButtons.h): su menú contextual, si está esperando una fuente y
// lo que le ha llegado desde un pad, un pedal o el teclado numérico
class LearnedButton
{
public:
    LearnedButton (MidiLearn& midiLearn, const juce::String& kit, const juce::String& label)
        : learn (midiLearn), id (kit + "/" + label), index (learn.buttons.indexOf (id))
    {
        jassert (index >= 0); // kit sin dar de alta en LearnButtons::kitOf, o tabla llena
        if (index >= 0)
            learn.buttons.takeEvents (index); // lo pulsado antes de abrir el panel ya no cuenta
    }

    bool isLearning() const { return index >= 0 && learn.learning.load() == target(); }

    void showMenu (juce::Component& owner) const
    {
        if (index < 0)
            return;
        juce::PopupMenu menu;
        menu.addSectionHeader (LearnButtons::displayName (id));
        addMidiLearnItems (menu, learn, target());
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&owner).withMousePosition());
    }

    // Lo que sonaría al pulsarlo ahora (LearnButtons::Sound); vacío si la pulsación hace otra cosa
    void publish (const LearnButtons::Sound& sound)
    {
        if (index >= 0)
            learn.buttons.publish (index, sound);
    }

    LearnButtons::Events takeEvents()
    {
        if (index < 0)
            return {};
        return learn.buttons.takeEvents (index);
    }

private:
    int target() const { return MidiLearn::buttonBase + index; }

    MidiLearn& learn;
    juce::String id;
    int index = -1;
};
