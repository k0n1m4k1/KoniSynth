// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp antes de Engines/VL1.h y desde KoniBench (vl1rectest); solo necesita JUCE.
#pragma once

#include <array>
#include <atomic>

// Memoria de melodía del Casio VL-1: grabar en REC, One Key Play y Auto Play (manual, caps. 7 y 8, p. 16-22 impresas).
// Aquí solo está la lógica, sin sonido: el motor (VL1) le cuenta las teclas y los ticks y toca lo que le devuelve.
//
// Cada nota guarda cuánto dura (gate) y cuánto falta desde que empieza hasta la siguiente (step), en ticks del reloj de
// tempo: 32 por negra. Así TEMPO cambia la velocidad de la melodía y del ritmo a la vez (p. 22), y al insertar o borrar
// una nota las demás conservan su medida. El orden de los casos sigue el manual; lo que este no dice
// se toma del emulador de PolyValens (Sequencer.cpp y VL1.cpp, 2006, CC0/MIT) o se marca como supuesto.
//
// Todo en el hilo de audio, salvo SharedMelody (abajo), que es lo que comparte con el de mensajes.
class VL1Recorder
{
public:
    static constexpr int capacity = 100;     // "Up to 100 notes can be stored" (p. 18)
    static constexpr int repeatPlays = 4;    // DEL y AUTO PLAY: "The melody can be repeated 4 times" (p. 20)
    static constexpr int maxGate = 4095;     // topes del empaquetado de SharedMelody: 59 s y 118 s con el tempo a 0
    static constexpr int maxStep = 8191;

    struct Note
    {
        int key = 60; // nota MIDI
        int gate = 1; // ticks que suena
        int step = 1; // ticks hasta el principio de la siguiente
    };

    enum class Stored { appended, inserted, memoryFull };

    // Lo que hay que tocar en un tick de Auto Play
    struct Cue
    {
        int noteToStart = -1;
        bool releasesNote = false;
        bool hasFinished = false;
    };

    int size() const noexcept { return count; }
    // Notas ya recorridas: la siguiente tecla graba o toca en este punto
    int position() const noexcept { return cursor; }
    const Note& note (int index) const noexcept { return notes[(size_t) index]; }
    bool isPlaying() const noexcept { return isAutoPlaying && ! isPaused; }
    bool isAutoPlayOn() const noexcept { return isAutoPlaying; }
    bool isOverflowShown() const noexcept { return hasOverflowed; }

    // RESET y cambio de modo: al principio de la melodía, sin tocar lo grabado
    void rewind() noexcept
    {
        cursor = 0;
        openNote = -1;
        hasTiming = false;
        replacedStep = 0;
        isAutoPlaying = false;
        isPaused = false;
        hasOverflowed = false;
    }

    // ML-C en REC
    void clear() noexcept
    {
        count = 0;
        rewind();
    }

    void load (const Note* source, int numNotes) noexcept
    {
        clear();
        count = juce::jlimit (0, capacity, numNotes);
        for (int i = 0; i < count; ++i)
            notes[(size_t) i] = source[i];
    }

    // Tecla del teclado en REC: se guarda en la posición actual (al final o, si se llegó con One Key Play, en medio)
    Stored record (int key) noexcept
    {
        if (count == capacity)
        {
            hasOverflowed = true;
            return Stored::memoryFull;
        }
        const auto isInsertion = cursor < count;
        Note added;
        added.key = key;
        if (replacedStep > 0)
            added.step = replacedStep; // sustituye a la borrada: empieza cuando ella y la siguiente no se mueve
        else if (cursor > 0)
            added.step = stepAfterPrevious (isInsertion);
        replacedStep = 0;

        for (int i = count; i > cursor; --i)
            notes[(size_t) i] = notes[(size_t) i - 1];
        notes[(size_t) cursor] = added;
        ++count;
        openCurrentNote();
        return isInsertion ? Stored::inserted : Stored::appended;
    }

    // Se suelta la tecla de la última nota grabada o tocada en REC: fija su duración
    void closeNote (int key) noexcept
    {
        if (openNote < 0 || notes[(size_t) openNote].key != key)
            return;
        notes[(size_t) openNote].gate = juce::jlimit (1, maxGate, ticksSinceOnset);
        openNote = -1;
    }

    // DEL en REC: borra la última recorrida. false si no hay ninguna antes de la posición actual
    bool removePrevious() noexcept
    {
        if (cursor == 0)
            return false;
        --cursor;
        replacedStep = notes[(size_t) cursor].step;
        for (int i = cursor; i + 1 < count; ++i)
            notes[(size_t) i] = notes[(size_t) i + 1];
        --count;
        openNote = -1;
        hasOverflowed = false;
        return true;
    }

    // ONE KEY PLAY: la nota siguiente, o -1 sin melodía. Tras la última vuelve a la primera ("Repeat Play", p. 19).
    // En REC (retimes) el ritmo con que se pulsa pasa a ser el de la melodía (Auto Play, método 1, p. 20)
    int playNext (bool retimes) noexcept
    {
        if (count == 0 || isPlaying())
            return -1;
        replacedStep = 0;
        if (cursor == count)
        {
            cursor = 0;
            hasTiming = false;
        }
        if (retimes)
            measureStep();
        openCurrentNote();
        if (! retimes)
            openNote = -1; // en PLAY no se cambia lo grabado
        const auto& played = notes[(size_t) cursor - 1];
        ticksToNext = played.step; // por si la melodía estaba en pausa: AUTO PLAY sigue desde aquí
        return played.key;
    }

