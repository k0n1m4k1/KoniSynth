// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Roland CR-78: ritmos preset y FILL IN del aparato. FICHERO GENERADO desde las rejillas de
// User/Drum Machine/CR-78/HARDWARE.md ("Investigación 2026-12-10", transcritas de las partituras del Owner's Manual p. 6-7;
// confianza por ritmo en esa tabla). Acento: 'X' donde la pista AC de la partitura acentúa el paso (acento global, SN p. 13).
// Voces: HH -> CH, M -> MA, C -> CL, HB -> BGH, LB -> BGL (slotVoice, kit CR-78).
// SAMBA A/B, MAMBO, CHA CHA, BEGUINE y RHUMBA no se han podido transcribir (escaneo insuficiente): [E] suenan con los
// patrones genéricos del mismo nombre (RhythmPatterns.h), refinable con un escaneo mejor o una grabación.

namespace Cr78Rhythms
{
    // Códigos de fuente del secuenciador (DrumMachine): < presetCode, índice de patternAt (lista de fábrica + User)
    constexpr int presetCode = 1 << 20, fillCode = 1 << 21;

    // 14 teclas transcritas x A/B (FOX TROT / TANGO: A y B de su tecla doble). Orden: Cr78Rhythms::key
    inline const std::vector<RhythmPattern>& presets()
    {
        using S = DrumSlot;
        static const std::vector<RhythmPattern> list {
        { "Rock-1 A", 16, 4, { { S::CH, "X.x.X.x.X.x.X.x." }, { S::SD, "....X.......X..." }, { S::BD, "X.....x.X......." } } },
        { "Rock-1 B", 16, 4, { { S::CH, "X.x.X.x.X.x.X.x." }, { S::SD, "....X.x.....X..." }, { S::BD, "X.......X......." } } },
        { "Rock-2 A", 16, 4, { { S::CH, "X.x.X.x.x.X.X.x." }, { S::SD, "....X.......X..." }, { S::BD, "X.......x.X....." } } },
        { "Rock-2 B", 16, 4, { { S::CH, "x.X.X.x.x.X.X.x." }, { S::SD, "....X.......X..." }, { S::BD, "x.X...x...X....." } } },
        { "Rock-3 A", 16, 4, { { S::CH, "X.x.X.x.x.X.X.x." }, { S::SD, "....X..x....X..." }, { S::BD, "X.......x.X....." } } },
        { "Rock-3 B", 16, 4, { { S::CH, "X.x.X.x.x.X.X.x." }, { S::SD, "....X..x....X..." }, { S::BD, "X..x.x..x.X....x" } } },
        { "Rock-4 A", 16, 4, { { S::MA, "XxxxXxxxXxXxXxxx" }, { S::CY, "..x.......X....." }, { S::SD, "....X.......X..." }, { S::BD, "X......xX.X....x" } } },
        { "Rock-4 B", 16, 4, { { S::MA, "XxXxXxxxXxxxXxxx" }, { S::CY, "..X.......x....." }, { S::SD, "....X..x....X..." }, { S::BD, "X.X..x..X......x" } } },
        { "Disco-1 A", 16, 4, { { S::MA, "x.x.X.x.x.x.X.x." }, { S::CY, "..x..........x.." }, { S::SD, "....X.......X..." }, { S::BD, "x......xx......." } } },
        { "Disco-1 B", 16, 4, { { S::MA, "x.x.X.x.x.x.x.x." }, { S::CY, "..x..........X.." }, { S::SD, "....X........X.." }, { S::BD, "x......xx....X.." } } },
        { "Disco-2 A", 16, 4, { { S::CY, "x...........X..." }, { S::MA, "..x...x...x...x." }, { S::SD, "....X.......X..." }, { S::LC, "..x...x........." }, { S::BD, "....X.......X..." } } },
        { "Disco-2 B", 16, 4, { { S::CY, "x...........X..." }, { S::MA, "..x...x...x...x." }, { S::SD, "....X.......X..." }, { S::LC, "....X.......X..." }, { S::BD, "....X.......X.x." } } },
        { "Waltz A", 12, 4, { { S::CY, "x.......X..." }, { S::SD, "....x...X..." }, { S::BD, "x..........." } } },
        { "Waltz B", 12, 4, { { S::CY, "x......xX..." }, { S::SD, "....x...X..." }, { S::BD, "x..........." } } },
        { "Shuffle A", 12, 3, { { S::CY, "X.xX.xX.xX.x" }, { S::SD, "...X.....X.." }, { S::BD, "X....xX....." } } },
        { "Shuffle B", 12, 3, { { S::CY, "X.xX.xX.xX.x" }, { S::SD, "..x..x..x..x" }, { S::BD, "X.....X....." } } },
        { "Slow Rock A", 12, 3, { { S::CH, "XxxXxxXxxXxx" }, { S::SD, "...X.....X.." }, { S::BD, "X....xX....x" } } },
        { "Slow Rock B", 12, 3, { { S::CH, "XxxXxxXxxXxx" }, { S::SD, "...X.....X.." }, { S::BD, "X....xX...xx" } } },
        { "Swing A", 12, 3, { { S::CY, "X....xX....x" }, { S::MA, "...X.....X.." }, { S::SD, "............" }, { S::BD, "X.....X....." } } },
        { "Swing B", 12, 3, { { S::CY, "x....xx....x" }, { S::MA, "...x....ox.." }, { S::SD, ".....x..x..." }, { S::BD, "x.....x....." } } },
        { "Fox Trot", 16, 4, { { S::CY, "....x.......X..." }, { S::MA, "x.......x......." }, { S::SD, "....x.......X..." }, { S::BD, "x.......x......." } } },
        { "Tango", 16, 4, { { S::CY, "..............X." }, { S::SD, "x...x...x...x.X." }, { S::BD, "x...x...x...x.X." } } },
        { "Boogie A", 12, 3, { { S::CY, "X..X..X..X.." }, { S::MA, "........x..." }, { S::SD, "...X.....X.." }, { S::BD, "X.....X.x..." } } },
        { "Boogie B", 12, 3, { { S::CY, "X..X..X..X.." }, { S::MA, "..x..x..x..x" }, { S::SD, "...X.....X.." }, { S::BD, "X.x...X.x..." } } },
        { "Enka A", 16, 4, { { S::CH, "X.x.x.x.X.x.x.x." }, { S::SD, "..xx..x...xx..x." }, { S::BD, "X...x...X...x..." } } },
        { "Enka B", 16, 4, { { S::CH, "x.x.x.X.X.x.x.x." }, { S::SD, "..xxx.....x...x." }, { S::BD, "x.....X.X...x..." } } },
        { "Bossa Nova A", 16, 4, { { S::MA, "xxxxXxxxxxxxXxxx" }, { S::CY, "x.....x......x.." }, { S::RS, "x..x..x...x..x.." }, { S::BD, "x..xX.xxx.xxX..x" } } },
        { "Bossa Nova B", 16, 4, { { S::MA, "xxxxXxxxxxxxXxxx" }, { S::CY, "x.....x......x.." }, { S::RS, "x.x..x..x.x..x.." }, { S::BD, "x..xX..xx..xX..x" } } },
        };
        return list;
    }

