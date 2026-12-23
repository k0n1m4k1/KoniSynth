// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación; solo usa la biblioteca estándar.
#pragma once

//==============================================================================
// Saturación por voz del motor Synth (entre el filtro y el VCA): cada nota satura por separado, así un acorde no se
// intermodula (lo que sí hace una saturación en la salida, como Tube). Antialiasing por antiderivada de primer orden
// (ADAA1, Parker et al., DAFx-16): y[n] = (F(x[n]) - F(x[n-1])) / (x[n] - x[n-1]), a 2x con un filtro de media banda IIR
// polifásico (sin latencia que comunicar: retardo de grupo ~3,6 muestras a 48 kHz entre subir y bajar). En double: la
// diferencia de antiderivadas pierde precisión en float con ganancias altas.
// Calidad (propiedad satQuality de la instancia): 1, 2 o 3 etapas de media banda en cascada = 2x (Classic), 4x (High) u 8x
// (Ultra). Aliasing medido en el plugin (Classic) y en la réplica de Python (scratchpad/sat_replica.py, ±1 dB del plugin),
// seno de 5274 Hz a 48 kHz, 20 Hz-18 kHz, dBc: Soft 24 dB -40 / -62 / -102; Hard 36 dB -37 / -50 / -68; Fold 24 dB -12 /
// -78 / -75. Retardo añadido por etapa: ~3,6 muestras a su tasa (4x: +1,8; 8x: +2,7 muestras a la tasa del plugin)
namespace VoiceSat
{
enum Mode { soft = 0, diode, hard, fold, triode, clipper };
constexpr double diodeBias = 0.4; // punto de trabajo desplazado: armónicos pares (tanh(x + b) - tanh(b))

inline double logCosh (double x) { const auto a = std::abs (x); return a + std::log1p (std::exp (-2.0 * a)) - 0.69314718055994531; }

//==============================================================================
// Triode: etapa de cátodo común con un 12AX7, curva estática (sin condensadores ni corriente de rejilla).
// Modelo de Norman Koren, "Improved vacuum tube models for SPICE simulations" (normankoren.com/Audio/
// Tubemodspice_article.html, ec. 4): E1 = (Vp/kP)·ln(1 + exp(kP·(1/mu + Vg/sqrt(kVB + Vp²)))); Ip = (E1^X / kG1)·(1 + sgn E1).
// 12AX7, Tabla 1 de esa página: MU 100, EX 1,4, KG1 1060, KP 600, KVB 300. Carga de placa 150 kΩ (su figura 1: recta de
// carga de un 12AX7 con 350 V y 150 kΩ). Punto de trabajo: placa a B+/2 (Koren, ejemplo del PAS: "a little over half the
// supply voltage"); la rejilla se polariza para conseguirlo (a 350 V: Vg0 = -1,07 V, Ia = 1,17 mA, ganancia 72,9 = 37,2
// dB; scratchpad/triode_proto.py). La corriente de rejilla (Vg > 0) no está en el modelo de la página: no se modela.
// Entrada x en voltios de rejilla alrededor de Vg0; salida (Vp0 - Vp) / ganancia: pendiente 1 en el punto de trabajo, sin
// invertir. Tablas de 4097 puntos en x de -16 a +16 V (paso 7,8 mV; fuera, constante: corte / placa a fondo), una por
// B+ de 150 a 400 V cada 50 V; entre dos, interpolación lineal (de f y de su antiderivada a la vez: siguen casando).
// f lineal a tramos y F exacta de esa f (cuadrática a tramos): el ADAA es exacto sobre la tabla
namespace TriodeModel
{
constexpr double mu = 100.0, ex = 1.4, kg1 = 1060.0, kp = 600.0, kvb = 300.0; // Koren, Tabla 1, 12AX7
constexpr double plateLoad = 150000.0;                                          // Koren, figura 1
constexpr int points = 4097, plates = 6;
constexpr double xMax = 16.0, plateMin = 150.0, plateStep = 50.0;

inline double plateCurrent (double vg, double vp) // A
{
    const auto e1 = vp / kp * std::log1p (std::exp (kp * (1.0 / mu + vg / std::sqrt (kvb + vp * vp))));
    return e1 > 0.0 ? 2.0 * std::pow (e1, ex) / kg1 : 0.0;
}

// Tensión de placa con la carga: Vp + R·Ip(Vg, Vp) = B+ (creciente en Vp: bisección, 60 pasos = B+ / 2^60)
inline double plateVoltage (double vg, double supply)
{
    double lo = 0.0, hi = supply;
    for (int k = 0; k < 60; ++k)
    {
        const auto mid = 0.5 * (lo + hi);
        if (mid + plateLoad * plateCurrent (vg, mid) < supply) lo = mid; else hi = mid;
    }
    return 0.5 * (lo + hi);
}

struct Tables
{
    std::array<std::array<double, points>, plates> f {}, F {};
    static constexpr double step = 2.0 * xMax / (points - 1);

