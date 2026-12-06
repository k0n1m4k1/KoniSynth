// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

// Casio VL-1 (VL-Tone, 1979; chip NEC D1867G): voz monofónica + caja de ritmos.
// Base: emulador de PolyValens (2006, CC0/MIT, github.com/linuxmao-org/VL1-emulator): patrones de onda (Wave.cpp), etapa de
// salida (EnvelopeShaper.cpp: RC de carga 600 Ω / descarga 33 kΩ con 3,3 µF y curva cuadrática medida), ritmos (Rhythm.cpp,
// Noise.cpp). Corregido con medidas propias (2026-12, scripts en el scratchpad de la sesión; fuentes: muestras DI de un VL-1
// real, salidas de línea de los vídeos de YouTube -49kvH0t4-M y nKg4pfCLgnE, grabaciones 3TT5nAW8gi4, oJLFRlwR6Q8,
// 2eLqMhnNwec y la demo qNeZS9NtkQ0):
//  - Tono: divisor entero por tecla (tabla ntab, 29 teclas medidas, residuo <= 0,094 ticks) sobre un reloj RC de ~200 kHz
//    con prescaler 1/2/4 (High/Middle/Low; tick de 5/10/20 µs). Paso i de la onda (16 pasos) = floor((Nw + i)/16) ticks:
//    los pasos desiguales explican los armónicos medidos que una onda de pasos iguales anula (Guitar 1 h8, English Horn h7).
//    Ondas una octava abajo (Guitar 1/2, English Horn): Nw = 2N. English Horn = pulso de 2/16 pasos (el emulador: 1/7).
//  - Vibrato: triángulo entero ±V que se suma al nibble bajo de N - 1 con saturación (sin acarreo), a la mitad si N < 256,
//    un paso por pasada del bucle del firmware, que descansa 2 de cada 16 pasadas. El emulador: seno de 15/V Hz.
//  - Bucle del firmware: pasada de 12,76 ms (medida en salida de línea sin teclas) + 0,165 ms·V (ajuste del vibrato). Los
//    eventos del reloj de tempo (pasos del ritmo, Electro) se atienden en la primera pasada posterior: los pasos del ritmo
//    duran 14 o 15 pasadas en vez de un tiempo fijo (medido: 178,5 / 191,5 ms, secuencia reproducida por ceil(k·R + f)).
//  - Tick de tempo: 192·(15 - tempo) ciclos de reloj (0,96 ms·(15 - tempo)); medido a tempo 0, +3 y +4 a ±0,3 %.
//  - Envolvente: 11 escalones con niveles de salida medidos (levelAmp); tiempo por escalón lineal en el dígito:
//    D 7,72·n, ST 61,9·n, R 20,55·n ms (10 puntos medidos a <= 3 %); ataque total 20,4·n ms.
//  - Electro 1-3: cada 8 ticks de tempo, el prescaler pasa al de la octava siguiente con vuelta (Middle -> Low: ×0,5;
//    Low -> High: ×4); medido en Middle y Low.
//  - Ritmo: Peek = reloj/128 (1562,5 Hz), Pock = reloj/256 (781,25 Hz), cuadradas de 30 ciclos con 15 niveles lineales.
//  - Salida: un polo a 796 Hz (R7 1 kΩ + C12 0,2 µF del esquema; confirmado en las DI y en dos salidas de línea). El
//    pasa-altos de 65 Hz viene del emulador (PluginVL1.cpp) y no tiene componente identificado en el esquema.
// Lo marcado "supuesto" en el código no está medido. Ganancias calibradas con scratchpad/vl1_check.py (antes de este cambio):
// Piano A4 sostenido = 0,6 Vpp; Pock = 55/63 de la melodía (relación 55 mVpp / 63 mVpp citada en el emulador).
struct VL1
{
    static constexpr double clockHz = 200000.0; // VL1Defs.h kAsicClock; medido 198,2-202,3 kHz según la unidad

    // Divisor N por posición de tecla (0 = G, 28 = B, dos octavas y media), igual en las tres octavas (cambia el prescaler).
    // Medido en la escala cromática de 2eLqMhnNwec (Low) y comprobado en Middle (demo y oJLFRlwR6Q8); ninguna fórmula
    // de redondeo reproduce las 29 (round(50000/f) falla en B pos 16), por eso es tabla
    static constexpr int ntab[29] = { 510, 482, 455, 429, 405, 382, 361, 341, 321, 303, 286, 270, 255, 241, 227,
                                      215, 203, 191, 180, 170, 161, 152, 143, 135, 128, 120, 114, 107, 101 };

