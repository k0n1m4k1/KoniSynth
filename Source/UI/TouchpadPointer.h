// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (tras UI/TouchpadPlayer.h). No es una
// cabecera independiente.
#pragma once

//==============================================================================
// macOS y Linux: mientras el panel toca el pad, el puntero se queda quieto. Encendido y puntero retenido son lo mismo, y
// solo con la ventana en primer plano: así nadie se queda sin puntero en otro programa. Lo devuelven Esc, la tecla
// TOUCHPAD, cambiar de ventana y cerrar el pad. En Windows no hace nada: allí lo aparta el sistema
class TouchpadPointer : private juce::KeyListener
{
public:
    explicit TouchpadPointer (juce::Component& padToWatch) : pad (padToWatch) {}
    ~TouchpadPointer() override
    {
        if (isHolding())
            turnOff();
    }

    // A menudo, desde el hilo de mensajes. isPlaying: el panel está encendido y toca este pad
    void update (bool isPlaying)
    {
        if (! Touchpad::holdsPointer())
            return;
        if (isHolding())
        {
            if (! isPlaying || ! reader->hasPointer() || ! hasFocus())
                turnOff();
        }
        else if (isPlaying && ! take())
        {
            settings->setOn (false);
        }
    }

private:
    bool isHolding() const { return reader != nullptr; }

    bool hasFocus() const
    {
        const auto* peer = pad.getPeer();
        return peer != nullptr && peer->isFocused();
    }

    bool take()
    {
        auto* peer = pad.getPeer();
        if (peer == nullptr)
            return false;
        peer->grabFocus(); // sin el teclado, Esc no llegaría
        if (! hasFocus())
            return false;
        auto candidate = Touchpad::Reader::shared();
        if (! candidate->takePointer (peer->getNativeHandle(), settings->getDevice().toStdString()))
            return false;
        reader = std::move (candidate);
        window = pad.getTopLevelComponent();
        window->addKeyListener (this);
        return true;
    }

    void turnOff()
    {
        reader->releasePointer();
        reader.reset();
        if (window != nullptr)
            window->removeKeyListener (this);
        window = nullptr;
        settings->setOn (false);
    }

    bool keyPressed (const juce::KeyPress& key, juce::Component*) override
    {
        if (! key.isKeyCode (juce::KeyPress::escapeKey) || ! isHolding())
            return false;
        turnOff();
        return true;
    }

    juce::Component& pad;
    juce::Component::SafePointer<juce::Component> window; // la que escucha Esc
    juce::SharedResourcePointer<TouchpadSettings> settings;
    std::shared_ptr<Touchpad::Reader> reader; // solo mientras se tiene el puntero
};
