// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Includes material from the VL1 emulator by PolyValens (CC0/MIT); that material keeps its own copyright and licence (see THIRD-PARTY-NOTICES.txt)
// Extraído de KoniSynth.cpp: se incluye desde allí, antes de Engines/VL1.h, dentro de la misma unidad de compilación.
// No es una cabecera independiente.
#pragma once

// Demo del Casio VL-1 (tecla MUSIC): "German Folk Song" (manual del VL-1, cap. X), cuatro vueltas de 56 pulsos con Swing,
// Rock 1, Rock 2 y Beguine. Transcrita de DemoSong.h del emulador de PolyValens (2006, CC0/MIT,
// github.com/linuxmao-org/VL1-emulator) y comprobada nota a nota contra dos aparatos (vídeos qNeZS9NtkQ0 y HbomiivDj7g):
// coinciden las 216 notas, los cambios de sonido y las duraciones. Dos correcciones medidas en esos vídeos:
//  - En cada cambio de vuelta el ritmo nuevo entra 1 pulso (32 ticks) después de lo que dice DemoSong.h y el anterior
//    sigue sonando en ese pulso (qNeZS9NtkQ0, vueltas 2 y 3). La primera vuelta es distinta: Swing ya suena en el tick 0
//    con la fase del patrón adelantada 32 ticks (Noise en 0, Peek en 24, compás en 32; EZCwrdseXKI y qNeZS9NtkQ0), como
//    si hubiera arrancado en el tick -32.
//  - La demo termina con el apagado del ritmo (pulso 223,5): la última nota empieza a apagarse ahí (223,4 medido), no en
//    el 224 de DemoSong.h.
// Tiempos en ticks de tempo (32 por pulso); el aparato fija el tempo 4 al pulsar MUSIC (manual, cap. X).
// El NoteOff de la nota 69 en el tick 800 sigue al original (DemoSong.h suelta 69 con 70 sonando): sin efecto audible,
// porque la nota siguiente entra en ese mismo tick.
struct VL1Demo
{
    enum Kind : juce::uint8 { On, Off, Prog, Rhy, RhyMid, End };
    struct Event { juce::uint16 tick; Kind kind; juce::uint8 value; };

