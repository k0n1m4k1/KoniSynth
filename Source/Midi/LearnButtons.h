// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Pulsadores de los paneles de la Drum Machine que se pueden asignar a un pad, un pedal o una tecla del teclado
// numérico (MidiLearn, destinos buttonBase + número). Cada uno se guarda por su id, "<kit>/<rótulo>" ("TR-909/START"),
// y el número solo vale mientras vive el plugin: se reparte al nombrarlo por primera vez.
#pragma once

#include <array>
#include <atomic>

class LearnButtons
{
public:
    static constexpr int capacity = 512; // hoy se nombran unos 260 entre todos los kits

    // Lo que toca un pulsador de instrumento. Lo publica su panel según el modo en que esté: el golpe suena desde el
    // hilo de audio, sin esperar a la interfaz (30 Hz, hasta 33 ms). Una nota, en su muestra; los demás, al empezar un
    // bloque. none: lo atiende el panel
    struct Sound
    {
        enum class Kind { none = 0, note, dmxDrum, paiaPad, sdsvPad };
        Kind kind = Kind::none;
        int number = 0;   // nota del canal 10, voz de la DMX, pad de la PAiA o pad del SDS-V
        int velocity = 0; // 1-127, en las notas y en los pads del SDS-V

        int packed() const { return ((int) kind << 16) | (velocity << 8) | number; }
        static Sound unpacked (int code) { return { (Kind) (code >> 16), code & 127, (code >> 8) & 127 }; }
    };

    // Lo ocurrido desde la última lectura del panel
    struct Events
    {
        int presses = 0;  // pulsaciones que tiene que atender el panel
        int played = 0;   // pulsaciones que ya han sonado
        int releases = 0;
    };

    //==========================================================================
    // Nombres (cualquier hilo menos el de audio)

    // Número de un pulsador; -1 si el kit no existe o la tabla está llena
    int indexOf (const juce::String& id)
    {
        const juce::ScopedLock lock (namesLock);
        if (const auto known = names.indexOf (id); known >= 0)
            return known;
        const auto kit = kitOf (id);
        if (kit < 0 || names.size() >= capacity)
            return -1;
        const auto index = names.size();
        buttons[(size_t) index].kit.store (kit);
        names.add (id);
        return index;
    }

    juce::String idOf (int index) const
    {
        const juce::ScopedLock lock (namesLock);
        return names[index];
    }

    // "TR-909/START" -> "TR-909 START"
    static juce::String displayName (const juce::String& id)
    {
        return id.upToFirstOccurrenceOf ("/", false, false) + " " + id.fromFirstOccurrenceOf ("/", false, false);
    }

    // Teclas que hasta la 1.3.0 se guardaban como mandos de panel ("panel:808start"); vacío si no es una de ellas
    static juce::String idFromPanel (const juce::String& panelId)
    {
        struct Renamed
        {
            const char* before;
            const char* now;
        };
        static constexpr Renamed renamed[] { { "808start", "TR-808/START" }, { "808tap", "TR-808/TAP" },
                                             { "606run", "TR-606/RUN" }, { "cr78start", "CR-78/START" },
                                             { "cr78manual", "CR-78/MANUAL" }, { "cr78write", "CR-78/WRITE" },
                                             { "dmxstart", "DMX/PLAY/STOP" } };
        for (const auto& key : renamed)
            if (panelId == key.before)
                return key.now;
        return {};
    }

    //==========================================================================
    // Cualquier hilo

    int kitOfButton (int index) const { return buttons[(size_t) index].kit.load (std::memory_order_relaxed); }

    void publish (int index, const Sound& sound) { buttons[(size_t) index].sound.store (sound.packed()); }

    // Pulsa o suelta. play (Sound, bool isDown) recibe lo que suena ya; lo demás espera a takeEvents. Al soltar suena
    // lo mismo que al pulsar, aunque el panel haya cambiado de modo entre medias
    template <typename Play>
    void press (int index, bool isDown, Play&& play)
    {
        auto& button = buttons[(size_t) index];
        if (! isDown)
        {
            button.releases.fetch_add (1);
            if (const auto held = button.heldSound.exchange (0); held != 0)
                play (Sound::unpacked (held), false);
            return;
        }
        const auto sound = button.sound.load();
        button.heldSound.store (sound);
        if (sound == 0)
        {
            button.presses.fetch_add (1);
            return;
        }
        button.played.fetch_add (1);
        play (Sound::unpacked (sound), true);
    }

    Events takeEvents (int index)
    {
        auto& button = buttons[(size_t) index];
        Events events;
        events.presses = button.presses.exchange (0);
        events.played = button.played.exchange (0);
        events.releases = button.releases.exchange (0);
        return events;
    }

private:
    struct Button
    {
        std::atomic<int> kit { -1 };
        std::atomic<int> sound { 0 };     // Sound::packed; 0 = lo atiende el panel
        std::atomic<int> heldSound { 0 }; // lo que sonó al pulsar y falta por soltar
        std::atomic<int> presses { 0 };
        std::atomic<int> played { 0 };
        std::atomic<int> releases { 0 };
    };

    // Kit de un id: su sitio en el parámetro drumModel. Los ids guardados llevan el nombre, así que un kit nuevo en
    // medio de la lista no los cambia
    static int kitOf (const juce::String& id)
    {
        static const juce::StringArray kits { "Mini Pops 7", "PAiA", "CR-78", "TR-808", "DMX",
                                              "TR-606", "SDS-V", "TR-909", "TR-707", "TR-727" };
        return kits.indexOf (id.upToFirstOccurrenceOf ("/", false, false));
    }

    juce::CriticalSection namesLock;
    juce::StringArray names;
    std::array<Button, (size_t) capacity> buttons;
};
