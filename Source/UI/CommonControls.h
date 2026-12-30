// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Controles comunes a todos los motores (pie del teclado, ruedas, Chord Memory): cuándo no hacen nada con el motor y los
// ajustes actuales, para atenuarlos al 35 % como en updateInert. Condiciones medidas con KoniBench motor a motor (2026-12-16:
// misma nota con y sin el control, render idéntico bit a bit). El arpegiador, el secuenciador y el transporte actúan en todos.
// Se incluye desde KoniSynth.cpp (mismo TU), antes de UI/ScaleBar.h y UI/PlayDock.h.
#pragma once

namespace CommonControls
{
inline int value (APVTS& s, const char* id) { return juce::roundToInt (s.getRawParameterValue (id)->load()); }

// La tecla elige el sonido, no la altura: ahí Transpose y la escala no se aplican (noteIsSound en KoniSynth.cpp, processBlock)
inline bool keysPickSounds (APVTS& s)
{
    const auto e = value (s, "engine");
    return e == 5 || (e == 14 && value (s, "mt32Mode") == 1) || (e == 15 && value (s, "gusMode") == 1);
}

// Una sola voz por canal: de un acorde suena una nota (en el Synth, Duophonic y Paraphonic dan dos o más). Del FM-1 no se
// sabe (depende del firmware): no se atenúa
inline bool singleVoice (APVTS& s)
{
    switch (value (s, "engine"))
    {
        case 0:  { const auto m = value (s, "voiceMode"); return m >= 1 && m <= 3; } // Mono, Legato, Unison
        case 1:  case 3: case 9: return true;                                        // Theremin, Stylophone, ANS
        case 2:  return value (s, "vl1Poly") == 0;
        case 6:  return value (s, "fmMono") == 1;
        case 7:  { const auto v = value (s, "chipVoice"); return v != 3 && v != 8; } // todas menos Poly y Poly + VRC6
        case 8:  return value (s, "pvVoice") == 0 && value (s, "pvPoly") == 0;
        case 10: return value (s, "mdVoice") >= 3;                                   // PSG Noise, DAC Sample, FM Ch3 Special
        case 17: return value (s, "mmPoly") == 0;                                    // Minimoog: monofónico salvo con Poly
        case 18: return value (s, "ddspPolyMode") != 0;                              // DDSP: Mono y Legato
        case 19: return value (s, "aePoly") == 0;                                    // Aelita: monofónica salvo con Poly
        case 20: return value (s, "alPoly") == 0;                                    // Alisa: ídem
        case 21: return value (s, "bsPoly") == 0;                                    // Bass Station: ídem
        default: return false;
    }
}

// Chord Memory con una sola voz: solo sirve si el acorde pasa por el arpegiador, que toca sus notas de una en una
inline bool chordInert (APVTS& s)
{
    return singleVoice (s) && ! (value (s, "arpOn") == 1 && value (s, "chordIntoArp") == 1 && value (s, "seqOn") == 0);
}

// Rueda de pitch: la Drum Machine no la sigue; el Theremin, solo en el modelo Ideal (Theremin.h)
inline bool pitchWheelInert (APVTS& s)
{
    const auto e = value (s, "engine");
    return e == 5 || (e == 1 && value (s, "thereminModel") == 0);
}

// Rueda de modulación: la leen Synth, Omnichord (rasgueo), FM 6-Op, Polivoks (PEDAL), MT-32, FM-1, la Alisa 1387 y el
// Bass Station
inline bool modWheelInert (APVTS& s)
{
    const auto e = value (s, "engine");
    if (e == 20)
        return value (s, "alModel") == (int) Alisa::Model::alisa1377; // la 1377 no tiene rueda; la Aelita, tampoco
    return ! (e == 0 || e == 4 || e == 6 || e == 8 || e == 14 || (e >= 16 && e != 19));
}
} // namespace CommonControls
