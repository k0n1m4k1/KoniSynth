// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

// Nombre de nota -> número MIDI (C4 = 60), o número directo
//==============================================================================
// Patrones: una cadena por instrumento, un carácter por paso ('.' silencio, 'o' suave, 'x' normal, 'X' acento).
// Bajo (solo Omnichord): 'r' raíz, 'R' raíz una octava abajo, 'f' quinta, 't' tercera.
// Son patrones propios escritos con las convenciones de cada estilo, NO transcripciones de las ROM de Roland ni Suzuki
// (las de la CR-78 solo están publicadas como partitura en su service notes, y las del Omnichord no se han encontrado).
// Carriles (instrumentos de patrón). BD..GU son los de la 1.1.0 y anteriores; detrás, los de los kits TR-909 (MT tom medio,
// RD ride) y TR-727 (set latino, en el orden de sus pads: bongo alto/bajo, conga alta apagada/abierta, timbal alto/bajo,
// agogó alto/bajo, cabasa, silbato corto/largo, quijada, Star Chime). La conga baja y las maracas del 727 usan LC y MA, que
// ya existían con la misma nota GM (64 y 70). Después, los del TR-707: AB (bombo 1, nota GM 35 Acoustic Bass Drum) y ES
// (caja 2, nota GM 40 Electric Snare): el 707 tiene dos bombos y dos cajas y su mapa MIDI de fábrica pone BD1 en 35, BD2 en
// 36, SD1 en 38 y SD2 en 40 (User/Drum Machine/TR-707/RESEARCH.md §7). Bass (bajo automático del Omnichord) va siempre el
// último: allDrumLanes = todos los anteriores. Los ficheros de ritmos guardan notas GM, no estos índices (Engines/UserRhythms.h
// gmNote)
enum class DrumSlot { BD, SD, RS, CP, CH, OH, CY, CB, LT, HT, LC, MA, CL, TB, GU,
                      MT, RD, BGH, BGL, CGM, CGO, TBH, TBL, AGH, AGL, CA, WHS, WHL, QJ, CHM,
                      AB, ES,
                      WB, // PAiA 3750: wood block (nota 76)
                      Bass, count };

// Máscara de carriles: un bit por DrumSlot (33 hoy; 64 bits para los kits que vengan)
using LaneMask = juce::uint64;
static_assert ((int) DrumSlot::count <= 64, "LaneMask tiene 64 bits");
constexpr LaneMask laneBit (DrumSlot s) { return LaneMask { 1 } << (int) s; }
constexpr LaneMask allDrumLanes = laneBit (DrumSlot::Bass) - 1u;  // BD..CHM: todos los de percusión
constexpr LaneMask legacyDrumLanes = laneBit (DrumSlot::MT) - 1u; // BD..GU: los de la 1.1.0 y anteriores

struct RhythmPattern
{
    const char* name;
    int numSteps, stepsPerBeat;
    std::vector<std::pair<DrumSlot, const char*>> lanes;
    // Solo Omnichord: golpes de la voz de acordes en modo AUTO BASS ('x'; salida 6 del AY-5-1315 en el OM-27, esquema).
    // nullptr: un golpe en cada parte sin nota de bajo (ritmos de usuario; Engines/Omnichord.h)
    const char* chord = nullptr;
    // Solo memoria del TR-909 (UserRhythms::Target::tr909): cabecera del patrón y fila TOTAL ACCENT ('X' en los pasos que la
    // llevan; nullptr = ninguno). shuffle = tecla - 1 (0-6), flam = tecla - 9 (0-7); chained: encadenado con el siguiente
    int shuffle = 0, flam = 4;
    bool chained = false;
    const char* totalAccent = nullptr;
};