    // Ondas: 16 pasos, bit i = paso i en alto (patrones de Wave.cpp); down: una octava abajo (Nw = 2N)
    struct WaveSpec { juce::uint16 bits; bool down; };
    static constexpr WaveSpec waves[7] = {
        { 0x07FF, false }, // Piano: pasos 0-10 (11/16)
        { 0x0F0F, false }, // Fantasy: cuadrada a la octava alta, dos ciclos en los 16 pasos (supuesto: no medido cómo dobla)
        { 0x56EF, false }, // Violin: pasos 0-3, 5-7, 9-10, 12, 14
        { 0x00FF, false }, // Flute: pasos 0-7
        { 0x0081, true },  // Guitar 1: pasos 0 y 7
        { 0x033D, true },  // Guitar 2: pasos 0, 2-5, 8-9
        { 0x0003, true },  // English Horn: pasos 0-1 (2/16: 12,04 % con los pasos desiguales; medido)
    };

    // Envolvente: amplitud de salida de los niveles 0..11 (medida en Piano DI; el release de Fantasy y la línea de
    // -49kvH0t4-M dan la misma tabla a ±0,02)
    static constexpr float levelAmp[12] = { 0.0f, 0.064f, 0.13f, 0.187f, 0.26f, 0.325f, 0.41f, 0.51f, 0.64f, 0.75f, 0.88f, 1.0f };
    static constexpr int topLevel = 11;
    // Nivel del sostenido para el dígito SL: medidos SL5 -> 6 y SL9 -> 11; round(11·SL/9) cumple ambos (resto: supuesto)
    static int sustainIndex (int sl) { return (int) std::lround (11.0 * juce::jlimit (0, 9, sl) / 9.0); }
    // Segundos por escalón (dígito n); el ataque recorre 11 escalones en 20,4·n ms (total medido; reparto en escalones: supuesto)
    static double attackStep (int n)  { return 0.0204 * n / topLevel; }
    static double decayStep (int n)   { return 0.00772 * n; }
    static double sustainStep (int n) { return 0.0619 * n; } // ST 9: infinito
    static double releaseStep (int n) { return 0.02055 * n; }
    // Con D = 0 el máximo se mantiene 37-44 ms antes de caer al sostenido (medido con A0 D0 SL0: la nota dura 40-44 ms)
    static constexpr double decayZeroHold = 0.040;

    // Ritmos: (sonido, duración en ticks). kHalf = 16 ticks.
    enum Drum { Pock, Peek, Noise };
    struct Step { Drum drum; int ticks; };
    struct Pattern { int numSteps; Step steps[18]; };
    static constexpr int H = 16, Q = 8, W = 32;
    static constexpr Pattern patterns[10] = {
        { 2,  { { Pock, W }, { Noise, W } } },                                                            // March
        { 3,  { { Pock, W }, { Noise, W }, { Noise, W } } },                                              // Waltz
        { 4,  { { Pock, W }, { Noise, W }, { Noise, W }, { Noise, W } } },                                // 4 Beat
        { 3,  { { Peek, W }, { Noise, 3 * Q }, { Peek, Q } } },                                           // Swing
        { 8,  { { Pock, H }, { Peek, H }, { Noise, H }, { Noise, H }, { Pock, H }, { Peek, H }, { Noise, H }, { Peek, H } } }, // Rock 1
        { 9,  { { Pock, H }, { Peek, H }, { Noise, H }, { Peek, Q }, { Pock, Q }, { Pock, H }, { Pock, H }, { Noise, H }, { Peek, H } } }, // Rock 2
        { 16, { { Peek, H }, { Noise, H }, { Noise, H }, { Peek, H }, { Pock, H }, { Noise, H }, { Peek, H }, { Noise, H },
                { Pock, H }, { Noise, H }, { Peek, H }, { Pock, H }, { Pock, H }, { Peek, H }, { Noise, H }, { Pock, H } } }, // Bossanova
        { 16, { { Peek, H }, { Noise, H }, { Peek, H }, { Noise, H }, { Pock, H }, { Pock, H }, { Noise, H }, { Peek, H },
                { Noise, H }, { Peek, H }, { Noise, H }, { Peek, H }, { Pock, H }, { Pock, H }, { Pock, H }, { Noise, H } } }, // Samba
        { 18, { { Peek, H }, { Noise, Q }, { Noise, Q }, { Noise, H }, { Peek, H }, { Noise, H }, { Noise, H }, { Peek, H }, { Noise, H },
                { Noise, H }, { Noise, Q }, { Noise, Q }, { Peek, H }, { Noise, H }, { Peek, H }, { Noise, H }, { Pock, H }, { Pock, H } } }, // Rhumba
        { 9,  { { Pock, H }, { Noise, Q }, { Noise, Q }, { Noise, H }, { Noise, H }, { Peek, H }, { Noise, H }, { Pock, H }, { Noise, H } } }, // Beguine
    };

