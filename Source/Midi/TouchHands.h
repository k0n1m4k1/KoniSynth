// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Los dedos de un panel táctil sobre el pad X/Y: una nota por dedo, cada una con su altura y su nivel. Los motores que
// admiten altura por voz la deslizan bajo el dedo; en los demás, el dedo salta de nota en nota. Aparte de PadHand, que
// es una sola mano: su desvío y su ganancia son comunes a todas las voces
#pragma once

#include <array>
#include <atomic>
#include <functional>
#include <map>
#include <optional>

#include "PadHand.h"
#include "TouchpadReader.h"

//==============================================================================
// Los dedos apoyados, del hilo del lector al de audio sin cerrojos: cada uno viaja entero en un solo valor atómico
class TouchFingers
{
public:
    static constexpr int maxFingers = 5; // los que admite un panel de precisión; el probado da 4

    struct Finger
    {
        juce::uint32 landing = 0; // turno en que se apoyó: distingue un toque nuevo aunque no se viera levantar
        bool isDown = false;
        float x = 0.0f, y = 0.0f; // sobre el pad: 0..1, con y hacia arriba
    };

    Finger read (int index) const { return unpack (packed[(size_t) index].load (std::memory_order_acquire)); }

    Finger newest() const // el último que se apoyó y sigue apoyado; sin ninguno, isDown es false
    {
        Finger latest;
        for (int index = 0; index < maxFingers; ++index)
            if (const auto finger = read (index); finger.isDown && finger.landing > latest.landing)
                latest = finger;
        return latest;
    }

    // Hilo del lector. x, y: ya sobre el pad
    void touch (int number, float x, float y)
    {
        const auto slot = slotFor (number);
        if (slot < 0)
            return;
        auto finger = read (slot);
        if (! finger.isDown)
            finger.landing = ++lastLanding;
        finger.isDown = true;
        finger.x = x;
        finger.y = y;
        write (slot, finger);
    }

    void lift (int number)
    {
        for (int slot = 0; slot < maxFingers; ++slot)
            if (numbers[(size_t) slot] == number)
                liftSlot (slot);
    }

    void liftAll()
    {
        for (int slot = 0; slot < maxFingers; ++slot)
            liftSlot (slot);
    }

private:
    static constexpr int noFinger = -1;
    static constexpr float steps = 65535.0f; // 16 bits por eje: el panel medido da 7612 puntos

    int slotFor (int number)
    {
        auto freeSlot = noFinger;
        for (int slot = 0; slot < maxFingers; ++slot)
        {
            if (numbers[(size_t) slot] == number)
                return slot;
            if (freeSlot == noFinger && numbers[(size_t) slot] == noFinger)
                freeSlot = slot;
        }
        if (freeSlot != noFinger)
            numbers[(size_t) freeSlot] = number;
        return freeSlot;
    }

    void liftSlot (int slot) // conserva la posición: la caída de la nota sigue donde estaba
    {
        numbers[(size_t) slot] = noFinger;
        auto finger = read (slot);
        finger.isDown = false;
        write (slot, finger);
    }

    void write (int slot, const Finger& finger)
    {
        packed[(size_t) slot].store (pack (finger), std::memory_order_release);
    }

    // Bits: 0-15 x, 16-31 y, 32-62 número de apoyo, 63 apoyado
    static juce::uint64 pack (const Finger& finger)
    {
        const auto toSteps = [] (float value)
        {
            return (juce::uint64) (std::clamp (value, 0.0f, 1.0f) * steps + 0.5f);
        };
        const auto landing = (juce::uint64) (finger.landing & 0x7fffffffu);
        return toSteps (finger.x) | (toSteps (finger.y) << 16) | (landing << 32) | ((juce::uint64) finger.isDown << 63);
    }

    static Finger unpack (juce::uint64 value)
    {
        Finger finger;
        finger.x = (float) (value & 0xffffu) / steps;
        finger.y = (float) ((value >> 16) & 0xffffu) / steps;
        finger.landing = (juce::uint32) ((value >> 32) & 0x7fffffffu);
        finger.isDown = (value >> 63) != 0;
        return finger;
    }

    std::array<std::atomic<juce::uint64>, maxFingers> packed {};

    // Solo de quien escribe
    std::array<int, maxFingers> numbers { noFinger, noFinger, noFinger, noFinger, noFinger };
    juce::uint32 lastLanding = 0;
};

