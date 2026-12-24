// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>

//==============================================================================
// Armonía automática a cuatro voces (S A T B) para el DDSP: dada la nota de una de ellas, elige el acorde y las otras tres.
// Reglas de coral de escuela, no un modelo entrenado: funciones tonales (I, IV, V...), acorde anterior, movimiento mínimo de cada
// voz, sin cruces, sin quintas ni octavas paralelas, sin duplicar la sensible y con la fundamental en el bajo salvo que
// compense. Prueba todas las disposiciones posibles (unas 1500) y se queda con la de menor coste. Los pesos son una elección
// propia, afinada con melodías conocidas. Sin memoria dinámica y determinista: la misma melodía da siempre la misma armonía
class DdspHarmony
{
public:
    enum Part { soprano, alto, tenor, bass, numParts };
    enum Quality { major, minor, diminished, dominantSeventh, numQualities };

    using Notes = std::array<int, numParts>; // MIDI, de aguda a grave

    struct Chord
    {
        int root = -1; // grado: semitonos sobre la tónica (0-11); -1 = ninguno
        int quality = -1;

        bool exists() const { return root >= 0; }
        bool operator== (const Chord& other) const { return root == other.root && quality == other.quality; }
    };

    static constexpr Notes lowestNote { 60, 55, 48, 40 };
    static constexpr Notes highestNote { 81, 74, 67, 60 };

    void reset()
    {
        chord = {};
        notes = silence;
    }

    // A la octava más próxima dentro del rango de la parte
    static int fold (int part, int note)
    {
        const auto index = (size_t) part;
        while (note < lowestNote[index])
            note += semitonesPerOctave;
        while (note > highestNote[index])
            note -= semitonesPerOctave;
        return note;
    }

    // Al grado de la escala más próximo (al arrastrar un cantante); en empate, hacia abajo
    static int snap (int note, int key, bool minorScale)
    {
        constexpr int widestGap = 2; // entre dos grados vecinos hay como mucho dos semitonos
        for (int distance = 0; distance <= widestGap; ++distance)
        {
            if (isInScale (degreeOf (note - distance, key), minorScale))
                return note - distance;
            if (isInScale (degreeOf (note + distance, key), minorScale))
                return note + distance;
        }
        return note;
    }

    // Notas de las cuatro voces cuando leadPart canta leadNote. Recuerda el resultado: es el punto de partida del siguiente
    Notes solve (int leadPart, int leadNote, int key, bool minorScale)
    {
        Search search;
        search.leadPart = leadPart;
        search.leadNote = fold (leadPart, leadNote);
        search.key = key;
        search.best = notes;
        search.bestChord = chord;

        for (int quality = 0; quality < numQualities; ++quality)
            for (int root = 0; root < semitonesPerOctave; ++root)
                tryChord (search, { root, quality }, minorScale);

        chord = search.bestChord;
        notes = search.best;
        return notes;
    }

    Chord currentChord() const { return chord; }

private:
    static constexpr int semitonesPerOctave = 12;
    static constexpr int leadingTone = 11; // grado de la sensible
    static constexpr int dominant = 7, subdominant = 5, supertonic = 2, tonic = 0;
    static constexpr Notes silence { -1, -1, -1, -1 };

    // Miembros del acorde; notInChord si la nota no pertenece a él
    enum Member { rootMember, third, fifth, seventh, numMembers, notInChord = -1 };

    // Búsqueda en curso: lo pedido y la mejor disposición encontrada
    struct Search
    {
        int leadPart = soprano, leadNote = 0, key = 0;
        Notes candidate {}, best {};
        Chord bestChord;
        float bestCost = 1.0e9f;
    };

    static int degreeOf (int note, int key) { return (note - key + 10 * semitonesPerOctave) % semitonesPerOctave; }

    static bool isInScale (int degree, bool minorScale)
    {
        constexpr int majorScale = 0b101010110101; // bit = grado
        constexpr int naturalMinorScale = 0b010110101101;
        const auto scale = minorScale ? naturalMinorScale : majorScale;
        return ((scale >> degree) & 1) != 0;
    }