    static constexpr int numPatterns = (int) std::size (patterns);

    // Patrón de fábrica -> rejilla de semicorcheas (Q ticks) del editor de ritmos ("Copy from"); Pock, Peek y Noise van en
    // los carriles BD, RS y CH (UserRhythms::spec). Todos caben exactos: sus duraciones son múltiplos de Q
    static bool factoryGrid (int index, UserRhythms::Rhythm& out)
    {
        if (index < 0 || index >= numPatterns) return false;
        const auto& p = patterns[index];
        std::array<int, 18> lane {}, ticks {};
        for (int i = 0; i < p.numSteps; ++i)
        {
            lane[(size_t) i] = (int) (p.steps[i].drum == Pock ? DrumSlot::BD : p.steps[i].drum == Peek ? DrumSlot::RS : DrumSlot::CH);
            ticks[(size_t) i] = p.steps[i].ticks;
        }
        return UserRhythms::fromDurations (lane.data(), ticks.data(), p.numSteps, Q, W, out);
    }

    // Pasos de usuario disparados desde el inicio (-1 parado o ritmo de fábrica): el editor marca el paso step % numSteps
    long long currentStep() const noexcept { return stepCount.load (std::memory_order_relaxed); }

    void prepare (double sr)
    {
        sampleRate = sr;
        chargeCoef    = std::exp (-1.0 / (sr * 600.0 * 3.3e-6));   // τ = 1,98 ms
        dischargeCoef = std::exp (-1.0 / (sr * 33000.0 * 3.3e-6)); // τ = 108,9 ms
        lp800Coef = 1.0f - (float) std::exp (-juce::MathConstants<double>::twoPi * 796.0 / sr); // R7 1 kΩ, C12 0,2 µF
        lp65Coef  = 1.0f - (float) std::exp (-juce::MathConstants<double>::twoPi * 65.0 / sr);
        bendCoef  = 1.0f - (float) std::exp (-1.0 / (0.005 * sr));
        // Excitación de la etapa de salida por nivel: la que da, en régimen (condensador cargado a vIn), la amplitud medida
        // del nivel. Inversa de la curva estática h(c) = a·c² + b·c + c0 con c = 5·drive - 0,6 (EnvelopeShaper.cpp)
        const auto hMax = shaper (4.4);
        for (int i = 0; i <= topLevel; ++i)
        {
            if (i == 0) { driveFor[0] = 0.0; continue; }
            const auto target = levelAmp[i] * hMax;
            const auto c = (-shB + std::sqrt (shB * shB - 4.0 * shA * (shC - target))) / (2.0 * shA);
            driveFor[(size_t) i] = (c + 0.6) / 5.0;
        }
        reset();
    }

    void reset()
    {
        numHeld = 0;
        stage = Idle;
        level = 0;
        envTimer = 0.0;
        cap = 0.0;
        lp800 = lp65 = 0.0f;
        tickAcc = 0.0;
        passAcc = 0.0;
        passIndex = 0;
        pendingTicks = 0;
        electroCounter = 8;
        electroAlt = false;
        rhythm = -1;
        drumTime = -1;
        lfsr = 0;
        noisePhase = 0.0;
        tPos = 0.0;
        high = false;
        sinceEdge = 1.0e9;
        shownNotes.store (0, std::memory_order_relaxed);
        pulse.store (-1, std::memory_order_relaxed);
    }

    // Pantalla (se lee desde la UI): últimas 3 notas pulsadas, un byte por nota (nota MIDI + 1; 0 = ninguna) con la última en
    // el byte bajo; pulso del ritmo: -1 sin ritmo, 1 encendido, 0 apagado
    juce::uint32 displayNotes() const noexcept { return shownNotes.load (std::memory_order_relaxed); }
    int rhythmPulse() const noexcept { return pulse.load (std::memory_order_relaxed); }

