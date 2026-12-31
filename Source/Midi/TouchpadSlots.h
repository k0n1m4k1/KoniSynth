// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Dedos de un panel táctil de Linux a partir de sus eventos (protocolo B: el panel numera los dedos por ranuras y solo
// manda lo que cambia). Sin llamadas al sistema: KoniBench lo prueba en cualquiera (Bench/TouchpadSlotsTest.h)
// Protocolo: https://docs.kernel.org/input/multi-touch-protocol.html
#pragma once

#include <algorithm>
#include <vector>

#include "TouchpadReader.h"

namespace Touchpad
{
class Slots
{
public:
    // Los de linux/input-event-codes.h
    enum Type { sync = 0x00, absolute = 0x03 };
    enum SyncCode { report = 0, dropped = 3 };
    enum AbsoluteCode { slotCode = 0x2f, xCode = 0x35, yCode = 0x36, trackingCode = 0x39 };

    static constexpr int noFinger = -1; // número de seguimiento de una ranura libre

    struct Axis
    {
        int lowest = 0, highest = 0;
        float normalise (int value) const
        {
            if (highest <= lowest)
                return 0.0f;
            const auto position = ((float) value - (float) lowest) / ((float) highest - (float) lowest);
            return std::clamp (position, 0.0f, 1.0f);
        }
    };

    struct Slot
    {
        int tracking = noFinger;
        int x = 0, y = 0;
    };

    Slots (size_t count, Axis xAxis, Axis yAxis) : horizontal (xAxis), vertical (yAxis), slots (count), told (count) {}

    // El estado completo, leído del aparato: al abrirlo y cuando se pierden eventos
    void setAll (const std::vector<Slot>& state, int currentSlot)
    {
        std::copy_n (state.begin(), std::min (state.size(), slots.size()), slots.begin());
        current = currentSlot;
        isIncomplete = false;
        needsState = false;
    }

    // Un evento. deliver recibe los toques al cerrarse cada informe
    template <typename Deliver>
    void handle (int type, int code, int value, const Deliver& deliver)
    {
        if (type == sync)
        {
            closeReport (code, deliver);
            return;
        }
        if (type != absolute || isIncomplete)
            return;
        if (code == slotCode)
            current = value;
        else if (current >= 0 && (size_t) current < slots.size())
            update (slots[(size_t) current], code, value);
    }

    // Cuenta lo que ha cambiado desde la última vez
    template <typename Deliver>
    void deliverChanges (const Deliver& deliver)
    {
        for (size_t index = 0; index < slots.size(); ++index)
        {
            const auto& now = slots[index];
            auto& before = told[index];
            const auto isSameFinger = now.tracking == before.tracking;
            if (before.tracking != noFinger && ! isSameFinger)
                deliver (touchOf (index, before, false));
            const auto hasMoved = now.x != before.x || now.y != before.y;
            if (now.tracking != noFinger && (! isSameFinger || hasMoved))
                deliver (touchOf (index, now, true));
            before = now;
        }
    }

    bool hasFingers() const
    {
        return std::any_of (slots.begin(), slots.end(), [] (const Slot& slot) { return slot.tracking != noFinger; });
    }

    bool wantsState() const { return needsState; } // se han perdido eventos: hay que llamar a setAll

private:
    static void update (Slot& slot, int code, int value)
    {
        if (code == trackingCode)
            slot.tracking = value;
        else if (code == xCode)
            slot.x = value;
        else if (code == yCode)
            slot.y = value;
    }

    // Tras SYN_DROPPED no vale nada hasta el informe siguiente, y después hay que releer el estado
    template <typename Deliver>
    void closeReport (int code, const Deliver& deliver)
    {
        if (code == dropped)
            isIncomplete = true;
        else if (code == report && isIncomplete)
            needsState = true;
        else if (code == report)
            deliverChanges (deliver);
    }

    Touch touchOf (size_t index, const Slot& slot, bool isDown) const
    {
        return { (int) index, isDown, horizontal.normalise (slot.x), vertical.normalise (slot.y) };
    }

    Axis horizontal, vertical;
    std::vector<Slot> slots, told; // lo que hay y lo que ya se ha contado
    int current = 0;
    bool isIncomplete = false, needsState = false;
};
} // namespace Touchpad
