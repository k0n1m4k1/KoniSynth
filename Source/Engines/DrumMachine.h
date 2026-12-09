// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

//==============================================================================
// Voces de caja de ritmos analógica: Roland TR-808 (1980) y CR-78 (1978), más el kit del Omnichord.
// Frecuencias y decays: tablas de ajuste de los service notes de la TR-808 (p. 14) y la CR-78 (p. 15); decay = tiempo hasta
// 1/10 de amplitud -> τ = T/ln 10. Platos de la 808: 6 cuadradas (205,3 / 304,4 / 369,6 / 522,7 / 540 / 800 Hz), bandas de
// 3440 y 7100 Hz y paso alto de 10,5 kHz (Werner, Abel y Smith, ICMC-SMC 2014). Bombo: clic de ~6 ms en que la frecuencia
// sube más de una octava (Werner et al., DAFx-14).
// Filtros y envolventes de ruido CALCULADOS desde los esquemas de los service notes (análisis nodal con los valores de R y C;
// validado frente a los pasabanda del platillo de Werner et al.: 3484/7194 Hz calculados frente a 3440/7100 publicados, 1-1,3 %):
//  808 SD: paso alto Sallen-Key 2750 Hz Q 0,73 (C66 = C67 = 1,8 nF, R201 = 22k, R202 = 47k) con la carga real -> banda hasta
//  17,9 kHz; "snappy" de 2 polos (τ 14,9 y 0,7 ms: 10 % a 25 ms). CP: pasabanda MFB 1271 Hz Q 1,48 (IC21); cuatro dientes a 0,
//  11, 22 y 30 ms (Fig. 13 del manual), caída de cada uno τ 2,1-3,2 ms y el último τ 33 ms; "reverb" de 2 polos (12 y 75 ms).
//  MA: paso alto 1,06 kHz + Sallen-Key 10,6 kHz Q 2,27; ataque τ 15,5 ms durante ~26 ms y caída τ 3,3 ms. OH: pasabanda 7,1 kHz
//  (Q 5,6) + Sallen-Key 7,83 kHz Q 2,51 + paso alto 8,68 kHz; CH: Sallen-Key 11,75 kHz Q 2,51 + paso alto 10,3 kHz. RS: Sallen-Key
//  589 Hz Q 2,87. CB: pasabanda MFB 874 Hz Q 4,5 (frisnit, de oído: 850 Hz Q 4,25). CR-78: hats, platillo y maracas por un tanque
//  LC de 9,10 kHz (L3 = 45 mH, C521 = 6,8 nF; Q no calculable: 3, estimado); caja: banda 6,4-10,5 kHz; güiro: tren de clics a
//  125 / 77 Hz (tabla del manual) sobre un tanque de 6,13 kHz, sin ruido.
// Estimado (no publicado): curva de tono de los toms y del bombo, nivel relativo de las voces, Q de los tanques de la CR-78.
// Los resonadores en doble T se modelan como senoides amortiguadas (respuesta al impulso de un pasabanda de Q alto).
// TR-606 (1981): ver Tr606 más abajo (voces al final del enum: los índices de las demás no cambian).
enum class DrumVoice
{
    BD808, SD808, LT808, MT808, HT808, LC808, MC808, HC808, RS808, CL808, CP808, MA808, CB808, CY808, OH808, CH808,
    BD78, SD78, RS78, HH78, CY78, M78, C78, HB78, LB78, LC78, CB78, TB78, GU78S, GU78L, MB78,
    BDMP, SN1MP, SN2MP, HHMP, CY1MP, CY2MP, TAMP, CBMP, COMP, SBMP, LBMP, CLMP, RSMP, GUMP, QUMP,
    BD606, SD606, LT606, HT606, CH606, OH606, CY606,
    count
};

//==============================================================================
// Roland TR-606 (1981). Fuentes: Roland, "TR-606 Service Notes", 1.ª ed., 6-1-1982 (esquema p. 5, leído en el escaneo de
// 600 ppp; especificaciones), y medidas propias de grabaciones de una unidad real (pack "606 Drums" de Wave Alchemy, acento
// más fuerte "ac3"; solo para análisis privado). Etiquetas: [C] calculado de los valores del esquema; [M] medido en las
// grabaciones; [A] ajustado por mínimos cuadrados a las métricas de las grabaciones (tiempos a -20/-40 dB, centroide,
// bandas de octava, tono); [E] estimado. Las métricas del modelo se comprobaron con un prototipo en Python que hace las
// mismas operaciones que este código; el render real se compara con la herramienta de calibración del 606 (fuera del
// repositorio, con las grabaciones).
// - Bombo: doble T de IC5A, f0 = 1/(2πC√(R59·R58)) = 60,0 Hz [C] (R59 680k, R58 3k3, C19 = C20 56 nF), Q 7,2 [C]; la unidad
//   grabada suena a 58,8 Hz [M] (-2 %, tolerancia de C). Segunda doble T (IC5B, C 15 nF, R61 560k): su resonancia, a
//   209 Hz en la grabación [M], es un golpe corto a -29 dB [A]. El 2.º armónico (-34 dB en 125 Hz) [M] sale de un término
//   cuadrático [A].
// - Caja: doble T de IC10A, 205 Hz con Q17 cortado [C] (R112 820k, C32 = C33 27 nF, R107 330 + R115 680); Q17 cortocircuita
//   parte de Rg durante el golpe: el tono baja de 276 a 194 Hz en 50 ms [M]. Ruido: paso alto Sallen-Key de Q32, 2,67 kHz
//   Q 0,75 [C] (C52 = C58 1,8 nF, R153 22k, R152 ∥ R155); el ajuste da 2,68 kHz [A], que lo confirma; paso bajo de 8,3 kHz y
//   envolvente [A].
// - Toms (placa secundaria): LT 131,8 Hz Q 22,4 y HT 206 Hz Q 23,3 [C] (R324 + R325 2 M, C304 = C305 27 nF, Rg 1000 Ω; R335 +
//   R336 2 M, C310 = C311 18 nF, Rg 920 Ω). Como la caja, Q307 / Q308 bajan Rg al golpear: LT de 159 a 123 Hz, HT de 215 a
//   199 Hz [M]. Ruido de Q310 (C313 68 nF, R338 1 M) a nivel bajo [A].
// - Metal (CY, OH, CH): seis osciladores Schmitt (HD14584BP, IC16) sumados por 150 kΩ. Sus frecuencias, MEDIDAS en las series
//   de armónicos impares del platillo grabado: 390,5 / 444,3 / 604,8 / 655,9 / 803,4 / 1241,7 Hz [M] (±0,1 Hz; aparecen
//   también las fundamentales 1241,7 a -18 dB y 803,4 a -28 dB). La estimación 1,23/RC con umbrales típicos daba 147-373 Hz:
//   los umbrales reales del chip dan ×2,4-3,3. Pasabandas MFB IC15A (3,3 nF, 82k, 560 Ω: 7,12 kHz Q 6,0 [C]) e IC15B (6,8 nF:
//   3,45 kHz Q 6,0 [C]). El reparto de niveles de los parciales de la grabación pide la banda de los charles en 6,25 kHz
//   Q 5,99 [A]: la Q coincide con la calculada; el centro, 12 % por debajo (tolerancia de C94/C95, o R223 mal leída).
//   Paso alto de entrada de un polo C96/R211 (1 nF, 22k: 7,2 kHz) e IC15B C92/R221 (3,3 nF, 33k: 1,46 kHz) [C]; paso alto de
//   salida Sallen-Key IC12A/B, 1 nF y 39k: 4,08 kHz [C], Q 0,5 [E]. La grabación tiene además una meseta entre 8 y 13 kHz
//   (paso alto de 9,9 kHz Q 0,6) y productos de intermodulación de 200-1000 Hz (término cuadrático del VCA) [A]: su
//   origen exacto en el circuito no está identificado.
// - Envolventes de charles y platillo: tensión de condensador e^(-t/τ) y un VCA de transistor que deja de conducir bajo un
//   umbral θ: amplitud (e^(-t/τ) - θ) / (1 - θ) [A]. Los tiempos de los condensadores (OH: C45 1 µF con R167 1 M = 1,0 s [C])
//   no reproducen la grabación (2,2 s) [A]: se usa el ajuste.
// - Choke: el CH corta el OH. Q25 (base en la envolvente del CH, C42) descarga C45 por R137 100k: (R137 ∥ R167)·C45 = 91 ms
//   [C] (esquema leído; el manual del usuario no se ha comprobado en este punto).
// - Acento (Q9-Q11): reóstato VR2 10 kB en serie con R43 4k7 desde +15 V: la tensión de disparo acentuada va de 15·4,7/14,7
//   a 15 V, ×3,13 [C]; la especificación da 2 Vpp (AC al mínimo) y 6 Vpp (al máximo) a la salida, ×3 [service notes]. Se
//   usa ×1..×3 con la ley del reóstato; que un paso sin acento suene como uno acentuado con AC al mínimo es un supuesto [E].
// - Niveles: potenciómetros lineales de 50 kB entre la salida de la voz (resistencia de fuente Rs) y una resistencia de carga
//   RL hacia la tierra virtual del mezclador: BD Rs 18k (R60) / RL 47k (R57); SD 10k (R111) / 10k (R102); toms 15k (R327) /
//   22k (R108); CY 22k (R200) / 10k (R109); charles 0 (salida de IC12A) / 22k (R149) [C, valores leídos en el esquema]. La
//   ganancia se normaliza a 1 con el mando en el centro (la posición de las especificaciones).
// - Nivel relativo entre voces: las grabaciones están normalizadas; picos iguales con el acento al máximo [E].
// - Sin verificar: que el reloj de tempo (D1 -> C41 -> Q24) acorte el OH mientras el secuenciador corre (el esquema lo
//   sugiere; las grabaciones disponibles no lo resuelven): no se modela.
struct Tr606
{
    // Bombo
    static constexpr double bdF = 58.77, bdDrop = 0.01405, bdDropTau = 0.0300, bdT = 0.0943; // [A] (T: tiempo hasta 1/10)
    static constexpr double bdF2 = 209.0, bdT2 = 0.018, bdK2 = 0.0876;   // 2.ª doble T [M] / Q 5,1 [C] / nivel [A]
    static constexpr double bdSq = 0.1707, bdClick = 0.1085, bdClickTau = 0.00097, bdGain = 1.534; // [A]; ganancia [E]
    // Caja
    static constexpr double sdF = 193.96, sdBend = 0.5717, sdBendTau = 0.01208, sdT = 0.03416;   // [A]
    static constexpr double sdHp = 2682.0, sdHpQ = 0.75, sdLp = 8293.0;                          // [C] 2,67 kHz / [A]
    static constexpr double sdNoise = 0.7743, sdNoiseTau = 0.09963, sdNoiseTh = 0.2135;          // [A]
    static constexpr double sdClick = 0.0434, sdClickTau = 0.00072, sdGain = 1.152;              // [A]; ganancia [E]
    // Toms: f final, curva de tono (umbral), T, término cuadrático, golpe, ruido (paso bajo de 1 kHz [E]), ganancia [E]
    struct Tom { double f, bend, bendTau, bendTh, T, sq, click, clickTau, noise, noiseTau, gain; };
    static constexpr Tom lt { 117.31, 0.3002, 0.1205, 0.2514, 0.1154, 0.0635, 0.0663, 0.00274, 0.0764, 0.1144, 1.403 };
    static constexpr Tom ht { 209.76, 0.0486, 0.0687, 0.3028, 0.0782, 0.0377, 0.0958, 0.00102, 0.0592, 0.1070, 1.459 };
    static constexpr double tomNoiseLp = 1000.0;
    // Metal
    static constexpr double metalF[6] = { 390.5, 444.3, 604.8, 655.9, 803.4, 1241.7 };          // [M]
    static constexpr double hatBandF = 6249.8, hatBandQ = 5.994, hatInHp = 7200.0;               // [A] / [C]
    static constexpr double cyBandF = 3450.0, cyBandQ = 6.0, cyInHp = 1460.0, cyBand = 0.4167;   // [C] / nivel [A]
    static constexpr double direct = 0.05655, high = 0.4096, highF = 9885.0, highQ = 0.598;      // [A]
    static constexpr double outHp = 4080.0, outHpQ = 0.5, imd = 4.535;                           // [C] / [E] / [A]
    static constexpr double metalClick = 0.0442, metalClickTau = 0.00445;                        // [A]
    static constexpr double chTau = 0.05062, chTh = 0.06715;                                     // [A]
    static constexpr double ohTau = 2.203, ohTh = 0.1222, ohChokeTau = 0.091;                    // [A] / [C]
    static constexpr double cyTau = 1.096, cyTh = 0.0884, cyFast = 0.4009, cyFastTau = 0.03045;  // [A]
    static constexpr double hatGain = 13.5, cyGain = 12.7;                                       // [E]

