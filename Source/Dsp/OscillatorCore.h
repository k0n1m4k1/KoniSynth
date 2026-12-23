// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

//==============================================================================
// Selección de la ruta SIMD (global para todas las instancias del proceso).
// Activa = la CPU tiene AVX2 && la autoprueba de arranque pasó && el usuario no la ha desactivado en Settings.
struct SimdStatus
{
    std::atomic<bool> cpuHasAvx2 { false }, selfTestPassed { false }, userEnabled { true }, tested { false };
    std::atomic<double> maxError { 0.0 };
};

static SimdStatus& simdStatus()
{
    static SimdStatus status;
    return status;
}

static bool simdActive()
{
    auto& s = simdStatus();
    return s.cpuHasAvx2.load() && s.selfTestPassed.load() && s.userEnabled.load();
}

//==============================================================================
// Osciladores. phase en [0, 1), dt = f / fs (incremento de fase por muestra).

// PolyBLEP: corrige la discontinuidad de saw/square para reducir aliasing.
static float polyBlep (double t, double dt)
{
    if (t < dt)       { t /= dt;               return (float) (t + t - t * t - 1.0); }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt;    return (float) (t * t + t + t + 1.0); }
    return 0.0f;
}

// Formas mezcla, códigos 6..11 (konisimd::kWaveMix): en las listas de formas (wave, osc2Wave, osc3Wave, modWave) son las
// opciones 4..9 (waveFromChoice). Los códigos 4 y 5 quedan libres: eran Wavetable y Sample de Osc 2 y Osc 3, fuentes propias
// desde el formato de preset 8 (osc2WtLevel, osc2SampleLevel...); osc2WaveFromChoice es ya la misma correspondencia
// Desde el formato 13 las opciones son 0 Sine, 1 Triangle, 2 Saw Up, 3 Saw Down, 4 Square, 5 Tri-Saw (Minimoog), 6..9
// mezclas del Prophet 5, 10 Saw+Pulse 1:1 (Juno-106): códigos 0, 1, 2, 2, 3, 6..11. Saw Down es la sierra con el signo
// cambiado (waveSign): cada oscilador multiplica su salida (o su nivel) por él; sola suena igual, cuenta al mezclarse con
// otro oscilador, con sync, en la FM / AM del Complex o como modulador
// Opción 11, Super Saw (JP-8000): para el núcleo es la sierra (código 2); la voz la toca con siete carriles (SuperSaw abajo)
enum Wave { sine, triangle, saw, square, triSaw = 6, sawPulse, sawTri, triPulse, sawTriPulse, sawPulseJuno };
constexpr int superSawChoice = 11;
static bool isSuperSaw (int choice) { return choice == superSawChoice; }
static int waveFromChoice (int choice) { return choice == 3 || choice == superSawChoice ? saw : choice == 4 ? square : choice >= 5 ? choice + 1 : choice; }
static float waveSign (int choice) { return choice == 3 ? -1.0f : 1.0f; }
static int osc2WaveFromChoice (int choice) { return waveFromChoice (choice); }
static bool isMixWave (int wave) { return wave >= konisimd::kFirstMixWave && wave <= konisimd::kLastMixWave; }
static const konisimd::WaveMix& waveMix (int wave) { return konisimd::kWaveMix[wave - konisimd::kFirstMixWave]; }
// La forma sigue al mando Pulse Width (cuadrada o mezcla con pulso)
static bool waveUsesPw (int wave) { return wave == square || (isMixWave (wave) && waveMix (wave).pulse != 0.0); }