    Tables()
    {
        for (int j = 0; j < plates; ++j)
        {
            const auto supply = plateMin + plateStep * j;
            double lo = -2.0 * supply / mu, hi = 2.0; // rejilla para placa a B+/2 (Vp decrece con Vg)
            for (int k = 0; k < 60; ++k)
            {
                const auto mid = 0.5 * (lo + hi);
                if (plateVoltage (mid, supply) > 0.5 * supply) lo = mid; else hi = mid;
            }
            const auto vg0 = 0.5 * (lo + hi), vp0 = plateVoltage (vg0, supply);
            const auto gain = (plateVoltage (vg0 - 1.0e-4, supply) - plateVoltage (vg0 + 1.0e-4, supply)) / 2.0e-4;
            auto& fj = f[(size_t) j];
            auto& Fj = F[(size_t) j];
            for (int i = 0; i < points; ++i)
                fj[(size_t) i] = (vp0 - plateVoltage (vg0 - xMax + step * i, supply)) / gain;
            Fj[0] = 0.0;
            for (int i = 1; i < points; ++i)
                Fj[(size_t) i] = Fj[(size_t) i - 1] + 0.5 * step * (fj[(size_t) i - 1] + fj[(size_t) i]);
            const auto zero = Fj[(size_t) (points - 1) / 2]; // x = 0 en el centro: F(0) = 0
            for (auto& v : Fj) v -= zero;
        }
    }