//==============================================================================
// La parte del pad que recorre el panel táctil, de 0 a 1, con y hacia arriba
struct TouchpadArea
{
    static constexpr float smallestSide = 0.02f;

    float left = 0.3f, bottom = 0.0f, width = 0.4f, height = 1.0f;
    bool keepsProportions = true; // al cambiar de tamaño en el diálogo

    juce::String toText() const
    {
        juce::StringArray parts;
        for (const auto value : { left, bottom, width, height })
            parts.add (juce::String (value, 4));
        parts.add (keepsProportions ? "1" : "0");
        return parts.joinIntoString (" ");
    }

    static TouchpadArea fromText (const juce::String& text) // uno dañado da el área de partida
    {
        constexpr int numParts = 5;
        const auto parts = juce::StringArray::fromTokens (text, " ", {});
        if (parts.size() != numParts)
            return {};
        TouchpadArea area;
        area.width = juce::jlimit (smallestSide, 1.0f, parts[2].getFloatValue());
        area.height = juce::jlimit (smallestSide, 1.0f, parts[3].getFloatValue());
        area.left = juce::jlimit (0.0f, 1.0f - area.width, parts[0].getFloatValue());
        area.bottom = juce::jlimit (0.0f, 1.0f - area.height, parts[1].getFloatValue());
        area.keepsProportions = parts[4] == "1";
        return area;
    }
};

//==============================================================================
// Lleva los toques del panel a los dedos del pad, dentro de su área. En el hilo del lector, salvo setArea y releaseAll
class TouchpadHand : public Touchpad::Listener
{
public:
    // rule: si un dedo que se apoya puede tocar. El que no, sigue mudo hasta que se levante
    TouchpadHand (TouchFingers& fingersToMove, std::function<bool()> rule)
        : fingers (fingersToMove), mayPlay (std::move (rule))
    {
    }

    void setArea (const TouchpadArea& newArea)
    {
        const juce::ScopedLock guard (lock);
        area = newArea;
    }

    void touchChanged (const Touchpad::Touch& touch) override
    {
        const juce::ScopedLock guard (lock);
        if (! touch.isDown)
        {
            playing.erase (touch.finger);
            fingers.lift (touch.finger);
            return;
        }
        auto known = playing.find (touch.finger);
        if (known == playing.end())
            known = playing.emplace (touch.finger, mayPlay()).first;
        if (known->second)
        {
            const auto x = area.left + touch.x * area.width;
            const auto y = area.bottom + (1.0f - touch.y) * area.height;
            fingers.touch (touch.finger, x, y);
        }
    }

    void touchesLost() override
    {
        const juce::ScopedLock guard (lock);
        silence();
        playing.clear();
    }

    void releaseAll() // los dedos que sigan apoyados callan
    {
        const juce::ScopedLock guard (lock);
        silence();
    }

private:
    void silence()
    {
        for (auto& [finger, plays] : playing)
        {
            if (plays)
                fingers.lift (finger);
            plays = false;
        }
    }

    TouchFingers& fingers;
    const std::function<bool()> mayPlay;
    juce::CriticalSection lock; // entre el hilo del lector y el de mensajes; el de audio no pasa por aquí
    TouchpadArea area;
    std::map<int, bool> playing; // dedos apoyados, y si suenan
};

//==============================================================================
// Convierte los dedos en notas. Solo la usa el hilo de audio
class TouchHands
{
public:
    static constexpr int numChannels = 16;

    // Cómo sigue el motor a los dedos
    enum class Following
    {
        ownVoices,  // cada nota, la altura y el nivel de su canal: un dedo por nota, todos deslizan
        shared,     // un desvío y un nivel para todas: con un dedo desliza; con varios, cada uno salta de nota en nota
        lastFinger  // de una sola voz: toca el último dedo que se apoyó, y desliza
    };

    struct Input
    {
        double seconds = 0.0; // lo que dura el bloque
        PadHand::Range range;
        int scaleMask = 0; // escala del teclado (0: todas las notas)
        bool snapsToNotes = false;
        bool movesLevel = true; // si no, Y mueve otra cosa y las notas suenan a su nivel entero
        Following following = Following::shared;
        float widestOffset = 72.0f; // semitonos que puede deslizarse una nota con el desvío común
        bool isActive = false;      // false suelta todo: otro motor, batería o pad cerrado
    };

