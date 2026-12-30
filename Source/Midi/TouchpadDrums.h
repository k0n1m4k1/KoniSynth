// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Toca la batería con los dedos de un panel táctil: cada uno da el golpe de la zona donde cae (Midi/TouchpadZones.h).
// Los golpes salen del hilo del lector, sin pasar por el de mensajes, que añadiría hasta un repintado de retraso
#pragma once

#include <map>

#include "TouchpadReader.h"
#include "TouchpadZones.h"

class TouchpadDrums : public Touchpad::Listener
{
public:
    // rule: si un golpe nuevo suena; se pregunta en el hilo del lector
    TouchpadDrums (juce::MidiKeyboardState& keyboardToPlay, std::function<bool()> rule)
        : keyboard (keyboardToPlay), mayPlay (std::move (rule))
    {
    }
    ~TouchpadDrums() override { releaseAll(); }

    // Hilo de mensajes. Los dedos ya apoyados siguen con su nota
    void setZones (const TouchpadZones& newZones)
    {
        const juce::ScopedLock guard (lock);
        zones = newZones;
    }

    void touchChanged (const Touchpad::Touch& touch) override
    {
        const juce::ScopedLock guard (lock);
        const auto held = heldNotes.find (touch.finger);
        if (! touch.isDown && held != heldNotes.end())
            release (held);
        else if (touch.isDown && held == heldNotes.end())
            strike (touch);
    }

    void touchesLost() override { releaseAll(); }

    void releaseAll()
    {
        const juce::ScopedLock guard (lock);
        while (! heldNotes.empty())
            release (heldNotes.begin());
    }

private:
    static constexpr int midiChannel = 1, noNote = -1;
    using HeldNotes = std::map<int, int>; // nota de cada dedo apoyado

    // Un dedo que se desliza a otra zona no la golpea: hay que levantarlo. Si no puede sonar se apunta igual, para que
    // no suene a mitad de camino cuando pueda
    void strike (const Touchpad::Touch& touch)
    {
        if (! mayPlay())
        {
            heldNotes[touch.finger] = noNote;
            return;
        }
        const auto place = zones.placeAt (touch.x, touch.y);
        const auto note = zones.at (place).note;
        heldNotes[touch.finger] = note;
        keyboard.noteOn (midiChannel, note, (float) zones.velocityAt (place, touch.x, touch.y) / 127.0f);
    }

    // Con dos dedos en la misma nota (un redoble), la suelta el último
    void release (HeldNotes::iterator held)
    {
        const auto note = held->second;
        heldNotes.erase (held);
        const auto isStillHeld = std::any_of (heldNotes.begin(), heldNotes.end(), [note] (const auto& other)
        {
            return other.second == note;
        });
        if (note != noNote && ! isStillHeld)
            keyboard.noteOff (midiChannel, note, 0.0f);
    }

    juce::MidiKeyboardState& keyboard;
    const std::function<bool()> mayPlay;
    juce::CriticalSection lock; // entre el hilo del lector y el de mensajes; el de audio no pasa por aquí
    TouchpadZones zones;
    HeldNotes heldNotes;
};
