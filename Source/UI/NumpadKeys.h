// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Teclas del teclado numérico (0-9 y el decimal) asignadas a un control (MidiLearn, Kind::numpad). Escucha las ventanas
// del editor: cada pulsación llega una vez, sin la autorrepetición del sistema, y también su suelta.
// - Con Bloq Num apagado el teclado numérico manda flechas: no se reconoce.
// - En un DAW solo llegan si la ventana del plugin tiene el foco y el DAW deja pasar las teclas.
class NumpadKeys : public juce::KeyListener
{
public:
    explicit NumpadKeys (KoniSynthProcessor& p) : processor (p)
    {
        held.fill (notHeld);
    }

    // Al cerrar el editor con una tecla pulsada, su suelta ya no llegaría: la nota o el botón se quedarían puestos
    ~NumpadKeys() override
    {
        for (size_t i = 0; i < held.size(); ++i)
            if (held[i] != notHeld)
                release (i);
    }

    // true: la tecla está asignada, y no hace nada más (un número cargaría un favorito)
    bool keyPressed (const juce::KeyPress& key, juce::Component*) override
    {
        update();
        const auto index = indexOf (key);
        return index >= 0 && held[(size_t) index] >= 0;
    }

    bool keyStateChanged (bool, juce::Component*) override
    {
        update();
        return false;
    }

    // Suelta las que ya no están pulsadas. Al cambiar de ventana la suelta no llega como evento: lo llama el reloj del
    // editor
    void releaseStale()
    {
        for (size_t i = 0; i < held.size(); ++i)
            if (held[i] != notHeld && ! isDown ((int) i))
                release (i);
    }

private:
    static constexpr int notHeld = -2;   // suelta
    static constexpr int unassigned = -1; // pulsada, sin asignar

    static int codeOf (int index)
    {
        return index == MidiLearn::numpadDecimal ? juce::KeyPress::numberPadDecimalPoint
                                                 : juce::KeyPress::numberPad0 + index;
    }

    static bool isDown (int index) { return juce::KeyPress::isKeyCurrentlyDown (codeOf (index)); }

    // En Windows el decimal llega como un punto o una coma normales: se distingue porque su tecla está pulsada
    static int indexOf (const juce::KeyPress& key)
    {
        const auto code = key.getKeyCode();
        for (int i = 0; i < MidiLearn::numpadDecimal; ++i)
            if (code == codeOf (i))
                return i;
        const auto character = key.getTextCharacter();
        const auto isPoint = code == juce::KeyPress::numberPadDecimalPoint || character == '.' || character == ',';
        return isPoint && isDown (MidiLearn::numpadDecimal) ? MidiLearn::numpadDecimal : -1;
    }

    static bool isTyping()
    {
        return dynamic_cast<juce::TextInputTarget*> (juce::Component::getCurrentlyFocusedComponent()) != nullptr;
    }

    void update()
    {
        releaseStale();
        for (size_t i = 0; i < held.size(); ++i)
            if (held[i] == notHeld && isDown ((int) i))
                press (i);
    }

    void press (size_t index)
    {
        const auto target = isTyping() ? unassigned : processor.midiLearn.numpadTarget ((int) index);
        held[index] = target;
        if (target >= 0)
            processor.pressLearnTarget (target, true);
    }

    void release (size_t index)
    {
        const auto target = std::exchange (held[index], notHeld);
        if (target >= 0)
            processor.pressLearnTarget (target, false);
    }

    KoniSynthProcessor& processor;
    std::array<int, MidiLearn::numNumpadKeys> held; // destino que pulsó cada tecla, o notHeld / unassigned
};