    // Amplitud tras el VCA con umbral: (v - θ) / (1 - θ), nunca negativa
    static double gate (double v, double th) { return std::max (0.0, (v - th) / (1.0 - th)); }

    // Mando ACCENT (0..1) -> ganancia del paso acentuado respecto al normal: 1..3 con la ley del reóstato VR2 + R43
    static double accentGain (double k)
    {
        const auto r = [] (double x) { return 14.7 / (4.7 + 10.0 * (1.0 - x)); }; // kΩ: R43 4,7 + VR2 10·(1 - x)
        return 1.0 + 2.0 * (r (juce::jlimit (0.0, 1.0, k)) - 1.0) / (r (1.0) - 1.0);
    }

    // Mando de nivel (0..1): corriente hacia el mezclador por RL desde el cursor de un potenciómetro de 50 kΩ alimentado
    // por Rs; 1 con el mando en el centro
    static double levelGain (double k, double rs, double rl)
    {
        const auto current = [rs, rl] (double x)
        {
            const auto lower = x * 50.0, upper = rs + (1.0 - x) * 50.0;
            const auto shunt = lower * rl / std::max (lower + rl, 1.0e-9);
            return shunt / (upper + shunt) / rl;
        };
        return current (juce::jlimit (0.0, 1.0, k)) / current (0.5);
    }
    // Grupos de nivel del panel (BD, SD, L/H TOM, CY, O/C HAT): Rs y RL en kΩ
    static constexpr double levelRs[5] = { 18.0, 10.0, 15.0, 22.0, 0.0 };
    static constexpr double levelRl[5] = { 47.0, 10.0, 22.0, 10.0, 22.0 };
};

// Paso alto de un polo (transformada bilineal de un RC)
struct OnePoleHp
{
    double b0 = 1.0, a1 = 0.0, x1 = 0.0, y1 = 0.0;
    void set (double f, double sr)
    {
        const auto k = std::tan (juce::MathConstants<double>::pi * f / sr);
        b0 = 1.0 / (1.0 + k);
        a1 = (k - 1.0) / (k + 1.0);
    }
    double process (double x)
    {
        const auto y = b0 * (x - x1) - a1 * y1;
        x1 = x;
        y1 = y;
        return y;
    }
};

struct DrumKit
{
    // Aleatoriedad reproducible (Dsp/RandomClock.h): el procesador la resiembra en cada anclaje del transporte
    void reseed (juce::int64 seed) { random.setSeed (seed); }

    struct Settings { double tune = 1.0, decay = 1.0; float tone = 0.5f, snappy = 0.5f; };

    void prepare (double sr)
    {
        sampleRate = sr;
        // Independencia de fs (referencia 48 kHz: KoniBench y la calibración de nivel de los presets). Ruido blanco con la
        // misma varianza por muestra reparte su potencia en 0..fs/2: en una banda fija cae como 1/fs (-3 dB a 96 kHz) y,
        // filtrado por resonadores estrechos, más. Escala de amplitud sqrt(fs/48k): densidad espectral constante. Los
        // impulsos de una muestra (güiros, quijada) tienen área A/fs: escala fs/48k. Medido antes (User/Drum Machine/
        // review-2026-12-09/fs.txt): QUMP y GUMP -5,9 / -11,8 dB a 96 / 192 kHz, ruido -2 a -5 dB
        noiseScale = std::sqrt (sr / 48000.0);
        impulseScale = sr / 48000.0;
        pinkCoef = (float) (1.0 - std::pow (0.95, 48000.0 / sr)); // el polo de 0,05 a 48 kHz (392 Hz) a cualquier fs
        for (auto& v : voices)
            v = {};
        for (auto& v : ghosts)
            v = {};
        // TR-606: fuente de metal compartida (osciladores libres y filtros comunes, como en la placa)
        metalPhase = { 0.0, 0.31, 0.62, 0.13, 0.47, 0.83 }; // fase de partida arbitraria (osciladores libres) y fija
        metalHatHp = {}; metalCyHp = {};
        metalHatHp.set (Tr606::hatInHp, sr);
        metalCyHp.set (Tr606::cyInHp, sr);
        metalHatBand = {}; metalCyBand = {}; metalHigh = {};
        metalHatBand.set (0, Tr606::hatBandF, Tr606::hatBandQ, sr);
        metalCyBand.set (0, Tr606::cyBandF, Tr606::cyBandQ, sr);
        metalHigh.set (2, Tr606::highF, Tr606::highQ, sr);
        hatBand = hatSource = cyBand = cySource = 0.0;
    }

    void reset()
    {
        for (auto& v : voices)
            v.active = false;
        for (auto& v : ghosts)
            v.active = false;
    }

    // Choke: el charles cerrado corta el abierto (Q23 en la 808). En el TR-606 no lo corta en seco: Q25 descarga la
    // envolvente del OH por R137 (Tr606::ohChokeTau)
    void trigger (DrumVoice id, float velocity, const Settings& s)
    {
        if (id == DrumVoice::CH808)
        {
            voices[(size_t) DrumVoice::OH808].active = false;
            ghosts[(size_t) DrumVoice::OH808].active = false;
        }
        if (id == DrumVoice::CH606)
            for (auto* oh : { &voices[(size_t) DrumVoice::OH606], &ghosts[(size_t) DrumVoice::OH606] })
                if (oh->active && oh->release < 0.0)
                {
                    oh->release = oh->t;
                    oh->releaseLevel = std::exp (-oh->t / Tr606::ohTau);
                }
        auto& v = voices[(size_t) id];
        // Redisparo con la voz sonando: antes se ponía a cero (v = {}) y el corte daba un salto de hasta x15 el del ataque
        // natural (808 BD a 125 ms: 0,104 frente a 0,0069; User/Drum Machine/review-2026-12-09/post.txt §b). Ahora la voz
        // anterior sigue como fantasma con su caída natural más una rampa lineal a 0 en ghostFadeS: en los resonadores (BD,
        // toms, congas) el nuevo impulso se suma al anillo que sigue, como en el circuito (filtro lineal: superposición)
        // durante el transitorio. Dos golpes a menos de 8 ms: el fantasma anterior se sustituye (corte, como antes)
        if (v.active)
        {
            auto& g = ghosts[(size_t) id];
            g = v;
            g.fade = 1.0f;
            g.fadeStep = (float) (1.0 / (ghostFadeS * sampleRate));
        }
        v = {};
        v.active = true;
        v.velocity = velocity;
        v.settings = s;
        setupFilters (id, v);
    }