    static void locate (double x, int& i, double& t)
    {
        const auto u = (x + xMax) / step;
        i = juce::jlimit (0, points - 2, (int) std::floor (u));
        t = u - i;
    }
    double fOf (int j, double x) const
    {
        const auto& fj = f[(size_t) j];
        if (x <= -xMax) return fj.front();
        if (x >= xMax) return fj.back();
        int i; double t; locate (x, i, t);
        return fj[(size_t) i] + t * (fj[(size_t) i + 1] - fj[(size_t) i]);
    }
    double FOf (int j, double x) const
    {
        const auto& fj = f[(size_t) j];
        const auto& Fj = F[(size_t) j];
        if (x <= -xMax) return Fj.front() + fj.front() * (x + xMax);
        if (x >= xMax) return Fj.back() + fj.back() * (x - xMax);
        int i; double t; locate (x, i, t);
        return Fj[(size_t) i] + step * (fj[(size_t) i] * t + 0.5 * (fj[(size_t) i + 1] - fj[(size_t) i]) * t * t);
    }
    // B+ entre tablas: mezcla lineal
    template <typename Fn> double blend (double plate, Fn&& fn) const
    {
        const auto u = juce::jlimit (0.0, (double) (plates - 1), (plate - plateMin) / plateStep);
        const auto j = juce::jmin (plates - 2, (int) u);
        const auto w = u - j;
        return (1.0 - w) * fn (j) + w * fn (j + 1);
    }
    double curve (double x, double plate) const { return blend (plate, [&] (int j) { return fOf (j, x); }); }
    double antiderivative (double x, double plate) const { return blend (plate, [&] (int j) { return FOf (j, x); }); }
};

// Se calculan una vez (unos 6 · 4097 · 60 · 60 iteraciones: decenas de ms); el procesador las pide en prepareToPlay para
// que nunca se calculen en el hilo de audio
inline const Tables& tables() { static const Tables t; return t; }
} // namespace TriodeModel

//==============================================================================
// Diode Clipper: el limitador de diodos de los pedales de distorsión, resuelto como circuito (no como curva fija). D. T.
// Yeh, J. S. Abel y J. O. Smith, "Simulation of the Diode Limiter in Guitar Distortion Circuits by Numerical Solution of
// Ordinary Differential Equations", DAFx-07: paso bajo RC con dos diodos en antiparalelo sobre el condensador,
// dVo/dt = (Vi - Vo)/(RC) - (2·Is/C)·sinh(Vo/(N·Vt)) (su ec. 2; R = 2,2 kΩ y C = 0,01 µF en su figura 1: 7234 Hz). Diodo
// 1N4148, modelo SPICE de Nexperia (assets.nexperia.com/documents/spice-model/1N4148.txt): IS = 4,352 nA, N = 1,906;
// Vt = 25,85 mV (300 K). El germanio no está: el único modelo encontrado (IS 200 pA, N 2,19, de una tabla comunitaria) da
// 0,87 V a 1 mA, no los 0,25-0,3 V de un germanio real.
// Integración: regla trapezoidal (A-estable) con Newton, como recomiendan Yeh et al. (métodos implícitos; su referencia es
// 8x); arranque en la muestra anterior (extrapolar desde las dos anteriores ahorra iteraciones pero a 2x con Drive 36 dB
// dispara el error a -13 dB), paso acotado a 0,2 V, hasta 4 iteraciones (más no mejora el error: lo fija la discretización).
// Coste medido (8 voces, sierra, Drive 24 dB, tiempo de render de 20 s): Classic 3,3 s, High 6,0 s, Ultra 10,9 s; Soft
// 1,1 / 1,8 / 3,2 s. Sin ADAA (la curva tiene memoria): el aliasing solo lo baja el sobremuestreo (seno de 5274 Hz con
// Drive 24 dB: -20 / -50 / -75 dBc). Error RMS frente a Radau de SciPy (rtol 1e-9), seno de 1 kHz (scratchpad/clipper_proto.py):
// 2x -76 / -57 / -54 / -49 dB con Drive 0 / 12 / 24 / 36 dB; 8x -100 / -81 / -66 / -57 dB. La aproximación "RC + curva
// fija" se aparta del circuito entre -43 y -5 dB (el polo del RC sube con el nivel): por eso se resuelve la ecuación.
// Entrada x en unidades de Vn (Vi = x·Vn), salida Vo / Vn. Vn: entrada con 2,4 dB de compresión estática, la de tanh(1)
// (0,624 V), así el Drive se siente como en Soft. La curva estática (Vo de equilibrio, sin el condensador) está tabulada
// para la compensación de nivel, el Bias y el display
namespace ClipperModel
{
constexpr double resistor = 2200.0, isat = 4.352e-9, nvt = 1.906 * 0.02585; // Yeh fig. 1; Nexperia 1N4148; N·Vt
constexpr double defaultCutoff = 7234.3;                                        // 1 / (2π · 2,2 kΩ · 0,01 µF)
constexpr int points = 8193;
constexpr double xMax = 64.0; // ±64 Vn (Drive 36 dB = 63)

// Vo de equilibrio: (Vi - Vo)/R = 2·Is·sinh(Vo/NVt) (bisección: 80 pasos)
inline double staticVo (double vi)
{
    double lo = std::min (vi, 0.0) - 1.0e-12, hi = std::max (vi, 0.0) + 1.0e-12;
    for (int k = 0; k < 80; ++k)
    {
        const auto mid = 0.5 * (lo + hi);
        if ((vi - mid) / resistor - 2.0 * isat * std::sinh (mid / nvt) > 0.0) lo = mid; else hi = mid;
    }
    return 0.5 * (lo + hi);
}

struct Tables
{
    double vn = 1.0;
    std::array<double, points> f {}, F {};
    static constexpr double step = 2.0 * xMax / (points - 1);