    // transport: el del host con Sync (KoniSynth.cpp); vacío, el reloj propio
    void render (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const Params& p, const StepClock::Transport& transport,
                 const UserRhythms::Bank* userBank)
    {
        const auto sound   = juce::jlimit (0, 9, (int) p.vl1Sound->load());
        const auto waveIdx = sound < 7 ? sound : sound - 7; // Electro 1..3 = Piano, Fantasy, Violin alternando de octava
        if (waveIdx != waveIndex)
        {
            waveIndex = waveIdx;
            if (stage != Idle) rebuildWave (false);
        }
        const auto electro = sound >= 7;
        if (! electro)
            electroAlt = false;
        digits = { (int) p.vl1Attack->load(), (int) p.vl1Decay->load(), (int) p.vl1SustainLevel->load(),
                   (int) p.vl1SustainTime->load(), (int) p.vl1Release->load() };
        // Prescaler: High ÷1 (tick 5 µs), Middle ÷2, Low ÷4; el estado alterno de Electro usa el de la octava siguiente
        const auto octIdx = 1 - juce::jlimit (-1, 1, (int) p.vl1Octave->load()); // 0 High, 1 Middle, 2 Low
        vib = juce::jlimit (0, 9, (int) p.vl1Vibrato->load());
        const auto trem    = (int) p.vl1Tremolo->load();
        const auto tremHz  = trem > 0 ? 35.0 / trem : 0.0;              // 35/T Hz, profundidad total (medido: 35/T a ±2 %)
        const auto tempo   = (int) p.vl1Tempo->load();
        const auto tickPeriod = 192.0 * (15 - tempo) / clockHz * sampleRate;   // en muestras
        const auto passPeriod = (0.01276 + 0.000165 * vib) * sampleRate;
        const auto balance = 0.5f * (p.vl1Balance->load() - 0.5f);
        const auto melodyGain = 2.0f * (0.5f + balance) * 0.1954f;
        const auto rhythmGain = 2.0f * (0.5f - balance) * 0.3571f;

        const auto newRhythm = (int) p.vl1Rhythm->load() - 1; // 0 = Off
        if (newRhythm != rhythm)
        {
            rhythm = newRhythm;
            beat = 0;
            stepCounter = 1;           // el primer tick dispara el paso 0
            tickAcc = tickPeriod;      // primer tick en la primera muestra
            drumTime = -1;
            beatTicks = -1;            // el primer tick abre el primer pulso
            userSteps = -1;
        }
        // Ranuras User 1-8 tras los de fábrica (Engines/UserRhythms.h): un paso por semicorchea (Q ticks); vacía, sin ritmo
        const RhythmPattern* user = rhythm >= numPatterns && userBank != nullptr ? userBank->pattern (rhythm - numPatterns) : nullptr;

        // Con el host (BPM + PPQ): los ticks salen de su posición, 32 por negra, y cada paso suena en su tick absoluto dentro
        // del patrón (mismos patrones y duraciones; solo cambia el periodo del tick, sin esperar a la pasada del bucle). Con el
        // host parado el ritmo calla, como Omnichord y Drum Machine (StepClock), y el reloj propio sigue para el Electro y el
        // piloto de tempo
        const auto synced = transport.bpm.has_value() && transport.ppq.has_value();
        const auto hostRunning = synced && transport.playing;
        const auto hostTicksPerSample = hostRunning ? *transport.bpm / 60.0 * W / sampleRate : 0.0;
        if (hostRunning)
        {
            const auto start = *transport.ppq * W;
            if (! hostLocked || std::abs (start - hostTick) > 0.5) // arranque, bucle o recolocación: resincroniza
                lastHostTick = (long long) std::ceil (start) - 1;   // el tick en la posición exacta de arranque suena
            hostTick = start;
        }
        hostLocked = hostRunning;

        auto midiIt = midi.cbegin();
        const auto twoPi = juce::MathConstants<double>::twoPi;
        static constexpr int prescale[3] = { 1, 2, 4 };

        for (int i = 0; i < out.getNumSamples(); ++i)
        {
            for (; midiIt != midi.cend() && (*midiIt).samplePosition <= i; ++midiIt)
                handleMidi ((*midiIt).getMessage());

            // Reloj de tempo: con el host, cada tick en su sitio; con el reloj propio, el tick queda pendiente hasta la
            // siguiente pasada del bucle (el firmware lo atiende allí)
            if (hostRunning)
            {
                for (const auto n = (long long) std::floor (hostTick); lastHostTick < n;)
                    hostTickAt (++lastHostTick, electro, user);
                hostTick += hostTicksPerSample;
            }
            else if ((tickAcc += 1.0) >= tickPeriod)
            {
                tickAcc -= tickPeriod;
                ++pendingTicks;
            }

            // Pasada del bucle del firmware: ticks pendientes y un paso del vibrato (descansa 2 de cada 16 pasadas)
            if ((passAcc += 1.0) >= passPeriod)
            {
                passAcc -= passPeriod;
                for (; pendingTicks > 0; --pendingTicks)
                    ownTick (electro, synced, user);
                passIndex = (passIndex + 1) & 15;
                if (passIndex < 14 && stage != Idle && vib > 0)   // qué 2 pasadas descansan: supuesto (las dos últimas)
                {
                    ++vibStep;
                    rebuildWave (false);
                }
            }

            // Melodía
            float y = 0.0f;
            stepEnvelope();
            if (stage != Idle)
            {
                noteTime += 1.0 / sampleRate;
                const auto tremGain = tremHz > 0.0 ? 0.5 + 0.5 * std::cos (twoPi * tremHz * noteTime) : 1.0;
                bendSmoothed += bendCoef * (p.pitchBend.load() - bendSmoothed);
                const auto c = electroAlt ? (octIdx + 1) % 3 : octIdx;
                const auto tps = clockHz * keyRatio * std::exp2 (bendSmoothed / 12.0) / prescale[c] / sampleRate; // ticks por muestra

                const auto drive = tremGain * driveFor[(size_t) level];
                const auto vIn = high ? 5.0 * drive - 0.6 : -0.6;
                cap = vIn > cap ? vIn + (cap - vIn) * chargeCoef : cap * dischargeCoef;
                const auto h = drive > 1.0e-15 ? std::max (0.0, shaper (cap)) : 0.0;

                // Onda de pasos con corrección polyBLEP de 2 puntos en cada flanco (sin latencia): tras el último flanco
                // (sinceEdge muestras) y antes del siguiente (toNext / tps muestras)
                auto s = high ? h : 0.0;
                if (sinceEdge < 1.0)
                    s -= 0.5 * lastSign * h * (1.0 - sinceEdge) * (1.0 - sinceEdge);
                const auto u = toNext / tps;
                if (u < 1.0)
                    s += 0.5 * (edgeUp[(size_t) nextEdge] ? 1.0 : -1.0) * h * (1.0 - u) * (1.0 - u);
                y = (float) s;
                advanceWave (tps);
            }
            lp800 += lp800Coef * (melodyGain * y - lp800);

            const auto sum = lp800 + rhythmGain * nextDrum();
            lp65 += lp65Coef * (sum - lp65);
            const auto o = sum - lp65;

            for (int ch = 0; ch < out.getNumChannels(); ++ch)
                out.addSample (ch, i, o);
        }
        // Indicador de tempo: encendido la primera mitad de cada pulso (estimado; el manual solo dice que parpadea)
        pulse.store (rhythm < 0 ? -1 : (beatTicks < H ? 1 : 0), std::memory_order_relaxed);
        stepCount.store (user != nullptr && userSteps >= 0 ? userSteps : -1, std::memory_order_relaxed);
    }

private:
    // Curva estática de la etapa de salida (EnvelopeShaper.cpp)
    static constexpr double shA = 0.131033183, shB = 0.246632173, shC = -0.219399434;
    static double shaper (double c) { return shA * c * c + shB * c + shC; }

