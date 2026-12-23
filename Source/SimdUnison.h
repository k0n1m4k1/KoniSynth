// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
#pragma once

// Osciladores del unísono en 8 carriles (AVX2). Interfaz sin JUCE ni plantillas: SimdAvx2.cpp se compila con
// /arch:AVX2 y no debe compartir funciones inline con el resto del plugin (el enlazador podría quedarse con la copia
// AVX2 y ejecutarla en una CPU sin AVX2).
namespace konisimd
{
constexpr int kLanes = 8;

// Formas mezcla (códigos de Wave 6..11, Dsp/OscillatorCore.h): pesos de la sierra 2t - 1, del triángulo 1 - 4|t - 0,5| y
// del pulso de ancho d alto al final de la rampa (t >= 1 - d), sin su media 2d - 1. Solo datos (sin funciones inline
// compartidas con SimdAvx2.cpp). Fuentes y derivación de cada fila en Dsp/OscillatorCore.h
struct WaveMix { double saw, tri, pulse; };
// Prophet-5 rev 1/2 (amplitudes de pico en V): sierra 5, pulso 3,75, triángulo 5 (invertido: máximo en el salto de la
// sierra). Osc B: sierra y pulso al búfer por 10 kΩ con 200 kΩ a masa; búfer por 10 kΩ y triángulo por 3,3 kΩ al nodo
constexpr double kP5Buf = 3.3 / 13.3, kP5Tri = 5.0 * 10.0 / 13.3;
constexpr double kP5SawOnly = 5.0 * 200.0 / 210.0 * kP5Buf, kP5PulseOnly = 3.75 * 200.0 / 210.0 * kP5Buf;
constexpr double kP5SawBoth = 5.0 / 2.05 * kP5Buf, kP5PulseBoth = 3.75 / 2.05 * kP5Buf;
constexpr double kP5SumST = kP5SawOnly + kP5Tri, kP5SumTP = kP5PulseOnly + kP5Tri, kP5SumAll = kP5SawBoth + kP5PulseBoth + kP5Tri;
constexpr int kFirstMixWave = 6;
constexpr WaveMix kWaveMix[] = {
    { 10.0 / 57.0, 47.0 / 57.0, 0.0 },                                         // 6  Tri-Saw (Minimoog)
    { 5.0 / 8.75, 0.0, 3.75 / 8.75 },                                          // 7  Saw+Pulse (Prophet-5)
    { kP5SawOnly / kP5SumST, -kP5Tri / kP5SumST, 0.0 },                        // 8  Saw+Tri (Prophet-5, osc B)
    { 0.0, -kP5Tri / kP5SumTP, kP5PulseOnly / kP5SumTP },                      // 9  Tri+Pulse (osc B)
    { kP5SawBoth / kP5SumAll, -kP5Tri / kP5SumAll, kP5PulseBoth / kP5SumAll }, // 10 Saw+Tri+Pulse (osc B)
    { 0.5, 0.0, 0.5 },                                                         // 11 Saw+Pulse (Juno-106, medido)
};
constexpr int kLastMixWave = kFirstMixWave + (int) (sizeof (kWaveMix) / sizeof (kWaveMix[0])) - 1;

// Estado del unísono de una voz. Carriles inactivos: ganancia 0 y relación 1 (se calculan igualmente).
struct UnisonLanes
{
    alignas (32) double phase[kLanes];
    alignas (32) double modPhase[kLanes];
    alignas (32) double ratio[kLanes];
    alignas (32) float gainL[kLanes];
    alignas (32) float gainR[kLanes];
    alignas (32) double inc[kLanes]; // último incremento de fase de la portadora (con FM; con signo). Lo escribe el paso complejo
    alignas (32) double mod[kLanes]; // último valor de la moduladora (para escalar los saltos por la AM)
    alignas (32) float out[kLanes];  // salida de cada carril antes de su ganancia (solo con ComplexArgs::laneOut)
};

struct ComplexArgs
{
    int wave, modWave;
    double modRatio, fmIndex, am, pw;
    bool sync;
    // Modulador externo (complexModSource = Osc 2, Osc 3 o Noise): un mismo valor para todos los carriles en esta submuestra, en
    // lugar del modulador interno (modWave, modRatio y modPhase por carril, que entonces no avanza)
    bool external = false;
    double extMod = 0.0;      // valor del modulador
    double extDtM = 0.0;      // su incremento de fase en esta submuestra (> 0)
    bool extWrapped = false;  // dio la vuelta (o lo reinició su propio sync) dentro de esta submuestra
    double extPhaseEnd = 0.0; // su fase al final de la submuestra: tras una vuelta, lo recorrido desde ella
    double modSign = 1.0;     // modulador interno con Saw Down: -1 (waveSign, Dsp/OscillatorCore.h)
    double fixedDtM = 0.0;    // modulador interno a frecuencia fija (Fixed Hz): su incremento por submuestra; 0 = sigue a modRatio
    bool laneOut = false;     // deja la salida de cada carril en UnisonLanes::out (plegado por voz)
};

// Una muestra del unísono (sin modo complejo): suma estéreo y avance de fases. Misma semántica que la ruta escalar.
// La portadora sale sin corregir (forma ingenua): el antialiasing lo añade el minBLEP de la voz (Dsp/MinBlep.h).
// triA, triR, triM: forma del triángulo (TriShape en Dsp/OscillatorCore.h), solo con wave = Triangle; 0, 0 = sin cambios
void unisonStepAvx2 (UnisonLanes& lanes, int wave, double dt, double pw, float& left, float& right,
                     double triA = 0.0, double triR = 0.0, double triM = 0.0);

// Una submuestra del oscilador complejo (dtP ya incluye el factor 1/2 del sobremuestreo 2x).
void complexStepAvx2 (UnisonLanes& lanes, const ComplexArgs& args, double dtP, float& left, float& right, float& firstMod);

// FM 6-Op: un carril por voz (8 voces). Operador k = 0..5 en el orden de fm_core.cc (0 = OP6).
struct FmLanes
{
    alignas (32) float phase[6][kLanes];
    alignas (32) float inc[6][kLanes];     // ciclos por muestra, sin LFO ni pitch bend
    alignas (32) float amp[6][kLanes];     // ganancia actual: ciclos de desviación (máximo 2 = 4π rad)
    alignas (32) float ampStep[6][kLanes]; // rampa de ganancia por muestra dentro del subbloque
    alignas (32) float y1[6][kLanes];      // salidas anteriores (realimentación)
    alignas (32) float y2[6][kLanes];
};

struct FmArgs
{
    unsigned char flags[6]; // banderas de fm_core.cc: bus de entrada (bits 4-5), de salida (0-1), suma (2)
    int fbSrc, fbDest;      // realimentación: salida de fbSrc hacia la entrada de fbDest (iguales salvo en los algoritmos 4 y 6)
    float fbScale, pitchMul;
    bool fixed[6];          // frecuencia fija: no la afecta pitchMul
};

// numSamples muestras (<= 16): out[i] = suma de las portadoras de los 8 carriles
void fmRenderAvx2 (FmLanes& lanes, const FmArgs& args, int numSamples, float* out);

// DDSP Neural Network: producto matriz-vector por paneles de 64 filas. w guarda el panel por columnas (cols x 64 floats):
// acc[r] = fma (w[64 j + r], x[j], acc[r]) con j = 0..cols-1. Cada fila se suma en el orden de j, sea cual sea el ancho del
// vector: la ruta escalar con std::fma da los mismos bits. 64 filas = 8 registros ymm (latencia del FMA cubierta)
constexpr int kDdspPanel = 64;
void ddspPanelAvx2 (const float* w, const float* x, int cols, float* acc);

// Suma de armónicos por Clenshaw en 16 muestras a la vez (cada una con su fase): amplitudes a_k + d_k fr[i], k = 1..count;
// c2[i] = 2 cos (fase). b[i] es la suma dividida entre sin (fase)
constexpr int kDdspBlock = 16;
void ddspOscAvx2 (const double* a, const double* d, int count, const double* fr, const double* c2, double* b);
// FIR del ruido en 16 muestras: y[i] = sum_t ir[t] x[i - t]
void ddspFirAvx2 (const float* ir, int taps, const float* x, float* y);
} // namespace konisimd
