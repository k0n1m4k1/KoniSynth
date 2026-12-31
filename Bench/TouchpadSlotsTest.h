// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// touchpadslotstest: de los eventos de un panel táctil de Linux a sus dedos (Source/Midi/TouchpadSlots.h), sin panel. La
// incluye KoniBench.cpp, tras TouchpadTest.h
#pragma once

#include "../Source/Midi/TouchpadSlots.h"

namespace TouchpadSlotsTest
{
using Touchpad::Slots;
using Touchpad::Touch;

struct Panel // cuatro dedos, de 0 a 1000 en X y de -500 a 500 en Y
{
    Slots slots { 4, { 0, 1000 }, { -500, 500 } };
    std::vector<Touch> touches;

    void send (int type, int code, int value)
    {
        slots.handle (type, code, value, [this] (const Touch& touch) { touches.push_back (touch); });
    }
    void set (Slots::AbsoluteCode code, int value) { send (Slots::absolute, code, value); }

    std::vector<Touch> report() // cierra el informe y devuelve lo que ha contado
    {
        send (Slots::sync, Slots::report, 0);
        return std::exchange (touches, {});
    }
    void land (int slot, int tracking, int x, int y)
    {
        set (Slots::slotCode, slot);
        set (Slots::trackingCode, tracking);
        set (Slots::xCode, x);
        set (Slots::yCode, y);
    }
};

inline void checkFingers (TouchpadTest::Checks& checks)
{
    Panel panel;
    panel.land (0, 10, 250, 0);
    panel.land (1, 11, 1000, 500);
    auto told = panel.report();
    checks.isTrue ("dos dedos en un informe, cada uno en su sitio",
                   told.size() == 2 && told[0].isDown && TouchpadTest::isClose (told[0].x, 0.25f)
                       && TouchpadTest::isClose (told[0].y, 0.5f) && told[1].finger == 1
                       && TouchpadTest::isClose (told[1].x, 1.0f) && TouchpadTest::isClose (told[1].y, 1.0f));

    panel.set (Slots::xCode, 500);
    told = panel.report();
    checks.isTrue ("solo cuenta el que se mueve, en la última ranura", told.size() == 1 && told[0].finger == 1);
    checks.isTrue ("un informe sin cambios no cuenta nada", panel.report().empty());

    panel.set (Slots::trackingCode, Slots::noFinger);
    told = panel.report();
    checks.isTrue ("al levantarse llega una vez", told.size() == 1 && ! told[0].isDown && panel.report().empty());

    panel.set (Slots::slotCode, 0);
    panel.set (Slots::trackingCode, 12);
    told = panel.report();
    checks.isTrue ("otro dedo en la misma ranura: levanta y apoya", told.size() == 2 && ! told[0].isDown && told[1].isDown);

    panel.land (7, 13, 0, 0);
    checks.isTrue ("una ranura que no existe se ignora", panel.report().empty());
}

inline void checkLostEvents (TouchpadTest::Checks& checks)
{
    Panel panel;
    panel.land (0, 10, 250, 0);
    panel.report();
    panel.send (Slots::sync, Slots::dropped, 0);
    panel.set (Slots::xCode, 900);
    checks.isTrue ("con eventos perdidos no cuenta nada y pide el estado", panel.report().empty() && panel.slots.wantsState());

    std::vector<Slots::Slot> state (4);
    state[2] = { 20, 100, 100 };
    panel.slots.setAll (state, 2);
    panel.slots.deliverChanges ([&panel] (const Touch& touch) { panel.touches.push_back (touch); });
    const auto told = std::exchange (panel.touches, {});
    checks.isTrue ("al releerlo, levanta el que se fue y apoya el nuevo",
                   told.size() == 2 && told[0].finger == 0 && ! told[0].isDown && told[1].finger == 2 && told[1].isDown);
    checks.isTrue ("y vuelve a escuchar", ! panel.slots.wantsState() && panel.slots.hasFingers());
}

inline int run()
{
    TouchpadTest::Checks checks;
    checkFingers (checks);
    checkLostEvents (checks);
    std::printf ("%d comprobaciones, %d fallos\n", checks.numDone, checks.numFailed);
    return checks.numFailed == 0 ? 0 : 1;
}
} // namespace TouchpadSlotsTest
