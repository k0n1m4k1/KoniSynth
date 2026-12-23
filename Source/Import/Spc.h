// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (JUCE ya incluido). No es una cabecera independiente.
#pragma once

//==============================================================================
// SPC: instantánea del APU de la SNES (formato "SNES-SPC700 Sound File Data v0.30"): cabecera de 256 bytes (título del juego
// en 4Eh, ID666), 64 KB de RAM del SPC700 en 100h y los 128 registros del S-DSP en 10100h. Los samples están en la RAM
// como BRR; el directorio está en DIR·100h (registro DIR = 5Dh), 4 bytes por entrada: inicio y punto de bucle (fullsnes
// "SNES APU DSP BRR Directory"). Aquí se listan las entradas que son cadenas BRR válidas.
struct SpcFile
{
    struct Sample
    {
        int index = 0, start = 0, loop = 0, blocks = 0, loopBlock = -1;
        int voice = -1; // voz (0-7) que lo tenía asignado (registro SRCN) en la instantánea, -1 si ninguna
        std::vector<int> aliases; // otras entradas del directorio con el mismo inicio y bucle (el juego puede usar cualquiera)

        bool hasIndex (int i) const { return index == i || std::find (aliases.begin(), aliases.end(), i) != aliases.end(); }
    };

    juce::MemoryBlock data;
    juce::String game, song;
    std::vector<Sample> samples;

    static constexpr size_t kRam = 0x100, kDsp = 0x10100, kMinSize = 0x10180;

    const uint8_t* ram() const { return static_cast<const uint8_t*> (data.getData()) + kRam; }

    static std::unique_ptr<SpcFile> load (const juce::File& file, juce::String& error)
    {
        auto spc = std::make_unique<SpcFile>();
        if (! file.loadFileAsData (spc->data) || spc->data.getSize() < kMinSize
            || ! juce::String::fromUTF8 (static_cast<const char*> (spc->data.getData()), 27).startsWith ("SNES-SPC700 Sound File Data"))
        {
            error = "Not an SPC file (SNES-SPC700 Sound File Data): " + file.getFileName();
            return nullptr;
        }
        const auto* bytes = static_cast<const uint8_t*> (spc->data.getData());
        // Campo de texto de longitud fija hasta el primer NUL (antes se cortaba con upToFirstOccurrenceOf (charToString (0)):
        // es la cadena vacía, que aparece en la posición 0, y los títulos salían vacíos)
        const auto text = [bytes] (size_t at, int len)
        {
            int n = 0;
            while (n < len && bytes[at + (size_t) n] != 0) ++n;
            return juce::String::fromUTF8 (reinterpret_cast<const char*> (bytes + at), n).trim();
        };
        if (bytes[0x23] == 26) // con etiqueta ID666
        {
            spc->song = text (0x2e, 32);
            spc->game = text (0x4e, 32);
        }
        const auto* dsp = bytes + kDsp;
        const auto dir = (size_t) dsp[0x5d] << 8;
        const auto* ram = spc->ram();
        const auto voiceOf = [dsp] (int srcn) { for (int v = 0; v < 8; ++v) if (dsp[v * 0x10 + 4] == srcn) return v; return -1; };
        for (int i = 0; i < 256; ++i)
        {
            const auto entry = dir + (size_t) i * 4;
            if (entry + 4 > 0x10000)
                break;
            const auto start = (int) (ram[entry] | (ram[entry + 1] << 8));
            const auto loop = (int) (ram[entry + 2] | (ram[entry + 3] << 8));
            if (start < 0x200) // páginas 0 y 1: registros y pila, nunca samples
                continue;
            const auto blocks = Brr::chainLength (ram + start, 0x10000 - (size_t) start, true);
            if (blocks == 0)
                continue;
            // Misma entrada (inicio y bucle) con otro índice: se lista una vez y el índice queda como alias. Con otro bucle
            // suena distinto en el chip (el bucle sale del directorio), así que es un sample aparte
            const auto same = std::find_if (spc->samples.begin(), spc->samples.end(),
                                            [start, loop] (const Sample& s) { return s.start == start && s.loop == loop; });
            if (same != spc->samples.end())
            {
                same->aliases.push_back (i);
                if (same->voice < 0)
                    same->voice = voiceOf (i);
                continue;
            }
            Sample s;
            s.index = i;
            s.start = start;
            s.loop = loop;
            s.blocks = blocks;
            const auto endHeader = ram[start + (blocks - 1) * 9];
            if ((endHeader & 2) && loop >= start && (loop - start) % 9 == 0 && (loop - start) / 9 < blocks)
                s.loopBlock = (loop - start) / 9;
            s.voice = voiceOf (i);
            spc->samples.push_back (s);
        }
        if (spc->samples.empty())
        {
            error = "No BRR samples found in " + file.getFileName();
            return nullptr;
        }
        return spc;
    }

    static juce::String describe (const Sample& s)
    {
        return "Sample " + juce::String::toHexString (s.index).paddedLeft ('0', 2).toUpperCase() + "  ("
               + juce::String (s.blocks * 16 / 32.0, 0) + " ms" + (s.loopBlock >= 0 ? ", loop" : "")
               + (s.voice >= 0 ? ", voice " + juce::String (s.voice) : "") + ")";
    }
};