    float render()
    {
        if (voices[(size_t) DrumVoice::CH606].active || voices[(size_t) DrumVoice::OH606].active
            || voices[(size_t) DrumVoice::CY606].active)
            metal606();
        float sum = 0.0f;
        for (size_t k = 0; k < voices.size(); ++k)
            if (voices[k].active)
                sum += voices[k].velocity * renderVoice ((DrumVoice) k, voices[k]);
        for (size_t k = 0; k < ghosts.size(); ++k)
            if (auto& g = ghosts[k]; g.active)
            {
                sum += g.velocity * g.fade * renderVoice ((DrumVoice) k, g);
                g.fade -= g.fadeStep;
                if (g.fade <= 0.0f)
                    g.active = false;
            }
        return sum;
    }

private:
    struct Voice
    {
        bool active = false;
        float velocity = 1.0f;
        Settings settings;
        double t = 0.0;                       // segundos desde el disparo
        std::array<double, 6> phase {};
        std::array<Biquad, 4> filter;
        float lp = 0.0f, pink = 0.0f;
        OnePoleHp dc;                         // TR-606: quita la continua de los términos cuadráticos
        double release = -1.0, releaseLevel = 0.0; // TR-606 OH: instante del choke (-1: sin choke) y tensión de C45 entonces
        float fade = 1.0f, fadeStep = 0.0f;   // solo fantasmas (redisparo): ganancia de la rampa y su paso por muestra
    };
    static constexpr double ghostFadeS = 0.008; // rampa del fantasma: 8 ms (medio ciclo del BD de 58 Hz: sin escalón)

    // Senoide amortiguada: frecuencia f (con curva de tono), T = tiempo hasta 1/10
    static double ring (Voice& v, int k, double f, double decayT, double sr)
    {
        v.phase[(size_t) k] += f / sr;
        if (v.phase[(size_t) k] >= 1.0) v.phase[(size_t) k] -= 1.0;
        return std::sin (juce::MathConstants<double>::twoPi * v.phase[(size_t) k]) * decay (v.t, decayT);
    }

    static double decay (double t, double decayT) { return std::exp (-t * 2.302585 / decayT); }

    double squareOsc (Voice& v, int k, double f)
    {
        const auto dt = f / sampleRate;
        v.phase[(size_t) k] += dt;
        if (v.phase[(size_t) k] >= 1.0) v.phase[(size_t) k] -= 1.0;
        return oscillator (square, v.phase[(size_t) k], dt);
    }

    double noise() { return (random.nextFloat() * 2.0 - 1.0) * noiseScale; } // densidad espectral fija (prepare)

    // Suma de las 6 cuadradas del metal de la 808 (afinación de fábrica; Tune las desplaza juntas)
    double metal808 (Voice& v)
    {
        static constexpr double f[6] = { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 };
        double s = 0.0;
        for (int k = 0; k < 6; ++k)
            s += squareOsc (v, k, f[k] * v.settings.tune);
        return s / 6.0;
    }

    // TR-606: una muestra de la fuente de metal (seis cuadradas libres, sumadas por resistencias iguales) y de sus filtros
    // comunes: banda de los charles (IC15A) y del platillo (IC15A + IC15B), con la vía directa y la meseta alta (Tr606)
    void metal606()
    {
        double m = 0.0;
        for (size_t k = 0; k < 6; ++k)
        {
            const auto dt = Tr606::metalF[k] / sampleRate;
            metalPhase[k] += dt;
            if (metalPhase[k] >= 1.0) metalPhase[k] -= 1.0;
            m += oscillator (square, metalPhase[k], dt);
        }
        m /= 6.0;
        const auto common = Tr606::direct * m + Tr606::high * metalHigh.process (m);
        hatBand = metalHatBand.process (metalHatHp.process (m));
        hatSource = hatBand + common;
        cyBand = hatBand + Tr606::cyBand * metalCyBand.process (metalCyHp.process (m));
        cySource = cyBand + common;
    }

    void setupFilters (DrumVoice id, Voice& v)
    {
        const auto sr = sampleRate;
        auto& f = v.filter;
        switch (id)
        {
            case DrumVoice::BD606: v.dc.set (20.0, sr); break;
            case DrumVoice::SD606: f[0].set (2, Tr606::sdHp, Tr606::sdHpQ, sr); f[1].set (1, Tr606::sdLp, 0.707, sr); break;
            case DrumVoice::LT606:
            case DrumVoice::HT606: f[0].set (1, Tr606::tomNoiseLp, 0.707, sr); v.dc.set (20.0, sr); break;
            case DrumVoice::CH606:
            case DrumVoice::OH606:
            case DrumVoice::CY606: f[0].set (2, Tr606::outHp, Tr606::outHpQ, sr); v.dc.set (20.0, sr); break;
            case DrumVoice::SD808: f[0].set (2, 2750.0, 0.73, sr); f[1].set (1, 17900.0, 0.707, sr); break;
            case DrumVoice::SD78:  f[0].set (2, 2000.0, 0.707, sr); f[1].set (1, 12000.0, 0.707, sr); break; // grabación real (Freesound)
            case DrumVoice::CP808: f[0].set (0, 1271.0, 1.48, sr); break;
            case DrumVoice::MA808: f[0].set (2, 1060.0, 0.5, sr); f[1].set (2, 10600.0, 2.27, sr); break;
            case DrumVoice::RS808: f[0].set (2, 589.0, 2.87, sr); break;
            case DrumVoice::CB808: f[0].set (0, 874.0, 4.5, sr); break;
            case DrumVoice::CB78:  f[0].set (0, 800.0, 3.0, sr); break;                   // CR-78: ajustado a la grabación real
            case DrumVoice::CY808: f[0].set (0, 3440.0, 1.2, sr); f[1].set (0, 7100.0, 5.6, sr); f[2].set (2, 10500.0, 1.5, sr);
                                   f[3].set (2, 3440.0, 0.707, sr); break; // paso alto de la banda baja: 808 real y TR-08 sin energía < 1 kHz
            case DrumVoice::OH808: f[0].set (0, 7100.0, 5.6, sr); f[1].set (2, 7830.0, 2.51, sr); f[2].set (2, 8680.0, 0.5, sr); break;
            case DrumVoice::CH808: f[0].set (0, 7100.0, 5.6, sr); f[1].set (2, 11750.0, 2.51, sr); f[2].set (2, 10300.0, 0.5, sr); break;
            case DrumVoice::HH78:
            case DrumVoice::CY78:
            case DrumVoice::M78:   f[0].set (0, 9100.0, 3.0, sr); f[1].set (2, 6000.0, 0.707, sr); break; // tanque LC + paso alto (grabación)
            case DrumVoice::TB78:  f[0].set (0, 4300.0, 4.0, sr); f[1].set (0, 4300.0, 4.0, sr); break; // pico estrecho de la grabación real (2 pasabanda)
            case DrumVoice::GU78S:
            case DrumVoice::GU78L: f[0].set (0, 6130.0, 8.0, sr); break;                  // tanque L4/C532
            case DrumVoice::MB78:  f[0].set (2, 3000.0, 0.7, sr); break;
            // Mini Pops 7: frecuencias de los resonadores leídas en el esquema "MP-7 over-all circuit diagram" (Tubbutec)
            case DrumVoice::SN1MP: f[0].set (0, 5500.0, 1.5, sr); f[1].set (2, 2000.0, 0.7, sr); break;
            case DrumVoice::SN2MP: f[0].set (0, 5500.0, 1.0, sr); f[1].set (2, 1500.0, 0.7, sr); break;
            case DrumVoice::HHMP:  f[0].set (0, 5600.0, 4.0, sr); break;
            case DrumVoice::CY1MP:
            case DrumVoice::CY2MP: f[0].set (2, 5600.0, 2.0, sr); break;
            case DrumVoice::TAMP:  f[0].set (0, 4600.0, 3.0, sr); f[1].set (2, 3000.0, 0.7, sr); break;
            case DrumVoice::GUMP:  f[0].set (0, 4100.0, 3.0, sr); break;
            case DrumVoice::QUMP:  f[0].set (0, 2700.0, 4.0, sr); break;
            default: break;
        }
    }