static const std::vector<RhythmPattern>& drumPatterns()
{
    using S = DrumSlot;
    static const std::vector<RhythmPattern> list {
        { "Rock 1",     16, 4, { { S::BD, "x.......x.x....." }, { S::SD, "....X.......X..." }, { S::CH, "x.x.x.x.x.x.x.x." } } },
        { "Rock 2",     16, 4, { { S::BD, "x..x..x.x.x....." }, { S::SD, "....X.......X..o" }, { S::CH, "XxxxXxxxXxxxXxxx" } } },
        { "Disco",      16, 4, { { S::BD, "X...X...X...X..." }, { S::SD, "....X.......X..." }, { S::CH, "x...x...x...x..." },
                                 { S::OH, "..x...x...x...x." } } },
        { "Funk",       16, 4, { { S::BD, "x.....x...x..x.." }, { S::SD, "....X..o.o..X..." }, { S::CH, "xxxxxxxxxxxxxxxx" } } },
        { "Electro",    16, 4, { { S::BD, "x.....x..x...x.." }, { S::CP, "....X.......X..." }, { S::CH, "xxxxxxxxxxxxxxxx" },
                                 { S::CB, "..x.....x.x....." } } },
        { "Hip Hop",    16, 4, { { S::BD, "x......x.xx....." }, { S::SD, "....X.......X..." }, { S::CH, "x.x.x.x.x.x.x.x." } } },
        { "Synth Pop",  16, 4, { { S::BD, "x...x...x...x..." }, { S::CP, "....X.......X..." }, { S::CH, "..x...x...x...x." },
                                 { S::LT, "..............xx" } } },
        { "Bossa Nova", 16, 4, { { S::BD, "x..xx..xx..xx..x" }, { S::RS, "x..x..x...x.x..." }, { S::CH, "oooooooooooooooo" } } },
        { "Samba",      16, 4, { { S::BD, "x..xx..xx..xx..x" }, { S::RS, "x.x..x.x.x..x.x." }, { S::CH, "xoxoxoxoxoxoxoxo" },
                                 { S::LC, "......x.......x." } } },
        { "Cha-Cha",    16, 4, { { S::BD, "x.......x......." }, { S::CB, "x...x...x...x..." }, { S::HT, "....x.x........." },
                                 { S::LC, "........x...x.x." }, { S::CH, "x.x.x.x.x.x.x.x." } } },
        { "Mambo",      16, 4, { { S::BD, "...x.......x...." }, { S::CB, "x..x..x...x.x..." }, { S::HT, "..x.......x....." },
                                 { S::LC, "......xx......x." }, { S::CH, "xxxxxxxxxxxxxxxx" } } },
        { "Beguine",    16, 4, { { S::BD, "x.......x......." }, { S::HT, "x..x..x.x......." }, { S::LC, "........x...x.x." },
                                 { S::CH, "x.x.x.x.x.x.x.x." } } },
        { "Tango",      16, 4, { { S::BD, "x...x...x...x.x." }, { S::SD, "............x.x." }, { S::CL, "x...x...x..x.x.." } } },
        { "Reggae",     16, 4, { { S::BD, "........X......." }, { S::RS, "........X......." }, { S::CH, "..x...x...x...x." } } },
        { "March",      16, 4, { { S::BD, "x.......x......." }, { S::SD, "....x.x.....x.xx" }, { S::CY, "x..............." } } },
        { "Foxtrot",    16, 4, { { S::BD, "x.......x......." }, { S::SD, "....x.......x..." }, { S::CY, "o...o...o...o..." } } },
        { "Waltz",      12, 4, { { S::BD, "x..........." }, { S::SD, "....x...x..." }, { S::CH, "x...x...x..." } } },
        { "Shuffle",    12, 3, { { S::BD, "x.....x....." }, { S::SD, "...X.....X.." }, { S::CH, "x.xx.xx.xx.x" } } },
        { "Slow Rock",  12, 3, { { S::BD, "x.....x.x..." }, { S::SD, "...X.....X.." }, { S::CH, "xxxxxxxxxxxx" } } },
        { "Swing",      12, 3, { { S::BD, "o.....o....." }, { S::CY, "x..x.xx..x.x" }, { S::CH, "...x.....x.." } } },
        { "Boogie",     12, 3, { { S::BD, "x..x..x..x.." }, { S::SD, "...X.....X.." }, { S::CH, "x.xx.xx.xx.x" } } },
        // Ritmos del Korg Mini Pops 7 que faltaban (lista de botones: djjondent.blogspot.com; patrones propios)
        { "Rumba",      16, 4, { { S::BD, "x..x....x..x...." }, { S::CL, "x..x...x..x.x..." }, { S::LC, "......x.......x." },
                                 { S::HT, "..x...x...x...x." }, { S::MA, "xoxoxoxoxoxoxoxo" } } },
        { "Merengue",   16, 4, { { S::BD, "x...x...x...x..." }, { S::GU, "x.xxx.xxx.xxx.xx" }, { S::LC, "......xx......xx" },
                                 { S::CH, "x.x.x.x.x.x.x.x." } } },
        { "Habanera",   16, 4, { { S::BD, "x..xx...x..xx..." }, { S::CL, "x..x....x..x...." }, { S::CH, "x.x.x.x.x.x.x.x." } } },
        { "Rock 4",     16, 4, { { S::BD, "x..x.x..x..x.x.." }, { S::SD, "....X.......X..." }, { S::CH, "xxxxxxxxxxxxxx.." },
                                 { S::OH, "..............x." } } },
        { "Latin Swing", 16, 4, { { S::BD, "x.......x.x....." }, { S::CY, "x..x.x..x..x.x.." }, { S::RS, "....x.......x..." },
                                  { S::LC, "......x.......x." } } },
        { "Jazz Waltz", 12, 4, { { S::BD, "x..........." }, { S::CY, "x...x..xx..." }, { S::CH, "....x...x..." } } },
        { "March 6/8",  12, 3, { { S::BD, "x.....x....." }, { S::SD, "..x..x..x..x" }, { S::CY, "x..........." } } },
        // Hardbass / hard house: bombo a negras, charles a contratiempo (pasos 3, 7, 11, 15, donde va el donk), palmada en 2 y 4
        { "Hardbass",   16, 4, { { S::BD, "X...X...X...X..." }, { S::CH, "..x...x...x...x." }, { S::CP, "....x.......x..." },
                                 { S::OH, "..............x." } } },
        // Techno, acid y progressive: propuestas propias del autor (guía práctica de techno/acid, 2026-12-09, patrones D1-D4),
        // no transcripciones de ningún aparato. Su "X" (golpe principal) es aquí 'x' y su "x" (golpe suave), 'o'; Tom / Perc =
        // LT, Rim / Perc = RS, Shaker = MA. Tempos sugeridos: 135, 125, 140 y 125 BPM
        { "Techno",     16, 4, { { S::BD, "x...x...x...x..." }, { S::CP, "....x.......x..." }, { S::CH, "xo..xo..xo..xo.." },
                                 { S::OH, "..x...x...x...x." }, { S::LT, "...........x...o" } } },
        { "Acid House", 16, 4, { { S::BD, "x...x...x...x..." }, { S::CP, "....x.......x..." }, { S::CH, "x..ox..ox..ox..o" },
                                 { S::OH, "..x...x...x...x." }, { S::CB, "......x......o.." } } },
        { "Acid Techno", 16, 4, { { S::BD, "x...x...x...x..." }, { S::CP, "....x.......x..." }, { S::CH, "xo.oxo.oxo.oxo.o" },
                                  { S::OH, "..x...x...x...x." }, { S::RD, "..x...x...x...x." }, { S::LT, ".......o...x...x" } } },
        { "Progressive House", 16, 4, { { S::BD, "x...x...x...x..." }, { S::CP, "....x.......x..." }, { S::CH, "x...o...x...o..." },
                                        { S::OH, "..x...x...x...x." }, { S::MA, ".oxo.oxo.oxo.oxo" }, { S::RS, ".........x.....o" } } },
    };
    return list;
}