    // FILL IN 1-7 (OM p. 7): 1 en 3/4, 2 en tresillos, 3 con seisillos (6 pasos por negra), 4-7 en semicorcheas
    inline const std::vector<RhythmPattern>& fills()
    {
        using S = DrumSlot;
        static const std::vector<RhythmPattern> list {
        { "Fill In 1", 12, 4, { { S::CY, "x...x..xX..x" }, { S::SD, "....x...X..." }, { S::BD, "x..........." } } },
        { "Fill In 2", 12, 3, { { S::CY, "X.x..x......" }, { S::SD, "..x..x...X.." }, { S::BGL, ".........Xx." }, { S::BD, "X.....X.xXxx" } } },
        { "Fill In 3", 24, 6, { { S::CY, "......X.x.x.X..........." }, { S::SD, "X.x.x.............Xx.xx." }, { S::BGL, "......X.x.x...........x." }, { S::BD, "X.x.x.....x.X..........." } } },
        { "Fill In 4", 16, 4, { { S::SD, "X.x.X.xx.x.xXxx." }, { S::BD, "X...X...X...X..." } } },
        { "Fill In 5", 16, 4, { { S::CH, "X.x.X.x.x.X.x.X." }, { S::SD, "....X.......xX.." }, { S::BGL, "..............X." }, { S::BD, "X.......x.X...X." } } },
        { "Fill In 6", 16, 4, { { S::CH, "X.x.X.x........." }, { S::SD, "....X...Xxxx...." }, { S::BGL, "............Xxxx" }, { S::BD, "X..............." } } },
        { "Fill In 7", 16, 4, { { S::CY, "..X...X...X.X.X." }, { S::SD, "X.........X....." }, { S::BGL, "..X.........X..." }, { S::BD, "..X...X...X.X.X." } } },
        };
        return list;
    }

    // Tecla (0-5 fila de arriba ROCK-1..DISCO-2, 6-16 fila de abajo WALTZ..BEGUINE/RHUMBA) y versión (0 A, 1 B) -> código.
    // SAMBA, MAMBO / CHA CHA y BEGUINE / RHUMBA, sin transcribir: el patrón genérico de su nombre [E] (la B de SAMBA = la A)
    inline int code (int key, int ab)
    {
        if (key >= 0 && key < 14)
            return presetCode + key * 2 + ab;
        static const char* fallback[3][2] { { "Samba", "Samba" }, { "Mambo", "Cha-Cha" }, { "Beguine", "Rumba" } };
        if (key > 16)
            return -1;
        const auto* name = fallback[key - 14][juce::jlimit (0, 1, ab)];
        const auto& list = rhythmLibrary();
        for (size_t i = 0; i < list.size(); ++i) // sin reservar memoria: se llama en el hilo de audio
            if (std::strcmp (name, list[i].name) == 0)
                return (int) i;
        return -1;
    }
}
