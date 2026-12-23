// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

//==============================================================================
// Suzuki Omnichord OM-27 (1981) y OM-84 (1984), modelados bloque a bloque desde sus esquemas de servicio (Circuit Bending
// Wiki; análisis completo con cada cifra y su procedencia en User/Omnichord/CIRCUIT.md, privado) y medidas de grabaciones:
//  - Notas: tres cadenas divisoras (raíz, 3ª, 5ª o 7ª), siempre en marcha y enganchadas en fase; cada octava es una toma
//    de la misma cadena (OM-27: M083 + AY-5-1317A + M747; OM-84: 8253 + 4040/4520). Ventana de cada función: MIDI 54..65.
//  - Placa: OM-27 12 canales (el sensor 13 es MEMORY STOP), OM-84 13. Envolvente por canal del circuito (sección 5): un
//    salto al tocar, descarga rápida hasta el codo que fija Sustain y lenta después, y fin en tiempo finito (el transistor
//    de puerta deja de conducir). Peso por octava de las resistencias de salida (33k/24k/18k/10k).
//  - Filtros del arpa (OM-27; VOICE 2 del OM-84) y VOICE 1 del OM-84: formante conmutado 1565 / 665 Hz a raíz / 64.
//  - Voz de acordes = las tres tomas más graves de las cadenas, con puerta de umbral; CHORD NULL en el OM-27.
//  - Bajo: OM-27 dos cuadradas a una octava (MUX OUT del AY + M747), OM-84 una cuadrada del MCU desde C2; puerta con umbral.
//  - Batería propia (fase 5): BD, SD y CL con osciladores amortiguados de doble T (4011), HH y CY con ruido de unión
//    por el tanque de 12,78 kHz (medido 12,79 kHz). Patrones propios (las ROM no están publicadas).
//  - Etapa de salida: paso bajo 2,1 kHz (OM-27) / 3,5 kHz (OM-84) y paso alto 125 Hz en el OM-27 (simulados).
// Sin dato: los niveles relativos entre bloques (ganancias absolutas de cada etapa sin medir) se igualan a los de la
// versión anterior (stems medidos en LUFS, 2026-12-07); las caídas de la batería son estimaciones (trimmers de fábrica).
// Teclado: por debajo de Split, los botones de acorde (tecla = columna, octava = fila; ver handleMidi). Desde Split, las
// 13 zonas de la placa. La rueda de modulación rasguea las zonas al moverla.

// Carril de patrón -> voz de la batería del Omnichord (BD, SD, CL, HH, CY; -1: el aparato no tiene ese sonido). Los carriles
// parecidos suenan con la voz que hay: RS/CB/CP... con las claves, charles abierto y maracas con el HH, ride con el CY
[[maybe_unused]] static int omniDrumVoice (DrumSlot s)
{
    using S = DrumSlot;
    switch (s)
    {
        case S::BD: case S::AB: return 0;
        case S::SD: case S::ES: case S::CP: return 1;
        case S::RS: case S::CL: case S::WB: case S::CB: case S::TB: case S::AGH: case S::AGL: return 2;
        case S::CH: case S::OH: case S::MA: case S::CA: case S::GU: case S::QJ: return 3;
        case S::CY: case S::RD: case S::CHM: return 4;
        default: return -1;
    }
}

struct Omnichord
{
    void reseed (juce::int64 seed) { noise.setSeed (seed); }

    void prepare (double sr)
    {
        sampleRate = sr;
        bendCoef = 1.0f - (float) std::exp (-1.0 / (0.005 * sr));
        configure (model);
        reset();
    }

    // PANIC (silencio total): el ritmo queda parado hasta la siguiente nota u otra elección de ritmo (hilo de audio)
    void stopRhythm() { rhythmStopped = true; stopRhythmSel = -100; resumeRhythm.store (false); }

    void reset()
    {
        clock.restart();
        rhythm = rhythm2 = -2;
        releaseButtons();
        latched = false;
        env.fill (0.0f);
        chordEnv = bassEnv = 0.0f;
        chordDrive = bassDrive = false;
        for (auto* f : { &harpHp, &harpLp1, &harpLp2, &v1Hp, &v1Lp, &chordHp, &chordLp, &bassLp, &outLp, &outHp, &noiseHp })
            f->z = 0.0f;
        v1Ic1 = v1Ic2 = v1Ctl = 0.0f;
        for (auto& r : rings) r.y1 = r.y2 = 0.0f;
        hhEnv = cyEnv = 0.0f;
        tankZ1 = tankZ2 = 0.0f;
        lastZone = -1;
    }

    // Pasos disparados desde el inicio del ritmo (-1 parado): el editor de ritmos marca el paso step % numSteps
    long long currentStep() const noexcept { return stepCount.load (std::memory_order_relaxed); }