// Patrones clásicos del 909 en la música de baile. No son de fábrica: transcritos de grabaciones del aparato (análisis de
// un vídeo con 14 ejemplos; tempo, shuffle y escala medidos, voces a oído con espectrogramas; transcripción y fuente en
// User/Drum Machine/TR-909/ref/youtube/). Todos en semicorcheas; sin flam ni TOTAL ACCENT medibles. Uno de los 14 no se
// pudo transcribir con fiabilidad y no está. Nombres por estilo, nunca de artistas ni canciones. shuffle: ticks de 1/48 de
// negra (tecla SHUFFLE - 1). Los de dos compases van aquí con 32 pasos; en la memoria del 909 (banco II, grupo 1,
// UserRhythms::Tr909Factory::writeClassics) son dos patrones de 16 encadenados, A y B: 16 teclas en total. CP = HC
// (palmada) en el 909
static const std::vector<RhythmPattern>& tr909Classics()
{
    using S = DrumSlot;
    const auto p = [] (const char* name, int steps, int shuffle, std::vector<std::pair<DrumSlot, const char*>> lanes)
    {
        RhythmPattern r { name, steps, 4, std::move (lanes) };
        r.shuffle = shuffle;
        return r;
    };
    static const std::vector<RhythmPattern> list {
        p ("Jack House", 16, 0, { { S::BD, "x...x...x...x..." }, { S::SD, "....x.......x..." }, { S::CP, "....x.......x..." },
                                  { S::CH, ".x....xxxx.x..x." }, { S::OH, "..xx......x....x" } }),          // 120,6 BPM
        p ("Swung Break", 16, 1, { { S::BD, "x..x..x...x....." }, { S::SD, "....x.......x..." },
                                   { S::CH, "xxxx..x.xxxx..xx" }, { S::OH, ".......x........" } }),         // 93,3 BPM
        p ("Shuffle Clap House", 16, 3, { { S::BD, "x...x...x...x..." }, { S::CP, "....x.......x..." },
                                          { S::CH, "xx...x.xxx.....x" }, { S::OH, "..x...x...x...x." } }),  // 126,1 BPM
        p ("Garage Toms", 16, 3, { { S::BD, "x...x...x...x..." }, { S::SD, "....x.......x..." }, { S::CP, ".......x........" },
                                   { S::RS, "..........x..x.." }, { S::HT, ".......x.x.x...." },
                                   { S::CH, "xx.....xxx.x.x.." }, { S::OH, "..x...x...x...x." } }), // 120,6 BPM
        p ("Offbeat Clap Ride", 16, 0, { { S::BD, "x...x...x...x..." }, { S::CP, "..x...x...x...x." },
                                         { S::OH, "..x...x...x...x." }, { S::RD, "x...x...x...x..." } }),   // 137,7 BPM
        p ("Deep Rim House", 16, 3, { { S::BD, "x...x...x...x..." }, { S::CP, "....x.......x..." },
                                      { S::OH, "..x...x...x...x." }, { S::RS, ".............x.." } }),      // 120,5 BPM
        p ("Pickup Snare House", 16, 0, { { S::BD, "x...x...x...x..." }, { S::SD, "....x.......x..x" },
                                          { S::CH, ".......xx......." }, { S::OH, "..x...x...x...x." } }),  // 116,1 BPM
        p ("Electro Toms", 32, 0, { { S::BD, "x...............x..x............" },
                                    { S::HT, "x.x.....x..x..xxx.x.....x..x..xx" },
                                    { S::RS, ".......x.....x.........x.....x.." },
                                    { S::CP, "........x...............x......." },
                                    { S::CH, "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx" } }),                       // 118,3 BPM
        p ("Rim Tom Groove", 32, 0, { { S::BD, "x...x...x...x...x...x...x...x..." },
                                      { S::RS, ".x.x.xx...x...xx.x.x.xx...x...x." },
                                      { S::OH, "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x." },
                                      { S::HT, "..x.........................x..x" },
                                      { S::MT, "...x.........................x.." } }),                     // 132,0 BPM
        p ("Swing House", 16, 2, { { S::BD, "x...x...x...x..." }, { S::CP, "....x.......x..." },
                                   { S::CH, "x......xxx.....x" }, { S::OH, "..x...x...x...x." } }),         // 129,7 BPM
        p ("Electro Break", 32, 0, { { S::BD, ".xx.....x..x..x....x.x..x..x.xx." },
                                     { S::SD, "....X.......X..x.x..X.......X..." },
                                     { S::CP, "....x.......x.......x.......x..." },
                                     { S::CH, "x.......x.x.....x.......x.x....." } }),                      // 125,0 BPM
        p ("Off-Kick Techno", 16, 0, { { S::BD, "..x...x...x...x." }, { S::SD, "....x.......x..." }, { S::LT, ".x.......x......" },
                                       { S::CP, ".x..x..........." }, { S::OH, "x.......x......." },
                                       { S::CH, "..xx...x..xx..xx" } }),                                  // 132,0 BPM
        p ("Open Hat House", 16, 0, { { S::BD, "x...x...x...x..." }, { S::CP, "....x.......x..." },
                                      { S::CH, "xx......xx...x.." }, { S::OH, "..xx..xx..xx..xx" } }),      // 125,2 BPM
    };
    return list;
}

