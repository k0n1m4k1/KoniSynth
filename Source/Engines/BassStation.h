// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Motor del Novation Bass Station Rack. Se incluye desde KoniSynth.cpp y desde Bench/BassStationTest.h. Solo necesita
// JUCE: lo demás lo incluye él.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>

#include "../Dsp/OnePole.h"
#include "../Dsp/RandomClock.h"
#include "../Dsp/VoiceSaturator.h"

//==============================================================================
// Novation Bass Station Rack (1994): monofónico de voz analógica gobernado por un microcontrolador MN1880.
//
//   mandos -> programa de 34 bytes -> placa de control (ticks de 4 ms) -> ControlFrame -> voz analógica
//
// La frontera es la del aparato. La voz solo recibe lo que sale de la placa digital: los ocho canales del DAC de 12
// bits, los dos niveles de 8 bits, los conmutadores, el potenciómetro MIX y los flancos que reinician las rampas. Por
// eso la placa es sustituible (ControlBoard): LawBoard calcula las leyes del firmware, y otra clase podría ejecutar el
// firmware original sin tocar la voz.
//
// Fuentes:
//  - Placa: leyes leídas en el firmware v1.5 (en los comentarios, su dirección en la ROM) y escritas de nuevo en
//    aritmética entera. Comprobadas bit a bit con sus rutinas en 300 programas de 400 ticks. Las curvas del panel no
//    son las tablas de la ROM: son tramos rectos propios que se apartan de ellas 2 unidades de 255 como mucho.
//  - Voz: esquema del circuito y valores ajustados por el proyecto Lemus (machines/bsrack, revisión b7b8e5d, AGPL-3.0:
//    docs/circuit.md y core/voice.*). Son datos; el código y la forma de resolver el circuito son propios.
// El detalle, en User/Bass Station/HARDWARE.md. Marcas: [V] leído en el firmware o en el esquema, [C] calculado, [M]
// medido en grabaciones, [E] estimado.
namespace BassStation
{
//==============================================================================
// Programa: los 34 bytes que el Rack guarda y envía por SysEx [V: 0C00h, 7337h]
enum ProgramByte
{
    bytePortamento, byteDetune, byteSemitone, byteMix, byteEnvPitch1, byteLfoPitch1, byteWidth1, byteLfoSpeed,
    byteLfoDelay, byteCutoff, byteResonance, byteFilterLfo,
    byteEnvelope1,                      // cinco seguidos: ataque, caída, sostenido, relajación y velocidad
    byteEnvelope2 = byteEnvelope1 + 5,  // ídem
    byteEnvPitch2 = byteEnvelope2 + 5,
    byteLfoPitch2, byteWidth2, byteFilterEnv,
    byteWheel,           // nibble alto, filtro; bajo, tono
    byteTouchPitch,      // en este y en los dos siguientes: nibble alto, presión de canal; bajo, breath (CC 2)
    byteTouchFilter,
    byteTouchBias,
    byteBend, byteLfoClock, byteSwitches1, byteSwitches2,
    numProgramBytes
};

using Program = std::array<juce::uint8, numProgramBytes>;

// Los índices de estas listas son los códigos que guarda el programa [V: 65A9h-6785h]
enum class LfoShape { random, triangle, saw };
enum class PulseSource { lfo, manual, envelope2 };
enum class Triggering { multi, single, autoglide };

// Pulsos de reloj MIDI (24 por negra) de un ciclo del LFO; el 0 lo deja libre [V: manual y 5825h]
constexpr std::array<int, 16> lfoClocks { 0, 2, 3, 4, 6, 8, 9, 12, 16, 18, 24, 32, 36, 48, 72, 96 };

struct EnvelopeKnobs
{
    float attack = 0.0f;
    float decay = 5.0f;
    float sustain = 10.0f;
    float release = 2.0f;
    float velocity = 0.0f;
};

struct OscillatorKnobs
{
    bool isPulse = false;
    float envelopeDepth = 0.0f;  // -5 a 5, ENV 2 al tono
    float lfoDepth = 0.0f;       // -5 a 5
    float pulseWidth = -5.0f;    // -5 a 5: ancho en manual, profundidad con LFO o ENV 2
    PulseSource pulseSource = PulseSource::manual;
};

// Mandos en las unidades del panel: de 0 a 10 los de un sentido y de -5 a 5 los de dos
struct Controls
{
    float portamento = 0.0f;
    float mix = 3.1f;            // 0, entrada externa; 3,1, oscilador 1; 10, oscilador 2
    float detune = 0.0f;
    int semitone = 0;            // 0 a 12, oscilador 2
    int range = 1;               // oscilador 2: 16', 8', 4' y 2'
    bool isSynced = false;
    std::array<OscillatorKnobs, 2> oscillators;

    float lfoSpeed = 5.0f;
    float lfoDelay = 0.0f;
    LfoShape lfoShape = LfoShape::triangle;
    int lfoClock = 0;            // índice en lfoClocks

    float cutoff = 10.0f;
    float resonance = 0.0f;
    float filterLfoDepth = 0.0f;       // -5 a 5. Las dos modulaciones actúan a la vez: el conmutador del panel solo
    float filterEnvelopeDepth = 0.0f;  // elige cuál de las dos mueve el mando MOD DEPTH [V: 6DE9h]
    bool editsFilterEnvelope = true;   // ese conmutador. No suena; se guarda en el programa
    bool is12dB = false;

    std::array<EnvelopeKnobs, 2> envelopes;
    Triggering triggering = Triggering::multi;

