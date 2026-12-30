// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// touchhandstest: los dedos del panel táctil sobre el pad X/Y (Source/Midi/TouchHands.h), sin panel ni plugin. La
// incluye KoniBench.cpp, tras TouchpadTest.h
#pragma once

#include <set>

#include "../Source/Midi/TouchHands.h"

namespace TouchHandsTest
{
using TouchpadTest::Checks;

// Dedos, manos y las notas que salen, como en un bloque de audio
struct Rig
{
    TouchFingers fingers;
    TouchHands hands;
    TouchHands::Input input;
    std::vector<juce::MidiMessage> played; // en el último bloque

    Rig()
    {
        input.range = { 24.0f, 96.0f };
        input.isActive = true;
    }

    void block()
    {
        played.clear();
        hands.advance (fingers, input, [this] (const juce::MidiMessage& message) { played.push_back (message); });
    }

    void touch (int finger, float pitch, float y) { fingers.touch (finger, input.range.positionOf (pitch), y); }

    bool isTouching (float offset, float gain) const // adónde lleva la mano del pad
    {
        const auto& touch = hands.padTouch();
        return touch.has_value() && std::abs (touch->offset - offset) < 0.01f && std::abs (touch->gain - gain) < 0.001f;
    }

    int count (bool isOn) const
    {
        return (int) std::count_if (played.begin(), played.end(), [isOn] (const auto& message)
        {
            return message.isNoteOn() == isOn;
        });
    }
};

inline void checkSliding (Checks& checks)
{
    Rig rig;
    rig.input.following = TouchHands::Following::ownVoices;
    rig.touch (0, 60.0f, 1.0f);
    rig.touch (1, 64.0f, 0.5f);
    rig.touch (2, 67.0f, 1.0f);
    rig.touch (3, 71.0f, 1.0f);
    rig.block();
    std::set<int> channels;
    for (const auto& message : rig.played)
        channels.insert (message.getChannel());
    checks.isTrue ("cuatro dedos, cuatro notas en canales distintos", rig.count (true) == 4 && channels.size() == 4);
    checks.isTrue ("ninguna en el canal del teclado", channels.count (1) == 0);
    if (rig.played.size() != 4)
        return;

    const auto first = rig.played[0].getChannel(), second = rig.played[1].getChannel();
    constexpr float halfLevel = 0.25f; // 40 log10 (0,5) = -12 dB
    checks.isTrue ("cada una con su nivel", std::abs (rig.hands.voiceOf (second).gain - halfLevel) < 0.001f
                                                && std::abs (rig.hands.voiceOf (first).gain - 1.0f) < 0.001f);
    rig.touch (0, 65.5f, 1.0f);
    rig.block();
    checks.isTrue ("deslizar cambia la altura de su nota sin volver a atacar",
                   rig.played.empty() && std::abs (rig.hands.voiceOf (first).offset - 5.5f) < 0.01f);
    checks.isTrue ("y no la de las demás", std::abs (rig.hands.voiceOf (second).offset) < 0.01f);
    rig.fingers.lift (0);
    rig.block();
    checks.isTrue ("levantar un dedo apaga solo su nota",
                   rig.count (false) == 1 && rig.played[0].getChannel() == first);
    checks.isTrue ("la caída conserva su altura", std::abs (rig.hands.voiceOf (first).offset - 5.5f) < 0.01f);
}

// Desvío común: un dedo desliza como el ratón; con varios, cada uno salta de nota en nota
inline void checkShared (Checks& checks)
{
    Rig rig;
    rig.touch (0, 60.0f, 0.5f);
    rig.block();
    checks.isTrue ("un dedo: su nota, en el canal del teclado",
                   rig.count (true) == 1 && rig.played[0].getChannel() == 1);
    checks.isTrue ("Y es el nivel", rig.isTouching (0.0f, 0.25f)); // 40 log10 (0,5) = -12 dB
    rig.touch (0, 65.5f, 1.0f);
    rig.block();
    checks.isTrue ("desliza sin volver a atacar", rig.played.empty() && rig.isTouching (5.5f, 1.0f));
    rig.touch (1, 72.0f, 1.0f);
    rig.block();
    checks.isTrue ("con dos dedos, cada uno en su nota y sin desvío",
                   rig.count (true) == 2 && rig.count (false) == 1 && rig.isTouching (0.0f, 1.0f));
    rig.touch (1, 72.55f, 1.0f);
    rig.block();
    checks.isTrue ("entre dos notas no tiembla", rig.played.empty());
    rig.touch (1, 74.0f, 1.0f);
    rig.block();
    checks.isTrue ("salta a la nota nueva antes de soltar la anterior",
                   rig.played.size() == 2 && rig.played[0].isNoteOn() && rig.played[1].isNoteOff());
    rig.fingers.lift (0);
    rig.block();
    rig.fingers.lift (1);
    rig.block();
    checks.isTrue ("al levantar el último, se apaga y suelta la mano",
                   rig.count (false) == 1 && ! rig.hands.padTouch().has_value());
    rig.input.movesLevel = false;
    rig.touch (0, 60.0f, 0.1f);
    rig.block();
    checks.isTrue ("con Y en otra cosa, nivel entero", rig.isTouching (0.0f, 1.0f));
}

// Snap con el desvío común: un dedo que desliza va de semitono en semitono, o por las notas de la escala, sin atacar
inline void checkSharedSnap (Checks& checks)
{
    Rig rig;
    rig.input.snapsToNotes = true;
    rig.touch (0, 60.3f, 1.0f);
    rig.block();
    checks.isTrue ("con Snap, el dedo empieza en el semitono", rig.count (true) == 1 && rig.isTouching (0.0f, 1.0f));
    rig.touch (0, 61.6f, 1.0f);
    rig.block();
    checks.isTrue ("y al deslizar salta al más cercano", rig.played.empty() && rig.isTouching (2.0f, 1.0f));
    constexpr int cMajor = 0b101010110101;
    rig.input.scaleMask = cMajor;
    rig.touch (0, 63.4f, 1.0f);
    rig.block();
    checks.isTrue ("con una escala, a su nota más cercana", rig.played.empty() && rig.isTouching (4.0f, 1.0f));
}

// Una sola voz: manda el último dedo
inline void checkLastFinger (Checks& checks)
{
    Rig rig;
    rig.input.following = TouchHands::Following::lastFinger;
    rig.touch (0, 60.0f, 1.0f);
    rig.block();
    rig.touch (0, 62.3f, 1.0f);
    rig.block();
    checks.isTrue ("una voz: desliza", rig.played.empty() && rig.isTouching (2.3f, 1.0f));
    rig.touch (1, 67.0f, 1.0f);
    rig.block();
    checks.isTrue ("el segundo dedo liga: entra su nota y se va la primera",
                   rig.played.size() == 2 && rig.played[0].isNoteOn() && rig.played[0].getNoteNumber() == 67
                       && rig.played[1].isNoteOff() && rig.isTouching (0.0f, 1.0f));
    rig.fingers.lift (1);
    rig.block();
    checks.isTrue ("al levantarlo vuelve al primero, donde esté",
                   rig.count (true) == 1 && rig.played[0].getNoteNumber() == 62 && rig.isTouching (0.3f, 1.0f));
}

// La mano del pad (PadHand) sigue al dedo y suelta la nota del ratón
inline void checkPadHand (Checks& checks)
{
    constexpr double blockTime = 0.01; // s
    PadHand hand;
    PadHand::Input mouse;
    mouse.y = 1.0f;
    mouse.widestOffset = 72.0f;
    hand.advance (blockTime, mouse);
    auto touched = mouse;
    touched.touch = PadHand::Touch { 3.0f, 1.0f, true };
    const auto notes = hand.advance (blockTime, touched);
    checks.isTrue ("el táctil toma la mano del ratón", notes.off == 60 && std::abs (hand.offset() - 3.0f) < 0.001f);
}

inline void checkEdges (Checks& checks)
{
    Rig rig;
    rig.touch (0, 60.0f, 1.0f);
    rig.fingers.lift (0);
    rig.block();
    const auto sounded = rig.count (true) == 1;
    rig.block();
    checks.isTrue ("un toque más corto que un bloque suena y se apaga", sounded && rig.count (false) == 1);

    rig.touch (0, 60.0f, 1.0f);
    rig.block();
    rig.input.isActive = false;
    rig.block();
    checks.isTrue ("al desactivarse suelta las notas", rig.count (false) == 1);
    rig.input.isActive = true;
    rig.block();
    checks.isTrue ("un dedo que seguía apoyado no suena al volver", rig.played.empty());

    rig.fingers.liftAll();
    rig.block();
    for (int finger = 0; finger < TouchFingers::maxFingers + 1; ++finger)
        rig.touch (finger, 60.0f + 2.0f * (float) finger, 1.0f);
    rig.block();
    checks.isTrue ("un dedo de más se ignora", rig.count (true) == TouchFingers::maxFingers);

    constexpr int cMajor = 0b101010110101;
    Rig snapping;
    snapping.input.following = TouchHands::Following::ownVoices;
    snapping.input.snapsToNotes = true;
    snapping.input.scaleMask = cMajor;
    snapping.touch (0, 61.2f, 1.0f);
    snapping.block();
    const auto isOnScale = snapping.count (true) == 1 && snapping.played[0].getNoteNumber() == 62;
    checks.isTrue ("con Snap, la nota es de la escala y sin desvío",
                   isOnScale && snapping.hands.voiceOf (snapping.played[0].getChannel()).offset == 0.0f);
}

inline int run()
{
    Checks checks;
    checkSliding (checks);
    checkShared (checks);
    checkSharedSnap (checks);
    checkLastFinger (checks);
    checkPadHand (checks);
    checkEdges (checks);
    std::printf ("%d comprobaciones, %d fallos\n", checks.numDone, checks.numFailed);
    return checks.numFailed == 0 ? 0 : 1;
}
} // namespace TouchHandsTest
