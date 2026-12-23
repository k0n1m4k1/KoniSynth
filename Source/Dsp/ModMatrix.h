// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación; usa las declaraciones previas de
// KoniSynth.cpp (JUCE, Params). No es una cabecera independiente.
#pragma once

//==============================================================================
// Matriz de modulación polifónica del motor Synth: 8 ranuras fuente -> destino × cantidad (±100 %), por voz.
// Las fuentes son las que ya calcula la voz (sin avanzar nada dos veces): LFO 1 y 2 (±1), envolventes de filtro y de amplitud
// (0..1), velocidad (0..1), seguimiento de teclado (±1 = ±5 octavas desde C4), rueda (0..1), aftertouch (máximo de poly y
// canal, 0..1), timbre MPE (CC74 del canal de la nota, 0..1), aleatorio por nota (±1, fijo desde el note-on y sembrado:
// Dsp/RandomClock.h), pitch bend (±1), Osc 2 y Osc 3 (±1, su forma de onda a frecuencia de audio, independiente de su nivel
// en el mezclador, como el Osc 3 del Minimoog con su interruptor de modulación; 1.1.0) y ruido (±1, el generador de Noise con su
// color, a frecuencia de audio; 1.0.1).
// Cada destino suma la contribución de todas las ranuras que lo apuntan; el alcance a cantidad 100 % y fuente 1 está en
// destinationRange. Las ranuras vacías (fuente o destino None, o cantidad 0) no cuestan nada.
namespace ModMatrix
{
constexpr int numSlots = 8;

// Los presets guardan el índice. Fuentes de audio en el orden del mezclador (Osc 2, Osc 3, Noise): Osc 2 y Osc 3 entran
// delante de Noise en la 1.1.0 (formato de preset 15, marca de proyecto oscModSources; PresetManager::modSourceFromFormat14)
enum Source { srcNone = 0, srcLfo1, srcLfo2, srcFilterEnv, srcAmpEnv, srcVelocity, srcKeyTrack, srcModWheel, srcAftertouch,
              srcTimbre, srcRandom, srcPitchBend,
              srcOsc2, srcOsc3, // 1.1.0
              srcNoise,         // 1.0.1
              numSources };

// Destinos en su orden lógico (1.1.0, formato de preset 16, marca de proyecto osc1PitchDest): tono (la voz, Osc 1, 2 y 3),
// filtro, pulso, niveles del mezclador (Osc 1, 2, 3, ruido), salida (volumen, paneo), oscilador complejo y posiciones WT.
// Osc 1 Pitch (1.1.0): solo Osc 1, sin arrastrar a Osc 2 y Osc 3 (el Poly-Mod del Prophet-5 / PRO-800: Osc 2 o la
// envolvente de filtro -> Osc 1). Los índices anteriores se remapean (PresetManager::modDestinationFromFormat15)
// AM Depth, Symmetry y Timbre Mod (1.1.1, formato 26, marca de proyecto complexDests): tras Timbre, en el orden del panel del
// oscilador complejo; las posiciones WT suben tres (PresetManager::modDestinationFromFormat25)
enum Destination { dstNone = 0, dstPitch, dstOsc1Pitch, dstOsc2Pitch, dstOsc3Pitch, dstCutoff, dstResonance, dstDrive,
                   dstPulseWidth, dstOsc1Level, dstOsc2Level, dstOsc3Level, dstNoiseLevel, dstVolume, dstPan, dstFmIndex,
                   dstTimbre, dstAmDepth, dstSymmetry, dstTimbreMod, dstWtPosition, dstOsc2WtPosition, dstOsc3WtPosition,
                   numDestinations };

inline const juce::StringArray& sourceNames()
{
    static const juce::StringArray n { "None", "LFO 1", "LFO 2", "Filter Env", "Amp Env", "Velocity", "Key Track", "Mod Wheel",
                                       "Aftertouch", "MPE Timbre", "Random", "Pitch Bend", "Osc 2", "Osc 3", "Noise" };
    return n;
}

inline const juce::StringArray& destinationNames()
{
    static const juce::StringArray n { "None", "Pitch", "Osc 1 Pitch", "Osc 2 Pitch", "Osc 3 Pitch", "Cutoff", "Resonance", "Drive",
                                       "Pulse Width", "Osc 1 Level", "Osc 2 Level", "Osc 3 Level", "Noise Level", "Volume", "Pan",
                                       "FM Index", "Timbre", "AM Depth", "Symmetry", "Timbre Mod", "WT Position", "Osc 2 WT Position", "Osc 3 WT Position" };
    return n;
}

// Alcance de cada destino a cantidad 100 % y fuente 1 (unidad del destino; ver applyTo en la voz)
inline float destinationRange (int d)
{
    switch (d)
    {
        case dstPitch: case dstOsc1Pitch: case dstOsc2Pitch: case dstOsc3Pitch: return 24.0f; // semitonos
        case dstCutoff:                   return 5.0f;  // octavas
        case dstResonance:                return 4.4f;  // k del ladder (rango completo de Reso)
        case dstPulseWidth:               return 0.45f; // ancho de pulso
        case dstFmIndex:                  return 5.0f;  // índice de FM
        default:                          return 1.0f;  // niveles, volumen (relativo), pan, drive, timbre, AM, simetría, posición
    }
}

struct Slot { int source = srcNone, destination = dstNone; float amount = 0.0f; };

// Ranuras activas del bloque y qué fuentes hacen falta (para calcular un LFO apagado solo si alguna ranura lo usa)
struct Block
{
    std::array<Slot, numSlots> slots {};
    int count = 0;
    std::array<bool, numSources> uses {};
    std::array<bool, numDestinations> targets {};

    template <typename Params>
    void load (const Params& p)
    {
        count = 0;
        uses.fill (false);
        targets.fill (false);
        for (int i = 0; i < numSlots; ++i)
        {
            Slot s { (int) p.mtxSrc[(size_t) i]->load(), (int) p.mtxDst[(size_t) i]->load(), p.mtxAmt[(size_t) i]->load() };
            if (s.source <= srcNone || s.source >= numSources || s.destination <= dstNone || s.destination >= numDestinations
                || std::abs (s.amount) < 1.0e-5f)
                continue;
            slots[(size_t) count++] = s;
            uses[(size_t) s.source] = true;
            targets[(size_t) s.destination] = true;
        }
    }

    bool active() const { return count > 0; }

    // src: valores de las fuentes; out: suma por destino ya escalada a su unidad
    void compute (const std::array<float, numSources>& src, std::array<float, numDestinations>& out) const
    {
        out.fill (0.0f);
        for (int i = 0; i < count; ++i)
        {
            const auto& s = slots[(size_t) i];
            out[(size_t) s.destination] += s.amount * src[(size_t) s.source] * destinationRange (s.destination);
        }
    }
};
} // namespace ModMatrix