    int bendRange = 2;           // 0 a 12 semitonos
    int wheelPitch = 5;          // 0 a 15
    int wheelFilter = 0;
    int touchPitch = 0;          // -7 a 7
    int breathPitch = 0;
    int touchFilter = 0;
    int breathFilter = 0;
    int touchBias = 0;           // 0 a 15
    int breathBias = 0;
};

//==============================================================================
// Curvas por tramos rectos
struct Knot
{
    double x;
    double y;
};

template <size_t numKnots>
double interpolate (const std::array<Knot, numKnots>& knots, double x)
{
    for (size_t i = 1; i < numKnots; ++i)
    {
        const auto& left = knots[i - 1];
        const auto& right = knots[i];
        if (x <= right.x)
            return left.y + (right.y - left.y) * (x - left.x) / (right.x - left.x);
    }
    return knots.back().y;
}

template <size_t numKnots>
double interpolateInverse (const std::array<Knot, numKnots>& knots, double y)
{
    for (size_t i = 1; i < numKnots; ++i)
    {
        const auto& left = knots[i - 1];
        const auto& right = knots[i];
        if (y <= right.y && right.y > left.y)
            return left.x + (right.x - left.x) * (y - left.y) / (right.y - left.y);
    }
    return knots.back().x;
}

inline int roundToByte (double value)
{
    return juce::jlimit (0, 255, (int) std::floor (value + 0.5));
}

// SUSTAIN de la envolvente 1 (0900h). El programa guarda el valor ya curvado, y solo el de la 1: el de la 2 es recto
// [V: 6F4Bh]
constexpr std::array<Knot, 9> sustainKnots {{
    { 0, 0 }, { 3, 0 }, { 6, 28 }, { 16, 65 }, { 32, 104 }, { 54, 138 }, { 89, 169 }, { 119, 187 }, { 255, 255 },
}};

//==============================================================================
// De los mandos al programa y vuelta
//
// Los potenciómetros recorren 03h-FCh: es lo que ocupan los 40 programas de fábrica [V]. Importa porque en los topes de
// 8 bits, adonde no llegan, el firmware desborda: con 00-02 el LFO deja de mover el tono, y con 00 y 01 el ancho de
// pulso da la vuelta.
constexpr double potLowest = 3.0;
constexpr double potSpan = 249.0;

inline double potFromKnob (double knob)
{
    return potLowest + potSpan * juce::jlimit (0.0, 10.0, knob) / 10.0;
}

inline float knobFromPot (double pot)
{
    return (float) juce::jlimit (0.0, 10.0, (pot - potLowest) * 10.0 / potSpan);
}

// El medio redondea hacia abajo para que el centro sea 7Fh: en 80h justo, el firmware toma la profundidad de pulso por
// máxima en vez de por nula [V: 6ABCh]
inline juce::uint8 potByte (double pot)
{
    return (juce::uint8) juce::jlimit (0.0, 255.0, std::ceil (pot - 0.5));
}

inline juce::uint8 byteFromKnob (float knob)          { return potByte (potFromKnob (knob)); }
inline juce::uint8 byteFromBipolarKnob (float knob)   { return potByte (potFromKnob (knob + 5.0)); }
inline float bipolarKnobFromByte (juce::uint8 byte)   { return knobFromPot (byte) - 5.0f; }

inline juce::uint8 joinNibbles (int high, int low)
{
    return (juce::uint8) ((high & 15) << 4 | (low & 15));
}

inline int signedNibble (int nibble)
{
    const auto value = nibble & 15;
    return value > 7 ? value - 16 : value;
}

inline void writeEnvelope (Program& program, int first, const EnvelopeKnobs& knobs, bool hasSustainCurve)
{
    const auto sustainPot = potFromKnob (knobs.sustain);
    const auto sustain = hasSustainCurve ? (juce::uint8) roundToByte (interpolate (sustainKnots, sustainPot))
                                         : potByte (sustainPot);
    program[(size_t) first] = byteFromKnob (knobs.attack);
    program[(size_t) first + 1] = byteFromKnob (knobs.decay);
    program[(size_t) first + 2] = sustain;
    program[(size_t) first + 3] = byteFromKnob (knobs.release);
    program[(size_t) first + 4] = byteFromKnob (knobs.velocity);
}

inline EnvelopeKnobs readEnvelope (const Program& program, int first, bool hasSustainCurve)
{
    const auto sustain = (double) program[(size_t) first + 2];
    EnvelopeKnobs knobs;
    knobs.attack = knobFromPot (program[(size_t) first]);
    knobs.decay = knobFromPot (program[(size_t) first + 1]);
    knobs.sustain = knobFromPot (hasSustainCurve ? interpolateInverse (sustainKnots, sustain) : sustain);
    knobs.release = knobFromPot (program[(size_t) first + 3]);
    knobs.velocity = knobFromPot (program[(size_t) first + 4]);
    return knobs;
}

// En 12 dB el programa guarda el corte ya escalado, de 40h a C7h [V: 6D5Eh]
inline juce::uint8 cutoffByte (float knob, bool is12dB)
{
    const auto pot = (int) byteFromKnob (knob);
    return (juce::uint8) (is12dB ? 0x40 + (pot * 0x88 >> 8) : pot);
}

inline float cutoffKnob (juce::uint8 byte, bool is12dB)
{
    if (! is12dB)
        return knobFromPot (byte);
    const auto above = std::max (0, (int) byte - 0x40);
    return knobFromPot ((above * 256 + 0x87) / 0x88);
}

// RESONANCE se redondea a los topes a 3 y 4 unidades de ellos [V: 6D86h]
inline juce::uint8 resonanceByte (float knob)
{
    const auto pot = byteFromKnob (knob);
    if (pot <= 3)
        return 0;
    return pot >= 0xFB ? (juce::uint8) 0xFF : pot;
}

inline Program programFrom (const Controls& controls)
{
    const auto& first = controls.oscillators[0];
    const auto& second = controls.oscillators[1];
    Program program {};
    program[bytePortamento] = byteFromKnob (controls.portamento);
    program[byteDetune] = byteFromBipolarKnob (controls.detune);
    program[byteSemitone] = (juce::uint8) std::min (0xFC, juce::jlimit (0, 12, controls.semitone) * 21 + 10);
    program[byteMix] = byteFromKnob (controls.mix);
    program[byteEnvPitch1] = byteFromBipolarKnob (first.envelopeDepth);
    program[byteLfoPitch1] = byteFromBipolarKnob (first.lfoDepth);
    program[byteWidth1] = byteFromBipolarKnob (first.pulseWidth);
    program[byteLfoSpeed] = byteFromKnob (controls.lfoSpeed);
    program[byteLfoDelay] = byteFromKnob (controls.lfoDelay);
    program[byteCutoff] = cutoffByte (controls.cutoff, controls.is12dB);
    program[byteResonance] = resonanceByte (controls.resonance);
    program[byteFilterLfo] = byteFromBipolarKnob (controls.filterLfoDepth);
    writeEnvelope (program, byteEnvelope1, controls.envelopes[0], true);
    writeEnvelope (program, byteEnvelope2, controls.envelopes[1], false);
    program[byteEnvPitch2] = byteFromBipolarKnob (second.envelopeDepth);
    program[byteLfoPitch2] = byteFromBipolarKnob (second.lfoDepth);
    program[byteWidth2] = byteFromBipolarKnob (second.pulseWidth);
    program[byteFilterEnv] = byteFromBipolarKnob (controls.filterEnvelopeDepth);
    program[byteWheel] = joinNibbles (controls.wheelFilter, controls.wheelPitch);
    program[byteTouchPitch] = joinNibbles (controls.touchPitch, controls.breathPitch);
    program[byteTouchFilter] = joinNibbles (controls.touchFilter, controls.breathFilter);
    program[byteTouchBias] = joinNibbles (controls.touchBias, controls.breathBias);
    program[byteBend] = (juce::uint8) juce::jlimit (0, 12, controls.bendRange);
    const auto clockIndex = juce::jlimit (0, (int) lfoClocks.size() - 1, controls.lfoClock);
    program[byteLfoClock] = (juce::uint8) lfoClocks[(size_t) clockIndex];

    auto switches1 = (int) controls.lfoShape;
    switches1 |= controls.is12dB ? 0x04 : 0;
    switches1 |= controls.editsFilterEnvelope ? 0x08 : 0;
    switches1 |= second.isPulse ? 0 : 0x10;
    switches1 |= juce::jlimit (0, 3, controls.range) << 5;
    switches1 |= first.isPulse ? 0 : 0x80;
    program[byteSwitches1] = (juce::uint8) switches1;

    auto switches2 = (int) second.pulseSource;
    switches2 |= (int) first.pulseSource << 2;
    switches2 |= (int) controls.triggering << 4;
    switches2 |= controls.isSynced ? 0x40 : 0;
    program[byteSwitches2] = (juce::uint8) switches2;
    return program;
}

// Los códigos no usados de cada lista (3) se comportan en el firmware como el que se indica [V: 6546h, 797Eh, 6916h]
inline LfoShape shapeFromCode (int code)            { return code == 3 ? LfoShape::random : (LfoShape) code; }
inline PulseSource pulseSourceFromCode (int code)   { return code == 3 ? PulseSource::manual : (PulseSource) code; }
inline Triggering triggeringFromCode (int code)     { return code == 3 ? Triggering::single : (Triggering) code; }

inline int lfoClockIndex (int pulses)
{
    const auto found = std::find (lfoClocks.begin(), lfoClocks.end(), pulses);
    return found == lfoClocks.end() ? 0 : (int) std::distance (lfoClocks.begin(), found);
}

inline OscillatorKnobs readOscillator (juce::uint8 envelopeDepth, juce::uint8 lfoDepth, juce::uint8 width)
{
    OscillatorKnobs knobs;
    knobs.envelopeDepth = bipolarKnobFromByte (envelopeDepth);
    knobs.lfoDepth = bipolarKnobFromByte (lfoDepth);
    knobs.pulseWidth = bipolarKnobFromByte (width);
    return knobs;
}

// Un programa hecho con programFrom vuelve a los mismos bytes. Solo pierden algo los bytes que un potenciómetro no
// alcanza (00-02 y FD-FF), que se llevan al tope
inline Controls controlsFrom (const Program& program)
{
    const auto switches1 = (int) program[byteSwitches1];
    const auto switches2 = (int) program[byteSwitches2];
    Controls controls;
    controls.is12dB = (switches1 & 0x04) != 0;
    controls.portamento = knobFromPot (program[bytePortamento]);
    controls.detune = bipolarKnobFromByte (program[byteDetune]);
    controls.semitone = program[byteSemitone] / 21;
    controls.mix = knobFromPot (program[byteMix]);
    controls.range = switches1 >> 5 & 3;
    controls.isSynced = (switches2 & 0x40) != 0;

    auto& first = controls.oscillators[0];
    first = readOscillator (program[byteEnvPitch1], program[byteLfoPitch1], program[byteWidth1]);
    first.isPulse = (switches1 & 0x80) == 0;
    first.pulseSource = pulseSourceFromCode (switches2 >> 2 & 3);
    auto& second = controls.oscillators[1];
    second = readOscillator (program[byteEnvPitch2], program[byteLfoPitch2], program[byteWidth2]);
    second.isPulse = (switches1 & 0x10) == 0;
    second.pulseSource = pulseSourceFromCode (switches2 & 3);

    controls.lfoSpeed = knobFromPot (program[byteLfoSpeed]);
    controls.lfoDelay = knobFromPot (program[byteLfoDelay]);
    controls.lfoShape = shapeFromCode (switches1 & 3);
    controls.lfoClock = lfoClockIndex (program[byteLfoClock]);
    controls.cutoff = cutoffKnob (program[byteCutoff], controls.is12dB);
    controls.resonance = knobFromPot (program[byteResonance]);
    controls.filterLfoDepth = bipolarKnobFromByte (program[byteFilterLfo]);
    controls.filterEnvelopeDepth = bipolarKnobFromByte (program[byteFilterEnv]);
    controls.editsFilterEnvelope = (switches1 & 0x08) != 0;
    controls.envelopes[0] = readEnvelope (program, byteEnvelope1, true);
    controls.envelopes[1] = readEnvelope (program, byteEnvelope2, false);
    controls.triggering = triggeringFromCode (switches2 >> 4 & 3);
    controls.bendRange = std::min (12, (int) program[byteBend]);
    controls.wheelFilter = program[byteWheel] >> 4;
    controls.wheelPitch = program[byteWheel] & 15;
    controls.touchPitch = signedNibble (program[byteTouchPitch] >> 4);
    controls.breathPitch = signedNibble (program[byteTouchPitch]);
    controls.touchFilter = signedNibble (program[byteTouchFilter] >> 4);
    controls.breathFilter = signedNibble (program[byteTouchFilter]);
    controls.touchBias = program[byteTouchBias] >> 4;
    controls.breathBias = program[byteTouchBias] & 15;
    return controls;
}

//==============================================================================
// SysEx: F0 00 20 29 01 TT 22, los bytes en dos nibbles (primero el alto) y F7, sin suma de control [V: 74C6h].
// TT = 03, formato del Rack, 34 bytes. TT = 02, formato del teclado, 32 bytes.

// Conmutador del formato de teclado: un bit por posición, y si hay varios manda el último de la lista
template <size_t numPositions>
int choiceFromBits (int byte, const std::array<int, numPositions>& bits)
{
    auto choice = 0;
    for (size_t i = 0; i < numPositions; ++i)
        if ((byte >> bits[i] & 1) != 0)
            choice = (int) i;
    return choice;
}

// La conversión del propio Rack [V: 7629h], con sus pérdidas: no trae la sincronía, el ataque de ENV 2 es como poco 10h
// y MIX pasa al tramo sin entrada externa
inline Program programFromKeyboardFormat (const std::array<juce::uint8, 32>& voice)
{
    Program program {};
    std::copy (voice.begin(), voice.begin() + byteWheel, program.begin());
    const auto shapeAndFilter = (int) voice[26];
    const auto waves = (int) voice[27];
    const auto pulses = (int) voice[28];
    const auto triggers = (int) voice[31];

    auto switches1 = choiceFromBits<3> (shapeAndFilter, { 2, 0, 1 });
    switches1 |= (shapeAndFilter >> 3 & 1) << 2;
    switches1 |= (shapeAndFilter >> 4 & 1) << 3;
    switches1 |= (waves & 1) << 4;
    switches1 |= choiceFromBits<4> (waves, { 1, 2, 3, 5 }) << 5;
    switches1 |= (waves >> 4 & 1) << 7;
    program[byteSwitches1] = (juce::uint8) switches1;

    auto switches2 = choiceFromBits<3> (pulses, { 3, 1, 2 });
    switches2 |= choiceFromBits<3> (pulses, { 7, 5, 6 }) << 2;
    switches2 |= choiceFromBits<3> (triggers, { 5, 6, 7 }) << 4;
    program[byteSwitches2] = (juce::uint8) switches2;

    program[byteWheel] = voice[30];
    program[byteBend] = voice[29];
    program[byteMix] = (juce::uint8) (0x55 + (voice[byteMix] * 0xAB >> 8));
    program[byteEnvelope2] = std::max (voice[byteEnvelope2], (juce::uint8) 0x10);
    return program;
}

// Lee un mensaje completo, con o sin F0 y F7. Devuelve false, sin tocar el programa, si no es un sonido suelto
inline bool programFromSysEx (const juce::uint8* data, int size, Program& program)
{
    if (size > 0 && data[0] == 0xF0)
    {
        ++data;
        --size;
    }
    if (size > 0 && data[size - 1] == 0xF7)
        --size;

    constexpr std::array<juce::uint8, 4> header { 0x00, 0x20, 0x29, 0x01 };
    constexpr int headerSize = 6; // la cabecera y los dos bytes de tipo
    if (size < headerSize || ! std::equal (header.begin(), header.end(), data) || data[5] != 0x22)
        return false;
    const auto isRackFormat = data[4] == 0x03;
    const auto numBytes = isRackFormat ? (int) numProgramBytes : 32;
    if ((! isRackFormat && data[4] != 0x02) || size != headerSize + 2 * numBytes)
        return false;

    Program bytes {};
    for (int i = 0; i < numBytes; ++i)
    {
        const auto high = data[headerSize + 2 * i];
        const auto low = data[headerSize + 2 * i + 1];
        bytes[(size_t) i] = joinNibbles (high, low);
    }
    if (isRackFormat)
    {
        program = bytes;
        return true;
    }
    std::array<juce::uint8, 32> voice {};
    std::copy (bytes.begin(), bytes.begin() + 32, voice.begin());
    program = programFromKeyboardFormat (voice);
    return true;
}

constexpr int sysExSize = 7 + 2 * numProgramBytes + 1;

inline std::array<juce::uint8, sysExSize> sysExFrom (const Program& program)
{
    std::array<juce::uint8, sysExSize> message { 0xF0, 0x00, 0x20, 0x29, 0x01, 0x03, 0x22 };
    for (size_t i = 0; i < program.size(); ++i)
    {
        message[7 + 2 * i] = (juce::uint8) (program[i] >> 4);
        message[8 + 2 * i] = (juce::uint8) (program[i] & 15);
    }
    message.back() = 0xF7;
    return message;
}

//==============================================================================
// Frontera entre la placa digital y la voz analógica

// Canales del DAC, por el orden en que la placa los refresca: uno cada 0,5 ms [V: 7815h]
enum DacChannel
{
    dacCvOut, dacCutoff, dacPulse2, dacPulse1, dacRamp2, dacRamp1, dacResonance, dacAmplifier,
    numDacChannels
};

// Instantes, dentro de una muestra del host, en que se reinicia la rampa de un oscilador. De 0 a 1 sin llegar a 1: ese
// flanco es ya el 0 de la muestra siguiente, y aquí se perdería
struct ResetList
{
    static constexpr int capacity = 4;
    int count = 0;
    std::array<double, capacity> when {};

    void add (double instant)
    {
        if (count == capacity)
            return;
        when[(size_t) count] = instant;
        ++count;
    }
};

// Lo que hay en los cables durante una muestra del host
struct ControlFrame
{
    std::array<int, numDacChannels> dac {};  // códigos de 12 bits, mantenidos entre refrescos
    std::array<int, 2> level {};             // A_VOL y B_VOL: registros de 8 bits, fuera del DAC
    std::array<bool, 2> isPulse {};          // conmutadores de onda
    bool is12dB = false;                     // conmutador de salida del filtro
    bool isGateHigh = false;                 // GATE OUT
    double mixPot = 0.0;                     // el potenciómetro MIX, 0 a 1: su otra pista atenúa la entrada externa
    std::array<ResetList, 2> resets;         // flancos de OSCA_SYNC y OSCB_SYNC
};

// Lo que la placa recibe además del programa
struct BoardSettings
{
    int tuningSteps = 0;          // utilidad TUNING, en pasos de 1/32 de semitono: de -256 a 255 [V: 43C5h]
    double beatsPerMinute = 0.0;  // tempo para el LFO con reloj MIDI. 0, sin reloj
    // Semitonos de más, sin escalones: pad X/Y, panel táctil y microafinación. No está en el aparato; a 0 no cambia
    // nada
    double slide = 0.0;
};

// Placa de control. Nada de esto reserva memoria, bloquea ni hace E/S: se llama desde el hilo de audio, salvo prepare
class ControlBoard
{
public:
    virtual ~ControlBoard() = default;

    virtual void prepare (double sampleRate) = 0;
    virtual void reset (juce::uint64 seed) = 0;
    virtual void setProgram (const Program& program) = 0;
    virtual void setSettings (const BoardSettings& settings) = 0;

    virtual void noteOn (int note, int velocity) = 0;
    virtual void noteOff (int note, int releaseVelocity) = 0;
    virtual void allNotesOff() = 0;
    virtual void setPitchBend (int value) = 0;   // byte alto, 0 a 127
    virtual void setWheel (int value) = 0;       // en este y en los siguientes, 0 a 127
    virtual void setAftertouch (int value) = 0;
    virtual void setBreath (int value) = 0;
    virtual void setVolume (int value) = 0;      // CC 7
    virtual void restartLfoClock() = 0;          // mensaje Start del reloj MIDI

    // Avanza una muestra del host. La referencia vale hasta la llamada siguiente
    virtual const ControlFrame& nextFrame() = 0;

