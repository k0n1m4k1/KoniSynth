// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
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
    BD909, SD909, LT909, MT909, HT909, RS909, HC909,
    CH909, OH909, CR909, RD909, // TR-909, voces de ROM (DrumKit::romTrigger; no pasan por renderVoice)
    // TR-727, todas de ROM (DrumKit::trigger727): los 15 sonidos en el orden de los pads (HARDWARE.md §2)
    BGH727, BGL727, CGM727, CGO727, LC727, TBH727, TBL727, AGH727, AGL727, CA727, MA727, WHS727, WHL727, QJ727, CHM727,
    // TR-707, igual (DrumKit::trigger727 con Tr727::sounds707): BD1, BD2, SD1, SD2, LT, MT, HT, Rim Shot, Cowbell, Hand Clap,
    // Tambourine, charles cerrado y abierto, Crash, Ride
    BDA707, BDB707, SDA707, SDB707, LT707, MT707, HT707, RS707, CB707, CP707, TA707, CH707, OH707, CR707, RD707,
    // PAiA 3750 (DrumKit::triggerPaia, osciladores de doble T): en el orden de Paia3750::Sound
    WBPA, CLPA, TOPA, COPA, BDPA, SDPA, ABPA,
    count
};

#include "DrumOutputs.h" // salidas separadas: qué voz va a cada una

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
    // Nivel fijo del kit (no es del aparato): iguala su golpe típico con el de la TR-808, la referencia de los kits. Medido
    // (2026-12-10, notas BD SD LT CH OH CY a velocidad 90, mandos por defecto, máximo de la sonoridad K en 400 ms, media en
    // potencia de las 6): TR-808 -28,6 LUFS, TR-606 -35,4 LUFS -> +6,8 dB. Se aplica tras el reparto acento / carga, así
    // el acento sigue relativo. Los kits que vengan se calibran igual contra la 808
    static constexpr float kitTrim = 2.188f; // 10^(6,8 / 20)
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

//==============================================================================
// Roland TR-909 (1983), voces analógicas: BD, SD, LT / MT / HT, RS, HC. Fuentes: Roland, "TR-909 Service Notes" (esquema
// p. 11, cambios por número de serie p. 7); análisis del circuito y medidas de una unidad tardía (pack AudioRealism, AR) de
// J. Lemus, ro-drums-909 (docs/circuit/*.md; solo sus datos: el código es propio); grabaciones de otra unidad, intermedia
// (Rob Roy, 1995, RR; solo para análisis privado). Datos y método: User/Drum Machine/TR-909/HARDWARE.md §2, §8 y §9.4.
// Etiquetas: [C] calculado de los valores del esquema; [L] de Lemus; [M] medido aquí en RR o AR; [A] ajustado por mínimos
// cuadrados a las métricas de RR (tiempos a -20 / -40 dB, tono, bandas); [E] estimado. Las constantes se ajustaron con un
// prototipo en Python que hace las mismas operaciones que este código. Supuesto [E]: las tomas de RR son pasos normales
// (código 10 del DAC de acento); con el bombo, el ajuste da 0,9 % de error con 10 frente a 2,6 % con 21.
// - Acento: código de 6 bits por voz = tabla[(base + TA) >> 1] >> 1 (tabla 0x1F80 de la ROM; base 0x32 normal, 0x50 con
//   acento; TA = TOTAL ACCENT 0-31) [V, leído en la ROM]; tensión del DAC 5 V·código/63 y búfer ×3,13 [L]. Cada voz carga
//   sus envolventes con esa tensión: el acento sube el nivel y alarga el golpe (los VCA de transistor tienen umbral).
// - VCA de transistor saturado ("S"): conductancia proporcional a la corriente de base, que no pasa hasta ~0,55 V [L]. Se
//   modela con un umbral suave (softVca), ajustado al bombo de RR [A]: s = 0,156 V.
// - Rango de acento 21 -> 47 (RMS 0-50 ms) medido por Lemus en AR: BD +6,70, SD +6,1, RS +4,29, HC +5,11 dB [L]; toms +6,43
//   (ley de su búfer, 3,20 / 5,97 / 12,52 V) [C]. El modelo de envolvente da más; se comprime con un exponente por voz [A].
// - Placa: la temprana por defecto (decisión del autor): ruido de tom R194 47k / C54 2,2 nF (anterior a SN 426700), RS
//   R417 12k (anterior a 415300) [L, SN p. 7].
// - Nivel relativo entre voces: picos iguales con el código 47 y los mandos en el centro [E] (las grabaciones están
//   normalizadas). LEVEL: reóstato en la realimentación del sumador de cada voz, ganancia lineal en el giro [L]
struct Tr909
{
    // Tabla de acento de la ROM (0x1F80, BD-HT, RS, HC; con el bache de la entrada 43) [V]
    static int code (int base, int ta)
    {
        static constexpr unsigned char table[64] {
            0x04, 0x04, 0x04, 0x04, 0x06, 0x06, 0x06, 0x06, 0x08, 0x08, 0x08, 0x08, 0x0A, 0x0A, 0x0A, 0x0A,
            0x0C, 0x0C, 0x0E, 0x0E, 0x10, 0x10, 0x12, 0x12, 0x14, 0x14, 0x16, 0x16, 0x18, 0x18, 0x1A, 0x1A,
            0x1C, 0x1C, 0x1E, 0x20, 0x22, 0x24, 0x26, 0x28, 0x2A, 0x2C, 0x30, 0x28, 0x36, 0x38, 0x3C, 0x3E,
            0x42, 0x46, 0x4A, 0x4E, 0x52, 0x56, 0x5A, 0x5E, 0x62, 0x66, 0x6A, 0x6E, 0x72, 0x76, 0x7A, 0x7E };
        return table[juce::jlimit (0, 63, (base + ta) >> 1)] >> 1;
    }
    static constexpr int baseNormal = 0x32, baseAccent = 0x50; // pasos normales y con acento (RS y HC, siempre 0x50) [L]
    static int midiCode (int velocity) { return code (0, juce::jlimit (0, 127, velocity)); } // tabla[v >> 1] >> 1 [L]
    // Búfer de acento ×3,13 (IC11b, IC34b, IC48b): 2,48 / 5,21 / 11,67 V con los códigos 10 / 21 / 47; satura en ~13,5 V [L]
    static double ac (double c) { return std::min (0.2484 * c, 13.5); }
    // Compresión del acento alrededor del código 21: v21·(v / v21)^κ [A]
    static double comp (double v, double v21, double kappa) { return v21 * std::pow (std::max (v, 1.0e-6) / v21, kappa); }
    // VCA de transistor con umbral suave; 0 con la envolvente a 0 (sin suelo)
    static double softVca (double v, double s = 0.156, double th = 0.55)
    {
        const auto sp = [] (double x) { return x > 30.0 ? x : std::log1p (std::exp (x)); };
        return std::max (0.0, s * (sp ((v - th) / s) - sp (-th / s)));
    }
    // Conformador de diodos: triángulo -> onda redondeada, con semiciclos desiguales [A: armónicos de RR]
    static double shape (double x, double k, double asym)
    {
        const auto y = std::tanh (k * x) / std::tanh (k);
        return y < 0.0 ? y * asym : y;
    }
    // Triángulo desde una fase (0,25 = 0 subiendo)
    static double triangle (double phase) { return 1.0 - 4.0 * std::abs (phase - std::floor (phase) - 0.5); }
    // Tabla de 4 puntos en el giro 0 / 0,3 / 0,7 / 1 (posiciones 0, 3, 7 y 10 del dial en RR), interpolada en logaritmo
    static double table4 (double rot, const double (&v)[4])
    {
        static constexpr double x[4] { 0.0, 0.3, 0.7, 1.0 };
        rot = juce::jlimit (0.0, 1.0, rot);
        int i = rot < x[1] ? 0 : rot < x[2] ? 1 : 2;
        const auto u = (rot - x[i]) / (x[i + 1] - x[i]);
        return std::exp (std::log (v[i]) + u * (std::log (v[i + 1]) - std::log (v[i])));
    }
    static double levelGain (double rot) { return 2.0 * juce::jlimit (0.0, 1.0, rot); } // reóstato: lineal, 1 en el centro

    // Bombo. Barrido f = fEnd + A·e^(-t/τ): TUNE solo cambia τ (OM p. 8; Lemus bd.md §4) [M RR, cruces por cero]
    static constexpr double bdFEnd = 49.4, bdSweep = 217.0;                     // Hz [M]
    static constexpr double bdTuneTau[4] { 0.0093, 0.0114, 0.0185, 0.029 };      // s [M]
    // Retención de Q3/Q4 (~50 ms, Lemus bd.md §2) y caída de C8 después; con el umbral del VCA [A]
    static constexpr double bdHold = 0.0573, bdRelease = 0.010;                 // [A] / [L]
    static constexpr double bdDecayTau[4] { 0.0188, 0.0522, 0.1023, 0.1586 };    // s [A]
    static constexpr double bdShapeK = 2.3, bdAsym = 0.82;                      // [A] H2 -29, H3 -19,7 dB (RR -27 / -20)
    // Clic: pulso de 2,3 ms (Q8) -> paso alto 241 Hz -> Sallen-Key 5,3 kHz Q 3,4 (Q9) y ruido por paso bajo de 339 Hz,
    // por el VCA Q6 con ENV2 (C12, τ 15,5 ms; 0,905·ac) [L]; nivel frente al cuerpo ajustado a AR [A]; ruido [C] relativo
    static constexpr double bdClick = 0.197, bdClickNoise = 0.071, bdKappa = 0.891, bdGain = 0.13018;
    // Caja. Dos VCO con la alimentación del 4069: V_DD = 1,25·(1 + TUNE) + 2,225·e^(-t/5,7 ms) (Lemus sd.md §4) [L];
    // 92,5 Hz/V ajusta AR (173,4 Hz con TUNE al centro) [A]; VCO2 = 1,44 × VCO1 (RR 1,43-1,45, libres) [M]
    static constexpr double sdHzPerV = 92.5, sdBend = 2.225, sdBendTau = 0.0057, sdRatio = 1.44;
    static constexpr double sdTau1 = 0.0623, sdTau2 = 0.0293, sdW2 = 0.37;       // [A] / [A] / [C] (1,5k / 2,2k, 242k / 440k)
    // Snappy: ruido -> Sallen-Key paso bajo 8,5 kHz Q 1,94; A: paso alto 1,5 kHz por Q48 (ENV4: meseta de 24 ms y caída
    // hacia -0,1·ac, TONE); B: Sallen-Key paso alto 4 kHz Q 1,31 por Q47 (ENV5, 0,1 ms) [L]. τ de ENV4 por TONE [A RR]
    static constexpr double sdHold4 = 0.024, sdTone[4] { 0.1008, 0.1673, 0.2537, 0.2820 }, sdSnappy = 0.25;
    static constexpr double sdKappa = 0.696, sdGain = 0.08914, sdTrig = 0.002;
    // Toms: tres VCO (integrador 47k, umbrales ±7 V) que bajan con V_DD y suben con |V_SS|; V_DD = 1,705 + 1,704·TUNE;
    // |V_SS| = V_DD + 0,0455·V(C30) + 0,213·V(C31), los dos cargados a 14,2 V (τ 220 y 22 ms) [L, toms.md §2]
    struct Tom { double c1, c3, c2, clipTau, e1, e3, e2, envScale, decayScale, w2, decayR, gain; };
    static constexpr Tom lt { 0.022e-6, 0.012e-6, 0.033e-6, 0.010, 0.22e-6, 0.056e-6, 0.68e-6, 1.703, 0.830, 0.742, 384.0e3, 0.20186 };
    static constexpr Tom mt { 0.018e-6, 0.010e-6, 0.027e-6, 0.0068, 0.15e-6, 0.056e-6, 0.47e-6, 1.559, 0.846, 0.764, 362.0e3, 0.19299 };
    static constexpr Tom ht { 0.015e-6, 0.0082e-6, 0.022e-6, 0.0056, 0.15e-6, 0.047e-6, 0.47e-6, 1.759, 0.684, 0.827, 435.0e3, 0.17926 };
    // C [C]; envScale, decayScale, w2 y la resistencia del DECAY ajustados a RR (t-20 dentro de ±15 % salvo DECAY 10 del LT)
    // y al nivel de VCO2 en AR [A]. Ruido de tom (placa temprana): paso bajo 1,5 kHz, Sallen-Key paso alto 722 Hz Q 2,35;
    // fuga R194 47k (ganancia 0,47) y ráfaga por Q33 con C54 2,2 nF (τ 0,44 ms) [L]; nivel de la ráfaga [C, estimado]
    static constexpr double tomKappa = 0.795, tomClipK = 6.0, tomTrig = 0.002;
    // Rim shot: pulso de 2,11 V (τ 0,26 ms) en tres dobles T (f0, Q, ganancia R1/(2·R2)) que saturan a ±13,5 V; suma por
    // 12k (R417 12k, placa temprana), diodos ±0,66 V, VCA Q65 con ENV (0,95·ac, τ 47 ms) que limita el semiciclo negativo
    // (β_R·I_B: -0,74) [L/C]; LEVEL ∥ 220 pF (paso bajo que depende del mando) y Sallen-Key paso alto 229 Hz Q 1,58 [L]
    static constexpr double rsF[3] { 495.0, 219.0, 1053.0 }, rsQ[3] { 7.3, 6.1, 7.3 }, rsG[3] { 107.0, 75.0, 107.0 };
    static constexpr double rsKappa = 0.552, rsGain = 0.10052;
    // Palmada (la del 808): ruido por pasabanda MFB 963 Hz Q 2,13 (ganancia 1,6); OTA con la corriente que reparte Q38
    // entre ENV1 (C65, dientes) y TM (-0,48 V); golpes a -15 V cada 11,75 ms [M] dentro de la ventana de 31,7 ms y uno al
    // cerrarla [L]; subida con τ 38,5 ms en la ventana y τ 0,42 s después [A]; reverberación Q37 (modos 18 y 123 ms) [L],
    // su nivel [A]. Salida del OTA por C58 a tierra virtual: paso alto 1,94 kHz [L]
    static constexpr double hcGap = 0.01175, hcWindow = 0.0317, hcRise = 0.0385, hcTail = 0.42, hcRev = 0.13;
    static constexpr double hcKappa = 0.869, hcGain = 0.82345;
    // Nivel fijo del kit (no es del aparato): iguala su golpe normal con el de la TR-808, como Tr606::kitTrim. Medido
    // (2026-12-11, notas 36 38 37 39 45 48 a velocidad 90, mandos por defecto, máximo de la sonoridad K en 400 ms, media en
    // potencia de las 6): TR-808 -28,7 LUFS, TR-909 -36,9 LUFS -> +8,2 dB. El acento del 909 (código 10 frente a 33 con
    // Accent al 50 %) separa 9,4 dB el golpe normal del acentuado (la 808, 2,5 dB): con el acento al máximo, BD + SD llegan
    // a +3,0 dBFS de pico
    static constexpr float kitTrim = 2.570f; // 10^(8,2 / 20)

    // Voces de ROM: charles (CH y OH), crash y ride. Datos: HARDWARE.md §1 y §9.4. Cada ROM (HN61256P, 32 KiB) guarda un
    // código de 6 bits en los bits 7..2, binario desplazado (32 = cero) [V, leído en las ROM]; un contador la recorre a su
    // reloj, el DAC de 6 bits retiene cada muestra (ZOH) y un VCA de par de transistores aplica envolvente y acento [L].
    // - Charles: una ROM, un contador y un VCA para los dos: OH lee 0x0000-0x5FFF y CH 0x6000-0x7FFF (empieza con 65
    //   ceros); un disparo nuevo pone el contador a cero y descarga C135, así que uno corta al otro en seco [L, SN p. 5].
    //   Reloj fijo de 31,57 kHz [V: RR, AR y Lemus en otra unidad]
    static constexpr double hhRate = 31570.0;
    static constexpr int ohStart = 0x0000, ohEnd = 0x6000, chStart = 0x6000, chEnd = 0x8000;
    // Envolvente: ganancia máxima durante el disparo (2 ms) y luego exponencial: C135 1 µF se carga por (100k + OH DECAY
    // 1 MΩ A) ∥ R453 220k y, en el cerrado, además por 10k + CH DECAY 100 kΩ B [L, SN p. 11]. τ del OH medida en RR por
    // giro 0 / 0,2 / ... / 1 [M] (de ahí la resistencia del OH, que también carga al CH); el CH con esa resistencia y su
    // mando lineal da 21 / 30 / 36 / 41 / 44 ms en los giros 0,2-1 frente a 18 / 29 / 38 / 42 / 44 medidos en RR [C/M]
    static constexpr double hhHold = 0.002, ohTau[6] { 0.074, 0.099, 0.122, 0.139, 0.171, 0.183 };
    static double tauOh (double rot)
    {
        const auto x = juce::jlimit (0.0, 1.0, rot) * 5.0;
        const auto i = std::min ((int) x, 4);
        return std::exp (std::log (ohTau[i]) + (x - i) * (std::log (ohTau[i + 1]) - std::log (ohTau[i])));
    }
    static double tauCh (double chRot, double ohRot) // en MΩ·µF = s
    {
        const auto rOh = 1.0 / (1.0 / tauOh (ohRot) - 1.0 / 0.220);
        const auto rCh = 0.010 + 0.100 * juce::jlimit (0.0, 1.0, chRot);
        return 1.0 / (1.0 / rCh + 1.0 / rOh + 1.0 / 0.220);
    }
    // - Crash y ride: las 32 768 muestras siempre; TUNE cambia el reloj (y con él tono y duración): periodo del astable
    //   T = 0,853 µs/kΩ·R + 3,49 µs, R = 6,8k + TUNE 10 kΩ B·(1 - giro), fs = 1/(2T), zona muerta de ~0,075 de giro en cada
    //   extremo [L, Lemus cymbals.md]: 28,06 / 36,9 / 53,8 kHz (AR 28,06 / 36,54 / 53,84; RR 27,41 / - / 55,79) [C/M]
    static double cymRate (double rot)
    {
        const auto r = juce::jlimit (0.0, 1.0, (rot - 0.075) / 0.85);
        return 1.0 / (2.0 * (0.853e-6 * (6.8 + 10.0 * (1.0 - r)) + 3.49e-6));
    }
    // Envolvente por la dirección: los bits 9-14 del contador van a un DAC, 64 escalones de 512 muestras, ganancia
    // ((63 - k) / 63)^γ; γ medido en RR, crash 1,08 / 1,03 y ride 0,97 / 0,89 (Lemus en AR, 1,10) [M]
    static constexpr double crGamma = 1.055, rdGamma = 0.93;
    // Acento: la tensión del DAC en la base del par da ganancia exponencial; medido por Lemus en AR, códigos 40 -> 55 (CH) y
    // 32 -> 47 (OH, crash, ride): +7,08 / +7,29 / +8,2 / +7,6 dB [L] -> dB por código. Ganancia de cada voz: pico 1 con el
    // código 47 y los mandos al centro, como las analógicas, calculado sobre las ROM [C]. Orden: CH, OH, crash, ride
    static constexpr double romDbPerCode[4] { 7.08 / 15.0, 7.29 / 15.0, 8.2 / 15.0, 7.6 / 15.0 };
    static constexpr double romGain[4] { 1.2056, 1.2206, 1.1417, 1.1429 };
    // Códigos: tabla lineal de la ROM (0x1FC0: 02 02 04 06 ... 7E) [V]; CH con las bases de las demás voces (normal 0x32,
    // acento 0x50 -> 25 / 40, + TOTAL ACCENT -> 55); OH, crash y ride siempre 0x40 (32; 47 con TA). Velocidad MIDI: v >> 1 [L]
    static constexpr int baseOpen = 0x40;
    static int codeLin (int base, int ta) { return std::max (1, juce::jlimit (0, 63, (base + ta) >> 1)); }
    static int midiCodeLin (int velocity) { return std::max (1, juce::jlimit (0, 127, velocity) >> 1); }
    // Paso bajo tras el VCA, igual en las tres: dos Sallen-Key (25,9 kHz Q 0,548 y 27,7 kHz Q 1,316), ≈ Butterworth de 4.º
    // orden a 26,8 kHz [C, SN p. 11]. No quita las imágenes de 15,8-27 kHz del charles (parte de su brillo)
    static constexpr double lpF[2] { 25900.0, 27700.0 }, lpQ[2] { 0.548, 1.316 };
};

// TR-909: las tres ROM de muestras que aporta el usuario (no se incluyen: principio 8). Se identifican por CRC32 (el de los
// volcados de MAME, HARDWARE.md §1.1) y, si no coincide, por tamaño (32 KiB) y nombre (c42 / c43 / c44)
struct Tr909Roms
{
    static constexpr int size = 32768;
    enum { hihat, crash, ride };
    std::array<std::array<unsigned char, size>, 3> data {};
    std::array<bool, 3> present {};

    static juce::uint32 crc32 (const unsigned char* p, size_t n)
    {
        juce::uint32 c = 0xFFFFFFFFu;
        for (size_t i = 0; i < n; ++i)
        {
            c ^= p[i];
            for (int k = 0; k < 8; ++k)
                c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
        }
        return ~c;
    }

    // Lee la carpeta (no en el hilo de audio). nullptr si no hay ninguna ROM; report: qué se encontró, para la UI
    static std::unique_ptr<Tr909Roms> load (const juce::File& folder, juce::String& report)
    {
        static constexpr const char* names[3] { "hi-hat (HN61256P PC43)", "crash (PC42)", "ride (PC44)" };
        static constexpr juce::uint32 crcs[3] { 0x2aaae11bu, 0xdc61cf1au, 0x01a9b435u };
        static constexpr const char* tags[3] { "c43", "c42", "c44" };
        auto roms = std::make_unique<Tr909Roms>();
        std::array<bool, 3> byName {};
        if (folder.isDirectory())
            for (const auto& f : folder.findChildFiles (juce::File::findFiles, false))
            {
                if (f.getSize() != size)
                    continue;
                juce::MemoryBlock mb;
                if (! f.loadFileAsData (mb) || mb.getSize() != (size_t) size)
                    continue;
                const auto* bytes = static_cast<const unsigned char*> (mb.getData());
                const auto crc = crc32 (bytes, (size_t) size);
                for (int k = 0; k < 3; ++k)
                {
                    const auto exact = crc == crcs[k];
                    const auto named = f.getFileName().containsIgnoreCase (tags[k]);
                    if ((exact && (! roms->present[(size_t) k] || byName[(size_t) k])) || (named && ! roms->present[(size_t) k]))
                    {
                        std::memcpy (roms->data[(size_t) k].data(), bytes, (size_t) size);
                        roms->present[(size_t) k] = true;
                        byName[(size_t) k] = ! exact;
                    }
                }
            }
        juce::StringArray found, missing;
        for (int k = 0; k < 3; ++k)
            (roms->present[(size_t) k] ? found : missing).add (juce::String (names[k]) + (byName[(size_t) k] ? " (CRC differs)" : ""));
        report = ! folder.isDirectory() ? "TR-909 ROM folder not found: " + folder.getFullPathName()
               : found.isEmpty() ? "No TR-909 ROMs in " + folder.getFullPathName()
               : "TR-909 ROMs: " + found.joinIntoString (", ") + (missing.isEmpty() ? juce::String() : "; missing " + missing.joinIntoString (", "));
        if (found.isEmpty())
            return nullptr;
        return roms;
    }
};

//==============================================================================
// Roland TR-727 (1985): los 15 sonidos son PCM en cuatro ROM de máscara que aporta el usuario (no se incluyen: principio 8;
// no hay volcado publicado, MAME NO_DUMP). Datos: User/Drum Machine/TR-727/HARDWARE.md §2, §3 y §9.4. Etiquetas como allí.
// - Ocho canales multiplexados (MB63H114, cristal de 1,6 MHz): cada uno retiene su muestra a 25 kHz (S/H). Bongos, congas
//   altas, agogós y cabasa/maracas: dos sonidos por canal intercalados (bit 0 de la dirección = el sonido; 4096 muestras a
//   25 kHz); conga baja, 8192 a 25 kHz (12,5 kHz en el 707); timbales, 8192 a 12,5 kHz; silbato, 8192 a 25 kHz. Región de
//   8 KiB por canal: (canal << 13) | contador; canales 0-3 en IC34, 4-7 en IC35 [V: MAME roland_tr707.cpp:813-831; SN
//   tabla 1]. Quijada (IC19) y Star Chime (IC22): 32 768 muestras a 25 kHz cada una [V]
// - DAC de los multiplexados: DAC08, binario sin signo, byte mayor = tensión más negativa [L MAME]; centrado en 0x80 [E].
//   Su corriente de referencia es la envolvente: no llega a 0 (residuo 0,10 / 2,37 mA, -27,5 dB) [C]. Quijada y Chime:
//   bits 7..2 a un DAC R-2R de 6 bits; polaridad [E]
// - Envolventes: carga por 100 Ω (ataque de 4,7-100 µs, despreciable) y descarga R·C (§3) [C]. Silbato: además el VCA de
//   su envolvente propia, abierto (largo, τ 185 ms [C MAME]) o cerrado (corto: medido en una unidad real, retiene ~100 ms
//   y cae a ~0,8 dB/ms, §9.6 [M]; el τ de 14,2 ms de MAME no lo reproduce)
// - Al terminar la región, el contador para y el último byte se queda en el DAC (escalón de continua que quita el paso
//   banda del canal) [V MAME]. Un disparo nuevo del mismo canal pone el contador a cero: los dos sonidos de una pareja se
//   cortan entre sí
// - Salida: paso bajo de 15,9 kHz por canal (1 kΩ / 0,01 µF) [C] y paso banda de salida 0,35 Hz-12,4 kHz [L MAME]. Con
//   ROM reales, el paso banda y la ganancia de cada canal (Tr727::mix727, calculados de los valores de MAME); con las
//   reconstruidas desde grabaciones (que ya los llevan), un paso alto de 20 Hz [E] que quita la continua del DAC. Panorama
//   fijo del aparato (§9.4): el motor de cajas de ritmos es mono; entra solo en la ganancia de cada canal ((L + R) / 2)
struct Tr727
{
    struct Sound { int channel, rom, base, variation, length; double rate, tau; };
    // rom: 0 IC34, 1 IC35, 2 IC19, 3 IC22; variation -1 = el canal tiene un solo sonido
    static constexpr Sound sounds[15] {
        { 0, 0, 0x0000, 0, 4096, 25000.0, 0.047 }, { 0, 0, 0x0000, 1, 4096, 25000.0, 0.047 }, // bongos (R95 1 M, C53 47 nF)
        { 1, 0, 0x2000, 0, 4096, 25000.0, 0.047 }, { 1, 0, 0x2000, 1, 4096, 25000.0, 0.047 }, // congas altas (R102, C48)
        { 2, 0, 0x4000, -1, 8192, 25000.0, 0.221 },                                            // conga baja (R92 4,7 M)
        { 3, 0, 0x6000, -1, 8192, 12500.0, 0.221 }, { 4, 1, 0x0000, -1, 8192, 12500.0, 0.221 }, // timbales
        { 6, 1, 0x4000, 0, 4096, 25000.0, 0.221 }, { 6, 1, 0x4000, 1, 4096, 25000.0, 0.221 }, // agogós (R82 4,7 M)
        { 7, 1, 0x6000, 0, 4096, 25000.0, 0.103 }, { 7, 1, 0x6000, 1, 4096, 25000.0, 0.103 }, // cabasa / maracas (R91 2,2 M)
        { 5, 1, 0x2000, -1, 8192, 25000.0, 4.7 }, { 5, 1, 0x2000, -1, 8192, 25000.0, 4.7 },   // silbato corto / largo (C47 1 µF)
        { 8, 2, 0x0000, -1, 32768, 25000.0, 0.470 }, { 9, 3, 0x0000, -1, 32768, 25000.0, 0.427 }, // quijada / Star Chime
    };
    // TR-707 (1985), el mismo aparato con la batería (User/Drum Machine/TR-707/RESEARCH.md §2-§3; etiquetas como allí): los
    // sonidos en el orden de sus pads (BD1, BD2, SD1, SD2, LT, MT, HT, Rim Shot, Cowbell, Hand Clap, Tambourine, charles
    // cerrado y abierto, Crash, Ride). Mismos canales y relojes que el 727 salvo el Low Tom, a 12,5 kHz (la conga baja del
    // 727 va a 25 kHz) [V MAME :192, HKA; M: 655 ms en una grabación = 8192 / 12 500 Hz]. Descargas R·C de su placa [C]. El
    // charles: los datos del canal 5 con el VCA de Q32, abierto o cerrado, el mismo circuito que el silbato del 727
    // (RESEARCH.md §3): el cerrado, con su curva medida (closedHat707; el τ de 14,2 ms de MAME no reproduce las medidas;
    // RESEARCH.md §3, hueco 2)
    static constexpr Sound sounds707[15] {
        { 0, 0, 0x0000, 0, 4096, 25000.0, 0.221 }, { 0, 0, 0x0000, 1, 4096, 25000.0, 0.221 }, // bombos (R95 4,7 M, C53 47 nF)
        { 1, 0, 0x2000, 0, 4096, 25000.0, 0.103 }, { 1, 0, 0x2000, 1, 4096, 25000.0, 0.103 }, // cajas (R102 2,2 M, C48 47 nF)
        { 2, 0, 0x4000, -1, 8192, 12500.0, 0.221 }, { 3, 0, 0x6000, -1, 8192, 12500.0, 0.221 }, // toms grave y medio
        { 4, 1, 0x0000, -1, 8192, 12500.0, 0.221 },                                            // tom agudo
        { 6, 1, 0x4000, 0, 4096, 25000.0, 0.103 }, { 6, 1, 0x4000, 1, 4096, 25000.0, 0.103 }, // Rim Shot / Cowbell (R82 2,2 M)
        { 7, 1, 0x6000, 0, 4096, 25000.0, 0.221 }, { 7, 1, 0x6000, 1, 4096, 25000.0, 0.221 }, // Hand Clap / Tambourine (R91 4,7 M)
        { 5, 1, 0x2000, -1, 8192, 25000.0, 4.7 }, { 5, 1, 0x2000, -1, 8192, 25000.0, 4.7 },   // charles cerrado / abierto (C47 1 µF)
        { 8, 2, 0x0000, -1, 32768, 25000.0, 0.470 }, { 9, 3, 0x0000, -1, 32768, 25000.0, 0.387 }, // Crash (R58 470 k [E]) / Ride
    };
    static const Sound& sound (bool is707, int k) { return (is707 ? sounds707 : sounds)[(size_t) juce::jlimit (0, 14, k)]; }