    float renderVoice (DrumVoice id, Voice& v)
    {
        const auto sr = sampleRate;
        const auto t = v.t;
        const auto tu = v.settings.tune, dc = v.settings.decay;
        const auto tone = (double) v.settings.tone, snappy = (double) v.settings.snappy;
        double y = 0.0, life = 1.0; // life: decay más largo de la voz, para apagarla
        auto tom = [&] (double f0, double decayT, double blip)
        {
            // Diodos: a gran amplitud la frecuencia sube y vuelve (curva estimada: +blip, τ 20 ms)
            const auto f = f0 * tu * (1.0 + blip * std::exp (-t / 0.020));
            life = decayT * dc;
            return ring (v, 0, f, life, sr);
        };

        switch (id)
        {
            case DrumVoice::BD808:
            {
                // 56 Hz, T 50/300/800 ms (300 por defecto). Clic: +1,2 oct durante ~6 ms; "pitch sigh" lento (DAFx-14).
                // La saturación alarga la cola: T interno 240 ms -> 300 ms medidos en la salida (scratchpad/drum_measure.py)
                const auto f = 56.0 * tu * (1.0 + 1.3 * std::exp (-t / 0.0015) + 0.04 * std::exp (-t / 0.1));
                life = 0.24 * dc;
                const auto body = ring (v, 0, f, life, sr);
                y = std::tanh ((1.2 + tone) * body);
                break;
            }
            case DrumVoice::SD808:
            {
                // Dos doble T a 238 y 476 Hz (T 60 ms); Tone mezcla las dos; Snappy: ruido con paso alto
                const auto lo = ring (v, 0, 238.0 * tu, 0.06 * dc, sr), hi = ring (v, 1, 476.0 * tu, 0.045 * dc, sr);
                // Snappy: dos polos (τ 14,9 y 0,7 ms) -> 10 % a los 25 ms
                const auto snapEnv = 1.05 * std::exp (-t / (0.0149 * dc)) - 0.05 * std::exp (-t / 0.0007);
                const auto n = v.filter[1].process (v.filter[0].process (noise())) * snapEnv;
                life = 0.07 * dc;
                y = 0.8 * ((1.0 - 0.6 * tone) * lo + (0.4 + 0.6 * tone) * hi) + 1.6 * snappy * n;
                break;
            }
            case DrumVoice::LT808:
            {
                y = tom (90.0, 0.2, 0.25);
                v.pink += pinkCoef * ((float) noise() - v.pink); // ruido rosado aproximado (un polo de 392 Hz), solo en LT
                y += 0.15 * v.pink * decay (t, 0.25 * dc);
                life = 0.25 * dc;
                break;
            }
            case DrumVoice::MT808: y = tom (135.0, 0.13, 0.25); break;
            case DrumVoice::HT808: y = tom (185.0, 0.10, 0.25); break;
            case DrumVoice::LC808: y = tom (185.0, 0.18, 0.12); break;
            case DrumVoice::MC808: y = tom (280.0, 0.10, 0.12); break;
            case DrumVoice::HC808: y = tom (400.0, 0.08, 0.12); break;
            case DrumVoice::RS808:
            {
                // 455 + 1667 Hz, T 10 ms; el VCA "swing" añade armónicos (aquí: saturación) y paso alto
                // T interno 6,5 ms: la saturación lo lleva a los 10 ms de la tabla. Sallen-Key de 589 Hz Q 2,87 (resonante)
                const auto s = ring (v, 0, 455.0 * tu, 0.0052 * dc, sr) + ring (v, 1, 1667.0 * tu, 0.0052 * dc, sr);
                y = 0.5 * v.filter[0].process (std::tanh (3.0 * s));
                life = 0.01 * dc;
                break;
            }
            case DrumVoice::CL808: y = ring (v, 0, 2500.0 * tu, 0.025 * dc, sr); life = 0.025 * dc; break;
            case DrumVoice::CP808:
            {
                // Dientes a 0, 11 y 22 ms (τ 2,6 ms, media de 2,1-3,2) y el cuarto a 30 ms con τ 33 ms; "reverb" de 2 polos
                // (12 y 75 ms) por otro VCA, a nivel bajo (mezcla estimada)
                const auto tooth = [t] (double at, double tau) { return t >= at ? std::exp (-(t - at) / tau) : 0.0; };
                const auto teeth = std::max ({ tooth (0.0, 0.0026), tooth (0.011, 0.0026), tooth (0.022, 0.0026), tooth (0.030, 0.033 * dc) });
                const auto reverb = 0.35 * (std::exp (-t / (0.075 * dc)) - std::exp (-t / 0.012));
                y = 3.5 * v.filter[0].process (noise()) * std::max (teeth, reverb);
                life = 0.03 + 0.15 * dc;
                break;
            }
            case DrumVoice::MA808:
            {
                // Ataque τ 15,5 ms mientras conduce Q67 (~26 ms) y caída τ 3,3 ms (esquema)
                const auto rise = 1.0 - std::exp (-std::min (t, 0.026) / 0.0155);
                const auto env = t < 0.026 ? rise : rise * std::exp (-(t - 0.026) / (0.0033 * dc));
                y = 0.8 * v.filter[1].process (v.filter[0].process (noise())) * env;
                life = 0.026 + 0.008 * dc;
                break;
            }
            case DrumVoice::CB808:
            case DrumVoice::CB78:
            {
                // 540 + 800 Hz (808) / 555 + 800 Hz (CR-78); caída brusca inicial y cola (T total 50 / 60 ms)
                const auto lo = id == DrumVoice::CB808 ? 540.0 : 555.0;
                const auto s = squareOsc (v, 0, lo * tu) + squareOsc (v, 1, 800.0 * tu);
                const auto tail = (id == DrumVoice::CB808 ? 0.025 : 0.029) * dc; // medido: T 50 / 60 ms
                y = (id == DrumVoice::CB808 ? 2.0 : 1.2) * v.filter[0].process (s) * (0.6 * std::exp (-t / 0.003) + 0.4 * std::exp (-t / tail));
                life = 4.0 * tail;
                break;
            }
            case DrumVoice::CY808:
            {
                // Tres bandas con envolventes distintas: la baja sigue Decay, las altas son más cortas. T interno de la baja
                // 1,1 s: el batido de las cuadradas hunde la cola y la salida mide los 800 ms de la tabla
                const auto m = metal808 (v);
                const auto low = v.filter[3].process (v.filter[0].process (m)) * decay (t, 1.1 * dc);
                const auto mid = v.filter[1].process (m) * decay (t, 0.4 * dc);
                const auto high = v.filter[2].process (m) * decay (t, 1.1 * dc); // las grabaciones conservan el brillo > 1,5 s
                // Pesos ajustados al espectro de una 808 real y de una TR-08 (máximo en 8 kHz); 0,41 conserva el RMS anterior
                y = 0.41 * (low + 0.5 * mid + 8.0 * (0.5 + tone) * high);
                life = 1.1 * dc;
                break;
            }
            case DrumVoice::OH808:
            case DrumVoice::CH808:
            {
                const auto T = (id == DrumVoice::OH808 ? 0.535 : 0.066) * dc; // medidos en la salida: 450 / 50 ms (batido)
                const auto gain = id == DrumVoice::OH808 ? 15.0 : 37.0; // niveles igualados (los filtros resonantes atenúan)
                y = gain * v.filter[2].process (v.filter[1].process (v.filter[0].process (metal808 (v)))) * decay (t, T);
                life = T;
                break;
            }
            case DrumVoice::BD78:
            {
                // 62,5 Hz, T 100 ms; golpe de tono corto (estimado, más suave que en la 808)
                const auto f = 62.5 * tu * (1.0 + 0.6 * std::exp (-t / 0.002));
                life = 0.081 * dc; // T medido en la salida (con saturación): 100 ms
                y = std::tanh ((1.2 + tone) * ring (v, 0, f, life, sr));
                break;
            }
            case DrumVoice::SD78:
            {
                // 340 Hz, T 60 ms; el ruido ocupa unos 20 ms (figura de la p. 15)
                const auto drum = ring (v, 0, 340.0 * tu, 0.06 * dc, sr);
                const auto n = v.filter[1].process (v.filter[0].process (noise())) * decay (t, 0.02 + 0.06 * snappy * dc);
                y = 0.2 * drum + 1.6 * n; // grabación real: el ruido domina y sube hasta 8 kHz
                life = 0.09 * dc;
                break;
            }
            case DrumVoice::RS78:  y = ring (v, 0, 1480.0 * tu, 0.005 * dc, sr); life = 0.006 * dc; break;
            case DrumVoice::C78:   y = ring (v, 0, 2630.0 * tu, 0.018 * dc, sr); life = 0.018 * dc; break;
            // Bongos y conga: la grabación de un CR-78 real cae a -20 dB en 22-24 ms y 80 ms (la tabla del manual da 40 y 150)
            case DrumVoice::HB78:  y = tom (600.0, 0.023, 0.05); break;
            case DrumVoice::LB78:  y = tom (400.0, 0.023, 0.05); break;
            case DrumVoice::LC78:  y = tom (208.0, 0.08, 0.05); break;
            case DrumVoice::HH78:  y = 2.4 * v.filter[1].process (v.filter[0].process (noise())) * decay (t, 0.05 * dc); life = 0.05 * dc; break; // grabación: 47 ms
            case DrumVoice::CY78:
            {
                // Grabación real: -20 dB a 304 ms y -40 dB solo 72 ms después -> caída de T 0,35 s y cierre rápido (τ 15,6 ms) tras ella
                const auto T = 0.35 * dc;
                const auto env = t < T ? decay (t, T) : 0.1 * std::exp (-(t - T) / 0.0156);
                y = 2.1 * v.filter[1].process (v.filter[0].process (noise())) * env;
                life = T + 0.08;
                break;
            }
            case DrumVoice::M78:   y = 2.2 * v.filter[1].process (v.filter[0].process (noise())) * decay (t, 0.02 * dc); life = 0.02 * dc; break;
            case DrumVoice::TB78:
            {
                // Ruido en banda alta con modulación de "sonajas" (≈35 Hz, estimado), T 220 ms
                const auto jingle = 0.6 + 0.4 * std::sin (juce::MathConstants<double>::twoPi * 35.0 * t);
                y = 4.0 * v.filter[1].process (v.filter[0].process (noise())) * jingle * decay (t, 0.22 * dc);
                life = 0.22 * dc;
                break;
            }
            case DrumVoice::GU78S:
            case DrumVoice::GU78L:
            {
                // Güiro: astable que golpea un tanque LC de 6,13 kHz a 125 Hz (corto) / 77 Hz (largo): tren de clics resonantes,
                // sin ruido (esquema VG-11A). Duraciones estimadas
                const auto rate = id == DrumVoice::GU78S ? 125.0 : 77.0;
                const auto len = id == DrumVoice::GU78S ? 0.10 : 0.30;
                v.phase[0] += rate * tu / sr;
                const auto click = v.phase[0] >= 1.0 ? 1.0 : 0.0;
                if (v.phase[0] >= 1.0) v.phase[0] -= 1.0;
                y = 12.0 * v.filter[0].process (t < len * dc ? click * impulseScale : 0.0); // área del clic fija (prepare)
                life = len * dc;
                break;
            }
            case DrumVoice::MB78:
            {
                // Metal beat: tres osciladores a 6170 / 5620 / 4080 Hz, T 50 ms
                const auto s = squareOsc (v, 0, 6170.0 * tu) + squareOsc (v, 1, 5620.0 * tu) + squareOsc (v, 2, 4080.0 * tu);
                y = 0.6 * v.filter[0].process (s) * decay (t, 0.05 * dc);
                life = 0.05 * dc;
                break;
            }
            // Mini Pops 7 (1966): resonadores LC y ruido filtrado, sin circuitos integrados. Frecuencias del esquema (Tubbutec);
            // decays no publicados: estimados. La asignación 860 / 4600 Hz del cencerro no está verificada
            // Decays de bombo, caja 1 y platillo 1 medidos en una Mini Pops 45 real (Freesound 267593/267613/267612; circuito hermano)
            case DrumVoice::BDMP:  y = std::tanh (1.3 * ring (v, 0, 65.0 * tu, 0.10 * dc, sr)); life = 0.10 * dc; break;
            case DrumVoice::SN1MP:
            case DrumVoice::SN2MP:
            {
                const auto T = (id == DrumVoice::SN1MP ? 0.12 : 0.25) * dc;
                const auto tick = t < 0.001 ? 1.0 - t / 0.001 : 0.0; // "tick" del ataque
                y = 2.0 * v.filter[1].process (v.filter[0].process (noise())) * decay (t, T) * (0.5 + snappy) + 0.6 * tick;
                life = T;
                break;
            }
            case DrumVoice::HHMP:  y = 2.5 * v.filter[0].process (noise()) * decay (t, 0.06 * dc); life = 0.06 * dc; break;
            case DrumVoice::CY1MP:
            case DrumVoice::CY2MP:
            {
                if (id == DrumVoice::CY1MP)
                {
                    // Dos tramos (medido): -20 dB a los 70 ms y cola hasta -40 dB a ~530 ms
                    y = 1.4 * v.filter[0].process (noise()) * (decay (t, 0.05 * dc) + 0.1 * decay (t, 0.46 * dc));
                    life = 0.5 * dc;
                    break;
                }
                const auto T = 0.9 * dc;
                y = 1.4 * v.filter[0].process (noise()) * decay (t, T);
                life = T;
                break;
            }
            case DrumVoice::TAMP:
            {
                const auto jingle = 0.6 + 0.4 * std::sin (juce::MathConstants<double>::twoPi * 30.0 * t);
                y = 2.5 * v.filter[1].process (v.filter[0].process (noise())) * jingle * decay (t, 0.2 * dc);
                life = 0.2 * dc;
                break;
            }
            case DrumVoice::CBMP:  // dos osciladores, cada uno con su decay
                y = 0.9 * ring (v, 0, 860.0 * tu, 0.12 * dc, sr) + 0.5 * ring (v, 1, 4600.0 * tu, 0.04 * dc, sr);
                life = 0.12 * dc;
                break;
            case DrumVoice::COMP:
                y = ring (v, 0, 195.0 * tu, 0.18 * dc, sr) + 0.3 * ring (v, 1, 390.0 * tu, 0.05 * dc, sr);
                life = 0.18 * dc;
                break;
            case DrumVoice::SBMP:  y = ring (v, 0, 600.0 * tu, 0.06 * dc, sr); life = 0.06 * dc; break;
            case DrumVoice::LBMP:  y = ring (v, 0, 400.0 * tu, 0.08 * dc, sr); life = 0.08 * dc; break;
            case DrumVoice::CLMP:  y = ring (v, 0, 2200.0 * tu, 0.04 * dc, sr); life = 0.04 * dc; break;
            case DrumVoice::RSMP:  y = ring (v, 0, 860.0 * tu, 0.025 * dc, sr); life = 0.025 * dc; break;
            case DrumVoice::GUMP:
            case DrumVoice::QUMP:
            {
                // Trenes de pulsos filtrados: güiro con puerta (65 pulsos/s durante 150 ms) y quijada que se frena
                // (de 25 pulsos/s, sonajero de 400 ms). Velocidades y duraciones estimadas
                const auto guiro = id == DrumVoice::GUMP;
                const auto len = (guiro ? 0.15 : 0.4) * dc;
                const auto rate = (guiro ? 65.0 : 25.0 * (1.0 - 0.5 * t / len)) * tu;
                v.phase[0] += rate / sr;
                const auto pulse = v.phase[0] >= 1.0 ? 1.0 : 0.0;
                if (v.phase[0] >= 1.0) v.phase[0] -= 1.0;
                const auto env = guiro ? 1.0 : decay (t, len);
                y = t < len ? 6.0 * v.filter[0].process (pulse * impulseScale) * env : v.filter[0].process (0.0);
                life = len;
                break;
            }
            // TR-606 (constantes y fuentes en Tr606). Sin Tune / Decay / Tone / Snappy: el aparato no tiene esos mandos
            case DrumVoice::BD606:
            {
                // El tono sube un 1,4 % en los primeros ~30 ms (58,0 -> 58,8 Hz) [A]
                const auto f = Tr606::bdF * (1.0 - Tr606::bdDrop * std::exp (-t / Tr606::bdDropTau));
                const auto body = ring (v, 0, f, Tr606::bdT, sr);
                y = body + v.dc.process (Tr606::bdSq * body * body) + Tr606::bdK2 * ring (v, 1, Tr606::bdF2, Tr606::bdT2, sr)
                  + Tr606::bdClick * std::exp (-t / Tr606::bdClickTau);
                y *= Tr606::bdGain;
                life = 1.5 * Tr606::bdT; // corte a 3 T = -60 dB
                break;
            }
            case DrumVoice::SD606:
            {
                const auto f = Tr606::sdF * (1.0 + Tr606::sdBend * std::exp (-t / Tr606::sdBendTau));
                const auto n = v.filter[1].process (v.filter[0].process (noise()));
                y = ring (v, 0, f, Tr606::sdT, sr) + Tr606::sdNoise * n * Tr606::gate (std::exp (-t / Tr606::sdNoiseTau), Tr606::sdNoiseTh)
                  + Tr606::sdClick * std::exp (-t / Tr606::sdClickTau);
                y *= Tr606::sdGain;
                // la envolvente del ruido llega a 0 en τ·ln(1/θ) = 154 ms
                life = std::max (1.5 * Tr606::sdT, 0.5 * Tr606::sdNoiseTau * std::log (1.0 / Tr606::sdNoiseTh));
                break;
            }
            case DrumVoice::LT606:
            case DrumVoice::HT606:
            {
                const auto& p = id == DrumVoice::LT606 ? Tr606::lt : Tr606::ht;
                // Q307 / Q308 bajan Rg mientras conducen: tono más alto al principio, con umbral de corte [A]
                const auto f = p.f * (1.0 + p.bend * Tr606::gate (std::exp (-t / p.bendTau), p.bendTh));
                const auto body = ring (v, 0, f, p.T, sr);
                y = body + v.dc.process (p.sq * body * body) + p.click * std::exp (-t / p.clickTau)
                  + p.noise * v.filter[0].process (noise()) * std::exp (-t / p.noiseTau);
                y *= p.gain;
                life = 1.5 * p.T;
                break;
            }
            case DrumVoice::CH606:
            case DrumVoice::OH606:
            case DrumVoice::CY606:
            {
                double a = 0.0;
                if (id == DrumVoice::CH606)
                {
                    a = Tr606::gate (std::exp (-t / Tr606::chTau), Tr606::chTh);
                    life = 0.5 * Tr606::chTau * std::log (1.0 / Tr606::chTh) + 0.01;
                }
                else if (id == DrumVoice::OH606)
                {
                    // Tras el choke, C45 se descarga desde la tensión que tenía con la constante de R137 ∥ R167
                    const auto e = v.release < 0.0 ? std::exp (-t / Tr606::ohTau)
                                                   : v.releaseLevel * std::exp (-(t - v.release) / Tr606::ohChokeTau);
                    a = Tr606::gate (e, Tr606::ohTh);
                    life = v.release < 0.0 ? 0.5 * Tr606::ohTau * std::log (1.0 / Tr606::ohTh) + 0.01
                                           : 0.5 * (v.release + Tr606::ohChokeTau * std::log (std::max (v.releaseLevel, Tr606::ohTh) / Tr606::ohTh)) + 0.01;
                }
                else
                {
                    // Dos envolventes (Q35 lenta, Q38 rápida, ambas en el esquema): parte rápida y cola con umbral [A]
                    a = Tr606::cyFast * std::exp (-t / Tr606::cyFastTau)
                      + (1.0 - Tr606::cyFast) * Tr606::gate (std::exp (-t / Tr606::cyTau), Tr606::cyTh);
                    life = 0.5 * Tr606::cyTau * std::log (1.0 / Tr606::cyTh) + 0.01;
                }
                const auto cy = id == DrumVoice::CY606;
                const auto band = (cy ? cyBand : hatBand) * a;
                y = v.filter[0].process ((cy ? cySource : hatSource) * a) + v.dc.process (Tr606::imd * band * band)
                  + Tr606::metalClick * std::exp (-t / Tr606::metalClickTau);
                y *= cy ? Tr606::cyGain : Tr606::hatGain;
                break;
            }
            case DrumVoice::count: break;
        }

        v.t += 1.0 / sr;
        // life = T (caída a 1/10, -20 dB): la voz se apaga a 3T = -60 dB. Antes a 2T = -40 dB: la cola se cortaba con un
        // escalón del 1 % del pico, audible en las colas largas (808 BD con Decay alto, platillos). Las voces del TR-606 ya
        // dan su life para el factor 2 (life = 1,5 T en BD606: corte a 3T; puertas: fin de la envolvente)
        const auto tr606Voice = id >= DrumVoice::BD606 && id <= DrumVoice::CY606;
        if (v.t > life * (tr606Voice ? 2.0 : 3.0) + 0.005)
            v.active = false;
        return 0.5f * (float) y;
    }