    // Para la interfaz
    virtual bool isLfoLedOn() const = 0;
    virtual float envelopeLevel (int which) const = 0;  // 0 a 1
};

//==============================================================================
// Curvas del firmware
struct FirmwareCurves
{
    std::array<int, 256> mixOne;
    std::array<int, 256> mixTwo;
    std::array<int, 256> resonanceLevel;
    std::array<int, 256> bipolar;
    std::array<int, 256> portamento;  // fracción de lo que falta que se quita en cada tick, en 1/65536
    std::array<int, 384> period;      // cuentas de 2 us de cada paso de 1/32 de semitono de la octava más grave
};

template <size_t numKnots>
void fillCurve (std::array<int, 256>& curve, const std::array<Knot, numKnots>& knots)
{
    for (size_t i = 0; i < curve.size(); ++i)
        curve[i] = roundToByte (interpolate (knots, (double) i));
}

inline FirmwareCurves makeFirmwareCurves()
{
    // Nudos ajustados a las curvas de 0500h, 0600h, 0700h y 0800h: 2 unidades de 255 de error máximo
    constexpr std::array<Knot, 16> mixOne {{
        { 0, 0 }, { 3, 0 }, { 8, 37 }, { 28, 127 }, { 46, 192 }, { 62, 233 }, { 76, 252 }, { 84, 255 }, { 91, 255 },
        { 112, 248 }, { 140, 223 }, { 168, 184 }, { 200, 125 }, { 247, 19 }, { 253, 0 }, { 255, 0 },
    }};
    constexpr std::array<Knot, 9> mixTwo {{
        { 0, 0 }, { 87, 0 }, { 99, 34 }, { 115, 71 }, { 146, 136 }, { 175, 189 }, { 204, 227 }, { 230, 249 },
        { 255, 255 },
    }};
    constexpr std::array<Knot, 3> resonanceLevel {{ { 0, 86 }, { 160, 129 }, { 255, 255 } }};
    constexpr std::array<Knot, 8> bipolar {{
        { 0, 0 }, { 2, 0 }, { 111, 125 }, { 119, 128 }, { 137, 128 }, { 145, 131 }, { 251, 255 }, { 255, 255 },
    }};
    // Portamento (0A00h y 0B00h), con un 1 % de error. La constante de tiempo va de 4 ms a 0,99 s
    constexpr std::array<Knot, 16> portamento {{
        { 1, 65081 }, { 2, 59988 }, { 6, 36176 }, { 9, 26785 }, { 13, 19578 }, { 18, 14419 }, { 24, 10772 },
        { 32, 7884 }, { 43, 5587 }, { 57, 3918 }, { 76, 2639 }, { 101, 1713 }, { 134, 1058 }, { 177, 616 },
        { 234, 328 }, { 255, 265 },
    }};

    FirmwareCurves curves;
    fillCurve (curves.mixOne, mixOne);
    fillCurve (curves.mixTwo, mixTwo);
    fillCurve (curves.resonanceLevel, resonanceLevel);
    fillCurve (curves.bipolar, bipolar);

    auto logarithms = portamento;
    for (auto& knot : logarithms)
        knot.y = std::log (knot.y);
    for (size_t i = 0; i < curves.portamento.size(); ++i)
        curves.portamento[i] = (int) std::floor (std::exp (interpolate (logarithms, (double) i)) + 0.5);

    // 61156 cuentas a 500 kHz son 8,176 Hz, la nota MIDI 0
    for (size_t step = 0; step < curves.period.size(); ++step)
        curves.period[step] = (int) std::floor (61156.0 * std::exp2 (-(double) step / 384.0) + 0.5);
    return curves;
}

// Se calculan la primera vez que se piden: desde prepare, fuera del hilo de audio
inline const FirmwareCurves& firmwareCurves()
{
    static const FirmwareCurves curves = makeFirmwareCurves();
    return curves;
}

// Tiempos de las envolventes y del retardo del LFO: 16 pasos por octava, con mantisa de 8 bits [V: 70B0h]
struct ExponentialStep
{
    int value = 0;
    bool wasShiftedRight = false;
};

inline ExponentialStep exponentialStep (int index)
{
    const auto mantissa = (int) std::floor (133.07 * std::exp2 ((index & 15) / 16.0) + 0.5);
    const auto shift = (index >> 4) - 7;
    ExponentialStep step;
    step.wasShiftedRight = shift < 0;
    step.value = shift < 0 ? mantissa >> -shift : mantissa << shift;
    return step;
}

//==============================================================================
// Leyes del firmware v1.5. Los números conservan la escala del original: 32 pasos por semitono, envolventes de 16 bits
// y sumas con el cero desplazado (0x100, 0x200, 0x1000 o 0x2000)
class FirmwareLaws
{
public:
    // Resultado de un tick, en palabras de 16 bits: el DAC usa las 12 de arriba
    struct Words
    {
        int cutoff = 0xFFFF;
        int resonance = 0xFFFF;
        int amplifier = 0xFFFF;
        std::array<int, 2> pulse { 0x8000, 0x8000 };
        std::array<int, 2> ramp { 0xFFFF, 0xFFFF };
        std::array<int, 2> period { 0xFFFF, 0xFFFF };
        std::array<int, 2> level { 0, 0 };
    };

    // El LFO, el azar y el triángulo del pulso corren siempre: la semilla elige por dónde van
    void reset (juce::uint64 seed)
    {
        const auto phases = KoniRandom::mix (seed);
        *this = FirmwareLaws();
        lfoPhase = (int) (phases & 0xFFFF);
        pulsePhase = (int) (phases >> 16 & 0xFFFF);
        randomValue = (int) (phases >> 32 & 0xFF);
        setProgram (program);
    }

    void setProgram (const Program& newProgram)
    {
        program = newProgram;
        is12dB = (program[byteSwitches1] & 0x04) != 0;
        triggering = triggeringFromCode (program[byteSwitches2] >> 4 & 3);
        updateMixer();
        updateResonance();
        updatePitchConstants();
        updateFilterDepths();
        updateEnvelopeSteps();
        updateLfoSteps();
        updateControllers();
    }

    void setTuning (int steps)                 { masterTune = 0x200 + juce::jlimit (-256, 255, steps); }
    void setSlide (int steps)                  { slide = steps; } // pasos de 1/32 de semitono
    void setTempo (double newBeatsPerMinute)   { beatsPerMinute = newBeatsPerMinute; }
    void restartLfoClock()                     { clockTicks = 1.0e9; }

    // Controladores, de 0 a 127
    void setPitchBend (int value)    { setController (bendValue, value); }
    void setWheel (int value)        { setController (wheelValue, value); }
    void setAftertouch (int value)   { setController (touchValue, value); }
    void setBreath (int value)       { setController (breathValue, value); }
    void setVolume (int value)       { volume = withTopBit (value); }

    // Devuelven true si la nota suena de inmediato, y hay que recalcular los códigos
    bool noteOn (int note, int velocity);
    bool noteOff (int note, int releaseVelocity);
    void allNotesOff();

    // Un tick de 4 ms, en el orden del bucle principal [V: 5448h]
    const Words& tick();

    bool isGateHigh() const                  { return isKeyed && ! isReleasing; }
    bool isLfoLedOn() const                  { return lfoLed; }
    int envelopeLevel (int which) const      { return envelopes[(size_t) which].level; }

private:
    enum class Stage { idle, attack, decay, sustain, release };

    struct Envelope
    {
        int level = 0;  // 0 a FFFFh
        Stage stage = Stage::idle;
        bool isAtTop = false;
        int attack = 0;
        int decay = 0;
        int sustain = 0;
        int release = 0;
    };

    // Lo que añaden la presión de canal o el breath
    struct Pressure
    {
        int pitch = 0x200;
        int filter = 0x2000;
        int gain = 0xFF;
    };

    static int withTopBit (int value)
    {
        const auto doubled = (value << 1) & 0xFF; // de 7 a 8 bits, con el bit bajo igual al alto [V: 5EFAh]
        return doubled + (doubled >> 7);
    }

    void setController (int& controller, int value)
    {
        controller = juce::jlimit (0, 127, value);
        updateControllers();
    }

    PulseSource pulseSource (int which) const
    {
        const auto switches = (int) program[byteSwitches2];
        return pulseSourceFromCode (which == 0 ? switches >> 2 & 3 : switches & 3);
    }

    int bipolar (int byte) const { return curves->bipolar[(size_t) program[(size_t) byte]] - 0x80; }

    void updateMixer();
    void updateResonance();
    void updatePitchConstants();
    void updateFilterDepths();
    void updateEnvelopeSteps();
    void updateLfoSteps();
    void updateControllers();
    Pressure pressureFrom (int value, int shift) const;

    void sound (int note, int velocity);
    void setVelocity (int velocity);
    void startGlide (int note);
    void advanceGlide();

    void advanceFirstEnvelope();
    void advanceSecondEnvelope();
    void applySecondEnvelope();
    static bool climb (Envelope& envelope);
    int pulseAroundCentre (int which, PulseSource source, int amount) const;

    void updateAmplifier();
    void updateCutoff();
    void updatePitch (int extra);
    static int rampWord (int octave, int step);
    int periodCounts (int octave, int step) const;

    bool isLfoClocked() const { return program[byteLfoClock] != 0 && beatsPerMinute > 0.0; }
    void advanceLfo();
    void startLfoCycle();
    void advanceClockedLfo();
    void shapeLfo();
    void advanceLfoFade();
    void applyLfo();
    void updatePulses();
    void advancePulseLfo();

    const FirmwareCurves* curves = &firmwareCurves();
    Program program {};
    Words words;

    // Constantes del programa
    bool is12dB = false;
    Triggering triggering = Triggering::multi;
    int resonanceStep = 0;
    int secondOscillatorSteps = 0x400;
    std::array<int, 2> lfoPitchDepth {};
    std::array<bool, 2> isLfoPitchUp { true, true };
    std::array<int, 2> envPitchDepth {};
    std::array<bool, 2> isEnvPitchUp {};
    int lfoFilterDepth = 0;
    bool isLfoFilterUp = false;
    int envFilterDepth = 0;
    bool isEnvFilterUp = false;
    int velocityTwo = 0;
    int lfoStep = 0;
    int fadeStep = 0;
    int delayStep = 0;

    // Notas: las ocho últimas pulsadas, la más reciente primero
    std::array<int, 8> held {};
    bool isOtherHeld = false;
    int currentNote = 24;
    bool isKeyed = false;
    bool isReleasing = false;
    int velocityGain = 0xFF;
    int velocityDrop = 0;

    // Portamento
    int glideNote = 48 * 32;
    int glideOffset = 0x1000;
    int glideLeft = 0;  // lo que falta, en 1/16 de paso
    bool isGlideUp = false;
    bool isGliding = false;

    std::array<Envelope, 2> envelopes;

    // Controladores
    int bendValue = 0x40;
    int wheelValue = 0;
    int touchValue = 0;
    int breathValue = 0;
    int volume = 0xFF;
    int masterTune = 0x200;
    int slide = 0;
    double beatsPerMinute = 0.0;
    int bend = 0x200;
    int wheelPitch = 0;
    int wheelFilter = 0;
    Pressure touch;
    Pressure breath;

    // LFO
    int lfoPhase = 0;
    bool isNewLfoCycle = false;
    bool lfoLed = false;
    int lfoValue = 0;
    int randomValue = 0;
    double clockTicks = 0.0;
    int delayCounter = 0;
    bool isDelayOver = false;
    int fade = 0;
    int pulsePhase = 0;
    bool isPulseRising = false;