    // Tick del reloj propio, atendido en una pasada del bucle
    void ownTick (bool electro, bool synced, const RhythmPattern* user)
    {
        electroTick (electro);
        beatTicks = (beatTicks + 1) % W; // pulso de la pantalla: una negra (W ticks)
        // Sync con el host parado (synced): sin ritmo
        if (! synced && rhythm >= 0 && rhythm < numPatterns && --stepCounter == 0)
        {
            const auto& pat = patterns[rhythm];
            drum = pat.steps[beat].drum;
            stepCounter = pat.steps[beat].ticks;
            beat = (beat + 1) % pat.numSteps;
            drumTime = 0;
        }
        else if (! synced && user != nullptr && --stepCounter == 0)
        {
            // Un solo sonido por paso (UserRhythms::restrict); paso vacío: el sonido anterior sigue sonando
            stepCounter = Q;
            const auto idx = (size_t) (++userSteps % user->numSteps);
            for (const auto& [slot, lane] : user->lanes)
                if (lane[idx] != '.')
                {
                    drum = slot == DrumSlot::BD ? Pock : slot == DrumSlot::RS ? Peek : Noise;
                    drumTime = 0;
                    break;
                }
        }
    }

    // Electro: cada 8 ticks de tempo alterna entre el prescaler de la octava y el de la siguiente; corre libre (no se
    // reinicia con la nota: medido en oJLFRlwR6Q8)
    void electroTick (bool electro)
    {
        if (--electroCounter == 0)
        {
            electroCounter = 8;
            electroAlt = electro && ! electroAlt;
        }
    }