    Tables()
    {
        double lo = 1.0e-4, hi = 10.0; // Vn: Vo(Vn) / Vn = tanh(1)
        for (int k = 0; k < 80; ++k)
        {
            const auto mid = 0.5 * (lo + hi);
            if (staticVo (mid) / mid > std::tanh (1.0)) lo = mid; else hi = mid;
        }
        vn = 0.5 * (lo + hi);
        for (int i = 0; i < points; ++i)
            f[(size_t) i] = staticVo ((-xMax + step * i) * vn) / vn;
        F[0] = 0.0;
        for (int i = 1; i < points; ++i)
            F[(size_t) i] = F[(size_t) i - 1] + 0.5 * step * (f[(size_t) i - 1] + f[(size_t) i]);
        const auto zero = F[(size_t) (points - 1) / 2];
        for (auto& v : F) v -= zero;
    }
    double curve (double x) const
    {
        if (x <= -xMax) return f.front();
        if (x >= xMax) return f.back();
        const auto u = (x + xMax) / step;
        const auto i = juce::jlimit (0, points - 2, (int) std::floor (u));
        const auto t = u - i;
        return f[(size_t) i] + t * (f[(size_t) i + 1] - f[(size_t) i]);
    }
    double antiderivative (double x) const
    {
        if (x <= -xMax) return F.front() + f.front() * (x + xMax);
        if (x >= xMax) return F.back() + f.back() * (x - xMax);
        const auto u = (x + xMax) / step;
        const auto i = juce::jlimit (0, points - 2, (int) std::floor (u));
        const auto t = u - i;
        return F[(size_t) i] + step * (f[(size_t) i] * t + 0.5 * (f[(size_t) i + 1] - f[(size_t) i]) * t * t);
    }
};

inline const Tables& tables() { static const Tables t; return t; }
} // namespace ClipperModel

// Curva y su antiderivada (F' = f, continua). plate: B+ del triodo (V; solo Triode). Diode Clipper: su curva estática
// (la de verdad depende de la frecuencia y se resuelve en Channel::clipperStep)
inline double curve (int m, double x, double plate = 350.0)
{
    switch (m)
    {
        case diode:  return std::tanh (x + diodeBias) - std::tanh (diodeBias);
        case hard:   return juce::jlimit (-1.0, 1.0, x);
        case fold:   return std::sin (x);
        case triode: return TriodeModel::tables().curve (x, plate);
        case clipper: return ClipperModel::tables().curve (x);
        default:     return std::tanh (x);
    }
}

inline double antiderivative (int m, double x, double plate = 350.0)
{
    switch (m)
    {
        case diode:  return logCosh (x + diodeBias) - x * std::tanh (diodeBias);
        case hard:   return std::abs (x) <= 1.0 ? 0.5 * x * x : std::abs (x) - 0.5;
        case fold:   return -std::cos (x);
        case triode: return TriodeModel::tables().antiderivative (x, plate);
        case clipper: return ClipperModel::tables().antiderivative (x);
        default:     return logCosh (x);
    }
}

// Compensación de nivel: una señal de pico 1 (un oscilador al 100 %) sale con el mismo pico a pico a cualquier drive
// (Soft, Diode, Hard). Fold no se compensa (su salida está acotada a ±1 y la ganancia llega a 0 en cada pliegue). b: Bias
// (desplaza el punto de trabajo; con b = 0, las mismas operaciones de siempre)
inline double makeup (int m, double g, double b = 0.0, double plate = 350.0)
{
    if (m == fold) return 1.0;
    const auto c = 0.5 * (curve (m, g + b, plate) - curve (m, -g + b, plate)); // pico a pico / 2: Diode y Triode son asimétricas
    return c > 1.0e-6 ? 1.0 / c : 1.0;
}

// Controles generales (parámetros voiceSatBias/Tone/Mix/Output), interpolados por muestra por la voz. Valores neutros =
// operaciones idénticas a las de antes (cada término extra suma 0,0 o multiplica por 1,0 exactos):
// - bias: x = g·in + b antes de la curva y - curve(b) después (la continua estática); la que dejan los armónicos pares, el
//   bloqueador de 10 Hz (como en Diode). Va dentro del ADAA como parte de la entrada, así que moverlo no lo desincroniza
// - kLow / kHigh: énfasis antes de la curva y su inverso exacto después (estante de 1.er orden, polo lpCoef): 1 + k·LP
//   (graves) o 1 + k·HP (agudos), k <= 3 (+12 dB). La parte lineal se cancela: solo cambia qué banda satura
// - mix: mezcla en paralelo dentro de la última etapa, con el seco alineado: la entrada de la curva a medio paso
//   (0,5·(x[n] + x[n-1]), el retardo del ADAA1) pasa por las mismas medias bandas que la saturada (sin filtro de peine)
// - trim: ganancia de salida (Output), sobre toda la salida de la saturación
struct Shape
{
    double bias = 0.0, mix = 1.0, kLow = 0.0, kHigh = 0.0, lpCoef = 0.0, plate = 350.0; // plate: B+ del Triode (V)
    double clipCutoff = ClipperModel::defaultCutoff, clipStep = 1.0 / 96000.0; // Diode Clipper: corte del RC (Hz) y paso (s) de la última etapa
    float trim = 1.0f;
    bool tone() const { return kLow != 0.0 || kHigh != 0.0; }
};

// Media banda IIR polifásico: H(z) = 0,5 · (A0(z²) + z⁻¹ · A1(z²)), Ai = producto de pasatodos de 1.er orden; coeficientes
// por el método elíptico de hiir (L. de Soras), 8 coeficientes, transición 0,04: plano hasta 0,21·fs2 (20,16 kHz a 96 kHz),
// rechazo -99,3 dB desde 0,29·fs2 (diseño y respuesta verificados en Python: scratchpad/hb_design.py)
constexpr std::array<double, 8> halfbandCoefs { 0.04063346092419326, 0.1505051290226746, 0.30075705599187408, 0.46077450496145061,
                                                0.6095243148961883, 0.73850384111885725, 0.84922381039206607, 0.9497427837050002 };

// Cadena de 4 pasatodos y[n] = c·x[n] + x[n-1] - c·y[n-1] (la rama Ai(z²) vista a la frecuencia baja)
struct AllpassChain
{
    std::array<double, 4> x1 {}, y1 {};
    double process (double x, int first)
    {
        for (int k = 0; k < 4; ++k)
        {
            const auto c = halfbandCoefs[(size_t) (first + 2 * k)];
            const auto y = c * (x - y1[(size_t) k]) + x1[(size_t) k];
            x1[(size_t) k] = x; y1[(size_t) k] = y;
            x = y;
        }
        return x;
    }
};

// Interpolador 2x: x -> (A0(x), A1(x)) = muestras pares e impares a 2·fs
struct Upsampler2x
{
    AllpassChain a0, a1;
    std::pair<double, double> process (double x) { return { a0.process (x, 0), a1.process (x, 1) }; }
};

// Diezmador 2x: (par, impar) -> 0,5 · (A0(par) + A1(impar anterior))
struct Downsampler2x
{
    AllpassChain a0, a1;
    double oddPrev = 0.0;
    double process (double even, double odd)
    {
        const auto y = 0.5 * (a0.process (even, 0) + a1.process (oddPrev, 1));
        oddPrev = odd;
        return y;
    }
};

constexpr int maxStages = 3; // 8x

struct Channel
{
    double x1 = 0.0, f1 = 0.0;
    int mode = -1;
    float dcX = 0.0f, dcY = 0.0f;
    double preLow = 0.0, preHigh = 0.0, postLow = 0.0, postHigh = 0.0; // estados de los estantes de Tone (antes / después)
    double leafBias = 0.0, leafMix = 1.0, leafCb = 0.0, leafDry = 0.0;  // de la muestra en curso, para la última etapa
    double leafPlate = 350.0;
    double clipV = 0.0, clipF = 0.0;                           // Diode Clipper: Vo (V) y su derivada en el paso anterior
    double leafClipA = 0.0, leafClipB = 0.0, leafClipH = 0.0;  // 1/(RC), 2·Is/C, paso