    // Términos que se suman al tono, al filtro y a los pulsos
    std::array<int, 2> lfoPitch { 0x100, 0x100 };
    std::array<int, 2> envPitch { 0x200, 0x200 };
    int wheelPitchTerm = 0x100;
    int wheelFilterTerm = 0x2000;
    int lfoFilter = 0x2000;
    int envFilter = 0x2000;
    std::array<int, 2> envPulse { 0x80, 0x80 };
    std::array<int, 2> lfoPulse { 0x80, 0x80 };
    int scanPosition = 0;
};

//------------------------------------------------------------------------------
// Constantes del programa

// MIX por la compensación de resonancia: a tope, los osciladores bajan a un tercio [V: 6B99h]
inline void FirmwareLaws::updateMixer()
{
    const auto mix = (size_t) program[byteMix];
    const auto compensation = curves->resonanceLevel[(size_t) (255 - program[byteResonance])];
    words.level[0] = curves->mixOne[mix] * compensation / 255;
    words.level[1] = curves->mixTwo[mix] * compensation / 255;
}

// En 12 dB la resonancia parte de 40h, usa medio recorrido y sigue al corte [V: 6D6Fh y 6DA3h]
inline void FirmwareLaws::updateResonance()
{
    auto value = (int) program[byteResonance];
    resonanceStep = 0;
    if (is12dB)
    {
        const auto follow = ((program[byteCutoff] - 0x40) & 0xFF) * 0x97 >> 8;
        value = (0x40 + (value >> 1) + (follow >> 1)) & 0xFF;
        resonanceStep = value >> 5;
    }
    words.resonance = (0xFF - value) << 8;
}

inline void FirmwareLaws::updatePitchConstants()
{
    constexpr std::array<int, 4> rangeSteps { 0x080, 0x200, 0x380, 0x500 }; // 16', 8', 4' y 2' [V: 693Ah]
    const auto range = (size_t) (program[byteSwitches1] >> 5 & 3);
    const auto semitoneSteps = program[byteSemitone] / 21 * 32; // [V: 6BF9h]
    const auto detuneSteps = 0x200 + bipolar (byteDetune);      // de -4 a +4 semitonos [V: 6C18h]
    secondOscillatorSteps = rangeSteps[range] + semitoneSteps + detuneSteps;

    constexpr std::array<int, 2> lfoBytes { byteLfoPitch1, byteLfoPitch2 };
    constexpr std::array<int, 2> envelopeBytes { byteEnvPitch1, byteEnvPitch2 };
    for (size_t which = 0; which < 2; ++which)
    {
        // Con 00-02 el doble de 80h desborda y la profundidad queda en cero [V: 6C98h]
        const auto lfoDepth = bipolar (lfoBytes[which]);
        lfoPitchDepth[which] = (std::abs (lfoDepth) * 2) & 0xFF;
        isLfoPitchUp[which] = lfoDepth >= 0;

        const auto envelopeDepth = bipolar (envelopeBytes[which]); // [V: 6CEFh]
        envPitchDepth[which] = std::abs (envelopeDepth);
        if (envelopeDepth != 0)
            isEnvPitchUp[which] = envelopeDepth > 0;
    }
}

// Con profundidad cero el signo se queda como estaba [V: 6E00h y 6E42h]. La rueda usa el signo del LFO
inline void FirmwareLaws::updateFilterDepths()
{
    const auto lfoDepth = bipolar (byteFilterLfo);
    lfoFilterDepth = std::abs (lfoDepth) >> 1;
    if (lfoDepth != 0)
        isLfoFilterUp = lfoDepth > 0;

    if (is12dB)
    {
        envFilterDepth = program[byteFilterEnv] * 0x0C >> 8; // solo hacia arriba [V: 6E56h]
        isEnvFilterUp = true;
        return;
    }
    const auto envelopeDepth = bipolar (byteFilterEnv);
    envFilterDepth = std::abs (envelopeDepth) >> 2;
    if (envFilterDepth == 0x1F)
        envFilterDepth = 0x20;
    if (envelopeDepth != 0)
        isEnvFilterUp = envelopeDepth > 0;
}

// A fondo, el ataque tarda 6,1 s y la caída y la relajación 11,4 s [V: 6EF6h, 6FC5h, 7028h]
inline void FirmwareLaws::updateEnvelopeSteps()
{
    constexpr std::array<int, 2> firstBytes { byteEnvelope1, byteEnvelope2 };
    for (size_t which = 0; which < 2; ++which)
    {
        const auto first = (size_t) firstBytes[which];
        const auto attackPot = std::max (0, program[first] - 3);
        auto& envelope = envelopes[which];
        envelope.attack = exponentialStep (255 - (attackPot * 0xAE >> 8)).value;
        envelope.decay = exponentialStep (255 - (program[first + 1] * 0xBA >> 8)).value;
        envelope.sustain = program[first + 2] << 8;
        envelope.release = exponentialStep (255 - (program[first + 3] * 0xBA >> 8)).value;
    }
    if (program[byteEnvelope2 + 2] <= 3)
        envelopes[1].sustain = 0; // [V: 6F99h]
    velocityTwo = program[byteEnvelope2 + 4] * 0xDF >> 8;
}

// Velocidad: un tramo recto por cada valor del nibble alto [V: 7149h]
inline void FirmwareLaws::updateLfoSteps()
{
    constexpr std::array<int, 16> bases { 0,   16,   48,   96,   160,  240,  352,  512,
                                          752, 1120, 1648, 2448, 3600, 5216, 7824, 11536 };
    constexpr std::array<int, 16> slopes { 1, 2, 3, 4, 5, 7, 10, 15, 23, 33, 50, 72, 106, 158, 232, 255 };
    const auto speed = (int) program[byteLfoSpeed];
    const auto segment = (size_t) (speed >> 4);
    lfoStep = bases[segment] + slopes[segment] * (speed & 15);

    // Retardo y entrada gradual, uno tras otra y con el mismo mando [V: 707Bh]
    const auto step = exponentialStep (255 - ((program[byteLfoDelay] * 0xA8 >> 8) + 0x10));
    fadeStep = step.value;
    delayStep = step.value * 2 + (step.wasShiftedRight ? 1 : 0);
}

inline FirmwareLaws::Pressure FirmwareLaws::pressureFrom (int value, int shift) const
{
    const auto pitchAmount = signedNibble (program[byteTouchPitch] >> shift);
    const auto filterAmount = signedNibble (program[byteTouchFilter] >> shift);
    const auto bias = (program[byteTouchBias] >> shift & 15) * 17;
    const auto pitchMove = std::abs (pitchAmount) * value >> 1;

    Pressure pressure;
    pressure.pitch = pitchAmount >= 0 ? 0x200 + pitchMove : 0x200 - pitchMove; // 7 son 13,9 semitonos
    pressure.filter = 0x2000 + filterAmount * 8 * value;
    if (bias != 0)
        pressure.gain = ((withTopBit (value) * bias >> 8) - bias) & 0xFF;
    return pressure;
}

inline void FirmwareLaws::updateControllers()
{
    // PITCH BEND: solo el byte alto, en pasos de 1/32 de semitono [V: 7AC2h]
    const auto range = (int) program[byteBend];
    bend = 0x200;
    if (bendValue < 0x40)
        bend -= (0x40 - bendValue) * range >> 1;
    if (bendValue > 0x40)
        bend += (bendValue - 0x40 + 1) * range >> 1;

    wheelPitch = wheelValue * (program[byteWheel] & 15) / 16;  // [V: 7B20h]
    wheelFilter = wheelValue * (program[byteWheel] >> 4) / 32; // [V: 7B3Ah]
    touch = pressureFrom (touchValue, 4);                      // [V: 7C94h]
    breath = pressureFrom (breathValue, 0);                    // [V: 7C13h]
}

//------------------------------------------------------------------------------
// Notas. Prioridad de la última pulsada, con memoria para ocho [V: 58F3h]

inline bool FirmwareLaws::noteOn (int note, int velocity)
{
    if (note < 12 || note > 120) // [V: 5956h]
        return false;
    std::copy_backward (held.begin(), held.end() - 1, held.end());
    held[0] = note;
    isOtherHeld = held[1] != 0;
    sound (note, velocity);
    return true;
}

// Al soltar la nota que suena vuelve la anterior como si se pulsara ligada: repite las envolventes según TRIGGERING, y
// si el Note Off trae velocidad, la toma [V: 590Fh, 59DCh]
inline bool FirmwareLaws::noteOff (int note, int releaseVelocity)
{
    if (note == held[0])
    {
        std::copy (held.begin() + 1, held.end(), held.begin());
        held.back() = 0;
        isOtherHeld = held[0] != 0;
        if (isOtherHeld)
        {
            sound (held[0], releaseVelocity);
            return true;
        }
    }
    else
    {
        const auto found = std::find (held.begin() + 1, held.end(), note);
        if (found != held.end())
        {
            std::copy (found + 1, held.end(), found);
            held.back() = 0;
        }
        isOtherHeld = false;
    }
    if (note == currentNote)
    {
        isReleasing = true;
        isKeyed = false;
    }
    return false;
}

inline void FirmwareLaws::allNotesOff()
{
    held.fill (0);
    isOtherHeld = false;
    if (isKeyed)
        isReleasing = true;
    isKeyed = false;
}

inline void FirmwareLaws::sound (int note, int velocity)
{
    currentNote = note;
    if (velocity != 0)
        setVelocity (velocity);

    // AUTOGLIDE solo desliza las notas ligadas; en SINGLE y MULTI, el portamento actúa siempre [V: 5987h]
    const auto isAutoglide = triggering == Triggering::autoglide;
    const auto isLegato = isOtherHeld;
    if (program[bytePortamento] > 3 && (! isAutoglide || isLegato))
    {
        startGlide (note);
    }
    else
    {
        glideNote = note * 32;
        glideOffset = 0x1000;
        isGliding = false;
    }

    isReleasing = false;
    isKeyed = true;
    // ENV 1 se repite siempre, salvo en las notas ligadas de AUTOGLIDE. Sigue desde donde estaba, con un mínimo que se
    // salta el principio inaudible. Con ella vuelve a empezar el retardo del LFO [V: 59A8h-59CFh]
    if (! (isLegato && isAutoglide))
    {
        auto& first = envelopes[0];
        if (first.level >> 8 <= 0x18)
            first.level = 0x1800 | (first.level & 0xFF);
        first.stage = Stage::attack;
        delayCounter = 0;
        isDelayOver = false;
        fade = 0;
    }
    // ENV 2 empieza de cero, y ligada solo se repite en MULTI [V: 59D2h-59F1h]
    if (! isLegato || triggering == Triggering::multi)
    {
        envelopes[1].stage = Stage::attack;
        envelopes[1].level = 0;
    }
}

// VELOCITY baja la envolvente 1 hasta la mitad por ganancia, y la 2 por resta [V: 5E71h]
inline void FirmwareLaws::setVelocity (int velocity)
{
    const auto depth = (int) program[byteEnvelope1 + 4];
    const auto half = depth >> 1;
    velocityGain = 0xFF;
    if (depth != 0)
        velocityGain = ((withTopBit (velocity) * half >> 8) - half) & 0xFF;
    velocityDrop = (0x7F - velocity) * velocityTwo / 0x7F;
}

// El deslizamiento parte de donde esté el tono, aunque haya otro a medias [V: 5D1Ah]
inline void FirmwareLaws::startGlide (int note)
{
    glideOffset += glideNote - note * 32;
    if (glideOffset == 0x1000)
        return;
    glideNote = note * 32;
    isGlideUp = glideOffset >= 0x1000;
    glideLeft = std::abs (glideOffset - 0x1000) * 16;
    isGliding = true;
}

// Exponencial: cada tick quita la misma fracción de lo que falta, más un dieciseisavo de paso [V: 5D94h]
inline void FirmwareLaws::advanceGlide()
{
    if (! isGliding)
        return;
    const auto rate = curves->portamento[(size_t) (program[bytePortamento] > 3 ? program[bytePortamento] - 3 : 1)];
    const auto rateHigh = rate >> 8;
    const auto rateLow = rate & 0xFF;
    const auto leftHigh = glideLeft >> 8;
    const auto leftLow = glideLeft & 0xFF;
    glideLeft -= rateHigh * leftHigh + (rateLow * leftHigh >> 8) + (rateHigh * leftLow >> 8) + 1;
    glideLeft = std::max (0, glideLeft);

    const auto offset = glideLeft >> 4;
    glideOffset = isGlideUp ? 0x1000 + offset : 0x1000 - offset;
    if (offset == 0)
        isGliding = false;
}

//------------------------------------------------------------------------------
// Envolventes

inline const FirmwareLaws::Words& FirmwareLaws::tick()
{
    advanceFirstEnvelope();
    updateAmplifier();
    advanceSecondEnvelope();
    applySecondEnvelope();
    updateCutoff();
    advanceGlide();
    // El oscilador 1 suena un paso (3,1 cents) por encima del 2, menos un tick de cada 17. Es un descuido: la suma no
    // borra el acarreo que deja la lectura de los 17 potenciómetros [V: 5A4Fh, 6A41h]
    scanPosition = (scanPosition + 1) % 17;
    updatePitch (scanPosition == 0 ? 0 : 1);
    advanceLfo();
    advanceLfoFade();
    applyLfo();
    updatePulses();
    advancePulseLfo();
    return words;
}

// Un tick de ataque. Devuelve true cuando toca caer: la cresta dura un tick de más [V: 5F1Dh, 612Fh]
inline bool FirmwareLaws::climb (Envelope& envelope)
{
    const auto next = envelope.level + envelope.attack;
    if (next <= 0xFFFF)
    {
        envelope.level = next;
        return false;
    }
    if (! envelope.isAtTop)
    {
        envelope.level = 0xFFFF;
        envelope.isAtTop = true;
        return false;
    }
    envelope.isAtTop = false;
    envelope.stage = Stage::decay;
    return true;
}

// ENV 1: todos los tramos son rectos. El VCA es exponencial, así que en decibelios también lo son [V: 5F03h]
inline void FirmwareLaws::advanceFirstEnvelope()
{
    auto& envelope = envelopes[0];
    if (isReleasing)
    {
        envelope.stage = Stage::release;
        envelopes[1].stage = Stage::release;
    }
    else if (! isKeyed)
    {
        return;
    }

    if (envelope.stage == Stage::attack && ! climb (envelope))
        return;
    if (envelope.stage == Stage::decay)
    {
        envelope.level -= envelope.decay;
        if (envelope.level > envelope.sustain)
            return;
        envelope.stage = Stage::sustain;
    }
    if (envelope.stage == Stage::sustain)
    {
        envelope.level = envelope.sustain;
    }
    else if (envelope.stage == Stage::release)
    {
        envelope.level -= envelope.release;
        if (envelope.level < 0)
        {
            envelope.level = 0;
            envelope.stage = Stage::idle;
            isReleasing = false;
        }
    }
}

// ENV 2: la caída empieza recta y acaba en exponencial, porque no pasa de una fracción de lo que falta [V: 6118h]
inline void FirmwareLaws::advanceSecondEnvelope()
{
    auto& envelope = envelopes[1];
    if (envelope.stage == Stage::attack && ! climb (envelope))
        return;
    if (envelope.stage == Stage::decay)
    {
        constexpr std::array<int, 5> speedLimits { 0x3B, 0x1D, 0x0F, 0x07, 0x04 };
        auto step = (envelope.level - envelope.sustain) & 0xFFFF;
        for (const auto limit : speedLimits)
        {
            if (envelope.decay >> 8 >= limit)
                break;
            step >>= 1;
        }
        envelope.level -= std::min (step, envelope.decay);
        if (envelope.level > envelope.sustain)
            return;
        envelope.stage = Stage::sustain;
    }
    if (envelope.stage == Stage::release)
        envelope.level = std::max (0, envelope.level - envelope.release);
    else
        envelope.level = envelope.sustain;
}

// ENV 2 a fondo mueve el tono 8 semitonos [V: 5FCCh, 6052h]
inline void FirmwareLaws::applySecondEnvelope()
{
    const auto level = std::max (0, (envelopes[1].level >> 8) - velocityDrop);
    for (size_t which = 0; which < 2; ++which)
    {
        const auto moved = (level * envPitchDepth[which] / 0x7F) & 0xFF;
        envPitch[which] = isEnvPitchUp[which] ? 0x200 + moved : 0x200 - moved;
        envPulse[which] = pulseAroundCentre ((int) which, PulseSource::envelope2, level);
    }
    const auto depth = level * (envFilterDepth + resonanceStep);
    envFilter = isEnvFilterUp ? 0x2000 + depth : 0x2000 - depth;
}

inline int FirmwareLaws::pulseAroundCentre (int which, PulseSource source, int amount) const
{
    auto value = (int) program[which == 0 ? byteWidth1 : byteWidth2];
    if (value == 0x80 || pulseSource (which) != source)
        value = 0; // [V: 6ABCh]
    if (value >= 0x80)
        return 0x80 + ((value - 0x80) * amount >> 8);
    return 0x80 - ((0x7F - value) * amount >> 8);
}

//------------------------------------------------------------------------------
// Códigos

// El código baja al subir el nivel. Cada producto se queda con el byte alto más uno [V: 5E3Dh]
inline void FirmwareLaws::updateAmplifier()
{
    auto gain = (breath.gain * touch.gain >> 8) + 1;
    gain = (gain * volume >> 8) + 1;
    gain = (gain * velocityGain >> 8) + 1;
    words.amplifier = 0xFFFF - gain * (envelopes[0].level >> 8);
}

// Corte: la suma de modulaciones entre 32, el mando y, solo en 24 dB, 2 unidades por semitono desde el do 36. El
// seguimiento va con la nota y no con el tono: el portamento no lo desliza [V: 6229h-62A8h]
inline void FirmwareLaws::updateCutoff()
{
    const auto pressure = juce::jlimit (0, 0x3FFF, touch.filter + breath.filter - 0x2000);
    const auto total = pressure + lfoFilter + envFilter + wheelFilterTerm;
    auto value = (int) program[byteCutoff];
    if (total >= 0x8000)
        value += std::min (255, (total - 0x8000) >> 5);
    else
        value -= std::min (255, (0x7FFF - total) >> 5);
    const auto borrowed = value < 0 || value > 255 ? 1 : 0;
    value = juce::jlimit (0, 255, value);
    if (! is12dB)
        value = std::min (255, value + 2 * std::max (0, currentNote - 36 - borrowed));
    words.cutoff = (0xFF - value) << 8;
}

inline void FirmwareLaws::updatePitch (int extra)
{
    const auto controllers = bend + wheelPitchTerm + touch.pitch + breath.pitch;
    const auto common = controllers + masterTune + slide + glideOffset - 0x2000;
    const std::array<int, 2> own { 0x400 + extra, secondOscillatorSteps };
    for (size_t which = 0; which < 2; ++which)
    {
        // 32 pasos por semitono y 384 por octava. Se suman 32 octavas para que la división sea siempre hacia abajo
        constexpr int octaveSteps = 384;
        constexpr int liftOctaves = 32;
        const auto index = currentNote * 32 + common + own[which] + lfoPitch[which] + envPitch[which];
        const auto lifted = index + liftOctaves * octaveSteps;
        const auto octave = lifted / octaveSteps - liftOctaves;
        const auto step = lifted % octaveSteps;
        words.ramp[which] = rampWord (octave, step);
        words.period[which] = periodCounts (octave, step);
    }
}

// Corriente de carga de la rampa: 512 códigos por octava. La cuenta solo cubre las octavas 1 a 8: por encima de la nota
// 107 da la vuelta y el oscilador casi se calla, como en el aparato [V: 5BE2h-5C34h]
inline int FirmwareLaws::rampWord (int octave, int step)
{
    constexpr std::array<int, 3> pageOffsets { 0x0000, 0x0AAA, 0x1554 };
    const auto doubled = step * 2;
    const auto low = doubled & 0xFF;
    const auto offset = pageOffsets[(size_t) (doubled >> 8)] + low * 10 + (low * 0xAA >> 8);
    const auto above = ((octave - 1) * 2) & 0xFF;
    const auto swapped = (above << 4 | above >> 4) & 0xFF;
    return (((0xFF - swapped) << 8 | 0xFF) - offset) & 0xFFFF;
}

inline int FirmwareLaws::periodCounts (int octave, int step) const
{
    // Un tono por debajo de la octava 0 o por encima de la 15 desplaza el periodo hasta cero, que el temporizador toma
    // por su cuenta entera
    if (octave < 0 || octave > 15)
        return 0x10000;
    const auto counts = curves->period[(size_t) step] >> octave;
    return counts == 0 ? 0x10000 : counts;
}

//------------------------------------------------------------------------------
// LFO

inline void FirmwareLaws::startLfoCycle()
{
    lfoPhase = 0xFFFF;
    isNewLfoCycle = true;
    lfoLed = ! lfoLed; // el LED cambia una vez por ciclo
}

// Con reloj MIDI, el firmware mide el tempo y vuelve a empezar cada N pulsos; aquí el tempo lo da el host [V: 5825h]
inline void FirmwareLaws::advanceClockedLfo()
{
    constexpr double ticksPerMinute = 60.0 * 250.0;
    const auto cycleTicks = std::max (2.0, ticksPerMinute * program[byteLfoClock] / (24.0 * beatsPerMinute));
    clockTicks += 1.0;
    if (clockTicks >= cycleTicks)
    {
        const auto isLate = clockTicks >= cycleTicks + 1.0; // tras Start o un cambio brusco de tempo
        clockTicks = isLate ? 0.0 : clockTicks - cycleTicks;
        startLfoCycle();
        return;
    }
    lfoPhase = std::max (0, lfoPhase - (int) (65536.0 / cycleTicks));
}

inline void FirmwareLaws::advanceLfo()
{
    const auto speed = (int) program[byteLfoSpeed];
    if (speed <= 3)
    {
        // Parado, el valor sube al tope y ahí se queda: los mandos de LFO y la rueda dan un desvío fijo [V: 658Dh]
        lfoLed = false;
        lfoValue = std::min (255, lfoValue + (speed < 3 ? 3 : 2));
        return;
    }
    if (isLfoClocked())
    {
        advanceClockedLfo();
    }
    else
    {
        // El periodo es siempre un número entero de ticks: al pasar de cero, la cuenta vuelve a empezar entera
        lfoPhase -= lfoStep;
        if (lfoPhase < 0)
            startLfoCycle();
    }
    shapeLfo();
}

inline void FirmwareLaws::shapeLfo()
{
    const auto high = lfoPhase >> 8;
    const auto shape = shapeFromCode (program[byteSwitches1] & 3);
    if (shape == LfoShape::triangle)
    {
        lfoValue = (high >= 0x80 ? 0xFF - high : high) * 2;
    }
    else if (shape == LfoShape::saw)
    {
        lfoValue = high; // baja y salta arriba
    }
    else if (isNewLfoCycle)
    {
        randomValue = (randomValue * 0xE9 + 0x0D) & 0xFF; // recorre los 256 valores [V: 6549h]
        lfoValue = randomValue;
        isNewLfoCycle = false;
    }
}

// LFO DELAY: primero espera (hasta 2,6 s) y luego entra poco a poco (hasta 5,2 s) [V: 655Ah]
inline void FirmwareLaws::advanceLfoFade()
{
    if (program[byteLfoSpeed] <= 3)
    {
        fade = 0x7FFF;
        return;
    }
    if (! isDelayOver)
    {
        delayCounter += delayStep;
        isDelayOver = delayCounter >> 8 > 0x7F;
        return;
    }
    fade += fadeStep;
    if (fade >> 8 > 0x7F)
        fade = 0x7F00 | (fade & 0xFF);
}

// A fondo, el LFO mueve el tono 3,9 semitonos y el filtro 254 unidades. La rueda no espera al retardo [V: 62E0h-64ECh]
inline void FirmwareLaws::applyLfo()
{
    const auto isUp = lfoValue > 0x7F;
    const auto amount = isUp ? lfoValue - 0x80 : 0x7F - lfoValue;
    const auto faded = amount * (fade >> 8) / 0x80;
    const auto wheel = wheelPitch * amount >> 8;
    wheelPitchTerm = isUp || wheelPitch == 0 ? 0x100 + wheel : 0xFF - wheel;
    for (size_t which = 0; which < 2; ++which)
    {
        const auto moved = lfoPitchDepth[which] * faded >> 8;
        const auto goesUp = isLfoPitchUp[which] == isUp || (lfoPitchDepth[which] == 0 && ! isUp);
        lfoPitch[which] = goesUp ? 0x100 + moved : 0xFF - moved;
    }
    const auto goesUp = isLfoFilterUp == isUp;
    wheelFilterTerm = goesUp ? 0x2000 + wheelFilter * amount : 0x1FFF - wheelFilter * amount;
    lfoFilter = goesUp ? 0x2000 + lfoFilterDepth * faded : 0x1FFF - lfoFilterDepth * faded;
}

// Anchos de pulso, siempre entre 08h y E0h [V: 797Eh]
inline void FirmwareLaws::updatePulses()
{
    for (size_t which = 0; which < 2; ++which)
    {
        const auto source = pulseSource ((int) which);
        const auto pot = (int) program[which == 0 ? byteWidth1 : byteWidth2];
        auto width = 0x70 + (((pot - 2) & 0xFF) * 0xE0 >> 9); // manual [V: 6AE1h]
        if (source == PulseSource::lfo)
            width = lfoPulse[which];
        if (source == PulseSource::envelope2)
            width = envPulse[which];
        words.pulse[which] = juce::jlimit (0x08, 0xE0, width) << 8;
    }
}

// La fuente LFO del pulso es un triángulo propio, sin mandos, de unos 1,03 s [V: 7A76h]
inline void FirmwareLaws::advancePulseLfo()
{
    constexpr int step = 0x200;
    pulsePhase += isPulseRising ? step : -step;
    if (pulsePhase < 0 || pulsePhase > 0xFFFF)
    {
        pulsePhase = juce::jlimit (0, 0xFFFF, pulsePhase);
        isPulseRising = ! isPulseRising;
    }
    for (size_t which = 0; which < 2; ++which)
        lfoPulse[which] = pulseAroundCentre ((int) which, PulseSource::lfo, pulsePhase >> 8);
}

//==============================================================================
// La placa por defecto: las leyes de arriba, el reparto del DAC en ocho turnos y los dos temporizadores
class LawBoard final : public ControlBoard
{
public:
    void prepare (double newSampleRate) override
    {
        firmwareCurves(); // fuera del hilo de audio
        samplesPerSlot = newSampleRate * 0.0005;
        samplesPerCount = newSampleRate / timerHertz;
        jitterSamples = newSampleRate * 12.5e-6;
        reset (1);
    }