    void render (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const Params& p, const StepClock::Transport& transport,
                 const UserRhythms::Bank* userBank)
    {
        split = (int) p.omniSplit->load();
        if (const auto m = (int) p.omniModel->load(); m != model)
        {
            model = m;
            configure (model);
        }
        harpOctave = (int) p.omniHarpOctave->load();
        // Sustain = tensión del cursor del potenciómetro, donde para la descarga rápida (OM-27 0..3,58 V, OM-84 0..1,96 V)
        const auto wiper = p.omniSustain->load() * cfg.wiperMax;
        const auto harpLevel = p.omniHarpLevel->load(), chordLevel = p.omniChordLevel->load();
        const auto voice1Level = model == 1 ? p.omniVoice1Level->load() : 0.0f; // VOICE 1 solo existe en el OM-84
        const auto bassLevel = p.omniBassLevel->load(), rhythmLevel = p.omniRhythmLevel->load();
        autoBass = p.omniAutoBass->load() >= 0.5f;
        memory = p.omniMemory->load() >= 0.5f;
        if (! memory) latched = false;
        const auto synchro = p.omniSynchroStart->load() >= 0.5f;
        const auto tune = (double) p.fineTune->load();

        if (rhythmStopped) // parado por PANIC: arranca de nuevo, desde el principio, con la siguiente nota
            for (const auto m : midi)
                if (m.getMessage().isNoteOn())
                {
                    rhythmStopped = false;
                    clock.restart();
                    break;
                }
        const auto newRhythm = (int) p.omniRhythm->load() - 1;   // 0 = Off
        const auto newRhythm2 = (int) p.omniRhythm2->load() - 1; // segundo ritmo a la vez (+ Rhythm); 0 = Off
        const auto sel = (newRhythm + 2) * 1000 + newRhythm2 + 2;
        if (rhythmStopped) // otra elección de ritmo (botones, menú, preset) o Play también lo arranca, desde el principio
        {
            if (stopRhythmSel == -100)
                stopRhythmSel = sel;
            else if (sel != stopRhythmSel || resumeRhythm.exchange (false))
            {
                rhythmStopped = false;
                clock.restart();
            }
        }
        else
            resumeRhythm.store (false); // Play con el ritmo en marcha: no queda pendiente para un PANIC posterior
        if (newRhythm != rhythm)
        {
            rhythm = newRhythm;
            clock.restart();
        }
        // Sumar o quitar el segundo ritmo no mueve el contador si ya sonaba otro: en el OM-27 los dos botones pulsados leen
        // la misma ROM con el mismo contador (AY-5-1315, CIRCUIT.md §9.1). Sin nada antes, empieza en el paso 1
        if (newRhythm2 != rhythm2)
        {
            if (rhythm < 0 && rhythm2 < 0)
                clock.restart();
            rhythm2 = newRhythm2;
        }

        // Ritmos de fábrica y, a continuación, las ranuras User 1-8 (Engines/UserRhythms.h); ranura vacía: sin ritmo
        const auto factory = (int) omnichordPatterns().size();
        const auto patternAt = [&] (int r) -> const RhythmPattern*
        {
            return r < 0 ? nullptr : r < factory ? &omnichordPatterns()[(size_t) r]
                                 : userBank != nullptr ? userBank->pattern (r - factory) : nullptr;
        };
        // Combinación OR de las dos elecciones (datasheet del AY-5-1315: "several selections are combined"). El reloj de
        // pasos toma los pasos por tiempo del primero: el aparato tiene un solo oscilador para los dos
        std::array<const RhythmPattern*, 2> active { patternAt (rhythm), rhythm2 != rhythm ? patternAt (rhythm2) : nullptr };
        if (active[0] == nullptr)
            std::swap (active[0], active[1]);
        // SYNCHRO START: el selector de ritmo toma su común de la línea AK (tecla pulsada): sin acorde, el oscilador para y
        // el contador vuelve al paso 1 (datasheet del AY-5-1315). Resolución: un bloque de audio
        if (active[0] != nullptr && synchro && ! chordActive())
        {
            clock.restart();
            active = { nullptr, nullptr };
        }
        rhythmRunning = active[0] != nullptr;
        rhythmStoppedShown.store (rhythmStopped, std::memory_order_relaxed);
        // Con acorde: AUTO BASS y ritmo en marcha = golpes del patrón; si no, acorde sostenido. OM-27 con AUTO-BASS CHORD en
        // "chord": raíz sostenida con el acorde (B3 = AK, esquema). Se reevalúa por bloque (SYNCHRO START, cambios de mando)
        if (chordActive())
        {
            chordDrive = ! (autoBass && rhythmRunning);
            const auto holdBass = ! autoBass && model == 0;
            if (holdBass && ! bassDrive)
                startBass ('r');
            bassDrive = holdBass;
        }

        struct Hit { int sample; int voice; char c; };
        std::array<Hit, 64> hits;
        int numHits = 0;
        if (active[0] != nullptr && ! rhythmStopped)
        {
            clock.process (out.getNumSamples(), sampleRate, (double) p.omniTempo->load(), active[0]->stepsPerBeat, 0.0, transport,
                [&] (int sample, long long step)
                {
                    const auto first = numHits;
                    // Un golpe por voz y paso aunque lo pidan los dos ritmos (las salidas del chip son una OR); se queda la
                    // letra más fuerte. Bajo: el del primer ritmo; el segundo solo donde el primero calla [E: en el chip las dos
                    // líneas B2/B3 se suman en OR y darían otra nota; sin las ROM no se sabe qué combinación sale]
                    const auto add = [&] (int voice, char c)
                    {
                        for (int h = first; h < numHits; ++h)
                            if (hits[(size_t) h].voice == voice)
                            {
                                if (voice != bassVoice && stepVelocity (c) > stepVelocity (hits[(size_t) h].c))
                                    hits[(size_t) h].c = c;
                                return;
                            }
                        if (numHits < (int) hits.size())
                            hits[(size_t) numHits++] = { sample, voice, c };
                    };
                    for (const auto* pat : active)
                    {
                        if (pat == nullptr) continue;
                        const auto idx = (size_t) stepMod (step, pat->numSteps);
                        const char* bassLane = nullptr;
                        for (const auto& [slot, lane] : pat->lanes)
                        {
                            if (slot == DrumSlot::Bass)
                                bassLane = lane;
                            if (lane[idx] == '.') continue;
                            if (slot == DrumSlot::Bass)
                                add (bassVoice, lane[idx]);
                            else if (const auto v = omniDrumVoice (slot); v >= 0)
                                add (v, lane[idx]);
                        }
                        // Golpes de acorde: el carril del patrón o, sin él, cada parte sin nota de bajo
                        const auto stab = pat->chord != nullptr ? pat->chord[idx] != '.'
                                        : (int) idx % std::max (1, pat->stepsPerBeat) == 0 && (bassLane == nullptr || bassLane[idx] == '.');
                        if (stab)
                            add (chordVoice, 'x');
                    }
                });
        }
        stepCount.store (active[0] != nullptr && clock.lastFired >= 0 ? clock.lastFired : -1, std::memory_order_relaxed);

        // Rasgueo con la rueda de modulación: cada zona que cruza suena una vez
        const auto zone = juce::jlimit (0, 12, (int) (p.modWheel.load() * 13.0f));
        auto midiIt = midi.cbegin();
        int hit = 0;
        const auto dt = (float) (1.0 / sampleRate);
        for (int i = 0; i < out.getNumSamples(); ++i)
        {
            for (; midiIt != midi.cend() && (*midiIt).samplePosition <= i; ++midiIt)
                handleMidi ((*midiIt).getMessage());

            if (i == 0)
            {
                if (lastZone >= 0 && zone != lastZone)
                    for (int z = lastZone; z != zone;)
                    {
                        z += zone > lastZone ? 1 : -1;
                        pluck (z, 0.8f);
                    }
                lastZone = zone;
            }

            for (; hit < numHits && hits[(size_t) hit].sample <= i; ++hit)
            {
                const auto& h = hits[(size_t) hit];
                if (h.voice == bassVoice)
                {
                    if (autoBass && chordActive()) // el bajo automático solo suena con un acorde
                        startBass (h.c);
                }
                else if (h.voice == chordVoice)
                {
                    if (autoBass && chordActive())
                        chordEnv = 1.0f; // golpe: el condensador de envolvente se carga y se descarga solo
                }
                else
                {
                    triggerDrum (h.voice, stepVelocity (h.c));
                }
            }

            bendSmoothed += bendCoef * (p.pitchBend.load() - bendSmoothed);
            const auto pitchMul = std::exp2 ((tune + 100.0 * bendSmoothed) / 1200.0);

            // Cadenas divisoras: fase de cada función a f / 4 (dos octavas bajo la ventana); toma de octava m = fase × 2^(m+2)
            for (size_t k = 0; k < 3; ++k)
            {
                chainDt[k] = noteHz (chordNotes[k]) * errorRatio (chordNotes[k]) * pitchMul * 0.25 / sampleRate;
                chainPhase[k] += chainDt[k];
                chainPhase[k] -= std::floor (chainPhase[k]);
            }

            // Placa: cada canal, su envolvente (sección 5 de CIRCUIT.md) y su toma
            float bus = 0.0f;
            for (int z = 0; z < cfg.channels; ++z)
            {
                auto& e = env[(size_t) z];
                if (e < 2.2f) // por debajo de V_BE / 0,2715 = 2,21 V el transistor de puerta no conduce: silencio
                {
                    e = 0.0f;
                    continue;
                }
                // Descarga: siempre por 3,02 MΩ (τ 3,02 s); además, por encima del cursor + un diodo, por 330 kΩ (τ 0,30 s)
                auto di = e * (1.0f / 3.02f);
                if (e > wiper + 0.55f)
                    di += (e - wiper - 0.55f) * (1.0f / 0.33f);
                e -= di * dt;
                const auto a = 0.8f * (0.2715f * e - 0.6f) * (1.0f / 0.758f); // seguidor de emisor; 0,758 = toque de 12 V -> 1
                bus += a * cfg.weight[(size_t) z] * tap ((size_t) (z % 3), z / 3 + harpOctave);
            }

            // VOICE 2 (OM-84) / única voz (OM-27): filtros ajustados a las respuestas simuladas (sección 6)
            auto harp = harpHp.hp (bus);
            harp = harpLp2.lp (harpLp1.lp (harp));
            // VOICE 1 (OM-84): resonancia en el emisor (47 mH + 0,22 µF, 1565 Hz; con el conmutador, + 1 µF, 665 Hz), el
            // conmutador movido por la salida Q10 del 4040 = raíz de la placa grave / 64, suavizada por 47k / 1 µF (31 ms)
            float voice1 = 0.0f;
            if (voice1Level > 0.0f)
            {
                v1LfoPhase += noteHz (chordNotes[0]) * pitchMul / 64.0 / sampleRate;
                v1LfoPhase -= std::floor (v1LfoPhase);
                v1Ctl += v1CtlCoef * ((v1LfoPhase < 0.5 ? 1.0f : 0.0f) - v1Ctl);
                if ((i & 7) == 0) // coeficientes cada 8 muestras
                {
                    const auto c = juce::jlimit (0.0f, 1.0f, (v1Ctl - 0.3f) / 0.4f); // el transistor cruza su zona lineal
                    const auto s = c * c * (3.0f - 2.0f * c);
                    const auto f = std::min (1565.0f * std::pow (665.0f / 1565.0f, s), (float) sampleRate * 0.45f);
                    const auto q = 4.0f + (1.6f - 4.0f) * s;
                    v1G = (float) std::tan (juce::MathConstants<double>::pi * f / sampleRate);
                    v1K = 1.0f / q;
                    v1A1 = 1.0f / (1.0f + v1G * (v1G + v1K));
                }
                // SVF (TPT): pico de +20 dB = señal + 9 × paso banda normalizado
                const auto x = v1Hp.hp (bus);
                const auto v3 = x - v1Ic2;
                const auto v1 = v1A1 * v1Ic1 + v1G * v1A1 * v3;
                const auto v2 = v1Ic2 + v1G * v1;
                v1Ic1 = 2.0f * v1 - v1Ic1;
                v1Ic2 = 2.0f * v2 - v1Ic2;
                voice1 = v1Lp.lp (x + 9.0f * v1K * v1) * voice1Gain;
            }

            // Voz de acordes: las tres tomas más graves (octava 0) con su puerta (sección 7)
            if (chordDrive)
                chordEnv += cfg.chordAttack * (1.0f - chordEnv);
            else
                chordEnv *= chordRelease;
            float chord = 0.0f;
            if (const auto g = gate (chordEnv, cfg.chordThreshold); g > 0.0f)
                chord = g * (tap (0, 0) + tap (1, 0) + tap (2, 0)) * (1.0f / 3.0f);
            chord = chordLp.lp (chordHp.hp (chord));

            // Bajo (sección 8)
            if (bassDrive)
                bassEnv = 1.0f;
            else
                bassEnv *= bassRelease;
            float bass = 0.0f;
            if (const auto g = gate (bassEnv, 0.579f); g > 0.0f)
            {
                // bassNote: la cuadrada grave; en el OM-27, más su octava (dos tomas del mismo M747: una escalera)
                const auto dtb = noteHz (bassNote) * errorRatio (bassNote) * pitchMul / sampleRate;
                bassPhase += dtb;
                bassPhase -= std::floor (bassPhase);
                const auto low = squareAt (bassPhase, dtb);
                bass = g * (model == 0 ? 0.5f * (low + squareAt (bassPhase * 2.0, dtb * 2.0)) : low);
            }
            bass = bassLp.lp (bass);

            // Batería
            const auto drums = renderDrums();

            auto y = harpLevel * harpGain * harp + voice1Level * voice1 + chordLevel * chordGain * chord
                   + bassLevel * bassGain * cfg.bassWeight * bass + rhythmLevel * drumGain * cfg.drumWeight * drums;
            y = outLp.lp (y);
            if (model == 0)
                y = outHp.hp (y);
            for (int ch = 0; ch < out.getNumChannels(); ++ch)
                out.addSample (ch, i, y);
        }
    }

private:
    struct OnePole
    {
        float c = 1.0f, z = 0.0f;
        void set (double hz, double sr) { c = 1.0f - (float) std::exp (-juce::MathConstants<double>::twoPi * std::min (hz, sr * 0.45) / sr); }
        float lp (float x) { z += c * (x - z); return z; }
        float hp (float x) { return x - lp (x); }
    };