// Triángulo/sierra del Minimoog (osciladores 1 y 2): mezcla pasiva de sierra y triángulo en el selector de forma, sierra
// por 47 kΩ y triángulo por 10 kΩ -> pesos 10/57 y 47/57 (2AMLogic/gf180-monosynth, issue #48, que cita a Esqueda, Bilbao
// y Välimäki 2016). Comprobado contra un Model D grabado ("The Moog Minimoog Sawtooth-Triangular Waveform", YouTube,
// AutomaticGainsay): h2..h10 a 1,0 dB RMS del modelo. El triángulo es el plegado de la sierra (mínimo en su salto), como en
// el VCO; la polaridad relativa no se distingue por los armónicos. Rango -1..+0,825, sin continua
//
// Prophet-5 rev 1/2 (Sequential Circuits, Service Manual, esquema SD411 "Voice 1" y §2-28): SSM2030 con sierra 0-10 V
// (R453/R444 22 kΩ), pulso 0-7,5 V, alto cuando la sierra supera la tensión de anchura (100 % con 0 V), y en el osc B
// un triángulo bipolar = 4·máx(sierra, 5 V) - 2·sierra - 15 (U457: R445 10 kΩ, R446/R447 20 kΩ; pseudo-triángulo
// sujeto a 5 V por R489 15 kΩ / R487 7,5 kΩ): pendientes ±2 V/V, 10 V pico a pico y máximo en el salto de la sierra
// (derivado del esquema con TRI SYM ajustado a pendientes iguales; el manual no da su amplitud). Interruptores 4016 /
// 13202; osc A: sierra y pulso por 10 kΩ cada uno al mismo nodo (promedio 10 : 7,5); osc B: sierra y pulso por 10 kΩ al
// búfer U456 (200 kΩ a masa), y búfer por 10 kΩ y triángulo por 3,3 kΩ al nodo de salida. Pesos en konisimd::kWaveMix,
// normalizados a suma 1. La rev 3 (CEM3340) no está comprobada.
//
// Juno-106: el módulo de voz (80017A) suma sierra y pulso por dentro y el manual de servicio no da sus valores. Medido en
// una grabación sin chorus (YouTube luUkWW8j7HQ, Juno-106 frente a Super JX, Do1 = 32,7 Hz): con la función de transferencia
// de su sierra sola, la mezcla da pulso/sierra = 0,99 ± 0,02 en amplitud de pico (h3..h15) y la fase de cada impar
// coincide con la de la sierra en menos de 4°: el pulso está alto al final de la rampa, como en el Prophet-5. Pesos 1 : 1.
//
// pw: ancho de pulso de la cuadrada (0,5 = cuadrada simétrica). El pulso de ancho d tiene media 2d - 1:
// se resta para que PWM no mueva el DC (que el filtro y la válvula verían como un desplazamiento lento).
// blep = false: forma ingenua (el motor Synth corrige los saltos con minBLEP, Dsp/MinBlep.h)
static float oscillator (int wave, double t, double dt, float pw = 0.5f, bool blep = true)
{
    if (isMixWave (wave))
    {
        // Saltos: -2·(sierra + pulso) en t = 0 y +2·pulso en t = 1 - d
        const auto& m = waveMix (wave);
        const auto d = (double) pw;
        auto v = m.saw * (2.0 * t - 1.0) + m.tri * (1.0 - 4.0 * std::abs (t - 0.5))
               + m.pulse * ((t >= 1.0 - d ? 1.0 : -1.0) - (2.0 * d - 1.0));
        if (blep)
            v += -(m.saw + m.pulse) * polyBlep (t, dt) + m.pulse * polyBlep (std::fmod (t + d, 1.0), dt);
        return (float) v;
    }
    switch (wave)
    {
        case triangle: return (float) (1.0 - 4.0 * std::abs (t - 0.5));
        case saw:      return (float) (2.0 * t - 1.0) - (blep ? polyBlep (t, dt) : 0.0f);
        case square:
        {
            const auto d = (double) pw;
            auto pulse = t < d ? 1.0f : -1.0f;
            if (blep)
                pulse += polyBlep (t, dt) - polyBlep (std::fmod (t + 1.0 - d, 1.0), dt);
            return 0.7f * (pulse - (float) (2.0 * d - 1.0)); // 0.7: RMS 1 -> ~0.7, como el seno
        }
        default:       return (float) std::sin (juce::MathConstants<double>::twoPi * t);
    }
}

