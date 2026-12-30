// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde UI/PadControls.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Opciones de los pads X/Y: propiedades del proyecto, comunes a todos los motores
class PadOptions
{
public:
    static inline const juce::Identifier snap { "padSnap" }, hold { "padHold" }, transition { "padTransition" }, loopPath { "padPathLoop" };
    static constexpr double shortestTime = 0.05, longestTime = 10.0, defaultTime = 0.8; // s

    explicit PadOptions (APVTS& parameters) : state (parameters) {}

    bool isOn (const juce::Identifier& option) const { return (bool) state.state.getProperty (option, false); }
    void set (const juce::Identifier& option, bool shouldBeOn) { state.state.setProperty (option, shouldBeOn, nullptr); }
    void toggle (const juce::Identifier& option) { set (option, ! isOn (option)); }

    double travelTime() const { return juce::jlimit (shortestTime, longestTime, (double) state.state.getProperty (timeProp, defaultTime)); }
    void setTravelTime (double seconds) { state.state.setProperty (timeProp, seconds, nullptr); }

    bool canTravel() const { return isOn (transition) && (isOn (snap) || isOn (hold)); }

private:
    static inline const juce::Identifier timeProp { "padTransitionTime" };

    APVTS& state;
};

//==============================================================================
// Lo que mueve Y: el nivel o, en su lugar, la rueda de modulación, una macro o nada; entonces la nota suena a su nivel
// entero.
// Durante un gesto no cambia, aunque se elija otra cosa
class PadVertical
{
public:
    static constexpr int numTargets = 11; // 0, el nivel; 1, la rueda; desde 2, las ocho macros; al final, nada

    PadVertical (KoniSynthProcessor& processor, juce::RangedAudioParameter& levelParameter)
        : koni (processor), state (processor.apvts), level (levelParameter)
    {
    }

    int target() const { return juce::jlimit (0, numTargets - 1, (int) state.state.getProperty (targetProp, levelTarget)); }
    void choose (int newTarget) { state.state.setProperty (targetProp, newTarget, nullptr); }
    bool movesLevel() const { return target() == levelTarget; }
    bool movesNothing() const { return target() == noTarget; }

    static juce::String nameOf (int target)
    {
        switch (target)
        {
            case levelTarget:    return "Level";
            case modWheelTarget: return "Mod wheel";
            case noTarget:       return "None";
            default:             return "Macro " + juce::String (macroNumber (target));
        }
    }
    juce::String name() const { return nameOf (target()); }
    juce::String text() const
    {
        if (movesNothing())
            return {};
        return name() + " " + juce::String (juce::roundToInt (100.0f * position())) + " %";
    }

    float position() const // 0..1
    {
        if (movesLevel())
            return level.getValue();
        if (movesNothing())
            return idleHeight;
        if (const auto* macro = macroOf (target()))
            return macro->getValue();
        return (float) koni.wheelShown[(size_t) MidiLearn::wheelMod].load (std::memory_order_relaxed) / 127.0f;
    }

    int learnTarget() const // destino de MIDI Learn
    {
        if (target() == modWheelTarget)
            return MidiLearn::wheelBase + MidiLearn::wheelMod;
        const auto* macro = macroOf (target());
        return macro != nullptr ? macro->getParameterIndex() : level.getParameterIndex();
    }

    void beginGesture()
    {
        moved = target();
        movedMacro = macroOf (moved);
        level.beginChangeGesture();
        if (movedMacro != nullptr)
            movedMacro->beginChangeGesture();
    }

    void write (float y)
    {
        writeModulation (movedMacro, moved, y);
        level.setValueNotifyingHost (moved == levelTarget ? y : 1.0f);
    }

    // Un dedo del panel táctil: su nivel ya va con él; aquí, solo la rueda o la macro
    void followFinger (float y) { writeModulation (macroOf (target()), target(), y); }

    void endGesture()
    {
        level.endChangeGesture();
        if (movedMacro != nullptr)
            movedMacro->endChangeGesture();
        movedMacro = nullptr;
    }

private:
    static constexpr int levelTarget = 0, modWheelTarget = 1, firstMacroTarget = 2, noTarget = 10;
    static inline const juce::Identifier targetProp { "padVertical" };

    void writeModulation (juce::RangedAudioParameter* macro, int destination, float y)
    {
        idleHeight = y;
        if (macro != nullptr)
            macro->setValueNotifyingHost (y);
        else if (destination == modWheelTarget)
            koni.screenWheel[(size_t) MidiLearn::wheelMod].store (juce::roundToInt (127.0f * y));
    }

    static int macroNumber (int target) { return target - firstMacroTarget + 1; }

    juce::RangedAudioParameter* macroOf (int target) const // nulo si no es una macro
    {
        const auto isMacro = target >= firstMacroTarget && target < noTarget;
        return ! isMacro ? nullptr : state.getParameter ("macro" + juce::String (macroNumber (target)));
    }

    KoniSynthProcessor& koni;
    APVTS& state;
    juce::RangedAudioParameter& level;
    float idleHeight = 0.5f; // dónde está la mano cuando Y no mueve nada: solo para dibujarla
    int moved = levelTarget;                          // lo que mueve el gesto en curso
    juce::RangedAudioParameter* movedMacro = nullptr; // si es una macro
};