    // Oscilador amortiguado de doble T: par de polos (frecuencia, caída) excitado por el pulso de disparo; la puerta 4011
    // satura los primeros semiciclos (tanh)
    struct Ring
    {
        float b1 = 0.0f, b2 = 0.0f, in = 0.0f, y1 = 0.0f, y2 = 0.0f;
        void set (double hz, double tau, double sr)
        {
            const auto r = std::exp (-1.0 / (tau * sr)), w = juce::MathConstants<double>::twoPi * std::min (hz, sr * 0.45) / sr;
            b1 = (float) (2.0 * r * std::cos (w));
            b2 = (float) (-r * r);
            in = (float) std::sin (w); // pico de la respuesta al impulso ≈ amplitud del impulso
        }
        void strike (float a) { y1 += in * a; }
        float tick()
        {
            const auto y = b1 * y1 + b2 * y2;
            y2 = y1;
            y1 = y;
            return std::tanh (y);
        }
    };

    // Constantes de cada modelo (User/Omnichord/CIRCUIT.md; [calc] calculado de valores leídos, [meas] medido, [est] estimado)
    struct ModelConfig
    {
        int channels = 13;
        float wiperMax = 1.96f;               // V: OM-27 12 V × 2k / 6,7k = 3,58; OM-84 10 V × 2k / 10,2k = 1,96 [calc]
        std::array<float, 13> weight {};      // 33k / R de salida de cada canal [read]
        float chordThreshold = 0.30f;         // fracción de la carga a la que corta el transistor de puerta [calc]
        float chordAttack = 1.0f;             // coeficiente por muestra (1 = instantáneo)
        double chordReleaseTau = 0.20, bassTau = 0.18;
        float bassWeight = 1.0f, drumWeight = 1.0f; // nivel del bajo y de la batería respecto al OM-84
    };