// Ganancia de un oscilador periódico según su incremento dt = f / fs: 1 hasta 0,45, coseno alzado hasta 0 en 0,5 (Nyquist) y 0
// por encima. minBLEP y los mipmaps limitan los armónicos, pero no la fundamental: por encima de Nyquist se plegaba a nivel
// completo (Osc 2 en seno, nota 127 y +2 oct: 50 175 Hz -> 2175 Hz a -25 dBFS con fs = 48 kHz, medido externamente). La
// fase sigue avanzando. Entre 0,45 y 0,5 de fs la fundamental está a 19,8-22,05 kHz (44,1 kHz) o 21,6-24 kHz (48 kHz). Con
// dt <= 0,45 da 1 exacto: el sonido de siempre, bit a bit
static float nyquistGain (double dt)
{
    const auto a = std::abs (dt);
    if (a <= 0.45)
        return 1.0f;
    if (a >= 0.5)
        return 0.0f;
    return (float) (0.5 + 0.5 * std::cos (juce::MathConstants<double>::pi * (a - 0.45) / 0.05));
}

// Super Saw del Roland JP-8000 (1996): siete sierras, una central y seis desafinadas. Cifras de A. Szabo, "How to Emulate
// the Super Saw" (KTH, 2010), comprobadas en el PDF:
// - Relación de cada sierra con la central, 1 + offset·d (tabla 1, p. 9: medido a Do5 = 523,3572 Hz con Detune al máximo):
//   -0,11002313, -0,06288439, -0,01952356, 0, +0,01991221, +0,06216538, +0,10745242. Asimétrica, como en el aparato
// - d = curva del mando Detune (x = 0..1, 128 pasos / 127): polinomio de grado 11 ajustado a 17 medidas (p. 12); d(1) = 1, y
//   d(0,5) ≈ 0,097: casi plano hasta la mitad, empinado desde 0,9. A 100 %, las extremas a -202 / +177 ct (calculado)
// - Mix (x = 0..1, p. 15): central -0,55366·x + 0,99785; las seis, -0,73764·x² + 1,2841·x + 0,044372. La suma no se
//   normaliza: el JP-8000 sube de nivel con Mix (con fases al azar, +3,6 dB de potencia a 100 % frente a 0 %, calculado)
// - Fases al azar en cada nota y fijas mientras suena (p. 20-21); sierras sin limitar en banda en el original (el aliasing
//   es parte de su sonido, p. 17); aquí con minBLEP, como todo el motor Synth (que no emula: personalidad propia)
// - Pasa-altos tras la suma, en la fundamental de la central y siguiéndola (p. 17-19). El orden no consta en la tesis:
//   1 polo [E] (refinable midiendo un JP-8000 grabado)
struct SuperSaw
{
    static constexpr double offsets[7] { -0.11002313, -0.06288439, -0.01952356, 0.0, 0.01991221, 0.06216538, 0.10745242 };
    static double detuneCurve (double x)
    {
        static constexpr double c[12] { 10028.7312891634, -50818.8652045924, 111363.4808729368, -138150.6761080548,
                                        106649.6679158292, -53046.9642751875, 17019.9518580080, -3425.0836591318,
                                        404.2703938388, -24.1878824391, 0.6717417634, 0.0030115596 };
        x = juce::jlimit (0.0, 1.0, x);
        double y = 0.0;
        for (const auto k : c)
            y = y * x + k; // Horner, de x^11 a x^0
        return juce::jlimit (0.0, 1.0, y); // el ajuste da 0,003 en x = 0 y puede rozar el negativo cerca de 0
    }
    static float centreGain (float mix) { return -0.55366f * mix + 0.99785f; }
    static float sideGain (float mix) { return -0.73764f * mix * mix + 1.2841f * mix + 0.044372f; }

    // Pasa-altos de 1 polo en la fundamental (TPT: estable con la frecuencia cambiando en cada muestra), estéreo
    struct Hpf
    {
        float sL = 0.0f, sR = 0.0f;
        void reset() { sL = sR = 0.0f; }
        // dt = f / fs de la sierra central
        void process (double dt, float& l, float& r)
        {
            const auto g = (float) std::tan (juce::MathConstants<double>::pi * juce::jlimit (1.0e-6, 0.45, dt));
            const auto G = g / (1.0f + g);
            const auto vl = (l - sL) * G, vr = (r - sR) * G;
            const auto lpL = vl + sL, lpR = vr + sR;
            sL = lpL + vl;
            sR = lpR + vr;
            l -= lpL;
            r -= lpR;
        }
    };
};

