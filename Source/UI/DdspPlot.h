// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspUi.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Lo que comparten las vistas del panel del DDSP: textos, ejes y colores de las gráficas
namespace DdspUi
{
inline const Colour controlFrame { 0xff2b6680 }, eventLine { 0xff3a4650 }, guideLine { 0xff2b4a59 }, ghostLine { 0xff3c6c82 };
inline const Colour brightText { 0xffdfe6ee }, noiseColour { 0xffe8f6ff };

//==============================================================================
inline juce::String dotted (const juce::String& text) { return text.replace ("~", u8 ("\xc2\xb7")); } // ~ = punto medio
inline juce::String percent (float share) { return juce::String (juce::roundToInt (100.0f * share)) + " %"; }

inline juce::String number (float value, int decimals = 1)
{
    return decimals == 0 ? juce::String (juce::roundToInt (value)) : juce::String (value, decimals); // juce::String (value, 0) escribe todos los decimales
}

inline const char* const familyNames[numFamilies] = { "Voices", "Strings", "Brass", "Woodwinds", "Saxophones" };
inline const char* const shortFamilyNames[numFamilies] = { "Voices", "Strings", "Brass", "Winds", "Sax" };
inline juce::String familyIcon (int family) { return "fam" + juce::String (family); }
inline juce::String partLetter (int part) { return juce::String::charToString ((juce::juce_wchar) "SATB"[part]); }

// Inequívoco (Vln y Vla, no "Vio"): la misma tabla que el pad X/Y
inline juce::String shortRegisterName (const juce::String& name) { return DdspPadZones::shortName (name); }

inline juce::String autoSpanText (const FamilyInfo& info, int index) // notas del registro index del reparto de Auto by pitch
{
    const auto lowest = (float) (12 * (info.autoOctave + index + 1));
    const auto highest = lowest + 11.0f;
    if (index == 0)
        return "to " + noteName (highest);
    if (index == (int) info.autoOrder.size() - 1)
        return "from " + noteName (lowest);
    return noteName (lowest) + "-" + noteName (highest);
}

//==============================================================================
// Boca de cada vocal: F1 y F2 típicos (Hz), semiancho y apertura. Solo para el dibujo
struct Vowel
{
    float f1, f2, mouthWidth, mouthOpening;
};
inline constexpr Vowel vowels[] = { { 850, 1400, 30, 30 }, { 450, 2300, 34, 16 }, { 300, 2700, 36, 7 }, { 500, 900, 21, 25 }, { 330, 750, 13, 15 }, { 520, 1500, 26, 14 } };

//==============================================================================
struct Axis // lineal entre valores y píxeles
{
    float firstValue, lastValue, firstPixel, lastPixel;

    float pixelOf (float value) const { return lerp (firstPixel, lastPixel, (value - firstValue) / (lastValue - firstValue)); }
    float valueAt (float pixel) const { return lerp (firstValue, lastValue, (pixel - firstPixel) / (lastPixel - firstPixel)); }
};

inline float amountAlong (Point point, Point from, Point to) // 0..1: dónde cae sobre el segmento
{
    const auto span = to - from;
    const auto lengthSquared = std::max (1.0f, span.getDotProduct (span));
    return clamp01 ((point - from).getDotProduct (span) / lengthSquared);
}

// Frase de las gráficas de tiempo: E4, G4 ligada y note-off (s)
namespace TestPhrase
{
inline constexpr float secondNote = 1.0f, noteOff = 1.7f, length = 2.4f;
}

struct TextLine
{
    juce::String text;
    Colour colour;
};

inline void paintLines (Pen& pen, float x, float firstY, float spacing, Face face, const std::vector<TextLine>& lines)
{
    for (size_t index = 0; index < lines.size(); ++index)
        pen.text (x, firstY + spacing * (float) index, lines[index].text, face, lines[index].colour);
}

inline void paintCaptions (Pen& pen, float x, float firstY, float spacing, std::initializer_list<const char*> lines) // notas sobre la placa
{
    auto y = firstY;
    for (const auto* text : lines)
    {
        pen.text (x, y, dotted (text), Face::tiny, captionText);
        y += spacing;
    }
}
} // namespace DdspUi
