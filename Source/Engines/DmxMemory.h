// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
#pragma once

#include <algorithm>
#include <array>
#include <optional>
#include <vector>

//==============================================================================
// Memoria del secuenciador de la Oberheim DMX: 100 secuencias, 50 canciones, sus operaciones y su texto en disco.
// Solo necesita JUCE: la usan el plugin y la prueba dmxtest de KoniBench.
//
// Fuente: manual de usuario, 3.ª edición, junio de 1982 (PM; páginas impresas). [E] marca lo que el manual no dice.
//
// Un tic es 1/192 de nota, la resolución con QUANTIZE en OFF (PM p. 8). La confirma SWING: sus seis valores (50, 54,
// 58, 62, 66 y 71 %) son 12 a 17 tics de los 24 que duran dos semicorcheas
namespace DmxSeq
{
static constexpr int ticksPerWhole = 192;
static constexpr int ticksPerQuarter = ticksPerWhole / 4;
static constexpr int numSequences = 100;
static constexpr int numSongs = 50;
static constexpr int maxBars = 99;
static constexpr int maxBeatsPerBar = 99;
static constexpr int maxParts = 255; // de una canción

// Un sonido es una tecla del panel: tarjeta * 3 + variación (Dmx::Card). Cada tarjeta toca una variación a la vez
static constexpr int drumsPerCard = 3;
static constexpr int numDrums = 24;
using DrumMask = juce::uint32;
static constexpr DrumMask maskOf (int drum) { return 1u << drum; }
static constexpr DrumMask cardMaskOf (int drum) { return 7u << (drum / drumsPerCard * drumsPerCard); }

// Capacidad (PM p. 15): 2000 eventos. Una parte de canción ocupa un tercio de evento: aquí se cuenta en tercios
static constexpr int eventCost = 3;
static constexpr int partCost = 1;
static constexpr int capacity = 2000 * eventCost;

// Valores de nota del compás y del metrónomo: de negra a fusa, con tresillos (PM p. 6-7)
static constexpr std::array<int, 7> noteValues { 4, 6, 8, 12, 16, 24, 32 };
static constexpr int ticksOf (int noteValue) { return ticksPerWhole / noteValue; }

//==============================================================================
// Tempo. El aparato cuenta periodos de 1/9600 s (MAME dmx.cpp:876-879) y hace una interrupción por tic: el divisor es
// 12000 / BPM, entero en los 25, 80 y 250 BPM del manual [C]. Cerca del máximo no todos los tempos existen (PM p. 5).
// KoniSynth toca el número exacto del display, para no separarse del resto del sintetizador: a lo sumo, un 0,5 %
static constexpr int minTempo = 30; // el de drumTempo. El aparato baja a 25
static constexpr int maxTempo = 250;
static constexpr int defaultTempo = 80;

inline int nearestValidTempo (int beatsPerMinute)
{
    constexpr double periodsPerMinute = 12000.0;
    const auto divider = std::round (periodsPerMinute / (double) juce::jlimit (minTempo, maxTempo, beatsPerMinute));
    return juce::roundToInt (periodsPerMinute / divider);
}

inline bool isValidTempo (int beatsPerMinute) { return nearestValidTempo (beatsPerMinute) == beatsPerMinute; }

// Tempo válido siguiente en la dirección dada (1 o -1). En los extremos, el mismo
inline int stepTempo (int beatsPerMinute, int direction)
{
    auto next = beatsPerMinute + direction;
    while (next > minTempo && next < maxTempo && ! isValidTempo (next))
        next += direction;
    return juce::jlimit (minTempo, maxTempo, next);
}

//==============================================================================
// Rejilla de QUANTIZE y SWING dentro del compás. También es el «beat» de STEP (PM p. 8-10)
struct Grid
{
    static constexpr std::array<int, 9> quantizeValues { 4, 6, 8, 12, 16, 24, 32, 48, 0 }; // 0 = OFF
    static constexpr std::array<int, 6> swingPercents { 50, 54, 58, 62, 66, 71 };