// Forma del triángulo analógico (mandos TriSym y TriRound por oscilador; solo la forma Triangle). Medido en dos Minimoog
// Model D (YouTube CD89Mt1TRnU, 24:27, Do3 = 128,5 Hz): h2 -24/-27 dB y h4 -41/-42 dB (el ideal no tiene pares), h3 -22/-26 dB
// (ideal -19,1). Modelo, ajustado a h2..h8 con error RMS 1,3 / 1,6 dB:
//   redondeo r: y = (1 - r)·x + r·sin(π/2·x)  (puntas suaves; r = 1 es un seno). Aparatos medidos: r = 0,29 / 0,52
//   asimetría a: y + a·(y² - m)  (armónicos pares). Aparatos medidos: a = 0,115 / 0,105; a = 0,22·TriSym (50 % ≈ Model D)
// m es la media de y² (x recorre [-1, 1] de forma uniforme): m = (1 - r)²/3 + r²/2 + 8·r·(1 - r)/π², sin continua.
// En el plugin, la etapa tanh de la entrada del filtro ya redondea las puntas (triángulo ideal a 130,8 Hz: h3 -22 dB con el
// filtro, -19 dB sin él; medido con KoniBench): a través del filtro, Sym 50-60 % y Round 0-20 % dan 1,4-3,0 dB RMS (h2..h8)
// Con TriSym = TriRound = 0 no se llama: el triángulo de siempre, bit a bit
struct TriShape
{
    float a = 0.0f, r = 0.0f, m = 1.0f / 3.0f;
    bool active = false;
    void set (float sym, float round)
    {
        a = 0.22f * sym; r = round;
        m = (1.0f - r) * (1.0f - r) / 3.0f + 0.5f * r * r + 8.0f * r * (1.0f - r) / (juce::MathConstants<float>::pi * juce::MathConstants<float>::pi);
        active = sym > 0.0f || round > 0.0f;
    }
    float operator() (float x) const
    {
        const auto y = (1.0f - r) * x + r * std::sin (juce::MathConstants<float>::halfPi * x);
        return y + a * (y * y - m);
    }
};

//==============================================================================
// Referencia escalar sobre UnisonLanes: misma semántica que la voz (bucle del unísono y complexSample).
static void unisonStepScalar (konisimd::UnisonLanes& l, int wave, double dt, float pw, float& left, float& right, const TriShape& tri = {})
{
    left = right = 0.0f;
    const auto shaped = tri.active && wave == triangle;
    for (int u = 0; u < konisimd::kLanes; ++u)
    {
        auto s = oscillator (wave, l.phase[u], dt * l.ratio[u], pw, false);
        if (shaped)
            s = tri (s);
        left  += s * l.gainL[u];
        right += s * l.gainR[u];
        l.phase[u] += dt * l.ratio[u];
        l.phase[u] -= std::floor (l.phase[u]); // [0, 1) aunque el paso supere un ciclo (notas altas con Pitch Env)
    }
}

static void complexStepScalar (konisimd::UnisonLanes& l, const konisimd::ComplexArgs& a, double dtP,
                               float& left, float& right, float& firstMod)
{
    left = right = 0.0f;
    for (int u = 0; u < konisimd::kLanes; ++u)
    {
        const auto dtPLane = dtP * l.ratio[u];
        const auto dtM = a.external ? a.extDtM : dtPLane * a.modRatio;
        const auto m = a.external ? (float) a.extMod : (float) a.modSign * oscillator (a.modWave, l.modPhase[u], dtM);
        if (u == 0)
            firstMod = m;
        const auto dtInst = dtPLane + a.fmIndex * dtM * (double) m;
        auto s = oscillator (a.wave, l.phase[u], std::abs (dtInst), (float) a.pw, false);
        s *= (float) (1.0 - a.am) + (float) a.am * m;
        l.inc[u] = dtInst;
        l.mod[u] = m;
        left  += s * l.gainL[u];
        right += s * l.gainR[u];

        auto wrapped = a.extWrapped;
        auto modEnd = a.extPhaseEnd;
        if (! a.external)
        {
            l.modPhase[u] += dtM;
            wrapped = l.modPhase[u] >= 1.0;
            l.modPhase[u] -= std::floor (l.modPhase[u]); // Ratio 16 en notas altas: más de un ciclo por muestra
            modEnd = l.modPhase[u];
        }
        l.phase[u] += dtInst;
        l.phase[u] -= std::floor (l.phase[u]);
        if (a.sync && wrapped)
        {
            l.phase[u] = modEnd / dtM * std::abs (dtInst); // > 1 si la portadora da más de un ciclo por muestra
            l.phase[u] -= std::floor (l.phase[u]);
        }
    }
}