    void reset (juce::uint64 seed) override
    {
        const auto keepProgram = program;
        laws.reset (seed);
        laws.setProgram (keepProgram);
        applySettings();
        jitterKey = KoniRandom::key (seed, 0x4A495454u);
        jitterIndex = 0;
        frame = {};
        slot = 0;
        slotCountdown = 0.0;
        // Los osciladores corren sueltos desde el encendido
        firstNominal = 1.0 + 100.0 * randomUnit();
        firstEdge = firstNominal;
        secondEdge = 1.0 + 100.0 * randomUnit();
        refreshNow();
    }

    void setProgram (const Program& newProgram) override
    {
        if (newProgram == program)
            return;
        program = newProgram;
        laws.setProgram (program);
    }

    void setSettings (const BoardSettings& newSettings) override
    {
        settings = newSettings;
        applySettings();
    }

    // La nota sale al momento. El aparato tarda unos 7,7 ms desde el primer byte MIDI: esa espera no se imita
    void noteOn (int note, int velocity) override
    {
        if (laws.noteOn (note, velocity))
            refreshNow();
    }

    void noteOff (int note, int releaseVelocity) override
    {
        if (laws.noteOff (note, releaseVelocity))
            refreshNow();
    }

    void allNotesOff() override                  { laws.allNotesOff(); }
    void setPitchBend (int value) override       { laws.setPitchBend (value); }
    void setWheel (int value) override           { laws.setWheel (value); }
    void setAftertouch (int value) override      { laws.setAftertouch (value); }
    void setBreath (int value) override          { laws.setBreath (value); }
    void setVolume (int value) override          { laws.setVolume (value); }
    void restartLfoClock() override              { laws.restartLfoClock(); }
    bool isLfoLedOn() const override             { return laws.isLfoLedOn(); }