    void configure (int m)
    {
        const auto sr = sampleRate;
        cfg = {};
        if (m == 0)
        {
            // OM-27: 12 canales (el sensor 13 es MEMORY STOP); R13-R15 33k, R16-R18 24k, R19-R21 18k, R22-R24 10k
            cfg.channels = 12;
            cfg.wiperMax = 3.58f;
            for (int z = 0; z < 12; ++z)
                cfg.weight[(size_t) z] = 33.0f / (z < 3 ? 33.0f : z < 6 ? 24.0f : z < 9 ? 18.0f : 10.0f);
            cfg.chordThreshold = 6.6f / 11.4f; // 0,6 V × 2420 / 220 = 6,6 V sobre 11,4 V: corta a los 0,11 s
            cfg.bassTau = 0.33;               // 0,47 µF × (1 MΩ ‖ 2,42 MΩ): corta a los 0,18 s
            // Bajo y acorde entran al mismo nodo de CHORD VOLUME: su relación la fija el aparato. En la grabación del OM-27
            // (User/Omnichord/rec, om27_yatr, 190-196 s, Si mayor) la fundamental del bajo (B2) está +11,3 / +11,7 / +12,6 dB
            // sobre el D#4 del acorde (ventanas de 1 s); la emulación con ganancia 1 daba +0,6 dB: +11,1 dB [meas]
            cfg.bassWeight = 3.59f;
            // Batería: sin pasaje medible en la grabación; al mismo nivel relativo al acorde que en el OM-84 (-0,5 dB): de -25,1
            // a -21,3 LUFS con el acorde a -20,8, +3,8 dB [est]
            cfg.drumWeight = 1.55f;
            // Arpa: banda centrada hacia 330 Hz (paso alto 200, paso bajo 600 y 2000 Hz; ajuste a la tabla simulada)
            harpHp.set (200.0, sr); harpLp1.set (600.0, sr); harpLp2.set (2000.0, sr);
            outLp.set (2100.0, sr);   // etapa mezcladora: 470 pF de Miller [sim]
            outHp.set (125.0, sr);    // 0,01 µF de acoplo [sim]
            rings[0].set (89.0, 0.10, sr);   // BD: polo 100..78 Hz según el trimmer [calc]; caída [est]
            rings[1].set (285.0, 0.04, sr);  // SD (tono): 315..254 Hz [calc]
            rings[2].set (2000.0, 0.025, sr); // CL: 2121..1895 Hz [calc]
            drumMix = { 1.0f, 100.0f / 560.0f, 100.0f / 470.0f, 0.5f }; // BD 100k, SD 560k, CL 470k, ruido 100k × trimmer ~0,5
            cyTau = 0.022; // 0,047 µF × 1 MΩ = 47 ms en la base; audible ×0,47 como el HH (15 ms calc -> 7 ms meas) [est]
        }
        else
        {
            // OM-84: 13 canales; R1-R4 33k, R5-R7 24k, R8-R10 18k, R11-R13 10k
            cfg.channels = 13;
            cfg.wiperMax = 1.96f;
            for (int z = 0; z < 13; ++z)
                cfg.weight[(size_t) z] = 33.0f / (z < 4 ? 33.0f : z < 7 ? 24.0f : z < 10 ? 18.0f : 10.0f);
            cfg.chordThreshold = 1.33f / 4.4f; // 0,6 V / 0,45 sobre 4,4 V [calc]
            cfg.chordAttack = 1.0f - (float) std::exp (-1.0 / (0.010 * sr)); // carga por 10 kΩ: 10-15 ms
            cfg.bassTau = 0.18;
            // VOICE 2: paso alto 250 Hz, paso bajo 1 kHz (condensador del potenciómetro ilegible: 0,022 µF estimado del espectro)
            harpHp.set (250.0, sr); harpLp1.set (1000.0, sr); harpLp2.set (20000.0, sr);
            outLp.set (3500.0, sr);
            outHp.set (20.0, sr);
            rings[0].set (90.0, 0.10, sr);   // BD: medido ~90 Hz (mediana de 14 golpes)
            rings[1].set (262.0, 0.04, sr);  // SD (tono): 275..250 Hz [calc]
            rings[2].set (1800.0, 0.025, sr); // CL: medido 1800 Hz (mediana de 6)
            drumMix = { 1.0f, 220.0f / 560.0f, 220.0f / 470.0f, 0.5f }; // BD 220k
            cyTau = 0.010; // medido (mediana del pasaje de platillo, banda 9-15 kHz)
        }
        chordHp.set (190.0, sr); chordLp.set (1500.0, sr); // -3 dB a 190 Hz y 1,5 kHz [sim]
        bassLp.set (41.0, sr);   // 47 kΩ × 0,082 µF [calc]: -6 dB/octava en todo el rango (la escalera se integra)
        v1Hp.set (54.0, sr);     // 0,082 µF contra la polarización 150k ‖ 47k
        v1Lp.set (700.0, sr);    // 22 kΩ / 0,015 µF con el potenciómetro [calc]
        v1CtlCoef = 1.0f - (float) std::exp (-1.0 / (0.031 * sr));
        chordRelease = (float) std::exp (-1.0 / (cfg.chordReleaseTau * sr));
        bassRelease = (float) std::exp (-1.0 / (cfg.bassTau * sr));
        noiseHp.set (1600.0, sr); // acoplos de 0,001 µF [calc]
        hhCoef = (float) std::exp (-1.0 / (0.007 * sr)); // medido: τ 7 ms (mediana; 5-8 ms)
        cyCoef = (float) std::exp (-1.0 / (cyTau * sr));
        // Tanque 47 mH ‖ 3,3 nF = 12,78 kHz, Q ~12 [est]: biquad paso banda (RBJ, ganancia 0 dB en el centro); por encima de
        // 0,45 fs (fs < 28,4 kHz) se baja al límite
        const auto w0 = juce::MathConstants<double>::twoPi * std::min (12780.0, sr * 0.45) / sr, alpha = std::sin (w0) / (2.0 * 12.0);
        const auto a0 = 1.0 + alpha;
        tankB0 = (float) (alpha / a0);
        tankA1 = (float) (-2.0 * std::cos (w0) / a0);
        tankA2 = (float) ((1.0 - alpha) / a0);
    }