struct FmAlgorithms
{
    static constexpr std::uint8_t flags[32][6] = {
        { 0xc1, 0x11, 0x11, 0x14, 0x01, 0x14 }, { 0x01, 0x11, 0x11, 0x14, 0xc1, 0x14 }, { 0xc1, 0x11, 0x14, 0x01, 0x11, 0x14 },
        { 0xc1, 0x11, 0x94, 0x01, 0x11, 0x14 }, { 0xc1, 0x14, 0x01, 0x14, 0x01, 0x14 }, { 0xc1, 0x94, 0x01, 0x14, 0x01, 0x14 },
        { 0xc1, 0x11, 0x05, 0x14, 0x01, 0x14 }, { 0x01, 0x11, 0xc5, 0x14, 0x01, 0x14 }, { 0x01, 0x11, 0x05, 0x14, 0xc1, 0x14 },
        { 0x01, 0x05, 0x14, 0xc1, 0x11, 0x14 }, { 0xc1, 0x05, 0x14, 0x01, 0x11, 0x14 }, { 0x01, 0x05, 0x05, 0x14, 0xc1, 0x14 },
        { 0xc1, 0x05, 0x05, 0x14, 0x01, 0x14 }, { 0xc1, 0x05, 0x11, 0x14, 0x01, 0x14 }, { 0x01, 0x05, 0x11, 0x14, 0xc1, 0x14 },
        { 0xc1, 0x11, 0x02, 0x25, 0x05, 0x14 }, { 0x01, 0x11, 0x02, 0x25, 0xc5, 0x14 }, { 0x01, 0x11, 0x11, 0xc5, 0x05, 0x14 },
        { 0xc1, 0x14, 0x14, 0x01, 0x11, 0x14 }, { 0x01, 0x05, 0x14, 0xc1, 0x14, 0x14 }, { 0x01, 0x14, 0x14, 0xc1, 0x14, 0x14 },
        { 0xc1, 0x14, 0x14, 0x14, 0x01, 0x14 }, { 0xc1, 0x14, 0x14, 0x01, 0x14, 0x04 }, { 0xc1, 0x14, 0x14, 0x14, 0x04, 0x04 },
        { 0xc1, 0x14, 0x14, 0x04, 0x04, 0x04 }, { 0xc1, 0x05, 0x14, 0x01, 0x14, 0x04 }, { 0x01, 0x05, 0x14, 0xc1, 0x14, 0x04 },
        { 0x04, 0xc1, 0x11, 0x14, 0x01, 0x14 }, { 0xc1, 0x14, 0x01, 0x14, 0x04, 0x04 }, { 0x04, 0xc1, 0x11, 0x14, 0x04, 0x04 },
        { 0xc1, 0x14, 0x04, 0x04, 0x04, 0x04 }, { 0xc4, 0x04, 0x04, 0x04, 0x04, 0x04 },
    };

    // Texto para la UI: conexiones y portadoras (p. ej. "6>5>4>3  2>1 | out 1,3 | fb 6")
    static juce::String describe (int alg)
    {
        juce::StringArray buses[3];
        juce::StringArray edges, carriers;
        int fbIn = 0, fbOut = 0;
        for (int i = 0; i < 6; ++i)
        {
            const auto f = flags[alg][i];
            const auto op = juce::String (6 - i);
            const auto in = (f >> 4) & 3, out = f & 3;
            if (f & 0x40) fbIn = 6 - i;
            if (f & 0x80) fbOut = 6 - i;
            if (in != 0)
                for (const auto& m : buses[in])
                    edges.add (m + ">" + op);
            if (out == 0) carriers.add (op);
            else if (f & 4) buses[out].add (op);
            else buses[out] = juce::StringArray (op);
        }
        carriers.sort (false);
        return edges.joinIntoString (" ") + "  |  out " + carriers.joinIntoString (",")
               + "  |  fb " + (fbOut == fbIn ? juce::String (fbIn) : juce::String (fbOut) + ">" + juce::String (fbIn));
    }
};

