// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde Engines/Ddsp.h, dentro de la unidad de compilación de KoniSynth.cpp. No es una cabecera independiente.
#pragma once

//==============================================================================
// Solfeo: cada nota canta su nombre
namespace Ddsp::Solfege
{
struct Name
{
    const char* text;
    int consonant;
    int vowel; // a e i o u, desde 0
    int coda;  // consonante final, al soltar
};

inline constexpr int numDegrees = 7;

inline const Name& nameOf (int degree)
{
    enum Vowel { a, e, i, o };
    static constexpr Name names[numDegrees] = {
        { "do", Speech::letterD, o, Speech::none },
        { "re", Speech::letterR, e, Speech::none },
        { "mi", Speech::letterM, i, Speech::none },
        { "fa", Speech::letterF, a, Speech::none },
        { "sol", Speech::letterS, o, Speech::letterL },
        { "la", Speech::letterL, a, Speech::none },
        { "si", Speech::letterS, i, Speech::none } };
    return names[juce::jlimit (0, numDegrees - 1, degree)];
}

// Una nota alterada canta el nombre de su natural: do#, mib, fa#, sol# y sib
inline int degreeOf (int note, int doNote)
{
    static constexpr int degrees[12] = { 0, 0, 1, 2, 2, 3, 3, 4, 4, 5, 6, 6 };
    return degrees[(((note - doNote) % 12) + 12) % 12];
}

// Dónde está el do de una tonalidad: en menor, la tónica es la
inline int doOf (int key, bool isMinor) { return isMinor ? key + 3 : key; }
} // namespace Ddsp::Solfege
