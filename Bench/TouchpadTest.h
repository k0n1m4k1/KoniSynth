// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// touchpadtest: reparto en zonas y golpes del panel táctil (Source/Midi/TouchpadZones.h y TouchpadDrums.h), sin panel
// ni plugin. La incluye KoniBench.cpp
#pragma once

#include <cstdio>

#include "../Source/Midi/TouchpadDrums.h"

namespace TouchpadTest
{
using Place = TouchpadZones::Place;

struct Checks
{
    int numDone = 0, numFailed = 0;

    void isTrue (const char* what, bool isGood)
    {
        std::printf ("%s %s\n", isGood ? "OK   " : "FALLO", what);
        ++numDone;
        if (! isGood)
            ++numFailed;
    }
};

inline bool isClose (float first, float second) { return std::abs (first - second) < 1.0e-4f; }

// Las zonas llenan la superficie: su área suma 1
inline bool coversAll (const TouchpadZones& zones)
{
    auto total = 0.0f;
    for (size_t row = 0; row < zones.getRows().size(); ++row)
        for (size_t column = 0; column < zones.getRows()[row].zones.size(); ++column)
        {
            const auto area = zones.areaOf ({ row, column });
            total += area.getWidth() * area.getHeight();
        }
    return isClose (total, 1.0f);
}

inline TouchpadZones withSplit (size_t index)
{
    TouchpadZones zones;
    zones.useSplit (TouchpadZones::splits()[index]);
    return zones;
}

inline void checkZones (Checks& checks)
{
    auto areAllFull = true, findTheirCentres = true;
    for (size_t split = 0; split < TouchpadZones::splits().size(); ++split)
    {
        const auto zones = withSplit (split);
        areAllFull = areAllFull && coversAll (zones);
        for (size_t row = 0; row < zones.getRows().size(); ++row)
            for (size_t column = 0; column < zones.getRows()[row].zones.size(); ++column)
            {
                const auto centre = zones.areaOf ({ row, column }).getCentre();
                findTheirCentres = findTheirCentres && zones.placeAt (centre.x, centre.y) == Place { row, column };
            }
    }
    checks.isTrue ("todas las divisiones llenan la superficie", areAllFull);
    checks.isTrue ("el centro de cada zona cae en ella", findTheirCentres);

    constexpr size_t twoAndOne = 3;
    auto zones = withSplit (twoAndOne);
    checks.isTrue ("las esquinas caen en la primera y la última zona",
                   zones.placeAt (0.0f, 0.0f) == Place { 0, 0 } && zones.placeAt (1.0f, 1.0f) == Place { 1, 0 });
    zones.moveColumnBorder ({ 0, 0 }, 0.7f);
    checks.isTrue ("mover un borde reparte el ancho",
                   isClose (zones.at ({ 0, 0 }).width, 0.7f) && isClose (zones.at ({ 0, 1 }).width, 0.3f));
    zones.moveRowBorder (0, 2.0f);
    checks.isTrue ("ninguna fila baja del mínimo",
                   isClose (zones.getRows()[1].height, TouchpadZones::smallestSide) && coversAll (zones));
}

inline void checkStrength (Checks& checks)
{
    constexpr size_t halves = 1;
    auto zones = withSplit (halves);
    const auto at = [&zones] (float x, float y) { return zones.velocityAt ({ 0, 0 }, x, y); }; // la mitad izquierda
    checks.isTrue ("más fuerte en el centro",
                   at (0.25f, 0.5f) == 127 && at (0.0f, 0.5f) == 40 && at (0.25f, 1.0f) == 40);
    const auto reach = zones.accentReach();
    checks.isTrue ("la línea del acento está en la velocidad 100",
                   std::abs (at (0.25f + 0.25f * reach, 0.5f) - 100) <= 1);
    zones.strength = TouchpadZones::Strength::edge;
    checks.isTrue ("más fuerte en el borde", at (0.25f, 0.5f) == 40 && at (0.0f, 0.5f) == 127);
    zones.strength = TouchpadZones::Strength::fixed;
    zones.at ({ 0, 0 }).velocity = 64;
    checks.isTrue ("fija, la de cada zona",
                   at (0.1f, 0.9f) == 64
                       && zones.velocityAt ({ 0, 1 }, 0.9f, 0.9f) == TouchpadZones::defaultVelocity);
    checks.isTrue ("fija, sin línea de acento", zones.accentReach() == 0.0f);
}

inline void checkText (Checks& checks)
{
    auto zones = withSplit (6);
    zones.moveRowBorder (0, 0.3f);
    zones.moveColumnBorder ({ 0, 1 }, 0.8f);
    zones.at ({ 1, 1 }) = { 60, 33, zones.at ({ 1, 1 }).width };
    zones.strength = TouchpadZones::Strength::edge;
    zones.loudest = 90;
    const auto copy = TouchpadZones::fromText (zones.toText());
    checks.isTrue ("guardar y cargar conserva notas, fuerza y tamaños",
                   copy.strength == zones.strength && copy.loudest == 90 && copy.at ({ 1, 1 }).note == 60
                       && copy.at ({ 1, 1 }).velocity == 33 && isClose (copy.getRows()[0].height, 0.3f)
                       && isClose (copy.areaOf ({ 0, 1 }).getRight(), 0.8f) && coversAll (copy));

    const TouchpadZones untouched;
    auto areAllSafe = true;
    for (const auto* damaged : { "", "null", "[]", "{", "{\"rows\":[]}",
                                 "{\"rows\":[{\"zones\":[]}]}", "{\"rows\":[1,2]}",
                                 "{\"rows\":[{},{},{},{},{}]}" })
        areAllSafe = areAllSafe && TouchpadZones::fromText (damaged) == untouched;
    checks.isTrue ("un texto dañado da el reparto de partida", areAllSafe);
    const auto noSizes = TouchpadZones::fromText ("{\"rows\":[{\"zones\":[{\"note\":300},{\"note\":38}]}]}");
    checks.isTrue ("sin tamaños, a partes iguales y con la nota dentro de MIDI",
                   coversAll (noSizes) && noSizes.at ({ 0, 0 }).note == 127
                       && isClose (noSizes.at ({ 0, 1 }).width, 0.5f));
}

// Golpes: lo que recibe el teclado en pantalla
inline void checkStrikes (Checks& checks)
{
    constexpr size_t halves = 1; // caja (38) a la izquierda y bombo (36) a la derecha
    constexpr int snare = 38, bass = 36;
    juce::MidiKeyboardState keyboard;
    auto isAllowed = true;
    TouchpadDrums drums (keyboard, [&isAllowed] { return isAllowed; });
    drums.setZones (withSplit (halves));
    const auto isOn = [&keyboard] (int note) { return keyboard.isNoteOn (1, note); };
    const auto down = [&drums] (int finger, float x) { drums.touchChanged ({ finger, true, x, 0.5f }); };
    const auto up = [&drums] (int finger) { drums.touchChanged ({ finger, false, 0.0f, 0.0f }); };

    down (0, 0.25f);
    down (1, 0.75f);
    checks.isTrue ("dos dedos, dos golpes a la vez", isOn (snare) && isOn (bass));
    down (0, 0.75f);
    up (1);
    checks.isTrue ("deslizarse a otra zona no la golpea", isOn (snare) && ! isOn (bass));
    down (2, 0.2f);
    up (0);
    checks.isTrue ("la nota la suelta el último dedo que la toca", isOn (snare));
    up (2);
    checks.isTrue ("al levantar todos no queda nada", ! isOn (snare));

    isAllowed = false;
    down (3, 0.25f);
    isAllowed = true;
    down (3, 0.25f);
    checks.isTrue ("un dedo apoyado cuando no podía sonar sigue mudo", ! isOn (snare));
    up (3);
    down (4, 0.25f);
    drums.touchesLost();
    checks.isTrue ("si se desconecta el panel, se sueltan las notas", ! isOn (snare));

    juce::MidiBuffer events;
    keyboard.processNextMidiBuffer (events, 0, 64, true);
    auto numStrikes = 0;
    for (const auto metadata : events)
        if (metadata.getMessage().isNoteOn())
            ++numStrikes;
    checks.isTrue ("cada dedo apoyado da un solo golpe", numStrikes == 4);
}

inline int run()
{
    Checks checks;
    checkZones (checks);
    checkStrength (checks);
    checkText (checks);
    checkStrikes (checks);
    std::printf ("%d comprobaciones, %d fallos\n", checks.numDone, checks.numFailed);
    return checks.numFailed == 0 ? 0 : 1;
}
} // namespace TouchpadTest