    static double noteHz (int note) { return 440.0 * std::exp2 ((note - 69) / 12.0) * KoniTuning::ratio (note); }

    // OM-27: error de afinación de los divisores enteros del M083 (478..253) frente a temperamento igual, por nota, centrado
    // (CIRCUIT.md 2.1, calculado de la tabla del datasheet): ±1,2 ct. OM-84: tabla de la ROM sin publicar -> temperamento igual
    double errorRatio (int note) const
    {
        static constexpr double cents[12] = { -0.62, 0.04, -1.23, -0.84, 1.16, -0.16, -0.63, -0.47, 0.08, 0.73, 1.12, 0.83 };
        return model == 0 ? std::exp2 (cents[((note % 12) + 12) % 12] / 1200.0) : 1.0;
    }

    float squareAt (double phase, double dt) const
    {
        if (dt >= 0.5) return 0.0f; // por encima de Nyquist: el filtro de salida no la deja pasar
        phase -= std::floor (phase);
        return oscillator (square, phase, dt);
    }

    // Toma de octava m (0 = ventana 54..65) de la cadena k: un borde de la cadena es un borde de todas sus octavas
    float tap (size_t k, int m) const
    {
        const auto mult = std::exp2 ((double) juce::jlimit (-2, 8, m) + 2.0);
        return squareAt (chainPhase[k] * mult, chainDt[k] * mult);
    }

