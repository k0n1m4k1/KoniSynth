// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

//==============================================================================
// Módulo y división hacia abajo de un índice de paso: con el transporte del host en una posición negativa (pre-roll,
// claqueta) los pasos son negativos, y el % de C++ conserva el signo (índices fuera de los patrones)
static inline long long stepMod (long long step, long long n) noexcept { const auto m = step % n; return m < 0 ? m + n : m; }
static inline long long stepDiv (long long step, long long n) noexcept { return (step - stepMod (step, n)) / n; }

//==============================================================================
// Reloj de pasos para patrones de ritmo. Con transporte del host (bpm + ppq + reproduciendo) sigue su posición;
// sin él corre libre con el tempo propio. Swing: retrasa los pasos impares una fracción de paso.
struct StepClock
{
    // keepsOwnPosition: del host solo se toma el tempo; el patrón empieza en su primer paso al pulsar Play (Free run,
    // con el host parado)
    struct Transport
    {
        std::optional<double> bpm, ppq;
        bool playing = false;
        bool keepsOwnPosition = false;
    };

    void restart() { pos = -1.0e-9; lastFired = -1; swingBase = 0; }

    // Llama a fire (muestra, índice de paso absoluto) por cada paso que empieza dentro del bloque
    template <typename Fire>
    void process (int numSamples, double sampleRate, double freeBpm, int stepsPerBeat, double swing, const Transport& t, Fire&& fire)
    {
        const auto synced = t.bpm.has_value() && t.ppq.has_value() && ! t.keepsOwnPosition;
        if (synced && ! t.playing)
        {
            pos = waitingForHost; // al volver a reproducir se resincroniza con la posición del host
            lastFired = -1;
            return;
        }
        // Al dejar de esperar al host (Free run, o Sync apagado) empieza por el primer paso: desde waitingForHost no
        // llegaría nunca
        if (! synced && pos <= 0.5 * waitingForHost)
            restart();
        const auto bpm = synced || t.keepsOwnPosition ? t.bpm.value_or (freeBpm) : freeBpm;
        const auto stepsPerSample = bpm / 60.0 * stepsPerBeat / sampleRate;
        if (synced)
        {
            const auto hostPos = *t.ppq * stepsPerBeat;
            if (std::abs (hostPos - pos) > 0.5) // salto de posición del host (loop, recolocación): resincroniza
                lastFired = (long long) std::ceil (hostPos) - 1;
            pos = hostPos;
        }
        for (int i = 0; i < numSamples; ++i)
        {
            const auto next = lastFired + 1;
            const auto threshold = (double) next + (((next - swingBase) & 1) != 0 ? swing : 0.0);
            if (pos >= threshold)
            {
                fire (i, next);
                lastFired = next;
            }
            pos += stepsPerSample;
        }
    }

    static constexpr double waitingForHost = -1.0e9; // pasos
    double pos = -1.0e-9;
    long long lastFired = -1;
    // Paso (absoluto) que cuenta como par para el swing: los pasos (next - swingBase) impares se retrasan. 0 = los impares
    // absolutos, como siempre. El TR-909 lo pone en el primer paso de cada compás: con un último paso impar, el compás
    // siguiente empieza otra vez en par (sequencer.md "shuffle off on an odd last step")
    long long swingBase = 0;
};