    // Tick absoluto n del host (n = ppq · 32; negativo en el pre-roll): suena el paso del patrón que empieza en n. Deja beat
    // y stepCounter como los dejaría el reloj propio, para seguir sin salto si se apaga Sync
    void hostTickAt (long long n, bool electro, const RhythmPattern* user)
    {
        electroTick (electro);
        beatTicks = (int) stepMod (n, W);
        if (rhythm >= 0 && rhythm < numPatterns)
        {
            const auto& pat = patterns[rhythm];
            int total = 0;
            for (int k = 0; k < pat.numSteps; ++k)
                total += pat.steps[k].ticks;
            const auto pos = (int) stepMod (n, total);
            for (int k = 0, at = 0; k < pat.numSteps; at += pat.steps[k].ticks, ++k)
                if (at == pos)
                {
                    drum = pat.steps[k].drum;
                    drumTime = 0;
                    beat = (k + 1) % pat.numSteps;
                    stepCounter = pat.steps[k].ticks;
                    break;
                }
        }
        else if (user != nullptr && stepMod (n, Q) == 0)
        {
            userSteps = stepDiv (n, Q);
            stepCounter = Q;
            const auto idx = (size_t) stepMod (userSteps, user->numSteps);
            for (const auto& [slot, lane] : user->lanes)
                if (lane[idx] != '.')
                {
                    drum = slot == DrumSlot::BD ? Pock : slot == DrumSlot::RS ? Peek : Noise;
                    drumTime = 0;
                    break;
                }
        }
    }

    enum Stage { Idle, Attack, Hold, Decay, Sustain, Release };
    struct Digits { int a = 0, d = 0, sl = 9, st = 9, r = 0; };

    // Monofónico con prioridad a la última nota; al soltarla vuelve a la anterior aún pulsada (legato, sin reinicio de fase)
    void handleMidi (const juce::MidiMessage& m)
    {
        if (m.isNoteOn())
        {
            removeHeld (m.getNoteNumber());
            if (numHeld < (int) held.size())
                held[(size_t) numHeld++] = m.getNoteNumber();
            startNote (m.getNoteNumber());
            const auto shown = shownNotes.load (std::memory_order_relaxed);
            shownNotes.store (((shown << 8) | (juce::uint32) (m.getNoteNumber() + 1)) & 0xffffffu, std::memory_order_relaxed);
        }
        else if (m.isNoteOff())
        {
            const auto wasLast = numHeld > 0 && held[(size_t) numHeld - 1] == m.getNoteNumber();
            removeHeld (m.getNoteNumber());
            if (wasLast)
            {
                if (numHeld > 0) startNote (held[(size_t) numHeld - 1]);
                else gateOff();
            }
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            numHeld = 0;
            gateOff();
        }
    }

    void removeHeld (int note)
    {
        int j = 0;
        for (int k = 0; k < numHeld; ++k)
            if (held[(size_t) k] != note)
                held[(size_t) j++] = held[(size_t) k];
        numHeld = j;
    }

    // Tecla: G3 (MIDI 55) = posición 0 en Middle. Fuera de las 29 teclas del aparato (extensión): la tecla de la misma clase
    // dentro del teclado, desplazada por octavas exactas (multiplica el ritmo de ticks)
    void startNote (int note)
    {
        auto pos = note - 55;
        auto octMul = 1.0;
        while (pos < 0)  { pos += 12; octMul *= 0.5; }
        while (pos > 28) { pos -= 12; octMul *= 2.0; }
        keyN = ntab[pos];
        keyRatio = KoniTuning::ratio (note) * octMul;
        vibStep = 0; // el triángulo arranca en 0 con cada nota (supuesto: la fase al pulsar no está medida)
        noteTime = 0.0; // trémolo: reinicia con cada nota
        const auto fromSilence = stage == Idle;
        if (fromSilence)
            cap = 0.0;
        rebuildWave (fromSilence); // Voice.cpp: la fase solo se reinicia si la voz estaba en silencio
        releasePending = false;
        if (digits.a == 0)
        {
            level = topLevel;
            attackDone();
        }
        else
        {
            level = 0; // nivel de partida del ataque: supuesto (el emulador usa una tabla attackBegin no medida)
            stage = Attack;
            envTimer = attackStep (digits.a) * sampleRate;
        }
    }

