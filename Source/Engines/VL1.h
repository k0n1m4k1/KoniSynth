// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Includes material from the VL1 emulator by PolyValens (CC0/MIT); that material keeps its own copyright and licence (see THIRD-PARTY-NOTICES.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

#include <span> // Poly: las voces en uso (polyNoteOn)

// Casio VL-1 (VL-Tone, 1979; chip NEC D1867G): voz monofónica + caja de ritmos. Poly (vl1Poly, apagado por defecto) es
// una opción de KoniSynth: hasta maxVoices voces como la del chip (struct Voice), con el mismo sonido y envolvente.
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
        { 0x0F0F, false }, // Fantasy: cuadrada del 50 % a la octava alta (Syntherjack, osciloscopio: 2·f), dos ciclos en los 16 pasos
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
    // Nivel del sostenido para el dígito SL. Medidos SL2 -> 0 (silencio), SL3 -> 2, SL4 -> 4 (Keen On Keys ENUeNejf_C0,
    // Concertmate-200, la versión de Realistic del VL-1), SL5 -> 6 (-49kvH0t4-M, 3TT5nAW8gi4 y Syntherjack: 5 escalones de
    // caída + 6 de sostenido), SL6 -> 8 (ENUeNejf_C0 y Syntherjack: 3 + 8; una nota de TJVsgzKsHhM daba 9 con T7 y V5),
    // SL7 -> 9 (Syntherjack, "Casio VL-1 secrets", 2018: código 00978900, 2 escalones de caída + 9 de sostenido) y
    // SL9 -> 11. SL8 -> 10: sin medida directa. Todo sale del registro interno de 16 códigos (0-15) de gSustainLevel en
    // VL1Defs.h:277-290 del emulador ({1, 2, 4, 6, 8, 10, 12, 13, 14, 15}), del que los 4 más bajos no suenan: nivel
    // audible = I - 4. El trémolo se mueve sobre ese registro (ver tremolo en render)
    static constexpr int sustainReg[10] = { 1, 2, 4, 6, 8, 10, 12, 13, 14, 15 };
    static constexpr int regMute = 4, regTop = 15;
    static int sustainIndex (int sl) { return std::max (0, sustainReg[juce::jlimit (0, 9, sl)] - regMute); }
    // Segundos por escalón (dígito n); el ataque recorre 11 escalones en 20,4·n ms (total medido; reparto en escalones: supuesto)
    static double attackStep (int n)  { return 0.0204 * n / topLevel; }
    static double decayStep (int n)   { return 0.00772 * n; }
    static double sustainStep (int n) { return 0.0619 * n; } // ST 9: infinito
    static double releaseStep (int n) { return 0.02055 * n; }
    // Con D = 0 el máximo dura una pasada del bucle antes de caer al sostenido: 13,4 ms por encima del 50 % (10,7-16,2 ms,
    // 6 notas de 50000000 en ENUeNejf_C0; con A1 D0 SL7, <= 8 ms en 3TT5nAW8gi4). Los 40-44 ms medidos antes con A0 D0 SL0
    // eran la cola analógica (por encima del 12 %: 25-29 ms). Aquí, una pasada a V0 (render usa la de su V)
    static constexpr double decayZeroHold = 0.01276;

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
        polyKnee = (float) (2.0 * hMax);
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
        for (auto& v : voices)
        {
            v.stage = Idle;
            v.level = 0;
            v.envTimer = 0.0;
            v.cap = 0.0;
            v.tPos = 0.0;
            v.high = false;
            v.sinceEdge = 1.0e9;
            v.note = -1;
        }
        lp800 = lp65 = 0.0f;
        tickAcc = 0.0;
        passAcc = 0.0;
        passIndex = 0;
        pendingTicks = 0;
        electroCounter = 8;
        electroAlt = false;
        rhythm = -1;
        recorder.rewind();
        melodyNote = -1;
        isMelodyNoteHeld = false;
        ticksToMelodyRelease = 0;
        drumTimes.fill (-1);
        lfsr = 0;
        noisePhase = 0.0;
        demoActive = false;
        pickedRhythm = -1;
        shownNotes.store (0, std::memory_order_relaxed);
        pulse.store (-1, std::memory_order_relaxed);
    }

    // Pantalla (se lee desde la UI): últimas 3 notas pulsadas, un byte por nota (nota MIDI + 1; 0 = ninguna) con la última en
    // el byte bajo; pulso del ritmo: -1 sin ritmo, 1 encendido, 0 apagado
    juce::uint32 displayNotes() const noexcept { return shownNotes.load (std::memory_order_relaxed); }
    int rhythmPulse() const noexcept { return pulse.load (std::memory_order_relaxed); }

    // Botonera y selector de modo del panel (no son parámetros ni van en el estado): los escribe el hilo de mensajes
    // (KoniSynthProcessor::vl1Key) y render los atiende al principio del bloque siguiente
    // Selector de modo del aparato (OFF no hace falta). rec: el teclado suena y graba la melodía; cal: es la
    // calculadora y no suena nada
    enum class Mode { play, rec, cal };
    std::atomic<Mode> mode { Mode::play };
    bool isCalMode() const noexcept { return mode.load() == Mode::cal; }
    // Teclas de la melodía grabada, como máscara: render las atiende al principio del bloque siguiente
    enum MelodyKey : juce::uint32 { deleteKey = 1, clearKey = 2, autoPlayKey = 4, oneKeyPlayKey = 8 };
    std::atomic<juce::uint32> melodyKeys { 0 };
    std::atomic<bool> oneKeyHeld { false };   // ONE KEY PLAY pulsada: la nota dura lo que la tecla
    SharedMelody melody;                      // copia para guardar con el proyecto
    std::atomic<bool> melodyLoadRequest { false }; // proyecto cargado: melody pasa al grabador
    // Lo que publica render para la pantalla y la botonera
    std::atomic<bool> autoPlayOn { false }, repeatArmed { false }, memoryFull { false };
    // El ritmo acabó con la melodía: el hilo de mensajes pone vl1Rhythm en Off
    std::atomic<bool> rhythmEnded { false };
    std::atomic<int> demoRequest { 0 };       // MUSIC: 1 arrancar la demo, -1 pararla
    std::atomic<bool> resetRequest { false }; // RESET: corta notas, ritmo y demo
    std::atomic<bool> rhythmArmed { false };  // RHYTHM pulsado: la siguiente tecla 0-9 elige el ritmo y no suena
    std::atomic<bool> tempoHeld { false };    // una tecla TEMPO pulsada: la pasada del bucle se acorta (tempoHeldPass)
    // Lo que publica render: demo sonando, ritmo elegido con RHYTHM + tecla (índice de patterns; -1 nada; lo consume el
    // hilo de mensajes para poner vl1Rhythm) y un contador que sube cuando la pantalla debe enseñar el tempo (RESET, MUSIC)
    std::atomic<bool> demoPlaying { false };
    std::atomic<int> rhythmPicked { -1 };
    // PANIC (hilo de audio, tras reset): el ritmo queda parado hasta otro ritmo, Play (resumeRhythm, mensajes -> audio) o la
    // siguiente nota; rhythmStoppedShown (audio -> mensajes) hace que Play / Stop enseñe "Play" con un ritmo elegido
    void stopRhythm (const Params& p)
    {
        rhythmStopped = true;
        stopRhythmSel = (int) p.vl1Rhythm->load() - 1;
        resumeRhythm.store (false);
        rhythmStoppedShown.store (true, std::memory_order_relaxed);
    }
    std::atomic<bool> resumeRhythm { false }, rhythmStoppedShown { false };
    std::atomic<int> tempoShown { 0 };

    // Teclas blancas del VL-1 (G3-B5, MIDI 55-83) -> tecla de la calculadora 0-16 (+/-, ., 0-9, ÷, ×, −, +, =; las serigrafías
    // del teclado, VL1defs.h kKeyPlusMin..kKeyEqual); -1 las negras y las de fuera del teclado
    static int calcKeyFor (int note)
    {
        static constexpr int white[17] = { 55, 57, 59, 60, 62, 64, 65, 67, 69, 71, 72, 74, 76, 77, 79, 81, 83 };
        for (int k = 0; k < 17; ++k)
            if (white[k] == note) return k;
        return -1;
    }
    // Modo CAL: teclas pulsadas, del hilo de audio (un productor) al de mensajes (un consumidor). -1 = vacía
    int popCalcKey()
    {
        int key = -1;
        calcFifo.read (1).forEach ([&] (int index) { key = calcKeys[(size_t) index]; });
        return key;
    }
    // Con una tecla TEMPO pulsada la pasada del bucle dura un 19 % menos (medido en -49kvH0t4-M: el vibrato se acelera
    // mientras se ajusta el tempo)
    static constexpr double tempoHeldPass = 0.81;

    // transport: el del host con Sync (KoniSynth.cpp); vacío, el reloj propio
    void render (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const Params& p, const StepClock::Transport& transport,
                 const UserRhythms::Bank* userBank)
    {
        const auto tempo   = (int) p.vl1Tempo->load();
        tickPeriod = 192.0 * (15 - tempo) / clockHz * sampleRate;   // en muestras

        // Panel: modo CAL (al entrar se corta todo, como el aparato, que apaga la parte musical), RESET y MUSIC
        const auto cal = isCalMode();
        if (resetRequest.exchange (false) || (cal && ! wasCal))
            silence();
        wasCal = cal;
        if (melodyLoadRequest.exchange (false))
            melody.loadInto (recorder);
        if (const auto req = demoRequest.exchange (0); req > 0 && ! cal)
            startDemo();
        else if (req < 0)
            silence();
        if (cal)
        {
            // CAL: las teclas van a la calculadora (hilo de mensajes) y no suena nada
            for (const auto meta : midi)
                if (const auto m = meta.getMessage(); m.isNoteOn())
                    pushCalcKey (calcKeyFor (m.getNoteNumber()));
            pulse.store (-1, std::memory_order_relaxed);
            stepCount.store (-1, std::memory_order_relaxed);
            demoPlaying.store (false, std::memory_order_relaxed);
            publishMelodyState();
            return;
        }

        // Poly (opción de KoniSynth, el aparato es monofónico); nunca en la demo. Al cambiar, las notas sonando se sueltan con
        // su Release (sin corte seco) y ya no reciben notas
        if (const auto poly = p.vl1Poly->load() > 0.5f && ! demoActive; poly != polyOn)
        {
            polyOn = poly;
            numHeld = 0;
            for (auto& v : voices)
            {
                v.gateOff();
                v.note = -1;
            }
        }
        // Voices: las que usa Poly; al bajarlo, las que sobran se sueltan con su Release
        if (const auto n = polyOn ? juce::jlimit (2, maxVoices, (int) p.vl1Voices->load()) : 1; n != activeVoices)
        {
            for (auto k = (size_t) n; k < voices.size(); ++k)
            {
                voices[k].gateOff();
                voices[k].note = -1;
            }
            activeVoices = n;
        }
        // Se calculan las voces en uso más las que acaban su Release fuera de ese número (Poly apagado sin haberlo
        // encendido: solo la 0, como antes de Poly)
        auto numVoices = activeVoices;
        for (auto k = maxVoices - 1; k >= numVoices; --k)
            if (voices[(size_t) k].stage != Idle)
            {
                numVoices = k + 1;
                break;
            }

        // Sonido y envolvente: los de la demo mientras suena (sus cambios de programa), si no los parámetros
        if (demoActive)
            applyDemoPreset (demoPreset);
        else
        {
            setSound (juce::jlimit (0, 9, (int) p.vl1Sound->load()));
            digits = { (int) p.vl1Attack->load(), (int) p.vl1Decay->load(), (int) p.vl1SustainLevel->load(),
                       (int) p.vl1SustainTime->load(), (int) p.vl1Release->load() };
            vib = juce::jlimit (0, 9, (int) p.vl1Vibrato->load());
        }
        // Prescaler: High ÷1 (tick 5 µs), Middle ÷2, Low ÷4; el estado alterno de Electro usa el de la octava siguiente.
        // En la demo manda también el selector de octava (supuesto: los dos vídeos de la demo están en Middle)
        const auto octIdx = 1 - juce::jlimit (-1, 1, (int) p.vl1Octave->load()); // 0 High, 1 Middle, 2 Low
        const auto trem    = demoActive ? 0 : (int) p.vl1Tremolo->load();
        tremDepth = trem;
        const auto passScale = tempoHeld.load() ? tempoHeldPass : 1.0;
        const auto balance = 0.5f * (p.vl1Balance->load() - 0.5f);
        const auto melodyGain = 2.0f * (0.5f + balance) * 0.1954f;
        const auto rhythmGain = 2.0f * (0.5f - balance) * 0.3571f;

        // Ritmo del parámetro, salvo durante la demo (lleva el suyo) y mientras el elegido con RHYTHM + tecla no ha llegado
        // aún al parámetro (lo pone el hilo de mensajes)
        const auto newRhythm = (int) p.vl1Rhythm->load() - 1; // 0 = Off
        if (pickedRhythm >= 0 && newRhythm == pickedRhythm)
            pickedRhythm = -1;
        // Parado por PANIC (stopRhythm): reset deja el ritmo en -1 y antes volvía a arrancar en el bloque siguiente desde el
        // parámetro, así que PANIC no lo paraba. Ahora vuelve, desde el principio, con otro ritmo, Play o la siguiente nota
        // (como Drum Machine y Omnichord)
        if (rhythmStopped)
        {
            auto noteOn = false;
            for (const auto meta : midi)
                noteOn = noteOn || meta.getMessage().isNoteOn();
            // Parado al acabar la melodía: el ritmo no vuelve con la nota siguiente, como en el aparato
            if (newRhythm != stopRhythmSel || resumeRhythm.exchange (false) || (noteOn && ! hasMelodyEndedRhythm))
            {
                rhythmStopped = false;
                hasMelodyEndedRhythm = false;
            }
        }
        else
            resumeRhythm.store (false); // Play con el ritmo en marcha: no queda pendiente para un PANIC posterior
        rhythmStoppedShown.store (rhythmStopped, std::memory_order_relaxed);
        if (! demoActive && ! rhythmStopped && pickedRhythm < 0 && newRhythm != rhythm)
        {
            setRhythm (newRhythm);
            tickAcc = tickPeriod;      // primer tick en la primera muestra
        }
        selectedRhythm = newRhythm;
        handleMelodyKeys(); // tras elegir voces, sonido y ritmo: la nota de One Key Play suena ya en este bloque

        // Con el host (BPM + PPQ): los ticks salen de su posición, 32 por negra, y cada paso suena en su tick absoluto dentro
        // del patrón (mismos patrones y duraciones; solo cambia el periodo del tick, sin esperar a la pasada del bucle). Con el
        // host parado el ritmo calla, como Omnichord y Drum Machine (StepClock), y el reloj propio sigue para el Electro y el
        // piloto de tempo. La demo va siempre con el reloj propio (el aparato no tiene otro)
        const auto synced = transport.bpm.has_value() && transport.ppq.has_value() && ! demoActive;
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
        static constexpr int prescale[3] = { 1, 2, 4 };

        for (int i = 0; i < out.getNumSamples(); ++i)
        {
            for (; midiIt != midi.cend() && (*midiIt).samplePosition <= i; ++midiIt)
                handleMidi ((*midiIt).getMessage());

            // Ritmo de user: se resuelve aquí porque RHYTHM + tecla o la demo pueden cambiar el ritmo dentro del bloque
            const RhythmPattern* user = rhythm >= numPatterns && userBank != nullptr ? userBank->pattern (rhythm - numPatterns) : nullptr;

            // Reloj de tempo: con el host, cada tick en su sitio; con el reloj propio, el tick queda pendiente hasta la
            // siguiente pasada del bucle (el firmware lo atiende allí)
            if (hostRunning)
            {
                for (const auto n = (long long) std::floor (hostTick); lastHostTick < n;)
                    hostTickAt (++lastHostTick, electroOn, user);
                hostTick += hostTicksPerSample;
            }
            else if ((tickAcc += 1.0) >= tickPeriod)
            {
                tickAcc -= tickPeriod;
                ++pendingTicks;
            }

            // Pasada del bucle del firmware: ticks pendientes y un paso del vibrato (descansa 2 de cada 16 pasadas). La
            // duración depende de V (vib puede cambiar dentro del bloque con la demo)
            if ((passAcc += 1.0) >= (0.01276 + 0.000165 * vib) * sampleRate * passScale)
            {
                passAcc -= (0.01276 + 0.000165 * vib) * sampleRate * passScale;
                for (; pendingTicks > 0; --pendingTicks)
                    ownTick (electroOn, synced, user);
                passIndex = (passIndex + 1) & 15;
                for (int k = 0; k < numVoices; ++k)
                    if (auto& v = voices[(size_t) k]; passIndex < 14 && v.stage != Idle && vib > 0) // qué 2 pasadas descansan: supuesto (las dos últimas)
                    {
                        ++v.vibStep;
                        v.rebuildWave (false);
                    }
                // Trémolo: un paso del registro interno por pasada (descansa en las mismas que el vibrato: supuesto; medidos
                // los escalones de 12-13 ms y el periodo), solo en el sostenido. Baja T códigos, sube T, y así, con topes en 0
                // y 15: el periodo son 2T pasadas activas (2T·16/14 pasadas: 204 ms con T7 y V0; medido en el código
                // 10566657 y en las figuras de Syntherjack, "Casio VL-1 secrets", 2018: 29,2·T ms a su reloj de 183,3 kHz
                // normalizado). Los topes explican lo medido con SL bajo (Syntherjack): SL2·T9 (I = 4) choca con 0, sube 9 y
                // da ráfagas desde silencio con cresta en I = 9 = L5 (medido 0,32-0,33 del máximo; L5 = 0,325); SL5·T9
                // (I = 10) baja a 1 = silencio y vuelve a 10 = L6 (medido 0,43-0,45; L6 = 0,41). Con SL9 el valle queda en
                // L(11 - T): medido valle/cresta 0,73 (T2; L9 = 0,75), 0,585 (T4), 0,40 (T6), 0,28 (T8), 0,17 (T9), un nivel
                // por encima de la ley desde T4 (sin explicar: pasadas de descanso o el filtro de salida)
                for (int k = 0; k < numVoices; ++k)
                    if (auto& v = voices[(size_t) k]; passIndex < 14 && v.tremRunning && v.stage == Sustain && trem > 0)
                    {
                        v.tremReg = juce::jlimit (0, regTop, v.tremReg + v.tremDir);
                        if (++v.tremCount >= trem) { v.tremCount = 0; v.tremDir = -v.tremDir; }
                        v.level = std::max (0, v.tremReg - regMute);
                    }
            }

            // Melodía: suma de las voces (una sin Poly). El bend se suaviza una vez por muestra, si alguna voz suena
            float y = 0.0f;
            auto bent = false;
            double bendRatio = 1.0;
            for (int k = 0; k < numVoices; ++k)
            {
                auto& v = voices[(size_t) k];
                v.stepEnvelope();
                if (v.stage == Idle)
                    continue;
                if (! bent)
                {
                    bendSmoothed += bendCoef * (p.bendSemitones() - bendSmoothed);
                    bendRatio = std::exp2 (bendSmoothed / 12.0);
                    bent = true;
                }
                const auto c = electroAlt ? (octIdx + 1) % 3 : octIdx;
                const auto tps = clockHz * v.keyRatio * bendRatio / prescale[c] / sampleRate; // ticks por muestra

                const auto drive = driveFor[(size_t) v.level];
                const auto vIn = v.high ? 5.0 * drive - 0.6 : -0.6;
                v.cap = vIn > v.cap ? vIn + (v.cap - vIn) * chargeCoef : v.cap * dischargeCoef;
                const auto h = drive > 1.0e-15 ? std::max (0.0, shaper (v.cap)) : 0.0;

                // Onda de pasos con corrección polyBLEP de 2 puntos en cada flanco (sin latencia): tras el último flanco
                // (sinceEdge muestras) y antes del siguiente (toNext / tps muestras)
                auto s = v.high ? h : 0.0;
                if (v.sinceEdge < 1.0)
                    s -= 0.5 * v.lastSign * h * (1.0 - v.sinceEdge) * (1.0 - v.sinceEdge);
                const auto u = v.toNext / tps;
                if (u < 1.0)
                    s += 0.5 * (v.edgeUp[(size_t) v.nextEdge] ? 1.0 : -1.0) * h * (1.0 - u) * (1.0 - u);
                y += (float) s;
                v.advanceWave (tps);
            }
            // Poly: bus de suma que satura con suavidad, como el mezclador de voces de un polifónico analógico. Sin ganancia
            // variable: una nota (|y| <= hMax) y los acordes que no pasan de 2·hMax quedan intactos, igual que en Mono; por
            // encima, rodilla tanh hacia 4·hMax (pendiente 1 en la rodilla, sin escalón). Referencias medidas con KoniBench a
            // velocidad 127: una nota -13,5 dBFS a la salida, 8 notas sin nada 0 dBFS con recorte; 2·hMax ≈ -7,5 dBFS y
            // 4·hMax ≈ -1,5 dBFS (calculado desde la nota sola). Sin sobremuestreo (latencia 0): por encima de la rodilla
            // los armónicos añadidos pueden plegarse. Sin Poly no se toca nada (bit a bit igual que el aparato)
            if (polyOn)
                y = polyBus (y);
            lp800 += lp800Coef * (melodyGain * y - lp800);

            const auto sum = lp800 + rhythmGain * nextDrum();
            lp65 += lp65Coef * (sum - lp65);
            const auto o = sum - lp65;

            for (int ch = 0; ch < out.getNumChannels(); ++ch)
                out.addSample (ch, i, o);
        }
        // Indicador de tempo: encendido la primera mitad de cada pulso (estimado; el manual solo dice que parpadea)
        pulse.store (rhythm < 0 ? -1 : (beatTicks < H ? 1 : 0), std::memory_order_relaxed);
        const auto userNow = rhythm >= numPatterns && userBank != nullptr && userBank->pattern (rhythm - numPatterns) != nullptr;
        stepCount.store (userNow && userSteps >= 0 ? userSteps : -1, std::memory_order_relaxed);
        demoPlaying.store (demoActive, std::memory_order_relaxed);
        publishMelodyState();
    }