    struct Voice // lo que el motor suma a las notas de un canal
    {
        float offset = 0.0f; // semitonos
        float gain = 1.0f;
    };

    const Voice& voiceOf (int channel) const { return voices[(size_t) (channel - 1)]; } // canal 1..16

    // Con el desvío común: adónde llevan los dedos la mano del pad (PadHand). Vacío si no tocan
    const std::optional<PadHand::Touch>& padTouch() const { return common; }
    bool playsOwnVoices() const { return following == Following::ownVoices && lastLanded() != nullptr; }

    // play (juce::MidiMessage): recibe las notas del bloque, en orden
    template <typename Play>
    void advance (const TouchFingers& fingers, const Input& in, Play&& play)
    {
        const auto keepsPlaying = in.isActive && in.following == following;
        following = in.following;
        for (size_t index = 0; index < hands.size(); ++index)
            hands[index].follow (fingers.read ((int) index), in.isActive, keepsPlaying);

        silentFor += in.seconds;
        jumps = false;
        common.reset();
        const auto* last = lastLanded();
        const auto isAlone = following == Following::lastFinger || numPlaying() == 1;
        std::array<Hand, TouchFingers::maxFingers> ended; // primero las notas nuevas: los sonidos Mono ligan
        for (size_t index = 0; index < hands.size(); ++index)
        {
            auto& hand = hands[index];
            if (hand.isNew)
                stop (std::exchange (hand, hand.withoutNote()), play); // el mismo dedo, apoyado otra vez
            const auto before = hand;
            if (! hand.isPlaying || (following == Following::lastFinger && &hand != last))
                hand.note = PadHand::noNote;
            else if (following == Following::ownVoices)
                moveOwnVoice (hand, in, play);
            else
                moveShared (hand, in, isAlone, &hand == last, play);
            if (hand.note != before.note)
                ended[index] = before;
        }
        for (const auto& hand : ended)
            stop (hand, play);
        if (last != nullptr)
            silentFor = 0.0;
    }

    // PANIC ya ha callado el motor: se olvidan las notas, y un dedo apoyado no vuelve a sonar hasta que se levante
    void forgetNotes()
    {
        common.reset();
        for (auto& hand : hands)
        {
            hand.note = PadHand::noNote;
            hand.isPlaying = false;
        }
    }

    // Una nota que no es de los dedos empieza en ese canal: no hereda la altura ni el nivel del último que lo usó
    void rest (int channel)
    {
        if (! isChannelInUse (channel))
            voices[(size_t) (channel - 1)] = {};
    }

private:
    static constexpr int sharedChannel = 1;   // el del teclado; en varios motores, el canal elige el instrumento
    static constexpr int firstOwnChannel = 2; // el 1 es también el del maestro de MPE
    static constexpr float velocity = 0.8f;   // la del pad con ratón: la fuerza la da el nivel
    static constexpr float stickiness = 0.6f; // semitonos para saltar de nota: más de medio, para no temblar entre dos

    struct Hand
    {
        TouchFingers::Finger finger;
        bool isPlaying = false, isNew = false;
        int note = PadHand::noNote, channel = sharedChannel;

        // Un dedo apoyado cuando no podía sonar, o al cambiar el motor de modo, sigue mudo hasta que se levante. Un
        // toque más corto que un bloque llega ya levantado: suena un bloque
        void follow (const TouchFingers::Finger& latest, bool mayStart, bool keepsPlaying)
        {
            isNew = mayStart && latest.landing != finger.landing;
            isPlaying = isNew || (isPlaying && keepsPlaying && latest.isDown);
            finger = latest;
        }

        Hand withoutNote() const
        {
            auto copy = *this;
            copy.note = PadHand::noNote;
            return copy;
        }
    };

    static float pitchOf (const Hand& hand, const Input& in)
    {
        const auto pitch = in.range.pitchOf (hand.finger.x);
        return in.snapsToNotes ? (float) PadHand::nearestInScale (pitch, in.scaleMask) : pitch;
    }

    static float gainOf (const Hand& hand, const Input& in) // la misma curva que el pad con ratón
    {
        return in.movesLevel ? (float) std::pow (10.0, PadHand::levelDb (hand.finger.y) / 20.0) : 1.0f;
    }