    int stepTicks = ticksOf (16);
    int swing = 0; // índice de swingPercents

    // Solo hay swing en corcheas y semicorcheas (PM p. 10)
    bool canSwing() const { return stepTicks == ticksOf (8) || stepTicks == ticksOf (16); }
    int stepsPerBar (int barTicks) const { return (barTicks + stepTicks - 1) / stepTicks; }

    // Tics desde el principio del compás. Con swing se retrasan los pasos impares
    int offsetOf (int step) const
    {
        const auto isLate = canSwing() && step % 2 == 1;
        return step * stepTicks + (isLate ? swing * stepTicks / 12 : 0);
    }

    // El punto de la rejilla más cercano. Puede ser el principio del compás siguiente
    int nearest (double tick, int barTicks) const
    {
        const auto barStart = (int) (tick / barTicks) * barTicks;
        const auto inside = tick - barStart;
        const auto guess = (int) (inside / stepTicks);
        auto best = barTicks;
        for (auto step = juce::jmax (0, guess - 1); step <= guess + 1; ++step)
        {
            const auto offset = offsetOf (step);
            if (offset < barTicks && std::abs (inside - offset) < std::abs (inside - best))
                best = offset;
        }
        return barStart + best;
    }
};

//==============================================================================
// Un evento: los sonidos de un mismo instante, uno por tarjeta como mucho
struct Event
{
    int tick = 0;
    DrumMask drums = 0;
};

struct Sequence
{
    std::vector<Event> events; // por orden de tic, sin repetir ninguno
    int beatsPerBar = 4;
    int beatValue = 4;
    int lengthTicks = 2 * ticksPerWhole; // dos compases (PM p. 6)
    int tempo = defaultTempo;

    bool isEmpty() const { return events.empty(); }
    int barTicks() const { return beatsPerBar * ticksOf (beatValue); }
    int wholeBars() const { return lengthTicks / barTicks(); }
    bool hasPartialBar() const { return lengthTicks % barTicks() != 0; } // al juntar compases distintos (PM p. 11)

    // Sin notas ni ajustes: no hace falta guardarla
    bool isDefault() const
    {
        const Sequence blank;
        return isEmpty() && beatsPerBar == blank.beatsPerBar && beatValue == blank.beatValue
               && lengthTicks == blank.lengthTicks && tempo == blank.tempo;
    }

    DrumMask drumsAt (int tick) const
    {
        const auto found = std::lower_bound (events.begin(), events.end(), tick, isBefore);
        return found != events.end() && found->tick == tick ? found->drums : 0;
    }

    // Añade un sonido. Sustituye al que tuviera su tarjeta en ese tic
    void add (int tick, int drum)
    {
        auto found = std::lower_bound (events.begin(), events.end(), tick, isBefore);
        if (found == events.end() || found->tick != tick)
            found = events.insert (found, { tick, 0 });
        found->drums = (found->drums & ~cardMaskOf (drum)) | maskOf (drum);
    }

    void eraseAt (int tick, DrumMask drums)
    {
        for (auto& event : events)
            if (event.tick == tick)
                event.drums &= ~drums;
        removeSilentEvents();
    }

    void eraseEverywhere (DrumMask drums)
    {
        for (auto& event : events)
            event.drums &= ~drums;
        removeSilentEvents();
    }

    // Al acortar se pierde lo que queda fuera; al alargar se añade silencio (PM p. 6)
    void setLength (int newLengthTicks)
    {
        lengthTicks = newLengthTicks;
        const auto firstOutside = std::lower_bound (events.begin(), events.end(), lengthTicks, isBefore);
        events.erase (firstOutside, events.end());
    }

    // El compás cambia el largo en tics: se conserva el número de compases
    void setSignature (int newBeatsPerBar, int newBeatValue)
    {
        const auto bars = juce::jmax (1, wholeBars());
        beatsPerBar = newBeatsPerBar;
        beatValue = newBeatValue;
        lengthTicks = bars * barTicks();
    }

private:
    static bool isBefore (const Event& event, int tick) { return event.tick < tick; }