    // Puerta de transistor: nada por debajo del umbral, todo a partir de un 20 % por encima (CIRCUIT.md 7)
    static float gate (float e, float threshold) { return juce::jlimit (0.0f, 1.0f, (e - threshold) / (0.2f * threshold)); }

    bool chordActive() const { return numChordKeys > 0 || latched; }

    void triggerDrum (int v, float vel)
    {
        switch (v)
        {
            case 0: rings[0].strike (2.5f * vel); break;
            case 1: rings[1].strike (2.5f * vel); hhEnv = std::max (hhEnv, vel); break; // el disparo del SD abre también el HH
            case 2: rings[2].strike (2.5f * vel); break;
            case 3: hhEnv = std::max (hhEnv, vel); break;
            case 4: cyEnv = std::max (cyEnv, vel); break;
            default: break;
        }
    }

    float renderDrums()
    {
        const auto bd = rings[0].tick(), sd = rings[1].tick(), cl = rings[2].tick();
        float hats = 0.0f;
        if (hhEnv + cyEnv > 1.0e-4f || std::abs (tankZ1) + std::abs (tankZ2) > 1.0e-6f)
        {
            const auto n = noiseHp.hp (noise.nextFloat() * 2.0f - 1.0f) * (hhEnv + cyEnv); // un VCA para los dos
            // Biquad paso banda (forma directa II transpuesta; b1 = 0, b2 = -b0)
            const auto y = tankB0 * n + tankZ1;
            tankZ1 = -tankA1 * y + tankZ2;
            tankZ2 = -tankB0 * n - tankA2 * y;
            hats = 4.0f * y; // el paso banda deja ~1/16 de la potencia del ruido blanco
            hhEnv *= hhCoef;
            cyEnv *= cyCoef;
        }
        return bd * drumMix[0] + sd * drumMix[1] + cl * drumMix[2] + hats * drumMix[3];
    }

    // Botones de acorde con el teclado MIDI, como en el panel: por debajo de Split la tecla es la columna (raíz) y la octava
    // la fila: la octava justo por debajo de Split = MAJOR, la siguiente = MINOR, la siguiente = 7TH; más abajo, nada.
    // Cada tecla guarda su botón al pulsarla (keyButton), así que soltarla funciona aunque Split cambie entre medias.
    void handleMidi (const juce::MidiMessage& m)
    {
        if (m.isNoteOn())
        {
            const auto n = m.getNoteNumber();
            if (n < split)
            {
                const auto row = (split - 1 - n) / 12; // 0 MAJOR, 1 MINOR, 2 7TH
                const auto column = n % 12;
                // OM-27: 9 columnas (Eb Bb F C G D A E B; esquema): C#, F# y G# no tienen botón
                const auto noButton = model == 0 && (column == 1 || column == 6 || column == 8);
                if (row > 2 || noButton || keyButton[(size_t) n] >= 0)
                    return;
                keyButton[(size_t) n] = column * 3 + row;
                rowsHeld[(size_t) column] |= 1u << row;
                rowStamp[(size_t) (column * 3 + row)] = columnStamp[(size_t) column] = ++stamp;
                ++numChordKeys;
                latched = false;
                updateChord (true);
            }
            else
            {
                pluck ((n - split) % 13, m.getFloatVelocity());
            }
        }
        else if (m.isNoteOff())
        {
            const auto n = m.getNoteNumber();
            if (const auto b = keyButton[(size_t) n]; b >= 0)
            {
                keyButton[(size_t) n] = -1;
                rowsHeld[(size_t) (b / 3)] &= ~(1u << (b % 3));
                --numChordKeys;
                if (numChordKeys > 0)
                    updateChord (false);
                else if (memory && model == 0)
                    latched = true; // MEMORY (SUS del AY-5-1317A): el último acorde se queda
                else
                    chordReleased();
            }
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            releaseButtons();
            latched = false;
            chordReleased();
            if (m.isAllSoundOff())
                reset();
        }
    }

