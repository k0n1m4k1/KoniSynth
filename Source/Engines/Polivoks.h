// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

//==============================================================================
// Formanta Polivoks (1982, V. Kuzmin): duofónico, 2 VCO de 5 formas (32'..2'), el VCO2 modula en FM al VCO1, portamento solo en
// el VCO1, ruido, mezclador que satura el filtro, SVF de 2 polos LP/BP, 2 ADSR con modo de repetición AD, LFO de 4 formas.
// Fuentes (cada dato en ≥2): manual soviético (archive.org synthmanual-polivoks-owners-manual), Sound On Sound (Polivoks Pro),
// Wikipedia, vintagesynth, modularsynthesis.com (VCF de Kuzmin), North Coast Synthesis (SVF), monosounds (Duovox).
// Filtro: integradores = op-amps К140УД12 (µA776) sin condensador externo: su par diferencial y la compensación interna forman un
// integrador OTA-C, dv/dt = (I/Cc)·tanh(vd/2VT): en pequeña señal ω = I/(2VT·Cc) (corte LINEAL en Hz con la corriente, sin
// seguimiento de teclado), en gran señal limitado por slew rate. Normalizado a 2VT: y' = ω·tanh(x) (derivación del agente de
// investigación, no publicada). SVF: bp' = ω·tanh(x - lp - k·bp), lp' = ω·tanh(bp); resonancia sin limitador (autooscila con
// forma casi cuadrada). Entrada atenuada ≈1:48 (sierra de 10 Vpp): el mezclador lleva el filtro a la rodilla de la tanh.
// Rango del corte de fábrica: 100 Hz - 10 kHz. Deriva de los VCO: ±0,5 % en 4 h (≈ ±8,6 cents, especificación del manual).
// Esquema de servicio (ruskeys.net, "ЭМС Поливокс", hojas polcxem1..18; User/Polivoks/HARDWARE.md §10): de él salen, con el
// cálculo en cada sitio, el rango y las formas del LFO (hoja 15), los tiempos y la curva de las envolventes (hojas 13, 14 y 3),
// el rango del glide (hojas 16 y 6) y la ley exponencial del control del filtro (hoja 14: V1 КТ315Г con R2 3 kΩ entre base y
// emisor convierte la corriente sumada en I_set de los К140УД12: ω ∝ I_set, pero I_set ∝ exp(I·R2/VT), 5,98 µA/octava a 27 °C).
// La frecuencia del integrador sigue lineal con I_set; la ley del control es exponencial. Aplicada al LFO; la envolvente y el
// pedal (pvPedal) siguen en Hz (sus parámetros están en Hz: cambiar la ley queda propuesto, HARDWARE.md §8).
// Estimado (sin dato del original): anchos de los dos pulsos (25 % y 10 %; en el aparato los fijan los trimmers R59-R61 y
// R82-R84 de 22 kΩ, hoja 6, sin valor de ajuste publicado), profundidad del LFO a los VCO y al VCA y de la FM (la escala en
// µA/octava de los VCO no se puede fijar con las hojas legibles), distorsión de cruce a corriente baja (observada por Kuzmin).
// Calculado a 4× de sobremuestreo (juce::dsp::Oversampling, IIR de media banda) por la no linealidad.
// Poly (pvPoly, apagado por defecto; el aparato es duofónico): hasta kMaxVoices voces completas (struct Voice: los dos VCO en
// la nota de la voz, como en Mono, su filtro, sus envolventes, su glide y su deriva), con los mismos mandos. LFO y ruido,
// comunes. Mono y Duo siguen el camino de siempre (render idéntico); Poly, renderPoly, con un sobremuestreador de un canal
// por voz que solo se procesa si la voz suena en el trozo (uno de 8 canales procesaba los 8 en su 2.ª etapa: JUCE
// getProcessedSamples devuelve el búfer entero; medido, +0,48 % de un núcleo con una sola nota).

struct PolivoksEngine
{
    // Aleatoriedad reproducible (Dsp/RandomClock.h): el procesador la resiembra en cada anclaje del transporte
    void reseed (juce::int64 seed) { rng.setSeed (seed); }