    static constexpr double residual = 0.10 / 2.37;            // referencia del DAC08 con la envolvente a 0 [C]
    static constexpr double whistleLongTau = 0.185;             // VCA del silbato abierto [C MAME] (727 y charles abierto del 707)
    static constexpr double whistleHold = 0.100, whistleFallTau = 0.0109; // silbato corto: 0,8 dB/ms = τ 10,9 ms [M]
    static constexpr double chLp = 15915.0, outLp = 12400.0, dcHp = 20.0;  // [C] / [L] / [E]

    // Mezclador por canal (índice = Sound::channel), con ROM reales (las reconstruidas desde grabaciones ya lo llevan dentro:
    // con ellas, el paso alto de 20 Hz de siempre). Paso banda RC-CC de cada canal con los valores de MAME (:622-704),
    // factorizado en sus dos polos reales (Q < 0,5): paso alto en hp y paso bajo en lp (Hz); la ganancia en banda, la del
    // deslizador al máximo (50 kΩ / R2) y la de las resistencias de panorama sumadas a mono ((L + R) / 2) [C]. Cálculo:
    // User/Drum Machine/TR-707/tools/mixer_mono.py (cierra la laguna 7 del 727, esquinas por canal). Además, la etapa propia
    // de cada canal respecto a los multiplexados (DAC08, ±5,3 V a fondo de escala): el charles / silbato, divisor 220 Ω /
    // 10,22 kΩ y VCA de Q32 (0,0084 A/V · 4,7 kΩ), x 0,85; los platos, DAC R-2R de 6 bits (±2,5 V), divisor 470 Ω / 22,5 kΩ y
    // VCA (0,0043 A/V · 10 kΩ), x 0,42 [C de las constantes de MAME :568-591; sus V2I son estimaciones de MAME]. Normalizado
    // con el bombo del 707 = 1. El paso alto de 15,6 Hz del charles y el de 7 Hz de los platos quedan por debajo de su paso
    // banda (357 y 495 Hz) y no se aplican
    struct Mix { double hp, lp, gain; };
    static constexpr Mix mix707[10] {
        { 3.99, 2798.0, 1.0 },        // BD
        { 4.55, 179575.0, 0.7597 },   // SD
        { 3.13, 4449.0, 0.5755 },     // LT (panorama 22k / 47k)
        { 3.13, 4449.0, 0.5227 },     // MT (33k / 33k)
        { 3.13, 4449.0, 0.5755 },     // HT (47k / 22k)
        { 357.47, 31150.0, 0.5590 },  // HH (0,6576 x 0,85)
        { 229.55, 22706.0, 0.3835 },  // RIM / COW
        { 287.19, 25849.0, 0.4798 },  // HCP / TAMB
        { 495.06, 49483.0, 0.4342 },  // CRASH (1,0339 x 0,42)
        { 495.06, 49483.0, 0.3825 },  // RIDE (0,9107 x 0,42)
    };
    static constexpr Mix mix727[10] {
        { 3.62, 4106.0, 0.6652 },     // bongos
        { 2.57, 2981.0, 0.4722 },     // congas altas
        { 3.13, 4449.0, 0.5755 },     // conga baja
        { 6.15, 4029.0, 1.2844 },     // timbal alto (R2 22k; pan 22k "not sure" en MAME / 33k)
        { 0.43, 3827.0, 0.9014 },     // timbal bajo
        { 357.47, 31150.0, 0.5590 },  // silbatos (0,6576 x 0,85)
        { 229.55, 22706.0, 0.3835 },  // agogós
        { 1025.13, 23111.0, 0.3768 }, // cabasa / maracas
        { 495.06, 49483.0, 0.4342 },  // quijada (1,0339 x 0,42)
        { 3424.52, 71535.0, 0.5821 }, // Star Chime (1,3860 x 0,42)
    };

    // Nivel fijo del kit (no es del aparato): iguala su golpe con el de la TR-808, como Tr606::kitTrim. Medido con las ROM
    // reconstruidas (HARDWARE.md §9.8; su pico está normalizado a 0,98, el nivel absoluto de las originales no se conoce):
    // 2026-12-12, notas 60-74 a velocidad 90 frente a la 808 (36 38 41 42 46 49), máximo de la sonoridad K en 400 ms, media
    // en potencia: TR-808 -30,6 LUFS, TR-727 -34,1 LUFS -> +3,4 dB. Con ROM reales, a medir de nuevo
    static constexpr float kitTrim = 1.479f; // 10^(3,4 / 20)
    // TR-707 y 727 con ROM reales (mezclador por canal): mismo nivel con el bombo del 707 a fondo de escala [E]; a medir con
    // las ROM reales frente a la 808 (Tests/test_tr707.py lo mide con ROM sintéticas a fondo de escala)
    static constexpr float kitTrimMixer = 1.479f;
};

//==============================================================================
// PAiA 3750 Programmable Drum Set (1977). Fuentes: manual de montaje "3750A Low power" (PAiA, 1980; esquema de voces hoja D,
// disparo hoja F) transcrito en User/Drum Machine/PAiA-3750/MANUAL-NOTES.md (§1), y un vídeo de una unidad original (Thomas
// P. Heckmann, 2023; ref/yt-T2afPnOpv4U, golpes sueltos de 5,6 a 17,6 s, identificados por los fotogramas). Etiquetas: [C]
// calculado de los valores del esquema; [M] medido o ajustado al vídeo; [E] estimación.
// Siete sonidos con seis circuitos: WOOD BLOCK, CLAVE, TOM, CONGA y BASS son osciladores de doble T en la realimentación de
// un LM3900 (amplificador Norton), con un segundo lazo C 0,05 µF + R 1 MΩ desde el cursor de un trimmer de 50 kΩ que los
// amortigua (sin él, oscilan: el trimmer fija el sustain y, de paso, la afinación, que sube al acortar el golpe). ACCENT BASS
// es el mismo BASS con un pulso mayor. SNARE: ruido de una unión en avalancha, paso alto, IC2b con su punto de reposo movido
// por C29 (puerta por umbral) y paso banda de IC2a; el diodo D1 dispara además el TOM, el cuerpo de la caja.
// Modelo del oscilador (User/Drum Machine/PAiA-3750/tools/twint.py): amplificador ideal, estados = tensiones de los
// condensadores (VA de Cshunt, VB del punto medio de la T capacitiva, Vo de salida, VF del lazo de sustain), integración
// trapezoidal; salida recortada a la excursión del LM3900.
// La unidad del vídeo no tiene los valores de la 3750A: con ellos, ninguna posición del trimmer da a la vez su afinación y su
// caída (fit_scale.py). Se conserva la topología y cada voz lleva una escala de frecuencia [M] (todas sus C / escala),
// ajustada con el producto f·T60, que no depende de la escala (fija k) y la frecuencia medida (fija la escala). El trimmer
// queda en la posición de esa unidad por defecto
struct Paia3750
{
    // Pads del aparato en el orden de los osciladores; SNARE y ACCENT BASS al final
    enum Sound { woodBlock, clave, tom, conga, bass, snare, accentBass, numSounds };
    static constexpr int numOsc = 5;

    struct Osc
    {
        double r, cs, c, rsh;   // T resistiva (Ra = Rb, Cshunt) y capacitiva (Ca = Cb, Rshunt) [C, hoja D]
        double rt, ct;          // red de disparo R + C hacia la entrada + [C, hoja D]
        double step;            // escalón del colector del driver respecto a la alimentación lógica (pull-up / serie) [C, hoja F]
        double smoothTau;       // C32 / C33 en paralelo con el pull-up de WB y CLAVE (s) [C]
        double scale;           // escala de frecuencia de la unidad original [M]
        double drive;           // ganancia del disparo [M]: pico de la voz sin limitar ~1 V (BASS: 0,5 V, para el acento)
        double mix;             // nivel en la mezcla [M]: picos relativos del vídeo
        double sustain;         // trimmer por defecto (1 - k): la unidad del vídeo [M]
    };
    // f / T60 de la unidad del vídeo [M]: WB 651 Hz / 14 ms, CLAVE 1060 / 7,6, TOM 343 / 157, CONGA 236 / 35, BASS 114 / 542
    static constexpr Osc osc[numOsc] {
        { 2.2e6, 0.01e-6, 0.001e-6, 10.0e3, 1.0e6,   0.005e-6, 0.128, 44.0e-6, 0.411, 1.374, 0.554, 0.0 },    // WOOD BLOCK (IC1a)
        { 2.2e6, 500e-12, 500e-12,  33.0e3, 330.0e3, 0.005e-6, 0.128, 87.0e-6, 0.686, 0.319, 0.607, 0.2176 }, // CLAVE (IC1b)
        { 2.2e6, 0.01e-6, 0.001e-6, 39.0e3, 330.0e3, 0.005e-6, 0.128, 0.0,     1.252, 0.0847, 0.469, 0.886 }, // TOM (IC1c)
        { 2.2e6, 0.01e-6, 0.001e-6, 68.0e3, 330.0e3, 0.005e-6, 0.128, 0.0,     0.709, 0.439, 0.383, 0.6988 }, // CONGA (IC1d)
        { 2.2e6, 0.01e-6, 0.005e-6, 15.0e3, 220.0e3, 0.05e-6,  0.175, 0.0,     0.902, 0.1196, 0.385, 0.7662 }, // BASS (IC2c)
    };
    static constexpr double accentStep = 0.595;  // ACCENT BASS: R65 6,8 k frente a R66 47 k sobre R67 10 k: +10,6 dB [C]
    static constexpr double rf = 1.0e6, cf = 0.05e-6; // lazo de sustain (R6 / C5 y sus iguales) [C]
    static constexpr double vLogic = 5.3;        // alimentación de los colectores (p. 26) [C supuesto]
    static constexpr double pulse = 0.33e-3;     // ancho del disparo: C52 0,001 µF / R120 470 k, τ ln 2 [C]
    static constexpr double swing = 2.3;         // excursión de la salida del LM3900 a 6 V alrededor de 2,7 V de reposo [E]
    // SNARE (§1.5). Ruido tras el paso alto R44 / C26 (1447 Hz [C]) con σ = noiseSigma en la salida de IC2b (x100) [M]
    static constexpr double noiseHp = 1447.0, noiseSigma = 0.25;
    // IC2b: reposo = 0,5 + R45 / R50 · (V(C29) - 0,5), V(C29) = 6 V · R50 / (R47 + R48 + R50) [C]; satura en gateHigh [E]. El
    // disparo baja ese reposo gateDrop voltios y vuelve con τ = ((R47 + R48) ∥ R50) · C29 [C]. Con R48 al máximo el reposo
    // queda por debajo de la saturación y la puerta no cierra: el siseo continuo del manual (p. 16) [C]
    static constexpr double r47 = 68.0e3, r50 = 150.0e3, c29 = 2.2e-6, r45 = 220.0e3, gateHigh = 5.0, gateLow = 0.1;
    static constexpr double gateDrop = 1.4;      // caída del reposo tras el disparo (el manual: "descarga ligeramente") [M]
    static constexpr double bandF = 3183.0, bandQ = 5.0; // IC2a: paso banda de realimentación múltiple [C]
    static constexpr double noiseMix = 0.575;    // ruido en la mezcla [M]: -25 dB respecto al cuerpo (TOM), como el vídeo
    static constexpr double outHp = 31.8;        // C31 0,05 µF sobre una entrada de 100 kΩ [E: la carga no consta]
    // Nivel fijo del kit (no es del aparato): iguala su golpe con el de la TR-808, como Tr606::kitTrim. Medido (2026-12-13,
    // BASS SNARE TOM CONGA CLAVE WB frente a BD SD LT CH OH CY de la 808, velocidad 90, sonoridad K en 400 ms, media en
    // potencia; User/Drum Machine/PAiA-3750/tools/kit_level.py): TR-808 -30,6 LUFS, PAiA -34,6 LUFS -> +4,0 dB
    static constexpr float kitTrim = 1.585f;     // 10^(4,0 / 20)

    static double gateRest (double r48) { const auto v = 6.0 * r50 / (r47 + r48 + r50); return 0.5 + r45 / r50 * (v - 0.5); }
    static double gateTau (double r48) { const auto r = r47 + r48; return r * r50 / (r + r50) * c29; }
};

// TR-727 y TR-707: las cuatro ROM de sonido que aporta el usuario (IC34, IC35, IC19, IC22; 32 KiB cada una), cada modelo
// en su carpeta. 727: no hay CRC publicado (MAME NO_DUMP): se identifican por el nombre (número de pieza Roland, chip
// HN61256PC o posición en la placa, HARDWARE.md §9.2) y se rechazan las del 707. 707: sí hay volcado (MAME set tr707,
// RESEARCH.md §8): por su CRC32, con cualquier nombre (MAME las nombra con los números de pieza del 727, 15179694-97, y el
// chip del 707, c71-c74); si no casa (otro volcado), por el chip o la pieza del 707 (15179661-64) o, sin marcas del 727, por
// la posición. reconstructed: la carpeta trae RECONSTRUCTED.txt (ROM hechas desde grabaciones, tools/make_727_rom.py)
struct Tr727Roms
{
    static constexpr int size = 32768;
    std::array<std::array<unsigned char, size>, 4> data {};
    std::array<bool, 4> present {};
    bool reconstructed = false;

    static std::unique_ptr<Tr727Roms> load (const juce::File& folder, juce::String& report, bool is707 = false)
    {
        static constexpr const char* names727[4] { "IC34 (bongos, congas, timbale)", "IC35 (timbale, whistle, agogo, cabasa)",
                                                   "IC19 (quijada)", "IC22 (star chime)" };
        static constexpr const char* names707[4] { "IC34 (bass drums, snares, low and mid tom)",
                                                   "IC35 (hi tom, hi-hat, rim shot / cowbell, hand clap / tambourine)",
                                                   "IC19 (crash)", "IC22 (ride)" };
        // Por número de pieza, chip o posición (ic34, ic35, ic19, ic22)
        static const juce::StringArray chip727[4] { { "15179694", "pc79", "c79" }, { "15179695", "pc80", "c80" },
                                                    { "15179696", "pc81", "c81" }, { "15179697", "pc82", "c82" } };
        static const juce::StringArray chip707[4] { { "15179661", "pc71", "c71" }, { "15179662", "pc72", "c72" },
                                                    { "15179663", "pc73", "c73" }, { "15179664", "pc74", "c74" } };
        static const char* position[4] { "ic34", "ic35", "ic19", "ic22" };
        static constexpr juce::uint32 crc707[4] { 0xa196489bu, 0xb05302e5u, 0xb0bea07fu, 0x9411943au };
        const auto model = juce::String (is707 ? "TR-707" : "TR-727"), other = juce::String (is707 ? "TR-727" : "TR-707");
        const auto has = [] (const juce::String& name, const juce::StringArray* tags)
        {
            for (int i = 0; i < 4; ++i)
                for (const auto& t : tags[i])
                    if (name.containsIgnoreCase (t)) return i;
            return -1;
        };
        auto roms = std::make_unique<Tr727Roms>();
        auto rejected = false;
        if (folder.isDirectory())
        {
            roms->reconstructed = folder.getChildFile ("RECONSTRUCTED.txt").existsAsFile();
            for (const auto& f : folder.findChildFiles (juce::File::findFiles, false))
            {
                if (f.getSize() != size)
                    continue;
                juce::MemoryBlock mb;
                if (! f.loadFileAsData (mb) || mb.getSize() != (size_t) size)
                    continue;
                const auto* bytes = static_cast<const unsigned char*> (mb.getData());
                const auto crc = Tr909Roms::crc32 (bytes, (size_t) size);
                const auto byCrc = (int) (std::find (std::begin (crc707), std::end (crc707), crc) - std::begin (crc707));
                const auto name = f.getFileName();
                int k = -1;
                if (is707)
                {
                    if (byCrc < 4) k = byCrc;
                    else if (const auto c = has (name, chip707); c >= 0) k = c;
                    else if (has (name, chip727) >= 0) rejected = true; // una ROM del TR-727: no son los sonidos del 707
                    else
                        for (int i = 0; i < 4 && k < 0; ++i)
                            if (name.containsIgnoreCase (position[i])) k = i;
                }
                else if (byCrc < 4 || has (name, chip707) >= 0)
                    rejected = true; // una ROM del TR-707: no es la del 727
                else if (const auto c = has (name, chip727); c >= 0) k = c;
                else
                    for (int i = 0; i < 4 && k < 0; ++i)
                        if (name.containsIgnoreCase (position[i])) k = i;
                if (k < 0 || roms->present[(size_t) k])
                    continue;
                std::memcpy (roms->data[(size_t) k].data(), bytes, (size_t) size);
                roms->present[(size_t) k] = true;
            }
        }
        juce::StringArray found, missing;
        for (int k = 0; k < 4; ++k)
            (roms->present[(size_t) k] ? found : missing).add ((is707 ? names707 : names727)[k]);
        report = ! folder.isDirectory() ? model + " ROM folder not found: " + folder.getFullPathName()
               : found.isEmpty() ? "No " + model + " ROMs in " + folder.getFullPathName()
               : model + " ROMs: " + found.joinIntoString (", ") + (missing.isEmpty() ? juce::String() : "; missing " + missing.joinIntoString (", "));
        if (rejected)
            report << " (" << other << " ROMs ignored: they are not the " << model << " sounds)";
        if (found.isEmpty())
            return nullptr;
        return roms;
    }
};

// TR-909: fila de mandos de instrumento (Params::d909, mismo orden que los IDs de Params.h)
enum class Tr909Knob
{
    bdTune, bdLevel, bdAttack, bdDecay, sdTune, sdLevel, sdTone, sdSnappy, ltTune, ltLevel, ltDecay,
    mtTune, mtLevel, mtDecay, htTune, htLevel, htDecay, rsLevel, hcLevel,
    hhLevel, chDecay, ohDecay, crLevel, crTune, rdLevel, rdTune, count
};
static_assert ((size_t) Tr909Knob::count == std::tuple_size_v<decltype (Params::d909)>, "un puntero por mando del 909");

struct DrumKit
{
    // Aleatoriedad reproducible (Dsp/RandomClock.h): el procesador la resiembra en cada anclaje del transporte
    void reseed (juce::int64 seed)
    {
        random.setSeed (seed);
        samplesRendered = 0; // y las fases del metal de la 808: el mismo compás suena igual en cada bounce
    }

    // charge: TR-606 OH y CY, tensión del disparo que carga la envolvente (C45 en el OH) respecto a la del acento máximo:
    // 1/3 en un paso normal y ACCENT / 3 en uno acentuado (2 y 6 Vpp, SN spec). La envolvente pasa por un VCA con umbral
    // (Tr606::gate): con menos carga cruza antes el umbral y el golpe dura menos. Las constantes de OH y CY se ajustaron con
    // acento fuerte (WA ac3), es decir, con charge = 1
    // code / rot: TR-909, código del DAC de acento (puede ser fraccionario: pasos suaves 'o') y giro de los mandos de la voz
    // (BD: TUNE, DECAY, ATTACK; SD: TUNE, TONE, SNAPPY; toms: TUNE, DECAY; RS: LEVEL, por su paso bajo)
    struct Settings
    {
        double tune = 1.0, decay = 1.0; float tone = 0.5f, snappy = 0.5f; double charge = 1.0;
        double code = 10.0; std::array<double, 3> rot { 0.5, 0.5, 0.5 };
    };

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
        // TR-909, ROM: el buffer de escalones avanza de muestra en muestra (prepare (1): 1 + 32 coeficientes)
        romBlep.prepare (1);
        for (auto& blep : romBlepOf)
            blep.prepare (1);
        for (auto& c : romCh)
            c = {};
        romTail = 0;
        for (int k = 0; k < 64; ++k)
        {
            crEnv[(size_t) k] = std::pow ((63.0 - k) / 63.0, Tr909::crGamma);
            rdEnv[(size_t) k] = std::pow ((63.0 - k) / 63.0, Tr909::rdGamma);
        }
        // El paso bajo de 26,8 kHz solo cabe con fs >= 64 kHz; por debajo, su efecto en la banda audible es pequeño
        // (-0,40 dB a 20 kHz, -1,06 dB a 24 kHz [C]) y no se aplica
        romLpOn = sr >= 64000.0;
        for (int k = 0; k < 2; ++k)
        {
            romLp[(size_t) k] = {};
            romLp[(size_t) k].set (1, Tr909::lpF[k], Tr909::lpQ[k], sr);
        }
        romLpOf.fill (romLp);
        // TR-727 / TR-707: escalones de cada canal (BlepBuffer, como las ROM del 909) y filtros de salida
        blep727.prepare (1);
        for (auto& b : blepCh727)
            b.prepare (1);
        output727.set (sr);
        for (auto& stage : outputOf727)
            stage.set (sr);
        setMixer727();
        reset727();
        preparePaia();
    }

    void reset()
    {
        for (auto& v : voices)
            v.active = false;
        for (auto& v : ghosts)
            v.active = false;
        for (auto& c : romCh)
            c.active = false;
        resetRomStage();
        romTail = 0;
        for (auto& c : romCh)
            c.last = 0.0;
        reset727();
        resetPaia();
    }

    // TR-909: las ROM publicadas (DrumMachine::rom909, DataSlot); nullptr = sin ROM: charles y platos callan
    void setRoms909 (const Tr909Roms* r) noexcept { roms909 = r; }
    // TR-727 o TR-707 (is707): las cuatro ROM del modelo (DrumMachine::rom727 / rom707); nullptr = sin ROM: el kit calla. Al
    // cambiar de modelo o de ROM reales a reconstruidas (otro mezclador), los canales se vacían
    void setRoms727 (const Tr727Roms* r, bool is707 = false) noexcept
    {
        const auto mixer = r != nullptr && ! r->reconstructed;
        if (is707 != model707 || mixer != mixer727)
        {
            model707 = is707;
            mixer727 = mixer;
            setMixer727();
            reset727();
        }
        roms727 = r;
    }
    // TR-727 / TR-707: deslizadores de nivel (posición 0..1, en el orden de Params::d727Level / d707Level) y DAC Smooth; se
    // leen en cada bloque
    void set727 (const std::array<float, 10>& levels, bool smooth) noexcept
    {
        // Deslizador -> canal de Tr727::sounds: BG 0, HC 1, LC 2, HTB 3, LTB 4, AG 6, CS/MC 7, WHIS 5, QUIJADA 8, CHIME 9. En el
        // 707, igual: BD 0, SD 1, LT 2, MT 3, HT 4, RIM/COW 6, HCP/TAMB 7, HH 5, CRASH 8, RIDE 9
        static constexpr int channelOf[10] { 0, 1, 2, 3, 4, 6, 7, 5, 8, 9 };
        for (size_t i = 0; i < levels.size(); ++i)
            level727[(size_t) channelOf[i]] = levels[i];
        smooth727 = smooth;
    }

    // Choke: el charles cerrado corta el abierto (Q23 en la 808). En el TR-606 no lo corta en seco: Q25 descarga la
    // envolvente del OH por R137 (Tr606::ohChokeTau)
    void trigger (DrumVoice id, float velocity, const Settings& s)
    {
        if (id >= DrumVoice::CH909 && id <= DrumVoice::RD909)
        {
            romTrigger (id, velocity, s);
            return;
        }
        if (id >= DrumVoice::BGH727 && id <= DrumVoice::CHM727)
        {
            trigger727 ((int) id - (int) DrumVoice::BGH727, velocity);
            return;
        }
        if (id >= DrumVoice::WBPA && id <= DrumVoice::ABPA)
        {
            triggerPaia ((int) id - (int) DrumVoice::WBPA, velocity);
            return;
        }
        if (id >= DrumVoice::BDA707 && id <= DrumVoice::RD707)
        {
            trigger727 ((int) id - (int) DrumVoice::BDA707, velocity); // el modelo lo fija setRoms727 con el kit
            return;
        }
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
                    oh->releaseLevel = oh->settings.charge * std::exp (-oh->t / Tr606::ohTau);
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
        if (id == DrumVoice::CY808 || id == DrumVoice::OH808 || id == DrumVoice::CH808 || id == DrumVoice::CB808)
            joinMetal808 (id, v);
    }

    // Salidas separadas (renderSeparate en vez de render). Al cambiar, lo que suena se corta: los filtros y las colas
    // de las ROM son otros
    void setSeparate (bool shouldBeSeparate)
    {
        if (shouldBeSeparate == isSeparate)
            return;
        isSeparate = shouldBeSeparate;
        reset();
    }

    // Una muestra de cada salida (DrumOutputs.h). Su suma es la de render, salvo el redondeo: las etapas comunes de
    // cada aparato son lineales, y aquí hay una por salida
    void renderSeparate (DrumOutputs::Samples& outputs)
    {
        const auto add = [&outputs] (int output, float y)
        {
            outputs[(size_t) output].left += y;
            outputs[(size_t) output].right += y;
        };
        renderVoices ([&add] (size_t voice, float y) { add (DrumOutputs::analogOutputs[voice], y); });
        if (romTail > 0)
            romRenderSeparate (add);
        if (tail727 > 0)
            render727Separate (add);
        if (paiaTail > 0)
            renderPaiaSeparate (add);
    }

    float render()
    {
        float sum = 0.0f;
        renderVoices ([&sum] (size_t, float y) { sum += y; });
        if (romTail > 0)
            sum += romRender();
        if (tail727 > 0)
            sum += render727();
        if (paiaTail > 0)
            sum += renderPaia();
        return sum;
    }