    // AUTO PLAY desde el principio; false sin melodía. repeats: veces que suena entera
    bool startAutoPlay (int repeats) noexcept
    {
        if (count == 0)
            return false;
        rewind();
        isAutoPlaying = true;
        playsLeft = repeats;
        ticksToNext = 1; // la primera nota, en el tick siguiente
        ticksToRelease = 0;
        return true;
    }

    // AUTO PLAY con la melodía en marcha: pausa y sigue donde estaba (p. 22)
    void togglePause() noexcept { isPaused = ! isPaused; }

    // Un tick del reloj de tempo
    Cue tick() noexcept
    {
        ticksSinceOnset = juce::jmin (ticksSinceOnset + 1, maxStep);
        Cue cue;
        if (! isPlaying())
            return cue;
        if (ticksToRelease > 0 && --ticksToRelease == 0)
            cue.releasesNote = true;
        if (--ticksToNext > 0)
            return cue;
        if (cursor == count && --playsLeft <= 0)
        {
            isAutoPlaying = false; // la posición se queda al final: One Key Play vuelve a empezar y REC añade detrás
            hasTiming = false;
            cue.hasFinished = true;
            return cue;
        }
        if (cursor == count)
            cursor = 0;
        startCurrentNote (cue);
        return cue;
    }

private:
    // Distancia provisional de una nota nueva a la siguiente, hasta que se mida: insertada, la que tenía la anterior;
    // al final, la que se acaba de medir (la guardada en la anterior aún no vale)
    int stepAfterPrevious (bool isInsertion) noexcept
    {
        const auto& previous = notes[(size_t) cursor - 1];
        const auto storedStep = previous.step;
        measureStep();
        return isInsertion ? storedStep : previous.step;
    }

    // El tiempo desde la nota anterior es su distancia a la que empieza ahora
    void measureStep() noexcept
    {
        if (cursor > 0 && hasTiming)
            notes[(size_t) cursor - 1].step = juce::jlimit (1, maxStep, ticksSinceOnset);
    }

    void openCurrentNote() noexcept
    {
        openNote = cursor;
        ++cursor;
        ticksSinceOnset = 0;
        hasTiming = true;
    }

    void startCurrentNote (Cue& cue) noexcept
    {
        const auto& current = notes[(size_t) cursor];
        ++cursor;
        cue.noteToStart = current.key;
        ticksToRelease = current.gate;
        // Tras la última no hay otra nota que mida su distancia: la melodía acaba, o se repite, al soltarla (supuesto)
        ticksToNext = cursor == count ? current.gate : current.step;
    }

    std::array<Note, capacity> notes {};
    int count = 0;
    int cursor = 0;
    int openNote = -1;        // nota cuya duración se está midiendo; -1, ninguna
    int ticksSinceOnset = 0;
    bool hasTiming = false;   // hay una nota anterior desde la que medir (no tras RESET)
    int replacedStep = 0;     // step de la nota borrada con DEL, para la que la sustituya; 0, ninguna
    bool hasOverflowed = false;

    bool isAutoPlaying = false;
    bool isPaused = false;
    int playsLeft = 0;
    int ticksToNext = 0;
    int ticksToRelease = 0;
};

//==============================================================================
// Copia de la melodía para guardarla con el proyecto. El audio la escribe cada vez que cambia; el hilo de mensajes la
// lee al guardar y la escribe al cargar. Una nota cabe en 32 bits (nota 7, gate 12, step 13), así que ninguna se lee a
// medias
class SharedMelody
{
public:
    void store (const VL1Recorder& recorder) noexcept
    {
        for (int i = 0; i < recorder.size(); ++i)
            packed[(size_t) i].store (pack (recorder.note (i)), std::memory_order_relaxed);
        count.store (recorder.size(), std::memory_order_release);
    }

    void loadInto (VL1Recorder& recorder) const noexcept
    {
        std::array<VL1Recorder::Note, VL1Recorder::capacity> notes {};
        const auto numNotes = count.load (std::memory_order_acquire);
        for (int i = 0; i < numNotes; ++i)
            notes[(size_t) i] = unpack (packed[(size_t) i].load (std::memory_order_relaxed));
        recorder.load (notes.data(), numNotes);
    }

    int size() const noexcept { return count.load (std::memory_order_acquire); }

    // Un número hexadecimal por nota, separados por espacios
    juce::String toText() const
    {
        juce::StringArray words;
        for (int i = 0; i < size(); ++i)
            words.add (juce::String::toHexString ((int) packed[(size_t) i].load (std::memory_order_relaxed)));
        return words.joinIntoString (" ");
    }

    // Un texto dañado no puede dar notas fuera de rango: unpack las limita
    void fromText (const juce::String& text)
    {
        const auto words = juce::StringArray::fromTokens (text, " ", {});
        const auto numNotes = juce::jmin (VL1Recorder::capacity, words.size());
        for (int i = 0; i < numNotes; ++i)
            packed[(size_t) i].store ((juce::uint32) words[i].getHexValue32(), std::memory_order_relaxed);
        count.store (numNotes, std::memory_order_release);
    }

private:
    static juce::uint32 pack (const VL1Recorder::Note& note) noexcept
    {
        return (juce::uint32) note.key | (juce::uint32) note.gate << 7 | (juce::uint32) note.step << 19;
    }

    static VL1Recorder::Note unpack (juce::uint32 word) noexcept
    {
        VL1Recorder::Note note;
        note.key = (int) (word & 0x7fu);
        note.gate = juce::jmax (1, (int) (word >> 7 & 0xfffu));
        note.step = juce::jmax (1, (int) (word >> 19));
        return note;
    }

    std::array<std::atomic<juce::uint32>, VL1Recorder::capacity> packed {};
    std::atomic<int> count { 0 };
};
