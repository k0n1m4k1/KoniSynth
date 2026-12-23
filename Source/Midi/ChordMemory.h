// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, en el mismo punto, dentro de la misma unidad de compilación; usa las declaraciones previas
// de KoniSynth.cpp (JUCE). No es una cabecera independiente.
#pragma once

#include <bitset>

//==============================================================================
// Chord Memory (1.1.0): cada tecla toca un acorde guardado, transportado a su nota (la nota más grave del acorde = la tecla),
// como la memoria de acordes de los polifónicos de los 80 (Korg Polysix...). Para todos los motores; va tras el secuenciador
// (cada paso, un acorde) y, según chordIntoArp, antes del arpegiador (el acorde se arpegia; por defecto) o tras él (cada nota
// del arpegio, un acorde). Acordes de tabla (Chord Type) o aprendido (Learned: las
// teclas pulsadas al pulsar Learn, guardadas con el preset en la propiedad "chordLearned"). Inversion sube una octava las
// notas más graves del acorde (1 = primera inversión...); Octave lo transporta en octavas.
// Notas compartidas por dos teclas: cuenta por nota de salida; su note-off sale cuando la suelta la última tecla que la usa.
// Una tecla recuerda las notas que disparó: apagar Chord Memory o cambiar el acorde con teclas pulsadas no deja notas colgadas.
// Sin asignaciones en el audio (tablas fijas y buffer reservado).
struct ChordMemory
{
    static constexpr int maxNotes = 8;

    // Intervalos de cada opción de Chord Type (mismo orden que el parámetro; la 0, Learned, es el aprendido)
    static const std::vector<std::vector<int>>& types()
    {
        static const std::vector<std::vector<int>> t {
            {},                 // Learned
            { 0, 12 },          // Octave
            { 0, 7 },           // Fifth
            { 0, 4, 7 },        // Major
            { 0, 3, 7 },        // Minor
            { 0, 2, 7 },        // Sus2
            { 0, 5, 7 },        // Sus4
            { 0, 3, 6 },        // Dim
            { 0, 4, 8 },        // Aug
            { 0, 4, 7, 10 },    // 7
            { 0, 4, 7, 11 },    // Maj7
            { 0, 3, 7, 10 },    // m7
            { 0, 3, 6, 10 },    // m7b5
            { 0, 3, 6, 9 },     // Dim7
            { 0, 4, 7, 10, 14 },// 9
            { 0, 4, 7, 11, 14 },// Maj9
            { 0, 3, 7, 10, 14 } // m9
        };
        return t;
    }

    void prepare() { out.ensureSize (4096); }

    // Acorde aprendido: intervalos (0..47) empaquetados para el audio, 6 bits cada uno + número de notas en los 4 bits altos
    void setLearned (const std::vector<int>& intervals)
    {
        juce::uint64 p = 0;
        const auto n = juce::jmin ((int) intervals.size(), maxNotes);
        for (int i = 0; i < n; ++i)
            p |= (juce::uint64) juce::jlimit (0, 47, intervals[(size_t) i]) << (6 * i);
        p |= (juce::uint64) n << 60;
        learnedPacked.store (p, std::memory_order_relaxed);
    }
    // Texto de la propiedad "chordLearned" ("0,3,7,10") a intervalos, ordenados y relativos a la nota más grave
    static std::vector<int> parse (const juce::String& text)
    {
        std::vector<int> v;
        for (const auto& s : juce::StringArray::fromTokens (text, ",", ""))
            if (s.trim().isNotEmpty() && (int) v.size() < maxNotes)
                v.push_back (s.trim().getIntValue());
        std::sort (v.begin(), v.end());
        v.erase (std::unique (v.begin(), v.end()), v.end());
        if (! v.empty())
            for (auto& x : v) x -= v.front();
        return v;
    }

    // Teclas pulsadas en la entrada (antes del secuenciador y del arpegiador), para Learn desde la interfaz
    void trackInput (const juce::MidiBuffer& midi)
    {
        for (const auto m : midi)
        {
            const auto msg = m.getMessage();
            if (msg.isNoteOn()) inputHeld.set ((size_t) msg.getNoteNumber());
            else if (msg.isNoteOff()) inputHeld.reset ((size_t) msg.getNoteNumber());
            else if (msg.isAllNotesOff() || msg.isAllSoundOff()) inputHeld.reset();
        }
        juce::uint64 lo = 0, hi = 0;
        for (int k = 0; k < 64; ++k)
        {
            if (inputHeld[(size_t) k]) lo |= 1ull << k;
            if (inputHeld[(size_t) (k + 64)]) hi |= 1ull << k;
        }
        heldLo.store (lo, std::memory_order_relaxed);
        heldHi.store (hi, std::memory_order_relaxed);
    }
    // Teclas pulsadas ahora (hilo de mensajes): el acorde que aprendería Learn
    std::vector<int> heldNotes() const
    {
        std::vector<int> v;
        const auto lo = heldLo.load (std::memory_order_relaxed), hi = heldHi.load (std::memory_order_relaxed);
        for (int k = 0; k < 128; ++k)
            if (((k < 64 ? lo : hi) >> (k & 63)) & 1ull)
                v.push_back (k);
        return v;
    }