    double sampleRate = 44100.0;
    double noiseScale = 1.0, impulseScale = 1.0; // independencia de fs (prepare)
    float pinkCoef = 0.05f;
    std::array<Voice, (size_t) DrumVoice::count> voices;
    std::array<Voice, (size_t) DrumVoice::count> ghosts; // voz anterior de cada instrumento tras un redisparo (trigger)
    juce::Random random;
    // TR-606: fuente de metal común (metal606) y sus filtros, solo activos mientras suena una voz de metal
    std::array<double, 6> metalPhase {};
    OnePoleHp metalHatHp, metalCyHp;
    Biquad metalHatBand, metalCyBand, metalHigh;
    double hatBand = 0.0, hatSource = 0.0, cyBand = 0.0, cySource = 0.0;
};

//==============================================================================
// Tabla de kits. Índice interno (el que usan slotVoice, gmVoice y el Omnichord, que toca el kit 1): los tres primeros
// conservan el de siempre; los nuevos van detrás. El parámetro drumModel los ordena por año (kitFromModel)
enum DrumKitId { kit808 = 0, kitCR78 = 1, kitMiniPops7 = 2, kit606 = 3, kit909 = 4, kit727 = 5, numDrumKits = 6 };

struct DrumKitInfo
{
    const char* name;  // como en el selector
    int year;          // año de salida (DESIGN-kits-ui.md §1; el 909, 1983 por decisión del autor)
    LaneMask lanes;    // carriles del secuenciador que tiene el aparato (bit por DrumSlot)
    bool legacy;       // kit de la 1.1.0 y anteriores (mapa de teclado propio en gmVoice; carriles separados, plegados)
};