    // N efectivo (vibrato incluido) -> pasos de la onda. restart: desde el paso 0; si no, conserva el paso actual y su avance
    // (el hardware recargaría el contador en algún punto del paso: supuesto)
    void rebuildWave (bool restart)
    {
        auto n = keyN;
        if (vib > 0 && vibStep > 0)
        {
            // Triángulo entero de periodo 4V pasos: 0, -1 .. -V, .. 0, .. +V, .. 0 (primero hacia N menor = más agudo)
            const auto r = vibStep % (4 * vib);
            const auto kp = r <= vib ? -r : r <= 3 * vib ? r - 2 * vib : 4 * vib - r;
            const auto k = keyN < 256 ? (kp < 0 ? -((-kp + 1) >> 1) : (kp + 1) >> 1) : kp; // a la mitad, redondeo hacia fuera
            const auto m = keyN - 1;
            n = (m & ~0xF) + juce::jlimit (0, 15, (m & 0xF) + k) + 1; // nibble bajo con saturación, sin acarreo
        }
        const auto& w = waves[waveIndex];
        const auto nw = w.down ? 2 * n : n;

        // Paso y avance actuales en la disposición anterior
        int curStep = 0;
        double offset = 0.0;
        if (! restart && cycleTicks > 0)
        {
            while (curStep < 15 && tPos >= stepStart[(size_t) curStep + 1]) ++curStep;
            offset = tPos - stepStart[(size_t) curStep];
        }

        cycleTicks = nw;
        stepStart[0] = 0;
        for (int i = 0; i < 16; ++i)
            stepStart[(size_t) i + 1] = stepStart[(size_t) i] + (nw + i) / 16;
        numEdges = 0;
        for (int i = 0; i < 16; ++i)
        {
            const auto cur = ((w.bits >> i) & 1) != 0, prev = ((w.bits >> ((i + 15) & 15)) & 1) != 0;
            if (cur != prev)
            {
                edgeTick[(size_t) numEdges] = stepStart[(size_t) i];
                edgeUp[(size_t) numEdges] = cur;
                ++numEdges;
            }
        }

        const auto len = (double) (stepStart[(size_t) curStep + 1] - stepStart[(size_t) curStep]);
        tPos = stepStart[(size_t) curStep] + std::min (offset, len - 1.0e-9);
        high = ((w.bits >> curStep) & 1) != 0;
        if (restart)
            sinceEdge = 1.0e9; // arranca desde silencio: sin corrección del primer flanco
        nextEdge = 0;
        while (nextEdge < numEdges && edgeTick[(size_t) nextEdge] <= tPos) ++nextEdge;
        if (nextEdge == numEdges)
        {
            nextEdge = 0;
            toNext = edgeTick[0] + cycleTicks - tPos;
        }
        else
            toNext = edgeTick[(size_t) nextEdge] - tPos;
    }

    void advanceWave (double tps)
    {
        auto rem = tps;
        auto crossed = false;
        while (rem >= toNext)
        {
            rem -= toNext;
            const auto j = nextEdge;
            high = edgeUp[(size_t) j];
            lastSign = high ? 1.0 : -1.0;
            tPos = edgeTick[(size_t) j];
            sinceEdge = rem / tps;
            crossed = true;
            nextEdge = (j + 1) % numEdges;
            toNext = edgeTick[(size_t) nextEdge] - edgeTick[(size_t) j];
            if (toNext <= 0.0) toNext += cycleTicks;
        }
        toNext -= rem;
        tPos += rem;
        if (tPos >= cycleTicks) tPos -= cycleTicks;
        if (! crossed) sinceEdge += 1.0;
    }

    void gateOff()
    {
        if (stage == Attack)
            releasePending = true; // ADSR.cpp: el ataque siempre termina (supuesto, no medido)
        else if (stage != Idle)
            startRelease();
    }

    void attackDone()
    {
        if (releasePending)    startRelease();
        else if (digits.d > 0) { stage = Decay; envTimer = decayStep (digits.d) * sampleRate; if (level <= sustainIndex (digits.sl)) startSustain(); }
        else                   { stage = Hold; envTimer = decayZeroHold * sampleRate; }
    }

    void startSustain()
    {
        level = std::min (level, sustainIndex (digits.sl));
        if (level <= 0 || digits.st == 0) { level = 0; stage = Idle; return; } // ST 0: corte al llegar al sostenido (medido)
        stage = Sustain;
        envTimer = digits.st >= 9 ? -1.0 : sustainStep (digits.st) * sampleRate;
    }

    void startRelease()
    {
        if (digits.r == 0 || level <= 0) { level = 0; stage = Idle; return; }
        stage = Release;
        envTimer = releaseStep (digits.r) * sampleRate;
    }

    // Un escalón cada envTimer muestras; envTimer < 0: plano (ST 9)
    void stepEnvelope()
    {
        if (stage == Idle || envTimer < 0.0 || (envTimer -= 1.0) > 0.0)
            return;
        switch (stage)
        {
            case Attack:
                if (++level >= topLevel) { level = topLevel; attackDone(); }
                else envTimer += attackStep (digits.a) * sampleRate;
                break;
            case Hold:
                startSustain();
                break;
            case Decay:
                if (--level <= sustainIndex (digits.sl)) startSustain();
                else envTimer += decayStep (digits.d) * sampleRate;
                break;
            case Sustain:
                if (--level <= 0) { level = 0; stage = Idle; }
                else envTimer += sustainStep (digits.st) * sampleRate;
                break;
            case Release:
                if (--level <= 0) { level = 0; stage = Idle; }
                else envTimer += releaseStep (digits.r) * sampleRate;
                break;
            case Idle:
                break;
        }
    }

