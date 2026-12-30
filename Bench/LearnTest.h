// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// learntest: notas de pads y teclas del teclado numérico en MIDI Learn, y los pulsadores de los paneles de la Drum
// Machine (Source/Midi/MidiLearn.h y LearnButtons.h). La incluye KoniBench.cpp
#pragma once

#include "../Source/Midi/LearnButtons.h"
#include "../Source/Midi/MidiLearn.h"

namespace LearnTest
{
using Kind = MidiLearn::Kind;
using Sound = LearnButtons::Sound;

constexpr float drumMachineEngine = 5.0f;
constexpr float modelTr808 = 3.0f;
constexpr float modelTr909 = 6.0f;

// MidiLearn sin el plugin: hace de procesador, con un interruptor y una perilla como parámetros
struct Rig
{
    juce::AudioParameterBool toggle { juce::ParameterID { "toggle", 1 }, "Toggle", false };
    juce::AudioParameterFloat knob { juce::ParameterID { "knob", 1 }, "Knob", 0.0f, 1.0f, 0.0f };
    juce::Array<juce::AudioProcessorParameter*> params { &toggle, &knob };
    std::atomic<float> engine { drumMachineEngine };
    std::atomic<float> drumModel { modelTr909 };
    MidiLearn learn;
    juce::String heard; // "+nota/velocidad" al pulsar y "-nota" al soltar

    static constexpr int toggleTarget = 0;
    static constexpr int knobTarget = 1;

    Rig()
    {
        learn.engineParam = &engine;
        learn.drumModelParam = &drumModel;
        learn.setParameters (params);
        learn.onSound = [this] (const Sound& sound, bool isDown) { hear (sound, isDown); };
    }

    void hear (const Sound& sound, bool isDown)
    {
        heard << (isDown ? "+" : "-") << sound.number;
        if (isDown)
            heard << "/" << sound.velocity;
        heard << " ";
    }

    int button (const char* id) { return MidiLearn::buttonBase + learn.buttons.indexOf (id); }
    LearnButtons::Events events (int target) { return learn.buttons.takeEvents (target - MidiLearn::buttonBase); }

    // true: la nota se la ha quedado una asignación
    bool noteOn (int note) { return learn.handle (juce::MidiMessage::noteOn (1, note, 1.0f), params, true); }
    bool noteOff (int note) { return learn.handle (juce::MidiMessage::noteOff (1, note), params, true); }
    void controller (int number, int value)
    {
        learn.handle (juce::MidiMessage::controllerEvent (1, number, value), params, true);
    }

    juce::String takeHeard() { return std::exchange (heard, {}).trimEnd(); }
};

struct Checker
{
    int numPassed = 0;
    int numFailed = 0;

