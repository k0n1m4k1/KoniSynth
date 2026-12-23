// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

// Modo Mono / Legato del motor Synth: convierte el MIDI en una línea monofónica. Las teclas pulsadas se guardan en una pila
// (orden de pulsación) y suena la que elige la prioridad (Key Priority, 1.1.0): Last, la última pulsada (la de siempre; Pro-One,
// SH-101); Low, la más grave (Minimoog); High, la más aguda (ARP Odyssey, 2600). Si la elegida cambia -> note-on de la nueva
// (el sintetizador de una voz la roba; Legato no reinicia envolventes); si no cambia (Low y una tecla más aguda, p. ej.), nada.
// Soltar la nota que suena -> la que elige la prioridad entre las que quedan (note-on) o note-off si no queda ninguna.
// All Notes Off (CC 123) y All Sound Off (CC 120) vacían la pila y pasan: sin eso, soltar después una tecla que seguía en la
// pila volvía a disparar la anterior. Sin asignaciones (pila fija, buffer reservado).
struct MonoNoteFilter
{
    enum Priority { last = 0, low, high };

    void prepare() { out.ensureSize (1024); reset(); }
    void reset() { count = 0; sounding = -1; }

    void process (juce::MidiBuffer& midi, int priority)
    {
        out.clear();
        for (const auto m : midi)
        {
            const auto msg = m.getMessage();
            if (msg.isNoteOn())
            {
                remove (msg.getNoteNumber());
                if (count == (int) stack.size()) // pila llena (32 teclas): sale la más antigua
                    remove (stack[0].note);
                stack[(size_t) count++] = { msg.getNoteNumber(), msg.getVelocity() };
                // Last: la nueva suena siempre (aunque sea la misma tecla: redisparo); Low / High: solo si pasa a ser la elegida
                const auto k = choose (priority);
                if (priority == last || stack[(size_t) k].note != sounding)
                {
                    sounding = stack[(size_t) k].note;
                    out.addEvent (juce::MidiMessage::noteOn (msg.getChannel(), sounding, stack[(size_t) k].velocity), m.samplePosition);
                }
            }
            else if (msg.isNoteOff())
            {
                remove (msg.getNoteNumber());
                if (msg.getNoteNumber() != sounding)
                    continue;
                if (count > 0)
                {
                    const auto k = choose (priority);
                    sounding = stack[(size_t) k].note;
                    out.addEvent (juce::MidiMessage::noteOn (msg.getChannel(), sounding, stack[(size_t) k].velocity), m.samplePosition);
                }
                else
                {
                    sounding = -1;
                    out.addEvent (msg, m.samplePosition);
                }
            }
            else
            {
                if (msg.isAllNotesOff() || msg.isAllSoundOff())
                    reset();
                out.addEvent (msg, m.samplePosition);
            }
        }
        midi.swapWith (out);
    }

private:
    struct Held { int note; juce::uint8 velocity; };

    // Índice en la pila de la nota que debe sonar (count > 0)
    int choose (int priority) const
    {
        auto k = count - 1;
        if (priority == low || priority == high)
            for (int j = 0; j < count; ++j)
                if (priority == low ? stack[(size_t) j].note < stack[(size_t) k].note : stack[(size_t) j].note > stack[(size_t) k].note)
                    k = j;
        return k;
    }

    void remove (int note)
    {
        int j = 0;
        for (int k = 0; k < count; ++k)
            if (stack[(size_t) k].note != note)
                stack[(size_t) j++] = stack[(size_t) k];
        count = j;
    }

    std::array<Held, 32> stack {};
    int count = 0, sounding = -1; // sounding: nota que suena (-1 ninguna)
    juce::MidiBuffer out;
};