// sin(2π·t) en float con el polinomio de la ruta AVX2 (Taylor hasta a^11 tras plegar a [-π/2, π/2]; error < 6e-8 + redondeo)
static float sin2piPoly (float t)
{
    auto x = t - std::floor (t + 0.5f); // redondeo al entero más cercano (los empates exactos no importan)
    if (std::abs (x) > 0.25f)
        x = std::copysign (0.5f, x) - x;
    const auto a = x * 6.283185307179586f, a2 = a * a;
    auto p = -1.0f / 39916800.0f;
    p = p * a2 + 1.0f / 362880.0f;
    p = p * a2 - 1.0f / 5040.0f;
    p = p * a2 + 1.0f / 120.0f;
    p = p * a2 - 1.0f / 6.0f;
    p = p * a2 + 1.0f;
    return p * a;
}

// Núcleo FM escalar: un carril por voz. Los carriles sin ganancia ni rampa (voces libres) se saltan
static void fmRenderScalar (konisimd::FmLanes& l, const konisimd::FmArgs& a, int numSamples, float* out)
{
    bool live[konisimd::kLanes];
    for (int u = 0; u < konisimd::kLanes; ++u)
    {
        live[u] = false;
        for (int k = 0; k < 6; ++k)
            live[u] = live[u] || l.amp[k][u] != 0.0f || l.ampStep[k][u] != 0.0f;
    }
    for (int i = 0; i < numSamples; ++i)
    {
        float sum = 0.0f;
        for (int u = 0; u < konisimd::kLanes; ++u)
        {
            if (! live[u])
                continue;
            float bus[3] = { 0.0f, 0.0f, 0.0f };
            for (int k = 0; k < 6; ++k)
            {
                const int f = a.flags[k], in = (f >> 4) & 3, ob = f & 3;
                auto mod = in != 0 ? bus[in] : 0.0f;
                if (k == a.fbDest && a.fbScale > 0.0f)
                    mod += (l.y1[a.fbSrc][u] + l.y2[a.fbSrc][u]) * (0.5f * a.fbScale);
                const auto y = l.amp[k][u] * sin2piPoly (l.phase[k][u] + mod);
                l.y2[k][u] = l.y1[k][u];
                l.y1[k][u] = y;
                const auto ph = l.phase[k][u] + l.inc[k][u] * (a.fixed[k] ? 1.0f : a.pitchMul);
                l.phase[k][u] = ph - std::floor (ph);
                l.amp[k][u] += l.ampStep[k][u];
                bus[ob] = (ob == 0 || (f & 4) != 0) ? bus[ob] + y : y;
            }
            sum += bus[0];
        }
        out[i] = sum;
    }
}

