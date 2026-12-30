// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

#include <optional>

//==============================================================================
// La mano sobre el pad X/Y (padX y padY; UI/XyPad.h) en los motores que se tocan por notas, como en un theremin.
// Altura: pulsa una nota y le suma un desvío continuo en semitonos, aparte de la rueda de pitch y de su Bend Range.
// Nivel: una ganancia a la salida del motor, antes de los efectos; a 0, la nota se suelta. Al soltar, desvío y nivel se
// quedan donde estaban, para que la caída no salte; vuelven a su reposo con la siguiente nota que no sea del pad. Solo
// la usa el hilo de audio
class PadHand
{
public:
    static constexpr float midiRange = 24.0f; // semitonos: el máximo del pitch bend por MIDI en MT-32, GUS y FM-1
    static constexpr int noNote = -1;
    static constexpr double longestTail = 2.0; // s: lo que se supone que puede durar la caída de una nota

    // Lo que abarca el pad de lado a lado, en semitonos MIDI. Lo eligen padLow y padHigh, de Do en Do: su opción 0 es
    // C-1, la nota 0, y la última C9, la 120. Al menos una octava
    struct Range
    {
        float low = 24.0f, high = 96.0f;

        static Range fromOctaves (int lowest, int highest)
        {
            const auto low = 12.0f * (float) lowest;
            return { low, std::max (low + 12.0f, 12.0f * (float) highest) };
        }
        float width() const { return high - low; }
        float pitchOf (float x) const { return low + x * width(); } // x de 0 a 1
        float positionOf (float pitch) const { return (pitch - low) / width(); }
    };

    // Nivel de una posición vertical (0..1) con la curva de volumen MIDI (40 log10 y: -12 dB a la mitad) y suelo de -60
    // dB. Abajo del todo no suena
    static double levelDb (float y)
    {
        if (y <= 0.0f)
            return -80.0;
        return std::max (-60.0, 40.0 * std::log10 ((double) std::min (y, 1.0f)));
    }

    static bool isInScale (int note, int mask) // máscara 0: todas
    {
        return mask == 0 || ((mask >> (note % 12)) & 1) != 0;
    }

    static int nearestInScale (float pitch, int mask)
    {
        const auto distance = [pitch] (int note) { return std::abs (pitch - (float) note); };
        auto best = noNote;
        for (int note = 0; note <= 127; ++note)
            if (isInScale (note, mask) && (best == noNote || distance (note) < distance (best)))
                best = note;
        return best;
    }

    struct Touch // el panel táctil (Midi/TouchHands.h), que lleva él sus notas
    {
        float offset = 0.0f, gain = 1.0f; // semitonos y ganancia
        bool jumps = false;               // sin suavizar: empieza una nota
    };

    struct Input
    {
        float pitch = 60.0f, y = 0.0f; // la mano: semitonos MIDI y 0..1
        int scaleMask = 0;           // la nota que se pulsa es de la escala: así Mode Round no la mueve
        float widestOffset = 0.0f;   // semitonos que puede deslizarse una nota
        bool hasOtherNotes = false;  // el bloque trae notas del teclado, del controlador o del .mid
        std::optional<Touch> touch;  // con dedos en el panel, mandan ellos
    };
    struct Notes // lo que hay que tocar en este bloque: primero on, y los sonidos Mono ligan
    {
        int on = noNote, off = noNote;
    };

    Notes advance (double seconds, const Input& in)
    {
        if (in.touch.has_value())
            return followTouch (seconds, *in.touch);
        Notes notes;
        const auto pitch = in.pitch;
        const auto reaches = note != noNote && std::abs (pitch - (float) note) <= in.widestOffset;
        auto jumps = false;
        silentFor += seconds;
        if (in.y > 0.0f)
        {
            if (! reaches)
            {
                notes = { startingNote (pitch, in), note };
                note = notes.on;
                jumps = true;
            }
            offsetTarget = pitch - (float) note;
            gainTarget = (float) std::pow (10.0, levelDb (in.y) / 20.0);
        }
        else if (note != noNote)
        {
            notes.off = note;
            note = noNote;
            silentFor = 0.0;
        }
        else if (in.hasOtherNotes)
        {
            offsetTarget = 0.0f;
            gainTarget = 1.0f;
            jumps = true;
        }
        smooth (seconds, jumps);
        return notes;
    }

    void reset() { *this = {}; }

    float offset() const { return currentOffset; } // semitonos

    void applyLevel (juce::AudioBuffer<float>& buffer, int numSamples) const // el bloque del último advance
    {
        if (gain == 1.0f && gainBefore == 1.0f)
            return;
        constexpr int noteRamp = 32; // muestras: la nota nueva entra ya en su nivel, sin clic en lo que aún sonara
        const auto ramp = gainJumps ? std::min (noteRamp, numSamples) : numSamples;
        buffer.applyGainRamp (0, ramp, gainBefore, gain);
        buffer.applyGain (ramp, numSamples - ramp, gain);
    }

private:
    Notes followTouch (double seconds, const Touch& touch) // la nota del ratón, si la había, se suelta
    {
        const Notes notes { noNote, std::exchange (note, noNote) };
        offsetTarget = touch.offset;
        gainTarget = touch.gain;
        silentFor = 0.0;
        smooth (seconds, touch.jumps);
        return notes;
    }

    // El desvío es común a todas las voces: si la nota anterior aún puede estar cayendo, se elige la que casi lo
    // conserva
    int startingNote (float pitch, const Input& in) const
    {
        const auto mayRing = note == noNote && silentFor < longestTail;
        const auto wanted = nearestInScale (pitch - (mayRing ? offsetTarget : 0.0f), in.scaleMask);
        return std::abs (pitch - (float) wanted) <= in.widestOffset ? wanted : nearestInScale (pitch, in.scaleMask);
    }

    void smooth (double seconds, bool jumps) // el ratón llega a saltos de 8-16 ms, y un CC, a saltos de medio semitono
    {
        constexpr double pitchTime = 0.030, levelTime = 0.020; // s
        const auto approach = [seconds, jumps] (float& value, float target, double time)
        {
            value = jumps ? target : value + (target - value) * (float) (1.0 - std::exp (-seconds / time));
        };
        gainBefore = gain;
        gainJumps = jumps;
        approach (currentOffset, offsetTarget, pitchTime);
        approach (gain, gainTarget, levelTime);
    }

    int note = noNote;           // la que suena
    double silentFor = 1000.0;   // s desde que se soltó
    float offsetTarget = 0.0f, currentOffset = 0.0f;
    float gainTarget = 1.0f, gain = 1.0f, gainBefore = 1.0f;
    bool gainJumps = false;
};