// Ritmos latinos para el set del TR-727 (bongos, congas, timbales, agogó, cabasa, maracas, silbatos, quijada, Star Chime):
// el 727 no tiene bombo, caja ni charles, así que los ritmos de batería de la biblioteca no le suenan. Patrones propios,
// escritos con las convenciones de cada estilo (no transcritos de ningún aparato ni grabación). El 727 no tiene claves ni
// cencerro: la clave y la campana van en el agogó; la cáscara, en el timbal alto; el güiro y la güira, en la cabasa; el
// surdo y la tambora, en el timbal bajo y la conga baja. CGM = slap (conga apagada), CGO = tono abierto
static const std::vector<RhythmPattern>& latinPercussion()
{
    using S = DrumSlot;
    static const std::vector<RhythmPattern> list {
        { "Salsa 2-3",   16, 4, { { S::AGH, "..x.x...x..x..x." }, { S::TBH, "x.x.x.x.x.xx.x.x" }, { S::CGM, "....x..........." },
                                  { S::CGO, "............x.x." }, { S::MA, "x.x.x.x.x.x.x.x." } } },
        { "Son Montuno", 16, 4, { { S::AGH, "x..x...x..x.x..." }, { S::BGH, "x.o.x.o.x.o.x.o." }, { S::BGL, "......x.......x." },
                                  { S::CGM, "....x..........." }, { S::CGO, "............x.x." }, { S::QJ, "x..............." },
                                  { S::MA, "x.x.x.x.x.x.x.x." } } },
        { "Cha-Cha-Cha", 16, 4, { { S::AGH, "x...x...x...x..." }, { S::CA, "x..xx...x..xx..." }, { S::CGM, "....x.......x..." },
                                  { S::CGO, "............x.x." }, { S::LC, "x..............." } } },
        { "Mambo Bell",  16, 4, { { S::AGL, "x.x.xx.x.x.xx.x." }, { S::AGH, "x...x...x...x..." }, { S::TBH, "....X.......X..." },
                                  { S::CGM, "..x.......x....." }, { S::CGO, "......x.......xx" }, { S::MA, "xoxoxoxoxoxoxoxo" } } },
        { "Bolero",      16, 4, { { S::BGH, "x..xx.x.x..xx.x." }, { S::BGL, "......x.......x." }, { S::MA, "x.xxx.xxx.xxx.xx" },
                                  { S::CGO, "............x..." }, { S::AGH, "x..............." } } },
        { "Cumbia",      16, 4, { { S::CA, "x.xxx.xxx.xxx.xx" }, { S::CGO, "..x...x...x...x." }, { S::BGL, "x.......x......." },
                                  { S::TBL, "....x.......x..." } } },
        { "Merengue Guira", 16, 4, { { S::CA, "x.xxx.xxx.xxx.xx" }, { S::TBL, "x.....x.x...x.x." }, { S::TBH, "....x.......x..." },
                                     { S::CGO, "......xx......xx" }, { S::AGH, "x...x...x...x..." } } },
        { "Batucada",    16, 4, { { S::TBL, "....X.......X..." }, { S::LC, "x.......x......." }, { S::AGH, "x.x....x.x......" },
                                  { S::AGL, "...x.x....x.x.x." }, { S::CA, "xoxoxoxoxoxoxoxo" }, { S::CGM, "x..x..x...x..x.." },
                                  { S::WHS, "X...........X..." }, { S::WHL, "........X......." } } },
        { "Baiao",       16, 4, { { S::TBL, "x..x....x..x...." }, { S::TBH, "....x.......x..." }, { S::MA, "xoxoxoxoxoxoxoxo" },
                                  { S::AGH, "..x...x...x...x." } } },
        { "Calypso",     16, 4, { { S::CGO, "x..x..x.x..x..x." }, { S::CGM, "....x.......x..." }, { S::BGH, "..x...x...x...x." },
                                  { S::CA, "x.x.x.x.x.x.x.x." }, { S::WHS, "............X..." } } },
        { "Afro 6/8",    12, 3, { { S::AGH, "x.x.xx.x.x.x" }, { S::MA, "x.xx.xx.xx.x" }, { S::CGO, "...x.....x.." },
                                  { S::CGM, ".....x.....x" }, { S::LC, "x.....x....." }, { S::QJ, ".........x.." } } },
        { "Bossa Percussion", 16, 4, { { S::TBH, "x..x..x...x..x.." }, { S::BGL, "x......xx......." }, { S::MA, "oooooooooooooooo" },
                                       { S::CA, "..x...x...x...x." }, { S::CHM, "x..............." } } },
    };
    return list;
}