private:
    // Las voces analógicas y sus fantasmas. add (voz, muestra)
    template <typename Add>
    void renderVoices (Add&& add)
    {
        ++samplesRendered;
        if (voices[(size_t) DrumVoice::CH606].active || voices[(size_t) DrumVoice::OH606].active
            || voices[(size_t) DrumVoice::CY606].active)
            metal606();
        for (size_t k = 0; k < voices.size(); ++k)
            if (voices[k].active)
                add (k, voices[k].velocity * renderVoice ((DrumVoice) k, voices[k]));
        for (size_t k = 0; k < ghosts.size(); ++k)
            if (auto& g = ghosts[k]; g.active)
            {
                add (k, g.velocity * g.fade * renderVoice ((DrumVoice) k, g));
                g.fade -= g.fadeStep;
                if (g.fade <= 0.0f)
                    g.active = false;
            }
    }

    // TR-909, voces de ROM. Tres canales como en la placa: charles (un contador y un VCA para CH y OH), crash y ride. Cada
    // muestra de la ROM es un escalón en su instante exacto (fracción de muestra) en un buffer de escalones de banda
    // limitada (BlepBuffer): la retención del DAC con su caída sinc y sus imágenes hasta la Nyquist del host, sin remuestreo
    // limpio (principio 1). Latencia de esas voces: 15,5 muestras (0,32 ms a 48 kHz) respecto a las analógicas
    struct RomChannel
    {
        bool active = false;
        int rom = 0, start = 0, end = 0, n = 0; // ROM, rango de direcciones y muestras leídas desde el disparo
        int env = 0;                            // 0 charles (exponencial), 1 crash, 2 ride (por la dirección)
        double next = 0.0, period = 1.0;        // instante de la próxima muestra (en muestras del host) y su separación
        double rate = 1.0, tau = 0.1, gain = 0.0, last = 0.0;
    };

    void romTrigger (DrumVoice id, float level, const Settings& s)
    {
        const auto k = (int) id - (int) DrumVoice::CH909; // 0 CH, 1 OH, 2 crash, 3 ride
        auto& c = romCh[(size_t) (k < 2 ? 0 : k - 1)];
        if (roms909 == nullptr || ! roms909->present[(size_t) (k < 2 ? Tr909Roms::hihat : k == 2 ? Tr909Roms::crash : Tr909Roms::ride)])
            return; // sin su ROM, la voz calla
        c.active = true;
        c.n = 0;
        c.next = 0.0;
        c.rom = k < 2 ? Tr909Roms::hihat : k == 2 ? Tr909Roms::crash : Tr909Roms::ride;
        c.env = k < 2 ? 0 : k - 1;
        c.start = k == 0 ? Tr909::chStart : k == 1 ? Tr909::ohStart : 0;
        c.end = k == 0 ? Tr909::chEnd : k == 1 ? Tr909::ohEnd : Tr909Roms::size;
        // rot: CH / OH {CH DECAY, OH DECAY}; crash / ride {TUNE}
        c.rate = k < 2 ? Tr909::hhRate : Tr909::cymRate (s.rot[0]);
        c.period = sampleRate / c.rate;
        c.tau = k == 0 ? Tr909::tauCh (s.rot[0], s.rot[1]) : Tr909::tauOh (s.rot[1]);
        c.gain = level * Tr909::romGain[k] * std::pow (10.0, Tr909::romDbPerCode[k] * (s.code - 47.0) / 20.0);
        romTail = BlepBuffer::kTaps + 2;
    }

    // Lee las ROM una muestra: deja los escalones en su buffer. Devuelve si suena algún canal
    bool advanceRom()
    {
        auto any = false;
        for (size_t channel = 0; channel < romCh.size(); ++channel)
        {
            auto& c = romCh[channel];
            auto& blep = isSeparate ? romBlepOf[channel] : romBlep;
            if (! c.active)
                continue;
            if (roms909 == nullptr || ! roms909->present[(size_t) c.rom])
            {
                // ROM retiradas o cambiadas mientras sonaba (Rescan, otra carpeta): la voz calla en ese instante
                blep.addDelta (0.0, -c.last);
                c.last = 0.0;
                c.active = false;
                continue;
            }
            any = true;
            const auto& rom = roms909->data[(size_t) c.rom];
            while (c.next < 1.0)
            {
                const auto addr = c.start + c.n;
                double value = 0.0;
                if (addr >= c.end)
                    c.active = false; // el contador para: corte en seco
                else
                {
                    const auto sample = ((double) (rom[(size_t) addr] >> 2) - 32.0) / 32.0;
                    double env;
                    if (c.env == 0)
                    {
                        const auto t = c.n / c.rate;
                        env = t < Tr909::hhHold ? 1.0 : std::exp (-(t - Tr909::hhHold) / c.tau);
                    }
                    else
                        env = (c.env == 1 ? crEnv : rdEnv)[(size_t) std::min (63, c.n >> 9)];
                    value = c.gain * env * sample;
                }
                if (value != c.last)
                {
                    blep.addDelta (c.next, value - c.last);
                    c.last = value;
                }
                if (! c.active)
                    break;
                ++c.n;
                c.next += c.period;
            }
            c.next -= 1.0;
        }
        return any;
    }

    // Sin canales sonando, cuenta la cola del núcleo de los escalones
    void countRomTail (bool isAnyPlaying)
    {
        if (isAnyPlaying)
            romTail = BlepBuffer::kTaps + 2;
        else if (--romTail == 0)
            resetRomStage(); // terminada: sin residuo de coma flotante en el integrador
    }

    void resetRomStage()
    {
        romBlep.reset();
        for (auto& blep : romBlepOf)
            blep.reset();
        for (auto& filter : romLp)
            filter.clear();
        for (auto& filters : romLpOf)
            for (auto& filter : filters)
                filter.clear();
    }

    // Paso bajo de salida de las ROM y nivel, como renderVoice
    float romOutput (std::array<Biquad, 2>& filters, float held) const
    {
        auto y = (double) held;
        if (romLpOn)
            y = filters[1].process (filters[0].process (y));
        return 0.5f * (float) y;
    }

    float romRender()
    {
        const auto any = advanceRom();
        float out = 0.0f;
        romBlep.read (1, &out);
        countRomTail (any);
        return romOutput (romLp, out);
    }

    template <typename Add>
    void romRenderSeparate (Add&& add)
    {
        const auto any = advanceRom();
        std::array<float, 3> held {};
        for (size_t channel = 0; channel < held.size(); ++channel)
            romBlepOf[channel].read (1, &held[channel]);
        countRomTail (any);
        for (size_t channel = 0; channel < held.size(); ++channel)
            add (DrumOutputs::romOutputs909[channel], romOutput (romLpOf[channel], held[channel]));
    }

    // TR-727 / TR-707: sonido k (orden de los pads, Tr727::sounds / sounds707) con nivel level. Sin su ROM, calla
    void trigger727 (int k, float level)
    {
        const auto& snd = Tr727::sound (model707, k);
        if (roms727 == nullptr || ! roms727->present[(size_t) snd.rom])
            return;
        auto& c = ch727[(size_t) snd.channel]; // el otro sonido de la pareja se corta: mismo contador
        c.active = true;
        c.sound = juce::jlimit (0, 14, k);
        c.n = 0;
        c.next = 0.0;
        c.period = sampleRate / snd.rate;
        c.gain = level;
        tail727 = tailSamples727();
    }

    // Silbato corto: atenuación respecto al largo (dB) en 0 / 50 / 100 / 130 / 160 ms, medida en una unidad real (HARDWARE.md
    // §9.6: corto 0 / -3 / -15 / -37 / -61 dB, largo 0 / 0 / -3 / -8 / -13 dB) [M]; después, silencio
    static double shortWhistle (double t)
    {
        static constexpr double ms[5] { 0.0, 50.0, 100.0, 130.0, 160.0 }, db[5] { 0.0, -3.0, -12.0, -29.0, -48.0 };
        const auto x = t * 1000.0;
        if (x >= ms[4]) return 0.0;
        int i = 0;
        while (x > ms[i + 1]) ++i;
        return juce::Decibels::decibelsToGain (db[i] + (x - ms[i]) / (ms[i + 1] - ms[i]) * (db[i + 1] - db[i]));
    }

    // Charles cerrado del TR-707: atenuación respecto al abierto (dB), mismos datos de ROM, así que el cociente de las dos
    // envolventes es su VCA. Medido en una grabación de la prueba de sonidos (User/Drum Machine/TR-707/ref/yt-0eRhSRHFkMA,
    // 0-130 ms, hasta el suelo de -44 dB) y en las muestras de hyperreal (iguales ±0,8 dB hasta 50 ms; después recortadas)
    // [M]; de 130 a 180 ms, la pendiente final (-0,3 dB/ms) prolongada [E]; después, silencio. Cae mucho antes que el silbato
    // corto del 727 (-11 frente a -3 dB a 50 ms): RESEARCH.md §3, hueco 2
    static double closedHat707 (double t)
    {
        static constexpr double ms[15] { 0.0, 10.0, 20.0, 30.0, 40.0, 50.0, 60.0, 70.0, 80.0, 90.0, 100.0, 110.0, 120.0, 130.0, 180.0 };
        static constexpr double db[15] { 0.0, -1.3, -3.2, -5.3, -8.2, -11.3, -15.1, -19.6, -24.5, -30.0, -34.8, -38.3, -41.6, -44.4, -60.0 };
        const auto x = t * 1000.0;
        if (x >= ms[14]) return 0.0;
        int i = 0;
        while (x > ms[i + 1]) ++i;
        return juce::Decibels::decibelsToGain (db[i] + (x - ms[i]) / (ms[i + 1] - ms[i]) * (db[i + 1] - db[i]));
    }

    // Lee las ROM una muestra: deja los escalones (o las rectas, con Smooth) de cada canal. Devuelve si suena alguno
    bool advance727()
    {
        auto any = false;
        for (size_t chIndex = 0; chIndex < ch727.size(); ++chIndex)
        {
            auto& c = ch727[chIndex];
            if (! c.active)
                continue;
            // Con el mezclador por canal o las salidas separadas, cada canal tiene sus escalones. Si no, una sola suma
            auto& blep = mixer727 || isSeparate ? blepCh727[chIndex] : blep727;
            const auto& snd = Tr727::sound (model707, c.sound);
            if (roms727 == nullptr || ! roms727->present[(size_t) snd.rom])
            {
                blep.addDelta (0.0, -c.last); // ROM retiradas mientras sonaba: calla en ese instante
                c.last = 0.0;
                c.active = false;
                continue;
            }
            any = true;
            const auto& rom = roms727->data[(size_t) snd.rom];
            const auto six = snd.rom >= 2; // quijada y Star Chime: DAC de 6 bits
            while (c.next < 1.0)
            {
                double value = 0.0;
                if (c.n >= snd.length)
                    c.active = false; // fin de la región: el contador para. La continua del último byte la quita el paso
                                      // banda del canal; aquí el nivel vuelve a 0 (escalón del tamaño de la cola) [E]
                else
                {
                    const auto addr = snd.base + (snd.variation >= 0 ? (c.n << 1) | snd.variation : c.n);
                    const auto b = rom[(size_t) addr];
                    const auto sample = six ? ((double) (b >> 2) - 31.5) / 31.5 : (127.5 - (double) b) / 127.5;
                    const auto t = c.n / snd.rate;
                    auto env = std::exp (-t / snd.tau);
                    if (! six) env = Tr727::residual + (1.0 - Tr727::residual) * env;
                    if (c.sound == 11) env *= std::exp (-t / Tr727::whistleLongTau) * (model707 ? closedHat707 (t) : shortWhistle (t));
                    else if (c.sound == 12) env *= std::exp (-t / Tr727::whistleLongTau);
                    value = c.gain * level727[(size_t) snd.channel] * env * sample;
                }
                c.prev = c.cur;
                c.cur = value;
                if (! smooth727 && value != c.last)
                {
                    blep.addDelta (c.next, value - c.last);
                    c.last = value;
                }
                if (! c.active)
                    break;
                ++c.n;
                c.next += c.period;
            }
            // Smooth: recta entre la muestra anterior y la actual, con una muestra de ROM de retraso (40 µs a 25 kHz; 80 µs
            // en los timbales). Al acabar la región, la salida del canal pasa a 0 (su cola ya está por debajo de -40 dB)
            if (smooth727)
                smoothCh727[chIndex] += c.prev + (c.cur - c.prev) * juce::jlimit (0.0, 1.0, (1.0 - (c.next - c.period)) / c.period);
            c.next -= 1.0;
        }
        return any;
    }

    // Un canal suelto en esta muestra. Con ROM reales, por su paso banda y su ganancia (Tr727::mix727 / mix707)
    double channelSample727 (size_t channel)
    {
        float held = 0.0f;
        blepCh727[channel].read (1, &held);
        auto x = smooth727 ? smoothCh727[channel] : (double) held;
        smoothCh727[channel] = 0.0;
        if (! mixer727)
            return x;
        const auto& mix = model707 ? Tr727::mix707 : Tr727::mix727;
        x = hpCh727[channel].process (x);
        if (lpOnCh727[channel])
            x = lpCh727[channel].process (x);
        return mix[channel].gain * x;
    }

    // Cuenta la cola. Devuelve false al acabar, con todo ya en reposo
    bool isTailAlive727 (bool isAnyPlaying)
    {
        if (isAnyPlaying)
            tail727 = tailSamples727();
        else if (--tail727 <= 0)
        {
            reset727();
            return false;
        }
        return true;
    }

    // Etapa de salida: dos pasos bajos y, sin mezclador, el paso alto
    struct Output727
    {
        OnePoleLp first;
        OnePoleLp second;
        OnePoleHp dc;

        void set (double sampleRateToUse)
        {
            first.set (Tr727::chLp, sampleRateToUse);
            second.set (Tr727::outLp, sampleRateToUse);
            dc.set (Tr727::dcHp, sampleRateToUse);
        }

        void reset()
        {
            first.x1 = 0.0;
            first.y1 = 0.0;
            second.x1 = 0.0;
            second.y1 = 0.0;
            dc.x1 = 0.0;
            dc.y1 = 0.0;
        }
    };

    float outputSample727 (Output727& stage, double x) const
    {
        auto y = stage.second.process (stage.first.process (x));
        if (! mixer727)
            y = stage.dc.process (y);
        return 0.5f * (mixer727 ? Tr727::kitTrimMixer : Tr727::kitTrim) * (float) y; // como renderVoice
    }

    template <typename Add>
    void render727Separate (Add&& add)
    {
        const auto any = advance727();
        std::array<double, 10> samples {};
        for (size_t channel = 0; channel < samples.size(); ++channel)
            samples[channel] = channelSample727 (channel);
        if (! isTailAlive727 (any))
            return;
        for (size_t channel = 0; channel < samples.size(); ++channel)
            add (DrumOutputs::outputs727[channel], outputSample727 (outputOf727[channel], samples[channel]));
    }

    float render727()
    {
        const auto any = advance727();
        double out = 0.0;
        if (mixer727)
        {
            for (size_t channel = 0; channel < ch727.size(); ++channel)
                out += channelSample727 (channel);
        }
        else
        {
            float held = 0.0f;
            blep727.read (1, &held);
            out = held;
            if (smooth727) // Smooth: la suma de las rectas de cada canal
            {
                out = 0.0;
                for (auto& v : smoothCh727)
                {
                    out += v;
                    v = 0.0;
                }
            }
        }
        if (! isTailAlive727 (any))
            return 0.0f;
        return outputSample727 (output727, out);
    }

    // Cola tras el último escalón: el núcleo del BlepBuffer y el tiempo para que el paso alto llegue a 0 (sin mezclador, el
    // de 20 Hz, τ 8 ms: 50 ms; con él, el más bajo, 0,43 Hz en el timbal bajo del 727, τ 370 ms: 2 s, -94 dB [C])
    int tailSamples727() const { return BlepBuffer::kTaps + 2 + (int) ((mixer727 ? 2.0 : 0.05) * sampleRate); }

public:
    // PAiA 3750: trimmers de sustain de WB, CLAVE, TOM, CONGA y BASS (giro 0..1 hacia la flecha: más sustain) y el del ruido
    // del SNARE (R48, 0..1 de 50 kΩ). Se leen en cada bloque; un oscilador que ya suena sigue con su nuevo k, como en el
    // circuito
    void setPaia (const std::array<float, 6>& trim) noexcept
    {
        for (int i = 0; i < Paia3750::numOsc; ++i)
            if (trim[(size_t) i] != paiaTrim[(size_t) i])
            {
                paiaTrim[(size_t) i] = trim[(size_t) i];
                setupPaiaOsc (i);
            }
        paiaR48 = 50.0e3 * juce::jlimit (0.0, 1.0, (double) trim[5]);
    }