    std::array<Upsampler2x, maxStages> up;
    std::array<Downsampler2x, maxStages> down;

    void reset (int m)
    {
        x1 = 0.0; f1 = antiderivative (m, 0.0); mode = m; dcX = dcY = 0.0f; up = {}; down = {};
        preLow = preHigh = postLow = postHigh = 0.0;
        clipV = clipF = 0.0;
    }

    // Copia el estado de otro canal (filtro mono: R sigue a L) solo en las etapas en uso: copiar las 3 en cada muestra
    // costaría ~3 veces más memoria movida
    void mirror (const Channel& o, int stages)
    {
        x1 = o.x1; f1 = o.f1; mode = o.mode; dcX = o.dcX; dcY = o.dcY;
        preLow = o.preLow; preHigh = o.preHigh; postLow = o.postLow; postHigh = o.postHigh;
        clipV = o.clipV; clipF = o.clipF;
        for (int s = 0; s < stages; ++s) { up[(size_t) s] = o.up[(size_t) s]; down[(size_t) s] = o.down[(size_t) s]; }
    }

    // Una etapa 2x: sube, pasa las dos muestras por la etapa siguiente (o por la curva en la última) y baja. Pares antes
    // que impares, en sentencias separadas (el estado del ADAA avanza en ese orden)
    double stage (int m, double x, int s, int stages)
    {
        if (s == stages && m == clipper) // el circuito, un paso trapezoidal; el seco sin el medio paso del ADAA
        {
            const auto yw = clipperStep (x);
            if (leafMix >= 1.0)
                return yw - leafCb;
            return leafMix * (yw - leafCb) + leafDry * (x - leafBias);
        }
        if (s == stages)
        {
            const auto xPrev = x1;
            const auto yw = adaa (m, x);
            if (leafMix >= 1.0)
                return yw - leafCb; // Mix 100 %: Bias 0 -> curve (0) = 0, el valor de siempre
            return leafMix * (yw - leafCb) + leafDry * (0.5 * (x + xPrev) - leafBias);
        }
        const auto [even, odd] = up[(size_t) s].process (x);
        const auto yEven = stage (m, even, s + 1, stages);
        const auto yOdd = stage (m, odd, s + 1, stages);
        return down[(size_t) s].process (yEven, yOdd);
    }