    static int memberOf (int degree, const Chord& candidate)
    {
        const auto hasMinorThird = candidate.quality == minor || candidate.quality == diminished;
        const auto thirdInterval = hasMinorThird ? 3 : 4;
        const auto fifthInterval = candidate.quality == diminished ? 6 : 7;
        const auto interval = (degree - candidate.root + semitonesPerOctave) % semitonesPerOctave;

        if (interval == 0)
            return rootMember;
        if (interval == thirdInterval)
            return third;
        if (interval == fifthInterval)
            return fifth;
        if (interval == 10 && candidate.quality == dominantSeventh)
            return seventh;
        return notInChord;
    }

    //==========================================================================
    // Búsqueda
    void tryChord (Search& search, const Chord& candidate, bool minorScale) const
    {
        const auto functionCost = chordCost (candidate, minorScale);
        const auto isUsable = functionCost < unusable;
        if (! isUsable || memberOf (degreeOf (search.leadNote, search.key), candidate) == notInChord)
            return;

        const auto leadRepeats = chord.exists() && notes[(size_t) search.leadPart] == search.leadNote;
        auto cost = functionCost;
        if (chord.exists())
            cost += progressionCost (candidate);
        if (leadRepeats && candidate == chord)
            cost = -10.0f; // nota repetida: el mismo acorde
        placePart (search, candidate, cost, soprano);
    }

    // Coloca una parte en cada nota posible del acorde y sigue con la de debajo; con las cuatro, compara el coste
    void placePart (Search& search, const Chord& candidate, float chordTotal, int part) const
    {
        if (part == numParts)
        {
            const auto cost = chordTotal + voicingCost (search.candidate, candidate, search.key);
            if (cost < search.bestCost)
            {
                search.bestCost = cost;
                search.best = search.candidate;
                search.bestChord = candidate;
            }
            return;
        }

        const auto index = (size_t) part;
        const auto isLead = part == search.leadPart;
        auto lowest = isLead ? search.leadNote : lowestNote[index];
        auto highest = isLead ? search.leadNote : highestNote[index];
        if (part > soprano)
        {
            const auto noteAbove = search.candidate[index - 1];
            highest = std::min (highest, noteAbove); // sin cruces
            if (part < bass)
                lowest = std::max (lowest, noteAbove - semitonesPerOctave); // solo el bajo se separa más de una octava
        }
        for (int note = lowest; note <= highest; ++note)
        {
            if (memberOf (degreeOf (note, search.key), candidate) == notInChord)
                continue;
            search.candidate[index] = note;
            placePart (search, candidate, chordTotal, part + 1);
        }
    }

    //==========================================================================
    // Costes. Menor es mejor; la escala es arbitraria
    static constexpr float unusable = 50.0f;

    // Lo natural que es el acorde en el tono: los propios y, más caros, los de paso que cubren las notas cromáticas
    static float chordCost (const Chord& candidate, bool minorScale)
    {
        using CostTable = std::array<std::array<float, semitonesPerOctave>, numQualities>;
        constexpr float no = 99.0f;
        //                                         C     C#    D     D#    E     F     F#    G     G#    A     A#    B
        static constexpr CostTable inMajor { { { { 0.0f, no,   3.0f, no,   3.2f, 0.3f, no,   0.3f, 4.0f, 3.2f, 3.6f, 4.2f } },
                                               { { no,   no,   0.8f, no,   1.8f, 3.5f, no,   no,   no,   0.8f, no,   no } },
                                               { { no,   no,   no,   no,   no,   no,   no,   no,   no,   no,   no,   2.5f } },
                                               { { 3.6f, no,   3.0f, no,   3.2f, no,   no,   0.6f, no,   3.2f, no,   no } } } };
        static constexpr CostTable inMinor { { { { 3.6f, 3.6f, 4.0f, 0.9f, no,   3.0f, no,   0.3f, 0.7f, no,   0.9f, no } },
                                               { { 0.0f, no,   no,   no,   no,   0.4f, no,   2.0f, no,   no,   no,   no } },
                                               { { no,   no,   2.0f, no,   no,   no,   no,   no,   no,   no,   no,   2.5f } },
                                               { { 3.6f, no,   no,   no,   no,   no,   no,   0.6f, no,   no,   no,   no } } } };
        const auto& table = minorScale ? inMinor : inMajor;
        return table[(size_t) candidate.quality][(size_t) candidate.root];
    }

