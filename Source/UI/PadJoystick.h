// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde UI/PadControls.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Aprende los dos ejes de un joystick MIDI seguidos: X y, tras una pausa para que la palanca vuelva a su centro, Y. Para todos los
// motores: es del aparato
class PadJoystick
{
public:
    PadJoystick (MidiLearn& midiLearn, int horizontalTarget, std::function<int()> verticalTarget)
        : learn (midiLearn), xTarget (horizontalTarget), yTarget (std::move (verticalTarget))
    {
    }

    void start()
    {
        step = Step::x;
        learn.startLearn (xTarget, MidiLearn::levelGlobal);
    }

    bool advance() // cada tanto; cierto si ha cambiado de paso
    {
        const auto before = step;
        step = nextStep (learn.learning.load(), juce::Time::getMillisecondCounter());
        return step != before;
    }

    juce::String prompt() const // vacío si no está aprendiendo
    {
        switch (step)
        {
            case Step::x:     return "Joystick: move it left or right";
            case Step::pause: return "Joystick: X learned. Let it go";
            case Step::y:     return "Joystick: move it up or down";
            case Step::idle:  break;
        }
        return {};
    }

private:
    enum class Step { idle, x, pause, y };

    Step nextStep (int waitsFor, juce::uint32 now)
    {
        constexpr juce::uint32 returnTime = 1500; // ms
        switch (step)
        {
            case Step::x:
                if (waitsFor == xTarget)
                    return Step::x;
                pauseEnd = now + returnTime;
                return waitsFor < 0 ? Step::pause : Step::idle; // otro Learn lo ha sustituido
            case Step::pause:
                if (now < pauseEnd)
                    return Step::pause;
                learn.startLearn (yTarget(), MidiLearn::levelGlobal);
                return Step::y;
            case Step::y:
                return waitsFor == yTarget() ? Step::y : Step::idle;
            case Step::idle:
                break;
        }
        return Step::idle;
    }

    MidiLearn& learn;
    const int xTarget;
    std::function<int()> yTarget;
    Step step = Step::idle;
    juce::uint32 pauseEnd = 0; // ms
};
