// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación, antes de UI/NotePad.h. No es una cabecera
// independiente.
#pragma once

#include "../Midi/TouchpadDrums.h"

//==============================================================================
// Ajustes del panel táctil, de este equipo y no del proyecto (config.settings). Uno por proceso: avisa a todas las
// ventanas
class TouchpadSettings : public juce::ChangeBroadcaster
{
public:
    TouchpadSettings() : device (configText (deviceKey)), inBackground (configText (backgroundKey) == "1") {}

    juce::String getDevice() const { return device; } // vacío: apagado
    bool playsInBackground() const { return inBackground.load(); }

    void setDevice (const juce::String& id)
    {
        device = id;
        setConfigText (deviceKey, id);
        sendChangeMessage();
    }

    void setPlaysInBackground (bool shouldPlay)
    {
        inBackground = shouldPlay;
        setConfigText (backgroundKey, shouldPlay ? "1" : "0");
        sendChangeMessage();
    }

private:
    static constexpr const char* deviceKey = "touchpadDevice";
    static constexpr const char* backgroundKey = "touchpadInBackground";

    juce::String device;
    std::atomic<bool> inBackground; // lo lee el hilo del lector en cada golpe
};

//==============================================================================
// Escucha el panel elegido y sigue sus cambios. Sin panel elegido no hay hilo ni lector
class TouchpadConnection : private juce::ChangeListener
{
public:
    explicit TouchpadConnection (Touchpad::Listener& listenerToFeed) : listener (listenerToFeed)
    {
        settings->addChangeListener (this);
        connect();
    }
    ~TouchpadConnection() override
    {
        settings->removeChangeListener (this);
        disconnect();
    }

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override
    {
        if (settings->getDevice() != connectedTo)
            connect();
    }

    void connect()
    {
        disconnect();
        connectedTo = settings->getDevice();
        if (connectedTo.isEmpty() || ! Touchpad::isSupported())
            return;
        reader = Touchpad::Reader::shared();
        reader->add (listener, connectedTo.toStdString());
    }

    void disconnect()
    {
        if (reader == nullptr)
            return;
        reader->remove (listener);
        reader.reset();
        listener.touchesLost();
    }

    Touchpad::Listener& listener;
    juce::SharedResourcePointer<TouchpadSettings> settings;
    std::shared_ptr<Touchpad::Reader> reader;
    juce::String connectedTo;
};

//==============================================================================
// Los dedos apoyados, dibujados sobre un pad
inline void paintTouchFingers (juce::Graphics& g, const TouchFingers& fingers, juce::Rectangle<float> area)
{
    constexpr float diameter = 26.0f;
    g.setColour (Skin::c (0xff5fd38a));
    for (int index = 0; index < TouchFingers::maxFingers; ++index)
    {
        const auto finger = fingers.read (index);
        if (! finger.isDown)
            continue;
        const auto centre = area.getRelativePoint (finger.x, 1.0f - finger.y);
        g.drawEllipse (juce::Rectangle<float> (diameter, diameter).withCentre (centre), 3.0f);
    }
}

//==============================================================================
// El panel táctil de un pad X/Y: en las baterías toca zonas (Midi/TouchpadDrums.h) y en lo demás mueve los dedos sobre
// el pad (Midi/TouchHands.h). El reparto en zonas y el área son del proyecto
class TouchpadPlayer
{
public:
    explicit TouchpadPlayer (KoniSynthProcessor& processor)
        : koni (processor),
          drums (processor.keyboardState, [this] { return mayPlay (Use::drums); }),
          hand (processor.touchFingers, [this] { return mayPlay (Use::fingers); }),
          connection (router)
    {
    }

    ~TouchpadPlayer() { choose (Use::none); }

    static TouchpadZones savedZones (const APVTS& parameters)
    {
        return TouchpadZones::fromText (parameters.state.getProperty (zonesProp).toString());
    }
    static void saveZones (APVTS& parameters, const TouchpadZones& zones)
    {
        parameters.state.setProperty (zonesProp, zones.toText(), nullptr);
    }
    static TouchpadArea savedArea (const APVTS& parameters)
    {
        return TouchpadArea::fromText (parameters.state.getProperty (areaProp).toString());
    }
    static void saveArea (APVTS& parameters, const TouchpadArea& area)
    {
        parameters.state.setProperty (areaProp, area.toText(), nullptr);
    }

    // A menudo, desde el hilo de mensajes. Puede haber varios pads a la vez (el panel del Theremin, KEYS y su ventana):
    // los dedos son del primero que esté a la vista
    void update (bool isPadVisible, bool playsDrums)
    {
        auto& owner = koni.touchpadOwner;
        if (isPadVisible && owner == nullptr)
            owner = this;
        if (! isPadVisible || owner != this)
            choose (Use::none);
        else
            choose (playsDrums ? Use::drums : Use::fingers);

        const auto& state = koni.apvts.state;
        if (const auto text = state.getProperty (zonesProp).toString(); std::exchange (zonesText, text) != text)
            drums.setZones (TouchpadZones::fromText (text));
        if (const auto text = state.getProperty (areaProp).toString(); std::exchange (areaText, text) != text)
            hand.setArea (TouchpadArea::fromText (text));
    }

    bool isPlayingFingers() const { return use == Use::fingers; }
    bool isConnected() const { return Touchpad::isSupported() && settings->getDevice().isNotEmpty(); }

private:
    enum class Use { none, drums, fingers };

    static inline const juce::Identifier zonesProp { "touchpadZones" }, areaProp { "touchpadArea" };

    // Los toques van siempre a los dos y cada uno sabe si le toca: así un dedo apoyado al cambiar de motor no suena a
    // mitad
    struct Router : Touchpad::Listener
    {
        explicit Router (TouchpadPlayer& playerToFeed) : player (playerToFeed) {}

        void touchChanged (const Touchpad::Touch& touch) override
        {
            player.drums.touchChanged (touch);
            player.hand.touchChanged (touch);
        }
        void touchesLost() override
        {
            player.drums.touchesLost();
            player.hand.touchesLost();
        }

        TouchpadPlayer& player;
    };

    bool mayPlay (Use wanted) const
    {
        return use == wanted && (settings->playsInBackground() || juce::Process::isForegroundProcess());
    }

    void choose (Use newUse)
    {
        if (newUse == Use::none && koni.touchpadOwner == this)
            koni.touchpadOwner = nullptr;
        if (use.exchange (newUse) == newUse)
            return;
        drums.releaseAll();
        hand.releaseAll();
    }

    KoniSynthProcessor& koni;
    juce::SharedResourcePointer<TouchpadSettings> settings;
    juce::String zonesText, areaText;
    std::atomic<Use> use { Use::none };
    TouchpadDrums drums;
    TouchpadHand hand;
    Router router { *this };
    TouchpadConnection connection; // la última: al destruirse deja de llamar a los demás
};
