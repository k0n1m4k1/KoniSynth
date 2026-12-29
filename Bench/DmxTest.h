// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// dmxtest: secuenciador de la Oberheim DMX (Source/Engines/DmxConsole.h, DmxPlayer.h, DmxMemory.h y DmxFactory.h)
// contra los ejemplos numerados de su manual de usuario (PM). La incluye KoniBench.cpp
#pragma once

#include "../Source/Engines/DmxConsole.h"
#include "../Source/Engines/DmxFactory.h"

namespace DmxTest
{
using Key = DmxSeq::Console::Key;

constexpr double sampleRate = 48000.0;
constexpr int blockSize = 256;

// Teclas de instrumento: tarjeta * 3 + variación (Dmx::Card)
constexpr int bass = 2;
constexpr int snare = 5;
constexpr int hihat = 6;
constexpr int crash = 23;

// La consola y el reproductor sin el plugin: hace de motor, de parámetros y de panel
struct Rig : DmxSeq::ConsoleHost
{
    DmxSeq::Player player;
    DmxSeq::Console console { player, *this };
    DmxSeq::Memory published;
    DmxSeq::Player::Selection chosen;
    StepClock::Transport transport;
    std::vector<int> touched;
    juce::String heard; // «tic:tecla» de cada golpe, desde startListening
    int numClicks = 0;
    int numAccents = 0;
    int numBeeps = 0;
    int beatsPerMinute = 80;
    long long samplesRun = 0;
    long long listeningFrom = 0;

    Rig() { player.prepare (sampleRate); }

    DmxSeq::Player::Selection selection() const override { return chosen; }
    void select (DmxSeq::Player::Selection wanted) override { chosen = wanted; }
    bool isHalted() const override { return false; }
    void resume() override {}
    int tempo() const override { return beatsPerMinute; }
    void setTempo (int newTempo) override { beatsPerMinute = newTempo; }
    void strike (int drum) override { touched.push_back (drum); }
    void beep() override { ++numBeeps; }
    void memoryChanged() override { published = console.getMemory(); }

    double ticksPerSecond() const { return beatsPerMinute / 60.0 * DmxSeq::ticksPerQuarter; }

    void runBlock (int numSamples)
    {
        const auto start = samplesRun;
        const auto onStrike = [&] (int sample, int drum)
        {
            const auto seconds = (double) (start + sample - listeningFrom) / sampleRate;
            heard << juce::roundToInt (seconds * ticksPerSecond()) << ":" << drum << " ";
        };
        const auto onClick = [&] (int, bool isAccent) { ++(isAccent ? numAccents : numClicks); };
        player.process (numSamples, beatsPerMinute, transport, published, chosen, onStrike, onClick);
        for (const auto drum : touched)
            player.playerHit (drum, numSamples, published);
        touched.clear();
        samplesRun += numSamples;
        console.poll();
    }

    // Avanza ese número de tics al tempo actual
    void runTicks (double ticks)
    {
        auto left = juce::roundToInt (ticks / ticksPerSecond() * sampleRate);
        for (; left > 0; left -= blockSize)
            runBlock (juce::jmin (blockSize, left));
    }

    void startListening()
    {
        heard.clear();
        listeningFrom = samplesRun;
    }

    void press (std::initializer_list<Key> keys)
    {
        for (const auto key : keys)
            console.press (key);
    }

    void type (const juce::String& digits)
    {
        for (const auto digit : digits)
            console.pressDigit ((int) (digit - '0'));
    }

    // Toca una tecla y deja que el audio la recoja
    void hit (int drum)
    {
        console.pressDrum (drum);
        runBlock (1);
    }

    const DmxSeq::Sequence& sequence (int index) const { return console.getMemory().sequences[(size_t) index]; }

    juce::String eventsOf (int index) const
    {
        juce::String text;
        for (const auto& event : sequence (index).events)
            for (int drum = 0; drum < DmxSeq::numDrums; ++drum)
                if ((event.drums & DmxSeq::maskOf (drum)) != 0)
                    text << event.tick << ":" << drum << " ";
        return text;
    }