    // Sin acorde: la voz de acordes y el bajo sostenido se sueltan; en el OM-27, CHORD NULL cortocircuita a la vez el nodo de
    // CHORD VOLUME (acorde y bajo)
    void chordReleased()
    {
        chordDrive = bassDrive = false;
        if (model == 0)
            chordEnv = bassEnv = 0.0f;
    }

    void releaseButtons()
    {
        numChordKeys = 0;
        keyButton.fill (-1);
        rowsHeld.fill (0u);
    }

    // Acorde de los botones pulsados. Columna: la última pulsada que sigue con algún botón (en el teclado MIDI se pueden
    // pulsar dos columnas; el AY-5-1317A del OM-27 da prioridad fija a la tecla más alta, con Do mayor la primera, según su
    // datasheet: aquí manda la más reciente, más útil al tocar). Tipo por las filas de esa columna:
    //  - OM-84 (manual, p. 7; vídeo de Jorb 04:19-05:13; Omni-84): una fila = mayor, menor o 7; MAJOR + 7TH = maj7,
    //    MINOR + 7TH = m7, MAJOR + MINOR = dim, las tres = aug.
    //  - OM-27: solo una fila (el AY-5-1317A da mayor, menor y 7; manda la última pulsada).
    // Voicings (Omni-84, 84 acordes; esquema del OM-27: la 7ª sustituye a la 5ª en la misma cadena): 7, m7 y maj7 sin quinta;
    // dim 0, 3, 9; aug 0, 4, 8.
    void updateChord (bool pressed)
    {
        int column = -1;
        for (int c = 0; c < 12; ++c)
            if (rowsHeld[(size_t) c] != 0 && (column < 0 || columnStamp[(size_t) c] > columnStamp[(size_t) column]))
                column = c;
        if (column < 0)
            return;
        auto rows = rowsHeld[(size_t) column];
        if (model == 0) // OM-27: una sola fila
        {
            int row = -1;
            for (int r = 0; r < 3; ++r)
                if ((rows >> r) & 1u && (row < 0 || rowStamp[(size_t) (column * 3 + r)] > rowStamp[(size_t) (column * 3 + row)]))
                    row = r;
            rows = 1u << row;
        }
        constexpr unsigned major = 1, minor = 2, seventh = 4;
        std::array<int, 3> iv { 0, 4, 7 };                                      // mayor
        switch (rows)
        {
            case minor:                    iv = { 0, 3, 7 };  break;           // menor
            case seventh:                  iv = { 0, 4, 10 }; break;           // 7 (sin quinta)
            case major | seventh:          iv = { 0, 4, 11 }; break;           // maj7 (sin quinta)
            case minor | seventh:          iv = { 0, 3, 10 }; break;           // m7 (sin quinta)
            case major | minor:            iv = { 0, 3, 9 };  break;           // dim
            case major | minor | seventh:  iv = { 0, 4, 8 };  break;           // aug
            default: break;
        }

        chordRoot = column;
        chordIntervals = iv;
        // Por función, sin ordenar: [0] raíz, [1] 3ª, [2] 5ª o 7ª, cada una en la ventana F#3..F4 (MIDI 54..65): las 84
        // secuencias del Omni-84 (muestreado de un OM-84), un OM-84 tocado zona a zona (Do mayor = C4 E4 G3 ...) y 6 acordes
        // medidos en un OM-27 (CIRCUIT.md 3.1). Las cadenas no se reinician: cambia su frecuencia, no su fase
        for (int k = 0; k < 3; ++k)
            chordNotes[(size_t) k] = 54 + ((column + iv[(size_t) k] - 6 + 24) % 12);

        if (pressed)
        {
            chordDrive = ! (autoBass && rhythmRunning); // con AUTO BASS y ritmo, la voz de acordes solo suena en los golpes
            if (autoBass && ! rhythmRunning)
                startBass ('r'); // sin ritmo: el bajo suena una vez al pulsar el acorde (supuesto: el aparato con el ritmo parado)
        }
        if (! autoBass && model == 0)
        {
            startBass ('r'); // OM-27, AUTO-BASS CHORD en "chord": raíz sostenida, sigue al acorde. OM-84 CHORD ONLY: sin bajo
            bassDrive = true;
        }
    }

    // Placa: zona z (0 la grave). En el OM-27 la 13.ª es MEMORY STOP (RES del AY-5-1317A): suelta el acorde memorizado
    void pluck (int zone, float velocity)
    {
        if (zone >= cfg.channels)
        {
            if (latched)
            {
                latched = false;
                chordReleased();
            }
            return;
        }
        // Toque: el escalón pasa por dos condensadores iguales en serie, la envolvente salta a (V - 0,6) / 2; la resistencia de
        // la piel fija V (OM-84 y OM-27 desde el n.º de serie 16501): la velocidad hace de contacto. 12 V -> 5,7 V
        auto& e = env[(size_t) zone];
        e = std::max (e, (12.0f * velocity - 0.6f) * 0.5f);
    }

