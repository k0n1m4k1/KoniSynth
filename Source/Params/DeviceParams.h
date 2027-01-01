// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Lo común al registrar los parámetros de un aparato con panel propio (Aelita, Alisa): el texto de los valores y las
// clases de mando. La incluye KoniSynth.cpp detrás de Params/Attributes.h (parsing) y antes de los parámetros de cada
// aparato. No es una cabecera independiente.
#pragma once

namespace DeviceParams
{
//==============================================================================
// Texto de los valores. Sin kHz: parsing lee la cifra del principio, pero multiplicaría por mil si viera esa unidad

inline juce::String secondsText (double seconds)
{
    if (seconds < 0.01)
        return juce::String (1000.0 * seconds, 1) + " ms";
    if (seconds < 1.0)
        return juce::String (juce::roundToInt (1000.0 * seconds)) + " ms";
    return juce::String (seconds, 2) + " s";
}

inline juce::String hertzText (double hertz)
{
    if (hertz < 1.0)
        return juce::String (hertz, 2) + " Hz";
    return juce::String (hertz, hertz < 100.0 ? 1 : 0) + " Hz";
}

inline juce::String semitonesText (double semitones)
{
    return (semitones > 0.0 ? "+" : "") + juce::String (semitones, 2) + " st";
}

//==============================================================================
// Ayuda de un mando
struct HelpText
{
    const char* id;
    const char* text;
};

//==============================================================================
// Registro de los parámetros de un aparato. device: el nombre que llevan delante en el anfitrión
class Registrar
{
public:
    // Lo que da el circuito con esa cifra del panel. Va entre paréntesis detrás de ella
    using Law = juce::String (*) (float);

    Registrar (juce::AudioProcessorValueTreeState::ParameterLayout& layoutToFill, const juce::String& deviceName)
        : layout (layoutToFill),
          device (deviceName + " ")
    {
    }

    void number (const juce::String& id, const juce::String& name, juce::Range<float> range, float defaultValue,
                 Law law = nullptr)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, device + name,
            juce::NormalisableRange<float> (range.getStart(), range.getEnd()), defaultValue, numberAttributes (law)));
    }

    // La escala más corriente en estos paneles: de 0 a 10
    void dial (const juce::String& id, const juce::String& name, float defaultValue, Law law = nullptr)
    {
        number (id, name, { 0.0f, 10.0f }, defaultValue, law);
    }

    void percent (const juce::String& id, const juce::String& name, float defaultValue)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, device + name, juce::NormalisableRange<float> (0.0f, 1.0f), defaultValue,
            percentAttributes()));
    }

    void button (const juce::String& id, const juce::String& name, bool isOnByDefault = false)
    {
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, device + name,
                                                                isOnByDefault));
    }

    void choice (const juce::String& id, const juce::String& name, const juce::StringArray& options,
                 int defaultIndex = 0)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, device + name, options,
                                                                  defaultIndex));
    }

    void integer (const juce::String& id, const juce::String& name, int lowest, int highest, int defaultValue)
    {
        layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id, 1 }, device + name, lowest,
                                                               highest, defaultValue));
    }

private:
    static juce::AudioParameterFloatAttributes numberAttributes (Law law)
    {
        const auto toText = [law] (float value, int)
        {
            // Por debajo de media décima se escribe 0.0: juce::String daría "-0.0" con un valor negativo muy pequeño
            const auto shown = std::abs (value) < 0.05f ? 0.0f : value;
            const auto figure = juce::String (shown, 1);
            return law == nullptr ? figure : figure + " (" + law (value) + ")";
        };
        return parsing (juce::AudioParameterFloatAttributes().withStringFromValueFunction (toText));
    }

    static juce::AudioParameterFloatAttributes percentAttributes()
    {
        const auto toText = [] (float value, int)
        {
            return juce::String (juce::roundToInt (100.0f * value)) + " %";
        };
        return parsing (juce::AudioParameterFloatAttributes().withStringFromValueFunction (toText));
    }

    juce::AudioProcessorValueTreeState::ParameterLayout& layout;
    const juce::String device;
};
} // namespace DeviceParams