    void prepare (double sr)
    {
        sampleRate = sr;
        oversampling = std::make_unique<juce::dsp::Oversampling<float>> (1, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
        oversampling->initProcessing ((size_t) kChunk);
        // Poly: el mismo sobremuestreo (misma latencia), uno por voz
        for (auto& os : polyOversampling)
        {
            os = std::make_unique<juce::dsp::Oversampling<float>> (1, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
            os->initProcessing ((size_t) kChunk);
        }
        mix.setSize (1, kChunk);
        polyMix.setSize (kMaxVoices, kChunk);
        // Ruido de control del LFO (hoja 15): paso alto C1 0,01 µF / R2 100 kΩ (159,2 Hz) y la red C4 10 nF, R7 82 kΩ, C5 10 nF,
        // R8 100 kΩ: H(s) = s·R8C4 / (s²·R7C4·R8C5 + s·(R7C4 + R8C5 + R8C4) + 1), polos reales en 63,9 Hz y 483,4 Hz
        noiseHp1 = std::exp (-juce::MathConstants<double>::twoPi * 159.2 / sr);
        noiseHp2 = std::exp (-juce::MathConstants<double>::twoPi * 63.9 / sr);
        noiseLp = std::exp (-juce::MathConstants<double>::twoPi * 483.4 / sr);
        // Nivel: el esquema rotula la salida de A3 con ±1,5 V (= el umbral Vt del triángulo, la unidad del LFO); con pico ≈ 3σ,
        // σ = 1/3. Ganancia exacta del filtro digital: σ_salida² = σ_entrada² · Σ h[n]² (respuesta al impulso, 0,5 s)
        noiseGain = 1.0;
        reset();
        double energy = 0.0;
        for (int i = 0; i < (int) (0.5 * sr); ++i)
        {
            const auto h = filterControlNoise (i == 0 ? 1.0 : 0.0);
            energy += h * h;
        }
        noiseGain = (1.0 / 3.0) / std::sqrt (energy / 3.0); // ruido uniforme ±1 a la entrada: σ² = 1/3
        reset();
    }

    void reset()
    {
        numHeld = 0;
        for (size_t k = 0; k < voices.size(); ++k)
            voices[k].reset (k);
        lfoPhase = 0.0;
        lfoValue = 0.0;
        nHp1x = nHp1y = nHp2x = nHp2y = nLpY = 0.0;
        if (oversampling) oversampling->reset();
        resetPolyOversampling();
    }

    // input: la entrada de audio en mono (Input Gain ya aplicado), una muestra por muestra de out; nullptr = silencio
    void render (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const Params& p, const float* input)
    {
        updatePolyMode (p);
        if (polyOn)
        {
            renderPoly (out, midi, p, input);
            return;
        }
        const auto numSamples = out.getNumSamples();
        auto midiIt = midi.cbegin();
        for (int start = 0; start < numSamples; start += kChunk)
        {
            const auto n = std::min (kChunk, numSamples - start);
            auto* m = mix.getWritePointer (0);
            for (int i = 0; i < n; ++i)
            {
                for (; midiIt != midi.cend() && (*midiIt).samplePosition <= start + i; ++midiIt)
                    handleMidi ((*midiIt).getMessage());
                m[i] = voiceSample (p, cutoffHz[0][(size_t) i], amp[0][(size_t) i], input != nullptr ? input[start + i] : 0.0f);
            }
            lfoOut.store ((float) lfoValue, std::memory_order_relaxed);
            // Filtro a 4×: el corte de cada muestra base se interpola linealmente entre muestras sobremuestreadas
            juce::dsp::AudioBlock<float> block (mix.getArrayOfWritePointers(), 1, (size_t) n);
            auto up = oversampling->processSamplesUp (block);
            filterChannel (p, voices[0], up.getChannelPointer (0), cutoffHz[0], n);
            oversampling->processSamplesDown (block);
            for (int i = 0; i < n; ++i)
            {
                const auto y = 0.22f * m[i] * amp[0][(size_t) i];
                for (int c = 0; c < out.getNumChannels(); ++c)
                    out.addSample (c, start + i, y);
            }
        }
    }

    int latency() const { return oversampling ? (int) std::lround (oversampling->getLatencyInSamples()) : 0; }

    // Valor del LFO al final del último trozo (-1..1), para el LED del МОДУЛЯТОР en el panel (UI/PolivoksPanel.h)
    std::atomic<float> lfoOut { 0.0f };

private:
    static constexpr int kChunk = 256;
    static constexpr int kMaxVoices = 8; // tope de pvVoices
    static constexpr double kRail = 1.03;
    // Envolventes (hojas 13 y 14): el condensador (5 µF, C1 del filtro y C4 del VCA) se carga en el ataque desde +12,5 V (V9 /
    // V10 КТ361 saturado) y el ataque termina en el pico rotulado de +6 V: objetivo 12,5 / 6 = 2,083 veces el pico. Subida RC
    // truncada: tiempo hasta el pico = τ·ln(12,5 / 6,5) = 0,654·τ, pendiente final el 52 % de la inicial
    static constexpr double kAttackTarget = 12.5 / 6.0;
    // LFO (hoja 15): comparador A5 (salida ±12 V) con R13 100 kΩ / R14 15 kΩ: umbrales ±Vt = ±12·15/115 = ±1,565 V. C7 se
    // carga hacia ±12 V entre ±Vt: tramos RC hacia ±Tn = ±12 / 1,565 = ±7,667 (en unidades de Vt), con ln((Tn+1)/(Tn-1)) =
    // ln(1,3) por semiperiodo
    static constexpr double kLfoTarget = 12.0 / (12.0 * 15.0 / 115.0);
    static constexpr double kLfoSegment = 0.26236426446749106; // ln((Tn + 1) / (Tn - 1)) = ln(1,3), Tn = 23/3
    // Cuadrada: la salida de A5 por el diodo V6 (КД521, ≈0,6 V) y R16 100 kΩ / R17 15 kΩ a A7: (12 - 0,6)·15/115 = 1,487 V en el
    // semiperiodo positivo y 0 V en el negativo (rotulado "+1,5 В / 0 В"): unipolar, 0,950·Vt
    static constexpr double kLfoSquareHigh = (12.0 - 0.6) * 15.0 / 115.0 / (12.0 * 15.0 / 115.0);
    // LFO al filtro (hojas 3 y 14): el bus del LFO (±1,565 V) entra por R86 100 kΩ al nodo de suma del control, que convierte
    // V1 con R2 3 kΩ: 1 octava = VT·ln2 / R2 = 17,93 mV / 3 kΩ = 5,976 µA (27 °C). A fondo: 15,65 µA = ±2,619 octavas.
    // Medido en polivoks2.mp3 (ruskeys, 11,55-12,55 s): barrido de 4,06 octavas pico a pico (±2,03 ≤ ±2,62); fracción del
    // tiempo por encima de la media aritmética / geométrica de los extremos 0,15 / 0,25, más cerca de lo que da un triángulo con
    // ley exponencial (0,23 / 0,50) que con ley lineal en Hz (0,50 / 0,80)
    static constexpr double kLfoVcfOctaves = 2.619;
    // Bus de Poly [E: supuesto de diseño, la regla del VL-1 y del Minimoog]: lineal hasta 2 veces el pico de una nota y por
    // encima una rodilla tanh hacia 4 veces, sin escalón. Pico de una nota con los mandos por defecto, a la salida del motor
    // (0,22 · filtro · VCA): 0,235 (medido con KoniBench, C3 a velocidad 100, preset Init del motor)
    static constexpr double kNotePeak = 0.235;

    struct Env
    {
        int stage = 0;       // 0 parado, 1 A, 2 D, 3 S, 4 R
        double level = 0.0;
    };

    // Una voz: lo que en el aparato es único (VCO, filtro, envolventes, glide, deriva) y en Poly se repite por voz
    struct Voice
    {
        double phase1 = 0.0, phase2 = 0.0, glideHz = 0.0, lp = 0.0, bp = 0.0;
        double driftPhase1 = 0.17, driftPhase2 = 0.61;
        Env fEnv, aEnv;
        int note = -1;          // Poly: nota de la voz (-1 libre); se conserva durante la liberación
        bool keyDown = false;   // Poly: su tecla sigue pulsada
        juce::uint32 age = 0;   // Poly: orden de llegada (se roba la más antigua)

        // Fases de deriva distintas por voz (las de la voz 0, las de siempre): cada voz desafina a su ritmo
        void reset (size_t k)
        {
            phase1 = phase2 = 0.0;
            glideHz = 0.0;
            lp = bp = 0.0;
            fEnv = {};
            aEnv = {};
            note = -1;
            keyDown = false;
            const auto frac = [] (double x) { return x - std::floor (x); };
            driftPhase1 = k == 0 ? 0.17 : frac (0.17 + 0.37 * (double) k);
            driftPhase2 = k == 0 ? 0.61 : frac (0.61 + 0.23 * (double) k);
        }
        bool active (bool keyOn) const { return keyDown || (keyOn && note >= 0) || aEnv.stage != 0; }
    };

    static double crossover (double y, double dead)
    {
        const auto a = std::abs (y) - dead;
        return a > 0.0 ? std::copysign (a, y) : 0.0;
    }

    static double polyBus (double y)
    {
        const auto knee = 2.0 * kNotePeak, limit = 4.0 * kNotePeak;
        const auto a = std::abs (y);
        if (a <= knee) return y;
        return std::copysign (knee + (limit - knee) * std::tanh ((a - knee) / (limit - knee)), y);
    }

    // Poly: al cambiar de modo, las teclas se sueltan. Al entrar, la voz 0 acaba su liberación en Poly (con su nota); al
    // salir, solo suena la voz 0 y las demás se vacían (sin colas pendientes al volver). Al bajar Voices, las que sobran
    // terminan su liberación y ya no reciben teclas
    void updatePolyMode (const Params& p)
    {
        if (const auto poly = p.pvPoly->load() > 0.5f; poly != polyOn)
        {
            polyOn = poly;
            numHeld = 0;
            for (size_t k = 0; k < voices.size(); ++k)
            {
                auto& v = voices[k];
                v.keyDown = false;
                if (poly && k == 0 && v.aEnv.stage != 0)
                    v.note = lastNote;
                else if (! poly && k > 0)
                    v.reset (k);
            }
            if (poly) resetPolyOversampling();
            if (! poly && oversampling) oversampling->reset();
        }
        if (const auto n = polyOn ? juce::jlimit (2, kMaxVoices, (int) p.pvVoices->load()) : 1; n != activeVoices)
        {
            for (auto k = (size_t) n; k < voices.size(); ++k)
                voices[k].keyDown = false;
            activeVoices = n;
        }
    }

    // SVF a 4× de una voz sobre su canal sobremuestreado (n muestras base)
    void filterChannel (const Params& p, Voice& v, float* u, const std::array<double, kChunk>& cutoff, int n) const
    {
        const auto bpMode = (int) p.pvFilterMode->load() == 1;
        const auto k = 2.0 - 2.05 * (double) p.pvReso->load(); // 2 (sin resonancia) .. -0,05 (autooscilación)
        const auto osRate = sampleRate * 4.0;
        auto lp = v.lp, bp = v.bp;
        for (int i = 0; i < n * 4; ++i)
        {
            const auto base = i >> 2;
            const auto w = juce::MathConstants<double>::twoPi * cutoff[(size_t) base] / osRate;
            // Distorsión de cruce de la etapa de salida a corriente baja: zona muerta que crece al bajar el corte (estimada)
            const auto dead = 0.015 * std::min (1.0, 200.0 / cutoff[(size_t) base]);
            const auto x = (double) u[i];
            const auto hp = x - lp - k * bp;
            // Raíles de salida de los op-amps: con la entrada saturada, cada integrador sube a ±ω y la autooscilación vale
            // inversamente proporcional al raíl A; A = 1,03 la deja en el corte (calibrado midiendo: el clon autooscila siguiendo el corte)
            bp = juce::jlimit (-kRail, kRail, bp + w * crossover (std::tanh (hp), dead));
            lp = juce::jlimit (-kRail, kRail, lp + w * crossover (std::tanh (bp), dead));
            u[i] = (float) (bpMode ? bp : lp);
        }
        v.lp = lp;
        v.bp = bp;
    }

    void resetPolyOversampling()
    {
        for (auto& os : polyOversampling)
            if (os) os->reset();
    }

    // Poly: cada voz con su canal y su sobremuestreador; solo se procesan las voces que suenan en el trozo, y la suma pasa
    // por el bus
    void renderPoly (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const Params& p, const float* input)
    {
        const auto numSamples = out.getNumSamples();
        auto midiIt = midi.cbegin();
        for (int start = 0; start < numSamples; start += kChunk)
        {
            const auto n = std::min (kChunk, numSamples - start);
            std::array<bool, kMaxVoices> ran {}; // voces que suenan en algún momento del trozo
            for (int i = 0; i < n; ++i)
            {
                for (; midiIt != midi.cend() && (*midiIt).samplePosition <= start + i; ++midiIt)
                    handleMidi ((*midiIt).getMessage());
                // ВКЛ. (KEY ON) en Poly: como un pedal de sostenido; al encenderlo sin nada sonando, la última nota en una voz
                const auto keyOn = p.pvKeyOn->load() > 0.5f;
                if (keyOn && ! keyOnBefore && std::none_of (voices.begin(), voices.end(), [keyOn] (const Voice& v) { return v.active (keyOn); }))
                {
                    auto& v = voices[0];
                    v.note = lastNote;
                    v.fEnv.stage = v.aEnv.stage = 1;
                }
                keyOnBefore = keyOn;
                lfoStep (p);
                const auto noise = rng.nextFloat() * 2.0f - 1.0f; // ruido común: un solo generador para todas las voces
                const auto ext = input != nullptr ? input[start + i] : 0.0f;
                for (int k = 0; k < kMaxVoices; ++k)
                {
                    auto& v = voices[(size_t) k];
                    auto* m = polyMix.getWritePointer (k);
                    if (! v.active (keyOn))
                    {
                        m[i] = 0.0f;
                        amp[(size_t) k][(size_t) i] = 0.0f;
                        cutoffHz[(size_t) k][(size_t) i] = 1000.0;
                        continue;
                    }
                    ran[(size_t) k] = true;
                    const auto note = v.note >= 0 ? v.note : lastNote;
                    m[i] = voiceCore (p, v, note, note, v.keyDown || keyOn, noise, ext, cutoffHz[(size_t) k][(size_t) i], amp[(size_t) k][(size_t) i]);
                    if (! v.keyDown && ! keyOn && v.aEnv.stage == 0)
                        v.note = -1; // liberación acabada: voz libre
                }
            }
            lfoOut.store ((float) lfoValue, std::memory_order_relaxed);
            if (std::none_of (ran.begin(), ran.end(), [] (bool r) { return r; }))
                continue;
            for (int k = 0; k < kMaxVoices; ++k)
            {
                if (! ran[(size_t) k]) continue;
                juce::dsp::AudioBlock<float> block (polyMix.getArrayOfWritePointers() + k, 1, (size_t) n);
                auto up = polyOversampling[(size_t) k]->processSamplesUp (block);
                filterChannel (p, voices[(size_t) k], up.getChannelPointer (0), cutoffHz[(size_t) k], n);
                polyOversampling[(size_t) k]->processSamplesDown (block);
            }
            for (int i = 0; i < n; ++i)
            {
                double y = 0.0;
                for (int k = 0; k < kMaxVoices; ++k)
                    if (ran[(size_t) k])
                        y += 0.22 * polyMix.getReadPointer (k)[i] * amp[(size_t) k][(size_t) i];
                const auto s = (float) polyBus (y);
                for (int c = 0; c < out.getNumChannels(); ++c)
                    out.addSample (c, start + i, s);
            }
        }
    }

    // ADSR RC con modo de repetición AD mientras la tecla está pulsada ("многократный"). Cada tiempo es la constante τ = R·C del
    // esquema: el ataque sube hacia kAttackTarget y se corta en el pico; la caída va hacia el pedestal y la liberación hacia 0
    void envStep (Env& e, double a, double d, double s, double r, bool loop, bool gate)
    {
        const auto coef = [this] (double t) { return 1.0 - std::exp (-1.0 / (std::max (0.0005, t) * sampleRate)); };
        switch (e.stage)
        {
            case 1: e.level += coef (a) * (kAttackTarget - e.level); if (e.level >= 1.0) { e.level = 1.0; e.stage = 2; } break;
            case 2:
            {
                const auto target = loop ? 0.0 : s;
                e.level += coef (d) * (target - e.level);
                if (loop && e.level < 0.01) e.stage = 1;      // repetición AD
                else if (! loop && std::abs (e.level - s) < 1.0e-4) e.stage = 3;
                break;
            }
            case 3: e.level = s; break;
            case 4: e.level += coef (r) * (0.0 - e.level); if (e.level < 1.0e-5) { e.level = 0.0; e.stage = 0; } break;
            default: break;
        }
        if (! gate && (e.stage == 1 || e.stage == 2 || e.stage == 3)) e.stage = 4;
    }

    void handleMidi (const juce::MidiMessage& m)
    {
        if (polyOn)
        {
            polyMidi (m);
            return;
        }
        if (m.isNoteOn())
        {
            if (numHeld < (int) held.size())
                held[(size_t) numHeld++] = m.getNoteNumber();
            voices[0].fEnv.stage = voices[0].aEnv.stage = 1; // disparo múltiple: cada tecla nueva reinicia las envolventes (supuesto)
        }
        else if (m.isNoteOff())
        {
            int j = 0;
            for (int k = 0; k < numHeld; ++k)
                if (held[(size_t) k] != m.getNoteNumber()) held[(size_t) j++] = held[(size_t) k];
            numHeld = j;
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            numHeld = 0;
            if (m.isAllSoundOff()) reset();
        }
    }

    // Poly: una voz por tecla. Tecla ya sonando: esa voz vuelve a disparar sus envolventes (como cada tecla nueva en Mono); si
    // no, una voz libre; si no hay, la soltada más antigua y, si todas están pulsadas, la más antigua (robo). Solo las
    // activeVoices primeras. Cada voz conserva su glide: se desliza desde la última nota que tocó
    void polyMidi (const juce::MidiMessage& m)
    {
        if (m.isNoteOn())
        {
            const auto note = m.getNoteNumber();
            const auto keyOn = keyOnBefore;
            Voice* target = nullptr;
            for (int k = 0; k < activeVoices && target == nullptr; ++k)
                if (voices[(size_t) k].keyDown && voices[(size_t) k].note == note) target = &voices[(size_t) k];
            for (int k = 0; k < activeVoices && target == nullptr; ++k)
                if (! voices[(size_t) k].active (keyOn)) target = &voices[(size_t) k];
            if (target == nullptr)
                for (const auto released : { true, false })
                {
                    for (int k = 0; k < activeVoices; ++k)
                    {
                        auto& v = voices[(size_t) k];
                        if ((! released || ! v.keyDown) && (target == nullptr || v.age < target->age)) target = &v;
                    }
                    if (target != nullptr) break;
                }
            target->note = note;
            target->keyDown = true;
            target->age = ++ageCounter;
            target->fEnv.stage = target->aEnv.stage = 1;
            lastNote = note;
        }
        else if (m.isNoteOff())
        {
            for (auto& v : voices)
                if (v.keyDown && v.note == m.getNoteNumber())
                    v.keyDown = false;
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            for (auto& v : voices)
                v.keyDown = false;
            if (m.isAllSoundOff()) reset();
        }
    }

    // Ruido de control del LFO ("Шум упр.", hoja 15): ruido de avalancha de V1 por C1/R2 (paso alto 159,2 Hz), A1 y A2, y la red
    // C4-R7-C5-R8 (paso alto 63,9 Hz y paso bajo 483,4 Hz, polos reales) antes de A3 (ganancia 1 + 560k/10k = 57). Sin
    // ganancia: la escala la pone noiseGain
    double filterControlNoise (double x)
    {
        nHp1y = noiseHp1 * (nHp1y + x - nHp1x);         nHp1x = x;
        nHp2y = noiseHp2 * (nHp2y + nHp1y - nHp2x);     nHp2x = nHp1y;
        nLpY = nHp2y + noiseLp * (nLpY - nHp2y);
        return nLpY;
    }

    // Formas del VCO: triángulo, sierra, cuadrada, pulso 25 %, pulso 10 % (anchos estimados)
    float vco (int wave, double ph, double dt) const
    {
        switch (wave)
        {
            case 0:  return oscillator (triangle, ph, dt);
            case 1:  return oscillator (saw, ph, dt);
            case 2:  return oscillator (square, ph, dt, 0.5f) / 0.7f;
            case 3:  return oscillator (square, ph, dt, 0.25f) / 0.7f;
            default: return oscillator (square, ph, dt, 0.10f) / 0.7f;
        }
    }

    // Rango Original (por defecto): los recorridos del aparato (Layout.h, PolivoksRange); Extended: el parámetro entero
    static double inRange (bool original, float v, float vMin, float vMax) { return (double) (original ? juce::jlimit (vMin, vMax, v) : v); }

    // LFO ("Модулятор", hoja 15), común a todas las voces, en unidades de Vt = 1,565 V: triángulo ±1 (tramos RC), cuadrada
    // unipolar 0..0,95, ruido de control filtrado (independiente de ЧАСТОТА) y S&H de ese ruido una vez por ciclo. Fase
    // 0..0,5: subida (salida de A5 alta), 0,5..1: bajada
    void lfoStep (const Params& p)
    {
        const auto original = p.pvRangeMode->load() < 0.5f;
        const auto lfoHz = inRange (original, p.pvLfoRate->load(), PolivoksRange::lfoRateMin, PolivoksRange::lfoRateMax);
        lfoPhase += lfoHz / sampleRate;
        const auto wrapped = lfoPhase >= 1.0;
        if (wrapped) lfoPhase -= 1.0;
        const auto noiseCtl = noiseGain * filterControlNoise (rng.nextFloat() * 2.0 - 1.0); // corre siempre: lo muestrea el S&H
        switch ((int) p.pvLfoWave->load())
        {
            case 0:
            {
                const auto rising = lfoPhase < 0.5;
                const auto decay = (kLfoTarget + 1.0) * std::exp (-kLfoSegment * (rising ? 2.0 * lfoPhase : 2.0 * lfoPhase - 1.0));
                lfoValue = rising ? kLfoTarget - decay : decay - kLfoTarget;
                break;
            }
            case 1:  lfoValue = lfoPhase < 0.5 ? kLfoSquareHigh : 0.0; break;
            case 2:  lfoValue = noiseCtl; break;
            // S&H: el FET V3 (КП303В) toma la salida de A3 durante el pulso de 0,2 ms que V4 saca de un flanco de la cuadrada
            default: if (wrapped) lfoValue = noiseCtl; break;
        }
    }

    // Mono / Duo: el teclado del aparato (la voz 0)
    float voiceSample (const Params& p, double& cutoffOut, float& ampOut, float ext)
    {
        auto& v = voices[0];
        // ВКЛ. (KEY ON, manual p. 14): como una tecla pulsada; al encenderlo arrancan las envolventes sobre la última nota
        const auto keyOn = p.pvKeyOn->load() > 0.5f;
        if (keyOn && ! keyOnBefore && numHeld == 0)
            v.fEnv.stage = v.aEnv.stage = 1;
        keyOnBefore = keyOn;
        const auto gate = numHeld > 0 || keyOn;
        // Duo: la nota más aguda al VCO1 y la más grave al VCO2 (SOS); Mono: las dos la última
        int hi = -1, lo = 128, last = numHeld > 0 ? held[(size_t) numHeld - 1] : lastNote;
        for (int k = 0; k < numHeld; ++k) { hi = std::max (hi, held[(size_t) k]); lo = std::min (lo, held[(size_t) k]); }
        const auto duo = (int) p.pvVoice->load() == 1;
        const auto note1 = numHeld == 0 ? lastNote1 : (duo ? hi : last);
        const auto note2 = numHeld == 0 ? lastNote2 : (duo ? lo : last);
        lastNote1 = note1; lastNote2 = note2;
        if (numHeld > 0) lastNote = last;

        lfoStep (p);
        // Ruido del mezclador (después del ruido de control: el mismo orden de números aleatorios de siempre)
        const auto noise = rng.nextFloat() * 2.0f - 1.0f;
        return voiceCore (p, v, note1, note2, gate, noise, ext, cutoffOut, ampOut);
    }

    // Una voz: VCO, glide, envolventes, corte y mezclador, hasta la entrada del filtro
    float voiceCore (const Params& p, Voice& v, int note1, int note2, bool gate, float noise, float ext, double& cutoffOut, float& ampOut)
    {
        const auto original = p.pvRangeMode->load() < 0.5f;

        // Deriva de los VCO: dos LFO lentos e independientes, hasta ±0,5 % con Drift al 100 % (especificación de fábrica)
        v.driftPhase1 += 0.013 / sampleRate; v.driftPhase2 += 0.009 / sampleRate;
        const auto drift = (double) p.pvDrift->load() * 0.005;
        const auto d1 = 1.0 + drift * std::sin (juce::MathConstants<double>::twoPi * v.driftPhase1);
        const auto d2 = 1.0 + drift * std::sin (juce::MathConstants<double>::twoPi * v.driftPhase2);

        static constexpr double footage[5] = { 0.25, 0.5, 1.0, 2.0, 4.0 }; // 32' 16' 8' 4' 2' (8' = nota escrita)
        // НАСТРОЙКА (pvTune) se suma a la afinación fina global
        const auto bend = std::exp2 (p.pitchBend.load() / 12.0) * std::exp2 ((p.fineTune->load() + p.pvTune->load()) / 1200.0);
        const auto f1Target = 440.0 * std::exp2 ((note1 - 69) / 12.0) * KoniTuning::ratio (note1) * footage[juce::jlimit (0, 4, (int) p.pvRange1->load())] * bend;
        const auto detune = original ? juce::jlimit (PolivoksRange::detuneMin, PolivoksRange::detuneMax, p.pvDetune->load()) : p.pvDetune->load();
        const auto f2 = 440.0 * std::exp2 ((note2 - 69) / 12.0 + detune / 12.0) * KoniTuning::ratio (note2) * footage[juce::jlimit (0, 4, (int) p.pvRange2->load())] * bend
                        * d2 * std::exp2 (0.5 * p.pvLfoVco2->load() * lfoValue);
        // Portamento RC exponencial (sobre la tensión de control, exponencial en Hz), solo en el VCO1. Hojas 16 y 6: R24 1 kΩ +
        // ГЛИССАНДО R48 (reóstato) sobre C4 0,22 µF: τ = 0,22 ms .. 1,034 s con R48 = 4,7 MΩ (rótulo borroso: con 4,0 MΩ, 0,880 s;
        // el límite del rango Original cubre las dos lecturas)
        const auto glide = inRange (original, p.pvGlide->load(), 0.0f, PolivoksRange::glideMax);
        if (v.glideHz <= 0.0 || glide <= 0.0005) v.glideHz = f1Target;
        else v.glideHz *= std::pow (f1Target / v.glideHz, 1.0 - std::exp (-1.0 / (glide * sampleRate)));
        // FM del VCO2 sobre el VCO1 y LFO a los VCO. Ley exponencial (hoja 6: la onda del VCO2 por R64 100 kΩ, el mando
        // ГЕНЕРАТОР II R56 100 kΩ y R63 100 kΩ, y el LFO por R67 y R62 47 kΩ, entran al nodo "Вход эксп." del convertidor
        // exponencial). Profundidades estimadas (±2 octavas la FM, ±0,5 octavas el LFO): faltan los µA por octava del VCO
        const auto s2 = vco ((int) p.pvWave2->load(), v.phase2, f2 / sampleRate);
        const auto f1 = v.glideHz * d1 * std::exp2 (2.0 * p.pvFm->load() * s2 + 0.5 * p.pvLfoVco1->load() * lfoValue);
        const auto s1 = vco ((int) p.pvWave1->load(), v.phase1, f1 / sampleRate);
        v.phase1 += f1 / sampleRate; v.phase1 -= std::floor (v.phase1);
        v.phase2 += f2 / sampleRate; v.phase2 -= std::floor (v.phase2);

        // Envolventes: τ = (R serie + reóstato 0..1,0 MΩ) · 5 µF (hojas 3, 13 y 14). Ataque (R9 / R21 200 Ω), caída del VCA (R22
        // 200 Ω) y liberaciones (R12 / R23 200 Ω): 1,0 ms .. 5,001 s; caída del filtro (R10 4,3 kΩ): 21,5 ms .. 5,022 s. El
        // ataque del parámetro llega a 3 s (el aparato, a 5 s): ampliar el parámetro queda propuesto
        namespace R = PolivoksRange;
        const auto loopF = p.pvFLoop->load() > 0.5f, loopA = p.pvALoop->load() > 0.5f;
        envStep (v.fEnv, inRange (original, p.pvFAttack->load(), R::attackMin, R::timeMax), inRange (original, p.pvFDecay->load(), R::filterDecayMin, R::filterDecayMax),
                 p.pvFSustain->load(), inRange (original, p.pvFRelease->load(), R::releaseMin, R::timeMax), loopF, gate);
        envStep (v.aEnv, inRange (original, p.pvAAttack->load(), R::attackMin, R::timeMax), inRange (original, p.pvADecay->load(), R::ampDecayMin, R::timeMax),
                 p.pvASustain->load(), inRange (original, p.pvARelease->load(), R::releaseMin, R::timeMax), loopA, gate);

        // Corte: mando + envolvente + pedal (ПЕДАЛЬ, parámetro pvPedal: por defecto sigue a la rueda de modulación,
        // asignación de fábrica de MidiLearn que el usuario sustituye con MIDI Learn) en Hz, por el LFO en octavas (ley exponencial del control, kLfoVcfOctaves). +5000 Hz a fondo: estimación (el
        // recorrido lo fijan trimmers ilegibles en el esquema, HARDWARE.md punto 7). Rango original: la envolvente solo abre el
        // filtro (manual p. 12), la profundidad negativa es del modo Extended
        const auto envAmount = original ? std::max (0.0f, p.pvEnvAmount->load()) : p.pvEnvAmount->load();
        cutoffOut = juce::jlimit (20.0, 18000.0, ((double) p.pvCutoff->load() + envAmount * v.fEnv.level + 5000.0 * p.pvPedal->load())
                                                 * std::exp2 (kLfoVcfOctaves * p.pvLfoVcf->load() * lfoValue));
        ampOut = (float) (v.aEnv.level * (1.0 + 0.5 * p.pvLfoVca->load() * lfoValue));

        // Mezclador sin limitación: los niveles altos saturan el filtro (entrada ≈1:48 de 10 Vpp -> ±2 en unidades de 2VT)
        // ВНЕШ.: la entrada externa entra al mezclador con la misma escala que los VCO (±1 a fondo de escala)
        return 2.0f * (p.pvMix1->load() * s1 + p.pvMix2->load() * s2 + p.pvNoise->load() * noise + p.pvExt->load() * ext);
    }

    double sampleRate = 44100.0;
    double lfoPhase = 0.0, lfoValue = 0.0;
    double noiseHp1 = 0.0, noiseHp2 = 0.0, noiseLp = 0.0, noiseGain = 1.0, nHp1x = 0.0, nHp1y = 0.0, nHp2x = 0.0, nHp2y = 0.0, nLpY = 0.0;
    std::array<Voice, kMaxVoices> voices {};
    bool polyOn = false;
    int activeVoices = 1;        // voces en uso: 1 en Mono / Duo; en Poly, pvVoices
    juce::uint32 ageCounter = 0;
    std::array<int, 16> held {};
    int numHeld = 0, lastNote = 60, lastNote1 = 60, lastNote2 = 60;
    bool keyOnBefore = false;
    std::array<std::array<double, kChunk>, kMaxVoices> cutoffHz {};
    std::array<std::array<float, kChunk>, kMaxVoices> amp {};
    juce::AudioBuffer<float> mix, polyMix;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    std::array<std::unique_ptr<juce::dsp::Oversampling<float>>, kMaxVoices> polyOversampling;
    juce::Random rng;
};