    float envelopeLevel (int which) const override
    {
        return (float) laws.envelopeLevel (which) / 65535.0f;
    }

    const ControlFrame& nextFrame() override
    {
        while (slotCountdown <= 0.0)
        {
            if (slot == 0)
                runTick();
            refreshChannel (slot);
            slot = (slot + 1) % numDacChannels;
            slotCountdown += samplesPerSlot;
        }
        slotCountdown -= 1.0;
        placeResets();
        return frame;
    }

private:
    static constexpr double timerHertz = 500000.0; // 8 MHz / 16 [V]
    // Los periodos por debajo de 24 us (41 kHz) no los atendería la interrupción del oscilador 1 [E]
    static constexpr int shortestPeriod = 12;

    void applySettings()
    {
        laws.setTuning (settings.tuningSteps);
        laws.setTempo (settings.beatsPerMinute);
        // Los pasos enteros van por las leyes; lo que sobra, por el periodo
        constexpr double stepsPerSemitone = 32.0, stepsPerOctave = 384.0;
        const auto steps = settings.slide * stepsPerSemitone;
        const auto wholeSteps = std::floor (steps);
        laws.setSlide ((int) wholeSteps);
        nextPeriodRatio = std::exp2 ((wholeSteps - steps) / stepsPerOctave);
    }

    void runTick()
    {
        words = laws.tick();
        periodRatio = nextPeriodRatio; // a la vez que los pasos enteros, que entran en el tick
        frame.level = words.level;
        frame.isPulse = { (program[byteSwitches1] & 0x80) == 0, (program[byteSwitches1] & 0x10) == 0 };
        frame.is12dB = (program[byteSwitches1] & 0x04) != 0;
        frame.isGateHigh = laws.isGateHigh();
        frame.mixPot = juce::jlimit (0.0, 1.0, (program[byteMix] - potLowest) / potSpan);
    }

    // Cada turno refresca un canal; en dos de ellos se recarga además un temporizador [V: 784Eh, 785Bh]
    void refreshChannel (int channel)
    {
        if (channel == dacPulse1)
            secondPeriod = periodInSamples (1);
        if (channel == dacRamp2)
            firstPeriod = periodInSamples (0);
        frame.dac[(size_t) channel] = wordFor (channel) >> 4;
    }

    int wordFor (int channel) const
    {
        switch (channel)
        {
            case dacCutoff:      return words.cutoff;
            case dacPulse2:      return words.pulse[1];
            case dacPulse1:      return words.pulse[0];
            case dacRamp2:       return words.ramp[1];
            case dacRamp1:       return words.ramp[0];
            case dacResonance:   return words.resonance;
            case dacAmplifier:   return words.amplifier;
            default:             return 0; // CV OUT lo mueve el conversor CV/Gate, que aquí no existe
        }
    }

    double periodInSamples (size_t which) const
    {
        return std::max (shortestPeriod, words.period[which]) * samplesPerCount * periodRatio;
    }

    // Calcula un tick y refresca todos los canales a la vez; el siguiente llega 4 ms después
    void refreshNow()
    {
        runTick();
        for (int channel = 0; channel < numDacChannels; ++channel)
            refreshChannel (channel);
        slot = 0;
        slotCountdown = samplesPerSlot * numDacChannels;
    }

    double randomUnit()
    {
        const auto value = KoniRandom::unit (KoniRandom::key (jitterKey, jitterIndex));
        ++jitterIndex;
        return 0.5 + 0.5 * value; // 0 a 1
    }

    // Los flancos del oscilador 1 los da una interrupción, con hasta 12,5 us de espera; los del 2 salen del propio
    // temporizador, exactos. El tono nuevo entra en el flanco siguiente. Con la sincronía, cada flanco del 1 reinicia
    // el 2; el aparato manda ahí tres pulsos en 11 us, que suenan como uno [E]
    void placeResets()
    {
        auto& first = frame.resets[0];
        auto& second = frame.resets[1];
        first.count = 0;
        second.count = 0;
        while (firstEdge < 1.0)
        {
            const auto instant = std::max (0.0, firstEdge);
            first.add (instant);
            addSecondEdgesUntil (instant);
            if ((program[byteSwitches2] & 0x40) != 0)
            {
                second.add (instant);
                secondEdge = instant + secondPeriod;
            }
            firstNominal += firstPeriod;
            firstEdge = firstNominal + jitterSamples * randomUnit();
        }
        addSecondEdgesUntil (1.0);
        firstNominal -= 1.0;
        firstEdge -= 1.0;
        secondEdge -= 1.0;
    }

    void addSecondEdgesUntil (double instant)
    {
        while (secondEdge < instant)
        {
            frame.resets[1].add (std::max (0.0, secondEdge));
            secondEdge += secondPeriod;
        }
    }

    FirmwareLaws laws;
    FirmwareLaws::Words words;
    double periodRatio = 1.0;     // la parte del deslizamiento menor que un paso
    double nextPeriodRatio = 1.0;
    ControlFrame frame;
    Program program = programFrom ({});
    BoardSettings settings;

    double samplesPerSlot = 24.0;
    double samplesPerCount = 0.096;
    double jitterSamples = 0.6;
    int slot = 0;
    double slotCountdown = 0.0;

    double firstPeriod = 100.0;
    double secondPeriod = 100.0;
    double firstNominal = 1.0;
    double firstEdge = 1.0;
    double secondEdge = 1.0;
    juce::uint64 jitterKey = 0;
    juce::uint64 jitterIndex = 0;
};

//==============================================================================
// Voz analógica: constantes del circuito
constexpr double thermalVolts = 0.025852;            // 27 °C
constexpr double pairVolts = 2.0 * thermalVolts;     // un par diferencial satura según tanh (v / 2 Vt)
constexpr double negativeRail = -4.0;                // referencia negativa de los conversores
constexpr double dacVolts = 5.0;                     // fondo de escala del DAC
constexpr double diodeDrop = 0.55;                   // lo que pierden las entradas de corriente de los OTA

using CodeTable = std::array<double, 4097>;

inline double lookUp (const CodeTable& table, double code)
{
    const auto index = (size_t) juce::jlimit (0, 4095, (int) code);
    return table[index] + (code - (double) index) * (table[index + 1] - table[index]);
}

// Conversor exponencial con dos transistores FMA1: la tensión del DAC, dividida por series y shunt, gobierna la
// corriente de salida. Los 22 k internos de la base aplanan la ley arriba. Se resuelve por Newton
inline double converterCurrent (double code, double series, double shunt, double referenceOhms)
{
    constexpr double saturation = 1.0e-14;
    constexpr double baseOhms = 22.0e3;
    constexpr double beta = 952.0;
    const auto pin = (negativeRail + dacVolts * code / 4096.0) * shunt / (series + shunt);
    const auto reference = -negativeRail / referenceOhms;
    const auto base = thermalVolts * std::log (reference / saturation);
    const auto emitter = 2.0 * base + baseOhms * reference / beta;
    auto junction = base - 0.5 * pin;
    for (int i = 0; i < 60; ++i)
    {
        const auto current = saturation * std::exp (junction / thermalVolts);
        const auto error = emitter - pin - 2.0 * junction - baseOhms * current / beta;
        const auto slope = -2.0 - baseOhms * current / (beta * thermalVolts);
        junction -= juce::jlimit (-0.1, 0.1, error / slope);
    }
    return saturation * std::exp (junction / thermalVolts);
}

// Limitador de la resonancia: dos diodos en antiparalelo entre los nodos b y a, vistos con la resistencia del nodo b
constexpr double nodeBOhms = 1.0 / (1.0 / 10.0e3 + 1.0 / 22.33e3);
constexpr double nodeBRatio = nodeBOhms / 10.0e3;
constexpr int diodeSteps = 2048;
constexpr double diodeRange = 2.5; // V

inline double solveDiodes (double openVolts)
{
    constexpr double saturation = 2.0 * 2.52e-9; // 1N4148
    constexpr double slopeVolts = 1.752 * thermalVolts;
    auto drop = std::min (openVolts, 0.5);
    for (int i = 0; i < 100; ++i)
    {
        const auto error = drop + nodeBOhms * saturation * std::sinh (drop / slopeVolts) - openVolts;
        const auto slope = 1.0 + nodeBOhms * saturation * std::cosh (drop / slopeVolts) / slopeVolts;
        drop -= error / slope;
    }
    return saturation * std::sinh (drop / slopeVolts);
}

struct CircuitTables
{
    CodeTable rampCurrent;       // A que cargan el condensador de la rampa
    CodeTable cutoffCurrent;     // A por OTA del filtro
    CodeTable amplifierCurrent;  // A del VCA
    std::array<double, diodeSteps + 1> diodeCurrent;

    CircuitTables()
    {
        for (size_t code = 0; code < rampCurrent.size(); ++code)
        {
            const auto value = (double) code;
            rampCurrent[code] = converterCurrent (value, 33.0e3, 2.0e3, 820.0e3);
            // La corriente se reparte entre los cuatro OTA. Los 6 uA fijos ponen el suelo del corte
            cutoffCurrent[code] = (converterCurrent (value, 33.0e3, 2.98e3, 603.0e3) + 6.0e-6) / 4.0;
            const auto leak = diodeDrop / 1.47e6;
            amplifierCurrent[code] = std::max (0.0, converterCurrent (value, 33.0e3, 2.7e3, 7.15e6) - leak);
        }
        for (size_t i = 0; i < diodeCurrent.size(); ++i)
            diodeCurrent[i] = solveDiodes (diodeRange * (double) i / diodeSteps);
    }
};

inline const CircuitTables& circuitTables()
{
    static const CircuitTables tables;
    return tables;
}

//==============================================================================
// Oscilador: un condensador que se carga con corriente constante y se vacía en cada flanco. El pulso sale de comparar
// la rampa con una tensión. Los escalones se dan con banda limitada: un BLEP de cuatro puntos (la integral de una
// B-spline cúbica), que retrasa dos muestras internas
class RampOscillator
{
public:
    void setSlope (double voltsPerSample)      { slope = voltsPerSample; }
    void setThreshold (double volts)           { threshold = volts; }
    void setWave (bool shouldBePulse)          { isPulse = shouldBePulse; }

    // Resets en unidades de muestra interna. Devuelve voltios respecto a masa
    double render (const ResetList& resets)
    {
        auto when = 0.0;
        if (isPulse)
            compare (when);
        for (int i = 0; i < resets.count; ++i)
        {
            const auto end = resets.when[(size_t) i];
            charge (when, end);
            const auto before = shape();
            volts = 0.0;
            isHigh = false;
            addStep (end, shape() - before);
            when = end;
        }
        charge (when, 1.0);
        volts = std::min (volts, supplyVolts);

        window[2] += shape();
        const auto output = window[0];
        window[0] = window[1];
        window[1] = window[2];
        window[2] = window[3];
        window[3] = 0.0;
        return output + negativeRail;
    }

    // Vuelve tras estar parado: la rampa lleva cargando desde el último flanco
    void wake (double samplesSinceReset)
    {
        volts = std::min (slope * samplesSinceReset, supplyVolts);
        isHigh = volts >= threshold;
        const auto level = shape();
        window = { level, level, 0.0, 0.0 };
    }

    // Tensión de salida con la rampa a una altura dada
    double shapeAt (double rampVolts) const
    {
        if (isPulse)
            return rampVolts >= threshold ? highVolts : lowVolts;
        return std::min (sawGain * rampVolts, highVolts);
    }

private:
    static constexpr double sawGain = 2.69;     // amplificador de la sierra
    static constexpr double highVolts = 6.7;    // topes de la salida del comparador
    static constexpr double lowVolts = 0.05;
    static constexpr double supplyVolts = 8.0;  // la rampa no pasa de la alimentación

    double shape() const
    {
        if (isPulse)
            return isHigh ? highVolts : lowVolts;
        return std::min (sawGain * volts, highVolts);
    }

    void compare (double when)
    {
        const auto shouldBeHigh = volts >= threshold;
        if (shouldBeHigh == isHigh)
            return;
        isHigh = shouldBeHigh;
        addStep (when, shouldBeHigh ? highVolts - lowVolts : lowVolts - highVolts);
    }