    // Prog: 0 Piano, 1 Fantasy, 2 Violin, 3 Flute, 4 Guitar (Guitar 1). Rhy: índice de VL1::patterns (3 Swing, 4 Rock 1,
    // 5 Rock 2, 9 Beguine). RhyMid: el mismo ritmo, pero con el patrón ya 32 ticks avanzado (arranque de la demo).
    // End: apagado del ritmo y fin de la demo
    static constexpr Event events[] = {
        { 0, Prog, 0 }, { 0, RhyMid, 3 }, { 0, On, 60 }, { 32, Off, 60 }, { 32, On, 65 }, { 64, Off, 65 }, { 64, On, 65 }, { 96, Off, 65 },
        { 96, On, 67 }, { 128, Off, 67 }, { 128, On, 67 }, { 160, Off, 67 }, { 160, On, 69 }, { 208, Off, 69 }, { 208, On, 70 }, { 224, Off, 70 },
        { 224, On, 72 }, { 256, Off, 72 }, { 256, On, 70 }, { 288, Off, 70 }, { 288, On, 69 }, { 320, Off, 69 }, { 320, On, 69 }, { 352, Off, 69 },
        { 352, On, 67 }, { 384, Off, 67 }, { 384, On, 67 }, { 416, Off, 67 }, { 416, On, 65 }, { 512, Off, 65 }, { 512, On, 60 }, { 544, Off, 60 },
        { 544, On, 65 }, { 576, Off, 65 }, { 576, On, 65 }, { 608, Off, 65 }, { 608, On, 67 }, { 640, Off, 67 }, { 640, On, 67 }, { 672, Off, 67 },
        { 672, On, 69 }, { 720, Off, 69 }, { 720, On, 70 }, { 736, Off, 70 }, { 736, On, 72 }, { 768, Off, 72 }, { 768, On, 70 }, { 800, Off, 69 },
        { 800, On, 69 }, { 832, Off, 69 }, { 832, On, 69 }, { 864, Off, 69 }, { 864, On, 67 }, { 896, Off, 67 }, { 896, On, 67 }, { 928, Off, 67 },
        { 928, On, 65 }, { 1024, Off, 65 }, { 1024, Prog, 1 }, { 1024, On, 72 }, { 1040, Off, 72 }, { 1040, On, 70 }, { 1056, Off, 70 }, { 1056, On, 69 },
        { 1088, Off, 69 }, { 1088, On, 69 }, { 1120, Off, 69 }, { 1120, On, 69 }, { 1152, Off, 69 }, { 1152, Prog, 2 }, { 1152, On, 70 }, { 1168, Off, 70 },
        { 1168, On, 69 }, { 1184, Off, 69 }, { 1184, On, 67 }, { 1216, Off, 67 }, { 1216, On, 67 }, { 1248, Off, 67 }, { 1248, On, 67 }, { 1280, Off, 67 },
        { 1280, Prog, 1 }, { 1280, On, 72 }, { 1296, Off, 72 }, { 1296, On, 70 }, { 1312, Off, 70 }, { 1312, On, 69 }, { 1344, Off, 69 }, { 1344, On, 69 },
        { 1376, Off, 69 }, { 1376, On, 69 }, { 1408, Off, 69 }, { 1408, Prog, 2 }, { 1408, On, 70 }, { 1424, Off, 70 }, { 1424, On, 69 }, { 1440, Off, 69 },
        { 1440, On, 67 }, { 1472, Off, 67 }, { 1472, On, 67 }, { 1504, Off, 67 }, { 1504, On, 67 }, { 1536, Off, 67 }, { 1536, Prog, 0 }, { 1536, On, 72 },
        { 1568, Off, 72 }, { 1568, On, 69 }, { 1600, Off, 69 }, { 1600, On, 65 }, { 1632, Off, 65 }, { 1632, On, 67 }, { 1664, Off, 67 }, { 1664, On, 67 },
        { 1696, Off, 67 }, { 1696, On, 65 }, { 1792, Off, 65 }, { 1792, Prog, 1 }, { 1792, On, 60 }, { 1824, Rhy, 4 }, { 1824, Off, 60 }, { 1824, On, 65 },
        { 1856, Off, 65 }, { 1856, On, 65 }, { 1888, Off, 65 }, { 1888, On, 67 }, { 1920, Off, 67 }, { 1920, On, 67 }, { 1952, Off, 67 }, { 1952, On, 69 },
        { 2000, Off, 69 }, { 2000, On, 70 }, { 2016, Off, 70 }, { 2016, On, 72 }, { 2048, Off, 72 }, { 2048, On, 70 }, { 2080, Off, 70 }, { 2080, On, 69 },
        { 2112, Off, 69 }, { 2112, On, 69 }, { 2144, Off, 69 }, { 2144, On, 67 }, { 2176, Off, 67 }, { 2176, On, 67 }, { 2208, Off, 67 }, { 2208, On, 65 },
        { 2304, Off, 65 }, { 2304, On, 60 }, { 2336, Off, 60 }, { 2336, On, 65 }, { 2368, Off, 65 }, { 2368, On, 65 }, { 2400, Off, 65 }, { 2400, On, 67 },
        { 2432, Off, 67 }, { 2432, On, 67 }, { 2464, Off, 67 }, { 2464, On, 69 }, { 2512, Off, 69 }, { 2512, On, 70 }, { 2528, Off, 70 }, { 2528, On, 72 },
        { 2560, Off, 72 }, { 2560, On, 70 }, { 2592, Off, 69 }, { 2592, On, 69 }, { 2624, Off, 69 }, { 2624, On, 69 }, { 2656, Off, 69 }, { 2656, On, 67 },
        { 2688, Off, 67 }, { 2688, On, 67 }, { 2720, Off, 67 }, { 2720, On, 65 }, { 2816, Off, 65 }, { 2816, Prog, 2 }, { 2816, On, 72 }, { 2832, Off, 72 },
        { 2832, On, 70 }, { 2848, Off, 70 }, { 2848, On, 69 }, { 2880, Off, 69 }, { 2880, On, 69 }, { 2912, Off, 69 }, { 2912, On, 69 }, { 2944, Off, 69 },
        { 2944, Prog, 3 }, { 2944, On, 70 }, { 2960, Off, 70 }, { 2960, On, 69 }, { 2976, Off, 69 }, { 2976, On, 67 }, { 3008, Off, 67 }, { 3008, On, 67 },
        { 3040, Off, 67 }, { 3040, On, 67 }, { 3072, Off, 67 }, { 3072, Prog, 2 }, { 3072, On, 72 }, { 3088, Off, 72 }, { 3088, On, 70 }, { 3104, Off, 70 },
        { 3104, On, 69 }, { 3136, Off, 69 }, { 3136, On, 69 }, { 3168, Off, 69 }, { 3168, On, 69 }, { 3200, Off, 69 }, { 3200, Prog, 3 }, { 3200, On, 70 },
        { 3216, Off, 70 }, { 3216, On, 69 }, { 3232, Off, 69 }, { 3232, On, 67 }, { 3264, Off, 67 }, { 3264, On, 67 }, { 3296, Off, 67 }, { 3296, On, 67 },
        { 3328, Off, 67 }, { 3328, Prog, 1 }, { 3328, On, 72 }, { 3360, Off, 72 }, { 3360, On, 69 }, { 3392, Off, 69 }, { 3392, On, 65 }, { 3424, Off, 65 },
        { 3424, On, 67 }, { 3456, Off, 67 }, { 3456, On, 67 }, { 3488, Off, 67 }, { 3488, On, 65 }, { 3584, Off, 65 }, { 3584, Prog, 2 }, { 3584, On, 60 },
        { 3616, Rhy, 5 }, { 3616, Off, 60 }, { 3616, On, 65 }, { 3648, Off, 65 }, { 3648, On, 65 }, { 3680, Off, 65 }, { 3680, On, 67 }, { 3712, Off, 67 },
        { 3712, On, 67 }, { 3744, Off, 67 }, { 3744, On, 69 }, { 3792, Off, 69 }, { 3792, On, 70 }, { 3808, Off, 70 }, { 3808, On, 72 }, { 3840, Off, 72 },
        { 3840, On, 70 }, { 3872, Off, 70 }, { 3872, On, 69 }, { 3904, Off, 69 }, { 3904, On, 69 }, { 3936, Off, 69 }, { 3936, On, 67 }, { 3968, Off, 67 },
        { 3968, On, 67 }, { 4000, Off, 67 }, { 4000, On, 65 }, { 4096, Off, 65 }, { 4096, On, 60 }, { 4128, Off, 60 }, { 4128, On, 65 }, { 4160, Off, 65 },
        { 4160, On, 65 }, { 4192, Off, 65 }, { 4192, On, 67 }, { 4224, Off, 67 }, { 4224, On, 67 }, { 4256, Off, 67 }, { 4256, On, 69 }, { 4304, Off, 69 },
        { 4304, On, 70 }, { 4320, Off, 70 }, { 4320, On, 72 }, { 4352, Off, 72 }, { 4352, On, 70 }, { 4384, Off, 69 }, { 4384, On, 69 }, { 4416, Off, 69 },
        { 4416, On, 69 }, { 4448, Off, 69 }, { 4448, On, 67 }, { 4480, Off, 67 }, { 4480, On, 67 }, { 4512, Off, 67 }, { 4512, On, 65 }, { 4608, Off, 65 },
        { 4608, Prog, 3 }, { 4608, On, 72 }, { 4624, Off, 72 }, { 4624, On, 70 }, { 4640, Off, 70 }, { 4640, On, 69 }, { 4672, Off, 69 }, { 4672, On, 69 },
        { 4704, Off, 69 }, { 4704, On, 69 }, { 4736, Off, 69 }, { 4736, Prog, 4 }, { 4736, On, 70 }, { 4752, Off, 70 }, { 4752, On, 69 }, { 4768, Off, 69 },
        { 4768, On, 67 }, { 4800, Off, 67 }, { 4800, On, 67 }, { 4832, Off, 67 }, { 4832, On, 67 }, { 4864, Off, 67 }, { 4864, Prog, 3 }, { 4864, On, 72 },
        { 4880, Off, 72 }, { 4880, On, 70 }, { 4896, Off, 70 }, { 4896, On, 69 }, { 4928, Off, 69 }, { 4928, On, 69 }, { 4960, Off, 69 }, { 4960, On, 69 },
        { 4992, Off, 69 }, { 4992, Prog, 4 }, { 4992, On, 70 }, { 5008, Off, 70 }, { 5008, On, 69 }, { 5024, Off, 69 }, { 5024, On, 67 }, { 5056, Off, 67 },
        { 5056, On, 67 }, { 5088, Off, 67 }, { 5088, On, 67 }, { 5120, Off, 67 }, { 5120, Prog, 2 }, { 5120, On, 72 }, { 5152, Off, 72 }, { 5152, On, 69 },
        { 5184, Off, 69 }, { 5184, On, 65 }, { 5216, Off, 65 }, { 5216, On, 67 }, { 5248, Off, 67 }, { 5248, On, 67 }, { 5280, Off, 67 }, { 5280, On, 65 },
        { 5376, Off, 65 }, { 5376, Prog, 3 }, { 5376, On, 60 }, { 5408, Rhy, 9 }, { 5408, Off, 60 }, { 5408, On, 65 }, { 5440, Off, 65 }, { 5440, On, 65 },
        { 5472, Off, 65 }, { 5472, On, 67 }, { 5504, Off, 67 }, { 5504, On, 67 }, { 5536, Off, 67 }, { 5536, On, 69 }, { 5584, Off, 69 }, { 5584, On, 70 },
        { 5600, Off, 70 }, { 5600, On, 72 }, { 5632, Off, 72 }, { 5632, On, 70 }, { 5664, Off, 70 }, { 5664, On, 69 }, { 5696, Off, 69 }, { 5696, On, 69 },
        { 5728, Off, 69 }, { 5728, On, 67 }, { 5760, Off, 67 }, { 5760, On, 67 }, { 5792, Off, 67 }, { 5792, On, 65 }, { 5888, Off, 65 }, { 5888, On, 60 },
        { 5920, Off, 60 }, { 5920, On, 65 }, { 5952, Off, 65 }, { 5952, On, 65 }, { 5984, Off, 65 }, { 5984, On, 67 }, { 6016, Off, 67 }, { 6016, On, 67 },
        { 6048, Off, 67 }, { 6048, On, 69 }, { 6096, Off, 69 }, { 6096, On, 70 }, { 6112, Off, 70 }, { 6112, On, 72 }, { 6144, Off, 72 }, { 6144, On, 70 },
        { 6176, Off, 69 }, { 6176, On, 69 }, { 6208, Off, 69 }, { 6208, On, 69 }, { 6240, Off, 69 }, { 6240, On, 67 }, { 6272, Off, 67 }, { 6272, On, 67 },
        { 6304, Off, 67 }, { 6304, On, 65 }, { 6400, Off, 65 }, { 6400, Prog, 4 }, { 6400, On, 72 }, { 6416, Off, 72 }, { 6416, On, 70 }, { 6432, Off, 70 },
        { 6432, On, 69 }, { 6464, Off, 69 }, { 6464, On, 69 }, { 6496, Off, 69 }, { 6496, On, 69 }, { 6528, Off, 69 }, { 6528, Prog, 0 }, { 6528, On, 70 },
        { 6544, Off, 70 }, { 6544, On, 69 }, { 6560, Off, 69 }, { 6560, On, 67 }, { 6592, Off, 67 }, { 6592, On, 67 }, { 6624, Off, 67 }, { 6624, On, 67 },
        { 6656, Off, 67 }, { 6656, Prog, 4 }, { 6656, On, 72 }, { 6672, Off, 72 }, { 6672, On, 70 }, { 6688, Off, 70 }, { 6688, On, 69 }, { 6720, Off, 69 },
        { 6720, On, 69 }, { 6752, Off, 69 }, { 6752, On, 69 }, { 6784, Off, 69 }, { 6784, Prog, 0 }, { 6784, On, 70 }, { 6800, Off, 70 }, { 6800, On, 69 },
        { 6816, Off, 69 }, { 6816, On, 67 }, { 6848, Off, 67 }, { 6848, On, 67 }, { 6880, Off, 67 }, { 6880, On, 67 }, { 6912, Off, 67 }, { 6912, Prog, 3 },
        { 6912, On, 72 }, { 6944, Off, 72 }, { 6944, On, 69 }, { 6976, Off, 69 }, { 6976, On, 65 }, { 7008, Off, 65 }, { 7008, On, 67 }, { 7040, Off, 67 },
        { 7040, On, 67 }, { 7072, Off, 67 }, { 7072, On, 65 }, { 7152, End, 0 },
    };
    static constexpr int numEvents = (int) std::size (events);

    // Envolvente de cada sonido de fábrica: dígitos A, D, SL, ST, R, V del código ADSR. Piano 00453200, Violin 23099130 y
    // Flute 33099130 vienen en el manual del VL-1 (cap. IX); Fantasy (A0 D0 SL9 ST9 R6 V3) y Guitar (A1 D0 SL7 ST1 R2 V0),
    // de gVL1Preset del emulador (VL1defs.h; sin segunda fuente). Trémolo 0 en los cinco
    struct Preset { int sound, a, d, sl, st, r, v; };
    static constexpr Preset presets[5] = {
        { 0, 0, 4, 5, 3, 2, 0 }, // Piano
        { 1, 0, 0, 9, 9, 6, 3 }, // Fantasy
        { 2, 3, 0, 9, 9, 1, 3 }, // Violin
        { 3, 3, 0, 9, 9, 1, 3 }, // Flute
        { 4, 1, 0, 7, 1, 2, 0 }, // Guitar
    };
};