private:
    // Oscilador de doble T (Paia3750): x' = A x + B i, trapezoidal: x[n+1] = P x[n] + Q (i[n] + i[n+1])
    struct PaiaOsc
    {
        std::array<double, 16> p {};
        std::array<double, 4> q {}, x {};
        double vc = 0.0, vcol = 0.0, uPrev = 0.0; // red de disparo: C serie, colector (con su suavizado) y corriente anterior
        double target = 0.0;                      // escalón del colector mientras dura el pulso (V)
        int pulseLeft = 0, quiet = 0;
        bool active = false;
    };

    void setupPaiaOsc (int i)
    {
        const auto& o = Paia3750::osc[(size_t) i];
        const auto k = 1.0 - juce::jlimit (0.0, 1.0, (double) paiaTrim[(size_t) i]);
        // Matrices de estado (twint.py), con todas las C divididas por la escala de la unidad original
        const auto cs = o.cs / o.scale, c = o.c / o.scale, cfb = Paia3750::cf / o.scale;
        double a[4][4] {}, b[4] {};
        a[0][0] = -2.0 / o.r / cs;              a[0][2] = 1.0 / o.r / cs;
        a[1][0] = -1.0 / o.r / c;               a[1][2] = -k / Paia3750::rf / c;     a[1][3] = 1.0 / Paia3750::rf / c; b[1] = -1.0 / c;
        for (int j = 0; j < 4; ++j) a[2][j] = 2.0 * a[1][j];                         // Ca = Cb: (Ca + Cb) / Cb = 2
        a[2][1] += 1.0 / o.rsh / c;             b[2] = 2.0 * b[1];
        a[3][2] = k / (Paia3750::rf * cfb);     a[3][3] = -1.0 / (Paia3750::rf * cfb);
        const auto h = 1.0 / sampleRate;
        double m[4][8] {}; // [I - A h/2 | I], invertida por Gauss-Jordan
        for (int r = 0; r < 4; ++r)
        {
            for (int j = 0; j < 4; ++j) m[r][j] = (r == j ? 1.0 : 0.0) - a[r][j] * h * 0.5;
            m[r][4 + r] = 1.0;
        }
        for (int col = 0; col < 4; ++col)
        {
            int piv = col;
            for (int r = col + 1; r < 4; ++r)
                if (std::abs (m[r][col]) > std::abs (m[piv][col])) piv = r;
            for (int j = 0; j < 8; ++j) std::swap (m[col][j], m[piv][j]);
            const auto d = m[col][col];
            for (int j = 0; j < 8; ++j) m[col][j] /= d;
            for (int r = 0; r < 4; ++r)
                if (r != col)
                {
                    const auto f = m[r][col];
                    for (int j = 0; j < 8; ++j) m[r][j] -= f * m[col][j];
                }
        }
        auto& s = paiaOsc[(size_t) i];
        for (int r = 0; r < 4; ++r)
        {
            double qr = 0.0;
            for (int j = 0; j < 4; ++j)
            {
                double pr = 0.0;
                for (int l = 0; l < 4; ++l) pr += m[r][4 + l] * ((l == j ? 1.0 : 0.0) + a[l][j] * h * 0.5);
                s.p[(size_t) (r * 4 + j)] = pr;
                qr += m[r][4 + j] * b[j] * h * 0.5;
            }
            s.q[(size_t) r] = qr;
        }
    }

    // Disparo de un pad (Paia3750::Sound). level: 1 = el aparato (no tiene velocidad); la opción Velocity lo escala
    void triggerPaia (int sound, float level)
    {
        const auto fire = [this, level] (int i, double step)
        {
            auto& s = paiaOsc[(size_t) i];
            // Con el pulso aún activo (BASS y ACCENT BASS en el mismo evento) manda el escalón mayor (R65 ∥ R66: 0,63 [C])
            const auto t = -step * Paia3750::vLogic * Paia3750::osc[(size_t) i].drive * level;
            s.target = s.pulseLeft > 0 ? std::min (s.target, t) : t;
            s.pulseLeft = juce::jmax (1, (int) std::lround (Paia3750::pulse * sampleRate));
            s.active = true;
            s.quiet = 0;
        };
        switch (sound)
        {
            case Paia3750::bass:       fire (Paia3750::bass, Paia3750::osc[Paia3750::bass].step); break;
            case Paia3750::accentBass: fire (Paia3750::bass, Paia3750::accentStep); break;
            case Paia3750::snare: // D1: el pulso del SNARE dispara también el TOM; el ruido, a la vez
                fire (Paia3750::tom, Paia3750::osc[Paia3750::tom].step);
                paiaGateT = 0.0;
                paiaGateOn = true;
                paiaNoiseLevel = level;
                break;
            default:
                if (sound >= 0 && sound < Paia3750::numOsc)
                    fire (sound, Paia3750::osc[(size_t) sound].step);
                break;
        }
        paiaTail = (int) (0.5 * sampleRate);
    }

    using PaiaParts = std::array<double, DrumOutputs::numPaiaParts>;

    // Avanza los osciladores y el ruido una muestra. parts: los cinco osciladores y el ruido de la caja, ya con su
    // nivel en el bus. Devuelve si suena algo
    bool advancePaia (PaiaParts& parts)
    {
        const auto h = 1.0 / sampleRate;
        auto any = false;
        for (int i = 0; i < Paia3750::numOsc; ++i)
        {
            auto& s = paiaOsc[(size_t) i];
            if (! s.active)
                continue;
            any = true;
            const auto& o = Paia3750::osc[(size_t) i];
            const auto drop = s.pulseLeft > 0 ? s.target : 0.0;
            if (s.pulseLeft > 0) --s.pulseLeft;
            s.vcol = o.smoothTau > 0.0 ? s.vcol + (drop - s.vcol) * (1.0 - std::exp (-h / o.smoothTau)) : drop;
            const auto i0 = (s.vcol - s.vc) / o.rt;            // corriente por la red de disparo
            s.vc += i0 * h / (o.ct / o.scale);
            const auto u = -i0;                                 // espejo de corriente: entra restando en la inversora
            std::array<double, 4> nx {};
            for (int r = 0; r < 4; ++r)
            {
                double acc = s.q[(size_t) r] * (s.uPrev + u);
                for (int j = 0; j < 4; ++j) acc += s.p[(size_t) (r * 4 + j)] * s.x[(size_t) j];
                nx[(size_t) r] = acc;
            }
            // Saturación de la salida del LM3900: recorte duro en su excursión (como sim.py). Un tanh por muestra sobre el
            // estado no vale: comprime un poco en cada paso y amortigua el oscilador a cualquier nivel (TOM: T60 de 157 a 117 ms)
            nx[2] = juce::jlimit (-Paia3750::swing, Paia3750::swing, nx[2]);
            s.x = nx;
            s.uPrev = u;
            parts[(size_t) i] = o.mix * s.x[2];
            // Silencio: sin pulso, la salida y la red de disparo por debajo de 1 µV durante 50 ms. Un trimmer pasado del
            // umbral oscila sin fin, como el aparato (p. 16)
            if (s.pulseLeft == 0 && std::abs (s.x[2]) + std::abs (s.vcol - s.vc) * 1.0e-3 < 1.0e-6)
            {
                if (++s.quiet > (int) (0.05 * sampleRate)) s = PaiaOsc { s.p, s.q };
            }
            else
                s.quiet = 0;
        }
        if (paiaGateOn) // SNARE: ruido -> paso alto -> IC2b con el reposo que se recupera -> paso banda (§1.5)
        {
            any = true;
            const auto rest = Paia3750::gateRest (paiaR48);
            const auto vq = rest - Paia3750::gateDrop * std::exp (-paiaGateT / Paia3750::gateTau (paiaR48));
            const auto n = paiaNoiseHp.process (paiaGauss()) * paiaNoiseNorm;
            const auto y = juce::jlimit (Paia3750::gateLow, Paia3750::gateHigh, vq - Paia3750::noiseSigma * n) - Paia3750::gateHigh;
            parts.back() = Paia3750::noiseMix * paiaNoiseLevel * paiaBand.process (y);
            paiaGateT += h;
            // Cerrada: 8 τ después (el reposo a 3e-4 V del final). Con R48 alto el reposo no llega a saturar: siseo continuo
            if (paiaGateT > 8.0 * Paia3750::gateTau (paiaR48) && rest > Paia3750::gateHigh)
                paiaGateOn = false;
        }
        return any;
    }

    // Cuenta la cola. Devuelve false al acabar, con todo ya en reposo
    bool isPaiaTailAlive (bool isAnyPlaying)
    {
        if (isAnyPlaying)
            paiaTail = (int) (0.5 * sampleRate);
        else if (--paiaTail <= 0)
        {
            resetPaia();
            return false;
        }
        return true;
    }

    float renderPaia()
    {
        PaiaParts parts {};
        if (! isPaiaTailAlive (advancePaia (parts)))
            return 0.0f;
        double bus = 0.0;
        for (const auto part : parts)
            bus += part;
        return Paia3750::kitTrim * (float) paiaOutHp.process (bus); // IC2d (x -1, sin efecto en mono) y C31
    }

    template <typename Add>
    void renderPaiaSeparate (Add&& add)
    {
        PaiaParts parts {};
        if (! isPaiaTailAlive (advancePaia (parts)))
            return;
        for (size_t part = 0; part < parts.size(); ++part)
            add (DrumOutputs::paiaOutputs[part], Paia3750::kitTrim * (float) paiaOutHpOf[part].process (parts[part]));
    }

    // Ruido blanco gaussiano (Box-Muller) del generador sembrado del kit (reseed)
    double paiaGauss()
    {
        const auto u1 = juce::jmax (1.0e-12, random.nextDouble()), u2 = random.nextDouble();
        return std::sqrt (-2.0 * std::log (u1)) * std::cos (juce::MathConstants<double>::twoPi * u2);
    }

    void resetPaia()
    {
        for (auto& s : paiaOsc)
            s = PaiaOsc { s.p, s.q };
        paiaGateOn = false;
        paiaTail = 0;
        paiaNoiseHp.x1 = paiaNoiseHp.y1 = 0.0;
        paiaBand.clear();
        paiaOutHp.x1 = paiaOutHp.y1 = 0.0;
        for (auto& filter : paiaOutHpOf)
        {
            filter.x1 = 0.0;
            filter.y1 = 0.0;
        }
    }

    void preparePaia()
    {
        for (int i = 0; i < Paia3750::numOsc; ++i)
            setupPaiaOsc (i);
        paiaNoiseHp.set (Paia3750::noiseHp, sampleRate);
        // σ del ruido tras el paso alto (bilineal, un polo) a esta fs: la del ruido blanco por la ganancia de potencia del
        // filtro, b0² · 2 / (1 - a1) [C]; así σ en IC2b no depende de la fs
        paiaNoiseNorm = 1.0 / std::sqrt (paiaNoiseHp.b0 * paiaNoiseHp.b0 * 2.0 / (1.0 - paiaNoiseHp.a1));
        paiaBand.set (0, Paia3750::bandF, Paia3750::bandQ, sampleRate);
        paiaOutHp.set (Paia3750::outHp, sampleRate);
        for (auto& filter : paiaOutHpOf)
            filter.set (Paia3750::outHp, sampleRate);
        resetPaia();
    }

    // Filtros de cada canal del modelo (Tr727::mix): el paso bajo, solo si cae por debajo de 0,45 fs (el de la caja del 707
    // está en 180 kHz: por encima de la banda, no se aplica)
    void setMixer727()
    {
        const auto& mix = model707 ? Tr727::mix707 : Tr727::mix727;
        for (size_t k = 0; k < hpCh727.size(); ++k)
        {
            hpCh727[k].set (mix[k].hp, sampleRate);
            lpOnCh727[k] = mix[k].lp < 0.45 * sampleRate;
            lpCh727[k].set (mix[k].lp, sampleRate);
        }
    }

    void reset727()
    {
        for (auto& c : ch727)
            c = {};
        blep727.reset();
        for (auto& b : blepCh727)
            b.reset();
        smoothCh727.fill (0.0);
        for (size_t k = 0; k < hpCh727.size(); ++k)
            hpCh727[k].x1 = hpCh727[k].y1 = lpCh727[k].x1 = lpCh727[k].y1 = 0.0;
        tail727 = 0;
        output727.reset();
        for (auto& stage : outputOf727)
            stage.reset();
    }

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
        // TR-909: tensiones de los integradores de los toms (VCO1, VCO3, VCO2) y su sentido; filtros de un polo y la tensión
        // de envolvente inicial ya calculada (trigger)
        std::array<double, 3> vco {}, dir {};
        OnePoleHp hp2, hp3;
        OnePoleLp lp1;
        double v0 = 0.0;
    };
    static constexpr double ghostFadeS = 0.008; // rampa del fantasma: 8 ms (medio ciclo del BD de 58 Hz: sin escalón)

    // Mini Pops 7: el güiro y la quijada son trenes de pulsos filtrados. Velocidades y duraciones estimadas [E]
    struct PulseTrain
    {
        double startRate; // pulsos por segundo al empezar
        double slowdown;  // parte de esa velocidad que ha perdido al acabar
        double seconds;   // duración con Decay al centro

        double rateAt (double time, double length, double tune) const
        {
            return startRate * (1.0 - slowdown * time / length) * tune;
        }

        // Instante en que el contador completa su primer periodo: la integral de rateAt vale 1. El disparo empieza ahí.
        // Contando desde cero, el primer pulso salía 41 ms (quijada) y 15 ms (güiro) después de la tecla. Con Tune y
        // Decay al mínimo caería tras el final del tren: se adelanta, para que suene al menos ese pulso
        double firstPulse (double length, double tune) const
        {
            const auto rate = startRate * tune;
            const auto braking = 2.0 * slowdown / (length * rate);
            const auto time = 2.0 / (rate * (1.0 + std::sqrt (std::max (0.0, 1.0 - braking))));
            return std::min (time, 0.9 * length);
        }
    };
    static constexpr PulseTrain guiroTrain { 65.0, 0.0, 0.15 };
    static constexpr PulseTrain quijadaTrain { 25.0, 0.5, 0.4 };

    static void startAtFirstPulse (Voice& v, const PulseTrain& train)
    {
        v.t = train.firstPulse (train.seconds * v.settings.decay, v.settings.tune);
        v.phase[0] = 1.0;
    }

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

    // Metal de la 808: seis osciladores (afinación de fábrica; Tune los desplaza juntos). En la placa no se paran
    // nunca: lo que se abre y se cierra es el VCA de cada sonido, y el cencerro usa los dos últimos (notas de
    // servicio: "six Schumitt triggers including two for CB generator"). Por eso dos golpes seguidos no son idénticos
    static constexpr std::array<double, 6> metalHz808 { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 };

    // Un golpe entra con la fase que llevan los osciladores en ese momento. Se calcula desde el tiempo transcurrido
    // en vez de tenerlos girando: no cuesta CPU con el kit en silencio
    void joinMetal808 (DrumVoice id, Voice& v) const
    {
        const auto seconds = (double) samplesRendered / sampleRate;
        const auto isBell = id == DrumVoice::CB808;
        const size_t first = isBell ? 4 : 0;
        const size_t count = isBell ? 2 : metalHz808.size();
        for (size_t k = 0; k < count; ++k)
        {
            const auto cycles = metalHz808[first + k] * v.settings.tune * seconds;
            v.phase[k] = cycles - std::floor (cycles);
        }
    }

    double metal808 (Voice& v)
    {
        double s = 0.0;
        for (int k = 0; k < 6; ++k)
            s += squareOsc (v, k, metalHz808[(size_t) k] * v.settings.tune);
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
            case DrumVoice::GUMP:
                f[0].set (0, 4100.0, 3.0, sr);
                startAtFirstPulse (v, guiroTrain);
                break;
            case DrumVoice::QUMP:
                f[0].set (0, 2700.0, 4.0, sr);
                startAtFirstPulse (v, quijadaTrain);
                break;
            // TR-909 (constantes en Tr909). v0: tensión inicial de la envolvente principal según el código de acento
            case DrumVoice::BD909:
            {
                v.dc.set (20.0, sr); v.hp2.set (241.0, sr); f[0].set (1, 5300.0, 3.4, sr); v.lp1.set (339.0, sr);
                v.phase[0] = 0.25;
                // C8 con el codo de D8: +0,82 V por voltio de ac por encima de 3,2 V (Lemus bd.md §3) [L]
                const auto c8 = [] (double a) { return a < 3.2 ? a - 0.43 : 2.77 + 0.82 * (a - 3.2); };
                v.v0 = Tr909::comp (c8 (Tr909::ac (v.settings.code)), c8 (Tr909::ac (21.0)), Tr909::bdKappa);
                break;
            }
            case DrumVoice::SD909:
                v.dc.set (20.0, sr); f[0].set (1, 8500.0, 1.94, sr); v.hp2.set (1500.0, sr); f[1].set (2, 4000.0, 1.31, sr);
                v.phase[0] = v.phase[1] = 0.25;
                v.v0 = Tr909::comp (Tr909::ac (v.settings.code), Tr909::ac (21.0), Tr909::sdKappa); // ac comprimido
                break;
            case DrumVoice::LT909:
            case DrumVoice::MT909:
            case DrumVoice::HT909:
            {
                v.dc.set (20.0, sr); v.lp1.set (1500.0, sr); f[0].set (2, 722.0, 2.35, sr);
                v.vco = { -0.7, -0.7, -0.7 }; // tras el disparo cada VCO baja de -0,7 V a -7 V (Lemus toms.md §2.3)
                v.dir = { -1.0, -1.0, -1.0 };
                // Búfer de acento de los toms: 3,173·V_dac + 0,682 V; G - 0,6 V tras el diodo de la envolvente [L]
                const auto g = [] (double c) { return 3.173 * (5.0 * c / 63.0) + 0.682 - 0.6; };
                v.v0 = Tr909::comp (std::max (0.0, g (v.settings.code)), g (21.0), Tr909::tomKappa);
                break;
            }
            case DrumVoice::RS909:
                for (int k = 0; k < 3; ++k)
                    f[(size_t) k].set (0, Tr909::rsF[k], Tr909::rsQ[k], sr);
                f[3].set (2, 229.0, 1.58, sr);
                // LEVEL (VR19 100k) ∥ C120 220 pF: 14,5 kHz con el mando al centro, 7,2 kHz al máximo [L]
                v.lp1.set (1.0 / (juce::MathConstants<double>::twoPi * std::max (100.0e3 * v.settings.rot[0], 1.0e3) * 220.0e-12), sr);
                v.v0 = Tr909::comp (0.95 * Tr909::ac (v.settings.code), 0.95 * Tr909::ac (21.0), Tr909::rsKappa);
                break;
            case DrumVoice::HC909:
            {
                f[0].set (0, 963.0, 2.13, sr); v.hp2.set (181.0, sr); v.hp3.set (1940.0, sr);
                f[1].set (2, 80.0, 0.707, sr); f[2].set (1, 440.0, 0.707, sr);
                // IC26a: 3,23·V_dac + 1,5 V (R496 a -15 V) [L]
                const auto a = [] (double c) { return 3.23 * (5.0 * c / 63.0) + 1.5; };
                v.v0 = Tr909::comp (std::min (a (v.settings.code), 13.5), a (21.0), Tr909::hcKappa);
                break;
            }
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
                // TONE: VR8 (100 kΩ B) funde los dos osciladores, 1:0 -> 0:1 [V; sentido E]; igual que antes en el centro
                // (0,7 / 0,7). SNAPPY: VR9 (10 kΩ B) lleva de 0,091 a 1 del disparo al VCA del ruido [V]; 0,8 en el centro
                y = 1.12 * ((1.0 - tone) * lo + tone * hi) + 0.8 * (0.091 + 0.909 * snappy) / 0.5455 * n;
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
                // El güiro va con puerta, a nivel fijo; la quijada se frena y se apaga
                const auto guiro = id == DrumVoice::GUMP;
                const auto& train = guiro ? guiroTrain : quijadaTrain;
                const auto len = train.seconds * dc;
                v.phase[0] += train.rateAt (t, len, tu) / sr;
                const auto pulse = v.phase[0] >= 1.0 ? 1.0 : 0.0;
                if (v.phase[0] >= 1.0) v.phase[0] -= 1.0;
                const auto env = guiro ? 1.0 : decay (t, len);
                y = t < len ? 6.0 * v.filter[0].process (pulse * impulseScale) * env : v.filter[0].process (0.0);
                life = len;
                break;
            }
            // TR-909 (constantes y fuentes en Tr909). Mandos propios del panel (settings.rot); sin Tune / Decay / Tone /
            // Snappy del motor
            case DrumVoice::BD909:
            {
                const auto& r = v.settings.rot; // TUNE, DECAY, ATTACK
                const auto tauT = Tr909::table4 (r[0], Tr909::bdTuneTau), tauD = Tr909::table4 (r[1], Tr909::bdDecayTau);
                // VCO reiniciado en fase al disparar: el triángulo arranca en 0 subiendo
                const auto body = Tr909::shape (Tr909::triangle (v.phase[0]), Tr909::bdShapeK, Tr909::bdAsym);
                v.phase[0] += (Tr909::bdFEnd + Tr909::bdSweep * std::exp (-t / tauT)) / sr;
                // C8 retenida hasta bdHold; después cae con τD, con el paso de Q4 a corte repartido en bdRelease
                const auto u = t - Tr909::bdHold, rl = Tr909::bdRelease;
                const auto expo = u <= 0.0 ? 0.0 : u < rl ? u * u / (2.0 * rl * tauD) : (u - 0.5 * rl) / tauD;
                const auto gb = Tr909::softVca (v.v0 * std::exp (-expo));
                // Clic: pulso de Q8 (cae con τ 0,15 ms y vuelve en seco a los 2,3 ms) y ruido; ATTACK (VR3 500 Ω, reóstato con
                // R55 47 Ω y R56 330 Ω): ×2,3 de 0 a 10 [L]
                const auto pulse = t < 0.0023 ? -(1.0 - std::exp (-t / 0.00015)) : 0.0;
                const auto pc = v.filter[0].process (v.hp2.process (pulse));
                const auto nz = v.lp1.process (noise());
                const auto rr = 47.0 + 500.0 * (1.0 - r[2]);
                const auto law = (330.0 * rr / (330.0 + rr)) * (47.0 / rr) / (330.0 * 47.0 / 377.0);
                const auto acc = Tr909::comp (Tr909::ac (v.settings.code), Tr909::ac (21.0), Tr909::bdKappa);
                const auto gc = Tr909::softVca (0.905 * acc * std::exp (-t / 0.0155));
                y = Tr909::bdGain * v.dc.process (body * gb + law * gc * (Tr909::bdClick * pc + Tr909::bdClickNoise * nz));
                life = Tr909::bdHold + rl + 7.0 * tauD; // la cola sigue a C8 con τD bajo el umbral: e^-7 = -61 dB
                break;
            }
            case DrumVoice::SD909:
            {
                const auto& r = v.settings.rot; // TUNE, TONE, SNAPPY
                const auto acc = v.v0, g0 = std::max (0.0, acc - 0.6);
                const auto tau4 = Tr909::table4 (r[1], Tr909::sdTone);
                // ENV4 llega al umbral del VCA (0,55 V, duro) en la caída hacia -0,1·ac: fin del ruido
                life = std::max (7.0 * Tr909::sdTau1, Tr909::sdTrig + Tr909::sdHold4
                                     + tau4 * std::log ((g0 + 0.1 * acc) / (0.5 + 0.1 * acc)) + 0.01);
                if (t < Tr909::sdTrig) // Q46 / Q49 silencian los VCA durante el disparo; los VCO están en reset
                    break;
                const auto ts = t - Tr909::sdTrig;
                const auto vdd = 1.25 * (1.0 + r[0]) + Tr909::sdBend * std::exp (-ts / Tr909::sdBendTau);
                const auto f1 = Tr909::sdHzPerV * vdd;
                v.phase[0] += f1 / sr;
                v.phase[1] += Tr909::sdRatio * f1 / sr;
                const auto s1 = Tr909::shape (Tr909::triangle (v.phase[0]), 2.3, 0.9);
                const auto s2 = Tr909::shape (Tr909::triangle (v.phase[1]), 2.3, 0.9);
                const auto drum = s1 * Tr909::softVca (g0 * std::exp (-ts / Tr909::sdTau1))
                                + Tr909::sdW2 * s2 * Tr909::softVca (g0 * std::exp (-ts / Tr909::sdTau2));
                const auto nz = v.filter[0].process (noise());
                const auto a = v.hp2.process (nz), b = v.filter[1].process (nz);
                const auto e4 = (g0 + 0.1 * acc) * std::exp (-std::max (0.0, ts - Tr909::sdHold4) / tau4) - 0.1 * acc;
                const auto e5 = g0 * std::exp (-ts / 0.0001);
                const auto sn = Tr909::sdSnappy * (a * Tr909::softVca (e4, 0.01) + 2.0 * b * Tr909::softVca (e5));
                y = Tr909::sdGain * v.dc.process (drum + r[2] * sn);
                break;
            }
            case DrumVoice::LT909:
            case DrumVoice::MT909:
            case DrumVoice::HT909:
            {
                const auto& p = id == DrumVoice::LT909 ? Tr909::lt : id == DrumVoice::MT909 ? Tr909::mt : Tr909::ht;
                const auto& r = v.settings.rot; // TUNE, DECAY
                const auto t1 = p.envScale * p.e1 * 470.0e3, t3 = p.envScale * p.e3 * 470.0e3;
                const auto td = p.decayScale * p.e2 * (56.0e3 + p.decayR * r[1]), t37 = p.decayScale * p.e2 * 100.0e3;
                life = Tr909::tomTrig + 7.0 * std::max ({ t1, td, t37 });
                if (t < Tr909::tomTrig)
                    break;
                const auto ts = t - Tr909::tomTrig;
                // Tres integradores: bajan con V_DD y suben con |V_SS| (la envolvente de tono acelera la subida), ±7 V
                const auto vdd = 1.705 + 1.704 * r[0];
                const auto vss = vdd + 0.0455 * 14.2 * std::exp (-ts / 0.22) + 0.213 * 14.2 * std::exp (-ts / 0.022);
                const double caps[3] { p.c1, p.c3, p.c2 };
                std::array<double, 3> o {};
                for (size_t k = 0; k < 3; ++k)
                {
                    const auto step = (v.dir[k] > 0.0 ? vss : -vdd) / (47.0e3 * caps[k] * sr);
                    auto x = v.vco[k] + step;
                    if (x >= 7.0)       { x = 14.0 - x; v.dir[k] = -1.0; }
                    else if (x <= -7.0) { x = -14.0 - x; v.dir[k] = 1.0; }
                    v.vco[k] = x;
                    o[k] = x / 7.0;
                }
                // VCO1: Q23 recorta en duro mientras C38 lo mantiene (de cuadrada a seno, Lemus toms.md §2.4)
                const auto kc = 2.3 + Tr909::tomClipK * std::exp (-ts / p.clipTau);
                const auto s1 = Tr909::shape (o[0], kc, 0.9), s3 = Tr909::shape (o[1], 2.3, 0.9), s2 = Tr909::shape (o[2], 2.3, 0.9);
                // Envolventes: ENV1 (VCO1), ENV3 (VCO3), ENV2 = C35 (DECAY) que llena C37 por 100k; C37 alimenta VCO2 y,
                // por R169, también VCO1
                const auto e37 = std::abs (td - t37) < 1.0e-6 ? v.v0 * ts / t37 * std::exp (-ts / t37)
                                                              : v.v0 * td / (td - t37) * (std::exp (-ts / td) - std::exp (-ts / t37));
                const auto i1 = Tr909::softVca (v.v0 * std::exp (-ts / t1)) / 470.0e3 + Tr909::softVca (e37) / 220.0e3;
                const auto i2 = Tr909::softVca (e37) / 220.0e3;
                const auto i3 = Tr909::softVca (v.v0 * std::exp (-ts / t3)) / 470.0e3;
                // Ruido de tom: fuga constante y ráfaga de ~0,4 ms tras el disparo; entra por 22k junto a VCO3 (2,2k)
                const auto nz = v.filter[0].process (v.lp1.process (noise() * 5.03));
                const auto burst = Tr909::softVca (v.v0 * std::exp (-ts / 0.00044)) / std::max (v.v0 - 0.55, 1.0e-3);
                const auto tn = 0.05 * nz * (0.47 + 5.6 * burst);
                y = p.gain * v.dc.process ((s1 * i1 + p.w2 * s2 * i2 + (s3 + tn) * i3) * 1.0e5);
                break;
            }
            case DrumVoice::RS909:
            {
                const auto x = 2.11 * std::exp (-t / 0.00026); // flanco por D89
                double s = 0.0;
                for (size_t k = 0; k < 3; ++k)
                    s += juce::jlimit (-13.5, 13.5, x + Tr909::rsG[k] * v.filter[k].process (x)) / 12.0;
                const auto sh = std::tanh (s / 0.66); // D91 / D92: ±0,66 V, normalizado
                const auto g = Tr909::softVca (v.v0 * std::exp (-t / 0.047));
                y = Tr909::rsGain * v.filter[3].process (v.lp1.process (g * (sh > 0.0 ? sh : std::max (sh, -0.74))));
                life = 0.2;
                break;
            }
            case DrumVoice::HC909:
            {
                const auto nz = 1.6 * v.filter[0].process (noise());
                // ENV1 (C65): golpe a -15 V en 0, hcGap, 2·hcGap y al cerrar la ventana; sube después
                const auto last = t >= Tr909::hcWindow ? Tr909::hcWindow : std::floor (t / Tr909::hcGap) * Tr909::hcGap;
                const auto env = -15.0 * std::exp (-(t - last) / (t >= Tr909::hcWindow ? Tr909::hcTail : Tr909::hcRise));
                const auto vl = env * 15.0 / 485.0;
                const auto frac = 1.0 / (1.0 + std::exp ((vl + 0.48) / 0.026)); // par Q38 frente a TM (-0,48 V)
                const auto ota = v.hp3.process (v.hp2.process (nz) * frac * v.v0);
                const auto rev = (std::exp (-t / 0.123) - std::exp (-t / 0.018)) * v.v0;
                y = Tr909::hcGain * (ota + Tr909::hcRev * v.filter[2].process (v.filter[1].process (nz)) * rev);
                life = 0.9;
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
                    const auto charge = v.settings.charge;
                    const auto e = v.release < 0.0 ? charge * std::exp (-t / Tr606::ohTau)
                                                   : v.releaseLevel * std::exp (-(t - v.release) / Tr606::ohChokeTau);
                    a = Tr606::gate (e, Tr606::ohTh);
                    life = v.release < 0.0 ? 0.5 * Tr606::ohTau * std::log (std::max (charge, Tr606::ohTh) / Tr606::ohTh) + 0.01
                                           : 0.5 * (v.release + Tr606::ohChokeTau * std::log (std::max (v.releaseLevel, Tr606::ohTh) / Tr606::ohTh)) + 0.01;
                }
                else
                {
                    // Dos envolventes (Q35 lenta, Q38 rápida, ambas en el esquema): parte rápida y cola con umbral [A]. La carga
                    // del disparo escala las dos; solo la cola tiene umbral, así que el acento alarga la cola [E: el reparto de
                    // la carga entre Q35 y Q38 no se ha derivado del esquema]
                    const auto charge = v.settings.charge;
                    a = Tr606::cyFast * charge * std::exp (-t / Tr606::cyFastTau)
                      + (1.0 - Tr606::cyFast) * Tr606::gate (charge * std::exp (-t / Tr606::cyTau), Tr606::cyTh);
                    life = std::max (0.5 * Tr606::cyTau * std::log (std::max (charge, Tr606::cyTh) / Tr606::cyTh) + 0.01,
                                     2.5 * Tr606::cyFastTau); // corte a 2·life: la parte rápida queda por debajo de -14 dB
                }
                const auto cy = id == DrumVoice::CY606;
                const auto band = (cy ? cyBand : hatBand) * a;
                // Clic del disparo: proporcional a su tensión, como la carga [E]; con charge = 1 (CH, y OH/CY con acento
                // máximo) es el valor ajustado. Sin escalarlo, un golpe normal de OH/CY lo tendría 3 veces más alto (+9,5 dB)
                y = v.filter[0].process ((cy ? cySource : hatSource) * a) + v.dc.process (Tr606::imd * band * band)
                  + Tr606::metalClick * v.settings.charge * std::exp (-t / Tr606::metalClickTau);
                y *= cy ? Tr606::cyGain : Tr606::hatGain;
                break;
            }
            case DrumVoice::CH909: case DrumVoice::OH909: case DrumVoice::CR909: case DrumVoice::RD909: // (romTrigger)
            case DrumVoice::count: break;
        }

        v.t += 1.0 / sr;
        // life = T (caída a 1/10, -20 dB): la voz se apaga a 3T = -60 dB. Antes a 2T = -40 dB: la cola se cortaba con un
        // escalón del 1 % del pico, audible en las colas largas (808 BD con Decay alto, platillos). Las voces del TR-606 ya
        // dan su life para el factor 2 (life = 1,5 T en BD606: corte a 3T; puertas: fin de la envolvente)
        // TR-909: life ya es la duración completa (cola bajo -60 dB)
        const auto tr606Voice = id >= DrumVoice::BD606 && id <= DrumVoice::CY606;
        const auto tr909Voice = id >= DrumVoice::BD909 && id <= DrumVoice::HC909;
        if (v.t > life * (tr909Voice ? 1.0 : tr606Voice ? 2.0 : 3.0) + 0.005)
            v.active = false;
        return 0.5f * (float) y;
    }

    double sampleRate = 44100.0;
    double noiseScale = 1.0, impulseScale = 1.0; // independencia de fs (prepare)
    juce::int64 samplesRendered = 0;             // reloj de los osciladores libres de la 808
    float pinkCoef = 0.05f;
    std::array<Voice, (size_t) DrumVoice::count> voices;
    std::array<Voice, (size_t) DrumVoice::count> ghosts; // voz anterior de cada instrumento tras un redisparo (trigger)
    juce::Random random;
    // TR-606: fuente de metal común (metal606) y sus filtros, solo activos mientras suena una voz de metal
    std::array<double, 6> metalPhase {};
    OnePoleHp metalHatHp, metalCyHp;
    Biquad metalHatBand, metalCyBand, metalHigh;
    double hatBand = 0.0, hatSource = 0.0, cyBand = 0.0, cySource = 0.0;
    // TR-909, voces de ROM (romTrigger, romRender): romTail cuenta las muestras que quedan del núcleo tras el último escalón
    const Tr909Roms* roms909 = nullptr;
    std::array<RomChannel, 3> romCh {};
    BlepBuffer romBlep;
    int romTail = 0;
    std::array<double, 64> crEnv {}, rdEnv {};
    std::array<Biquad, 2> romLp;
    bool romLpOn = false;
    std::array<BlepBuffer, 3> romBlepOf;             // salidas separadas: escalones y filtros de cada canal
    std::array<std::array<Biquad, 2>, 3> romLpOf;
    // TR-727 / TR-707 (trigger727, render727): diez canales, como la placa (ocho multiplexados y los dos de platos)
    struct Channel727
    {
        bool active = false;
        int sound = 0, n = 0;            // sonido (Tr727::sounds / sounds707) y muestras leídas desde el disparo
        double next = 0.0, period = 1.0; // instante de la próxima muestra (muestras del host) y su separación
        double gain = 0.0, last = 0.0;
        double prev = 0.0, cur = 0.0; // Smooth: muestra anterior y actual
    };
    const Tr727Roms* roms727 = nullptr;
    bool model707 = false;  // el modelo que suena: TR-707 (sounds707, mix707) o TR-727
    bool mixer727 = false;  // ROM reales: mezclador por canal; reconstruidas o sin ROM: la suma con el paso alto de 20 Hz
    std::array<float, 10> level727 { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f }; // por canal
    bool smooth727 = false;
    std::array<Channel727, 10> ch727 {};
    BlepBuffer blep727;                        // suma de todos los canales (sin mezclador)
    std::array<BlepBuffer, 10> blepCh727;      // un canal cada uno (con mezclador)
    std::array<double, 10> smoothCh727 {};     // Smooth: la recta de cada canal en esta muestra
    std::array<OnePoleHp, 10> hpCh727;         // paso banda de cada canal: sus dos polos (Tr727::Mix)
    std::array<OnePoleLp, 10> lpCh727;
    std::array<bool, 10> lpOnCh727 {};
    int tail727 = 0;
    Output727 output727;                       // etapa de salida de la suma
    std::array<Output727, 10> outputOf727;     // salidas separadas: una por canal
    // PAiA 3750 (triggerPaia, renderPaia)
    std::array<PaiaOsc, Paia3750::numOsc> paiaOsc {};
    std::array<float, Paia3750::numOsc> paiaTrim { 0.0f, 0.2176f, 0.886f, 0.6988f, 0.7662f }; // Paia3750::Osc::sustain
    double paiaR48 = 0.0, paiaGateT = 0.0, paiaNoiseNorm = 1.0;
    float paiaNoiseLevel = 1.0f;
    bool paiaGateOn = false;
    int paiaTail = 0;
    OnePoleHp paiaNoiseHp, paiaOutHp;
    std::array<OnePoleHp, DrumOutputs::numPaiaParts> paiaOutHpOf; // salidas separadas: el de salida, uno por parte
    Biquad paiaBand;
    bool isSeparate = false; // setSeparate
};

//==============================================================================
// Tabla de kits. Índice interno (el que usan slotVoice, gmVoice y el Omnichord, que toca el kit 1): los tres primeros
// conservan el de siempre; los nuevos van detrás. El parámetro drumModel los ordena por año (kitFromModel)
enum DrumKitId { kit808 = 0, kitCR78 = 1, kitMiniPops7 = 2, kit606 = 3, kit909 = 4, kit727 = 5, kit707 = 6, kitPaia = 7,
                 kitDmx = 8, kitSdsv = 9, numDrumKits = 10 };
// Los dos de la misma plataforma (memoria, secuenciador, LCD y ROM): TR-727 y TR-707
static constexpr bool isTr7x7 (int kit) { return kit == kit727 || kit == kit707; }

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
    // 808/CR-78/Mini Pops 7: los instrumentos del aparato (el editor de ritmos muestra estos carriles). 808: sus 11 pistas
    // (INSTRUMENT-SELECT, sin AC); LT/LC, MT/MC, HT/HC, RS/CL y CP/MA comparten pista y el conmutador elige (channel808). CR-78: sin
    // charles abierto (un solo charles; el carril OH suena con el platillo). 606: 7 voces (service notes, spec; HARDWARE.md
    // §1). 909: 11 instrumentos (service notes p.14). 727: 15 sonidos en los 16 pads (HARDWARE.md §2; los pads 12 y 13 son el
    // mismo silbato corto). 707: igual, 15 sonidos (RESEARCH.md §2; los pads 12 y 13, el charles cerrado)
    static const DrumKitInfo table[numDrumKits] {
        { "TR-808",      1980, lanes ({ S::BD, S::SD, S::RS, S::CP, S::CH, S::OH, S::CY, S::CB, S::LT, S::MT, S::HT }), true },
        { "CR-78",       1978, lanes ({ S::BD, S::SD, S::RS, S::CH, S::CY, S::CB, S::LT, S::HT, S::LC, S::MA, S::CL, S::TB, S::GU }), true },
        { "Mini Pops 7", 1966, legacyDrumLanes, true },
        { "TR-606",      1981, lanes ({ S::BD, S::SD, S::LT, S::HT, S::CH, S::OH, S::CY }), false },
        { "TR-909",      1983, lanes ({ S::BD, S::SD, S::LT, S::MT, S::HT, S::RS, S::CP, S::CH, S::OH, S::CY, S::RD }), false },
        { "TR-727",      1985, lanes ({ S::BGH, S::BGL, S::CGM, S::CGO, S::LC, S::TBH, S::TBL, S::AGH, S::AGL, S::CA, S::MA,
                                        S::WHS, S::WHL, S::QJ, S::CHM }), false },
        { "TR-707",      1985, lanes ({ S::AB, S::BD, S::SD, S::ES, S::LT, S::MT, S::HT, S::RS, S::CB, S::CP, S::TB, S::CH,
                                        S::OH, S::CY, S::RD }), false },
        // PAiA 3750: sus 7 pads de sonido (MANUAL-NOTES.md §1): ACCENT BASS en AB, el TOM en MT, la CONGA en LC
        { "PAiA 3750",   1977, lanes ({ S::AB, S::BD, S::SD, S::MT, S::LC, S::CL, S::WB }), false },
        // DMX: sus 24 teclas en 13 instrumentos (dmxLaneVoice). Los tres volúmenes de bombo y caja y las parejas normal /
        // acento son un solo carril: los elige la fuerza del paso
        { "DMX",         1981, lanes ({ S::BD, S::SD, S::CH, S::OH, S::LT, S::MT, S::HT, S::RD, S::CY, S::TB, S::RS, S::MA,
                                        S::CP }), false },
        // SDS-V: sus siete módulos. El charles lleva dos carriles (el pedal) y la caja otro para el rim shot
        { "SDS-V",       1981, lanes ({ S::BD, S::SD, S::RS, S::CH, S::OH, S::LT, S::MT, S::HT, S::CY }), false },
    };
    return table[juce::jlimit (0, numDrumKits - 1, kit)];
}

// Parámetro drumModel (10 kits por año: Mini Pops 7, PAiA 3750, CR-78, TR-808, DMX, TR-606, SDS-V, TR-909, TR-707,
// TR-727; el 707 antes que el 727: salió primero, RESEARCH.md §1; la PAiA, 1977, antes que el CR-78, 1978; la DMX, el
// TR-606 y el SDS-V son los tres de 1981) -> kit interno
static int kitFromModel (float value)
{
    static constexpr int map[numDrumKits] { kitMiniPops7, kitPaia, kitCR78, kit808, kitDmx, kit606, kitSdsv, kit909,
                                            kit707, kit727 };
    return map[juce::jlimit (0, numDrumKits - 1, (int) value)];
}
// El parámetro drumKit de la 1.1.0 y anteriores (3 kits por año: Mini Pops 7, CR-78, TR-808) tiene los índices 0-2 de
// drumModel. Ya no elige kit: solo se lee al cargar un estado o un preset sin drumModel (drumModel = índice de drumKit)

// Teclas de los kits nuevos -> carril (los anteriores tienen su mapa directo a voces en gmVoice); -1 = sin instrumento
// map727: TR-727, 0 = mapa de fábrica (60-74), 1 = Setting B (las notas del TR-707; SN p. 13, HARDWARE.md §9.5). En el
// TR-707: 0 = Setting A, el de fábrica (las notas GM de batería), 1 = Setting B (36-50 en el orden de las teclas; SN p. 13,
// RESEARCH.md §7)
static int kitKeyLane (int kit, int note, int map727 = 0)
{
    using S = DrumSlot;
    switch (kit)
    {
        case kit707:
            if (map727 == 1) // Setting B: BD1 36, BD2 37, SD1 38, SD2 39, LT 40, MT 41, HT 42, RIM 43, COW 44, HCP 45, TAMB 46, CH 47, OH 48, CRASH 49, RIDE 50
            {
                static constexpr S keysB[15] { S::AB, S::BD, S::SD, S::ES, S::LT, S::MT, S::HT, S::RS, S::CB, S::CP, S::TB,
                                               S::CH, S::OH, S::CY, S::RD };
                return note >= 36 && note <= 50 ? (int) keysB[note - 36] : -1;
            }
            switch (note) // Setting A (fábrica): recibe también 43, 47 y 50 en los toms y 44 en el charles cerrado
            {
                case 35:          return (int) S::AB;
                case 36:          return (int) S::BD;
                case 37:          return (int) S::RS;
                case 38:          return (int) S::SD;
                case 39:          return (int) S::CP;
                case 40:          return (int) S::ES;
                case 41: case 43: return (int) S::LT;
                case 42: case 44: return (int) S::CH;
                case 45: case 47: return (int) S::MT;
                case 46:          return (int) S::OH;
                case 48: case 50: return (int) S::HT;
                case 49:          return (int) S::CY;
                case 51:          return (int) S::RD;
                case 54:          return (int) S::TB;
                case 56:          return (int) S::CB;
                default:          return -1;
            }
        case kitPaia: // sin MIDI en el aparato: notas GM de cada instrumento
            switch (note)
            {
                case 35:          return (int) S::AB; // ACCENT BASS
                case 36:          return (int) S::BD;
                case 38: case 40: return (int) S::SD;
                case 41: case 43: case 45: case 47: case 48: case 50: return (int) S::MT; // el TOM
                case 62: case 63: case 64: return (int) S::LC; // la CONGA
                case 75:          return (int) S::CL;
                case 76: case 77: return (int) S::WB;
                default:          return -1;
            }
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
        case kit727:
            if (map727 == 1) // Setting B: los 15 sonidos en las teclas del 707
                switch (note)
                {
                    case 35: return (int) S::BGH;
                    case 36: return (int) S::BGL;
                    case 38: return (int) S::CGM;
                    case 40: return (int) S::CGO;
                    case 41: return (int) S::LC;
                    case 45: return (int) S::TBH;
                    case 48: return (int) S::TBL;
                    case 37: return (int) S::AGH;
                    case 56: return (int) S::AGL;
                    case 39: return (int) S::CA;
                    case 54: return (int) S::MA;
                    case 42: return (int) S::WHS;
                    case 46: return (int) S::WHL;
                    case 49: return (int) S::QJ;
                    case 51: return (int) S::CHM;
                    default: return -1;
                }
            // mapa de fábrica del aparato, 60-74 en el orden de los pads (SN p. 13, HARDWARE.md §9.5); 58 y 84, las notas GM que guardan los ritmos (gmNote)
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
                case 73: case 58: return (int) S::QJ;
                case 74: case 84: return (int) S::CHM;
                default: return -1;
            }
        default:
            return -1;
    }
}

//==============================================================================
// Voces de la DMX (Engines/Dmx.h). No pasan por DrumKit: sus números van detrás de los de DrumVoice, tarjeta * 3 + variación
static constexpr int firstDmxVoice = (int) DrumVoice::count;
// Detrás de sus 24 sonidos, los dos golpes de su metrónomo
static constexpr int dmxClickVoice = firstDmxVoice + Dmx::numCards * Dmx::numVariations;
static constexpr int dmxAccentClickVoice = dmxClickVoice + 1;

static constexpr int dmxVoice (Dmx::Card card, int variation)
{
    return firstDmxVoice + (int) card * Dmx::numVariations + variation;
}

// Carril de patrón -> voz. Los de tres volúmenes van en el medio y las parejas en el normal: el acento los sube
// (dmxVoiceForStrength). Los toms, con la voz de su nota GM, para que tocar y secuenciar suenen igual
static int dmxLaneVoice (DrumSlot slot)
{
    using S = DrumSlot;
    switch (slot)
    {
        case S::AB:
        case S::BD: return dmxVoice (Dmx::bass, 1);
        case S::ES:
        case S::SD: return dmxVoice (Dmx::snare, 1);
        case S::CH: return dmxVoice (Dmx::hihat, 0);
        case S::OH: return dmxVoice (Dmx::hihat, 2);
        case S::HT: return dmxVoice (Dmx::smallToms, 0);
        case S::MT: return dmxVoice (Dmx::smallToms, 2);
        case S::LT: return dmxVoice (Dmx::largeToms, 0);
        case S::RD: return dmxVoice (Dmx::cymbal, 0);
        case S::CY: return dmxVoice (Dmx::cymbal, 2);
        case S::TB: return dmxVoice (Dmx::perc1, 0);
        case S::RS: return dmxVoice (Dmx::perc1, 2);
        case S::MA: return dmxVoice (Dmx::perc2, 0);
        case S::CP: return dmxVoice (Dmx::perc2, 2);
        default:    return -1;
    }
}