    void removeSilentEvents()
    {
        const auto isSilent = [] (const Event& event) { return event.drums == 0; };
        events.erase (std::remove_if (events.begin(), events.end(), isSilent), events.end());
    }
};

using Song = std::vector<juce::uint8>; // secuencias, por orden

//==============================================================================
struct Memory
{
    std::array<Sequence, numSequences> sequences;
    std::array<Song, numSongs> songs;

    int used() const
    {
        size_t total = 0;
        for (const auto& sequence : sequences)
            total += sequence.events.size() * eventCost;
        for (const auto& song : songs)
            total += song.size() * partCost;
        return (int) total;
    }

    bool hasRoomFor (int cost) const { return used() + cost <= capacity; }

    // El display solo tiene sitio para dos cifras
    int percentLeft() const { return juce::jlimit (0, 99, 100 * (capacity - used()) / capacity); }

    // Las operaciones que ocupan memoria devuelven false si no caben, y entonces no cambian nada
    bool addDrum (int sequence, int tick, int drum)
    {
        auto& target = sequences[(size_t) sequence];
        if (target.drumsAt (tick) == 0 && ! hasRoomFor (eventCost))
            return false;
        target.add (tick, drum);
        return true;
    }

    // Borra las notas. El compás, el largo y el tempo se conservan [E]
    void eraseSequence (int sequence) { sequences[(size_t) sequence].events.clear(); }

    bool copySequence (int from, int to)
    {
        const auto source = sequences[(size_t) from];
        const auto growth = (int) source.events.size() - (int) sequences[(size_t) to].events.size();
        if (! hasRoomFor (growth * eventCost))
            return false;
        sequences[(size_t) to] = source;
        return true;
    }

    // Añade from al final de to, que conserva su compás y su tempo. Vale con ella misma (PM p. 11)
    bool appendSequence (int from, int to)
    {
        const auto source = sequences[(size_t) from];
        auto& target = sequences[(size_t) to];
        const auto start = target.lengthTicks;
        const auto isTooLong = start + source.lengthTicks > maxBars * target.barTicks();
        if (isTooLong || ! hasRoomFor ((int) source.events.size() * eventCost))
            return false;
        target.lengthTicks += source.lengthTicks;
        for (const auto& event : source.events)
            target.events.push_back ({ start + event.tick, event.drums });
        return true;
    }

    // Partes de una canción (PM p. 13-14). En la posición siguiente a la última se añade
    bool setPart (int song, int part, int sequence)
    {
        auto& parts = songs[(size_t) song];
        if (part < (int) parts.size())
        {
            parts[(size_t) part] = (juce::uint8) sequence;
            return true;
        }
        return insertPart (song, part, sequence);
    }

    bool insertPart (int song, int part, int sequence)
    {
        auto& parts = songs[(size_t) song];
        if ((int) parts.size() >= maxParts || ! hasRoomFor (partCost))
            return false;
        const auto position = juce::jlimit (0, (int) parts.size(), part);
        parts.insert (parts.begin() + position, (juce::uint8) sequence);
        return true;
    }

    void erasePart (int song, int part)
    {
        auto& parts = songs[(size_t) song];
        if (juce::isPositiveAndBelow (part, (int) parts.size()))
            parts.erase (parts.begin() + part);
    }

    //==========================================================================
    // Texto: una línea por secuencia («seq número compás largo tempo»), sus eventos («ev tic teclas») y una por
    // canción. La última lleva una suma de control: es lo que comprueba CHECK en una cinta (PM p. 19)
    juce::String toText() const
    {
        juce::String text = juce::String (header) + "\n";
        for (int i = 0; i < numSequences; ++i)
        {
            const auto& sequence = sequences[(size_t) i];
            if (sequence.isDefault())
                continue;
            text << "seq " << i << " " << sequence.beatsPerBar << " " << sequence.beatValue << " "
                 << sequence.lengthTicks << " " << sequence.tempo << "\n";
            for (const auto& event : sequence.events)
                text << "ev " << event.tick << " " << juce::String::toHexString ((int) event.drums) << "\n";
        }
        for (int i = 0; i < numSongs; ++i)
        {
            const auto& parts = songs[(size_t) i];
            if (parts.empty())
                continue;
            text << "song " << i;
            for (const auto part : parts)
                text << " " << (int) part;
            text << "\n";
        }
        return text + footer + checksumOf (text) + "\n";
    }