    void check (bool isRight, const juce::String& what)
    {
        std::printf ("%s  %s\n", isRight ? "OK   " : "FALLO", what.toRawUTF8());
        ++(isRight ? numPassed : numFailed);
    }
};

// Un pad se aprende con su nota y deja de sonar por el motor
inline void testPadPressesButton (Checker& c)
{
    Rig rig;
    const auto start = rig.button ("TR-909/START");
    c.check (! rig.noteOn (36), "sin asignar, la nota sigue su camino");
    rig.learn.startLearn (start, MidiLearn::levelEngine);
    c.check (rig.learn.watchesNotes(), "mientras aprende, mira las notas");
    const auto isTaken = rig.noteOn (36);
    c.check (isTaken && rig.learn.learning.load() < 0, "el primer golpe asigna la nota y se la queda");
    c.check (rig.learn.describe (start).startsWith ("Note 36"), "se describe como nota: " + rig.learn.describe (start));
    c.check (rig.events (start).presses == 1, "y pulsa el botón");
    c.check (rig.noteOff (36), "la suelta también es suya");
    c.check (rig.events (start).releases == 1, "y suelta el botón");
    c.check (! rig.noteOn (37), "otra nota no le afecta");
}

// Un pulsador de instrumento suena en el hilo de audio, sin pasar por el panel
inline void testInstrumentSoundsAtOnce (Checker& c)
{
    Rig rig;
    const auto key = rig.button ("TR-909/KEY 1");
    const auto index = key - MidiLearn::buttonBase;
    rig.learn.assign ({ MidiLearn::scopeGlobal, Kind::note, 40, key });
    rig.learn.buttons.publish (index, { Sound::Kind::note, 36, 127 });
    rig.noteOn (40);
    rig.learn.buttons.publish (index, {}); // el panel cambia de modo con el pad pulsado
    rig.noteOff (40);
    c.check (rig.takeHeard() == "+36/127 -36", "toca al pulsar y suelta lo mismo, aunque cambie el modo");
    const auto events = rig.events (key);
    c.check (events.played == 1 && events.presses == 0, "el panel sabe que ya ha sonado");
    rig.noteOn (40);
    c.check (rig.takeHeard().isEmpty() && rig.events (key).presses == 1, "fuera de ese modo, lo atiende el panel");
}

// El mismo pad sirve para un pulsador de cada kit
inline void testEachKitHasItsOwn (Checker& c)
{
    Rig rig;
    const auto tap808 = rig.button ("TR-808/TAP");
    const auto start909 = rig.button ("TR-909/START");
    rig.learn.assign ({ MidiLearn::scopeGlobal, Kind::note, 36, tap808 });
    rig.learn.assign ({ MidiLearn::scopeGlobal, Kind::note, 36, start909 });
    c.check (rig.learn.entries().size() == 2, "dos kits comparten la nota");
    rig.noteOn (36);
    c.check (rig.events (start909).presses == 1 && rig.events (tap808).presses == 0, "con la TR-909, solo el suyo");
    rig.drumModel = modelTr808;
    const auto isReleaseTaken = rig.noteOff (36);
    c.check (isReleaseTaken && rig.events (start909).releases == 1,
             "al cambiar de kit, la suelta llega al que se pulsó");
    rig.noteOn (36);
    c.check (rig.events (tap808).presses == 1, "con la TR-808, el otro");
    rig.noteOff (36);
    rig.engine = 0.0f;
    c.check (! rig.noteOn (36), "en otro motor, la nota vuelve a ser una nota");
    const auto stop909 = rig.button ("TR-909/STOP/CONT");
    rig.learn.assign ({ MidiLearn::scopeGlobal, Kind::note, 36, stop909 });
    c.check (rig.learn.entries().size() == 2, "en el mismo kit, la nota cambia de pulsador");
}

// El teclado numérico va aparte de la fuente MIDI
inline void testNumpad (Checker& c)
{
    Rig rig;
    const auto start = rig.button ("TR-909/START");
    const auto stop = rig.button ("TR-909/STOP/CONT");
    rig.learn.assign ({ MidiLearn::scopeGlobal, Kind::cc, 20, start });
    rig.learn.assign ({ MidiLearn::scopeGlobal, Kind::numpad, 5, start });
    const auto sources = rig.learn.describe (start);
    c.check (sources == "CC 20, Numpad 5", "un control con las dos fuentes: " + sources);
    c.check (rig.learn.numpadTarget (5) == start && rig.learn.numpadTarget (6) < 0, "cada tecla, su destino");
    rig.learn.assign ({ MidiLearn::scopeGlobal, Kind::numpad, 5, stop });
    c.check (rig.learn.numpadTarget (5) == stop && rig.learn.describe (start) == "CC 20",
             "la tecla pasa a otro control");
    rig.learn.remove (rig.learn.showing (stop, true));
    c.check (rig.learn.numpadTarget (5) < 0, "y se puede quitar");
    const MidiLearn::Entry onKnob { MidiLearn::scopeGlobal, Kind::numpad, MidiLearn::numpadDecimal, Rig::knobTarget };
    c.check (! rig.learn.assign (onKnob), "una perilla no admite teclas");
}

// Interruptores, acciones y pads que mandan CC en vez de notas
inline void testOtherTargets (Checker& c)
{
    Rig rig;
    rig.learn.assign ({ MidiLearn::scopeGlobal, Kind::note, 50, Rig::toggleTarget });
    rig.noteOn (50);
    const auto isOnAfterFirst = rig.toggle.get();
    rig.noteOff (50);
    rig.noteOn (50);
    c.check (isOnAfterFirst && ! rig.toggle.get(), "cada golpe cambia un interruptor");
    rig.learn.assign ({ MidiLearn::scopeGlobal, Kind::note, 51, MidiLearn::actionBase + MidiLearn::actionPanic });
    rig.noteOn (51);
    c.check (rig.learn.takeAction (MidiLearn::actionPanic), "una nota dispara PANIC");
    const auto start = rig.button ("TR-909/START");
    rig.learn.assign ({ MidiLearn::scopeGlobal, Kind::cc, 21, start });
    for (const auto value : { 127, 100, 0, 127 })
        rig.controller (21, value);
    const auto events = rig.events (start);
    c.check (events.presses == 2 && events.releases == 1, "un CC pulsa al pasar de 64 y suelta por debajo");
}

// Lo que se guarda en el proyecto y en los presets
inline void testSavedText (Checker& c)
{
    auto areSame = true;
    for (const auto* text : { "cc74", "cc1+33", "bend", "nrpn1234", "note36", "numpad0", "numpad9", "numpaddot" })
    {
        const auto source = MidiLearn::parseSource (text);
        areSame = areSame && source.has_value() && MidiLearn::sourceId (*source) == text;
    }
    c.check (areSame, "cada fuente se guarda y se lee igual");
    auto areRejected = true;
    for (const auto* text : { "note128", "note", "numpad10", "numpad", "numpadx" })
        areRejected = areRejected && ! MidiLearn::parseSource (text).has_value();
    c.check (areRejected, "lo que no existe se rechaza");
    c.check (LearnButtons::idFromPanel ("808start") == "TR-808/START"
                 && LearnButtons::idFromPanel ("808mode").isEmpty(),
             "los pedales guardados con la 1.3.0 siguen valiendo");
    LearnButtons buttons;
    c.check (buttons.indexOf ("TR-000/START") < 0, "un kit desconocido no se da de alta");
    const auto first = buttons.indexOf ("DMX/BASS 1");
    c.check (first >= 0 && buttons.indexOf ("DMX/BASS 1") == first && buttons.idOf (first) == "DMX/BASS 1",
             "un pulsador tiene siempre el mismo número");
}

inline int run()
{
    Checker c;
    testPadPressesButton (c);
    testInstrumentSoundsAtOnce (c);
    testEachKitHasItsOwn (c);
    testNumpad (c);
    testOtherTargets (c);
    testSavedText (c);
    std::printf ("%d fallos\n", c.numFailed);
    return c.numFailed == 0 ? 0 : 1;
}
}