    // Del acorde anterior al candidato: la cadencia tira hacia la tónica; de la dominante no se vuelve a la subdominante
    float progressionCost (const Chord& candidate) const
    {
        const auto fromDominant = chord.root == dominant && chord.quality != minor;
        const auto fromSeventh = chord.quality == dominantSeventh;
        auto cost = candidate == chord ? 0.4f : 0.0f;
        if (fromDominant && candidate.root == tonic)
            cost -= fromSeventh ? 1.2f : 1.0f;
        if (fromDominant && (candidate.root == subdominant || candidate.root == supertonic))
            cost += 1.5f;
        if (chord.root == subdominant && (candidate.root == tonic || candidate.root == dominant))
            cost -= 0.35f;
        if (chord.root == supertonic && candidate.root == dominant)
            cost -= 0.6f;

        const auto rootMotion = (candidate.root - chord.root + semitonesPerOctave) % semitonesPerOctave;
        const auto resolves = rootMotion == subdominant; // una cuarta arriba
        if (fromSeventh && chord.root != dominant && ! resolves)
            cost += 2.0f; // dominante secundaria sin resolver
        return cost;
    }

    float voicingCost (const Notes& voicing, const Chord& candidate, int key) const
    {
        // Todo se acumula en un mismo total: entre disposiciones casi iguales, el orden de las sumas decide el desempate
        auto cost = spellingCost (voicing, candidate, key);
        if (notes == silence)
            return cost;
        addMovementCost (voicing, cost);
        addParallelCost (voicing, cost);
        return cost;
    }

    // El acorde en sí: tesitura cómoda, miembros que faltan o se duplican, bajo y unísonos
    static float spellingCost (const Notes& voicing, const Chord& candidate, int key)
    {
        static constexpr std::array<float, numParts> comfortableNote { 70.0f, 63.0f, 56.0f, 48.0f };
        static constexpr std::array<float, numMembers> bassMemberCost { 0.0f, 0.8f, 2.5f, 3.0f };

        std::array<int, numMembers> count {};
        int bassMember = rootMember, leadingTones = 0;
        auto cost = 0.0f;
        for (size_t part = 0; part < numParts; ++part)
        {
            const auto degree = degreeOf (voicing[part], key);
            bassMember = memberOf (degree, candidate); // la última parte es el bajo
            ++count[(size_t) bassMember];
            leadingTones += degree == leadingTone ? 1 : 0;
            cost += 0.03f * std::abs ((float) voicing[part] - comfortableNote[part]);
        }

        const auto hasMajorThird = candidate.quality == major || candidate.quality == dominantSeventh;
        if (count[third] == 0)
            cost += 5.0f;
        if (count[fifth] == 0)
            cost += 0.6f;
        if (candidate.quality == dominantSeventh && count[seventh] == 0)
            cost += 5.0f;
        if (count[third] > 1)
            cost += hasMajorThird ? 1.2f : 0.5f;
        if (count[seventh] > 1)
            cost += 3.0f;
        cost += 2.5f * (float) std::max (0, leadingTones - 1);
        cost += bassMemberCost[(size_t) bassMember];
        for (size_t part = 1; part < numParts; ++part)
            cost += voicing[part - 1] == voicing[part] ? 1.0f : 0.0f;
        return cost;
    }

    // Cada voz se mueve lo menos posible; el bajo, con más libertad
    void addMovementCost (const Notes& voicing, float& cost) const
    {
        for (size_t part = 0; part < numParts; ++part)
        {
            const auto step = std::abs (voicing[part] - notes[part]);
            const auto costPerSemitone = part == bass ? 0.05f : 0.12f;
            const auto leapCost = step > 7 ? 0.5f : 0.0f; // salto mayor que una quinta
            cost += costPerSemitone * (float) step + leapCost;
        }
    }

    // Quintas y octavas paralelas: dos voces que se mueven y conservan ese intervalo
    void addParallelCost (const Notes& voicing, float& cost) const
    {
        constexpr int perfectFifth = 7, octave = 0;
        for (size_t upper = 0; upper < numParts; ++upper)
            for (size_t lower = upper + 1; lower < numParts; ++lower)
            {
                const auto interval = (voicing[upper] - voicing[lower]) % semitonesPerOctave;
                const auto previousInterval = (notes[upper] - notes[lower]) % semitonesPerOctave;
                const auto isPerfect = interval == octave || interval == perfectFifth;
                const auto bothMove = voicing[upper] != notes[upper] && voicing[lower] != notes[lower];
                if (isPerfect && interval == previousInterval && bothMove)
                    cost += 3.0f;
            }
    }

    Chord chord;
    Notes notes { silence };
};