// Los 20 ritmos de fábrica de la Korg Mini Pops 7, leídos en la matriz de diodos de su esquema ("MP-7 over-all circuit
// diagram": AND CIRCUIT y RHYTHM SELECTOR) y calculados con los saltos de su contador. CP = Snare 2, OH = Cymbal 1,
// CY = Cymbal 2, LT y HT = bongos, LC = conga (DrumMachine::slotVoice). El aparato no tiene acentos.
// Estimación: el RS de Bossa Nova y Slow Rock está rotulado CB en el esquema. Se toma por una errata, porque la voz RS tiene
// su placa y no aparece en ninguna otra tecla. SP1, en Rock 1 y 2, se lee SD1, como en Rock 3 y 4
static const std::vector<RhythmPattern>& miniPopsRhythms()
{
    using S = DrumSlot;
    static const std::vector<RhythmPattern> list {
        { "Mini Pops Waltz", 12, 4, { { S::OH, "x..........." }, { S::BD, "x..........." },
            { S::CP, "....x...x..." } } },
        { "Mini Pops Samba", 32, 4, { { S::BD, "x.......x.......x.......x......." },
            { S::LC, "............x...............x..." }, { S::CH, "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x." },
            { S::CB, "x...x...x.x...x...x...x...x.x..." } } },
        { "Mini Pops Mambo", 16, 4, { { S::CH, "x.x.x.x.x.x.x.x." }, { S::LC, "............x.x." },
            { S::BD, "......x........." }, { S::CB, "x...x...x...x..." } } },
        { "Mini Pops Rumba", 32, 4, { { S::BD, "x.......x...x...x.......x...x..." },
            { S::LC, "............x.x.............x.x." }, { S::CH, "x.xxx.x.x.x.x.x.x.xxx.x.x.x.x.x." },
            { S::LT, "x.....x.x.......x.....x.x......." }, { S::CL, "x.....x.....x.......x...x......." },
            { S::HT, "....x.....x.........x.....x....." } } },
        { "Mini Pops Tango", 16, 4, { { S::CH, "x...x...x...x..." }, { S::BD, "x...x...x...x..." },
            { S::OH, "..............x." }, { S::CP, "..............x." } } },
        { "Mini Pops Bossa Nova", 32, 4, { { S::BD, "x.....x.x.....x.x.....x.x.....x." },
            { S::CH, "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x." }, { S::RS, "x.....x.....x.......x.....x....." } } },
        { "Mini Pops Rock 1", 16, 4, { { S::CH, "x.x.x.x.x.x.x.x." }, { S::BD, "x.....x.x.....x." },
            { S::SD, "....x.......x..." } } },
        { "Mini Pops Rock 3", 16, 4, { { S::BD, "x.....x.x.x...x." }, { S::CH, "x.x.x.x.x.x.x.x." },
            { S::SD, "....x.......x..." }, { S::CP, "x......xxx..x..." } } },
        { "Mini Pops March 2/4", 12, 3, { { S::BD, "x.....x....." }, { S::CP, "...x.....x.." } } },
        { "Mini Pops Swing", 16, 4, { { S::BD, "x...x...x...x..." }, { S::CY, "x...x..xx...x..x" },
            { S::CP, "....x.......x..." } } },
        { "Mini Pops Jazz Waltz", 12, 4, { { S::OH, "x..........." }, { S::BD, "x..........." },
            { S::CP, "..x.x...x..." } } },
        { "Mini Pops Meringue", 32, 4, { { S::BD, "x.....x.x.......x.....x.x......." },
            { S::LC, "............x...............x..." }, { S::CH, "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x." },
            { S::CB, "x.....x.x.......x.x...x.x......." } } },
        { "Mini Pops Cha Cha", 32, 4, { { S::CH, "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x." },
            { S::LC, "............x.x.............x.x." }, { S::BD, "......x...............x........." },
            { S::CB, "x...x...x.x.x...x.x.x...x.x.x..." } } },
        { "Mini Pops Beguine", 16, 4, { { S::BD, "x.......x...x..." }, { S::LC, "............x.x." },
            { S::CH, "x.x...x.x.x.x.x." }, { S::LT, "x.......x...x..." }, { S::OH, "..x............." },
            { S::HT, "..x...x...x...x." } } },
        { "Mini Pops Habanera", 16, 4, { { S::CH, "x.....x.x...x..." }, { S::BD, "x.....x.x...x..." },
            { S::OH, "x..............." } } },
        { "Mini Pops Slow Rock", 12, 3, { { S::BD, "x....xx....x" }, { S::CH, "xxxxxxxxxxxx" },
            { S::RS, "...x.....x.." } } },
        { "Mini Pops Rock 2", 16, 4, { { S::CH, "x.x.x.x.x.x.x.x." }, { S::BD, "x.....x.x.....x." },
            { S::SD, "....x.....x....." } } },
        { "Mini Pops Rock 4", 16, 4, { { S::BD, "x.......x...x.x." }, { S::CH, "x.x.x.x.x.x.x.x." },
            { S::SD, "....x.....x....." }, { S::CP, "x......xx...x.x." } } },
        { "Mini Pops March 6/8", 12, 3, { { S::BD, "x..x..x..x.." }, { S::CY, "x.xx.xx.xx.x" } } },
        { "Mini Pops Latin Swing", 16, 4, { { S::BD, "x.......x...x..." }, { S::LC, "............x..x" },
            { S::CY, "x...x..xx...x..x" }, { S::HT, "....x..........." } } },
    };
    return list;
}