    void process (juce::MidiBuffer& midi, bool on, int type, int inversion, int octave)
    {
        if (! on && ! anyMapped)
            return;
        out.clear();
        int intervals[maxNotes] {};
        auto count = chordFor (type, intervals);
        for (const auto m : midi)
        {
            const auto msg = m.getMessage();
            const auto key = msg.getNoteNumber();
            if (msg.isNoteOn() && on && count > 0)
            {
                release (key, msg.getChannel(), m.samplePosition); // la misma tecla otra vez: suelta su acorde anterior
                auto& map = mapped[(size_t) key];
                map.count = 0;
                map.channel = msg.getChannel();
                for (int i = 0; i < count; ++i)
                {
                    // Inversion: las 'inversion' notas más graves, una octava arriba (con más inversiones que notas, otra vuelta)
                    const auto up = i < inversion % juce::jmax (1, count) ? 12 : 0;
                    const auto lift = 12 * (inversion / juce::jmax (1, count));
                    const auto note = key + 12 * octave + intervals[i] + up + lift;
                    if (note < 0 || note > 127) continue;
                    auto dup = false;
                    for (int j = 0; j < map.count; ++j) dup = dup || map.notes[j] == note;
                    if (dup) continue;
                    map.notes[map.count++] = (juce::uint8) note;
                    ++refs[(size_t) note];
                    out.addEvent (juce::MidiMessage::noteOn (msg.getChannel(), note, msg.getVelocity()), m.samplePosition);
                }
                anyMapped = true;
            }
            else if (msg.isNoteOff() && mapped[(size_t) key].count > 0)
                release (key, msg.getChannel(), m.samplePosition);
            else
            {
                if (msg.isAllNotesOff() || msg.isAllSoundOff())
                    clear();
                out.addEvent (msg, m.samplePosition);
            }
        }
        midi.swapWith (out);
    }

    // Suelta todas las notas que suenan por Chord Memory (note-off en dest, muestra 0, en el canal de su tecla) y olvida las
    // teclas: al cambiar el orden con el arpegiador (chordIntoArp) las teclas cambian de origen y su note-off ya no llegaría
    void releaseAll (juce::MidiBuffer& dest)
    {
        for (auto& map : mapped)
            for (int j = 0; j < map.count; ++j)
                if (const auto note = (size_t) map.notes[j]; refs[note] > 0 && --refs[note] == 0)
                    dest.addEvent (juce::MidiMessage::noteOff (map.channel, (int) note), 0);
        clear();
    }

    void clear()
    {
        for (auto& m : mapped) m.count = 0;
        refs.fill (0);
        anyMapped = false;
    }

private:
    int chordFor (int type, int* intervals) const
    {
        const auto& t = types();
        if (type <= 0 || type >= (int) t.size())
        {
            const auto p = learnedPacked.load (std::memory_order_relaxed);
            const auto n = (int) (p >> 60);
            for (int i = 0; i < n && i < maxNotes; ++i)
                intervals[i] = (int) ((p >> (6 * i)) & 63);
            return juce::jmin (n, maxNotes);
        }
        const auto& v = t[(size_t) type];
        for (size_t i = 0; i < v.size(); ++i)
            intervals[i] = v[i];
        return (int) v.size();
    }

    void release (int key, int channel, int pos)
    {
        auto& map = mapped[(size_t) key];
        for (int j = 0; j < map.count; ++j)
        {
            const auto note = (size_t) map.notes[j];
            if (refs[note] > 0 && --refs[note] == 0)
                out.addEvent (juce::MidiMessage::noteOff (channel, (int) note), pos);
        }
        map.count = 0;
    }

    struct Map { std::array<juce::uint8, maxNotes> notes {}; int count = 0; int channel = 1; };
    std::array<Map, 128> mapped {};
    std::array<int, 128> refs {};
    bool anyMapped = false;
    std::bitset<128> inputHeld;
    std::atomic<juce::uint64> learnedPacked { 0 }, heldLo { 0 }, heldHi { 0 };
    juce::MidiBuffer out;
};