    void charge (double start, double end)
    {
        if (isPulse && ! isHigh)
        {
            const auto crossing = start + (threshold - volts) / slope;
            if (crossing < end)
            {
                isHigh = true;
                addStep (std::max (start, crossing), highVolts - lowVolts);
            }
        }
        volts += slope * (end - start);
    }

    static double stepTail (double u)
    {
        const auto polynomial = u * (1.0 + u * (1.5 + u * (1.0 - 0.75 * u)));
        return 1.0 / 24.0 + polynomial / 6.0;
    }

    // Corrige las cuatro muestras de alrededor de un escalón
    void addStep (double when, double height)
    {
        const auto rest = 1.0 - when;
        window[0] += height * rest * rest * rest * rest / 24.0;
        window[1] += height * stepTail (rest);
        window[2] -= height * stepTail (when);
        window[3] -= height * when * when * when * when / 24.0;
    }

    double slope = 1.0e-3;
    double threshold = 0.9;
    bool isPulse = false;
    double volts = 0.0;
    bool isHigh = false;
    std::array<double, 4> window {};
};

//==============================================================================
// Una sección del filtro: dos integradores con OTA LM3080 y un tercer OTA que da el amortiguamiento, con diodos que lo
// aumentan cuando la señal crece. Dos iguales en serie dan los 24 dB.
//
// Todo depende de una sola tensión, la del nodo de entrada a: con ella salen el primer integrador, el segundo, los
// diodos y el condensador de acoplo, y el balance de corrientes en a debe dar cero. Regla del trapecio y Newton de una
// incógnita, con el balance siempre decreciente en a
class FilterSection
{
public:
    static constexpr double integratorFarads = 1.0e-9;

    // Frecuencia de resonancia en señal pequeña, en rad/s por amperio de OTA [C]
    static double cutoffPerAmpere()
    {
        constexpr double nodeSiemens = inputSiemens + 1.0 / 33.0e3 + 1.0 / 3.3e3;
        return std::sqrt (secondDivider / 33.0e3 / nodeSiemens) / (pairVolts * integratorFarads);
    }

    void prepare (double sourceOhms, double runRate)
    {
        shunt = 1.0 / sourceOhms + 1.0 / 3.3e3;
        coupling = 2.0 * couplingFarads * runRate;
        divider = 1.0 / (shunt + coupling);
        reset();
    }

    void reset()
    {
        node = 0.0;
        first = 0.0;
        output = 0.0;
        firstDrive = 0.0;
        secondDrive = 0.0;
        memory = 0.0;
    }

    // Deja el condensador de acoplo cargado con la continua de la entrada, para que no haya golpe
    void prime (double sourceCurrent) { memory = coupling * sourceCurrent / shunt; }

    // Lo que gobierna una muestra, igual en las dos secciones salvo la señal
    struct Drive
    {
        double otaCurrent = 0.0;      // A
        double gain = 0.0;            // de cada integrador en medio paso
        double dampingCurrent = 0.0;  // A del OTA de resonancia
    };

    double process (double sourceCurrent, const Drive& drive, const CircuitTables& tables)
    {
        firstRest = first - drive.gain * firstDrive;
        outputRest = output + drive.gain * secondDrive;
        Solution now;
        for (int i = 0; i < maxIterations; ++i)
        {
            now = solveAt (node, sourceCurrent, drive, tables);
            const auto change = juce::jlimit (-0.1, 0.1, now.error / now.slope);
            node -= change;
            if (std::abs (change) < 1.0e-7)
                break;
        }
        memory += 2.0 * now.through;
        first = now.first;
        output = now.output;
        firstDrive = now.firstDrive;
        secondDrive = now.secondDrive;
        return output;
    }

private:
    static constexpr int maxIterations = 12;               // lo normal son 1 o 2; el peor caso medido, 4
    static constexpr double swing = 3.2;                   // V a los que satura la salida de los operacionales
    static constexpr double secondDivider = 330.0 / 33330.0;
    static constexpr double dampingDivider = 330.0 / 22330.0;
    static constexpr double inputSiemens = 1.0 / 330.0 + 1.0 / 33.0e3;
    static constexpr double couplingFarads = 2.2e-6;
    // C33 (43 pF) adelanta la fase de la realimentación; se le resta lo que retrasan los operacionales
    static constexpr double leadRatio = 37.3e-12 / integratorFarads;

    struct Solution
    {
        double first = 0.0;
        double output = 0.0;
        double firstDrive = 0.0;
        double secondDrive = 0.0;
        double through = 0.0;  // corriente por el condensador de acoplo
        double error = 0.0;
        double slope = -1.0;
    };

    // Balance de corrientes del nodo a si estuviera a la tensión input, con su derivada
    Solution solveAt (double input, double sourceCurrent, const Drive& drive, const CircuitTables& tables) const
    {
        const auto gain = drive.gain;
        Solution now;
        // Primer integrador, invertido
        now.firstDrive = std::tanh (input / pairVolts);
        now.first = firstRest - gain * now.firstDrive;
        auto firstSlope = -gain * (1.0 - now.firstDrive * now.firstDrive) / pairVolts;
        if (std::abs (now.first) > swing)
        {
            now.first = std::copysign (swing, now.first);
            firstSlope = 0.0;
        }

        // Segundo integrador, y el adelanto de C33, que es la derivada de su salida
        now.secondDrive = std::tanh (now.first * secondDivider / pairVolts);
        const auto secondSlope = (1.0 - now.secondDrive * now.secondDrive) * secondDivider / pairVolts * firstSlope;
        now.output = outputRest + gain * now.secondDrive;
        auto outputSlope = gain * secondSlope;
        auto lead = leadRatio * drive.otaCurrent * now.secondDrive;
        auto leadSlope = leadRatio * drive.otaCurrent * secondSlope;
        if (std::abs (now.output) > swing)
        {
            now.output = std::copysign (swing, now.output);
            outputSlope = 0.0;
            lead = 0.0;
            leadSlope = 0.0;
        }

        // Diodos entre los nodos b y a
        const auto openVolts = nodeBRatio * now.first - input;
        const auto openSlope = nodeBRatio * firstSlope - 1.0;
        const auto position = std::min (std::abs (openVolts) / diodeRange * diodeSteps, diodeSteps - 1.0e-6);
        const auto index = (size_t) position;
        const auto rise = tables.diodeCurrent[index + 1] - tables.diodeCurrent[index];
        const auto limiterSize = tables.diodeCurrent[index] + (position - (double) index) * rise;
        const auto limiter = std::copysign (limiterSize, openVolts);
        const auto limiterSlope = rise * diodeSteps / diodeRange * openSlope;

        // OTA de resonancia, que lee el nodo b
        const auto control = (nodeBRatio * now.first - nodeBOhms * limiter) * dampingDivider / pairVolts;
        const auto controlSlope = (nodeBRatio * firstSlope - nodeBOhms * limiterSlope) * dampingDivider / pairVolts;
        const auto dampingDrive = std::tanh (control);
        const auto damping = drive.dampingCurrent * dampingDrive;
        const auto dampingSlope = drive.dampingCurrent * (1.0 - dampingDrive * dampingDrive) * controlSlope;

        // Condensador de acoplo entre la suma de entradas y el nodo a
        const auto before = (sourceCurrent + damping + coupling * input + memory) * divider;
        const auto beforeSlope = (dampingSlope + coupling) * divider;
        now.through = coupling * (before - input) - memory;

        now.error = now.through - input * inputSiemens + now.output / 33.0e3 + lead + limiter;
        now.slope = coupling * (beforeSlope - 1.0) - inputSiemens + outputSlope / 33.0e3 + leadSlope + limiterSlope;
        return now;
    }

    double shunt = 1.0;
    double coupling = 1.0;
    double divider = 1.0;
    double node = 0.0;
    double first = 0.0;
    double output = 0.0;
    double firstDrive = 0.0;
    double secondDrive = 0.0;
    double memory = 0.0;
    double firstRest = 0.0;   // lo que ya se sabe de cada integrador antes de resolver la muestra
    double outputRest = 0.0;
};

//==============================================================================
// Voz completa: osciladores, mezclador, filtro y VCA. Solo conoce el ControlFrame y la entrada externa
class AnalogVoice
{
public:
    void prepare (double newSampleRate)
    {
        tables = &circuitTables();
        oversampling = newSampleRate < 64000.0 ? 2 : 1;
        runRate = newSampleRate * oversampling;
        channelGlide = glideFor (0.40e-3);   // carga de los condensadores de muestreo y retención
        levelGlide = glideFor (4.0e-3);      // filtro de los niveles de 8 bits
        amplifierGlide = glideFor (0.5e-3);  // condensador del control del VCA
        cutoffPerAmpere = FilterSection::cutoffPerAmpere();
        sections[0].prepare (firstSourceOhms, runRate);
        sections[1].prepare (secondSourceOhms, runRate);
        outputHighPass.set (7.0, newSampleRate); // condensadores de salida
        reset();
    }

    void reset()
    {
        for (auto& section : sections)
            section.reset();
        oscillators = {};
        decimator = {};
        outputHighPass.x1 = 0.0;
        outputHighPass.y1 = 0.0;
        channels = {};
        levels = {};
        channels[dacAmplifier] = closedCode;
        amplifierCurrent = 0.0;
        isAsleep = true;
        samplesSinceReset = {};
        measuredPeriod = {};
    }

    // Una muestra del host. La salida, en unidades en que una voz da como mucho unas 0,7. external, -1 a 1
    double process (const ControlFrame& frame, double external)
    {
        followResets (frame);
        if (isAsleep)
        {
            if (frame.dac[dacAmplifier] >= closedCode)
                return 0.0;
            wake (frame);
        }

        const auto even = processInternal (frame, external, 0);
        auto volts = even;
        if (oversampling == 2)
        {
            const auto odd = processInternal (frame, external, 1);
            volts = decimator.process (even, odd);
        }
        const auto output = outputHighPass.process (volts) / fullScaleVolts;
        if (! std::isfinite (output))
        {
            reset();
            return 0.0;
        }
        if (canSleep (frame, output))
            sleep();
        return output;
    }

    // VCA cerrado y cola terminada: la salida es cero exacto
    bool isSilent() const { return isAsleep; }

private:
    static constexpr int closedCode = 0xFFF;
    static constexpr double fullScaleVolts = 2.0;
    static constexpr double rampFarads = 47.0e-9;
    static constexpr double usualRampVolts = 2.07;             // altura de la rampa en la zona central del teclado [C]
    static constexpr double comparatorRatio = 10.0 / 26.9;    // divisor de la tensión de ancho de pulso
    static constexpr double mixDivider = 207.0 / 33207.0;     // entrada de los OTA del mezclador
    static constexpr double mixBiasOhms = 44.1e3;
    static constexpr double mixNodeOhms = 10.0e3;
    static constexpr double firstSourceOhms = 43.0e3;
    static constexpr double secondSourceOhms = 33.0e3;
    static constexpr double dampingOhms = 15.0e3;
    static constexpr double amplifierDivider = 2.69 / 35.69;
    static constexpr double amplifierOhms = 10.0e3;
    // Entrada externa: su fondo de escala da la corriente máxima de un canal del mezclador. Un seno así suena 10 dB por
    // encima de una sierra [E: en el aparato depende de lo que se conecte]
    static constexpr double externalAmperes = 100.0e-6;

    // Fracción que un condensador recorre en una muestra interna
    double glideFor (double seconds) const { return 1.0 - std::exp (-1.0 / (seconds * runRate)); }

    static double mixerBias (double level)
    {
        return std::max (0.0, (dacVolts * level / 255.0 - diodeDrop) / mixBiasOhms);
    }

    // Los osciladores no paran nunca: dormida, la voz sigue midiendo sus periodos
    void followResets (const ControlFrame& frame)
    {
        for (size_t which = 0; which < 2; ++which)
        {
            auto& elapsed = samplesSinceReset[which];
            const auto& resets = frame.resets[which];
            for (int i = 0; i < resets.count; ++i)
            {
                const auto instant = resets.when[(size_t) i];
                measuredPeriod[which] = elapsed + instant;
                elapsed = -instant;
            }
            elapsed += 1.0;
        }
    }

    bool canSleep (const ControlFrame& frame, double output) const
    {
        return frame.dac[dacAmplifier] >= closedCode && amplifierCurrent < 1.0e-12 && std::abs (output) < 1.0e-6;
    }

    void sleep()
    {
        isAsleep = true;
        amplifierCurrent = 0.0;
        channels[dacAmplifier] = closedCode;
        decimator = {};
        outputHighPass.x1 = 0.0;
        outputHighPass.y1 = 0.0;
    }