    // Sin valor si el texto no es una memoria de la DMX, está cortado o tiene algo fuera de rango
    static std::optional<Memory> fromText (const juce::String& fileText)
    {
        const auto text = fileText.removeCharacters ("\r");
        const auto end = text.lastIndexOf (footer);
        if (! text.startsWith (header) || end < 0)
            return {};
        const auto body = text.substring (0, end);
        if (text.substring (end + juce::String (footer).length()).trim() != checksumOf (body))
            return {};

        Memory memory;
        Sequence* current = nullptr;
        auto lines = juce::StringArray::fromLines (body);
        lines.remove (0);
        for (const auto& line : lines)
        {
            const auto words = juce::StringArray::fromTokens (line, " ", {});
            if (line.isNotEmpty() && ! memory.readLine (words, current))
                return {};
        }
        if (memory.used() > capacity)
            return {};
        return memory;
    }

private:
    static constexpr const char* header = "KoniSynth DMX memory 1";
    static constexpr const char* footer = "check ";

    static juce::String checksumOf (const juce::String& text)
    {
        return juce::String::toHexString (text.hashCode64());
    }

    bool readLine (const juce::StringArray& words, Sequence*& current)
    {
        if (words[0] == "seq")
            return readSequence (words, current);
        if (words[0] == "ev")
            return current != nullptr && readEvent (words, *current);
        return words[0] == "song" && readSong (words);
    }

    bool readSequence (const juce::StringArray& words, Sequence*& current)
    {
        const auto index = words[1].getIntValue();
        if (words.size() != 6 || ! juce::isPositiveAndBelow (index, numSequences))
            return false;
        current = &sequences[(size_t) index];
        current->beatsPerBar = words[2].getIntValue();
        current->beatValue = words[3].getIntValue();
        current->lengthTicks = words[4].getIntValue();
        current->tempo = words[5].getIntValue();
        const auto noteValue = std::find (noteValues.begin(), noteValues.end(), current->beatValue);
        const auto hasNoteValue = noteValue != noteValues.end();
        const auto hasBeats = current->beatsPerBar >= 1 && current->beatsPerBar <= maxBeatsPerBar;
        if (! hasNoteValue || ! hasBeats)
            return false;
        const auto hasLength = current->lengthTicks >= 1 && current->lengthTicks <= maxBars * current->barTicks();
        return hasLength && current->tempo >= minTempo && current->tempo <= maxTempo;
    }

    static bool readEvent (const juce::StringArray& words, Sequence& sequence)
    {
        const auto tick = words[1].getIntValue();
        const auto drums = (DrumMask) words[2].getHexValue32();
        const auto isInOrder = sequence.events.empty() ? tick >= 0 : tick > sequence.events.back().tick;
        const auto hasDrums = drums != 0 && drums < maskOf (numDrums);
        if (words.size() != 3 || ! isInOrder || tick >= sequence.lengthTicks || ! hasDrums)
            return false;
        sequence.events.push_back ({ tick, drums });
        return true;
    }

    bool readSong (const juce::StringArray& words)
    {
        const auto index = words[1].getIntValue();
        if (words.size() < 3 || words.size() > maxParts + 2 || ! juce::isPositiveAndBelow (index, numSongs))
            return false;
        for (int i = 2; i < words.size(); ++i)
        {
            const auto sequence = words[i].getIntValue();
            if (! juce::isPositiveAndBelow (sequence, numSequences))
                return false;
            songs[(size_t) index].push_back ((juce::uint8) sequence);
        }
        return true;
    }
};
} // namespace DmxSeq