    template <typename Play>
    void moveOwnVoice (Hand& hand, const Input& in, Play&& play)
    {
        const auto pitch = pitchOf (hand, in);
        const auto starts = hand.note == PadHand::noNote;
        const auto note = starts ? PadHand::nearestInScale (pitch, in.scaleMask) : hand.note;
        if (starts)
            hand.channel = nextFreeChannel();
        voices[(size_t) (hand.channel - 1)] = { pitch - (float) note, gainOf (hand, in) };
        if (starts)
            startNote (hand, note, play);
    }

    template <typename Play>
    void moveShared (Hand& hand, const Input& in, bool isAlone, bool isLast, Play&& play)
    {
        hand.channel = sharedChannel;
        const auto pitch = pitchOf (hand, in);
        const auto distance = std::abs (pitch - (float) hand.note);
        const auto nearest = PadHand::nearestInScale (pitch, in.scaleMask);
        if (hand.note == PadHand::noNote)
            startNote (hand, isAlone ? startingNote (pitch, in) : nearest, play);
        else if (isAlone ? distance > in.widestOffset : nearest != hand.note && distance >= stickiness)
            startNote (hand, nearest, play);
        if (! isLast)
            return;
        lastOffset = isAlone ? pitch - (float) hand.note : 0.0f;
        common = PadHand::Touch { lastOffset, gainOf (hand, in), jumps };
    }

    // El desvío es común a todas las voces: si la nota anterior aún puede estar cayendo, se elige la que casi lo
    // conserva
    int startingNote (float pitch, const Input& in) const
    {
        const auto mayRing = silentFor > 0.0 && silentFor < PadHand::longestTail;
        const auto wanted = PadHand::nearestInScale (pitch - (mayRing ? lastOffset : 0.0f), in.scaleMask);
        const auto reaches = std::abs (pitch - (float) wanted) <= in.widestOffset;
        return reaches ? wanted : PadHand::nearestInScale (pitch, in.scaleMask);
    }

    template <typename Play>
    void startNote (Hand& hand, int note, Play&& play)
    {
        const auto isAlreadyOn = isHeld (note, hand.channel);
        hand.note = note;
        jumps = true;
        if (! isAlreadyOn)
            play (juce::MidiMessage::noteOn (hand.channel, note, velocity));
    }

    // Apaga la nota que tenía una mano, salvo que otra la siga tocando. La mano ya no la tiene
    template <typename Play>
    void stop (const Hand& previous, Play&& play)
    {
        if (previous.note != PadHand::noNote && ! isHeld (previous.note, previous.channel))
            play (juce::MidiMessage::noteOff (previous.channel, previous.note));
    }

    bool isHeld (int note, int channel) const
    {
        return std::any_of (hands.begin(), hands.end(), [note, channel] (const Hand& hand)
        {
            return hand.note == note && hand.channel == channel;
        });
    }

    int numPlaying() const
    {
        return (int) std::count_if (hands.begin(), hands.end(), [] (const Hand& hand) { return hand.isPlaying; });
    }

    const Hand* lastLanded() const // de los que suenan; nulo si no hay ninguno
    {
        const Hand* last = nullptr;
        for (const auto& hand : hands)
            if (hand.isPlaying && (last == nullptr || hand.finger.landing > last->finger.landing))
                last = &hand;
        return last;
    }

    // Por turno, para que la caída de una nota soltada conserve su altura el mayor tiempo posible
    int nextFreeChannel()
    {
        do
            lastChannel = lastChannel < numChannels ? lastChannel + 1 : firstOwnChannel;
        while (isChannelInUse (lastChannel));
        return lastChannel;
    }

    bool isChannelInUse (int channel) const // 15 canales para 5 dedos: siempre queda alguno
    {
        return std::any_of (hands.begin(), hands.end(), [channel] (const Hand& hand)
        {
            return hand.note != PadHand::noNote && hand.channel == channel;
        });
    }

    std::array<Hand, TouchFingers::maxFingers> hands {};
    std::array<Voice, numChannels> voices {};
    std::optional<PadHand::Touch> common;
    Following following = Following::shared;
    double silentFor = 1000.0; // s desde que se levantó el último dedo
    float lastOffset = 0.0f;
    bool jumps = false; // en este bloque ha empezado una nota: el desvío y el nivel no se suavizan
    int lastChannel = sharedChannel;
};