    // Un paso de la ecuación del limitador (regla trapezoidal + Newton): Vo[n] = Vo[n-1] + h/2·(f(Vo[n], Vi[n]) + f[n-1])
    double clipperStep (double x)
    {
        constexpr auto nvt = ClipperModel::nvt;
        const auto vn = ClipperModel::tables().vn;
        const auto vi = x * vn, a = leafClipA, b = leafClipB, h = leafClipH;
        const auto rhs = clipV + 0.5 * h * clipF;
        auto w = clipV;
        for (int k = 0; k < 4; ++k)
        {
            const auto e = std::exp (w / nvt), ie = 1.0 / e;
            const auto g = w - rhs - 0.5 * h * (a * (vi - w) - b * 0.5 * (e - ie));
            const auto dg = 1.0 + 0.5 * h * (a + b * 0.5 * (e + ie) / nvt);
            const auto dw = juce::jlimit (-0.2, 0.2, g / dg);
            w -= dw;
            if (std::abs (dw) < 1.0e-7) // 0,1 µV: el error frente a Radau no cambia y ahorra ~8 % de iteraciones
                break;
        }
        clipV = w;
        clipF = a * (vi - w) - b * std::sinh (w / nvt);
        return w / vn;
    }

    double adaa (int m, double x)
    {
        const auto f = antiderivative (m, x, leafPlate);
        const auto dx = x - x1;
        const auto y = std::abs (dx) > 1.0e-5 ? (f - f1) / dx : curve (m, 0.5 * (x + x1), leafPlate);
        x1 = x; f1 = f;
        return y;
    }

