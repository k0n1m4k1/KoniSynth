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
    rig.input.slides = true;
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

inline void checkJumping (Checks& checks)
{
    Rig rig;
    rig.touch (0, 60.0f, 0.5f);
    rig.block();
    checks.isTrue ("sin altura por canal, la fuerza sale de Y",
                   rig.count (true) == 1 && rig.played[0].getChannel() == 1 && rig.played[0].getVelocity() == 64);
    rig.touch (0, 60.55f, 0.5f);
    rig.block();
    checks.isTrue ("entre dos notas no tiembla", rig.played.empty());
    rig.touch (0, 62.0f, 0.5f);
    rig.block();
    checks.isTrue ("salta a la nota nueva antes de soltar la anterior",
                   rig.played.size() == 2 && rig.played[0].isNoteOn() && rig.played[1].isNoteOff());
    rig.touch (1, 62.0f, 0.5f);
    rig.block();
    rig.fingers.lift (0);
    rig.block();
    checks.isTrue ("dos dedos en la misma nota: la suelta el último", rig.played.empty());
    rig.fingers.lift (1);
    rig.block();
    checks.isTrue ("al levantar el último, se apaga", rig.count (false) == 1);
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
    snapping.input.slides = true;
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
    checkJumping (checks);
    checkEdges (checks);
    std::printf ("%d comprobaciones, %d fallos\n", checks.numDone, checks.numFailed);
    return checks.numFailed == 0 ? 0 : 1;
}
} // namespace TouchHandsTest