// Autoprueba (una vez por proceso, en el primer prepareToPlay): compara AVX2 con la referencia escalar en
// 4 ondas × {unísono, complejo, complejo + sync, modulador externo, externo + sync} × 2000 pasos desde estados
// aleatorios idénticos. Tolerancia 1e-4
// (el seno AVX2 es un polinomio con error < 6e-8; el resto son diferencias de redondeo float/double).
// Con la variable de entorno KONISYNTH_SIMD_BENCH, mide además ambas rutas y devuelve el informe (el procesador lo guarda en
// config.settings; permite medir dentro de un host sin un ejecutable propio). Sin medida, devuelve texto vacío
static juce::String runSimdSelfTest()
{
    auto& status = simdStatus();
    if (status.tested.exchange (true))
        return {};

    // AVX2 y FMA: SimdAvx2.cpp se compila con -mavx2 -mfma (GCC/Clang) o /arch:AVX2 (MSVC, que también emite FMA), así que
    // la CPU debe tener las dos (CPUID ECX bit 12; toda CPU con AVX2 conocida la tiene, pero no lo garantiza la norma)
    status.cpuHasAvx2 = juce::SystemStats::hasAVX2() && juce::SystemStats::hasFMA3();
    if (! status.cpuHasAvx2.load())
        return {};

    juce::Random rng (12345);
    auto randomLanes = [&rng]
    {
        konisimd::UnisonLanes l {};
        for (int u = 0; u < konisimd::kLanes; ++u)
        {
            l.phase[u] = rng.nextDouble();
            l.modPhase[u] = rng.nextDouble();
            l.ratio[u] = 0.98 + 0.04 * rng.nextDouble();
            l.gainL[u] = 0.5f * rng.nextFloat();
            l.gainR[u] = 0.5f * rng.nextFloat();
        }
        return l;
    };

    const auto dt = 440.0 / 48000.0;
    const auto pw = 0.3f;
    double maxErr = 0.0;

    constexpr int waves[] = { sine, triangle, saw, square, triSaw, sawPulse, sawTri, triPulse, sawTriPulse, sawPulseJuno };
    constexpr int numWaves = (int) std::size (waves);
    for (int w = 0; w < numWaves; ++w)
    {
        const auto wave = waves[w];
        // 0 unísono, 1 complejo, 2 complejo + sync, 3 modulador externo, 4 externo + sync, 5 unísono con TriShape (50 %, 40 %)
        for (int mode = 0; mode < 6; ++mode)
        {
            TriShape tri;
            if (mode == 5)
                tri.set (0.5f, 0.4f);
            auto a = randomLanes();
            auto b = a;
            konisimd::ComplexArgs args { wave, waves[(w + 1) % numWaves], 1.37, 1.5, 0.3, (double) pw, mode == 2 || mode == 4 };
            double extPhase = 0.3; // modulador externo simulado: seno a 1,61 veces la portadora

            for (int i = 0; i < 2000; ++i)
            {
                float l1, r1, l2, r2, m1 = 0.0f, m2 = 0.0f;
                if (mode >= 3)
                {
                    args.external = true;
                    args.extDtM = 0.5 * dt * 1.61;
                    args.extMod = std::sin (juce::MathConstants<double>::twoPi * extPhase);
                    extPhase += args.extDtM;
                    args.extWrapped = extPhase >= 1.0;
                    extPhase -= std::floor (extPhase);
                    args.extPhaseEnd = extPhase;
                }
                if (mode == 0 || mode == 5)
                {
                    unisonStepScalar (a, wave, dt, pw, l1, r1, tri);
                    konisimd::unisonStepAvx2 (b, wave, dt, (double) pw, l2, r2, tri.a, tri.r, tri.m);
                }
                else
                {
                    complexStepScalar (a, args, 0.5 * dt, l1, r1, m1);
                    konisimd::complexStepAvx2 (b, args, 0.5 * dt, l2, r2, m2);
                }
                maxErr = juce::jmax (maxErr, (double) std::abs (l1 - l2), (double) std::abs (r1 - r2), (double) std::abs (m1 - m2));
            }
        }
    }

    // FM 6-Op: 32 algoritmos × 64 muestras, 8 carriles con fases, ganancias y salidas aleatorias
    auto randomFm = [&rng] (konisimd::FmLanes& l)
    {
        for (int k = 0; k < 6; ++k)
            for (int u = 0; u < konisimd::kLanes; ++u)
            {
                l.phase[k][u] = rng.nextFloat();
                l.inc[k][u] = 0.001f + 0.05f * rng.nextFloat();
                l.amp[k][u] = 2.0f * rng.nextFloat();
                l.ampStep[k][u] = 1.0e-3f * (rng.nextFloat() - 0.5f);
                l.y1[k][u] = rng.nextFloat() - 0.5f;
                l.y2[k][u] = rng.nextFloat() - 0.5f;
            }
    };
    for (int alg = 0; alg < 32; ++alg)
    {
        konisimd::FmArgs args {};
        for (int k = 0; k < 6; ++k)
        {
            args.flags[k] = FmAlgorithms::flags[alg][k];
            if (args.flags[k] & 0x40) args.fbDest = k;
            if (args.flags[k] & 0x80) args.fbSrc = k;
            args.fixed[k] = k == 2 && alg % 5 == 0;
        }
        args.fbScale = 0.25f;
        args.pitchMul = 1.01f;
        alignas (32) konisimd::FmLanes la;
        randomFm (la);
        auto lb = la;
        float o1[16], o2[16];
        for (int b = 0; b < 4; ++b)
        {
            fmRenderScalar (la, args, 16, o1);
            konisimd::fmRenderAvx2 (lb, args, 16, o2);
            for (int i = 0; i < 16; ++i)
                maxErr = juce::jmax (maxErr, (double) std::abs (o1[i] - o2[i]) / juce::jmax (1.0, (double) std::abs (o1[i])));
        }
    }

    status.maxError = maxErr;
    status.selfTestPassed = maxErr < 1.0e-4;

    if (juce::SystemStats::getEnvironmentVariable ("KONISYNTH_SIMD_BENCH", {}).isEmpty())
        return {};

    // Medida: 400 000 pasos por ruta (≈ 8,3 s de audio a 48 kHz para una voz con 8 osciladores)
    auto timeIt = [] (auto&& fn)
    {
        const auto t0 = juce::Time::getHighResolutionTicks();
        fn();
        return juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - t0);
    };

    constexpr int steps = 400000;
    volatile float sink = 0.0f;
    juce::String report;
    report << "CPU AVX2: yes\nself-test max error: " << juce::String (maxErr, 9)
           << (status.selfTestPassed.load() ? " (passed)\n" : " (FAILED)\n");

    for (const auto wave : waves)
    {
        auto la = randomLanes(), lb = la;
        const auto tScalar = timeIt ([&] { float l, r; for (int i = 0; i < steps; ++i) { unisonStepScalar (la, wave, dt, pw, l, r); sink = sink + l; } });
        const auto tSimd   = timeIt ([&] { float l, r; for (int i = 0; i < steps; ++i) { konisimd::unisonStepAvx2 (lb, wave, dt, (double) pw, l, r); sink = sink + l; } });
        const konisimd::ComplexArgs args { wave, 0, 1.37, 1.5, 0.3, (double) pw, false };
        auto ca = randomLanes(), cb = ca;
        const auto cScalar = timeIt ([&] { float l, r, m; for (int i = 0; i < steps; ++i) { complexStepScalar (ca, args, 0.5 * dt, l, r, m); sink = sink + l; } });
        const auto cSimd   = timeIt ([&] { float l, r, m; for (int i = 0; i < steps; ++i) { konisimd::complexStepAvx2 (cb, args, 0.5 * dt, l, r, m); sink = sink + l; } });
        report << "wave " << wave << ": unison scalar " << juce::String (1.0e9 * tScalar / steps, 1) << " ns/step, AVX2 "
               << juce::String (1.0e9 * tSimd / steps, 1) << " ns/step (x" << juce::String (tScalar / tSimd, 2) << ")"
               << " | complex scalar " << juce::String (1.0e9 * cScalar / steps, 1) << " ns, AVX2 "
               << juce::String (1.0e9 * cSimd / steps, 1) << " ns (x" << juce::String (cScalar / cSimd, 2) << ")\n";
    }

    {
        konisimd::FmArgs args {};
        for (int k = 0; k < 6; ++k)
            args.flags[k] = FmAlgorithms::flags[0][k];
        args.fbSrc = args.fbDest = 0;
        args.fbScale = 0.25f;
        args.pitchMul = 1.0f;
        alignas (32) konisimd::FmLanes fa;
        randomFm (fa);
        auto fb = fa;
        float o[16];
        constexpr int blocks = steps / 16;
        const auto fScalar = timeIt ([&] { for (int i = 0; i < blocks; ++i) { fmRenderScalar (fa, args, 16, o); sink = sink + o[0]; } });
        const auto fSimd   = timeIt ([&] { for (int i = 0; i < blocks; ++i) { konisimd::fmRenderAvx2 (fb, args, 16, o); sink = sink + o[0]; } });
        report << "FM 6-Op (8 voices x 6 ops, algorithm 1): scalar " << juce::String (1.0e9 * fScalar / (blocks * 16), 1)
               << " ns/sample, AVX2 " << juce::String (1.0e9 * fSimd / (blocks * 16), 1) << " ns/sample (x"
               << juce::String (fScalar / fSimd, 2) << ")\n";
    }

    return report;
}