    void fill (int index, std::initializer_list<std::pair<int, int>> tickAndDrum)
    {
        auto memory = console.getMemory();
        for (const auto& [tick, drum] : tickAndDrum)
            memory.addDrum (index, tick, drum);
        console.setMemory (memory);
        memoryChanged();
    }
};

struct Checks
{
    int numFailed = 0;

    void equal (const char* what, const juce::String& got, const juce::String& expected)
    {
        const auto isGood = got == expected;
        std::printf ("%s %-52s -> '%s' (esperado '%s')\n", isGood ? "OK   " : "FALLO", what, got.toRawUTF8(),
                     expected.toRawUTF8());
        if (! isGood)
            ++numFailed;
    }

    void equal (const char* what, int got, int expected) { equal (what, juce::String (got), juce::String (expected)); }
};

//==============================================================================
inline void testDisplay (Checks& check)
{
    Rig rig;
    check.equal ("Ejemplo 1: secuencia 00", rig.console.display(), " SELECT SEQ 00");
    rig.press ({ Key::tempo });
    check.equal ("Ejemplo 4: TEMPO", rig.console.display(), "  TEMPO = 080");
    rig.type ("105");
    check.equal ("Ejemplo 4: 105", rig.console.display(), "  TEMPO = 105");
    rig.type ("243");
    check.equal ("Tempo sin divisor exacto: el más cercano",
                 rig.console.display() + " " + juce::String (rig.beatsPerMinute), "  TEMPO = 243 ! 245");
    rig.type ("290");
    rig.press ({ Key::tempo });
    check.equal ("Fuera de rango: no se sale", rig.console.display(), "  TEMPO = 290 ?");
    rig.type ("105");
    rig.press ({ Key::tempo });
    check.equal ("Ejemplo 4: salida", rig.console.display(), " SELECT SEQ 00");

    rig.press ({ Key::length });
    check.equal ("Ejemplo 5: LENGTH, memoria vacía", rig.console.display(), "2  BARS-99% LEFT");
    rig.type ("16");
    check.equal ("Ejemplo 5: 16 compases", rig.console.display(), "16 BARS-99% LEFT");
    rig.type ("02");
    rig.press ({ Key::length, Key::signature });
    check.equal ("Ejemplo 6: clic", rig.console.display(), "CLICK VALUE=1/08");
    rig.press ({ Key::previous });
    check.equal ("Ejemplo 6: clic a tresillos de negra", rig.console.display(), "CLICK VALUE=1/06");
    rig.press ({ Key::previous });
    check.equal ("Ejemplo 6: clic a negras", rig.console.display(), "CLICK VALUE=1/04");
    rig.press ({ Key::signature });
    check.equal ("Ejemplo 6: compás", rig.console.display(), "   TIME= 4/4");
    rig.press ({ Key::signature });
    check.equal ("Ejemplo 6: tiempos", rig.console.display(), " BEATS/BAR:  04");
    rig.type ("03");
    check.equal ("Ejemplo 6: 3 tiempos", rig.console.display(), " BEATS/BAR:  03");
    rig.press ({ Key::signature });
    check.equal ("Ejemplo 6: valor", rig.console.display(), " BEAT VALUE=1/04");
    rig.press ({ Key::signature });
    check.equal ("Ejemplo 6: largo", rig.console.display(), " LENGTH=  2 BARS");
    rig.press ({ Key::signature });
    check.equal ("Ejemplo 6: salida", rig.console.display(), " SELECT SEQ 00");
    check.equal ("  dos compases de 3/4", rig.sequence (0).lengthTicks, 2 * 3 * 48);

    rig.press ({ Key::quantize, Key::previous, Key::previous });
    check.equal ("Ejemplo 8: QUANTIZE a corcheas", rig.console.display(), " QUANTIZE  1/08");
    rig.press ({ Key::quantize, Key::swing, Key::next, Key::next, Key::next, Key::next });
    check.equal ("Ejemplo 9: SWING al 66 %", rig.console.display(), "   SWING 66%");
    rig.press ({ Key::quantize, Key::previous, Key::swing });
    check.equal ("SWING con otra cuantización", rig.console.display(), "  WRONG QUANT");
}

inline void testRecording (Checks& check)
{
    Rig rig;
    rig.press ({ Key::record, Key::playStop });
    rig.runTicks (2);
    check.equal ("RECORD y PLAY: graba", rig.console.display(), "* RECORD SEQ 00");
    rig.console.pressDrum (bass);
    rig.runTicks (45); // tic 47: a una semicorchea de 12, el 48
    rig.hit (snare);
    rig.startListening();
    rig.runTicks (24);
    check.equal ("La nota adelantada no suena dos veces", rig.heard, "");
    check.equal ("Cuantiza a semicorcheas", rig.eventsOf (0), "0:2 48:5 ");
    rig.runTicks (384 - 71);
    rig.startListening();
    rig.runTicks (96);
    check.equal ("La vuelta siguiente las toca", rig.heard.trim(), "0:2 48:5");
    check.equal ("El metrónomo acentúa cada compás", rig.numAccents, 3);
    rig.runTicks (192);
    check.equal ("El segundo compás enseña su número", rig.console.display(), "  RECORD SEQ 00");

    rig.beatsPerMinute = 96;
    rig.runBlock (blockSize);
    rig.press ({ Key::playStop });
    check.equal ("El tempo se guarda al grabar", rig.sequence (0).tempo, 96);
    const auto clicksBefore = rig.numClicks;
    rig.press ({ Key::playStop });
    rig.runTicks (96);
    check.equal ("Sin RECORD no hay metrónomo", rig.numClicks, clicksBefore);

    Rig swung;
    swung.player.swing.store (4);
    swung.press ({ Key::record, Key::playStop });
    swung.runTicks (14);
    swung.hit (hihat);
    swung.runBlock (blockSize);
    check.equal ("SWING 66 %: la segunda semicorchea, en 16 de 24", swung.eventsOf (0), "16:6 ");
}

inline void testErasing (Checks& check)
{
    Rig rig;
    rig.fill (0, { { 0, bass }, { 0, crash }, { 48, snare }, { 96, crash } });
    rig.press ({ Key::erase });
    check.equal ("Ejemplo 3: ERASE", rig.console.display(), "  ERASE SEQ 00");
    rig.console.pressDrum (crash);
    check.equal ("Ejemplo 3: borra el plato", rig.eventsOf (0), "0:2 48:5 ");
    check.equal ("  con pitido", rig.numBeeps, 1);

    rig.press ({ Key::record, Key::playStop });
    rig.runTicks (47);
    rig.press ({ Key::erase });
    rig.console.pressDrum (snare);
    rig.runTicks (4);
    check.equal ("Borra al vuelo mientras graba", rig.eventsOf (0), "0:2 ");
    rig.press ({ Key::erase, Key::playStop, Key::erase, Key::record });
    check.equal ("Ejemplo 2: borra la secuencia", rig.eventsOf (0), "");

    rig.fill (0, { { 0, bass } });
    rig.console.isProtected = true;
    rig.press ({ Key::erase });
    check.equal ("MEMORY PROTECT", rig.console.display(), " MEM. PROTECTED");
    rig.press ({ Key::record });
    check.equal ("  y no borra nada", rig.eventsOf (0), "0:2 ");
}

inline void testStep (Checks& check)
{
    Rig rig;
    rig.fill (0, { { 84, crash } });
    rig.press ({ Key::step });
    check.equal ("Ejemplo 7: STEP", rig.console.display(), "BAR  1 + BEAT 00");
    rig.press ({ Key::next, Key::next, Key::next, Key::next });
    check.equal ("Ejemplo 7: tiempo 4", rig.console.display(), "BAR  1 + BEAT 04");
    rig.hit (snare);
    check.equal ("Ejemplo 7: la caja avanza un paso", rig.console.display(), "BAR  1 + BEAT 05");
    rig.press ({ Key::next, Key::next, Key::erase });
    rig.console.pressDrum (crash);
    check.equal ("Ejemplo 7: borra el plato del paso 7", rig.eventsOf (0), "48:5 ");
    constexpr int stepsBackToTheEnd = 8; // del paso 7 al 0 y uno más
    for (int i = 0; i < stepsBackToTheEnd; ++i)
        rig.press ({ Key::previous });
    check.equal ("Hacia atrás desde el principio: el último paso", rig.console.display(), "BAR  2 + BEAT 15");
    rig.press ({ Key::step });
    check.equal ("Ejemplo 7: salida", rig.console.display(), " SELECT SEQ 00");
    rig.press ({ Key::playStop });
    rig.runTicks (50);
    rig.press ({ Key::step });
    check.equal ("STEP en marcha: donde estaba", rig.console.display(), "BAR  1 + BEAT 04");
    rig.startListening();
    rig.runTicks (96);
    check.equal ("  la secuencia espera", rig.heard, "");
    rig.press ({ Key::step });
    rig.startListening();
    rig.runTicks (12);
    check.equal ("  y sigue al salir", rig.heard, "0:5 ");
}

inline void testCopying (Checks& check)
{
    Rig rig;
    rig.fill (25, { { 0, bass }, { 24, snare } });
    rig.press ({ Key::copy });
    check.equal ("Ejemplo 10: COPY", rig.console.display(), "COPY FROM SEQ 00");
    rig.type ("25");
    check.equal ("Ejemplo 10: origen", rig.console.display(), "COPY FROM SEQ 25");
    rig.press ({ Key::copy });
    rig.type ("01");
    check.equal ("Ejemplo 10: destino", rig.console.display(), "COPY  TO  SEQ 01");
    rig.press ({ Key::copy });
    check.equal ("Ejemplo 10: hecho", rig.console.display() + " " + rig.eventsOf (1), " SELECT SEQ 01 0:2 24:5 ");

    rig.press ({ Key::copy });
    rig.press ({ Key::copy });
    rig.type ("01");
    rig.press ({ Key::record });
    check.equal ("Ejemplo 11: APPEND", rig.console.display(), "APPEND TO SEQ 01");
    rig.press ({ Key::copy });
    check.equal ("Ejemplo 11: añadida a sí misma", rig.eventsOf (1), "0:2 24:5 384:2 408:5 ");

    DmxSeq::Memory memory;
    memory.sequences[0].setLength (192);
    memory.sequences[1].setSignature (7, 8);
    memory.sequences[1].setLength (168);
    memory.appendSequence (1, 0);
    rig.console.setMemory (memory);
    rig.type ("00");
    rig.press ({ Key::length });
    check.equal ("4/4 y 7/8 juntos: más de un compás", rig.console.display(), "1+ BARS-99% LEFT");
}

inline void testSongs (Checks& check)
{
    Rig rig;
    rig.fill (1, { { 0, bass } });
    rig.fill (2, { { 0, snare } });
    auto memory = rig.console.getMemory();
    memory.sequences[1].setLength (48);
    memory.sequences[2].setLength (48);
    memory.sequences[2].tempo = 160;
    rig.console.setMemory (memory);
    rig.memoryChanged();

    rig.press ({ Key::song });
    check.equal ("Ejemplo 13: SONG", rig.console.display(), " SELECT SONG 00");
    rig.press ({ Key::edit });
    check.equal ("Ejemplo 13: EDIT, canción vacía", rig.console.display(), "PART  1= SEQ **");
    rig.type ("01");
    check.equal ("Ejemplo 13: parte 1", rig.console.display(), "PART  1= SEQ 01");
    rig.press ({ Key::next });
    check.equal ("Ejemplo 13: parte 2", rig.console.display(), "PART  2= SEQ **");
    rig.type ("02");
    rig.press ({ Key::next });
    rig.type ("01");
    rig.press ({ Key::erase, Key::edit });
    check.equal ("Ejemplo 14: quita la última parte", rig.console.display(), "PART  3= SEQ **");
    rig.press ({ Key::previous, Key::record, Key::edit });
    check.equal ("Ejemplo 14: inserta la 00", rig.console.display(), "PART  2= SEQ 00");
    rig.press ({ Key::erase, Key::edit, Key::edit });
    check.equal ("Ejemplo 14: salida", rig.console.display(), " SELECT SONG 00");

    rig.press ({ Key::playStop });
    rig.startListening();
    rig.runTicks (24);
    check.equal ("Ejemplo 12: PLAY", rig.console.display(), "PART  1= SEQ 01");
    rig.runTicks (30);
    check.equal ("  la parte siguiente", rig.console.display(), "PART  2= SEQ 02");
    check.equal ("  cada una en su sitio", rig.heard, "0:2 48:5 ");
    rig.runTicks (24); // la segunda va al doble de tempo
    check.equal ("  y el final", rig.console.display(), " SONG 00 -END-");
    rig.press ({ Key::tempo });
    for (int i = 0; i < 10; ++i)
        rig.press ({ Key::next });
    check.equal ("El tempo de la canción, en proporción", rig.console.display(), "TEMPO= 080 + 10%");
    rig.press ({ Key::tempo, Key::erase, Key::song });
    check.equal ("ERASE y SONG borran la canción", (int) rig.console.getMemory().songs[0].size(), 0);
}

inline void testSelection (Checks& check)
{
    Rig rig;
    rig.fill (1, { { 0, bass } });
    rig.fill (2, { { 0, snare } });
    auto memory = rig.console.getMemory();
    memory.sequences[1].setLength (48);
    memory.sequences[2].setLength (48);
    memory.sequences[2].tempo = 160;
    rig.console.setMemory (memory);
    rig.memoryChanged();

    rig.type ("01");
    rig.press ({ Key::playStop });
    rig.startListening();
    rig.runTicks (12);
    rig.type ("02");
    rig.runTicks (24);
    check.equal ("Elegir otra en marcha: espera", rig.heard, "0:2 ");
    rig.runTicks (24);
    check.equal ("  entra al acabar la primera", rig.heard.trim().endsWith (":5") ? "sí" : "no", "sí");
    check.equal ("  con su tempo", rig.beatsPerMinute, 160);

    Rig synced;
    synced.fill (0, { { 0, bass }, { 192, snare } });
    synced.transport = { 120.0, 0.0, false };
    synced.press ({ Key::playStop });
    synced.runTicks (48);
    check.equal ("Sync, host parado: espera", synced.heard, "");
    synced.beatsPerMinute = 120;
    for (int block = 0; block < 100; ++block) // 0,53 s: algo más de una negra desde el compás 2
    {
        synced.transport = { 120.0, 4.0 + block * blockSize / sampleRate * 2.0, true };
        synced.runBlock (blockSize);
    }
    const auto drumHeard = synced.heard.fromFirstOccurrenceOf (":", false, false);
    check.equal ("Sync desde el compás 2: suena su golpe", drumHeard, "5 ");
}

inline void testMemory (Checks& check)
{
    const auto factory = DmxSeq::factoryMemory();
    int numSequences = 0;
    int numSongs = 0;
    for (const auto& sequence : factory.sequences)
        numSequences += sequence.isEmpty() ? 0 : 1;
    for (const auto& song : factory.songs)
        numSongs += song.empty() ? 0 : 1;
    check.equal ("Fábrica: 78 secuencias", numSequences, 78);
    check.equal ("Fábrica: 20 canciones", numSongs, 20);
    check.equal ("  en 2000 eventos", factory.used() <= DmxSeq::capacity ? "sí" : "no", "sí");

    const auto text = factory.toText();
    const auto copy = DmxSeq::Memory::fromText (text);
    check.equal ("Texto de ida y vuelta", copy.has_value() && copy->toText() == text ? "igual" : "distinto", "igual");
    const auto damaged = text.replaceFirstOccurrenceOf ("ev 0", "ev 1");
    check.equal ("Una cinta alterada se rechaza", DmxSeq::Memory::fromText (damaged).has_value() ? "leída" : "error",
                 "error");
    const auto cut = text.substring (0, text.length() / 2);
    check.equal ("Una cinta cortada, también", DmxSeq::Memory::fromText (cut).has_value() ? "leída" : "error", "error");

    DmxSeq::Memory full;
    full.sequences[0].setLength (DmxSeq::maxBars * DmxSeq::ticksPerWhole);
    int tick = 0;
    while (full.addDrum (0, tick, bass))
        ++tick;
    check.equal ("Caben 2000 eventos", tick, 2000);
    check.equal ("  y otro sonido en uno que ya existe", full.addDrum (0, 0, snare) ? "sí" : "no", "sí");
}

inline int run()
{
    Checks check;
    testDisplay (check);
    testRecording (check);
    testErasing (check);
    testStep (check);
    testCopying (check);
    testSongs (check);
    testSelection (check);
    testMemory (check);
    std::printf ("%d fallos\n", check.numFailed);
    return check.numFailed == 0 ? 0 : 1;
}
} // namespace DmxTest