// Variación que corresponde a la fuerza de un golpe (0,75 = paso normal, 1 = acento, menos = suave). La DMX no tiene
// velocidad: sus dinámicas son teclas distintas. Bombo y caja tienen tres volúmenes. Charles cerrado, pandereta, shaker y
// ride, normal y acento. Los toms cambian de tono y no tienen acento
static int dmxVoiceForStrength (int voice, float strength)
{
    constexpr float accentStrength = 0.9f;
    constexpr float softStrength = 0.6f;
    const auto isAccent = strength >= accentStrength;
    const auto variation = (voice - firstDmxVoice) % Dmx::numVariations;
    const auto cardStart = voice - variation;
    switch ((voice - firstDmxVoice) / Dmx::numVariations)
    {
        case Dmx::bass:
        case Dmx::snare:
            if (isAccent)
                return cardStart + 2;
            return strength < softStrength ? cardStart : cardStart + 1;
        case Dmx::hihat:
        case Dmx::perc1:
        case Dmx::perc2:
        case Dmx::cymbal:
            return variation == 0 && isAccent ? cardStart + 1 : voice;
        default:
            return voice;
    }
}

// Tecla -> voz. El aparato de 1981 no tiene MIDI. Mapa 0: notas GM, con los seis toms del grave (41) al agudo (50).
// Mapa 1: las 24 teclas del panel desde la nota 36, por columnas y de arriba abajo, para tener cada una a mano
static int dmxKeyVoice (int note, int noteMap)
{
    constexpr int firstNote = 36;
    constexpr int numVoices = Dmx::numCards * Dmx::numVariations;
    if (noteMap == 1)
    {
        // Orden del panel; las tarjetas de la placa van en otro
        static constexpr std::array<Dmx::Card, Dmx::numCards> panelOrder { Dmx::bass, Dmx::snare, Dmx::hihat,
                                                                           Dmx::smallToms, Dmx::largeToms, Dmx::cymbal,
                                                                           Dmx::perc1, Dmx::perc2 };
        const auto key = note - firstNote;
        if (! juce::isPositiveAndBelow (key, numVoices))
            return -1;
        return dmxVoice (panelOrder[(size_t) (key / Dmx::numVariations)], key % Dmx::numVariations);
    }
    switch (note)
    {
        case 35: case 36: return dmxVoice (Dmx::bass, 1);
        case 37:          return dmxVoice (Dmx::perc1, 2);     // rimshot
        case 38: case 40: return dmxVoice (Dmx::snare, 1);
        case 39:          return dmxVoice (Dmx::perc2, 2);     // palmas
        case 41:          return dmxVoice (Dmx::largeToms, 2); // tom 6, el más grave
        case 43:          return dmxVoice (Dmx::largeToms, 1);
        case 45:          return dmxVoice (Dmx::largeToms, 0);
        case 47:          return dmxVoice (Dmx::smallToms, 2);
        case 48:          return dmxVoice (Dmx::smallToms, 1);
        case 50:          return dmxVoice (Dmx::smallToms, 0); // tom 1, el más agudo
        case 42: case 44: return dmxVoice (Dmx::hihat, 0);
        case 46:          return dmxVoice (Dmx::hihat, 2);
        case 49: case 52: case 55: case 57: return dmxVoice (Dmx::cymbal, 2); // crash
        case 51: case 53: case 59: return dmxVoice (Dmx::cymbal, 0);          // ride
        case 54:          return dmxVoice (Dmx::perc1, 0);     // pandereta
        case 70: case 82: return dmxVoice (Dmx::perc2, 0);     // shaker: maracas de GM y shaker de GM2
        default:          return -1;
    }
}

//==============================================================================
// Voces del Simmons SDS-V (Engines/Sdsv.h), detrás de las de la DMX. Las siete primeras, en el orden de sus módulos,
// con el charles cerrado en el sitio del charles
namespace SdsvVoice
{
enum Id
{
    first = dmxAccentClickVoice + 1,
    bass = first,
    snare,
    highTom,
    mediumTom,
    lowTom,
    closedHihat,
    cymbal,
    openHihat,
    rimShot,
    bell,
    pedal // pisarlo suena por sí solo
};
}

// Pads del SDS-V: número de módulo. Con specialZone sumado, el aro de la caja o la campana del platillo
namespace SdsvPads
{
static constexpr int specialZone = 8;
}

static int sdsvLaneVoice (DrumSlot slot)
{
    using S = DrumSlot;
    switch (slot)
    {
        case S::AB:
        case S::BD: return SdsvVoice::bass;
        case S::ES:
        case S::SD: return SdsvVoice::snare;
        case S::RS: return SdsvVoice::rimShot;
        case S::CH: return SdsvVoice::closedHihat;
        case S::OH: return SdsvVoice::openHihat;
        case S::LT: return SdsvVoice::lowTom;
        case S::MT: return SdsvVoice::mediumTom;
        case S::HT: return SdsvVoice::highTom;
        case S::RD:
        case S::CY: return SdsvVoice::cymbal;
        default:    return -1;
    }
}

// Tecla -> voz: notas GM (el aparato no tiene MIDI)
static int sdsvKeyVoice (int note)
{
    switch (note)
    {
        case 35: case 36: return SdsvVoice::bass;
        case 37:          return SdsvVoice::rimShot;
        case 38: case 40: return SdsvVoice::snare;
        case 41: case 43: return SdsvVoice::lowTom;
        case 45: case 47: return SdsvVoice::mediumTom;
        case 48: case 50: return SdsvVoice::highTom;
        case 42:          return SdsvVoice::closedHihat;
        case 44:          return SdsvVoice::pedal;
        case 46:          return SdsvVoice::openHihat;
        case 53:          return SdsvVoice::bell;
        case 49: case 51: case 52: case 55: case 57: case 59: return SdsvVoice::cymbal;
        default:          return -1;
    }
}

// Instrumento de patrón -> voz de cada kit (-1: el kit no lo tiene)
static int slotVoice (int kit, DrumSlot slot)
{
    if (kit == kitDmx)
        return dmxLaneVoice (slot);
    if (kit == kitSdsv)
        return sdsvLaneVoice (slot);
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
                              V::MA808, none, V::BD808, V::SD808, none };
    // CR-78: LT/HT -> bongos (no tiene toms); OH -> platillo (no tiene charles abierto; la tecla 46 también)
    static const V k78[]  = { V::BD78, V::SD78, V::RS78, none, V::HH78, V::CY78, V::CY78, V::CB78,
                              V::LB78, V::HB78, V::LC78, V::M78, V::C78, V::TB78, V::GU78S,
                              V::HB78, V::CY78, V::HB78, V::LB78, V::LC78, V::LC78, none, none, none, none, none, none, none,
                              V::M78, none, V::BD78, V::SD78, none };
    // Mini Pops 7: CP -> Snare 2, MA -> quijada (no tiene maracas), LT/HT -> bongos
    static const V kMP[]  = { V::BDMP, V::SN1MP, V::RSMP, V::SN2MP, V::HHMP, V::CY1MP, V::CY2MP, V::CBMP,
                              V::LBMP, V::SBMP, V::COMP, V::QUMP, V::CLMP, V::TAMP, V::GUMP,
                              V::SBMP, V::CY2MP, V::SBMP, V::LBMP, V::COMP, V::COMP, none, none, none, none, none, none, none,
                              V::QUMP, none, V::BDMP, V::SN1MP, none };
    // TR-606: sus 7 instrumentos (drumKitInfo); los demás carriles, sin voz (el aparato no los tiene)
    static const V k606[] = { V::BD606, V::SD606, none, none, V::CH606, V::OH606, V::CY606, none,
                              V::LT606, V::HT606, none, none, none, none, none,
                              none, none, none, none, none, none, none, none, none, none, none, none, none,
                              none, none, V::BD606, V::SD606, none };
    // TR-909: CP -> palmada, CY -> crash, RD -> ride; charles y platillos suenan con las ROM del usuario (sin ellas, callan)
    static const V k909[] = { V::BD909, V::SD909, V::RS909, V::HC909, V::CH909, V::OH909, V::CR909, none,
                              V::LT909, V::HT909, none, none, none, none, none,
                              V::MT909, V::RD909, none, none, none, none, none, none, none, none, none, none, none,
                              none, none, V::BD909, V::SD909, none };
    // TR-727: sus 15 sonidos (todos de ROM: sin ellas, callan); los demás carriles, sin voz
    static const V k727[] = { none, none, none, none, none, none, none, none,
                              none, none, V::LC727, V::MA727, none, none, none,
                              none, none, V::BGH727, V::BGL727, V::CGM727, V::CGO727, V::TBH727, V::TBL727, V::AGH727, V::AGL727,
                              V::CA727, V::WHS727, V::WHL727, V::QJ727, V::CHM727, none, none, none };
    // TR-707: sus 15 sonidos (todos de ROM). Bombo 2 en BD y bombo 1 en AB, caja 1 en SD y caja 2 en ES (sus notas: 36, 35,
    // 38 y 40); TB = Tambourine, CY = Crash, RD = Ride; el set latino, sin voz. AB y ES, en los demás kits: su bombo y su caja
    static const V k707[] = { V::BDB707, V::SDA707, V::RS707, V::CP707, V::CH707, V::OH707, V::CR707, V::CB707,
                              V::LT707, V::HT707, none, none, none, V::TA707, none,
                              V::MT707, V::RD707, none, none, none, none, none, none, none, none, none, none, none, none, none,
                              V::BDA707, V::SDB707, none };
    // PAiA 3750: sus 7 sonidos; los demás carriles, sin voz (drumKitInfo)
    static const V kPaia[] = { V::BDPA, V::SDPA, none, none, none, none, none, none,
                               none, none, V::COPA, none, V::CLPA, none, none,
                               V::TOPA, none, none, none, none, none, none, none, none, none, none, none, none, none, none,
                               V::ABPA, none, V::WBPA };
    static_assert (std::size (k808) == numLanes && std::size (k78) == numLanes && std::size (kMP) == numLanes
                       && std::size (k606) == numLanes && std::size (k909) == numLanes && std::size (k727) == numLanes
                       && std::size (k707) == numLanes && std::size (kPaia) == numLanes,
                   "una voz (o none) por carril de percusión");
    const auto i = (size_t) slot;
    if (i >= numLanes || kit < kit808 || kit >= numDrumKits)
        return -1; // Bass
    const auto v = kit == kit808 ? k808[i] : kit == kitCR78 ? k78[i] : kit == kitMiniPops7 ? kMP[i]
                 : kit == kit606 ? k606[i] : kit == kit909 ? k909[i] : kit == kit727 ? k727[i] : kit == kit707 ? k707[i] : kPaia[i];
    return v == none ? -1 : (int) v;
}

// Ritmo de la biblioteca que el kit puede tocar: al menos 2/3 de sus golpes caen en carriles con voz en ese kit (slotVoice;
// cuenta los pasos que no son '.'). Con el umbral de 2/3, el 727 (solo percusión latina) no toca ninguno de los ritmos de
// batería (el que más, Rumba: 58 %) y los kits de batería no tocan los del set latino del 727 salvo los que caben en sus
// bongos y congas (Son Montuno y Bolero en el Mini Pops y el CR-78, Afro 6/8 al 68 %)
static bool rhythmFitsKit (const RhythmPattern& r, int kit)
{
    int all = 0, heard = 0;
    for (const auto& [slot, steps] : r.lanes)
    {
        if (slot == DrumSlot::Bass || steps == nullptr) continue;
        int n = 0;
        for (auto* c = steps; *c != '\0'; ++c)
            n += *c != '.' ? 1 : 0;
        all += n;
        heard += slotVoice (kit, slot) >= 0 ? n : 0;
    }
    return all == 0 || 3 * heard >= 2 * all;
}

// TR-808: conmutadores de instrumento (parámetros d808*Sel). En el aparato, LT/LC, MT/MC, HT/HC, RS/CL y CP/MA comparten
// canal (pista del secuenciador, LEVEL y TUNING): el conmutador decide qué circuito dispara la pista. Aquí, los carriles de
// los dos sonidos de un canal (LT y LC; MT y CGO, la conga media; HT y CGM, la alta; RS y CL; CP y MA) suenan con el que
// elige el conmutador. El teclado (extensión: el 808 no tenía MIDI) toca cada sonido por su nota
struct Tr808Switches
{
    std::array<bool, 5> alt {}; // conga baja, media, alta; claves; maracas
    static Tr808Switches from (const std::array<std::atomic<float>*, 5>& sel)
    {
        Tr808Switches s;
        for (size_t i = 0; i < 5; ++i)
            s.alt[i] = sel[i] != nullptr && sel[i]->load() < 0.5f; // opción 0 = arriba en el panel = conga / claves / maracas
        return s;
    }
};

// Voz de un golpe de patrón del 808 tras el conmutador de su canal
static int channel808 (int voice, const Tr808Switches& sw)
{
    using V = DrumVoice;
    const auto pick = [&] (size_t i, V main, V alt) { return (int) (sw.alt[i] ? alt : main); };
    switch ((V) voice)
    {
        case V::LT808: case V::LC808: return pick (0, V::LT808, V::LC808);
        case V::MT808: case V::MC808: return pick (1, V::MT808, V::MC808);
        case V::HT808: case V::HC808: return pick (2, V::HT808, V::HC808);
        case V::RS808: case V::CL808: return pick (3, V::RS808, V::CL808);
        case V::CP808: case V::MA808: return pick (4, V::CP808, V::MA808);
        default: return voice;
    }
}

// Carril que toca TAP en el 808: el del sonido que elige el conmutador de la pista
static DrumSlot tapSlot808 (DrumSlot lane, const Tr808Switches& sw)
{
    using S = DrumSlot;
    switch (lane)
    {
        case S::LT: return sw.alt[0] ? S::LC : S::LT;
        case S::MT: return sw.alt[1] ? S::CGO : S::MT;
        case S::HT: return sw.alt[2] ? S::CGM : S::HT;
        case S::RS: return sw.alt[3] ? S::CL : S::RS;
        case S::CP: return sw.alt[4] ? S::MA : S::CP;
        default: return lane;
    }
}

// TR-808: mandos de sonido del panel (parámetros d808*). Fuente: User/Drum Machine/TR-808/HARDWARE.md (Service Notes de
// Roland, 15-6-1981: esquema, tabla de ajuste p. 14 y lista de potenciómetros p. 16). [V] verificado, [E] estimado.
// El centro de cada mando da el sonido de fábrica del motor (calibrado antes contra grabaciones)
struct Tr808Panel
{
    // Curva A (logarítmica) de los potenciómetros: a(x) = (b^x - 1)/(b - 1) con a(0,5) = 0,15 -> b = 32,1 [E] (la curva real
    // de los EVH de Panasonic no está publicada: hueco 1 de HARDWARE.md)
    static double taperA (double x) { constexpr double b = 32.11; return (std::pow (b, juce::jlimit (0.0, 1.0, x)) - 1.0) / (b - 1.0); }

    // LEVEL de SD, toms/congas, RS/CL, CP/MA, CY, OH y CH: 100 kΩ (A) como reóstato en la realimentación, Rf = 470k ‖ VR [V].
    // 1 en el centro; máximo 82,5k / 14,5k = +15,1 dB; mínimo, silencio
    static double feedbackLevel (double x)
    {
        const auto rf = [] (double k) { const auto r = 100.0 * taperA (k); return r * 470.0 / (r + 470.0); };
        return rf (x) / rf (0.5);
    }
    // LEVEL de BD (VR4) y CB (VR5 5 kΩ tras R116): divisor, proporcional a a(x) [V]; máximo +16,5 dB
    static double dividerLevel (double x) { return taperA (x) / taperA (0.5); }

    // Tabla de ajuste: valores en los extremos y en el centro del mando (que LOW/SHORT sea el extremo izquierdo es una
    // inferencia: hueco 4). Entre puntos, interpolación exponencial (pot B: lineal en resistencia; el tiempo, aproximado)
    static double threePoint (double x, double lo, double mid, double hi)
    {
        x = juce::jlimit (0.0, 1.0, x);
        return x < 0.5 ? mid * std::pow (lo / mid, 1.0 - 2.0 * x) : mid * std::pow (hi / mid, 2.0 * x - 1.0);
    }
    // TUNING (500 Ω B): extremos de la tabla [V]; el centro, la afinación del motor; lineal en Hz a cada lado [E]
    static double tuning (double x, double lo, double mid, double hi)
    {
        x = juce::jlimit (0.0, 1.0, x);
        return (x < 0.5 ? lo + (mid - lo) * 2.0 * x : mid + (hi - mid) * (2.0 * x - 1.0)) / mid;
    }
    // FINE (VR2 50 kΩ B): "varies the tempo slightly beyond the range of each of the TEMPO control's click stop positions"
    // (Owner's Manual p. 5) [V cualitativo]. Rango no publicado (hueco 3): ±1 retén del TEMPO, que tiene 40 retenes de 40 a
    // 300 BPM con ley exponencial -> (300/40)^(1/39) = 1,053, ±5,3 % [E]. 1 en el centro
    static double fine (double x) { return std::pow (300.0 / 40.0, (juce::jlimit (0.0, 1.0, x) - 0.5) * 2.0 / 39.0); }
    // Mando por voz sumado al genérico del motor (Tone / Snappy), que se conserva como ajuste global de los presets
    static float offset (float base, double knob) { return (float) juce::jlimit (0.0, 1.0, (double) base + knob - 0.5); }
};