    void startBass (char c)
    {
        // OM-27: MUX OUT del AY-5-1317A, raíz en la ventana 54..65 y su octava baja, los otros elementos subiendo desde la
        // raíz (datasheet); medido en 8 raíces (CIRCUIT.md 8.1). OM-84: una cuadrada del MCU, raíz en C2..B2 (medido C2, C#2,
        // D2, D#2, E2, F2, G2 con su quinta en om84_jorb 460-520 s; F#..B sin pasaje propio, pero en los 28 min de la
        // grabación no hay graves por debajo de C2: A#1 y B1 en 4 ventanas de 0,25 s, C2 en 266) y la quinta por encima. 'R' (raíz una octava abajo) no existe en los aparatos: extra de los
        // patrones propios
        const auto r = model == 0 ? 54 + ((chordRoot - 6 + 12) % 12) - 12 : 36 + chordRoot;
        switch (c)
        {
            case 'R': bassNote = r - 12; break;
            case 'f': bassNote = r + 7; break;
            case 't': bassNote = r + chordIntervals[1]; break;
            default:  bassNote = r; break;
        }
        bassEnv = 1.0f;
    }

    // Ganancias de cada bloque (OM-84, mandos por defecto; stems medidos con ponderación K, 2026-12-07). Referencia: la
    // grabación del OM-84 de User/Omnichord/rec (om84_jorb) da arpa -26,8, acorde solo -28,2, bajo -26,9 y ritmo con acorde y
    // bajo -26,8 LUFS: los bloques a ±1,4 dB entre sí (posición de los mandos del aparato desconocida: orienta, no fija).
    // El arpa conserva el nivel de la versión anterior (-18,1 LUFS, al que están ajustados los presets); acorde, bajo y
    // batería suben a -19,5 / -20,5 / -20,0 LUFS (antes -34,1 / -26,2 / -27,8: demasiado bajos frente a la placa). El bajo, 2 dB por
    // debajo: casi toda su energía está bajo 100 Hz, la ponderación K la cuenta poco y a -18,5 LUFS ya picaba a -1,9 dBFS.
    // VOICE 1: igual sonoridad que VOICE 2 con el mismo mando (medido +6,1 dB con ganancia 1: 0,473 × 10^(-6,1/20))
    static constexpr float harpGain = 0.473f, voice1Gain = 0.234f, chordGain = 0.946f, bassGain = 2.24f, drumGain = 0.912f;
    static constexpr int bassVoice = 100, chordVoice = 101; // pseudo-voces de los golpes de patrón

    double sampleRate = 44100.0;
    ModelConfig cfg;
    StepClock clock;
    juce::Random noise { 1 };
    int rhythm = -2, rhythm2 = -2, split = 60, harpOctave = 0, lastZone = -1;
    bool rhythmRunning = false, autoBass = true, memory = false, latched = false;
    bool rhythmStopped = false; // PANIC: sin ritmo hasta la siguiente nota u otra elección de ritmo
    int stopRhythmSel = -100;   // ritmos elegidos al parar por PANIC (-100: por leer en el primer bloque)
public:
    // Play del panel tras un PANIC (hilo de la UI -> audio) y estado parado para el botón Play / Stop (audio -> UI)
    std::atomic<bool> resumeRhythm { false }, rhythmStoppedShown { false };
private:
    std::atomic<long long> stepCount { -1 };
    // Botones de acorde: el de cada tecla MIDI (columna * 3 + fila, -1 ninguno), filas pulsadas por columna (bit 0 MAJOR,
    // 1 MINOR, 2 7TH) y marcas de orden de pulsación (columna más reciente; fila más reciente en el OM-27)
    std::array<int, 128> keyButton = [] { std::array<int, 128> a {}; a.fill (-1); return a; }();
    std::array<unsigned, 12> rowsHeld {}, columnStamp {};
    std::array<unsigned, 36> rowStamp {};
    unsigned stamp = 0;
    int model = 1; // omniModel: 0 OM-27, 1 OM-84
    int numChordKeys = 0, chordRoot = 0, bassNote = 48;
    std::array<int, 3> chordIntervals { 0, 4, 7 }, chordNotes { 60, 64, 55 }; // Do mayor por función (raíz, 3ª, 5ª)
    std::array<double, 3> chainPhase {}, chainDt {};
    std::array<float, 13> env {}; // tensión del condensador de envolvente de cada canal (V)
    double bassPhase = 0.0, v1LfoPhase = 0.0;
    float chordEnv = 0.0f, bassEnv = 0.0f, chordRelease = 0.0f, bassRelease = 0.0f;
    bool chordDrive = false, bassDrive = false;
    OnePole harpHp, harpLp1, harpLp2, v1Hp, v1Lp, chordHp, chordLp, bassLp, outLp, outHp, noiseHp;
    float v1Ic1 = 0.0f, v1Ic2 = 0.0f, v1Ctl = 0.0f, v1CtlCoef = 0.0f, v1G = 0.1f, v1K = 0.25f, v1A1 = 1.0f;
    std::array<Ring, 3> rings {};
    std::array<float, 4> drumMix {};
    double cyTau = 0.010;
    float hhEnv = 0.0f, cyEnv = 0.0f, hhCoef = 0.0f, cyCoef = 0.0f;
    float tankB0 = 0.0f, tankA1 = 0.0f, tankA2 = 0.0f, tankZ1 = 0.0f, tankZ2 = 0.0f;
    float bendCoef = 1.0f, bendSmoothed = 0.0f;
};
