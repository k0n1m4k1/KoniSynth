// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
#pragma once

#include "DmxMemory.h"

//==============================================================================
// Memoria de fábrica de la DMX. El aparato traía una casete con 78 secuencias y 20 canciones, cuya lista está en el
// manual de usuario (páginas impresas 26-28): 19 estilos con A, relleno de A, B y relleno de B, una demostración y un
// final.
//
// Aquí se conservan los nombres y el orden. Los ritmos son propios, escritos con las convenciones de cada estilo: no
// están transcritos de la casete.
//
// Una secuencia es una línea por tarjeta: su letra y un carácter por paso, '.' o la tecla (1 a 3, de arriba abajo en el
// panel). La línea más larga fija la duración y las demás se repiten hasta llenarla
namespace DmxSeq
{
struct FactoryStyle
{
    const char* name;
    int tempo;
    int beatsPerBar;
    int stepNote; // valor de nota de un paso: 16, semicorchea; 12, tresillo de corchea
    const char* a;
    const char* aFill;
    const char* b;
    const char* bFill;
};

// Tarjetas: B bombo, S caja, H charles, T toms 1-3, L toms 4-6, P pandereta y rimshot, K shaker y palmas, C platos
inline const std::array<FactoryStyle, 19>& factoryStyles()
{
    static const std::array<FactoryStyle, 19> list {{
        { "Rock 1", 120, 4, 16,
          "B 3.......3.3.....3.....3.3.......\n"
          "S ....3.......3...\n"
          "H 2.1.2.1.2.1.2.1.",
          "B 3.......3.......\n"
          "S ....3...3.3.....\n"
          "T ............12..\n"
          "L ..............13\n"
          "H 2.1.2.1.........",
          "B 3.3.....3.3...3.3.3.....3.......\n"
          "S ....3.......3...\n"
          "C 2.1.2.1.2.1.2.1.",
          "B 3.3.....3.......\n"
          "S ....3.....2233..\n"
          "L ..............23\n"
          "C 2.1.2.1........." },
        { "Rock 2", 134, 4, 16,
          "B 3...2...3...2...3...2...3.2.2...\n"
          "S ....3.......3...\n"
          "H 2.2.2.2.2.2.2.2.",
          "B 3...2...3...2...\n"
          "S ....3...3.3.3.33\n"
          "H 2.2.2.2.........",
          "B 3.2...2.3.2...2.3.2...2.3.3.3...\n"
          "S ....3.......3...\n"
          "C 2...2...2...2...",
          "B 3.2...2.3.......\n"
          "S ....3...33......\n"
          "T ..........1122..\n"
          "L ..............33\n"
          "C 2...2..........." },
        { "Rock 3", 74, 4, 16,
          "B 3.........3.....3......2..3.....\n"
          "S ........3.......\n"
          "H 1.1.1.1.1.1.1.1.",
          "B 3.........3.....\n"
          "S ........3...2.33\n"
          "T ............1...\n"
          "L .............1..\n"
          "H 1.1.1.1.1.1.....",
          "B 3......3..3.....3......3..3..2..\n"
          "S ........3......1\n"
          "C 1.1.2.1.1.1.2.1.",
          "B 3......3........\n"
          "S ........3.2.....\n"
          "T ...........1.2..\n"
          "L ..............13\n"
          "C 1.1.2.1.1......." },
        { "Rock 4", 108, 4, 16,
          "B 3..2..3.....2...3..2..3...3.....\n"
          "S ....3..1.1..3..1\n"
          "H 2.1.2.1.2.1.2.1.",
          "B 3..2..3.........\n"
          "S ....3..1.3.3..3.\n"
          "T ..........1.2...\n"
          "L .............1.3\n"
          "H 2.1.2.1.........",
          "B 3..3..3..3..3...3..3..3...3.2...\n"
          "S ....3.......3...\n"
          "H 2.1.2.1.2.1.2.3.",
          "B 3..3..3.........\n"
          "S ....3...3..3..3.\n"
          "L .........1..2..3\n"
          "H 2.1.2.1........." },
        { "Rock 5", 94, 4, 16,
          "B 3.....3.3.......3.....3.3..3....\n"
          "S ....3.......3...\n"
          "H 3...3...3...3...",
          "B 3.....3.3.......\n"
          "S ....3.......3333\n"
          "T ..........12....\n"
          "H 3...3...3.......",
          "B 3.3...3...3.3...3.3...3...3...3.\n"
          "S ....3.......3...\n"
          "C 3...............2...2...2...2...",
          "B 3.3...3.........\n"
          "S ....3...3.......\n"
          "T .........11.22..\n"
          "L ...........1..33\n"
          "C 2...2..........." },
        { "Shuffle", 124, 4, 12,
          "B 3.....3.2...3.....3.....\n"
          "S ...3.....3..\n"
          "H 2.12.12.12.1",
          "B 3.....3.....\n"
          "S ...3..3.3...\n"
          "T .........1.1\n"
          "L ..........2.\n"
          "H 2.12.1......",
          "B 3.23..3.23..\n"
          "S ...3.....3.1\n"
          "C 2.12.12.12.1",
          "B 3.23........\n"
          "S ...3.2333...\n"
          "L .........123\n"
          "C 2.12.1......" },
        { "Honky-Tonk", 112, 4, 12,
          "B 3.....3.....3.....3.2...\n"
          "P ...3.....3..\n"
          "H 1.11.11.11.1",
          "B 3.....3.....\n"
          "P ...3..3.3...\n"
          "S .........2.3\n"
          "H 1.11.1......",
          "B 3..2..3..2..\n"
          "S ...3.....3..\n"
          "H 1.12.11.12.1\n"
          "P 1..1..1..1..",
          "B 3..2..3.....\n"
          "S ...3..2.2333\n"
          "H 1.12.1......\n"
          "P 1..1........" },
        { "Boogie", 146, 4, 12,
          "B 3..2..3..2..\n"
          "S ...3.....3..\n"
          "H 2.12.12.12.1",
          "B 3..2..3..2..\n"
          "S ...3..3.33.3\n"
          "H 2.12.1......",
          "B 3.23.23.23.2\n"
          "S ...3.....3..\n"
          "C 2.12.12.12.1",
          "B 3.23.23.....\n"
          "S ...3.....3..\n"
          "T ......1.1...\n"
          "L ..........23\n"
          "C 2.12.1......" },
        { "Swing", 152, 4, 12,
          "B 1..1..1..1..\n"
          "C 2..1.12..1.1\n"
          "H ...1.....1..",
          "B 1..1..1.....\n"
          "S .....23.2333\n"
          "C 2..1........\n"
          "H ...1.....1..",
          "B 1..1..1..1..1..1..1..1.2\n"
          "S .....1......1......1....\n"
          "C 2..1.12..1.1\n"
          "H ...1.....1..",
          "B 1..1........\n"
          "S ......2.3...\n"
          "T .....1...1..\n"
          "L ..........23\n"
          "C 2..1........\n"
          "H ...1.....1.." },
        { "Country", 104, 4, 16,
          "B 3.......3.......3.......3.....2.\n"
          "S 1131113111311131\n"
          "H ..1...1...1...1.",
          "B 3.......3.......\n"
          "S 1131113133333333\n"
          "H ..1...1.........",
          "B 3.....2.3.......\n"
          "P ....3.......3...\n"
          "H 1.2.1.2.1.2.1.2.\n"
          "K 1111111111111111",
          "B 3.....2.3.......\n"
          "P ....3...3.3.....\n"
          "S ............2233\n"
          "H 1.2.1.2.........\n"
          "K 11111111........" },
        { "Disco", 118, 4, 16,
          "B 3...3...3...3...\n"
          "S ....3.......3...\n"
          "H 1.3.1.3.1.3.1.3.",
          "B 3...3...3...3...\n"
          "S ....3...3..33.33\n"
          "H 1.3.1.3.........",
          "B 3...3...3...3...3...3...3...3..2\n"
          "S ....3.......3...\n"
          "H 1131113111311131\n"
          "K ....3.......3...",
          "B 3...3...3...3...\n"
          "S ....3.....3.....\n"
          "T .........1..11..\n"
          "L ..............13\n"
          "H 11311131........\n"
          "K ....3.......3..." },
        { "Funk", 102, 4, 16,
          "B 3..3......3..2..3..3..2...3.....\n"
          "S ....3..1.1..3..1\n"
          "H 2111211121112111",
          "B 3..3......3.....\n"
          "S ....3..1.3.33.3.\n"
          "T ...........1.1..\n"
          "L ...............3\n"
          "H 211121112.......",
          "B 3.2...3..3.2....3.2...3..3....3.\n"
          "S ....3..1....3.1.\n"
          "H 1.2.1.3.1.2.1.3.\n"
          "K ....3.......3...",
          "B 3.2...3.........\n"
          "S ....3..13..3..33\n"
          "L ..........1..2..\n"
          "H 1.2.1.3........." },
        { "Polka", 116, 2, 16,
          "B 3...3...\n"
          "S ..2...2.\n"
          "H 1.1.1.1.",
          "B 3...3...\n"
          "S ..2.2233\n"
          "H 1.1.....",
          "B 3...3...3...3...\n"
          "S ..3...3...3..13.\n"
          "P 1.2.1.2.",
          "B 3.......\n"
          "S ..3.3.3.\n"
          "T .....1..\n"
          "L .......3\n"
          "P 1.2....." },
        { "Samba", 104, 4, 16,
          "B 2..33..23..33..2\n"
          "P 3.3..3.33.3.3.3.\n"
          "K 2112211221122112",
          "B 2..33..23.......\n"
          "P 3.3..3.3........\n"
          "S ........23.23.33\n"
          "K 21122112........",
          "B 2..33..23..33..2\n"
          "T 1.1...1..1..1.1.\n"
          "L ....3..3....3..3\n"
          "K 2112211221122112",
          "B 2..33..23.......\n"
          "T 1.1...1.1.12....\n"
          "L ....3..3....1133\n"
          "K 21122112........" },
        { "Bossa Nova", 72, 4, 16,
          "B 2..22..22..22..2\n"
          "P 3..3..3...3..3..\n"
          "H 1111111111111111",
          "B 2..22..22.......\n"
          "P 3..3..3.........\n"
          "S .........1.1.22.\n"
          "H 11111111........",
          "B 2..22..22..22..2\n"
          "P ..3...3..3..3...\n"
          "K 1121112111211121",
          "B 2..22..22.......\n"
          "P ..3...3.3.3.....\n"
          "T ............1.2.\n"
          "K 11211121........" },
        { "Mambo", 100, 4, 16,
          "B ...3......3.....\n"
          "C 2.1.2.112.1.1.1.\n"
          "T ......11......1.\n"
          "L ..2.......2.....",
          "B ...3............\n"
          "C 2.1.2.1.........\n"
          "T ........11.1....\n"
          "L ............2233",
          "B 3.....3.3.....3.\n"
          "C 2.1.2.112.1.1.1.\n"
          "P 3..3..3...3.3...\n"
          "T ......11......1.",
          "B 3.....3.........\n"
          "C 2.1.2...........\n"
          "P 3..3............\n"
          "T ......1.11......\n"
          "L ...........1.2.3" },
        { "Waltz", 132, 3, 16,
          "B 3...........\n"
          "S ....2...2...\n"
          "H 1...1...1...",
          "B 3...........\n"
          "S ....2.2.3.3.\n"
          "H 1...........",
          "B 3...........3.........2.\n"
          "S ....2...2...\n"
          "C 2...1...1.1.",
          "B 3...........\n"
          "S ....2.......\n"
          "T ......1.2...\n"
          "L ..........3.\n"
          "C 2..........." },
        { "Reggae", 74, 4, 16,
          "B ........3.......\n"
          "P ........3.....3.\n"
          "H 1.2.1.2.1.2.1.2.",
          "B ........3.......\n"
          "S ..........3..3..\n"
          "T ....1..1........\n"
          "L ...............3\n"
          "H 1.2.............",
          "B 3...3...3...3...\n"
          "S ........3.......\n"
          "H 1.21.12.1.21.13.",
          "B 3...3...........\n"
          "S ........3..3....\n"
          "T ...........1.1..\n"
          "L ..............13\n"
          "H 1.21.12........." },
        { "7/4 Rock", 126, 7, 16,
          "B 3.......3.3.....3.......3...\n"
          "S ....3.......3.......3.....3.\n"
          "H 2.1.2.1.2.1.2.1.2.1.2.1.2.1.",
          "B 3.......3.3.....3...........\n"
          "S ....3.......3.....3.3.......\n"
          "T .......................112..\n"
          "L ..........................13\n"
          "H 2.1.2.1.2.1.2.1.2...........",
          "B 3..3....3.3...3.3..3....3.3.\n"
          "S ....3.......3.......3.......\n"
          "C 2.1.2.1.2.1.2.1.2.1.2.1.2.1.",
          "B 3..3....3.3.....3...........\n"
          "S ....3.......3.......3333....\n"
          "T ........................12..\n"
          "L ..........................23\n"
          "C 2.1.2.1.2.1.2.1.2..........." },
    }};
    return list;
}

// Secuencia 0: cuatro compases en los que suena cada tecla del panel al menos una vez
inline constexpr const char* factoryDemonstration =
    "B 3.....2.3.....1.3.....2.3...3...3.....2.3.....1.3...............\n"
    "S ....3..1....3.......3..1....3.12....3..1....3.......3.3.22332233\n"
    "H 2.1.1.3.2.1.1.3.2.1.1.3.2.1.1.3.................2.1.1.3.........\n"
    "T ........................1.2.3...................................\n"
    "L ..........................1.2.3...........................1.2.3.\n"
    "P ................................1.2.1.2.1.2.1.2.....3...........\n"
    "K ................1.2.3...1.2.3...1.2.1.2.1.2.1.2.................\n"
    "C 3...............................2.1.2.1.2.1.2.1.................";
inline constexpr int factoryDemonstrationTempo = 112;

// Secuencia 77: un golpe para acabar una canción
inline constexpr const char* factoryEnd =
    "B 3...............\n"
    "S 3...............\n"
    "C 3...............";

//==============================================================================
inline int cardOfLetter (juce::juce_wchar letter)
{
    return juce::String ("BSHTLPKC").indexOfChar (letter); // en el orden de Dmx::Card
}

inline Sequence readFactorySequence (const char* lines, int stepNote, int beatsPerBar, int tempo)
{
    Sequence sequence;
    const auto stepTicks = ticksOf (stepNote);
    int numSteps = 0;
    for (const auto& line : juce::StringArray::fromLines (lines))
        numSteps = juce::jmax (numSteps, line.length() - 2);
    sequence.beatsPerBar = beatsPerBar;
    sequence.lengthTicks = numSteps * stepTicks;
    sequence.tempo = tempo;
    for (const auto& line : juce::StringArray::fromLines (lines))
    {
        const auto card = cardOfLetter (line[0]);
        const auto steps = line.substring (2);
        for (int step = 0; step < numSteps; ++step)
            if (const auto key = steps[step % steps.length()]; key != '.')
                sequence.add (step * stepTicks, card * drumsPerCard + (int) (key - '1'));
    }
    return sequence;
}

// Canciones 1 a 19 del manual: el estilo que usan, por su posición en factoryStyles, y su forma
struct FactorySong
{
    const char* name;
    int style;
    bool startsWithChorus;
};
inline const std::array<FactorySong, 19>& factorySongs()
{
    static const std::array<FactorySong, 19> list {{
        { "Hard Rock 1", 1, false },
        { "Hard Rock 2", 4, true },
        { "Rock Ballad", 2, false },
        { "Old-time Rock", 0, false },
        { "Slow Rock", 3, true },
        { "Shuffle", 5, false },
        { "Honky-Tonk Rock", 6, false },
        { "Boogie", 7, true },
        { "Swing", 8, false },
        { "Country", 9, false },
        { "Disco", 10, true },
        { "Funk", 11, false },
        { "Polka", 12, false },
        { "Samba", 13, true },
        { "Bossa Nova", 14, false },
        { "Mambo", 15, false },
        { "Waltz", 16, false },
        { "Reggae", 17, false },
        { "7/4 Rock", 18, true },
    }};
    return list;
}

inline Song factorySong (const FactorySong& description)
{
    // Desplazamientos dentro del estilo: 0 A, 1 relleno de A, 2 B, 3 relleno de B
    static constexpr std::array<int, 16> verseFirst { 0, 0, 0, 1, 2, 2, 2, 3, 0, 0, 0, 1, 2, 2, 2, 3 };
    static constexpr std::array<int, 16> chorusFirst { 2, 3, 0, 0, 0, 1, 2, 2, 2, 3, 0, 1, 2, 2, 2, 3 };
    constexpr int endSequence = 77;
    Song song;
    for (const auto offset : description.startsWithChorus ? chorusFirst : verseFirst)
        song.push_back ((juce::uint8) (1 + 4 * description.style + offset));
    song.push_back (endSequence);
    return song;
}

inline Memory factoryMemory()
{
    Memory memory;
    memory.sequences[0] = readFactorySequence (factoryDemonstration, 16, 4, factoryDemonstrationTempo);
    size_t next = 1;
    for (const auto& style : factoryStyles())
        for (const auto* lines : { style.a, style.aFill, style.b, style.bFill })
            memory.sequences[next++] = readFactorySequence (lines, style.stepNote, style.beatsPerBar, style.tempo);
    memory.sequences[next] = readFactorySequence (factoryEnd, 16, 4, factoryDemonstrationTempo);

    // Canción 0, Directory: los 76 ritmos seguidos, para oírlos
    for (size_t sequence = 1; sequence < next; ++sequence)
        memory.songs[0].push_back ((juce::uint8) sequence);
    for (size_t i = 0; i < factorySongs().size(); ++i)
        memory.songs[i + 1] = factorySong (factorySongs()[i]);
    return memory;
}
} // namespace DmxSeq
