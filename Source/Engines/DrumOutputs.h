// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Salidas separadas de la Drum Machine. La incluye DrumMachine.h detrás de DrumVoice
#pragma once

//==============================================================================
// Cada instrumento puede ir a una salida propia del plugin, para tener una pista del DAW por instrumento. El reparto es el
// de los conectores del aparato: 11 en la TR-808, 10 en la TR-909, la TR-707 y la TR-727, una por tarjeta en la DMX y una
// por módulo en el SDS-V, en su orden. Las cajas que solo tienen una salida (Mini Pops 7, PAiA 3750, CR-78 y TR-606) se
// reparten por instrumentos.
//
// No es del aparato en esas cuatro, y en ninguna es lo que se oye en su mezcla: es una opción, apagada por defecto
namespace DrumOutputs
{
static constexpr int maxOutputs = 12;

struct Sample
{
    double left = 0.0;
    double right = 0.0;
};
using Samples = std::array<Sample, maxOutputs>; // una muestra de cada salida

// Adónde se escribe cada salida. Sin left, su pista está cerrada en el DAW y va a la mezcla. Sin right, es mono
struct Destination
{
    float* left = nullptr;
    float* right = nullptr;
};
using Destinations = std::array<Destination, maxOutputs>;

// Voces analógicas (DrumKit::renderVoice), en el orden de DrumVoice
static constexpr int numAnalogVoices = (int) DrumVoice::CH909;
static constexpr int analogOutputs[] {
    // TR-808: BD SD LT MT HT LC MC HC RS CL CP MA CB CY OH CH. Tom y conga, RS y CL, y CP y MA comparten salida
    0, 1, 2, 3, 4, 2, 3, 4, 5, 5, 6, 6, 7, 8, 9, 10,
    // CR-78: BD SD RS HH CY, maracas, claves, bongós HB LB, conga, cencerro, pandereta, güiro (corto y largo), metallic beat
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 11, 11, 4,
    // Mini Pops 7: BD, cajas, HH, platos, pandereta, cencerro, conga, bongós, claves, rimshot, güiro, quijada
    0, 1, 1, 2, 3, 3, 4, 5, 6, 7, 7, 8, 9, 10, 11,
    // TR-606: BD SD LT HT CH OH CY
    0, 1, 2, 3, 6, 5, 4,
    // TR-909: BD SD LT MT HT RS HC
    0, 1, 2, 3, 4, 5, 6
};
static_assert (std::size (analogOutputs) == (size_t) numAnalogVoices);

// Canales de ROM de la TR-909 (DrumKit::romCh): charles, crash y ride
static constexpr int romOutputs909[3] { 7, 8, 9 };
// Canales de la TR-727 y la TR-707 (Tr727::Sound::channel), en el orden de sus deslizadores
static constexpr int outputs727[10] { 0, 1, 2, 3, 4, 7, 5, 6, 8, 9 };
// Partes de la PAiA 3750: wood block, clave, tom, conga, bombo y el ruido de la caja. El bombo y la caja, delante
static constexpr int numPaiaParts = 6;
static constexpr int paiaOutputs[numPaiaParts] { 5, 4, 2, 3, 0, 1 };
// Tarjetas de la DMX (Dmx::Card) y, detrás, su metrónomo: las columnas del panel, con el platillo antes que la percusión
static constexpr int dmxOutputs[] { 0, 1, 2, 3, 4, 6, 7, 5, 8 };
} // namespace DrumOutputs