private:
    // Cambio de ritmo (parámetro, RHYTHM + tecla o demo): el siguiente tick dispara el paso 0
    void setRhythm (int r)
    {
        rhythm = r;
        beat = 0;
        stepCounter = 1;
        drumTimes.fill (-1);
        beatTicks = -1;            // el primer tick abre el primer pulso
        userSteps = -1;
    }

    // Como setRhythm, pero con el patrón ya avanzado `offset` ticks (como si hubiera arrancado `offset` ticks antes):
    // el siguiente tick es el tick `offset` del patrón. Si cae en el límite de un paso, ese paso suena en él; si cae
    // dentro de un paso, ese paso no suena y el siguiente entra en su tick
    void setRhythmAt (int r, int offset)
    {
        setRhythm (r);
        if (r < 0 || r >= numPatterns || offset <= 0)
            return;
        const auto& pat = patterns[r];
        int length = 0;
        for (int k = 0; k < pat.numSteps; ++k)
            length += pat.steps[k].ticks;
        if (length <= 0)
            return;
        const auto pos = offset % length;
        int start = 0, k = 0;
        while (start + pat.steps[k].ticks <= pos)
            start += pat.steps[k++].ticks;
        if (start == pos) { beat = k; stepCounter = 1; }
        else              { beat = (k + 1) % pat.numSteps; stepCounter = start + pat.steps[k].ticks - pos + 1; }
        beatTicks = (offset - 1) % W;
    }

    // Sonido 0-9 del selector: forma de onda y Electro
    void setSound (int sound)
    {
        const auto waveIdx = sound < 7 ? sound : sound - 7; // Electro 1..3 = Piano, Fantasy, Violin alternando de octava
        if (waveIdx != waveIndex)
        {
            waveIndex = waveIdx;
            for (auto& v : voices)
                if (v.stage != Idle) v.rebuildWave (false);
        }
        electroOn = sound >= 7;
        if (! electroOn)
            electroAlt = false;
    }

    // RESET, entrada en CAL o parada de la demo: silencio inmediato (VL1.cpp Reset: las voces se reinician), sin ritmo
    void silence()
    {
        numHeld = 0;
        for (auto& v : voices)
        {
            v.stage = Idle;
            v.level = 0;
            v.releasePending = false;
            v.note = -1;
        }
        setRhythm (-1);
        recorder.rewind();
        melodyNote = -1;
        isMelodyNoteHeld = false;
        ticksToMelodyRelease = 0;
        isRepeatArmed = false;
        pickedRhythm = -1;
        rhythmArmed.store (false);
        demoActive = false;
        tempoShown.fetch_add (1); // la pantalla enseña el tempo (Lcd.cpp ResetSound -> SetTempo)
    }

    // MUSIC: desde silencio y con el primer tick en la muestra siguiente (se atiende en la pasada del bucle siguiente)
    void startDemo()
    {
        silence();
        demoActive = true;
        demoPos = 0;
        demoTick = 0;
        demoNote = -1;
        demoPreset = 0;
        pendingTicks = 0;
        tickAcc = tickPeriod;
        applyDemoPreset (0);
    }

    void applyDemoPreset (int k)
    {
        const auto& pr = VL1Demo::presets[juce::jlimit (0, 4, k)];
        demoPreset = k;
        setSound (pr.sound);
        digits = { pr.a, pr.d, pr.sl, pr.st, pr.r };
        vib = pr.v;
    }

    // Un tick de la demo: los eventos de este tick (DemoSong.h: Clock() dispara los de tiempo <= el contador)
    void demoTickNow()
    {
        for (; demoActive && demoPos < VL1Demo::numEvents && VL1Demo::events[demoPos].tick <= demoTick; ++demoPos)
        {
            const auto& e = VL1Demo::events[demoPos];
            switch (e.kind)
            {
                case VL1Demo::On:   voices[0].startNote (e.value); demoNote = e.value; showNote (e.value); break; // demo: monofónica
                case VL1Demo::Off:  if (e.value == demoNote) voices[0].gateOff(); break;
                case VL1Demo::Prog: applyDemoPreset (e.value); break;
                case VL1Demo::Rhy:  setRhythm (e.value); break;
                case VL1Demo::RhyMid: setRhythmAt (e.value, 32); break;
                case VL1Demo::End:  voices[0].gateOff(); setRhythm (-1); demoActive = false; break;
            }
        }
        ++demoTick;
    }

    void showNote (int note)
    {
        const auto shown = shownNotes.load (std::memory_order_relaxed);
        shownNotes.store (((shown << 8) | (juce::uint32) (note + 1)) & 0xffffffu, std::memory_order_relaxed);
    }

    void pushCalcKey (int key)
    {
        if (key < 0) return;
        calcFifo.write (1).forEach ([&] (int index) { calcKeys[(size_t) index] = key; }); // llena: se pierde la tecla
    }

    // Curva estática de la etapa de salida (EnvelopeShaper.cpp)
    static constexpr double shA = 0.131033183, shB = 0.246632173, shC = -0.219399434;
    static double shaper (double c) { return shA * c * c + shB * c + shC; }
    // Bus de Poly: lineal hasta 2·hMax; encima, T + (L - T)·tanh((|y| - T) / (L - T)) con L = 4·hMax (nunca la supera)
    float polyBus (float y) const
    {
        const auto t = polyKnee, l = 2.0f * polyKnee;
        const auto a = std::abs (y);
        if (a <= t)
            return y;
        return std::copysign (t + (l - t) * std::tanh ((a - t) / (l - t)), y);
    }

    // Tick del reloj propio, atendido en una pasada del bucle
    void ownTick (bool electro, bool synced, const RhythmPattern* user)
    {
        if (demoActive)
        {
            demoTickNow(); // antes del ritmo: un cambio de ritmo de la demo suena en este mismo tick
            electro = electroOn;
        }
        melodyTick();
        electroTick (electro);
        beatTicks = (beatTicks + 1) % W; // pulso de la pantalla: una negra (W ticks)
        // Sync con el host parado (synced): sin ritmo
        if (! synced && rhythm >= 0 && rhythm < numPatterns && --stepCounter == 0)
        {
            const auto& pat = patterns[rhythm];
            hitDrum (pat.steps[beat].drum, true);
            stepCounter = pat.steps[beat].ticks;
            beat = (beat + 1) % pat.numSteps;
        }
        else if (! synced && user != nullptr && --stepCounter == 0)
        {
            stepCounter = Q;
            hitUserStep (*user, (size_t) (++userSteps % user->numSteps));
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
        melodyTick();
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
                    hitDrum (pat.steps[k].drum, true);
                    beat = (k + 1) % pat.numSteps;
                    stepCounter = pat.steps[k].ticks;
                    break;
                }
        }
        else if (user != nullptr && stepMod (n, Q) == 0)
        {
            userSteps = stepDiv (n, Q);
            stepCounter = Q;
            hitUserStep (*user, (size_t) stepMod (userSteps, user->numSteps));
        }
    }

    // Disparo de un sonido del ritmo. exclusive: el aparato tiene un solo generador de ritmo, y un golpe corta al que suene
    // (ritmos de fábrica siempre; de usuario sin Poly). Sin exclusive (Poly), cada sonido tiene su generador y se suman
    void hitDrum (Drum d, bool exclusive)
    {
        if (exclusive)
            drumTimes.fill (-1);
        drumTimes[(size_t) d] = 0;
    }

    // Paso de un ritmo de usuario. Sin Poly, un sonido por paso como en el aparato: el del primer carril con golpe (Pock >
    // Peek > Noise; el fichero guarda todos). Con Poly, todos los del paso a la vez. Paso vacío: lo que suena sigue sonando
    void hitUserStep (const RhythmPattern& user, size_t idx)
    {
        for (const auto& [slot, lane] : user.lanes)
            if (lane[idx] != '.')
            {
                hitDrum (slot == DrumSlot::BD ? Pock : slot == DrumSlot::RS ? Peek : Noise, ! polyOn);
                if (! polyOn)
                    break;
            }
    }

    enum Stage { Idle, Attack, Hold, Decay, Sustain, Release };
    struct Digits { int a = 0, d = 0, sl = 9, st = 9, r = 0; };

    // Monofónico con prioridad a la última nota; al soltarla vuelve a la anterior aún pulsada (legato, sin reinicio de fase).
    // Con Poly (polyOn), una voz por tecla (polyNoteOn)
    // Durante la demo el teclado no hace nada (VL1.cpp HandleKey). Tras RHYTHM, una tecla 0-9 elige el ritmo (manual, cap. VI:
    // March 0 ... Beguine 9, el orden de patterns) y no suena; otra tecla anula la elección y suena (supuesto)
    void handleMidi (const juce::MidiMessage& m)
    {
        if (demoActive)
            return;
        const auto isNote = m.isNoteOn() || m.isNoteOff();
        if (isNote && recorder.isPlaying()) // Auto Play en marcha: como la demo (VL1.cpp HandleKey)
            return;
        if (m.isNoteOn())
        {
            if (rhythmArmed.exchange (false) && pickRhythm (m.getNoteNumber()))
                return;
            if (mode.load() == Mode::rec)
                recordNote (m.getNoteNumber());
            pressNote (m.getNoteNumber());
        }
        else if (m.isNoteOff())
        {
            closeRecordedNote (m.getNoteNumber());
            releaseNote (m.getNoteNumber());
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            releaseAllNotes();
        }
    }

    // RHYTHM + tecla 0-9: arranca ese ritmo. false si la tecla no es de ritmo
    bool pickRhythm (int note)
    {
        const auto key = calcKeyFor (note);
        if (key < 2 || key > 11)
            return false;
        const auto r = key - 2;
        setRhythm (r);
        tickAcc = tickPeriod; // arranca al pulsar la tecla (manual, cap. VI)
        pickedRhythm = r;
        rhythmPicked.store (r);
        return true;
    }

    // Una tecla del teclado o una nota de la melodía grabada
    void pressNote (int note)
    {
        showNote (note);
        if (polyOn)
        {
            polyNoteOn (note);
            return;
        }
        removeHeld (note);
        if (numHeld < (int) held.size())
            held[(size_t) numHeld++] = note;
        voices[0].startNote (note);
    }

    void releaseNote (int note)
    {
        if (polyOn)
        {
            for (auto& v : voices)
                if (v.note == note)
                {
                    v.gateOff();
                    v.note = -1;
                }
            return;
        }
        const auto wasLast = numHeld > 0 && held[(size_t) numHeld - 1] == note;
        removeHeld (note);
        if (! wasLast)
            return;
        if (numHeld > 0)
            voices[0].startNote (held[(size_t) numHeld - 1]);
        else
            voices[0].gateOff();
    }

    void releaseAllNotes()
    {
        numHeld = 0;
        melodyNote = -1;
        for (auto& v : voices)
        {
            v.gateOff();
            v.note = -1;
        }
    }

    //==============================================================================
    // Melodía grabada (VL1Recorder.h): lo que hacen DEL, ML-C, AUTO PLAY y ONE KEY PLAY, y sus notas

    void handleMelodyKeys()
    {
        const auto keys = melodyKeys.exchange (0);
        const auto isRecording = mode.load() == Mode::rec;
        if (isMelodyNoteHeld && ! oneKeyHeld.load())
            releaseOneKeyNote();
        if ((keys & deleteKey) != 0 && ! demoActive)
        {
            if (isRecording)
                deleteRecordedNote();
            else
                isRepeatArmed = recorder.size() > 0; // DEL y AUTO PLAY: cuatro veces (p. 20)
        }
        if ((keys & clearKey) != 0 && isRecording && ! demoActive)
        {
            silence();
            recorder.clear();
            melody.store (recorder);
        }
        if ((keys & autoPlayKey) != 0)
            toggleAutoPlay();
        if ((keys & oneKeyPlayKey) != 0 && ! demoActive)
            playOneKey();
    }

    void recordNote (int note)
    {
        const auto result = recorder.record (note);
        if (result == VL1Recorder::Stored::inserted)
            beep(); // "At this time a beep tone will be heard" (p. 19)
        melody.store (recorder);
    }

    void closeRecordedNote (int note)
    {
        if (mode.load() != Mode::rec)
            return;
        recorder.closeNote (note);
        melody.store (recorder);
    }

    void deleteRecordedNote()
    {
        if (! recorder.removePrevious())
            return;
        beep();
        melody.store (recorder);
        showRecordedNotes();
    }

    // Aviso al corregir o insertar. El manual solo dice "beep": con qué sonido y altura es un supuesto; se usa el Peek,
    // el pitido del propio generador de ritmo
    void beep() { hitDrum (Peek, true); }

    // La pantalla tras DEL: las tres notas anteriores a la posición actual, o el tempo si no queda ninguna (VL1.cpp,
    // OnDel)
    void showRecordedNotes()
    {
        shownNotes.store (0, std::memory_order_relaxed);
        for (int i = juce::jmax (0, recorder.position() - 3); i < recorder.position(); ++i)
            showNote (recorder.note (i).key);
        if (recorder.position() == 0)
            tempoShown.fetch_add (1);
    }

    // AUTO PLAY: arranca, pausa y sigue (p. 22). Con la demo sonando la para y arranca la melodía (VL1.cpp AutoPlay)
    void toggleAutoPlay()
    {
        if (demoActive)
            silence();
        if (recorder.isAutoPlayOn())
        {
            recorder.togglePause();
            if (! recorder.isPlaying())
                releaseAllNotes();
            return;
        }
        releaseAllNotes();
        recorder.startAutoPlay (isRepeatArmed ? VL1Recorder::repeatPlays : 1);
        isRepeatArmed = false;
    }

    // ONE KEY PLAY: la nota dura lo que la tecla. Desde MIDI Learn no hay "soltar": dura lo grabado
    void playOneKey()
    {
        const auto isRecording = mode.load() == Mode::rec;
        const auto note = recorder.playNext (isRecording);
        if (note < 0)
            return;
        startMelodyNote (note);
        isMelodyNoteHeld = oneKeyHeld.load();
        ticksToMelodyRelease = isMelodyNoteHeld ? 0 : recorder.note (recorder.position() - 1).gate;
        if (isRecording)
            melody.store (recorder);
    }

    void releaseOneKeyNote()
    {
        isMelodyNoteHeld = false;
        closeRecordedNote (melodyNote);
        endMelodyNote();
        if (mode.load() == Mode::play && recorder.position() == recorder.size())
            endRhythm();
    }

    void startMelodyNote (int note)
    {
        const auto previous = melodyNote;
        melodyNote = note;
        pressNote (note);
        if (previous >= 0 && previous != note)
            releaseNote (previous);
    }

    void endMelodyNote()
    {
        if (melodyNote >= 0)
            releaseNote (melodyNote);
        melodyNote = -1;
    }

    // Un tick del reloj de tempo: mide lo que se graba y toca Auto Play
    void melodyTick()
    {
        const auto cue = recorder.tick();
        if (cue.releasesNote)
            endMelodyNote();
        if (cue.noteToStart >= 0)
            startMelodyNote (cue.noteToStart);
        if (cue.hasFinished)
            endRhythm();
        if (ticksToMelodyRelease > 0 && --ticksToMelodyRelease == 0)
            releaseOneKeyNote();
    }

    // El ritmo se para al acabar la última nota de One Key Play y de Auto Play (ToDo.txt del emulador, 11/10/2005; el
    // manual no lo dice)
    void endRhythm()
    {
        if (rhythm < 0)
            return;
        setRhythm (-1);
        pickedRhythm = -1;
        rhythmStopped = true;
        hasMelodyEndedRhythm = true;
        stopRhythmSel = selectedRhythm;
        rhythmEnded.store (true);
    }

    void publishMelodyState()
    {
        autoPlayOn.store (recorder.isAutoPlayOn(), std::memory_order_relaxed);
        repeatArmed.store (isRepeatArmed, std::memory_order_relaxed);
        memoryFull.store (recorder.isOverflowShown(), std::memory_order_relaxed);
    }

    // Poly: una voz por tecla. Tecla ya sonando: esa misma voz (como el legato del aparato, sin reiniciar la fase); si no,
    // una voz en silencio; si no hay, la que lleva más tiempo (robo). Las voces comparten sonido, dígitos, V y T
    // Solo las activeVoices primeras (Voices)
    void polyNoteOn (int note)
    {
        const auto used = std::span<Voice> (voices.data(), (size_t) activeVoices);
        Voice* target = nullptr;
        for (auto& v : used)
            if (v.note == note) { target = &v; break; }
        if (target == nullptr)
            for (auto& v : used)
                if (v.stage == Idle && v.note < 0) { target = &v; break; }
        for (const auto released : { true, false }) // robo: antes una voz ya soltada (en relajación), luego cualquiera
            if (target == nullptr)
                for (auto& v : used)
                    if ((! released || v.note < 0) && (target == nullptr || v.age < target->age)) target = &v;
        target->note = note;
        target->age = ++voiceAge;
        target->startNote (note);
    }

    void removeHeld (int note)
    {
        int j = 0;
        for (int k = 0; k < numHeld; ++k)
            if (held[(size_t) k] != note)
                held[(size_t) j++] = held[(size_t) k];
        numHeld = j;
    }

    // Voz del chip: envolvente, oscilador de pasos y etapa de salida (condensador). El aparato tiene una sola (voices[0]);
    // con Poly (opción de KoniSynth, apagada por defecto) hay maxVoices iguales. Lo común (sonido, dígitos, V, T) es de VL1
    struct Voice
    {
        VL1* e = nullptr;
        Stage stage = Idle;
        int level = 0;
        double envTimer = 0.0;
        bool releasePending = false;
        // Oscilador de pasos
        int keyN = 382, vibStep = 0;
        double keyRatio = 1.0;
        std::array<int, 17> stepStart {};
        std::array<int, 16> edgeTick {};
        std::array<bool, 16> edgeUp {};
        int numEdges = 0, nextEdge = 0, cycleTicks = 0;
        double tPos = 0.0, toNext = 1.0, sinceEdge = 1.0e9, lastSign = 1.0;
        bool high = false;
        double cap = 0.0;
        bool tremRunning = false;      // el trémolo corre desde que la nota llega al sostenido
        int tremReg = 0, tremDir = -1, tremCount = 0; // registro interno del sostenido (0-15), sentido y pasos en ese sentido
        int susLeft = 0;               // escalones de sostenido que quedan (ST < 9)
        // Poly: nota que la ocupa (-1 ninguna) y orden de llegada (se roba la más antigua)
        int note = -1;
        juce::uint32 age = 0;

        // Tecla: G3 (MIDI 55) = posición 0 en Middle. Fuera de las 29 teclas del aparato (extensión): la tecla de la misma clase
        // dentro del teclado, desplazada por octavas exactas (multiplica el ritmo de ticks)
        void startNote (int midiNote)
        {
            auto pos = midiNote - 55;
            auto octMul = 1.0;
            while (pos < 0)  { pos += 12; octMul *= 0.5; }
            while (pos > 28) { pos -= 12; octMul *= 2.0; }
            keyN = ntab[pos];
            keyRatio = KoniTuning::ratio (midiNote) * octMul;
            vibStep = 0; // el triángulo arranca en 0 con cada nota (supuesto: la fase al pulsar no está medida)
            tremRunning = false; // trémolo: espera al sostenido de esta nota
            const auto fromSilence = stage == Idle;
            if (fromSilence)
                cap = 0.0;
            rebuildWave (fromSilence); // Voice.cpp: la fase solo se reinicia si la voz estaba en silencio
            releasePending = false;
            if (e->digits.a == 0)
            {
                level = topLevel;
                attackDone();
            }
            else
            {
                level = 0; // nivel de partida del ataque: supuesto (el emulador usa una tabla attackBegin no medida)
                stage = Attack;
                envTimer = attackStep (e->digits.a) * e->sampleRate;
            }
        }

        // N efectivo (vibrato incluido) -> pasos de la onda. restart: desde el paso 0; si no, conserva el paso actual y su avance
        // (el hardware recargaría el contador en algún punto del paso: supuesto)
        void rebuildWave (bool restart)
        {
            auto n = keyN;
            if (e->vib > 0 && vibStep > 0)
            {
                // Triángulo entero de periodo 4V pasos: 0, -1 .. -V, .. 0, .. +V, .. 0 (primero hacia N menor = más agudo)
                const auto r = vibStep % (4 * e->vib);
                const auto kp = r <= e->vib ? -r : r <= 3 * e->vib ? r - 2 * e->vib : 4 * e->vib - r;
                const auto k = keyN < 256 ? (kp < 0 ? -((-kp + 1) >> 1) : (kp + 1) >> 1) : kp; // a la mitad, redondeo hacia fuera
                const auto m = keyN - 1;
                n = (m & ~0xF) + juce::jlimit (0, 15, (m & 0xF) + k) + 1; // nibble bajo con saturación, sin acarreo
            }
            const auto& w = waves[e->waveIndex];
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
            else if (e->digits.d > 0) { stage = Decay; envTimer = decayStep (e->digits.d) * e->sampleRate; if (level <= sustainIndex (e->digits.sl)) startSustain(); }
            else                   { stage = Hold; envTimer = (0.01276 + 0.000165 * e->vib) * e->sampleRate; } // una pasada (decayZeroHold)
        }

        void startSustain()
        {
            level = std::min (level, sustainIndex (e->digits.sl));
            // ST 0: corte al llegar al sostenido (medido). Nivel 0 (SL 0-2): la nota acaba, salvo con trémolo y ST 9, que la
            // mantiene sonando a ráfagas desde silencio (Syntherjack, código 10029009). Con ST < 9 los escalones del
            // sostenido son los de su nivel audible: con nivel 0 acaba (supuesto)
            susLeft = level;
            if (e->digits.st == 0 || (level <= 0 && (e->tremDepth <= 0 || e->digits.st < 9))) { level = 0; stage = Idle; return; }
            stage = Sustain;
            envTimer = e->digits.st >= 9 ? -1.0 : sustainStep (e->digits.st) * e->sampleRate;
            tremReg = level > 0 ? level + regMute : sustainReg[juce::jlimit (0, 9, e->digits.sl)];
            tremDir = -1; // baja primero (medido en dos aparatos: la primera rampa del sostenido es de bajada)
            tremCount = 0;
            tremRunning = true;
        }

        void startRelease()
        {
            if (e->digits.r == 0 || level <= 0) { level = 0; stage = Idle; return; }
            stage = Release;
            envTimer = releaseStep (e->digits.r) * e->sampleRate;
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
                    else envTimer += attackStep (e->digits.a) * e->sampleRate;
                    break;
                case Hold:
                    startSustain();
                    break;
                case Decay:
                    if (--level <= sustainIndex (e->digits.sl)) startSustain();
                    else envTimer += decayStep (e->digits.d) * e->sampleRate;
                    break;
                case Sustain:
                    // ST < 9: el sostenido baja un código del registro por escalón (el mismo que mueve el trémolo: supuesto) y
                    // dura los escalones de su nivel audible, como sin trémolo
                    if (--susLeft <= 0) { level = 0; stage = Idle; }
                    else
                    {
                        tremReg = std::max (0, tremReg - 1);
                        level = std::max (0, tremReg - regMute);
                        envTimer += sustainStep (e->digits.st) * e->sampleRate;
                    }
                    break;
                case Release:
                    if (--level <= 0) { level = 0; stage = Idle; }
                    else envTimer += releaseStep (e->digits.r) * e->sampleRate;
                    break;
                case Idle:
                    break;
            }
        }
    };

    // Pock: cuadrada 0/1 a reloj/256 (781,25 Hz), 30 periodos, nivel -1/15 cada 2 periodos; Peek: reloj/128 (1562,5 Hz).
    // Medido en la salida de línea de nKg4pfCLgnE: 780,1 y 1559,0 Hz (reloj de esa unidad 199,7 kHz), 15 niveles lineales.
    // Noise (salida de línea de eIcca7-rJ8s, 47 golpes; reloj de esa unidad 194,7 kHz, tiempos normalizados):
    //  - Envolvente: 15 niveles lineales, 8 escalones de 5 ms (15..8) y 7 de 20 ms (7..1): 180 ms. Medido el nivel 1/15
    //    durante un escalón lento más que en el emulador (error RMS 0,9 % en los 7 escalones lentos).
    //  - La misma secuencia en cada golpe (correlación entre golpes 0,94, como el Pock determinista 0,96): el generador se
    //    reinicia en cada disparo. La secuencia real no está identificada (no es este LFSR en ninguna fase ni reloj de 6 a
    //    210 kHz): se usa el LFSR del emulador (16 bits, tomas 15, 14, 12, 3, realimentación invertida) desde el estado 0.
    //  - Densidad: medido -3,3 ± 0,8 dB frente al ruido de 50 kHz a la misma amplitud (energía en las bandas de Pock y
    //    Peek de la misma grabación). Reloj/2 = 100 kHz lo explica sin cambiar la amplitud (calculado -3,1 dB) y es un
    //    divisor como los de Pock (/256) y Peek (/128): deducción, no medido (con 20 kHz de banda no se distingue de una
    //    amplitud ×0,68). Espectro blanco de 0,76 a 14,4 kHz (±2,5 dB): medido
    // Suma de los generadores del ritmo (sin Poly suena uno como mucho: hitDrum exclusivo, la suma es ese mismo valor). Con
    // Poly y golpes simultáneos, la suma pasa por la misma rodilla tanh que las voces (polyBus) con el pico de un golpe (1)
    // en lugar de hMax: intacta hasta 2, tiende a 4 (supuesto de diseño, como el bus de voces; el aparato no lo tiene)
    float nextDrum()
    {
        auto sum = 0.0f;
        for (int d = 0; d < 3; ++d)
            if (drumTimes[(size_t) d] >= 0)
                sum += drumSample ((Drum) d);
        if (! polyOn)
            return sum;
        const auto a = std::abs (sum);
        return a <= 2.0f ? sum : std::copysign (2.0f + 2.0f * std::tanh ((a - 2.0f) / 2.0f), sum);
    }

    float drumSample (Drum drum)
    {
        auto& drumTime = drumTimes[(size_t) drum];
        if (drumTime == 0 && drum == Noise)
        {
            lfsr = 0;
            noisePhase = 0.0;
        }
        const auto tau = (double) drumTime++ / sampleRate;
        if (drum == Noise)
        {
            int steps;
            if (tau < 0.040)      steps = (int) (tau / 0.005);
            else if (tau < 0.180) steps = 8 + (int) ((tau - 0.040) / 0.020);
            else                  { drumTime = -1; return 0.0f; }

            noisePhase += clockHz / 2.0 / sampleRate;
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
    int waveIndex = 0, vib = 0;    // forma de onda y V vigentes (comunes a las voces)
    int tremDepth = 0;             // T vigente (lo lee startSustain)
    static constexpr int maxVoices = 16; // Poly: tope del parámetro vl1Voices (opción de KoniSynth; el aparato tiene una)
    int activeVoices = 1;                // voces en uso: 1 sin Poly; con Poly, vl1Voices
    std::array<Voice, maxVoices> voices = [this] { std::array<Voice, maxVoices> a {}; for (auto& v : a) v.e = this; return a; }();
    juce::uint32 voiceAge = 0;
    float polyKnee = 1.0f; // rodilla del bus de Poly: 2·hMax, la cima de una voz a nivel máximo (prepare)
    bool polyOn = false;           // Poly del bloque actual (nunca durante la demo)
    // Relojes: tempo (ticks) y pasadas del bucle
    double tickAcc = 0.0, passAcc = 0.0;
    int passIndex = 0, pendingTicks = 0;
    double hostTick = 0.0;          // posición del host en ticks (Sync)
    long long lastHostTick = 0;     // último tick del host ya disparado
    bool hostLocked = false;        // el bloque anterior siguió al host
    int electroCounter = 8;
    bool electroAlt = false;
    int rhythm = -1, beat = 0, stepCounter = 1, beatTicks = -1;
    std::array<int, 3> drumTimes { -1, -1, -1 }; // muestras desde el golpe de Pock, Peek y Noise; -1 = callado
    long long userSteps = -1;
    std::atomic<long long> stepCount { -1 };
    std::atomic<juce::uint32> shownNotes { 0 };
    std::atomic<int> pulse { -1 };
    unsigned lfsr = 0;
    double noisePhase = 0.0;
    // Panel (solo hilo de audio salvo los atómicos públicos)
    double tickPeriod = 1.0;        // muestras por tick de tempo
    bool electroOn = false, wasCal = false;
    bool demoActive = false;
    int demoPos = 0, demoTick = 0, demoNote = -1, demoPreset = 0;
    int pickedRhythm = -1;          // elegido con RHYTHM + tecla, hasta que el parámetro lo refleje
    bool rhythmStopped = false;     // PANIC: sin ritmo hasta otro ritmo, Play o la siguiente nota (stopRhythm)
    int stopRhythmSel = -1;         // ritmo elegido (índice, -1 Off) cuando se paró
    int selectedRhythm = -1;        // el del parámetro en este bloque
    bool hasMelodyEndedRhythm = false; // parado por el final de la melodía, no por PANIC
    VL1Recorder recorder;
    int melodyNote = -1;            // nota de la melodía que suena; -1, ninguna
    bool isMelodyNoteHeld = false;  // la mantiene la tecla ONE KEY PLAY
    int ticksToMelodyRelease = 0;   // o se suelta sola tras estos ticks; 0, no
    bool isRepeatArmed = false;     // DEL pulsada en PLAY: AUTO PLAY sonará cuatro veces
    juce::AbstractFifo calcFifo { 64 };
    std::array<int, 64> calcKeys {};
};