static const DrumKitInfo& drumKitInfo (int kit)
{
    using S = DrumSlot;
    const auto lanes = [] (std::initializer_list<S> list) { LaneMask m = 0; for (const auto s : list) m |= laneBit (s); return m; };
    // 808/CR-78/Mini Pops 7: los instrumentos del aparato (el editor de ritmos muestra estos carriles). 808: sus 16 sonidos en
    // 11 canales (LT/LC, MT/MC, HT/HC, RS/CL y CP/MA comparten canal con un conmutador; aquí, carriles separados). CR-78: sin
    // charles abierto (un solo charles; el carril OH suena con el platillo). 606: 7 voces (service notes, spec; HARDWARE.md
    // §1). 909: 11 instrumentos (service notes p.14). 727: 15 sonidos en los 16 pads (HARDWARE.md §2; los pads 12 y 13 son el
    // mismo silbato corto)
    static const DrumKitInfo table[numDrumKits] {
        { "TR-808",      1980, lanes ({ S::BD, S::SD, S::RS, S::CP, S::CH, S::OH, S::CY, S::CB, S::LT, S::MT, S::HT, S::LC, S::CGO,
                                        S::CGM, S::MA, S::CL }), true },
        { "CR-78",       1978, lanes ({ S::BD, S::SD, S::RS, S::CH, S::CY, S::CB, S::LT, S::HT, S::LC, S::MA, S::CL, S::TB, S::GU }), true },
        { "Mini Pops 7", 1966, legacyDrumLanes, true },
        { "TR-606",      1981, lanes ({ S::BD, S::SD, S::LT, S::HT, S::CH, S::OH, S::CY }), false },
        { "TR-909",      1983, lanes ({ S::BD, S::SD, S::LT, S::MT, S::HT, S::RS, S::CP, S::CH, S::OH, S::CY, S::RD }), false },
        { "TR-727",      1985, lanes ({ S::BGH, S::BGL, S::CGM, S::CGO, S::LC, S::TBH, S::TBL, S::AGH, S::AGL, S::CA, S::MA,
                                        S::WHS, S::WHL, S::QJ, S::CHM }), false },
    };
    return table[juce::jlimit (0, numDrumKits - 1, kit)];
}

// Parámetro drumModel (6 kits por año: Mini Pops 7, CR-78, TR-808, TR-606, TR-909, TR-727) -> kit interno
static int kitFromModel (float value)
{
    static constexpr int map[numDrumKits] { kitMiniPops7, kitCR78, kit808, kit606, kit909, kit727 };
    return map[juce::jlimit (0, numDrumKits - 1, (int) value)];
}
// El parámetro drumKit de la 1.1.0 y anteriores (3 kits por año: Mini Pops 7, CR-78, TR-808) tiene los índices 0-2 de
// drumModel. Ya no elige kit: solo se lee al cargar un estado o un preset sin drumModel (drumModel = índice de drumKit)

// Teclas de los kits nuevos -> carril (los anteriores tienen su mapa directo a voces en gmVoice); -1 = sin instrumento
static int kitKeyLane (int kit, int note)
{
    using S = DrumSlot;
    switch (kit)
    {
        case kit606: // sin MIDI en el aparato (HARDWARE.md §4): notas GM (DESIGN-kits-ui.md §2)
            switch (note)
            {
                case 36:          return (int) S::BD;
                case 38:          return (int) S::SD;
                case 41: case 45: return (int) S::LT;
                case 48: case 50: return (int) S::HT;
                case 42:          return (int) S::CH;
                case 46:          return (int) S::OH;
                case 49:          return (int) S::CY;
                default:          return -1;
            }
        case kit909: // mapa del aparato: service notes p.14 (OH 46 según Lemus)
            switch (note)
            {
                case 35: case 36: return (int) S::BD;
                case 37:          return (int) S::RS;
                case 38: case 40: return (int) S::SD;
                case 39:          return (int) S::CP;
                case 41: case 43: return (int) S::LT;
                case 42: case 44: return (int) S::CH;
                case 45: case 47: return (int) S::MT;
                case 46:          return (int) S::OH;
                case 48: case 50: return (int) S::HT;
                case 49:          return (int) S::CY;
                case 51:          return (int) S::RD;
                default:          return -1;
            }
        case kit727: // notas GM del set latino (HARDWARE.md §6, propuesta [E]: el mapa del aparato no se ha leído)
            switch (note)
            {
                case 60: return (int) S::BGH;
                case 61: return (int) S::BGL;
                case 62: return (int) S::CGM;
                case 63: return (int) S::CGO;
                case 64: return (int) S::LC;
                case 65: return (int) S::TBH;
                case 66: return (int) S::TBL;
                case 67: return (int) S::AGH;
                case 68: return (int) S::AGL;
                case 69: return (int) S::CA;
                case 70: return (int) S::MA;
                case 71: return (int) S::WHS;
                case 72: return (int) S::WHL;
                case 58: return (int) S::QJ;  // Vibraslap
                case 84: return (int) S::CHM; // GM no tiene campanillas (84 = Belltree en GS)
                default: return -1;
            }
        default:
            return -1;
    }
}