    // in: muestra de la voz; g: ganancia de entrada; out: compensación; wet: 0..1 (fundido de entrada en los primeros 3 dB);
    // stages: 1 (2x, Classic: la ruta de siempre, mismas operaciones en el mismo orden), 2 (4x) o 3 (8x)
    float process (int m, float in, double g, double out, float wet, float dcCoef, int stages = 1, const Shape& sh = {})
    {
        leafPlate = sh.plate;
        if (m == clipper) // C del corte pedido con R fija: a = 1/(RC) = 2π·fc, b = 2·Is/C = 2·Is·2π·R·fc
        {
            const auto w = juce::MathConstants<double>::twoPi * sh.clipCutoff;
            leafClipA = w;
            leafClipB = 2.0 * ClipperModel::isat * w * ClipperModel::resistor;
            leafClipH = sh.clipStep;
        }
        if (m != mode) { f1 = antiderivative (m, x1, leafPlate); mode = m; } // cambio de curva: la antiderivada previa con la nueva
        auto v = (double) in;
        const auto tone = sh.tone();
        if (tone) // énfasis: v·(1 + kLow·LP)·(1 + kHigh·HP), LP de un polo
        {
            preLow = sh.lpCoef * preLow + (1.0 - sh.lpCoef) * v;
            v += sh.kLow * preLow;
            preHigh = sh.lpCoef * preHigh + (1.0 - sh.lpCoef) * v;
            v += sh.kHigh * (v - preHigh);
        }
        leafBias = sh.bias;
        leafMix = sh.mix;
        leafCb = sh.bias != 0.0 ? curve (m, sh.bias, sh.plate) : 0.0;
        leafDry = (1.0 - sh.mix) / (g * out); // el seco, en las unidades de antes de la compensación (se multiplica por out)
        const auto y = stage (m, g * v + sh.bias, 0, juce::jlimit (1, maxStages, stages));
        auto s = (float) (y * out);
        if (tone) // inverso exacto, en orden contrario: y = (u + kHigh·a·sH) / (1 + kHigh·a); y = (u - kLow·a·sL) / (1 + kLow·(1 - a))
        {
            const auto a = sh.lpCoef;
            auto u = (double) s;
            u = (u + sh.kHigh * a * postHigh) / (1.0 + sh.kHigh * a);
            postHigh = a * postHigh + (1.0 - a) * u;
            u = (u - sh.kLow * a * postLow) / (1.0 + sh.kLow * (1.0 - a));
            postLow = a * postLow + (1.0 - a) * u;
            s = (float) u;
        }
        if (m == diode || m == triode || sh.bias != 0.0) // la asimetría deja continua: bloqueador de un polo a 10 Hz
        {
            const auto yDc = s - dcX + dcCoef * dcY;
            dcX = s; dcY = yDc; s = yDc;
        }
        return (in + wet * (s - in)) * sh.trim;
    }
};
} // namespace VoiceSat