    // Pock: cuadrada 0/1 a reloj/256 (781,25 Hz), 30 periodos, nivel -1/15 cada 2 periodos; Peek: reloj/128 (1562,5 Hz).
    // Medido en la salida de línea de nKg4pfCLgnE: 780,1 y 1559,0 Hz (reloj de esa unidad 199,7 kHz), 15 niveles lineales.
    // Noise: LFSR de 16 bits a 50 kHz (tomas 15, 14, 12, 3, realimentación invertida), 8 escalones de 5 ms y 6 de 20 ms.
    // El LFSR corre libre entre golpes (el emulador repite una tabla fija; el hardware no está documentado).
    float nextDrum()
    {
        if (drumTime < 0)
            return 0.0f;

        const auto tau = (double) drumTime++ / sampleRate;
        if (drum == Noise)
        {
            int steps;
            if (tau < 0.040)      steps = (int) (tau / 0.005);
            else if (tau < 0.160) steps = 8 + (int) ((tau - 0.040) / 0.020);
            else                  { drumTime = -1; return 0.0f; }

            noisePhase += 50000.0 / sampleRate;
            while (noisePhase >= 1.0)
            {
                noisePhase -= 1.0;
                const auto bit = ((lfsr >> 15) ^ (lfsr >> 14) ^ (lfsr >> 12) ^ (lfsr >> 3) ^ 1) & 1;
                lfsr = ((lfsr << 1) | bit) & 0xffff;
            }
            return (float) (1.0 - steps / 15.0) * (float) ((lfsr >> 15) & 1);
        }

        const auto f  = clockHz / (drum == Pock ? 256.0 : 128.0);
        const auto dt = f / sampleRate;
        const auto periods = tau * f;
        if (periods >= 30.0)
        {
            drumTime = -1;
            return 0.0f;
        }
        const auto lvl = 1.0 - std::floor (periods / 2.0) / 15.0;
        const auto t = periods - std::floor (periods);
        auto s = t < 0.5 ? lvl : 0.0;
        if (periods >= dt) // el primer flanco arranca desde silencio: sin corrección
        {
            auto t2 = t - 0.5;
            if (t2 < 0.0) t2 += 1.0;
            s += 0.5 * lvl * (polyBlep (t, dt) - polyBlep (t2, dt));
        }
        return (float) s;
    }

    double sampleRate = 44100.0, chargeCoef = 0.0, dischargeCoef = 0.0;
    std::array<double, 12> driveFor {};
    float bendSmoothed = 0.0f, bendCoef = 1.0f; // pitch bend (semitonos), un polo de 5 ms
    float lp800Coef = 0.0f, lp65Coef = 0.0f, lp800 = 0.0f, lp65 = 0.0f;
    std::array<int, 16> held {};
    int numHeld = 0;
    Digits digits;
    Stage stage = Idle;
    int level = 0;
    double envTimer = 0.0;
    bool releasePending = false;
    // Oscilador de pasos
    int waveIndex = 0, keyN = 382, vib = 0, vibStep = 0;
    double keyRatio = 1.0;
    std::array<int, 17> stepStart {};
    std::array<int, 16> edgeTick {};
    std::array<bool, 16> edgeUp {};
    int numEdges = 0, nextEdge = 0, cycleTicks = 0;
    double tPos = 0.0, toNext = 1.0, sinceEdge = 1.0e9, lastSign = 1.0;
    bool high = false;
    double noteTime = 0.0, cap = 0.0;
    // Relojes: tempo (ticks) y pasadas del bucle
    double tickAcc = 0.0, passAcc = 0.0;
    int passIndex = 0, pendingTicks = 0;
    double hostTick = 0.0;          // posición del host en ticks (Sync)
    long long lastHostTick = 0;     // último tick del host ya disparado
    bool hostLocked = false;        // el bloque anterior siguió al host
    int electroCounter = 8;
    bool electroAlt = false;
    int rhythm = -1, beat = 0, stepCounter = 1, drumTime = -1, beatTicks = -1;
    long long userSteps = -1;
    std::atomic<long long> stepCount { -1 };
    std::atomic<juce::uint32> shownNotes { 0 };
    std::atomic<int> pulse { -1 };
    Drum drum = Pock;
    unsigned lfsr = 0;
    double noisePhase = 0.0;
};