// Teclado -> voz, con el mapa de percusión General MIDI (notas 35..81)
static int gmVoice (int kit, int note, int map727 = 0)
{
    using V = DrumVoice;
    if (kit == kitDmx)
        return dmxKeyVoice (note, map727);
    if (kit == kitSdsv)
        return sdsvKeyVoice (note);
    if (! drumKitInfo (kit).legacy) // kits nuevos: tecla -> carril (su mapa) -> voz
    {
        const auto lane = kitKeyLane (kit, note, map727);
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
// Motor caja de ritmos: el kit elegido (drumModel) tocado desde el teclado (mapa GM) y/o un patrón con reloj propio o
// del host
struct DrumMachine
{
    void prepare (double sr)
    {
        sampleRate = sr;
        kit.prepare (sr);
        dmx.prepare (sr);
        dmxPlayer.prepare (sr);
        sdsv.prepare (sr);
        reset();
    }
    void reseed (juce::int64 seed)
    {
        kit.reseed (seed);
        sdsv.reseed ((juce::uint64) seed);
    }
    void reset()
    {
        silence();
        dmxTouched.store (0);
        for (auto& touch : sdsvTouched)
            touch.store (0);
        dmxPlayer.stop();
        clock.restart();
        paia.restartClock();
        pattern = -2;
        pattern2 = -2;
        m808Running = false;
        m78Running = false;
        m606Running = false;
        m909Running = false;
        m727Running = false;
        numFlam909 = 0;
        numFlam727 = 0;
        ledStep.store (-1, std::memory_order_relaxed);
    }
    // PANIC (silencio total): el ritmo queda parado hasta la siguiente nota, otra elección de ritmo o Play (hilo de audio)
    void stopRhythm()
    {
        rhythmStopped = true;
        stopSelTaken = false;
        resumeRhythm.store (false);
        paia.stop(); // su PLAY queda enclavado: sin esto seguiría sonando
    }

    // TR-909: ROM de charles y platillos que aporta el usuario (KoniSynth::rebuildTr909Roms las lee y las publica aquí)
    DataSlot<Tr909Roms> rom909;
    // TR-727: sus cuatro ROM de sonido (KoniSynth::rebuildTr727Roms)
    DataSlot<Tr727Roms> rom727;
    // TR-707: las suyas (KoniSynth::rebuildTr707Roms; mismo formato, Tr727Roms con is707)
    DataSlot<Tr727Roms> rom707;
    // DMX: sus 15 EPROM de sonido (KoniSynth::rebuildDmxRoms)
    DataSlot<Dmx::Roms> romDmx;
    // SDS-V: las EPROM de su charles y su platillo (KoniSynth::rebuildSdsvRoms)
    DataSlot<Sdsv::Roms> romSdsv;

    // Golpe en un pad del SDS-V (cualquier hilo): suena al empezar el bloque siguiente. pad: SdsvPads; velocity: 1-127
    void touchSdsvPad (int pad, int velocity)
    {
        const auto module = pad % SdsvPads::specialZone;
        const auto zone = pad / SdsvPads::specialZone;
        if (juce::isPositiveAndBelow (module, (int) Sdsv::numModules))
            sdsvTouched[(size_t) module].store (zone << 7 | juce::jlimit (1, 127, velocity));
    }
    // Módulos con su LED «trigger» encendido, un bit cada uno
    juce::uint32 sdsvLitModules() const noexcept { return sdsvLit.load (std::memory_order_relaxed); }

    // Teclas de instrumento del panel de la DMX (hilo de mensajes): suenan al empezar el bloque siguiente.
    // voice: tarjeta * 3 + variación
    void touchDmxKey (int voice) { dmxTouched.fetch_or (1u << voice); }
    // Salidas separadas: adónde va cada una en este bloque. nullptr = todo a la mezcla. Lo pone el procesador antes de
    // render
    const DrumOutputs::Destinations* separateOutputs = nullptr;

    void beepDmx() { dmxBeep.store (true); }
    DmxSeq::Player dmxPlayer;            // su secuenciador
    DataSlot<DmxSeq::Memory> dmxMemory;  // y lo que toca: la publica KoniSynth::publishDmxMemory
    // Voces de la DMX que suenan, un bit por voz (luces del panel)
    juce::uint32 dmxPlayingVoices() const noexcept { return dmxPlaying.load (std::memory_order_relaxed); }

    PaiaSequencer paia; // PAiA 3750: pads, memoria y reloj de su secuenciador


    // LED encendido de la fila de pasos (se lee desde la UI): posición en el compás del último paso, 0..15; -1 parado
    int currentLed() const noexcept { return ledStep.load (std::memory_order_relaxed); }
    // Pasos disparados desde el inicio del patrón (-1 parado): el editor de ritmos marca el paso step % numSteps
    long long currentStep() const noexcept { return stepCount.load (std::memory_order_relaxed); }

    // Patrón por índice del parámetro (0 = Off ya restado): de fábrica y, a continuación, las ranuras User 1-8 del banco de
    // usuario (Engines/UserRhythms.h). Ranura vacía o sin banco: nullptr (no suena)
    static const RhythmPattern* patternAt (int index, const UserRhythms::Bank* userBank)
    {
        const auto factory = (int) rhythmLibrary().size();
        if (index < 0) return nullptr;
        if (index < factory) return &rhythmLibrary()[(size_t) index];
        return userBank != nullptr ? userBank->pattern (index - factory) : nullptr;
    }

    // memory808: la memoria de patrones de la 808 (UserRhythms::Target::tr808); suena con el kit 808 y un BASIC RHYTHM elegido.
    // memory606: la del 606 (Target::tr606); suena con el kit 606 y un patrón (d606Pattern) o una pista (d606Track) elegidos.
    // memory909: la del 909 (Target::tr909), igual con d909Pattern / d909Track
    void render (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const Params& p, const StepClock::Transport& transport,
                 const UserRhythms::Bank* userBank, const UserRhythms::Bank* memory808 = nullptr,
                 const UserRhythms::Bank* memory606 = nullptr, const UserRhythms::Bank* memory909 = nullptr,
                 const UserRhythms::Bank* memory727 = nullptr)
    {
        const auto kitIndex = kitFromModel (p.drumModel->load()); // drumKit (1.1.0) ya no elige kit: solo drumModel
        kit.setRoms909 (rom909.current.load (std::memory_order_acquire)); // (vale todo el bloque: DataSlot)
        const auto is707 = kitIndex == kit707; // TR-707: la plataforma del 727 con sus sonidos, ROM y parámetros
        kit.setRoms727 ((is707 ? rom707 : rom727).current.load (std::memory_order_acquire), is707);
        {
            const auto& lv = is707 ? p.d707Level : p.d727Level;
            const auto* interp = is707 ? p.d707Interp : p.d727Interp;
            std::array<float, 10> levels {};
            for (size_t i = 0; i < levels.size(); ++i)
                levels[i] = lv[i] != nullptr ? lv[i]->load() : 1.0f;
            kit.set727 (levels, interp != nullptr && interp->load() > 0.5f);
        }
        if (kitIndex == kitPaia) // PAiA 3750: trimmers internos (Paia3750)
        {
            std::array<float, 6> trim {};
            for (size_t i = 0; i < trim.size(); ++i)
                trim[i] = p.paiaTrim[i] != nullptr ? p.paiaTrim[i]->load() : 0.0f;
            kit.setPaia (trim);
        }
        const auto isDmx = kitIndex == kitDmx;
        const auto* dmxRoms = romDmx.current.load (std::memory_order_acquire);
        dmx.setControls (dmxControls (p));
        const auto touchedDmxKeys = dmxTouched.exchange (0);
        if (isDmx)
            strikeTouchedDmxKeys (dmxRoms, touchedDmxKeys);
        if (dmxBeep.exchange (false) && isDmx)
            dmx.beep();
        const auto isSdsv = kitIndex == kitSdsv;
        const auto* sdsvRoms = romSdsv.current.load (std::memory_order_acquire);
        updateSdsv (p, sdsvRoms, isSdsv);
        DrumKit::Settings s;
        s.tune = std::exp2 (p.drumTune->load() / 12.0);
        s.decay = std::exp2 (2.0 * p.drumDecay->load()); // -1..1 -> ×0,25..×4
        s.tone = p.drumTone->load();
        s.snappy = p.drumSnappy->load();
        const auto accent = p.drumAccent->load();
        const auto continuousVelocity = p.drumVelocity->load() > 0.5f;
        const auto switches808 = Tr808Switches::from (p.d808Sel); // conmutadores de instrumento del 808 (solo patrones)
        // TR-808: mandos del panel por voz (Tr808Panel). Devuelve la ganancia del LEVEL y ajusta los de la voz; se leen al
        // disparar, como Tune / Decay del motor (un golpe que ya suena no cambia)
        const auto panel808 = [&p] (int voice, DrumKit::Settings& vs) -> float
        {
            using V = DrumVoice;
            using P = Tr808Panel;
            const auto k = [] (const std::atomic<float>* a) { return a != nullptr ? (double) a->load() : 0.5; };
            const auto fb = [&] (size_t i) { return (float) P::feedbackLevel (k (p.d808Level[i])); };
            switch ((V) voice)
            {
                case V::BD808:
                    vs.decay *= P::threePoint (k (p.d808BdDecay), 0.05, 0.3, 0.8) / 0.3; // 50 / 300 / 800 ms
                    vs.tone = P::offset (vs.tone, k (p.d808BdTone)); // aún la saturación del motor, no el paso bajo del original
                    return (float) P::dividerLevel (k (p.d808Level[0]));
                case V::SD808:
                    vs.tone = P::offset (vs.tone, k (p.d808SdTone));
                    vs.snappy = P::offset (vs.snappy, k (p.d808SdSnappy));
                    return fb (1);
                case V::LT808: vs.tune *= P::tuning (k (p.d808LtTune), 80.0, 90.0, 100.0); return fb (2);
                case V::LC808: vs.tune *= P::tuning (k (p.d808LtTune), 165.0, 185.0, 220.0); return fb (2);
                case V::MT808: vs.tune *= P::tuning (k (p.d808MtTune), 120.0, 135.0, 160.0); return fb (3);
                case V::MC808: vs.tune *= P::tuning (k (p.d808MtTune), 250.0, 280.0, 310.0); return fb (3);
                case V::HT808: vs.tune *= P::tuning (k (p.d808HtTune), 165.0, 185.0, 220.0); return fb (4);
                case V::HC808: vs.tune *= P::tuning (k (p.d808HtTune), 370.0, 400.0, 455.0); return fb (4);
                case V::RS808: case V::CL808: return fb (5);
                case V::CP808: case V::MA808: return fb (6);
                case V::CB808: return (float) P::dividerLevel (k (p.d808Level[7]));
                case V::CY808:
                    vs.tone = P::offset (vs.tone, k (p.d808CyTone));
                    vs.decay *= P::threePoint (k (p.d808CyDecay), 0.35, 0.8, 1.2) / 0.8; // 350 / 800 / 1200 ms
                    return fb (8);
                case V::OH808:
                    vs.decay *= P::threePoint (k (p.d808OhDecay), 0.09, 0.45, 0.6) / 0.45; // 90 / 450 / 600 ms
                    return fb (9);
                case V::CH808: return fb (10);
                default: return 1.0f;
            }
        };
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
        // TR-909: el nivel que llega a fire es el código del DAC de acento (Tr909); aquí se lee la fila de mandos del panel
        // (giro 0..1) y se devuelve la ganancia de su LEVEL. TOTAL ACCENT = Drum Accent, 32 posiciones como el firmware
        const auto tr909 = kitIndex == kit909;
        const auto* noteMap7 = isDmx ? p.dmxNoteMap : is707 ? p.d707NoteMap : p.d727NoteMap;
        const auto map727 = noteMap7 != nullptr ? juce::roundToInt (noteMap7->load()) : 0; // teclas del 727, el 707 o la DMX
        const auto ta909 = juce::roundToInt (31.0f * accent);
        const auto panel909 = [&p] (int voice, DrumKit::Settings& vs) -> double
        {
            using K = Tr909Knob;
            const auto k = [&p] (K i) { const auto* a = p.d909[(size_t) i]; return a != nullptr ? (double) a->load() : 0.5; };
            const auto set = [&vs] (double a, double b, double c) { vs.rot = { a, b, c }; };
            switch ((DrumVoice) voice)
            {
                case DrumVoice::BD909: set (k (K::bdTune), k (K::bdDecay), k (K::bdAttack)); return Tr909::levelGain (k (K::bdLevel));
                case DrumVoice::SD909: set (k (K::sdTune), k (K::sdTone), k (K::sdSnappy)); return Tr909::levelGain (k (K::sdLevel));
                case DrumVoice::LT909: set (k (K::ltTune), k (K::ltDecay), 0.5); return Tr909::levelGain (k (K::ltLevel));
                case DrumVoice::MT909: set (k (K::mtTune), k (K::mtDecay), 0.5); return Tr909::levelGain (k (K::mtLevel));
                case DrumVoice::HT909: set (k (K::htTune), k (K::htDecay), 0.5); return Tr909::levelGain (k (K::htLevel));
                case DrumVoice::RS909: set (k (K::rsLevel), 0.5, 0.5); return Tr909::levelGain (k (K::rsLevel));
                case DrumVoice::HC909: return Tr909::levelGain (k (K::hcLevel));
                case DrumVoice::CH909:
                case DrumVoice::OH909: set (k (K::chDecay), k (K::ohDecay), 0.5); return Tr909::levelGain (k (K::hhLevel));
                case DrumVoice::CR909: set (k (K::crTune), 0.5, 0.5); return Tr909::levelGain (k (K::crLevel));
                case DrumVoice::RD909: set (k (K::rdTune), 0.5, 0.5); return Tr909::levelGain (k (K::rdLevel));
                default: return 1.0;
            }
        };
        // Código de un golpe: paso normal (base 0x32) o con acento (0x50 + TOTAL ACCENT); RS y HC siempre desde 0x50. vel < 0,75
        // (pasos suaves 'o' de los patrones): el código baja en proporción (tensión del DAC menor)
        // Charles y platillos: tabla lineal (Tr909::codeLin); CH como las demás, OH / crash / ride siempre desde 0x40
        const auto code909For = [&] (int voice, float vel, bool accented)
        {
            const auto rsHc = voice == (int) DrumVoice::RS909 || voice == (int) DrumVoice::HC909;
            const auto ch = voice == (int) DrumVoice::CH909;
            const auto open = voice >= (int) DrumVoice::OH909 && voice <= (int) DrumVoice::RD909;
            const auto c = open ? Tr909::codeLin (Tr909::baseOpen, accented ? ta909 : 0)
                         : ch ? Tr909::codeLin (accented ? Tr909::baseAccent : Tr909::baseNormal, accented ? ta909 : 0)
                         : accented ? Tr909::code (Tr909::baseAccent, ta909)
                                    : Tr909::code (rsHc ? Tr909::baseAccent : Tr909::baseNormal, 0);
            return (float) c * (accented ? 1.0f : juce::jmin (1.0f, vel / 0.75f));
        };
        const auto fire = [&] (int voice, float level)
        {
            if (isDmx)
            {
                if (voice >= dmxClickVoice)
                    dmx.click (voice == dmxAccentClickVoice);
                else
                    dmx.strike (dmxRoms, voice - firstDmxVoice, level);
                return;
            }
            if (isSdsv)
            {
                strikeSdsv (sdsvRoms, voice, level);
                return;
            }
            auto vs = s;
            if (tr909)
            {
                vs.code = level;
                level = (float) panel909 (voice, vs) * Tr909::kitTrim;
            }
            else if (kitIndex == kit808)
                level *= panel808 (voice, vs);
            else if (kitIndex == kitMiniPops7 || kitIndex == kitCR78)
                level *= balanceFor (voice);
            else if (tr606 && (voice == (int) DrumVoice::OH606 || voice == (int) DrumVoice::CY606))
            {
                // OH y CY: el acento (o la velocidad) es la carga de la envolvente (DrumKit::Settings::charge), que alarga
                // el golpe además de subirlo; a la salida solo queda el nivel de la mezcla. Medido en otra unidad (HARDWARE.md
                // §6): OH a 0,5 s, -22 dB normal frente a -8 dB acentuado; acento +11,7 dB de pico (con charge 1/3 frente
                // a 1, el umbral de 0,122 da +12,4 dB al inicio y la cola, 2,2 s frente a 4,6 s)
                if (const auto mix = level606[(size_t) group606 (voice)]; mix > 0.0f)
                {
                    vs.charge = juce::jlimit (0.0, 1.0, (double) (level / mix));
                    level = mix;
                }
            }
            if (tr606)
                level *= Tr606::kitTrim;
            // PAiA 3750: sin velocidad ni acento (solo el pad ACCENT BASS): nivel fijo; con Velocity, proporcional a la nota
            if (kitIndex == kitPaia)
                level = continuousVelocity ? juce::jmin (1.0f, level / (0.75f + 0.5f * accent)) : 1.0f;
            kit.trigger ((DrumVoice) voice, level, vs);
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
        // DMX, golpe de tecla MIDI. El mapa de 24 teclas da cada variación tal cual. En el GM la elige la velocidad: suave
        // por debajo de 50 [E], acento desde 100 como en los demás kits. Con Velocity, la variación más fuerte y el volumen
        // proporcional. samplesBeforeEnd: hasta el final del bloque, para que su secuenciador la grabe en su sitio
        const auto* dmxSequences = dmxMemory.current.load (std::memory_order_acquire);
        const auto fireDmxKey = [&] (int voice, int velocity, int samplesBeforeEnd)
        {
            constexpr int softBelow = 50;
            constexpr int accentFrom = 100;
            auto strength = velocity >= accentFrom || continuousVelocity ? 1.0f : 0.75f;
            if (velocity < softBelow && ! continuousVelocity)
                strength = 0.45f;
            const auto isExactKey = map727 == 1;
            const auto level = continuousVelocity ? (float) velocity / 127.0f : 1.0f;
            const auto playedVoice = isExactKey ? voice : dmxVoiceForStrength (voice, strength);
            fire (playedVoice, level);
            if (dmxSequences != nullptr)
                dmxPlayer.playerHit (playedVoice - firstDmxVoice, samplesBeforeEnd, *dmxSequences);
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
        // Golpe de un paso de la biblioteca de ritmos, con el nivel en la escala de cada kit. vel: 1 = acento
        const auto patternHit = [&] (int sample, int voice, float vel) -> Hit
        {
            const auto isAccent = vel >= 1.0f;
            if (isDmx)
                return { sample, dmxVoiceForStrength (voice, vel), 1.0f };
            if (isSdsv)
                return { sample, voice, vel }; // la fuerza del disparo: 1 = acento
            if (tr606)
                return { sample, voice, level606For (voice, vel, isAccent) };
            if (tr909)
                return { sample, voice, code909For (voice, vel, isAccent) };
            return { sample, voice, isAccent ? 0.75f + 0.5f * accent : vel };
        };
        // Contador de 16 posiciones por compás, como el de 32 pasos (2 compases) del Mini Pops 7 (manual de Bucket Pops,
        // p. 5): los ritmos de vals saltan las posiciones 4-5 y 8-9; los de tresillo, una de cada 4 y van a 3 pasos por
        // tiempo. Con dos patrones se suman los golpes (matriz de diodos = OR) y los saltos (supuesto: OR, no publicado).
        // Así, Slow Rock + Rock suena con el Rock recorrido a saltos, que es el efecto de los ritmos de Oxygène.
        // Mini Pops 7: voces fijas (QUIJADA, GUIRO, TAMBOURINE) y BALANCE (User/Drum Machine/Mini Pops 7/HARDWARE.md).
        // Patrones [E] estimación, refinable (laguna 1: el esquema no deja leer en qué pasos suenan):
        // - GUIRO: posiciones 8 y 16 del compás. La puerta es OR (A', B', a', b') del contador [V]; supuesto: FF1 divide el
        //   oscilador entre 2 y FF2-FF4 cuentan pasos, así que la puerta cambia solo cuando los tres bits bajos del paso valen 1
        //   (pasos 8 y 16)
        // - TAMBOURINE: corcheas (posiciones 1, 3, 5... 15)
        // - QUIJADA: posición 13 (4.º tiempo), una vez por compás
        // El nivel del deslizador es lineal [E] (potenciómetro 50KB, curva B, al bus por 33k/68k/100k: falta la impedancia del bus)
        const auto lvl = [] (const std::atomic<float>* a) { return a != nullptr ? a->load() : 0.0f; };
        fixedMp = { { { DrumVoice::QUMP, lvl (p.drumQuijada), 1u << 12 },
                      { DrumVoice::GUMP, lvl (p.drumGuiro), (1u << 7) | (1u << 15) },
                      { DrumVoice::TAMP, lvl (p.drumTambourine), 0x5555u } } };
        drumBalance = p.drumBalance != nullptr ? p.drumBalance->load() : 0.5f;
        cancel78 = 0;
        if (kitIndex == kitCR78)
            for (size_t i = 0; i < p.cr78Cancel.size(); ++i)
                if (p.cr78Cancel[i] != nullptr && p.cr78Cancel[i]->load() > 0.5f)
                    cancel78 |= 1u << i;
        // TR-808 con BASIC RHYTHM 1-12 (d808Basic): suena su memoria (abajo), no los ritmos de la lista
        const auto basic808 = kitIndex == kit808 && p.d808Basic != nullptr ? juce::roundToInt (p.d808Basic->load()) : 0;
        // TR-606 con un patrón (d606Pattern) o una pista (d606Track) elegidos: suena su memoria (abajo)
        const auto choice606 = [&p] (const std::atomic<float>* a) { return a != nullptr ? juce::roundToInt (a->load()) : 0; };
        const auto pattern606 = tr606 ? juce::jlimit (0, 32, choice606 (p.d606Pattern)) : 0;
        const auto track606 = tr606 ? juce::jlimit (0, UserRhythms::Tr606Tracks::numTracks, choice606 (p.d606Track)) : 0;
        const auto mode606 = pattern606 > 0 || track606 > 0;
        const auto mode808 = basic808 > 0 || (kitIndex == kit808 && p.d808Track != nullptr && p.d808Track->load() > 0.5f);
        // TR-909 con un patrón (d909Pattern) o una pista (d909Track) elegidos: suena su memoria (abajo)
        const auto pattern909 = tr909 ? juce::jlimit (0, 96, choice606 (p.d909Pattern)) : 0;
        const auto track909 = tr909 ? juce::jlimit (0, UserRhythms::Tr909Tracks::numTracks, choice606 (p.d909Track)) : 0;
        const auto mode909 = pattern909 > 0 || track909 > 0;
        // TR-727 / TR-707 con un patrón (d727Pattern / d707Pattern) o una pista (d727Track / d707Track) elegidos: suena su
        // memoria (abajo); la pista manda
        const auto track727 = isTr7x7 (kitIndex) ? juce::jlimit (0, 4, choice606 (is707 ? p.d707Track : p.d727Track)) : 0;
        const auto pattern727 = isTr7x7 (kitIndex) && track727 == 0 ? juce::jlimit (0, 64, choice606 (is707 ? p.d707Pattern : p.d727Pattern)) : 0;
        const auto mode727 = pattern727 > 0 || track727 > 0;
        // PAiA 3750: su secuenciador (en marcha o programando) calla la lista de ritmos, como las memorias de los demás
        const auto playPaiaSound = [&] (int sample, int sound)
        {
            if (numHits < (int) hits.size())
                hits[(size_t) numHits++] = { sample, (int) DrumVoice::WBPA + sound, 0.75f + 0.5f * accent }; // nivel fijo del aparato
        };
        const auto modePaia = kitIndex == kitPaia
                              && paia.process (out.getNumSamples(), sampleRate, (double) p.drumTempo->load(), transport, playPaiaSound);
        // DMX con una secuencia (dmxSequence) o una canción (dmxSong) elegidas: suena su memoria (más abajo)
        DmxSeq::Player::Selection dmxSelection;
        if (isDmx && p.dmxSequence != nullptr && p.dmxSong != nullptr)
            dmxSelection = { juce::roundToInt (p.dmxSequence->load()) - 1, juce::roundToInt (p.dmxSong->load()) - 1 };
        const auto modeDmx = dmxSelection.isOn();
        // Con una memoria en marcha, la lista de ritmos (Pattern, + Pattern) calla
        const auto memoryMode = mode808 || mode606 || mode909 || mode727 || modePaia || modeDmx;
        // Parado por PANIC: vuelve, desde el principio, si se elige otra cosa (ritmo de la lista, memoria o pista, teclas del
        // CR-78, kit; también al cargar un preset) o con Play del lateral (resumeRhythm). Antes solo volvía con una nota MIDI:
        // con un CC 120 del controlador, elegir ritmos con el ratón no hacía nada
        if (rhythmStopped)
        {
            const auto raw = [] (const std::atomic<float>* a) { return a != nullptr ? juce::roundToInt (a->load()) : 0; };
            const std::array<int, 15> sel { kitIndex, raw (p.drumPattern), raw (p.drumPattern2), basic808,
                                            kitIndex == kit808 ? raw (p.d808Track) : 0, pattern606, track606, pattern909, track909,
                                            pattern727, track727, kitIndex == kitCR78 ? raw (p.cr78Row1) : 0,
                                            kitIndex == kitCR78 ? raw (p.cr78Row2) : 0,
                                            dmxSelection.sequence, dmxSelection.song };
            if (! stopSelTaken)
            {
                stopSel = sel;
                stopSelTaken = true;
            }
            if (sel != stopSel || resumeRhythm.exchange (false))
            {
                rhythmStopped = false;
                clock.restart();
            }
        }
        else
            resumeRhythm.store (false); // Play con el ritmo en marcha: no queda pendiente para un PANIC posterior
        if (isDmx && dmxSequences != nullptr)
        {
            const auto add = [&] (int sample, int voice)
            {
                if (numHits < (int) hits.size())
                    hits[(size_t) numHits++] = { sample, voice, 1.0f };
            };
            const auto addDrum = [&] (int sample, int drum) { add (sample, firstDmxVoice + drum); };
            const auto addClick = [&] (int sample, bool isAccent)
            {
                add (sample, isAccent ? dmxAccentClickVoice : dmxClickVoice);
            };
            dmxPlayer.process (out.getNumSamples(), (double) p.drumTempo->load(), transport, *dmxSequences,
                               rhythmStopped ? DmxSeq::Player::Selection() : dmxSelection, addDrum, addClick);
            for (int drum = 0; drum < DmxSeq::numDrums; ++drum) // las teclas del panel sonaron al empezar el bloque
                if ((touchedDmxKeys >> drum & 1u) != 0)
                    dmxPlayer.playerHit (drum, out.getNumSamples(), *dmxSequences);
        }
        else
            dmxPlayer.stop();
        const std::array<const RhythmPattern*, 2> active { memoryMode ? nullptr : patternAt (pattern, userBank),
                                                           memoryMode ? nullptr : patternAt (pattern2, userBank) };
        std::array<unsigned, 2> ownSkips {};
        unsigned skips = 0;
        auto stepsPerBeat = 4;
        for (size_t k = 0; k < 2; ++k)
            if (active[k] != nullptr)
            {
                ownSkips[k] = skipMask (*active[k]);
                skips |= ownSkips[k];
                if (active[k]->stepsPerBeat != 4) // tresillo (3) o las rejillas de la 808 (6, 8)
                    stepsPerBeat = active[k]->stepsPerBeat;
            }
        std::array<int, 16> playable {};
        int numPlayable = 0;
        for (int c = 0; c < 16; ++c)
            if ((skips >> c & 1u) == 0)
                playable[(size_t) numPlayable++] = c;
        const auto anyPattern = active[0] != nullptr || active[1] != nullptr;
        const auto tempo = (double) p.drumTempo->load() * (kitIndex == kit808 && p.d808Fine != nullptr ? Tr808Panel::fine (p.d808Fine->load()) : 1.0);

        // TR-808: secuenciador de la memoria (User/Drum Machine/TR-808/HARDWARE.md §10, Owner's Manual p. 12-13, 19-21). Cada
        // compás es una sección entera (largo y PRE-SCALE propios). De dónde sale el patrón de cada compás:
        // - RHYTHM TRACK PLAY (d808Track 1-12): el número grabado en la pista; una composición sigue en la pista siguiente y
        //   al llegar a su final vuelve a empezar (OM p. 20). Sin fills ni intro: los que se grabaron ya están en la pista
        // - MANUAL PLAY / COMPOSE: INTRO (TAP parado: el I/F elegido una vez, no cuenta), FILL IN (TAP en marcha, o AUTO FILL
        //   IN cada 2-16 compases: el último del ciclo) o el BASIC RHYTHM elegido
        // La variación no se graba: A, B o AB alternos (BASIC) y A o B (I/F) se aplican al tocar (OM p. 20). COMPOSE graba el
        // número de cada compás que suena desde START (composed[]; la UI lo recoge y guarda la pista). Sobre una pista con
        // compases (sin CLEAR) es edición: suena la pista y, desde que se elige otro BASIC RHYTHM, se graba el elegido; un
        // I/F elegido sustituye ese compás; el total de compases no cambia (OM p. 20-21). Un cambio entra en el compás
        // siguiente. Simplificaciones [E]: el matiz de que un ritmo elegido en el primer tiempo empieza en el segundo no se
        // reproduce; si dos compases seguidos cambian de rejilla, el cambio de velocidad del reloj entra al bloque siguiente
        const auto track808 = kitIndex == kit808 && p.d808Track != nullptr ? juce::roundToInt (p.d808Track->load()) : 0;
        if (! mode808)
        {
            if (m808Running && composing.load())
                composing.store (false); // parar termina la composición
            m808Running = false;
            playing808.store (0, std::memory_order_relaxed);
            basicAb808.store (-1, std::memory_order_relaxed);
        }
        else if (! rhythmStopped)
        {
            const auto choice = [] (const std::atomic<float>* a) { return a != nullptr ? juce::roundToInt (a->load()) : 0; };
            const auto ifNow = juce::jlimit (0, 3, choice (p.d808IfPattern));
            if (! m808Running) // arranque: desde el principio
            {
                clock.restart();
                m808Pos = -1;
                m808Slot = -1;
                m808Count = 0;
                m808LastAb = 1;
                m808Grid = 0;
                m808TrackStart = m808TrackPos = juce::jlimit (0, UserRhythms::numTracks - 1, track808 - 1) * UserRhythms::trackMeasures;
                if (const auto start = composeArm.exchange (-1); start >= 0 && track808 <= 0)
                {
                    m808ComposePos = start;
                    m808ComposeEdit = composeEditArm.load();
                    m808Editing = false;
                    m808StartBasic = basic808;
                    m808LastIf = ifNow;
                    composeEnded.store (false);
                    composing.store (true);
                }
                else
                    composing.store (false);
                m808Running = true;
            }
            const auto* trackData = memory808 != nullptr ? &memory808->tracks : nullptr;
            const auto trackAt = [&] (int i) { return trackData != nullptr && i >= 0 && i < UserRhythms::trackSlots ? (int) (*trackData)[(size_t) i] : 0; };
            const auto nextMeasure = [&]
            {
                auto number = -1;
                const auto isComposing = composing.load();
                if (track808 > 0 && ! isComposing) // RHYTHM TRACK PLAY
                {
                    if (m808TrackPos >= UserRhythms::trackSlots || trackAt (m808TrackPos) == 0)
                        m808TrackPos = m808TrackStart;
                    number = trackAt (m808TrackPos++); // 0: pista vacía, compás en silencio
                }
                else if (isComposing && m808ComposeEdit)
                {
                    if (trackAt (m808ComposePos) == 0) // final de la pista: la edición no cambia el total
                    {
                        composeEnded.store (true);
                        composing.store (false);
                    }
                    else if (ifNow != m808LastIf) // I/F elegido: sustituye este compás
                        number = 13 + ifNow;
                    else if (m808Editing || basic808 != m808StartBasic)
                        m808Editing = true; // desde aquí, lo elegido
                    else
                        number = trackAt (m808ComposePos);
                }
                m808LastIf = ifNow;
                if (number < 0 && loopIf808.load()) // 1st / 2nd PART escribiendo un INTRO/FILL IN: suena ese, en bucle (OM p. 16)
                    number = 13 + ifNow;
                else if (number < 0) // MANUAL PLAY / COMPOSE: intro, fill o el BASIC RHYTHM elegido
                {
                    static constexpr int every[] { 0, 2, 4, 8, 12, 16 }; // MEASURES: MANUAL, 2, 4, 8, 12, 16
                    const auto n = every[juce::jlimit (0, 5, choice (p.d808Measures))];
                    if (m808Pos < 0 && intro808.exchange (false)) // INTRO (no cuenta para AUTO FILL IN)
                        number = 13 + ifNow;
                    else
                    {
                        const auto fill = fill808.exchange (false) || (n > 0 && (m808Count + 1) % n == 0);
                        ++m808Count;
                        number = fill ? 13 + ifNow : juce::jlimit (1, 12, basic808);
                    }
                }
                // Número -> patrón con la variación de ahora (OM p. 20)
                if (number <= 0)
                    m808Slot = -2; // compás vacío
                else if (number <= 12)
                {
                    const auto variation = choice (p.d808BasicVar); // 0 A, 1 AB, 2 B
                    const auto ab = variation == 1 ? 1 - m808LastAb : variation == 2 ? 1 : 0;
                    m808LastAb = ab;
                    m808Slot = UserRhythms::memorySlot (number, ab);
                    basicAb808.store (ab, std::memory_order_relaxed);
                }
                else
                    m808Slot = UserRhythms::memorySlot (number, juce::jlimit (0, 1, choice (p.d808IfVar)));
                if (composing.load()) // COMPOSE: se graba el número del compás (la UI lo recoge)
                {
                    if (m808ComposePos < UserRhythms::trackSlots)
                    {
                        composed[(size_t) m808ComposePos].store (juce::jmax (0, number));
                        composeEnd.store (++m808ComposePos);
                    }
                    else // 768 compases: memoria llena
                    {
                        composeEnded.store (true);
                        composing.store (false);
                    }
                }
                playing808.store (juce::jmax (0, number), std::memory_order_relaxed);
            };
            // Sección en curso (borrada, sin escribir o compás vacío: 16 pasos de silencio, como la 808 tras CLEAR, OM p. 18)
            const auto section = [&]() -> const RhythmPattern* { return memory808 != nullptr ? memory808->pattern (m808Slot) : nullptr; };
            if (m808Slot == -1)
                nextMeasure();
            const auto* now = section();
            const auto grid = now != nullptr ? now->stepsPerBeat : 4;
            // Rejilla nueva (PRE-SCALE de otro patrón): la fracción del paso en curso pasa a la nueva escala, así el
            // siguiente paso llega a su hora (reloj libre; con el host, la posición se recalcula sola)
            if (m808Grid > 0 && grid != m808Grid && clock.lastFired >= 0)
                clock.pos = (double) clock.lastFired + (clock.pos - (double) clock.lastFired) * grid / m808Grid;
            m808Grid = grid;
            clock.process (out.getNumSamples(), sampleRate, tempo, grid, grid == 4 ? (double) p.drumSwing->load() : 0.0, transport,
                [&] (int sample, long long)
                {
                    const auto* sec = section();
                    if (++m808Pos >= (sec != nullptr ? sec->numSteps : 16))
                    {
                        nextMeasure();
                        m808Pos = 0;
                        sec = section();
                    }
                    if (sec == nullptr)
                        return;
                    for (const auto& [slot, lane] : sec->lanes)
                        if (const auto vel = stepVelocity (lane[(size_t) m808Pos], *sec, (size_t) m808Pos); vel > 0.0f)
                            if (const auto voice = channel808 (slotVoice (kit808, slot), switches808); voice >= 0 && numHits < (int) hits.size())
                                hits[(size_t) numHits++] = { sample, voice, vel < 1.0f ? vel : 0.75f + 0.5f * accent };
                });
        }

        // TR-606: secuenciador de su memoria (User/Drum Machine/TR-606/HARDWARE.md, Panel y funcionamiento §2; OM p. 23-31).
        // Cada compás es un patrón entero (largo 1-16 y SCALE propios). De dónde sale:
        // - TRACK PLAY (d606Track): el patrón grabado en ese compás de la pista. Tras el compás D.C. vuelve al compás 1; TAP
        //   (segno606) salta al compás D.S. al acabar el compás en curso (OM p. 30; la p. 19 dice "immediately": laguna 3, se
        //   sigue la p. 30, que lo detalla). Arranca en el compás que la UI deja en trackStart606 (BAR RESET, FUNCTION + BAR).
        //   Pista sin D.C. que se acaba (compás vacío o fin de la memoria de la canción): vuelve al compás 1 [E: el OM no lo dice]
        // - PATTERN PLAY / WRITE y TRACK WRITE (d606Pattern + d606Chain): el patrón y, en cadena, los siguientes de su bloque
        //   de 4 teclas. Un cambio entra al acabar el compás (OM p. 23); un patrón o una cadena nuevos empiezan por su primer
        //   patrón [E: laguna 10]. En TRACK WRITE la UI escribe la pista con TAP: el motor solo toca lo elegido
        // Patrón sin escribir: 16 pasos de silencio con SCALE 1 [E: el estado de fábrica no consta, laguna 8]. STEP RESET
        // (stepReset606): el patrón en curso vuelve a su primer paso (OM p. 18 "first Step of the current Rhythm"; laguna 2).
        // OH escrito sobre CH en el mismo paso: suena el CH con acento (OM p. 9, nota de la fig. 2) y el OH no
        if (! mode606)
        {
            m606Running = false;
            playing606.store (0, std::memory_order_relaxed);
            bar606.store (-1, std::memory_order_relaxed);
        }
        else if (! rhythmStopped)
        {
            namespace T6 = UserRhythms::Tr606Tracks;
            const auto* data606 = memory606 != nullptr ? &memory606->tracks606 : nullptr;
            const auto barAt = [&] (int i) { return data606 != nullptr && i >= 0 && i < T6::slots ? (int) data606->bars[(size_t) i] : 0; };
            if (! m606Running || track606 != m606Track) // arranque (u otra pista): desde el compás que dejó la UI
            {
                clock.restart();
                m606Pos = -1;
                m606Slot = -1;
                m606Grid = 0;
                m606Track = track606;
                m606Source = { -1, -1 };
                m606ChainPos = 0;
                m606TrackPos = -1;
                m606Running = true;
            }
            const auto nextBar = [&]
            {
                if (track606 > 0) // TRACK PLAY
                {
                    const auto base = T6::base (track606), end = base + T6::songLength (track606);
                    const auto t = (size_t) (track606 - 1);
                    const auto segno = data606 != nullptr ? data606->segno[t] : 0, dc = data606 != nullptr ? data606->dc[t] : 0;
                    auto pos = m606TrackPos;
                    if (pos < 0)
                        pos = juce::jlimit (base, end - 1, trackStart606.load());
                    else if (segno606.exchange (false) && segno > 0)
                        pos = base + segno - 1;
                    else if (dc > 0 && pos == base + dc - 1)
                        pos = base;
                    else
                        ++pos;
                    if (pos >= end || barAt (pos) == 0)
                        pos = base;
                    m606TrackPos = pos;
                    m606Slot = barAt (pos) > 0 ? barAt (pos) - 1 : -2; // pista vacía: compás en silencio
                    bar606.store (pos, std::memory_order_relaxed);
                }
                else // PATTERN PLAY / WRITE, TRACK WRITE
                {
                    const auto blockEnd = (pattern606 - 1) / 4 * 4 + 4; // último patrón (1-32) del bloque de 4 teclas
                    const auto chain = juce::jlimit (1, blockEnd - pattern606 + 1, choice606 (p.d606Chain) + 1);
                    const std::array<int, 2> source { pattern606, chain };
                    m606ChainPos = source != m606Source ? 0 : (m606ChainPos + 1) % chain;
                    m606Source = source;
                    m606Slot = pattern606 - 1 + m606ChainPos;
                    bar606.store (-1, std::memory_order_relaxed);
                }
                playing606.store (m606Slot >= 0 ? m606Slot + 1 : 0, std::memory_order_relaxed);
            };
            const auto section = [&]() -> const RhythmPattern* { return memory606 != nullptr ? memory606->pattern (m606Slot) : nullptr; };
            if (m606Slot == -1)
                nextBar();
            const auto* now = section();
            const auto grid = now != nullptr ? now->stepsPerBeat : 4;
            // SCALE nueva: la fracción del paso en curso pasa a la nueva escala (como la PRE-SCALE de la 808)
            if (m606Grid > 0 && grid != m606Grid && clock.lastFired >= 0)
                clock.pos = (double) clock.lastFired + (clock.pos - (double) clock.lastFired) * grid / m606Grid;
            m606Grid = grid;
            clock.process (out.getNumSamples(), sampleRate, tempo, grid, grid == 4 ? (double) p.drumSwing->load() : 0.0, transport,
                [&] (int sample, long long)
                {
                    const auto* sec = section();
                    if (stepReset606.exchange (false))
                        m606Pos = -1;
                    if (++m606Pos >= (sec != nullptr ? sec->numSteps : 16))
                    {
                        nextBar();
                        m606Pos = 0;
                        sec = section();
                    }
                    if (sec == nullptr)
                        return;
                    const auto cellOf = [&] (DrumSlot which)
                    {
                        for (const auto& [slot, lane] : sec->lanes)
                            if (slot == which) return lane[(size_t) m606Pos];
                        return '.';
                    };
                    const auto ohOnCh = cellOf (DrumSlot::OH) != '.' && cellOf (DrumSlot::CH) != '.';
                    for (const auto& [slot, lane] : sec->lanes)
                    {
                        const auto vel = stepVelocity (lane[(size_t) m606Pos], *sec, (size_t) m606Pos);
                        if (vel <= 0.0f || (ohOnCh && slot == DrumSlot::OH))
                            continue;
                        const auto accented = vel >= 1.0f || (ohOnCh && slot == DrumSlot::CH);
                        if (const auto voice = slotVoice (kit606, slot); voice >= 0 && numHits < (int) hits.size())
                            hits[(size_t) numHits++] = { sample, voice, level606For (voice, accented ? 1.0f : vel, accented) };
                    }
                });
        }

        // TR-909: secuenciador de su memoria (User/Drum Machine/TR-909/HARDWARE.md §3; Lemus docs/sequencer.md y firmware.md).
        // Cada compás es un patrón entero (último paso 1-16, escala, shuffle y flam propios). De dónde sale:
        // - TRACK PLAY (d909Track): el patrón de cada compás de la pista; al acabar, para (OM p. 18), o vuelve al compás 1 con
        //   CYCLE (cycle909). Arranca en el compás que deja la UI (trackStart909)
        // - PATTERN PLAY (d909Pattern): el patrón y, si está encadenado, toda su cadena desde el primero (OM p. 28); con dos
        //   teclas a la vez (block909), los patrones entre ellas por turno (OM p. 14). Un cambio entra al acabar el compás
        // STOP/CONT: la UI pone el parámetro a Off; con cont909 el arranque siguiente sigue donde se paró (OM p. 14).
        // Niveles: código del DAC = tabla[(base + TA) >> 1] >> 1, TA = TOTAL ACCENT (0-31) solo en los pasos de su fila
        // (firmware.md "Accent codes"). Shuffle (firmware.md "Timing"): en semicorcheas el 2.º paso de cada par se retrasa s
        // ticks de 1/48 de negra (s = tecla - 1); en fusas, s / 2 (entero); en tresillos, nada; con un último paso impar, el
        // último no se retrasa. Flam: el adorno en el paso con el código normal y la principal N periodos de grupo después
        // (≈ 4,06 ms) con el de acento; N = f + 5 en HT y en el primer flam tras START, si no f + 4 o f + 5 según la fase del
        // paso frente al barrido. Simplificaciones [E]: esa fase se toma del barrido de 2,03 ms contado desde START; los dos
        // grupos de disparo (2 ms entre BD/SD/LT/MT y el resto) no se reproducen; un cambio de rejilla entra al bloque siguiente
        if (! mode909)
        {
            if (m909Running)
                clock.swingBase = 0;
            m909Running = false;
            playing909.store (0, std::memory_order_relaxed);
            bar909.store (-1, std::memory_order_relaxed);
        }
        else if (! rhythmStopped)
        {
            namespace T9 = UserRhythms::Tr909Tracks;
            const auto* data909 = memory909 != nullptr ? &memory909->tracks909 : nullptr;
            const auto patternAt909 = [&] (int slot) -> const RhythmPattern* { return memory909 != nullptr ? memory909->pattern (slot) : nullptr; };
            const auto chainedAt = [&] (int slot) { const auto* q = patternAt909 (slot); return q != nullptr && q->chained; };
            // START con la pista acabada (el parámetro no cambia: sigue en la misma pista): de nuevo desde su compás de arranque
            if (restart909.exchange (false) && m909Ended)
                m909Running = false;
            if (! m909Running || track909 != m909Track)
            {
                clock.restart();
                const auto resume = cont909.exchange (false) && m909Running == false && m909Track == track909 && m909Slot >= 0
                                    && ! m909Ended;
                if (resume) // STOP/CONT: el paso siguiente al último que sonó, con la paridad del shuffle de su compás
                    clock.swingBase = -(long long) (m909Pos + 1);
                else
                {
                    m909Pos = -1;
                    m909Slot = -1;
                    m909Source = { -1, -1 };
                    m909TrackPos = -1;
                    m909Ended = false;
                    ended909.store (false);
                }
                m909Grid = 0;
                m909Track = track909;
                m909FirstFlam = true;
                m909Samples = 0;
                numFlam909 = 0;
                m909Running = true;
            }
            const auto nextBar = [&]
            {
                if (track909 > 0) // TRACK PLAY
                {
                    const auto t = (size_t) (track909 - 1);
                    const auto length = data909 != nullptr ? data909->length[t] : 0;
                    auto pos = m909TrackPos < 0 ? juce::jmax (0, trackStart909.load()) : m909TrackPos + 1;
                    if (pos >= length)
                    {
                        if (cycle909.load() && length > 0)
                            pos = 0;
                        else
                        {
                            m909Ended = true; // final de la pista: para
                            ended909.store (true);
                            m909Slot = -2;
                            bar909.store (-1, std::memory_order_relaxed);
                            playing909.store (0, std::memory_order_relaxed);
                            return;
                        }
                    }
                    m909TrackPos = pos;
                    m909Slot = T9::slotOf (track909 - 1, data909->bars[t][(size_t) pos]);
                    bar909.store (pos, std::memory_order_relaxed);
                }
                else // PATTERN PLAY: el patrón, su cadena o el bloque elegido
                {
                    const auto first = pattern909 - 1;
                    const auto groupStart = first / 16 * 16, groupEnd = groupStart + 15;
                    auto a = first, b = first;
                    // Bloque de un solo patrón (blk == first): PATTERN WRITE, que repite el que se escribe sin su cadena
                    if (const auto blk = block909.load() - 1; blk >= first && blk <= groupEnd)
                        b = blk;
                    else
                    {
                        while (a > groupStart && chainedAt (a - 1)) --a;
                        while (b < groupEnd && chainedAt (b)) ++b;
                    }
                    const std::array<int, 2> source { a, b };
                    m909Slot = source != m909Source || m909Slot < a || m909Slot >= b ? a : m909Slot + 1;
                    m909Source = source;
                    bar909.store (-1, std::memory_order_relaxed);
                }
                playing909.store (m909Slot >= 0 ? m909Slot + 1 : 0, std::memory_order_relaxed);
            };
            const auto section = [&]() { return m909Slot >= 0 ? patternAt909 (m909Slot) : nullptr; };
            if (m909Slot == -1)
                nextBar();
            const auto* now = section();
            const auto grid = now != nullptr ? now->stepsPerBeat : 4;
            const auto shuffle = now != nullptr ? now->shuffle : 0;
            const auto swing = grid == 4 ? shuffle / 12.0 : grid == 8 ? (shuffle / 2) / 6.0 : 0.0;
            if (m909Grid > 0 && grid != m909Grid && clock.lastFired >= 0)
                clock.pos = (double) clock.lastFired + (clock.pos - (double) clock.lastFired) * grid / m909Grid;
            m909Grid = grid;
            const auto scanSamples = sampleRate * 2.03e-3, groupSamples = sampleRate * 4.06e-3;
            const auto code909Seq = [&] (int voice, bool accented, int ta)
            {
                const auto rsHc = voice == (int) DrumVoice::RS909 || voice == (int) DrumVoice::HC909;
                const auto open = voice >= (int) DrumVoice::OH909 && voice <= (int) DrumVoice::RD909;
                return (float) (open ? Tr909::codeLin (Tr909::baseOpen, ta)
                              : voice == (int) DrumVoice::CH909 ? Tr909::codeLin (accented ? Tr909::baseAccent : Tr909::baseNormal, ta)
                              : Tr909::code (rsHc || accented ? Tr909::baseAccent : Tr909::baseNormal, ta));
            };
            const auto guide = guide909.load();
            clock.process (out.getNumSamples(), sampleRate, tempo, grid, swing, transport,
                [&] (int sample, long long step)
                {
                    if (m909Ended)
                        return;
                    const auto* sec = section();
                    if (++m909Pos >= (sec != nullptr ? sec->numSteps : 16))
                    {
                        nextBar();
                        m909Pos = 0;
                        sec = section();
                    }
                    if (m909Pos == 0)
                        clock.swingBase = step; // cada compás empieza en par
                    if (m909Ended)
                        return;
                    // Guía de TAP WRITE (CYCLE/GUIDE, OM p. 14): Rim Shot en cada negra, con el código 22 del DAC6 en la
                    // primera del compás y 7 en las demás (firmware.md "Accent codes"); no se graba
                    if (guide && m909Pos % juce::jmax (1, sec != nullptr ? sec->stepsPerBeat : 4) == 0 && numHits < (int) hits.size())
                        hits[(size_t) numHits++] = { sample, (int) DrumVoice::RS909, m909Pos == 0 ? 22.0f : 7.0f };
                    if (sec == nullptr)
                        return;
                    const auto pos = (size_t) m909Pos;
                    const auto ta = sec->totalAccent != nullptr && sec->totalAccent[pos] == 'X' ? ta909 : 0;
                    // El charles guarda uno por paso (bits 4-5: CH, CH con acento u OH); si un fichero trae los dos, OH
                    auto open = false;
                    for (const auto& [slot, lane] : sec->lanes)
                        open = open || (slot == DrumSlot::OH && lane[pos] != '.');
                    for (const auto& [slot, lane] : sec->lanes)
                    {
                        const auto c = lane[pos];
                        const auto voice = slotVoice (kit909, slot);
                        if (c == '.' || voice < 0 || (open && slot == DrumSlot::CH) || numHits >= (int) hits.size())
                            continue;
                        if (c != 'F')
                        {
                            hits[(size_t) numHits++] = { sample, voice, code909Seq (voice, c == 'X', ta) };
                            continue;
                        }
                        hits[(size_t) numHits++] = { sample, voice, code909Seq (voice, false, ta) };
                        const auto scan = (long long) ((double) (m909Samples + sample) / scanSamples);
                        const auto n = sec->flam + (m909FirstFlam || voice == (int) DrumVoice::HT909 ? 5 : 4 + (int) (scan & 1));
                        m909FirstFlam = false;
                        if (numFlam909 < (int) flam909.size())
                            flam909[(size_t) numFlam909++] = { sample + juce::roundToInt (n * groupSamples), voice, code909Seq (voice, true, ta) };
                    }
                });
            // Notas principales de los flam que caen en este bloque; las demás, al siguiente
            for (int k = 0; k < numFlam909;)
            {
                auto& f = flam909[(size_t) k];
                if (f.due < out.getNumSamples())
                {
                    if (numHits < (int) hits.size())
                        hits[(size_t) numHits++] = { juce::jmax (0, f.due), f.voice, f.code };
                    f = flam909[(size_t) --numFlam909];
                }
                else
                {
                    f.due -= out.getNumSamples();
                    ++k;
                }
            }
            phase909.store (clock.lastFired >= 0 ? (float) juce::jlimit (0.0, 1.0, clock.pos - (double) clock.lastFired) : 0.0f,
                            std::memory_order_relaxed);
            std::stable_sort (hits.begin(), hits.begin() + numHits, [] (const Hit& x, const Hit& y) { return x.sample < y.sample; });
            m909Samples += out.getNumSamples();
        }

        // TR-727: secuenciador de su memoria (User/Drum Machine/TR-727/HARDWARE.md §9.1; OM p. 11-29 [L]). Cada compás es un
        // patrón entero (último paso 1-16, escala, shuffle y flam propios). De dónde sale:
        // - TRACK PLAY (d727Track): el patrón de cada compás de la pista y, si está en una cadena, la cadena entera (p. 22,
        //   29); al acabar, para ("it will play till the end, then stop", p. 23). Arranca en el compás que deja la UI
        //   (trackStart727)
        // - PATTERN PLAY (d727Pattern): el patrón y, si está encadenado, toda su cadena desde el primero ("select any of the
        //   Patterns which belong to the Chain and the whole chain will play", p. 29); en STEP / TAP WRITE (single727), solo
        //   el patrón que se escribe. Un cambio entra al acabar el compás (p. 18)
        // STOP/CONT: la UI pone el parámetro a Off; con cont727 el arranque siguiente sigue donde se paró (p. 13, 18, 23).
        // Del firmware OS v1.0 (HARDWARE.md §9.9, leído en el código):
        // - Acento: código del DAC de acento de 6 bits por paso, según la posición del deslizador AC (0-15; tabla FF18h): sin
        //   acento 20, débil 20 + pos, fuerte FF28h (20 ... 56). El DAC es la tensión a la que se carga la envolvente: nivel
        //   proporcional al código (lineal, como supone MAME [E]), con el código 20 en 0,75 (el nivel de una nota MIDI)
        // - Flam (congas y timbales; teclas 10-13, f = 1-4): adorno en el paso con el código del paso y la principal con el
        //   código + 3 (DDD4h), n = 8, 11, 15, 20 cuentas de 2,8 ms después (tabla FF3Ch; cuenta cada 4.ª interrupción OCF de
        //   700 µs): entre (n - 1) y n cuentas según la fase del temporizador; aquí el centro, (n - 0,5) · 2,8 ms = 21,0 /
        //   29,4 / 40,6 / 54,6 ms (+-1,4 ms). Tecla 9 (f = 0): sin flam, el paso suena una vez
        // - Shuffle (teclas 2-5, s = 1-4; 0xE876): el paso par dura v pulsos más y el impar v menos, así que el impar empieza v
        //   pulsos tarde. Semicorcheas (6 pulsos por paso): v = 1, 2, 3, 4 (FF40h), s/6 de paso; fusas (3 pulsos): v = 1, 1, 2, 2
        //   (FF44h), 1/3 o 2/3 de paso; tresillos: ninguno
        // TAP WRITE con la guía (guide727): agogó alto en cada negra, que no se graba (p. 15)
        if (! mode727)
        {
            if (m727Running)
                clock.swingBase = 0;
            m727Running = false;
            playing727.store (0, std::memory_order_relaxed);
            bar727.store (-1, std::memory_order_relaxed);
        }
        else if (! rhythmStopped)
        {
            namespace T7 = UserRhythms::Tr727Tracks;
            const auto* data727 = memory727 != nullptr ? &memory727->tracks727 : nullptr;
            const auto patternAt727 = [&] (int slot) -> const RhythmPattern* { return memory727 != nullptr ? memory727->pattern (slot) : nullptr; };
            const auto chainedAt = [&] (int slot) { const auto* q = patternAt727 (slot); return q != nullptr && q->chained; };
            // Cadena (primer y último patrón, 0..63) del patrón n: contiguos del mismo grupo de 16
            const auto chainOf = [&] (int n) -> std::array<int, 2>
            {
                const auto groupStart = n / 16 * 16, groupEnd = groupStart + 15;
                auto a = n, b = n;
                while (a > groupStart && chainedAt (a - 1)) --a;
                while (b < groupEnd && chainedAt (b)) ++b;
                return { a, b };
            };
            // START con la pista acabada (el parámetro no cambia): de nuevo desde su compás de arranque
            if (restart727.exchange (false) && m727Ended)
                m727Running = false;
            if (kitIndex != m727Kit) // del 727 al 707 o al revés: otra memoria, desde el principio
            {
                m727Running = false;
                m727Track = -1;
                m727Kit = kitIndex;
            }
            if (! m727Running || track727 != m727Track)
            {
                clock.restart();
                const auto resume = cont727.exchange (false) && ! m727Running && m727Track == track727 && m727Slot >= 0 && ! m727Ended;
                if (resume) // STOP/CONT: el paso siguiente, con la paridad del shuffle
                    clock.swingBase = -(long long) (m727Pos + 1);
                else
                {
                    m727Pos = -1;
                    m727Slot = -1;
                    m727Source = { -1, -1 };
                    m727TrackPos = -1;
                    m727Ended = false;
                    ended727.store (false);
                }
                m727Grid = 0;
                m727Track = track727;
                numFlam727 = 0;
                m727Running = true;
            }
            const auto nextBar = [&]
            {
                if (track727 > 0) // TRACK PLAY: el resto de la cadena del compás y, después, el compás siguiente
                {
                    if (m727Slot >= 0 && m727Slot < m727Source[1])
                    {
                        ++m727Slot;
                        playing727.store (m727Slot + 1, std::memory_order_relaxed);
                        return;
                    }
                    const auto t = (size_t) (track727 - 1);
                    const auto length = data727 != nullptr ? data727->length[t] : 0;
                    const auto pos = m727TrackPos < 0 ? juce::jmax (0, trackStart727.load()) : m727TrackPos + 1;
                    if (pos >= length)
                    {
                        m727Ended = true; // final de la pista: para
                        ended727.store (true);
                        m727Slot = -2;
                        bar727.store (-1, std::memory_order_relaxed);
                        playing727.store (0, std::memory_order_relaxed);
                        return;
                    }
                    m727TrackPos = pos;
                    m727Source = chainOf (data727->bars[t][(size_t) pos] - 1);
                    m727Slot = m727Source[0];
                    bar727.store (pos, std::memory_order_relaxed);
                }
                else // PATTERN PLAY: el patrón o su cadena (escribiendo, solo el patrón)
                {
                    const auto first = pattern727 - 1;
                    const auto source = single727.load() ? std::array<int, 2> { first, first } : chainOf (first);
                    m727Slot = source != m727Source || m727Slot < source[0] || m727Slot >= source[1] ? source[0] : m727Slot + 1;
                    m727Source = source;
                    bar727.store (-1, std::memory_order_relaxed);
                }
                playing727.store (m727Slot >= 0 ? m727Slot + 1 : 0, std::memory_order_relaxed);
            };
            const auto section = [&]() { return m727Slot >= 0 ? patternAt727 (m727Slot) : nullptr; };
            if (m727Slot == -1)
                nextBar();
            const auto* now = section();
            const auto grid = now != nullptr ? now->stepsPerBeat : 4;
            const auto shuffle = now != nullptr ? now->shuffle : 0;
            const auto swing = shuffle <= 0 ? 0.0 : grid == 4 ? shuffle / 6.0 : grid == 8 ? ((shuffle + 1) / 2) / 3.0 : 0.0;
            if (m727Grid > 0 && grid != m727Grid && clock.lastFired >= 0)
                clock.pos = (double) clock.lastFired + (clock.pos - (double) clock.lastFired) * grid / m727Grid;
            m727Grid = grid;
            const auto guide = guide727.load();
            clock.process (out.getNumSamples(), sampleRate, tempo, grid, swing, transport,
                [&] (int sample, long long step)
                {
                    if (m727Ended)
                        return;
                    const auto* sec = section();
                    if (++m727Pos >= (sec != nullptr ? sec->numSteps : 16))
                    {
                        nextBar();
                        m727Pos = 0;
                        sec = section();
                    }
                    if (m727Pos == 0)
                        clock.swingBase = step; // cada compás empieza en par
                    if (m727Ended)
                        return;
                    const auto beat = sec != nullptr ? juce::jmax (1, sec->stepsPerBeat) : 4;
                    if (guide && m727Pos % beat == 0 && numHits < (int) hits.size()) // guía: agogó alto (727) o Rim Shot (707) en cada negra
                        hits[(size_t) numHits++] = { sample, slotVoice (kitIndex, is707 ? DrumSlot::RS : DrumSlot::AGH), 0.75f };
                    if (sec == nullptr)
                        return;
                    const auto pos = (size_t) m727Pos;
                    const auto ac = sec->totalAccent != nullptr ? sec->totalAccent[pos] : '.';
                    static constexpr int strong[16] { 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 43, 46, 49, 52, 56 }; // FF28h
                    const auto acPos = juce::jlimit (0, 15, juce::roundToInt (accent * 15.0f));
                    const auto code = ac == 'X' ? strong[acPos] : ac == 'x' ? 20 + acPos : 20;
                    const auto dac = [] (int c) { return 0.75f * (float) juce::jmin (63, c) / 20.0f; };
                    const auto level = dac (code);
                    const auto flam = sec->flam > 0 ? sec->flam : 0;
                    for (const auto& [slot, lane] : sec->lanes)
                    {
                        const auto c = lane[pos];
                        const auto voice = slotVoice (kitIndex, slot);
                        if (c == '.' || voice < 0 || numHits >= (int) hits.size())
                            continue;
                        hits[(size_t) numHits++] = { sample, voice, level };
                        if (c == 'F' && flam > 0 && numFlam727 < (int) flam727.size())
                        {
                            static constexpr double counts[4] { 8, 11, 15, 20 }; // FF3Ch
                            const auto delay = (counts[flam - 1] - 0.5) * 0.0028;
                            flam727[(size_t) numFlam727++] = { sample + juce::roundToInt (delay * sampleRate), voice, dac (code + 3) };
                        }
                    }
                });
            for (int k = 0; k < numFlam727;)
            {
                auto& f = flam727[(size_t) k];
                if (f.due < out.getNumSamples())
                {
                    if (numHits < (int) hits.size())
                        hits[(size_t) numHits++] = { juce::jmax (0, f.due), f.voice, f.level };
                    f = flam727[(size_t) --numFlam727];
                }
                else
                {
                    f.due -= out.getNumSamples();
                    ++k;
                }
            }
            // Fase dentro del paso en curso (0-1) para cuantizar TAP WRITE al paso más cercano
            phase727.store (clock.lastFired >= 0 ? (float) juce::jlimit (0.0, 1.0, clock.pos - (double) clock.lastFired) : 0.0f,
                            std::memory_order_relaxed);
            std::stable_sort (hits.begin(), hits.begin() + numHits, [] (const Hit& x, const Hit& y) { return x.sample < y.sample; });
        }

        // Roland CR-78 (User/Drum Machine/CR-78/HARDWARE.md): secuenciador propio con el reloj del aparato, 48 pulsos por compás
        // de 4/4 (SN PDF p. 9; 12 por negra: semicorchea = 3 pulsos, corchea de tresillo = 4, seisillo = 2). Así caben las
        // rejillas de 4, 3 y 6 pasos por negra y dos ritmos combinados. Cada compás se decide al empezar (el aparato escanea los
        // mandos por compás, SN PDF p. 9-10): una tecla, CANCEL o VARIATION nuevos entran en el compás siguiente.
        // Qué suena: las teclas de ritmo (cr78Row1/2 + RHYTHM A/B: Cr78Rhythms) o, sin ninguna, Pattern y + Pattern (PROGRAM
        // RHYTHM I-IV = User 1-4, o cualquier ritmo de la lista). Encima: VARIATION, ADD VOICE, METALLIC BEAT, CANCEL VOICE,
        // BALANCE (fire) y FADE (salida)
        const auto is78 = kitIndex == kitCR78;
        const auto pick78 = [] (const std::atomic<float>* a) { return a != nullptr ? juce::roundToInt (a->load()) : 0; };
        const auto level78 = [] (const std::atomic<float>* a) { return a != nullptr ? a->load() : 0.0f; };
        const auto row1 = is78 ? pick78 (p.cr78Row1) : 0, row2 = is78 ? pick78 (p.cr78Row2) : 0;
        const auto tamb78 = is78 ? level78 (p.drumTambourine) : 0.0f, guiro78 = is78 ? level78 (p.drumGuiro) : 0.0f,
                   metal78 = is78 ? level78 (p.cr78Metallic) : 0.0f;
        // Un ritmo nuevo de un preset, la automatización o la lista lateral arranca (como en el resto de kits). Desde las
        // teclas del panel con el aparato parado (hold78) solo se elige: suena al pulsar START (OM p. 4). START/STOP
        // (startStop78, hilo de mensajes) para y arranca
        const std::array<int, 4> picked78 { row1, row2, pattern, pattern2 };
        if (picked78 != last78)
        {
            if (hold78.exchange (false) && ! m78Running)
                stopped78 = true;
            else if (row1 > 0 || row2 > 0 || anyPattern)
                stopped78 = false;
            last78 = picked78;
        }
        if (startStop78.exchange (false) && is78)
        {
            hold78.store (false);
            const auto out78 = pick78 (p.cr78FadeOut); // 0 LONG, 1 SHORT, 2 OFF (orden de la palanca)
            if (rhythmStopped) // parado por PANIC: START arranca, desde el principio
            {
                rhythmStopped = false;
                clock.restart();
                stopped78 = false;
            }
            else if (! m78Running || stopped78)
                stopped78 = false;
            else if (out78 < 2 && fade78 >= 0) // FADE OUT: baja y luego para (SN PDF p. 11 punto 5, p. 13)
            {
                fade78 = -1;
                fadeTau78 = out78 == 0 ? fadeLong78 : fadeShort78;
            }
            else // sin FADE OUT, o STOP otra vez durante el fundido: para ya
                stopped78 = true;
        }
        const auto any78 = row1 > 0 || row2 > 0 || anyPattern || tamb78 > 0.0f || guiro78 > 0.0f || metal78 > 0.0f;
        const auto mode78 = is78 && any78 && ! stopped78 && ! rhythmStopped;
        rhythmStoppedShown.store (rhythmStopped, std::memory_order_relaxed); // ya no cambia en este bloque
        running78.store (mode78, std::memory_order_relaxed); // la UI: el botón Play/Stop sigue lo que suena
        if (! mode78)
        {
            m78Running = false;
            fade78 = 0;
            beat78.store (-1, std::memory_order_relaxed);
        }
        else
        {
            if (! m78Running) // arranque: desde el primer compás; FADE IN desde silencio
            {
                clock.restart();
                m78Pulse = -1;
                m78Count = 0;
                m78Src = { -1, -1 };
                m78Len = 48;
                const auto in78 = pick78 (p.cr78FadeIn);
                fade78 = in78 < 2 ? 1 : 0;
                fadeTau78 = in78 == 0 ? fadeLong78 : fadeShort78;
                fadeGain78 = in78 < 2 ? 0.0f : 1.0f;
                m78Running = true;
            }
            const auto resolve = [&] (int code) -> const RhythmPattern*
            {
                if (code < 0) return nullptr;
                if (code >= Cr78Rhythms::fillCode) return &Cr78Rhythms::fills()[(size_t) (code - Cr78Rhythms::fillCode)];
                if (code >= Cr78Rhythms::presetCode) return &Cr78Rhythms::presets()[(size_t) (code - Cr78Rhythms::presetCode)];
                return patternAt (code, userBank);
            };
            const auto pulsesPerStep = [] (const RhythmPattern& pat) { return juce::jmax (1, 12 / juce::jmax (1, pat.stepsPerBeat)); };
            // Compás nuevo: fuentes, variación y largo (pulsos). VARIATION (OM p. 2-4; CA = manual de Cherry Audio [P]):
            // - AUTO: la variación es el último compás de cada ciclo MEASURE (con 4: tres normales y la variación) [V OM p. 3-4]
            // - MANUAL: la tecla MANUAL pide la variación en el compás siguiente, en su primer tiempo [V OM p. 3-4]
            // - RHYTHM A/B: la versión contraria un compás [P CA p. 23]; BREAK: el primer paso y el resto en silencio [P CA p. 23];
            //   FILL IN 1-7: el fill sustituye al ritmo [V OM p. 2]; ROLLING HB / SD: semicorcheas en los dos últimos tiempos,
            //   sumadas al ritmo [P CA p. 23]. El fill se toca tal como se elige, también si su compás no es el del ritmo (el
            //   aparato no lo impide, CA p. 22 [P]); con 3/4 dura 36 pulsos [E]
            const auto next78 = [&]
            {
                static constexpr int every[] { 2, 4, 8, 12, 16 };
                const auto variation = pick78 (p.cr78Variation); // 0 OFF, 1 A/B, 2 BREAK, 3-9 FILL IN 1-7, 10-11 ROLLING HB / SD
                const auto n = every[juce::jlimit (0, 4, pick78 (p.cr78Measure))];
                const auto manual = manual78.exchange (false);
                const auto isVar = variation > 0 && (pick78 (p.cr78FillMode) == 0 ? (m78Count + 1) % n == 0 : manual);
                ++m78Count;
                const auto ab = juce::jlimit (0, 1, pick78 (p.cr78Ab));
                const auto abNow = isVar && variation == 1 ? 1 - ab : ab;
                std::array<int, 2> src { pattern, pattern2 }; // sin teclas: Pattern y + Pattern (índices de patternAt)
                if (row1 > 0 || row2 > 0)
                    src = { row1 > 0 ? Cr78Rhythms::code (row1 - 1, abNow) : -1, row2 > 0 ? Cr78Rhythms::code (6 + row2 - 1, abNow) : -1 };
                if (isVar && variation >= 3 && variation <= 9 && (resolve (src[0]) != nullptr || resolve (src[1]) != nullptr))
                    src = { Cr78Rhythms::fillCode + variation - 3, -1 };
                m78Src = src;
                m78Break = isVar && variation == 2;
                m78Roll = isVar && variation >= 10 ? variation - 9 : 0;
                m78Len = 0;
                for (const auto code : src)
                    if (const auto* pat = resolve (code))
                        m78Len = juce::jmax (m78Len, pat->numSteps * pulsesPerStep (*pat));
                if (m78Len <= 0)
                    m78Len = 48; // solo ADD VOICE: compás de 4/4
            };
            const auto cancelHh = (cancel78 & 1) != 0;
            const auto add = [&] (int sample, DrumVoice v, float level)
            {
                if (level > 0.0f && numHits < (int) hits.size() && ! cancelled78 ((int) v))
                    hits[(size_t) numHits++] = { sample, (int) v, level };
            };
            clock.process (out.getNumSamples(), sampleRate, tempo, 12, 0.0, transport,
                [&] (int sample, long long)
                {
                    if (m78Pulse < 0 || m78Pulse + 1 >= m78Len)
                    {
                        next78();
                        m78Pulse = 0;
                    }
                    else
                        ++m78Pulse;
                    auto metalHit = false, anyRhythm = false;
                    for (const auto code : m78Src)
                    {
                        const auto* pat = resolve (code);
                        if (pat == nullptr)
                            continue;
                        anyRhythm = true;
                        const auto per = pulsesPerStep (*pat);
                        const auto idx = m78Pulse / per;
                        if (m78Pulse % per != 0 || idx >= pat->numSteps || (m78Break && idx > 0))
                            continue;
                        // CANCEL VOICE calla los ritmos preset (tabla, fills y la lista de fábrica), no los de usuario [E]
                        const auto preset = code >= Cr78Rhythms::presetCode || code < (int) rhythmLibrary().size();
                        for (const auto& [slot, lane] : pat->lanes)
                            if (const auto vel = stepVelocity (lane[(size_t) idx], *pat, (size_t) idx); vel > 0.0f)
                                if (const auto voice = slotVoice (kitCR78, slot);
                                    voice >= 0 && numHits < (int) hits.size() && ! (preset && cancelled78 (voice)))
                                {
                                    hits[(size_t) numHits++] = { sample, voice, vel < 1.0f ? vel : 0.75f + 0.5f * accent };
                                    metalHit = metalHit || voice == (int) DrumVoice::HH78 || voice == (int) DrumVoice::CY78;
                                }
                    }
                    const auto eighth = m78Pulse % 6 == 0;
                    if (m78Roll > 0 && m78Pulse >= m78Len - 24 && m78Pulse % 3 == 0) // ROLLING: semicorcheas, tiempos 3-4
                        add (sample, m78Roll == 1 ? DrumVoice::HB78 : DrumVoice::SD78, 0.75f);
                    // ADD VOICE: ritmo fijo "in no relation to the pre-set rhythms" (OM p. 2) [V]; suenan también sin ritmo
                    // (SN PDF p. 30) [V]. TAMBOURINE en corcheas [P CA p. 42]. GUIRO [E] refinable (ninguna fuente da su
                    // patrón; tiene dos golpes, H 125 Hz y L 77 Hz, SN PDF p. 30): L en los tiempos 1 y 3, H en 2 y 4
                    if (eighth)
                        add (sample, DrumVoice::TB78, tamb78);
                    if (m78Pulse % 12 == 0)
                        add (sample, (m78Pulse / 12) % 2 == 0 ? DrumVoice::GU78L : DrumVoice::GU78S, guiro78);
                    // METALLIC BEAT: con cada golpe de HH o CY; con CANCEL CY/HH (o sin ritmo), corcheas ("8-beat", OM p. 2 [V];
                    // corcheas [P CA p. 41-42])
                    if (metalHit || ((cancelHh || ! anyRhythm) && eighth))
                        if (metal78 > 0.0f && numHits < (int) hits.size())
                            hits[(size_t) numHits++] = { sample, (int) DrumVoice::MB78, metal78 };
                });
            // LED de TEMPO: primer tiempo de cada compás (OM p. 2, elemento 9) [V]
            beat78.store (clock.lastFired >= 0 && m78Pulse >= 0 ? m78Pulse / 12 : -1, std::memory_order_relaxed);
        }
        fadeCoef78 = (float) std::exp (-1.0 / (fadeTau78 * sampleRate));

        // Mini Pops 7: con un deslizador de QUIJADA, GUIRO o TAMBOURINE abierto, el contador corre aunque no haya ritmo elegido
        // (BP p.8: "always playing, even if no rhythm was selected")
        // Stop del lateral (añadido de KoniSynth: el aparato no tiene START/STOP): calla también esas voces (holdFixedMp) hasta
        // Play, otro ritmo o que se mueva uno de sus deslizadores; sin Stop, siguen sonando solas como en el aparato. "Otro ritmo"
        // es el paso de sin ritmo a con ritmo: el Stop quita el ritmo y retiene a la vez, y un bloque puede ver aún el ritmo
        const std::array<float, 3> fixedLevels { fixedMp[0].level, fixedMp[1].level, fixedMp[2].level };
        if (holdFixedMp.load (std::memory_order_relaxed)
            && ((anyPattern && ! lastAnyPattern) || kitIndex != kitMiniPops7 || fixedLevels != lastFixedLevels))
            holdFixedMp.store (false, std::memory_order_relaxed);
        lastFixedLevels = fixedLevels;
        lastAnyPattern = anyPattern;
        const auto fixedArmed = kitIndex == kitMiniPops7 && ! memoryMode && ! holdFixedMp.load (std::memory_order_relaxed)
                                && std::any_of (fixedMp.begin(), fixedMp.end(), [] (const FixedVoice& f) { return f.level > 0.0f; });
        fixedMpArmed.store (fixedArmed, std::memory_order_relaxed); // la UI: Play / Stop enseña "Stop" aunque no haya ritmo
        const auto fixedOnly = fixedArmed;
        if ((anyPattern || fixedOnly) && numPlayable > 0 && ! rhythmStopped && ! is78)
        {
            // Swing: el de la perilla más el shuffle propio del ritmo de Pattern (clásicos del 909: ticks de 1/48 de negra; un
            // tick = 1/12 de semicorchea, como en la memoria del 909). Los demás ritmos tienen 0
            const auto ownShuffle = active[0] != nullptr ? active[0]->shuffle / 12.0 : 0.0;
            clock.process (out.getNumSamples(), sampleRate, tempo, stepsPerBeat,
                           stepsPerBeat == 4 ? juce::jmin (0.5, (double) p.drumSwing->load() + ownShuffle) : 0.0, transport,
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
                        const auto preset = (k == 0 ? pattern : pattern2) < (int) rhythmLibrary().size();
                        for (const auto& [slot, lane] : pat.lanes)
                            if (const auto vel = tr909 ? stepVelocity (lane[idx]) : stepVelocity (lane[idx], pat, idx); vel > 0.0f)
                                if (const auto voice = kitIndex == kit808 ? channel808 (slotVoice (kitIndex, slot), switches808)
                                                                          : slotVoice (kitIndex, slot);
                                    voice >= 0 && numHits < (int) hits.size() && ! (preset && cancelled78 (voice)))
                                    hits[(size_t) numHits++] = patternHit (sample, voice, vel);
                    }
                    // Mini Pops 7: QUIJADA, GUIRO y TAMBOURINE con su patrón fijo sobre el contador de 16 posiciones (c):
                    // en los ritmos que saltan posiciones se recorre a saltos, como el ritmo (HARDWARE.md §2)
                    if (kitIndex == kitMiniPops7)
                        for (const auto& [voice, lvl, mask] : fixedMp)
                            if (lvl > 0.0f && (mask >> c & 1u) != 0 && numHits < (int) hits.size())
                                hits[(size_t) numHits++] = { sample, (int) voice, lvl };
                });
        }

        kit.setSeparate (separateOutputs != nullptr);
        auto midiIt = midi.cbegin();
        int hit = 0;
        for (int i = 0; i < out.getNumSamples(); ++i)
        {
            for (; midiIt != midi.cend() && (*midiIt).samplePosition <= i; ++midiIt)
            {
                const auto m = (*midiIt).getMessage();
                if (m.isNoteOn() && heard (m))
                    if (const auto voice = gmVoice (kitIndex, m.getNoteNumber(), map727); voice >= 0)
                    {
                        // Como el aparato (por defecto): nivel normal (0,75, el "x" de los patrones) o acento desde velocidad
                        // 100 (la 808 tiene un único nivel de acento global). Drum Velocity: continua (127 = acento)
                        if (isDmx)
                        {
                            fireDmxKey (voice, m.getVelocity(), out.getNumSamples() - i);
                            continue;
                        }
                        const auto vel = m.getFloatVelocity();
                        const auto accented = m.getVelocity() >= 100;
                        if (isSdsv)
                        {
                            const auto fixedForce = accented ? 1.0f : 0.75f;
                            fire (voice, continuousVelocity ? vel : fixedForce);
                            continue;
                        }
                        // TR-909 con Velocity: la ley MIDI del aparato, código = tabla[v >> 1] >> 1 (Tr909::midiCode)
                        const auto romVoice = voice >= (int) DrumVoice::CH909 && voice <= (int) DrumVoice::RD909;
                        const auto level = tr909 ? (continuousVelocity ? (float) (romVoice ? Tr909::midiCodeLin (m.getVelocity())
                                                                                           : Tr909::midiCode (m.getVelocity()))
                                                                       : code909For (voice, 0.75f, accented))
                                         : continuousVelocity ? velocityLevel (voice, vel)
                                         : tr606 ? level606For (voice, 0.75f, accented)
                                                 : (accented ? 0.75f + 0.5f * accent : 0.75f);
                        fire (voice, level);
                    }
                if (m.isAllSoundOff())
                    silence();
            }
            for (; hit < numHits && hits[(size_t) hit].sample <= i; ++hit)
                fire (hits[(size_t) hit].voice, hits[(size_t) hit].velocity);

            auto y = separateOutputs == nullptr ? kit.render() : 0.0f; // separadas: writeSeparate, tras el FADE
            // CR-78 FADE: constante RC sobre el VCA de toda la mezcla (SN PDF p. 13) [V]; al acabar el FADE OUT para el ritmo
            if (fade78 > 0)
            {
                fadeGain78 = 1.0f - (1.0f - fadeGain78) * fadeCoef78;
                if (fadeGain78 > 0.999f)
                {
                    fadeGain78 = 1.0f;
                    fade78 = 0;
                }
            }
            else if (fade78 < 0)
            {
                fadeGain78 *= fadeCoef78;
                if (fadeGain78 < 0.001f) // -60 dB: inaudible; las colas que quedan no vuelven a sonar al recuperar la ganancia
                {
                    fade78 = 0;
                    fadeGain78 = 1.0f;
                    stopped78 = true;
                    kit.reset();
                }
            }
            if (separateOutputs != nullptr)
            {
                writeSeparate (out, i, is78 ? fadeGain78 : 1.0f, dmxRoms, sdsvRoms);
                continue;
            }
            if (is78 && fadeGain78 < 1.0f)
                y *= fadeGain78;
            for (int ch = 0; ch < out.getNumChannels(); ++ch)
                out.addSample (ch, i, y);
            if (dmx.isActive()) // también tras cambiar de kit: lo que sonaba acaba
                addDmxSample (out, i, dmxRoms);
            if (sdsv.isActive())
                addSdsvSample (out, i, sdsvRoms);
        }
        dmxPlaying.store (dmx.playingVoices(), std::memory_order_relaxed);
        sdsvLit.store (sdsv.litModules(), std::memory_order_relaxed);
        // Luz que recorre los pasos: posición entre las que suenan (un compás de 12 pasos usa los LED 1-12, como la TR-808
        // con PRE-SCALE de tresillo). Parado sin patrón o con el transporte del host detenido
        if (m808Running) // 808: el LED es el paso dentro del compás (la cara lo reparte en 1st / 2nd PART)
        {
            const auto on = ! rhythmStopped && clock.lastFired >= 0 && m808Pos >= 0;
            ledStep.store (on ? m808Pos : -1, std::memory_order_relaxed);
            stepCount.store (on ? clock.lastFired : -1, std::memory_order_relaxed);
            return;
        }
        if (m909Running) // 909: el paso dentro del compás (patrón) en curso
        {
            const auto on = ! rhythmStopped && ! m909Ended && clock.lastFired >= 0 && m909Pos >= 0;
            ledStep.store (on ? m909Pos : -1, std::memory_order_relaxed);
            stepCount.store (on ? clock.lastFired : -1, std::memory_order_relaxed);
            return;
        }
        if (m727Running) // 727: el paso dentro del compás (patrón) en curso
        {
            const auto on = ! rhythmStopped && ! m727Ended && clock.lastFired >= 0 && m727Pos >= 0;
            ledStep.store (on ? m727Pos : -1, std::memory_order_relaxed);
            stepCount.store (on ? clock.lastFired : -1, std::memory_order_relaxed);
            return;
        }
        if (m606Running) // 606: el paso dentro del compás (patrón) en curso
        {
            const auto on = ! rhythmStopped && clock.lastFired >= 0 && m606Pos >= 0;
            ledStep.store (on ? m606Pos : -1, std::memory_order_relaxed);
            stepCount.store (on ? clock.lastFired : -1, std::memory_order_relaxed);
            return;
        }
        if (m78Running) // CR-78: el paso del ritmo de Pattern (la tira del PROGRAMMER); con las teclas de ritmo, ninguno
        {
            const auto* pat = row1 > 0 || row2 > 0 ? nullptr : patternAt (m78Src[0], userBank);
            const auto on = pat != nullptr && clock.lastFired >= 0 && m78Pulse >= 0;
            ledStep.store (on ? m78Pulse / juce::jmax (1, 12 / juce::jmax (1, pat->stepsPerBeat)) : -1, std::memory_order_relaxed);
            stepCount.store (on ? clock.lastFired : -1, std::memory_order_relaxed);
            return;
        }
        const auto running = anyPattern && numPlayable > 0 && clock.lastFired >= 0 && ! is78;
        ledStep.store (running ? (int) (clock.lastFired % numPlayable) : -1, std::memory_order_relaxed);
        stepCount.store (running ? clock.lastFired : -1, std::memory_order_relaxed);
    }

    // Corta todo lo que suena
    void silence()
    {
        kit.reset();
        dmx.reset();
        sdsv.silence();
    }

    static Dmx::Controls dmxControls (const Params& p)
    {
        Dmx::Controls controls;
        for (size_t card = 0; card < (size_t) Dmx::numCards; ++card)
        {
            controls.level[card] = p.dmxLevel[card]->load();
            controls.tune[card] = p.dmxTune[card]->load();
        }
        controls.metronome = p.dmxMetronome->load();
        controls.volume = p.dmxVolume->load();
        controls.isMono = p.dmxMix->load() > 0.5f;
        controls.isSmooth = p.dmxInterp->load() > 0.5f;
        return controls;
    }

    void strikeTouchedDmxKeys (const Dmx::Roms* roms, juce::uint32 touched)
    {
        for (int voice = 0; voice < Dmx::numCards * Dmx::numVariations; ++voice)
            if ((touched >> voice & 1u) != 0)
                dmx.strike (roms, voice, 1.0);
    }

    static Sdsv::Controls sdsvControls (const Params& p)
    {
        Sdsv::Controls controls;
        for (int module = 0; module < Sdsv::numModules; ++module)
        {
            const auto& pointers = p.sdsv[(size_t) module];
            const auto memory = juce::roundToInt (pointers.memory->load());
            controls.knobs[(size_t) module] = sdsvKnobs (pointers, module, memory);
            controls.sensitivity[(size_t) module] = pointers.sensitivity->load();
            controls.volume[(size_t) module] = pointers.volume->load();
        }
        controls.output = p.sdsvOutput->load() > 0.5f ? Sdsv::Output::stereo : Sdsv::Output::mix;
        return controls;
    }

    // Mandos de la memoria elegida. La primera es la de fábrica, fija
    static Sdsv::Knobs sdsvKnobs (const Params::SdsvModule& pointers, int module, int memory)
    {
        if (memory < SdsvParams::firstEditableMemory)
            return Sdsv::startingKnobs (module, 0);
        std::array<float, SdsvParams::numKnobs> values {};
        for (size_t knob = 0; knob < values.size(); ++knob)
            values[knob] = pointers.knobs[(size_t) (memory - SdsvParams::firstEditableMemory)][knob]->load();
        return SdsvParams::fromArray (values);
    }

    // Una vez por bloque: mandos, pedal y golpes en los pads. Tras cambiar de kit, lo que sonaba acaba con sus mandos
    void updateSdsv (const Params& p, const Sdsv::Roms* roms, bool isSelected)
    {
        if (isSelected || sdsv.isActive())
            sdsv.setControls (sdsvControls (p));
        const auto wasPedalClosed = std::exchange (isSdsvPedalClosed, p.sdsvPedal->load() < 0.5f);
        if (isSelected && isSdsvPedalClosed && ! wasPedalClosed)
            sdsv.pressPedal (roms);
        if (isSelected && ! isSdsvPedalClosed && wasPedalClosed)
            sdsv.releasePedal();
        for (int module = 0; module < Sdsv::numModules; ++module)
            if (const auto touch = sdsvTouched[(size_t) module].exchange (0); touch != 0 && isSelected)
                strikeSdsvPad (roms, module, (touch & 127) / 127.0, touch >> 7 != 0);
    }

    void strikeSdsvPad (const Sdsv::Roms* roms, int module, double force, bool isSpecialZone)
    {
        if (isSpecialZone && module == Sdsv::snare)
        {
            sdsv.strikeRim();
            return;
        }
        if (isSpecialZone && module == Sdsv::cymbal)
        {
            sdsv.strikeBell (roms, force, Sdsv::Input::pad);
            return;
        }
        if (module == Sdsv::hihat)
            sdsv.setPedal (isSdsvPedalClosed); // una nota pudo dejarlo de otra forma
        sdsv.strike (roms, module, force, Sdsv::Input::pad);
    }

    // Golpe de una nota o de un ritmo: entra por la toma de secuenciador, sin pasar por los mandos sens
    void strikeSdsv (const Sdsv::Roms* roms, int voice, double force)
    {
        constexpr auto input = Sdsv::Input::sequencer;
        switch (voice)
        {
            case SdsvVoice::closedHihat:
            case SdsvVoice::openHihat:
                sdsv.setPedal (voice == SdsvVoice::closedHihat);
                sdsv.strike (roms, Sdsv::hihat, force, input);
                break;
            case SdsvVoice::rimShot: sdsv.strikeRim(); break;
            case SdsvVoice::bell:    sdsv.strikeBell (roms, force, input); break;
            case SdsvVoice::pedal:   sdsv.pressPedal (roms); break;
            default:                 sdsv.strike (roms, voice - SdsvVoice::first, force, input); break;
        }
    }

    // Una muestra a sus pistas. Las que tienen la pista cerrada en el DAW van a la mezcla. fade: el FADE del CR-78
    void writeSeparate (juce::AudioBuffer<float>& out, int index, float fade, const Dmx::Roms* roms,
                        const Sdsv::Roms* sdsvRoms)
    {
        DrumOutputs::Samples outputs;
        kit.renderSeparate (outputs);
        for (auto& output : outputs)
        {
            output.left *= fade;
            output.right *= fade;
        }
        if (dmx.isActive())
            dmx.renderParts (roms, [&outputs] (size_t part, Dmx::StereoSample sample)
            {
                auto& output = outputs[(size_t) DrumOutputs::dmxOutputs[part]];
                output.left += sample.left;
                output.right += sample.right;
            });
        if (sdsv.isActive())
            sdsv.renderParts (sdsvRoms, [&outputs] (size_t module, Sdsv::StereoSample sample)
            {
                outputs[module].left += sdsvTrim * sample.left;
                outputs[module].right += sdsvTrim * sample.right;
            });

        DrumOutputs::Sample mix;
        for (size_t k = 0; k < outputs.size(); ++k)
        {
            const auto& destination = (*separateOutputs)[k];
            if (destination.left == nullptr)
            {
                mix.left += outputs[k].left;
                mix.right += outputs[k].right;
            }
            else
                addStereo (destination.left, destination.right, index, outputs[k]);
        }
        addStereo (out.getWritePointer (0), out.getNumChannels() > 1 ? out.getWritePointer (1) : nullptr, index, mix);
    }

    // Sin canal derecho, la media de los dos
    static void addStereo (float* left, float* right, int index, DrumOutputs::Sample sample)
    {
        if (right == nullptr)
        {
            left[index] += (float) (0.5 * (sample.left + sample.right));
            return;
        }
        left[index] += (float) sample.left;
        right[index] += (float) sample.right;
    }

    void addSdsvSample (juce::AudioBuffer<float>& out, int index, const Sdsv::Roms* roms)
    {
        const auto mix = sdsv.render (roms);
        addStereo (out.getWritePointer (0), out.getNumChannels() > 1 ? out.getWritePointer (1) : nullptr, index,
                   { sdsvTrim * mix.left, sdsvTrim * mix.right });
    }

    // Nivel fijo del kit (no es del aparato), para igualar su golpe con el de la TR-808 como en los demás: +0,1 dB medidos
    // en bombo, caja y toms (Tests/test_sdsv.py)
    static constexpr double sdsvTrim = 0.5;
    Sdsv::Machine sdsv;
    // Golpe pendiente en cada pad: zona << 7 | velocidad; 0 = ninguno
    std::array<std::atomic<int>, Sdsv::numModules> sdsvTouched {};
    std::atomic<juce::uint32> sdsvLit { 0 };
    bool isSdsvPedalClosed = true; // el del panel, que obedecen los pads

    // En una salida mono, la suma del aparato
    void addDmxSample (juce::AudioBuffer<float>& out, int index, const Dmx::Roms* roms)
    {
        const auto mix = dmx.render (roms);
        if (out.getNumChannels() == 1)
        {
            out.addSample (0, index, (float) (0.5 * (mix.left + mix.right)));
            return;
        }
        out.addSample (0, index, (float) mix.left);
        out.addSample (1, index, (float) mix.right);
    }

    Dmx::Machine dmx;
    std::atomic<juce::uint32> dmxTouched { 0 };
    std::atomic<bool> dmxBeep { false }; // pitido de aviso pedido por su panel
    std::atomic<juce::uint32> dmxPlaying { 0 };

    // CR-78 CANCEL VOICE (OM p. 3, elemento 19; SN PDF p. 9 punto 4: se lee en cada ciclo, efecto inmediato): la voz de un
    // golpe de ritmo preset que su tecla calla. Grupos del panel: CYMBAL + HIGH HAT, BASS DRUM, SNARE DRUM, COW BELL +
    // CLAVES. Supuesto [E], refinable: los ritmos de usuario (los PROGRAM RHYTHM del aparato) no se callan, el OM solo nombra
    // los preset (laguna 8 de CR-78/HARDWARE.md)
    bool cancelled78 (int voice) const
    {
        if (cancel78 == 0) return false;
        const auto v = (DrumVoice) voice;
        return ((cancel78 & 1) != 0 && (v == DrumVoice::CY78 || v == DrumVoice::HH78))
            || ((cancel78 & 2) != 0 && v == DrumVoice::BD78)
            || ((cancel78 & 4) != 0 && v == DrumVoice::SD78)
            || ((cancel78 & 8) != 0 && (v == DrumVoice::CB78 || v == DrumVoice::C78));
    }
    unsigned cancel78 = 0; // bits de CANCEL VOICE en este bloque (solo con el kit CR-78)

    // BALANCE. Mini Pops 7 (HARDWARE.md §3): potenciómetro 50KB en fundido entre el bus del bombo (BT) y el de HH + CY1 + CY2
    // (CT) [V]. CR-78 (HARDWARE.md §6): BD frente a HH, CY y M (el ajuste de fábrica mide BD con BALANCE al mínimo y HH, CY,
    // M al máximo, SN PDF p. 30) [V]. Las demás voces no pasan por él. Ley [E], refinable: lineal, cada lado entero hasta el
    // centro y a 0 en su extremo; abajo = bombo (CR-78 [V]; Mini Pops [E], no rotulado)
    float balanceFor (int voice) const
    {
        const auto v = (DrumVoice) voice;
        if (v == DrumVoice::BDMP || v == DrumVoice::BD78) return juce::jmin (1.0f, 2.0f * (1.0f - drumBalance));
        if (v == DrumVoice::HHMP || v == DrumVoice::CY1MP || v == DrumVoice::CY2MP
            || v == DrumVoice::HH78 || v == DrumVoice::CY78 || v == DrumVoice::M78)
            return juce::jmin (1.0f, 2.0f * drumBalance);
        return 1.0f;
    }
    struct FixedVoice { DrumVoice voice; float level; unsigned mask; }; // máscara: posiciones del contador de 16
    std::array<FixedVoice, 3> fixedMp {};
    float drumBalance = 0.5f;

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
    bool rhythmStopped = false; // PANIC: sin ritmo hasta la siguiente nota, otra elección de ritmo o Play
    // Lo elegido al parar por PANIC (kit, lista, memorias y teclas del CR-78); si cambia, el ritmo vuelve. stopSelTaken:
    // ya se leyó en el primer bloque tras el PANIC
    std::array<int, 15> stopSel {};
    bool stopSelTaken = false;
    // TR-808, memoria: BASIC RHYTHM que suena (0 = no), patrón del banco en curso (-1 = por elegir), paso dentro del
    // compás (-1 = arranque), compases contados para AUTO FILL IN (la intro no cuenta) y última variación (0 A, 1 B)
    // TR-808, memoria: secuenciador en marcha, patrón del banco en curso (-1 = por elegir, -2 = compás vacío), paso dentro del
    // compás (-1 = arranque), compases contados para AUTO FILL IN (la intro no cuenta) y última variación (0 A, 1 B)
    bool m808Running = false;
    int m808Slot = -1, m808Pos = -1, m808Count = 0, m808LastAb = 1;
    int m808Grid = 0; // pasos por negra con los que corre el reloj (0 = arranque)
    // Pistas: primer compás de la pista elegida y el que toca; COMPOSE: compás que se graba, si es edición (la pista tenía
    // compases), si ya se graba lo elegido, el BASIC RHYTHM al empezar y el I/F visto en el compás anterior
    int m808TrackStart = 0, m808TrackPos = 0, m808ComposePos = 0, m808StartBasic = 0, m808LastIf = 0;
    bool m808ComposeEdit = false, m808Editing = false;

    // TAP de la 808 (hilo de mensajes): con el ritmo parado arma la INTRO (otra vez la desarma); en marcha pide un FILL IN
    // al final del compás en curso (OM p. 12-13)
    std::atomic<bool> intro808 { false }, fill808 { false };
    // COMPOSE (hilo de mensajes -> audio): compás de inicio armado ((pista - 1)·64; -1 = no) y si es edición; se toma al
    // arrancar. Audio -> mensajes: número grabado por compás (0 = nada pendiente; la UI lo recoge con exchange), siguiente
    // compás por grabar (índice en las 768), si graba y si terminó solo (final de la pista al editar o memoria llena)
    std::atomic<int> composeArm { -1 };
    std::atomic<bool> composeEditArm { false };
    std::array<std::atomic<int>, UserRhythms::trackSlots> composed {};
    std::atomic<int> composeEnd { 0 };
    std::atomic<bool> composing { false }, composeEnded { false };
    std::atomic<bool> loopIf808 { false }; // la UI escribe un INTRO/FILL IN (1st / 2nd PART): cada compás es ese I/F
    std::atomic<int> basicAb808 { -1 }; // variación del último compás BASIC que sonó (0 A, 1 B; -1 parado): LED A / B
    std::atomic<int> playing808 { 0 }; // número 1-16 del compás que suena (0 = nada): LED de la tecla en RHYTHM TRACK PLAY
    // TR-606, memoria (render): secuenciador en marcha, paso dentro del compás (-1 = arranque), patrón del banco en curso
    // (0..31; -1 = por elegir, -2 = compás vacío), rejilla del reloj (0 = arranque), pista que suena (0 = patrón), patrón y
    // largo de la cadena vistos, posición en la cadena y compás de la pista (índice en la memoria de 704; -1 = arranque)
    bool m606Running = false;
    int m606Pos = -1, m606Slot = -1, m606Grid = 0, m606Track = 0, m606ChainPos = 0, m606TrackPos = -1;
    std::array<int, 2> m606Source { -1, -1 };
    // TR-606 (hilo de mensajes -> audio): STEP RESET, salto al D.S. al acabar el compás y compás de arranque de TRACK PLAY
    // (índice en la memoria de 704, se toma al arrancar). Audio -> mensajes: patrón que suena (1-32; 0 nada) y compás de la
    // pista (índice; -1 fuera de TRACK PLAY)
    std::atomic<bool> stepReset606 { false }, segno606 { false };
    std::atomic<int> trackStart606 { 0 }, playing606 { 0 }, bar606 { -1 };
    // TR-909, memoria (render): en marcha, pista acabada (para hasta otro arranque), paso dentro del compás (-1 = arranque),
    // patrón en curso (0..95; -1 por elegir, -2 compás vacío), rejilla del reloj, pista (0 = patrón), compás de la pista,
    // cadena o bloque vistos (primer y último patrón), si el siguiente flam es el primero tras START y muestras desde START
    bool m909Running = false, m909Ended = false, m909FirstFlam = true;
    int m909Pos = -1, m909Slot = -1, m909Grid = 0, m909Track = 0, m909TrackPos = -1;
    std::array<int, 2> m909Source { -1, -1 };
    long long m909Samples = 0;
    // Notas principales de flam pendientes: muestra relativa al bloque siguiente, voz y código
    struct Flam909 { int due, voice; float code; };
    std::array<Flam909, 16> flam909 {};
    int numFlam909 = 0;
    // TR-909 (hilo de mensajes -> audio): último patrón (1-96) del bloque de dos teclas (0 = ninguno), STOP/CONT (el arranque
    // siguiente sigue donde se paró), CYCLE y compás de arranque de TRACK PLAY. Audio -> mensajes: patrón que suena (1-96;
    // 0 nada), compás de la pista (-1 fuera de TRACK PLAY) y si la pista acabó
    std::atomic<int> block909 { 0 }, trackStart909 { 0 }, playing909 { 0 }, bar909 { -1 };
    std::atomic<bool> cont909 { false }, cycle909 { false }, ended909 { false }, restart909 { false }, guide909 { false };
    std::atomic<float> phase909 { 0.0f }; // fase dentro del paso en curso (0-1): TAP WRITE cuantiza al paso más cercano
    // TR-727, memoria (render): en marcha, pista acabada, paso dentro del compás (-1 = arranque), patrón en curso (0..63; -1
    // por elegir, -2 fin), rejilla del reloj, pista (0 = patrón), compás de la pista, cadena en curso (primer y último
    // patrón) y notas principales de flam pendientes
    bool m727Running = false, m727Ended = false;
    int m727Pos = -1, m727Slot = -1, m727Grid = 0, m727Track = 0, m727TrackPos = -1;
    std::array<int, 2> m727Source { -1, -1 };
    struct Flam727 { int due, voice; float level; };
    std::array<Flam727, 16> flam727 {};
    int numFlam727 = 0;
    // Mensajes -> audio: STOP/CONT (sigue donde se paró), START con la pista acabada, compás de arranque de TRACK PLAY,
    // escribiendo (solo el patrón, sin su cadena) y guía de TAP WRITE. Audio -> mensajes: patrón que suena (1-64; 0 nada),
    // compás de la pista (-1 fuera de TRACK PLAY), pista acabada y fase dentro del paso (0-1, para cuantizar TAP WRITE)
    std::atomic<int> playing727 { 0 }, trackStart727 { 0 }, bar727 { -1 };
    std::atomic<bool> cont727 { false }, restart727 { false }, single727 { false }, guide727 { false }, ended727 { false };
    int m727Kit = -1; // kit de la memoria que suena (727 o 707)
    std::atomic<float> phase727 { 0.0f };
    std::atomic<int> ledStep { -1 };
    std::atomic<long long> stepCount { -1 };

    // CR-78: secuenciador (render). Fuentes del compás en curso (códigos de Cr78Rhythms o índices de patternAt; -1 = nada),
    // pulso dentro del compás (-1 = arranque), largo del compás en pulsos, compases contados para AUTO, BREAK y ROLLING
    // (1 HB, 2 SD) de este compás; parado con START/STOP; elección vista en el bloque anterior
    bool m78Running = false, m78Break = false, stopped78 = false;
    std::array<int, 2> m78Src { -1, -1 };
    int m78Pulse = -1, m78Len = 48, m78Count = 0, m78Roll = 0;
    std::array<int, 4> last78 { -1, -1, -1, -1 };
    // FADE: 1 subiendo, -1 bajando, 0 quieto; ganancia y coeficiente por muestra. Constantes de tiempo [E], refinables (ninguna
    // fuente da las duraciones; HARDWARE.md §8): SHORT 0,6 s y LONG 1,8 s, -60 dB a los 4,1 s y 12,4 s
    static constexpr double fadeShort78 = 0.6, fadeLong78 = 1.8;
    int fade78 = 0;
    double fadeTau78 = fadeShort78;
    float fadeGain78 = 1.0f, fadeCoef78 = 0.0f;
public:
    // Hilo de mensajes -> audio: START/STOP y la tecla MANUAL del CR-78. Audio -> mensajes: tiempo del compás (-1 parado)
    std::atomic<bool> startStop78 { false }, manual78 { false }, hold78 { false };
    std::atomic<int> beat78 { -1 };
    std::atomic<bool> running78 { false }; // CR-78 sonando (con ritmo elegido y sin START/STOP en parada)
    // Ritmo parado por PANIC (botón, CC 120 All Sound Off o el agente). Mensajes -> audio: Play del lateral lo reanuda.
    // Audio -> mensajes: si está parado, para que Play enseñe "Play" aunque haya un ritmo elegido
    std::atomic<bool> resumeRhythm { false }, rhythmStoppedShown { false };
    // Mini Pops 7: Stop del lateral con las voces fijas sonando (mensajes -> audio; lo suelta render al elegir ritmo o mover
    // un deslizador de QUIJADA, GUIRO o TAMBOURINE) y si esas voces suenan sin ritmo (audio -> mensajes, botón Play / Stop)
    std::atomic<bool> holdFixedMp { false }, fixedMpArmed { false };
private:
    std::array<float, 3> lastFixedLevels {};
    bool lastAnyPattern = false;
};