    // Las tensiones de control ya estaban en su sitio; solo el VCA parte de cerrado
    void wake (const ControlFrame& frame)
    {
        isAsleep = false;
        for (size_t channel = 0; channel < channels.size(); ++channel)
            channels[channel] = frame.dac[channel];
        channels[dacAmplifier] = closedCode;
        levels = { (double) frame.level[0], (double) frame.level[1] };
        updateOscillators (frame);
        auto meanCurrent = 0.0;
        for (size_t which = 0; which < 2; ++which)
        {
            // La muestra en curso ya está contada en samplesSinceReset
            const auto elapsed = std::max (0.0, samplesSinceReset[which] - 1.0) * oversampling;
            oscillators[which].wake (elapsed);
            meanCurrent += meanMixerCurrent (which);
        }
        for (auto& section : sections)
            section.reset();
        sections[0].prime (meanCurrent * mixNodeOhms / firstSourceOhms);
    }

    // Corriente media de un ciclo de un oscilador
    double meanMixerCurrent (size_t which) const
    {
        constexpr int numPoints = 16;
        auto top = slopes[which] * measuredPeriod[which] * oversampling;
        if (measuredPeriod[which] <= 0.0)
            top = usualRampVolts; // la nota llega antes que el primer flanco: aún no hay periodo medido
        auto sum = 0.0;
        for (int i = 0; i < numPoints; ++i)
        {
            const auto volts = oscillators[which].shapeAt (top * (i + 0.5) / numPoints) + negativeRail;
            sum += std::tanh (volts * mixDivider / pairVolts);
        }
        return mixerBias (levels[which]) * sum / numPoints;
    }

    void updateOscillators (const ControlFrame& frame)
    {
        constexpr std::array<size_t, 2> rampChannels { dacRamp1, dacRamp2 };
        constexpr std::array<size_t, 2> pulseChannels { dacPulse1, dacPulse2 };
        for (size_t which = 0; which < 2; ++which)
        {
            slopes[which] = lookUp (tables->rampCurrent, channels[rampChannels[which]]) / (rampFarads * runRate);
            auto& oscillator = oscillators[which];
            oscillator.setSlope (slopes[which]);
            oscillator.setThreshold (dacVolts * channels[pulseChannels[which]] / 4096.0 * comparatorRatio);
            oscillator.setWave (frame.isPulse[which]);
        }
    }

    // Los flancos que caen en una de las submuestras, en unidades de ella
    ResetList resetsWithin (const ResetList& resets, int subsample) const
    {
        ResetList chosen;
        for (int i = 0; i < resets.count; ++i)
        {
            const auto position = resets.when[(size_t) i] * oversampling - subsample;
            if (position >= 0.0 && position < 1.0)
                chosen.add (position);
        }
        return chosen;
    }

    double processInternal (const ControlFrame& frame, double external, int subsample)
    {
        for (size_t channel = 0; channel < channels.size(); ++channel)
            channels[channel] += channelGlide * (frame.dac[channel] - channels[channel]);
        for (size_t which = 0; which < 2; ++which)
            levels[which] += levelGlide * (frame.level[which] - levels[which]);

        updateOscillators (frame);
        auto mixed = juce::jlimit (-4.0, 4.0, external) * externalAmperes * (1.0 - frame.mixPot);
        for (size_t which = 0; which < 2; ++which)
        {
            const auto volts = oscillators[which].render (resetsWithin (frame.resets[which], subsample));
            mixed += mixerBias (levels[which]) * std::tanh (volts * mixDivider / pairVolts);
        }

        const auto filtered = processFilter (mixed, frame.is12dB);
        const auto targetCurrent = lookUp (tables->amplifierCurrent, channels[dacAmplifier]);
        amplifierCurrent += amplifierGlide * (targetCurrent - amplifierCurrent);
        return -amplifierCurrent * std::tanh (filtered * amplifierDivider / pairVolts) * amplifierOhms;
    }

    double processFilter (double mixedCurrent, bool is12dB)
    {
        // La regla del trapecio bajaría la frecuencia de resonancia: la tangente la deja en su sitio
        const auto halfStep = 0.5 / runRate;
        FilterSection::Drive drive;
        drive.otaCurrent = lookUp (tables->cutoffCurrent, channels[dacCutoff]);
        const auto angle = std::min (1.5, drive.otaCurrent * cutoffPerAmpere * halfStep);
        drive.gain = halfStep * drive.otaCurrent / FilterSection::integratorFarads * std::tan (angle) / angle;
        const auto dampingVolts = dacVolts * channels[dacResonance] / 4096.0 - diodeDrop;
        drive.dampingCurrent = std::max (0.0, dampingVolts / dampingOhms);

        const auto source = mixedCurrent * mixNodeOhms / firstSourceOhms;
        const auto first = sections[0].process (source, drive, *tables);
        const auto second = sections[1].process (first / secondSourceOhms, drive, *tables);
        return is12dB ? first : second;
    }

    const CircuitTables* tables = nullptr;
    int oversampling = 2;
    double runRate = 96000.0;
    double cutoffPerAmpere = 0.0;
    double channelGlide = 1.0;
    double levelGlide = 1.0;
    double amplifierGlide = 1.0;

    std::array<double, numDacChannels> channels {};
    std::array<double, 2> levels {};
    std::array<double, 2> slopes {};
    std::array<double, 2> samplesSinceReset {};
    std::array<double, 2> measuredPeriod {};
    std::array<RampOscillator, 2> oscillators;
    std::array<FilterSection, 2> sections;
    double amplifierCurrent = 0.0;
    VoiceSat::Downsampler2x decimator;
    OnePoleHp outputHighPass;
    bool isAsleep = true;
};

//==============================================================================
// El motor: una voz, como el aparato, o varias. POLY MODE del Rack encadena aparatos, uno por nota: aquí cada voz es un
// Rack completo, con su placa y su LFO
class Machine
{
public:
    static constexpr int maxVoices = 8;

    struct Settings
    {
        bool isPoly = false;
        int numVoices = 4;               // 1 a 8, solo en Poly
        bool usesExternalInput = false;
        BoardSettings board;
    };

    // Reserva las tablas compartidas: nunca desde el hilo de audio
    void prepare (double newSampleRate)
    {
        for (auto& rack : racks)
        {
            rack.lawBoard.prepare (newSampleRate);
            rack.voice.prepare (newSampleRate);
        }
        reset (1);
    }

    void reset (juce::uint64 seed)
    {
        for (size_t i = 0; i < racks.size(); ++i)
        {
            auto& rack = racks[i];
            rack.board().reset (KoniRandom::key (seed, (juce::uint64) i, 0x42535452u));
            rack.voice.reset();
            rack.note = 0;
            rack.isHeld = false;
            rack.age = 0;
        }
        noteCounter = 0;
    }

    // Una vez por bloque
    void setControls (const Controls& controls) { setProgram (programFrom (controls)); }

    void setProgram (const Program& newProgram)
    {
        program = newProgram;
        for (auto& rack : racks)
            rack.board().setProgram (program);
    }

    void setSettings (const Settings& newSettings)
    {
        const auto newNumVoices = newSettings.isPoly ? juce::jlimit (1, maxVoices, newSettings.numVoices) : 1;
        if (newSettings.isPoly != settings.isPoly || newNumVoices != numVoices)
            allNotesOff();
        settings = newSettings;
        numVoices = newNumVoices;
        for (auto& rack : racks)
            applySettingsTo (rack);
    }

    // Cambia la placa de una voz; con nullptr vuelve a la de las leyes. No reserva memoria: la placa nueva llega ya
    // preparada, y quien la crea la conserva mientras esté puesta
    void setBoard (int voice, ControlBoard* board)
    {
        auto& rack = racks[(size_t) juce::jlimit (0, maxVoices - 1, voice)];
        rack.board().allNotesOff();
        rack.replacement = board;
        rack.isHeld = false;
        applySettingsTo (rack);
        rack.board().setProgram (program);
    }

    // microtuning: semitonos que esa nota se aparta de la afinación temperada
    void noteOn (int note, int velocity, double microtuning = 0.0)
    {
        if (velocity <= 0)
        {
            noteOff (note, 0);
            return;
        }
        if (! settings.isPoly)
        {
            tuneRack (racks[0], microtuning);
            racks[0].board().noteOn (note, velocity);
            return;
        }
        auto& rack = racks[(size_t) voiceFor (note)];
        if (rack.isHeld)
            rack.board().noteOff (rack.note, 0); // que la placa no crea que la nota nueva va ligada
        rack.note = note;
        rack.isHeld = true;
        rack.age = ++noteCounter;
        tuneRack (rack, microtuning);
        rack.board().noteOn (note, velocity);
    }

    void noteOff (int note, int releaseVelocity)
    {
        if (! settings.isPoly)
        {
            racks[0].board().noteOff (note, releaseVelocity);
            return;
        }
        for (auto& rack : racks)
        {
            if (! rack.isHeld || rack.note != note)
                continue;
            rack.isHeld = false;
            rack.board().noteOff (note, releaseVelocity);
        }
    }

    void allNotesOff()
    {
        for (auto& rack : racks)
        {
            rack.isHeld = false;
            rack.board().allNotesOff();
        }
    }

    // Controladores, de 0 a 127. Del pitch bend, el byte alto
    void setPitchBend (int value)    { sendToAll (&ControlBoard::setPitchBend, value); }
    void setWheel (int value)        { sendToAll (&ControlBoard::setWheel, value); }
    void setAftertouch (int value)   { sendToAll (&ControlBoard::setAftertouch, value); }
    void setBreath (int value)       { sendToAll (&ControlBoard::setBreath, value); }
    void setVolume (int value)       { sendToAll (&ControlBoard::setVolume, value); }

    void restartLfoClock()
    {
        for (auto& rack : racks)
            rack.board().restartLfoClock();
    }

    double render (double external)
    {
        const auto input = settings.usesExternalInput ? external : 0.0;
        auto sum = 0.0;
        for (int i = 0; i < maxVoices; ++i)
        {
            // Las voces que sobran terminan su cola y se paran enteras, placa incluida
            auto& rack = racks[(size_t) i];
            if (i < numVoices || ! rack.voice.isSilent())
                sum += rack.voice.process (rack.board().nextFrame(), input);
        }
        return settings.isPoly ? polyBus (sum) : sum;
    }

    // Suma en output. external puede ser nullptr
    void render (float* output, const float* external, int numSamples)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const auto input = external == nullptr ? 0.0 : (double) external[i];
            output[i] += (float) render (input);
        }
    }

    bool isSilent() const // todas las colas terminadas
    {
        return std::all_of (racks.begin(), racks.end(), [] (const Rack& rack) { return rack.voice.isSilent(); });
    }

    // Para la interfaz
    bool isLfoLedOn() const                     { return newestRack().board().isLfoLedOn(); }
    float envelopeLevel (int which) const       { return newestRack().board().envelopeLevel (which); }

private:
    struct Rack
    {
        LawBoard lawBoard;
        ControlBoard* replacement = nullptr;
        AnalogVoice voice;
        int note = 0;
        bool isHeld = false;
        juce::uint64 age = 0;
        double microtuning = 0.0;

        ControlBoard& board()
        {
            if (replacement != nullptr)
                return *replacement;
            return lawBoard;
        }

        const ControlBoard& board() const
        {
            if (replacement != nullptr)
                return *replacement;
            return lawBoard;
        }
    };

    void applySettingsTo (Rack& rack)
    {
        auto board = settings.board;
        board.slide += rack.microtuning;
        rack.board().setSettings (board);
    }

    void tuneRack (Rack& rack, double microtuning)
    {
        rack.microtuning = microtuning;
        applySettingsTo (rack);
    }

    void sendToAll (void (ControlBoard::*setter) (int), int value)
    {
        for (auto& rack : racks)
            (rack.board().*setter) (value);
    }

    // Suma de Poly: recta hasta dos veces el pico de una voz y, por encima, una rodilla hacia cuatro veces
    static double polyBus (double sum)
    {
        constexpr double voicePeak = 0.7; // el mayor del modelo de referencia, con resonancia al máximo [C]
        constexpr double knee = 2.0 * voicePeak;
        constexpr double limit = 4.0 * voicePeak;
        const auto size = std::abs (sum);
        if (size <= knee)
            return sum;
        return std::copysign (knee + (limit - knee) * std::tanh ((size - knee) / (limit - knee)), sum);
    }

    // La que ya tiene esa nota; si no, la suelta más antigua; si no, la más antigua
    int voiceFor (int note) const
    {
        auto best = 0;
        for (int i = 0; i < numVoices; ++i)
        {
            const auto& candidate = racks[(size_t) i];
            const auto& chosen = racks[(size_t) best];
            if (candidate.note == note && candidate.age > 0)
                return i;
            const auto isFreer = ! candidate.isHeld && chosen.isHeld;
            const auto isOlder = candidate.isHeld == chosen.isHeld && candidate.age < chosen.age;
            if (isFreer || isOlder)
                best = i;
        }
        return best;
    }

    const Rack& newestRack() const
    {
        size_t newest = 0;
        for (size_t i = 1; i < racks.size(); ++i)
            if (racks[i].age > racks[newest].age)
                newest = i;
        return racks[settings.isPoly ? newest : 0];
    }

    std::array<Rack, maxVoices> racks;
    Program program = programFrom ({});
    Settings settings;
    int numVoices = 1;
    juce::uint64 noteCounter = 0;
};
} // namespace BassStation