// Instrumento de patrón -> voz de cada kit (-1: el kit no lo tiene)
static int slotVoice (int kit, DrumSlot slot)
{
    using V = DrumVoice;
    static constexpr V none = V::count;
    constexpr auto numLanes = (size_t) DrumSlot::Bass;
    // Detrás de GU, los carriles nuevos. Cada carril suena con la voz de su nota GM en el teclado (gmVoice, UserRhythms.h
    // gmNote), para que tocar y secuenciar un instrumento suene igual (User/Drum Machine/review-2026-12-09/extra.txt §11):
    // TR-808 MT (47) -> tom medio, CGM (62) -> conga alta, CGO (63) -> conga media, como sus teclas; CR-78 y Mini Pops 7,
    // BGH/BGL (60/61) -> sus bongos. Hasta la 1.1.0 MT sonaba como HT y las congas 62/63 como la baja (splitLanes en
    // UserRhythms.h): un ritmo de usuario con esas notas suena ahora con el instrumento que nombra. RD (51) -> platillo, como
    // la tecla 51; QJ -> quijada o maracas; los demás, sin voz
    static const V k808[] = { V::BD808, V::SD808, V::RS808, V::CP808, V::CH808, V::OH808, V::CY808, V::CB808,
                              V::LT808, V::HT808, V::LC808, V::MA808, V::CL808, none, none,
                              V::MT808, V::CY808, none, none, V::HC808, V::MC808, none, none, none, none, none, none, none,
                              V::MA808, none };
    // CR-78: LT/HT -> bongos (no tiene toms); OH -> platillo (no tiene charles abierto; la tecla 46 también)
    static const V k78[]  = { V::BD78, V::SD78, V::RS78, none, V::HH78, V::CY78, V::CY78, V::CB78,
                              V::LB78, V::HB78, V::LC78, V::M78, V::C78, V::TB78, V::GU78S,
                              V::HB78, V::CY78, V::HB78, V::LB78, V::LC78, V::LC78, none, none, none, none, none, none, none,
                              V::M78, none };
    // Mini Pops 7: CP -> Snare 2, MA -> quijada (no tiene maracas), LT/HT -> bongos
    static const V kMP[]  = { V::BDMP, V::SN1MP, V::RSMP, V::SN2MP, V::HHMP, V::CY1MP, V::CY2MP, V::CBMP,
                              V::LBMP, V::SBMP, V::COMP, V::QUMP, V::CLMP, V::TAMP, V::GUMP,
                              V::SBMP, V::CY2MP, V::SBMP, V::LBMP, V::COMP, V::COMP, none, none, none, none, none, none, none,
                              V::QUMP, none };
    // TR-606: sus 7 instrumentos (drumKitInfo); los demás carriles, sin voz (el aparato no los tiene)
    static const V k606[] = { V::BD606, V::SD606, none, none, V::CH606, V::OH606, V::CY606, none,
                              V::LT606, V::HT606, none, none, none, none, none,
                              none, none, none, none, none, none, none, none, none, none, none, none, none,
                              none, none };
    static_assert (std::size (k808) == numLanes && std::size (k78) == numLanes && std::size (kMP) == numLanes
                       && std::size (k606) == numLanes,
                   "una voz (o none) por carril de percusión");
    const auto i = (size_t) slot;
    if (i >= numLanes || kit < kit808 || kit > kit606)
        return -1; // Bass, o un kit sin voces todavía (909, 727: suenan en silencio)
    const auto v = kit == kit808 ? k808[i] : kit == kitCR78 ? k78[i] : kit == kitMiniPops7 ? kMP[i] : k606[i];
    return v == none ? -1 : (int) v;
}

// Teclado -> voz, con el mapa de percusión General MIDI (notas 35..81)
static int gmVoice (int kit, int note)
{
    using V = DrumVoice;
    if (! drumKitInfo (kit).legacy) // kits nuevos: tecla -> carril (su mapa) -> voz
    {
        const auto lane = kitKeyLane (kit, note);
        return lane >= 0 ? slotVoice (kit, (DrumSlot) lane) : -1;
    }
    if (kit == 2) // Mini Pops 7. La quijada va en 58 (Vibraslap: la versión moderna de la quijada)
        switch (note)
        {
            case 35: case 36: return (int) V::BDMP;
            case 37:          return (int) V::RSMP;
            case 38:          return (int) V::SN1MP;
            case 39: case 40: return (int) V::SN2MP;
            case 42: case 44: return (int) V::HHMP;
            case 46:          return (int) V::CY1MP;
            case 49: case 51: case 52: case 55: case 57: case 59: return (int) V::CY2MP;
            case 54:          return (int) V::TAMP;
            case 56:          return (int) V::CBMP;
            case 58: case 70: return (int) V::QUMP; // 70 (maracas GM): la quijada, como el carril MA (no tiene maracas)
            case 60:          return (int) V::SBMP;
            case 61:          return (int) V::LBMP;
            case 62: case 63: case 64: return (int) V::COMP;
            case 41: case 43: case 45: return (int) V::LBMP; // teclas de tom: bongos, como los carriles LT y MT/HT
            case 47: case 48: case 50: return (int) V::SBMP;
            case 73: case 74: return (int) V::GUMP;
            case 75:          return (int) V::CLMP;
            default:          return -1;
        }
    switch (note)
    {
        case 35: case 36: return (int) (kit == 0 ? V::BD808 : V::BD78);
        case 37:          return (int) (kit == 0 ? V::RS808 : V::RS78);
        case 38: case 40: return (int) (kit == 0 ? V::SD808 : V::SD78);
        case 39:          return kit == 0 ? (int) V::CP808 : -1;
        case 42: case 44: return (int) (kit == 0 ? V::CH808 : V::HH78);
        // CR-78 (sin toms): las teclas de tom tocan los bongos, como sus carriles LT (bongo bajo) y MT/HT (bongo alto)
        case 41: case 43: case 45: return (int) (kit == 0 ? V::LT808 : V::LB78);
        case 47: case 48: return (int) (kit == 0 ? V::MT808 : V::HB78);
        case 50:          return (int) (kit == 0 ? V::HT808 : V::HB78);
        case 46:          return (int) (kit == 0 ? V::OH808 : V::CY78); // CR-78: sin charles abierto; el platillo, como el carril OH
        case 49: case 51: case 52: case 55: case 57: case 59: return (int) (kit == 0 ? V::CY808 : V::CY78);
        case 54:          return kit == 1 ? (int) V::TB78 : -1;
        case 56:          return (int) (kit == 0 ? V::CB808 : V::CB78);
        case 60:          return kit == 1 ? (int) V::HB78 : -1;
        case 61:          return kit == 1 ? (int) V::LB78 : -1;
        case 62:          return (int) (kit == 0 ? V::HC808 : V::LC78); // CR-78: una sola conga (baja), como los carriles CGM/CGO
        case 63:          return (int) (kit == 0 ? V::MC808 : V::LC78);
        case 64:          return (int) (kit == 0 ? V::LC808 : V::LC78);
        case 70:          return (int) (kit == 0 ? V::MA808 : V::M78);
        case 73:          return kit == 1 ? (int) V::GU78S : -1;
        case 74:          return kit == 1 ? (int) V::GU78L : -1;
        case 75:          return (int) (kit == 0 ? V::CL808 : V::C78);
        case 81:          return kit == 1 ? (int) V::MB78 : -1;
        default:          return -1;
    }
}

//==============================================================================
// Motor caja de ritmos: kit TR-808 o CR-78 tocado desde el teclado (mapa GM) y/o un patrón con reloj propio o del host
struct DrumMachine
{
    void prepare (double sr) { sampleRate = sr; kit.prepare (sr); reset(); }
    void reseed (juce::int64 seed) { kit.reseed (seed); }
    void reset() { kit.reset(); clock.restart(); pattern = pattern2 = -2; ledStep.store (-1, std::memory_order_relaxed); }
    // PANIC (silencio total): el ritmo queda parado hasta la siguiente nota
    void stopRhythm() { rhythmStopped = true; }


    // LED encendido de la fila de pasos (se lee desde la UI): posición en el compás del último paso, 0..15; -1 parado
    int currentLed() const noexcept { return ledStep.load (std::memory_order_relaxed); }
    // Pasos disparados desde el inicio del patrón (-1 parado): el editor de ritmos marca el paso step % numSteps
    long long currentStep() const noexcept { return stepCount.load (std::memory_order_relaxed); }

    // Patrón por índice del parámetro (0 = Off ya restado): de fábrica y, a continuación, las ranuras User 1-8 del banco de
    // usuario (Engines/UserRhythms.h). Ranura vacía o sin banco: nullptr (no suena)
    static const RhythmPattern* patternAt (int index, const UserRhythms::Bank* userBank)
    {
        const auto factory = (int) drumPatterns().size();
        if (index < 0) return nullptr;
        if (index < factory) return &drumPatterns()[(size_t) index];
        return userBank != nullptr ? userBank->pattern (index - factory) : nullptr;
    }

