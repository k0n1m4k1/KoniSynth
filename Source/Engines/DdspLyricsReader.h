// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde Engines/Ddsp.h, dentro de la unidad de compilación de KoniSynth.cpp. No es una cabecera independiente.
#pragma once

//==============================================================================
// Por dónde va la letra: decide qué canta cada tecla. Hilo de audio: ni reserva memoria ni bloquea; recorre la partitura entera al
// pulsar (unos cientos de sílabas como mucho)
namespace Ddsp::Lyrics
{
// Índices de los parámetros de elección (Params/Layout.h)
enum Unit { unitSyllable, unitWord, unitPhrase };        // lo que canta una tecla
enum Order { inOrder, randomSyllable, randomWord };
enum LegatoNotes { legatoNext, legatoHold };             // una nota ligada: la sílaba siguiente, o sigue la vocal
enum Ending { endLoop, endHold, endStop };

struct ReaderSettings
{
    int unit = unitSyllable, order = inOrder, ending = endLoop;
    int line = 1; // por la que se empieza y, al azar, de la que se elige
};

struct Passage // de first a last, las dos incluidas
{
    int first = 0, last = 0;
    bool isHeld = false; // la letra ya acabó: solo la última vocal
    bool isOver = false; // y no suena nada
};

class Reader
{
public:
    static constexpr int nowhere = -1;

    void rewind()
    {
        place = nowhere;
        requested = nowhere;
    }

    void startAt (int index) { requested = index; } // la próxima tecla canta desde ahí

    // Lo que canta la tecla que se acaba de pulsar. drawOther (before, count) sortea de 0 a count - 1, distinto de before. La
    // partitura no puede estar vacía
    template <typename DrawOther>
    Passage next (const Score& score, const ReaderSettings& settings, DrawOther&& drawOther)
    {
        if (std::exchange (line, settings.line) != settings.line && requested == nowhere)
            rewind();
        const auto passage = choose (score, settings, drawOther);
        place = passage.last;
        requested = nowhere;
        return passage;
    }

private:
    template <typename DrawOther>
    Passage choose (const Score& score, const ReaderSettings& settings, DrawOther&& drawOther) const
    {
        if (juce::isPositiveAndBelow (requested, score.size()))
            return passageFrom (score, settings.unit, requested);
        if (settings.order != inOrder)
            return passageFrom (score, settings.unit, randomPlace (score, settings, drawOther));

        const auto following = place == nowhere ? firstOfLine (score, settings.line) : place + 1;
        if (following < score.size())
            return passageFrom (score, settings.unit, following);
        if (settings.ending == endLoop)
            return passageFrom (score, settings.unit, firstOfLine (score, settings.line));

        const auto last = score.size() - 1;
        return { last, last, settings.ending == endHold, settings.ending == endStop };
    }

    static bool isTogether (const Syllable& a, const Syllable& b, int unit) // del mismo trozo
    {
        if (unit == unitPhrase)
            return a.line == b.line;
        return unit == unitWord && a.word == b.word;
    }

    static Passage passageFrom (const Score& score, int unit, int first) // hasta el final de su palabra o su frase
    {
        auto last = first;
        while (last + 1 < score.size() && isTogether (score.at (last), score.at (last + 1), unit))
            ++last;
        return { first, last };
    }

    static int firstOfLine (const Score& score, int wanted) // la primera sílaba de esa línea o, si está vacía, de la siguiente
    {
        for (int index = 0; index < score.size(); ++index)
            if (score.at (index).line >= wanted)
                return index;
        const auto lastLine = score.at (score.size() - 1).line; // una línea que no existe: la última
        return firstOfLine (score, lastLine);
    }

    //==========================================================================
    // Al azar: una sílaba o una palabra de Line o, si cada tecla canta una frase, una línea cualquiera
    static int poolOf (const ReaderSettings& settings)
    {
        if (settings.unit != unitSyllable)
            return settings.unit;
        return settings.order == randomWord ? unitWord : unitSyllable;
    }

    static bool startsPiece (const Score& score, int index, int unit)
    {
        if (score.at (index).isHold)
            return false;
        return index == 0 || ! isTogether (score.at (index - 1), score.at (index), unit);
    }

    template <typename DrawOther>
    int randomPlace (const Score& score, const ReaderSettings& settings, DrawOther&& drawOther) const
    {
        const auto unit = poolOf (settings);
        const auto isInside = juce::isPositiveAndBelow (place, score.size());
        const auto goesOn = settings.unit == unitSyllable && unit == unitWord && isInside && place + 1 < score.size()
                         && isTogether (score.at (place), score.at (place + 1), unitWord);
        if (goesOn) // Rnd Word con una sílaba por tecla: antes de saltar, la palabra se acaba
            return place + 1;

        const auto home = firstOfLine (score, settings.line);
        const auto isCandidate = [&score, &settings, unit, home] (int index)
        {
            const auto isInPool = settings.unit == unitPhrase || score.at (index).line == score.at (home).line;
            return isInPool && startsPiece (score, index, unit);
        };

        int count = 0, before = nowhere;
        for (int index = 0; index < score.size(); ++index)
        {
            if (! isCandidate (index))
                continue;
            if (isInside && (index == place || isTogether (score.at (index), score.at (place), unit)))
                before = count;
            ++count;
        }
        if (count == 0)
            return home;

        if (count == 1) // no hay otra que elegir
            before = nowhere;
        auto remaining = drawOther (before, count);
        for (int index = 0; index < score.size(); ++index)
        {
            if (! isCandidate (index))
                continue;
            if (remaining == 0)
                return index;
            --remaining;
        }
        return home;
    }

    int place = nowhere;     // la última sílaba de lo que cantó la tecla anterior
    int requested = nowhere;
    int line = 1;
};
} // namespace Ddsp::Lyrics
