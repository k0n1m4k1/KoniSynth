// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Quién escucha cada panel táctil: lo común a los lectores de los tres sistemas (Source/TouchpadReader*.cpp y .mm)
#pragma once

#include <map>
#include <mutex>
#include <string>

#include "TouchpadReader.h"

namespace Touchpad
{
class Listeners
{
public:
    void add (Listener& listener, const std::string& deviceId)
    {
        const std::lock_guard<std::mutex> guard (lock);
        wanted[&listener] = deviceId;
    }

    void remove (Listener& listener)
    {
        const std::lock_guard<std::mutex> guard (lock);
        wanted.erase (&listener);
    }

    void deliver (const std::string& deviceId, const Touch& touch)
    {
        const std::lock_guard<std::mutex> guard (lock);
        for (const auto& [listener, id] : wanted)
            if (id == deviceId)
                listener->touchChanged (touch);
    }

    void lose (const std::string& deviceId) // sus dedos ya no se levantarán
    {
        const std::lock_guard<std::mutex> guard (lock);
        for (const auto& [listener, id] : wanted)
            if (id == deviceId)
                listener->touchesLost();
    }

private:
    std::mutex lock;
    std::map<Listener*, std::string> wanted; // cada uno, con el panel que escucha
};
} // namespace Touchpad