    void render (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const Params& p, const StepClock::Transport& transport,
                 const UserRhythms::Bank* userBank)
    {
        const auto kitIndex = kitFromModel (p.drumModel->load()); // drumKit (1.1.0) ya no elige kit: solo drumModel
        DrumKit::Settings s;
        s.tune = std::exp2 (p.drumTune->load() / 12.0);
        s.decay = std::exp2 (2.0 * p.drumDecay->load()); // -1..1 -> ×0,25..×4
        s.tone = p.drumTone->load();
        s.snappy = p.drumSnappy->load();
        const auto accent = p.drumAccent->load();
        const auto continuousVelocity = p.drumVelocity->load() > 0.5f;
        // TR-606: mandos del panel. Paso normal = 1/3 del acento máximo (2 y 6 Vpp de las especificaciones; Tr606), acento =
        // ganancia de ACCENT / 3, y el nivel de su grupo (BD, SD, L/H TOM, CY, O/C HAT). Los demás kits no pasan por aquí
        const auto tr606 = kitIndex == kit606;
        std::array<float, 5> level606 {};
        auto accent606 = 1.0f;
        if (tr606)
        {
            for (size_t g = 0; g < level606.size(); ++g)
                level606[g] = (float) Tr606::levelGain (p.d606Level[g]->load(), Tr606::levelRs[g], Tr606::levelRl[g]);
            accent606 = (float) Tr606::accentGain (p.d606Accent->load());
        }
        const auto group606 = [] (int voice)
        {
            switch ((DrumVoice) voice)
            {
                case DrumVoice::BD606: return 0;
                case DrumVoice::SD606: return 1;
                case DrumVoice::LT606: case DrumVoice::HT606: return 2;
                case DrumVoice::CY606: return 3;
                default: return 4; // CH606, OH606
            }
        };
        // vel: 0,75 = paso normal ('x'), menos = más suave ('o'); accented: paso o nota acentuada
        const auto level606For = [&] (int voice, float vel, bool accented)
        {
            return level606[(size_t) group606 (voice)] * (accented ? accent606 : vel / 0.75f) / 3.0f;
        };
        // Velocity continua (drumVelocity): proporcional a la velocidad, 127 = acento. Antes, 126-127 saltaban al nivel de
        // acento y con Accent < 100 % sonaban más bajo que 125 (808 CL, Accent 0 %: 0,234 frente a 0,307, -2,4 dB, medido
        // en User/Drum Machine/review-2026-12-09/extra.txt §3). Con Accent 50 % (por defecto) el nivel es igual que antes
        // (vel x 1) salvo en 126 (0,992 en vez de 1); el TR-606 escala igual su nivel de acento (AC)
        const auto velocityLevel = [&] (int voice, float vel)
        {
            return tr606 ? level606[(size_t) group606 (voice)] * vel * accent606 / 3.0f : vel * (0.75f + 0.5f * accent);
        };
        // Ch 10: solo el canal de percusión GM (una canción multipista toca solo su batería)
        const auto ch10Only = p.drumCh10->load() > 0.5f;
        const auto heard = [ch10Only] (const juce::MidiMessage& m) { return ! ch10Only || m.getChannel() == 10; };

        if (rhythmStopped) // parado por PANIC: arranca de nuevo, desde el principio, con la siguiente nota
            for (const auto m : midi)
                if (m.getMessage().isNoteOn() && heard (m.getMessage()))
                {
                    rhythmStopped = false;
                    clock.restart();
                    break;
                }
        const auto newPattern = (int) p.drumPattern->load() - 1; // 0 = Off
        const auto newPattern2 = (int) p.drumPattern2->load() - 1;
        if (newPattern != pattern || newPattern2 != pattern2)
        {
            pattern = newPattern;
            pattern2 = newPattern2;
            clock.restart();
        }

        // Pasos del patrón dentro del bloque. Acento ('X'): 0,75 + 0,5·Accent (1 con Accent al 50 %)
        struct Hit { int sample, voice; float velocity; };
        std::array<Hit, 64> hits;
        int numHits = 0;
        // Contador de 16 posiciones por compás, como el de 32 pasos (2 compases) del Mini Pops 7 (manual de Bucket Pops,
        // p. 5): los ritmos de vals saltan las posiciones 4-5 y 8-9; los de tresillo, una de cada 4 y van a 3 pasos por
        // tiempo. Con dos patrones se suman los golpes (matriz de diodos = OR) y los saltos (supuesto: OR, no publicado).
        // Así, Slow Rock + Rock suena con el Rock recorrido a saltos, que es el efecto de los ritmos de Oxygène.
        const std::array<const RhythmPattern*, 2> active { patternAt (pattern, userBank), patternAt (pattern2, userBank) };
        std::array<unsigned, 2> ownSkips {};
        unsigned skips = 0;
        auto stepsPerBeat = 4;
        for (size_t k = 0; k < 2; ++k)
            if (active[k] != nullptr)
            {
                ownSkips[k] = skipMask (*active[k]);
                skips |= ownSkips[k];
                if (active[k]->stepsPerBeat == 3)
                    stepsPerBeat = 3;
            }
        std::array<int, 16> playable {};
        int numPlayable = 0;
        for (int c = 0; c < 16; ++c)
            if ((skips >> c & 1u) == 0)
                playable[(size_t) numPlayable++] = c;
        const auto anyPattern = active[0] != nullptr || active[1] != nullptr;
        if (anyPattern && numPlayable > 0 && ! rhythmStopped)
        {
            clock.process (out.getNumSamples(), sampleRate, (double) p.drumTempo->load(), stepsPerBeat,
                           stepsPerBeat == 4 ? (double) p.drumSwing->load() : 0.0, transport,
                [&] (int sample, long long step)
                {
                    const auto cycle = stepDiv (step, numPlayable);
                    const auto c = playable[(size_t) stepMod (step, numPlayable)];
                    for (size_t k = 0; k < 2; ++k)
                    {
                        if (active[k] == nullptr)
                            continue;
                        const auto& pat = *active[k];
                        // Índice propio: posición entre las que el patrón no salta por sí mismo
                        int rank = 0;
                        for (int q = 0; q < c; ++q)
                            rank += (ownSkips[k] >> q & 1u) == 0 ? 1 : 0;
                        const auto own = 16 - juce::countNumberOfBits (ownSkips[k]);
                        const auto idx = (size_t) stepMod (cycle * own + rank, pat.numSteps);
                        for (const auto& [slot, lane] : pat.lanes)
                            if (const auto vel = stepVelocity (lane[idx]); vel > 0.0f)
                                if (const auto voice = slotVoice (kitIndex, slot); voice >= 0 && numHits < (int) hits.size())
                                    hits[(size_t) numHits++] = { sample, voice, tr606 ? level606For (voice, vel, vel >= 1.0f)
                                                                                      : vel < 1.0f ? vel : 0.75f + 0.5f * accent };
                    }
                });
        }

        auto midiIt = midi.cbegin();
        int hit = 0;
        for (int i = 0; i < out.getNumSamples(); ++i)
        {
            for (; midiIt != midi.cend() && (*midiIt).samplePosition <= i; ++midiIt)
            {
                const auto m = (*midiIt).getMessage();
                if (m.isNoteOn() && heard (m))
                    if (const auto voice = gmVoice (kitIndex, m.getNoteNumber()); voice >= 0)
                    {
                        // Como el aparato (por defecto): nivel normal (0,75, el "x" de los patrones) o acento desde velocidad
                        // 100 (la 808 tiene un único nivel de acento global). Drum Velocity: continua (127 = acento)
                        const auto vel = m.getFloatVelocity();
                        const auto accented = m.getVelocity() >= 100;
                        const auto level = continuousVelocity ? velocityLevel (voice, vel)
                                         : tr606 ? level606For (voice, 0.75f, accented)
                                                 : (accented ? 0.75f + 0.5f * accent : 0.75f);
                        kit.trigger ((DrumVoice) voice, level, s);
                    }
                if (m.isAllSoundOff())
                    kit.reset();
            }
            for (; hit < numHits && hits[(size_t) hit].sample <= i; ++hit)
                kit.trigger ((DrumVoice) hits[(size_t) hit].voice, hits[(size_t) hit].velocity, s);

            const auto y = kit.render();
            for (int ch = 0; ch < out.getNumChannels(); ++ch)
                out.addSample (ch, i, y);
        }
        // Luz que recorre los pasos: posición entre las que suenan (un compás de 12 pasos usa los LED 1-12, como la TR-808
        // con PRE-SCALE de tresillo). Parado sin patrón o con el transporte del host detenido
        const auto running = anyPattern && numPlayable > 0 && clock.lastFired >= 0;
        ledStep.store (running ? (int) (clock.lastFired % numPlayable) : -1, std::memory_order_relaxed);
        stepCount.store (running ? clock.lastFired : -1, std::memory_order_relaxed);
    }

    // Posiciones (de 16) que salta cada tipo de patrón: 12 pasos a 3 por tiempo = tresillo; 12 a 4 por tiempo = vals
    static unsigned skipMask (const RhythmPattern& pat)
    {
        if (pat.numSteps == 12 && pat.stepsPerBeat == 3) return (1u << 3) | (1u << 7) | (1u << 11) | (1u << 15);
        if (pat.numSteps == 12 && pat.stepsPerBeat == 4) return (1u << 4) | (1u << 5) | (1u << 8) | (1u << 9);
        return 0;
    }

    double sampleRate = 44100.0;
    DrumKit kit;
    StepClock clock;
    int pattern = -2, pattern2 = -2;
    bool rhythmStopped = false; // PANIC: sin ritmo hasta la siguiente nota
    std::atomic<int> ledStep { -1 };
    std::atomic<long long> stepCount { -1 };
};