// Biblioteca de ritmos (Rhythm Library, desplegables drumPattern / drumPattern2): los de KoniSynth, detrás los clásicos
// del 909, los latinos del set del 727 y los de fábrica de la Mini Pops 7. El desplegable solo ofrece los que el kit
// elegido puede tocar (rhythmFitsKit). No es la memoria de ningún aparato. Solo se añade al final (antes de User 1-8, que
// van tras esta lista): si cambia, migrar los índices (PresetManager drumPatternFrom...)
[[maybe_unused]] static const std::vector<RhythmPattern>& rhythmLibrary()
{
    static const std::vector<RhythmPattern> list = []
    {
        auto all = drumPatterns();
        for (const auto& r : tr909Classics())
            all.push_back (r);
        for (const auto& r : latinPercussion())
            all.push_back (r);
        for (const auto& r : miniPopsRhythms())
            all.push_back (r);
        return all;
    }();
    return list;
}

// Ritmos del Omnichord (nombres del OM-84 según Acadia Recording y Wikipedia) con su bajo automático y los golpes de la voz
// de acordes (propios: las ROM del AY-5-1315-001 y del M50740 no están publicadas; User/Omnichord/CIRCUIT.md)
[[maybe_unused]] static const std::vector<RhythmPattern>& omnichordPatterns()
{
    using S = DrumSlot;
    static const std::vector<RhythmPattern> list {
        { "Rock 1",    16, 4, { { S::BD, "x.......x.x....." }, { S::SD, "....X.......X..." }, { S::CH, "x.x.x.x.x.x.x.x." },
                                { S::Bass, "r.......r.f....." } }, "....x.......x..." },
        { "Rock 2",    16, 4, { { S::BD, "x..x..x.x.x....." }, { S::SD, "....X.......X..." }, { S::CH, "xxxxxxxxxxxxxxxx" },
                                { S::Bass, "r..r..f.r.f....." } }, "..x...x...x...x." },
        { "Slow Rock", 12, 3, { { S::BD, "x.....x....." }, { S::SD, "...X.....X.." }, { S::CH, "xxxxxxxxxxxx" },
                                { S::Bass, "r.....f....." } }, ".xx.xx.xx.xx" },
        { "Swing",     12, 3, { { S::BD, "o.....o....." }, { S::CY, "x..x.xx..x.x" }, { S::CH, "...x.....x.." },
                                { S::Bass, "r..t..f..t.." } }, "...x.....x.." },
        { "Waltz",     12, 4, { { S::BD, "x..........." }, { S::CH, "....x...x..." }, { S::Bass, "R..........." } }, "....x...x..." },
        { "Latin",     16, 4, { { S::BD, "x..xx..xx..xx..x" }, { S::RS, "x..x..x...x.x..." }, { S::CH, "oooooooooooooooo" },
                                { S::Bass, "r..f....r..f...." } }, "..x..x....x..x.." },
        { "Foxtrot",   16, 4, { { S::BD, "x.......x......." }, { S::SD, "....x.......x..." }, { S::CY, "o...o...o...o..." },
                                { S::Bass, "r...f...r...f..." } }, "..x...x...x...x." },
        { "Country",   16, 4, { { S::BD, "x.......x......." }, { S::SD, "....x.......x..." }, { S::CH, "x.x.x.x.x.x.x.x." },
                                { S::Bass, "R.......f......." } }, "....x.......x..." },
        { "Disco",     16, 4, { { S::BD, "X...X...X...X..." }, { S::SD, "....X.......X..." }, { S::OH, "..x...x...x...x." },
                                { S::Bass, "R.r.R.r.R.r.R.r." } }, "..x...x...x...x." },
        { "March",     16, 4, { { S::BD, "x.......x......." }, { S::SD, "....x.x.....x.xx" }, { S::Bass, "r.......f......." } }, "....x.......x..." },
        { "Blues",     12, 3, { { S::BD, "x.....x....." }, { S::SD, "...X.....X.." }, { S::CH, "x.xx.xx.xx.x" },
                                { S::Bass, "r.rt.tf.ft.t" } }, "..x..x..x..x" },
        { "Tango",     16, 4, { { S::BD, "x...x...x...x.x." }, { S::SD, "............x.x." }, { S::Bass, "r...r...f...f.f." } }, "..x...x...x...x." },
    };
    return list;
}

[[maybe_unused]] static float stepVelocity (char c)
{
    switch (c)
    {
        case 'X': return 1.0f;
        case 'x': return 0.75f;
        case 'o': return 0.45f;
        default:  return 0.0f;
    }
}

// Con la fila de acento del paso (totalAccent: la pista AC de la 808, el 606 y el CR-78, que acentúa todo lo que suena en
// el paso, también lo escrito después; OM 808 p. 5, 606 p. 13): un golpe de ese paso suena con acento. El TOTAL ACCENT del
// 909 usa la misma fila con otro efecto y no pasa por aquí
[[maybe_unused]] static float stepVelocity (char c, const RhythmPattern& p, size_t i)
{
    const auto v = stepVelocity (c);
    if (v <= 0.0f || p.totalAccent == nullptr) return v;
    for (size_t k = 0; k <= i; ++k)
        if (p.totalAccent[k] == '\0') return v; // fila más corta que el patrón
    return p.totalAccent[i] == 'X' ? 1.0f : v;
}
