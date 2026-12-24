// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde Engines/Ddsp.h, dentro de la unidad de compilación de KoniSynth.cpp. No es una cabecera independiente.
#pragma once

//==============================================================================
// Consonantes de las voces: dan forma a lo que sale de la red, sin que la red se entere (oye la vocal desde el principio).
//
// Una consonante es un gesto con una suelta: antes, el cierre (silencio, murmullo, contactos de la lengua o ruido); después, los
// formantes van de su sitio al de la vocal. Todo es función del tiempo desde el inicio del gesto. Tres piezas:
//   - Los armónicos, cada 5 ms (como Klatt 1980: basta para las transiciones más rápidas): se mueven los formantes de la vocal
//     deformando el eje de frecuencias y, durante el cierre, se mezclan con el espectro propio de la consonante.
//   - La voz (armónicos y soplo), con una ganancia por muestra.
//   - El ruido de la consonante: explosión, aspiración o fricción.
// Formantes de cada vocal: medidos en el modelo de voces. Consonantes: puntos de partida de Klatt 1980 (tablas II y III) y Quilis
// 1993; tiempos y niveles, ajustados de oído [E]
namespace Ddsp::Speech
{
enum Consonant { none, letterM, letterL, letterR, letterS, letterP, letterK, numConsonants };

constexpr int numFormants = 3;
using Formants = std::array<double, numFormants>;

inline double smoothstep (double x)
{
    x = juce::jlimit (0.0, 1.0, x);
    return x * x * (3.0 - 2.0 * x);
}

inline double square (double x) { return x * x; }
inline double octaves (double ratio) { return Math::logP (ratio) / Math::ln2; }
inline double mix (double a, double b, double share) { return a + (b - a) * share; }
constexpr double nepersPerDb = 0.11512925464970229;

//==============================================================================
// Vocales

inline constexpr int numRegisters = 5; // Soprano, Mezzo, Countertenor, Tenor y Baritone-Bass

inline double tractScale (int registerIndex) // tamaño del tracto respecto a un tenor
{
    static constexpr double scales[numRegisters] = { 1.17, 1.12, 1.05, 1.0, 0.97 };
    return scales[juce::jlimit (0, numRegisters - 1, registerIndex)];
}

inline Formants vowelFormants (int registerIndex, const std::array<float, kSlots>& weights) // media geométrica de las que suenan
{
    static constexpr double table[numRegisters][kSlots][numFormants] = { // a, e, i, o, u, otra
        { { 887, 1400, 3351 }, { 576, 1823, 3000 }, { 418, 2356, 3630 }, { 634, 1041, 3245 }, { 418, 873, 3460 }, { 585, 1755, 2925 } },
        { { 819, 1481, 3400 }, { 576, 1975, 3000 }, { 318, 2450, 3500 }, { 604, 1000, 3300 }, { 334, 819, 3400 }, { 560, 1680, 2800 } },
        { { 859, 1300, 2765 }, { 460, 1913, 2700 }, { 339, 2140, 2900 }, { 531, 793, 2512 }, { 362, 793, 2394 }, { 525, 1575, 2625 } },
        { { 654, 1128, 2948 }, { 523, 1554, 2635 }, { 339, 2140, 2850 }, { 498, 901, 2995 }, { 392, 832, 3044 }, { 500, 1500, 2500 } },
        { { 644, 1080, 2901 }, { 515, 1630, 2635 }, { 276, 2150, 2721 }, { 460, 830, 2948 }, { 323, 793, 2901 }, { 485, 1455, 2425 } } };
    const auto& vowels = table[juce::jlimit (0, numRegisters - 1, registerIndex)];
    Formants result {};
    for (size_t n = 0; n < result.size(); ++n)
    {
        double sum = 0.0, total = 0.0;
        for (size_t slot = 0; slot < weights.size(); ++slot)
        {
            sum += weights[slot] * Math::logP (vowels[slot][n]);
            total += weights[slot];
        }
        result[n] = Math::expP (sum / std::max (total, 1.0e-6));
    }
    return result;
}

//==============================================================================
// Consonantes

struct Resonance
{
    double centre, width; // Hz
};

struct Timing // s
{
    double onset;         // del inicio a la suelta, tras un silencio
    double closure;       // lo mismo, si la voz ya sonaba
    double voiceDelay;    // de la suelta a la voz
    double move[numFormants];
};

inline const Timing& timingOf (int consonant)
{
    static constexpr Timing table[numConsonants] = {
        { 0.0, 0.0, 0.0, { 0.0, 0.0, 0.0 } },
        { 0.075, 0.075, 0.0, { 0.020, 0.035, 0.035 } },    // m
        { 0.080, 0.085, 0.0, { 0.012, 0.050, 0.050 } },    // l oscura
        { 0.115, 0.115, 0.0, { 0.018, 0.040, 0.040 } },    // r fuerte: tres contactos
        { 0.105, 0.105, 0.006, { 0.022, 0.045, 0.045 } },  // s castellana
        { 0.0, 0.065, 0.010, { 0.020, 0.030, 0.030 } },    // p sin aspirar
        { 0.0, 0.060, 0.030, { 0.025, 0.060, 0.060 } } };  // k
    return table[consonant];
}

struct Resonator // sonidos con resonancias propias: l y r
{
    Resonance poles[5];
    double zeroCentre, zeroWidth; // 0: sin cero
    double vowelPull;             // cuánto sigue su F2 al de la vocal
    double levelDb;
};

inline const Resonator* resonatorOf (int consonant)
{
    static constexpr Resonator lateral { { { 360, 70 }, { 1050, 110 }, { 2800, 200 }, { 3500, 250 }, { 4400, 400 } }, 1900, 350, 0.15, -3.0 };
    static constexpr Resonator trill { { { 450, 90 }, { 1350, 130 }, { 2250, 200 }, { 3400, 300 }, { 4400, 400 } }, 0, 0, 0.35, -2.0 };
    switch (consonant)
    {
        case letterL:  return &lateral;
        case letterR:  return &trill;
        default: return nullptr;
    }
}

// k: la explosión y F2 siguen a la vocal. Ante e, i, hacia F3 (0: vocal de atrás; 1: de delante)
inline double frontness (const Formants& vowel, double scale) { return smoothstep ((vowel[1] / scale - 1400.0) / 300.0); }

inline Formants velarFormants (const Formants& vowel, double scale)
{
    const auto middle = juce::jlimit (0.0, 1.0, 1.0 - std::abs (vowel[1] / scale - 1300.0) / 400.0);
    const auto second = std::min (1.25 * vowel[1], std::max (vowel[1], 1990.0 * scale));
    const auto third = mix (vowel[2], 2850.0 * scale, frontness (vowel, scale)) - 400.0 * scale * middle;
    return { std::min (vowel[0], 280.0), second, third };
}

inline Formants releaseFormants (int consonant, const Formants& vowel, double scale) // de dónde salen los formantes hacia la vocal
{
    const auto locus = [&vowel, scale] (double centre, double pull) { return mix (centre * scale, vowel[1], pull); };
    if (const auto* own = resonatorOf (consonant))
        return { own->poles[0].centre, locus (own->poles[1].centre, own->vowelPull), own->poles[2].centre * scale };
    switch (consonant)
    {
        case letterM:  return { 280.0, locus (720.0, 0.75), vowel[2] - 250.0 };
        case letterP:  return { std::min (vowel[0], 330.0), locus (720.0, 0.75), vowel[2] - 250.0 };
        case letterS:  return { std::min (vowel[0], 340.0), locus (1700.0, 0.4), mix (vowel[2], 2650.0 * scale, 0.5) };
        case letterK:  return velarFormants (vowel, scale);
        default: return vowel;
    }
}

//==============================================================================
// Un gesto en marcha
class Gesture
{
public:
    bool isActive() const { return consonant != none; }
    bool isStarting (double window) const { return isActive() && age < window; }
    bool isReleased() const { return age >= release; }
    int current() const { return consonant; }

    // afterSilence: la voz no sonaba. gap: s desde la sílaba anterior (las notas rápidas la acortan). amount: 0..1
    void start (int newConsonant, bool afterSilence, double gap, double newAmount)
    {
        constexpr double unhurried = 0.25, fastest = 0.55;
        consonant = newConsonant;
        isFresh = afterSilence;
        amount = newAmount;
        speed = juce::jlimit (fastest, 1.0, gap / unhurried);
        const auto& timing = timingOf (consonant);
        release = speed * (isFresh ? timing.onset : timing.closure);
        approach = isFresh ? 0.0 : 0.022 * speed;
        end = release + timing.voiceDelay + *std::max_element (std::begin (timing.move), std::end (timing.move));
        age = 0.0;
        noiseBuilt = false;
    }

    void stop() { consonant = none; }

    void advance (double seconds)
    {
        age += seconds;
        if (age > end + noiseTail)
            stop();
    }

    //==========================================================================
    // Armónicos dentro de ahead s: harmonics pasa de la vocal a la vocal articulada
    void shape (std::array<double, kHarm>& harmonics, int count, double f0, const Formants& vowel, double scale, double ahead) const
    {
        const auto time = age + ahead;
        if (count < 1 || time > end)
            return;
        const auto onset = releaseFormants (consonant, vowel, scale);
        const auto closed = closure (time);
        const auto loudest = *std::max_element (harmonics.begin(), harmonics.begin() + count);
        moveFormants (harmonics, count, f0, vowel, formantsAt (time, vowel, onset));
        if (closed <= 0.0)
            return;
        if (consonant == letterM)
            blendMurmur (harmonics, count, f0, loudest, closed);
        else if (const auto* own = resonatorOf (consonant))
            blendResonator (harmonics, count, f0, loudest, closed, *own, onset, scale);
    }

    double voiceGain (double ahead) const // de armónicos y soplo
    {
        const auto time = age + ahead;
        auto gain = 1.0;
        switch (consonant)
        {
            case letterP:
            case letterK:  gain = stopGate (time); break;
            case letterS:  gain = fricativeGate (time); break;
            case letterR:  gain = trillGate (time); break;
            default: break;
        }
        const auto entry = isFresh && consonant != letterP && consonant != letterK ? smoothstep (time / 0.012) : 1.0;
        return entry * (1.0 - amount * (1.0 - gain));
    }

    double breathGain (double ahead) const // del soplo de la voz, además: el cierre lo tapa
    {
        const auto closedDb = resonatorOf (consonant) != nullptr ? -6.0 : -18.0;
        return Math::dbToGain (closedDb * closure (age + ahead));
    }

    //==========================================================================
    // Ruido de la consonante

    // La fricción suena antes de la suelta; la explosión, desde ella. m, l y r no llevan ruido
    bool needsNoise() const
    {
        if (consonant == letterS)
            return true;
        return (consonant == letterP || consonant == letterK) && isReleased();
    }

    // Prepara los filtros una vez, con la vocal de ese momento. reference: RMS de la vocal. toFilter pasa 65 bandas (dB) a un FIR y
    // devuelve la raíz de su energía
    template <typename BandsToFilter>
    void buildNoise (const Formants& vowel, double scale, double reference, double rate, BandsToFilter&& toFilter)
    {
        if (noiseBuilt)
            return;
        noiseBuilt = true;
        noiseLevel = noiseBreath = 0.0;
        const auto gainFor = [this, reference] (double db, double filterRms) { return amount * reference * Math::dbToGain (db) / std::max (filterRms, 1.0e-9); };
        if (consonant == letterS)
        {
            noiseLevel = gainFor (-9.0, toFilter (false, [scale] (double hz) { return fricationDb (hz, 4300.0 * scale); }));
            return;
        }
        const auto breathDb = consonant == letterP ? -26.0 : -27.0;
        noiseBreath = gainFor (breathDb + burstBoost, toFilter (true, [&vowel, scale] (double hz) { return aspirationDb (hz, vowel, scale); }));
        if (consonant == letterP)
            noiseLevel = gainFor (-13.0 + burstBoost, toFilter (false, labialBurstDb));
        else
            tuneCavity (vowel, scale, rate, gainFor (-7.0 + burstBoost, 1.0));
    }

    bool isNoiseBuilt() const { return noiseBuilt; }

    // Una muestra: source, ruido blanco; burst y breath, el mismo ruido por los dos filtros
    double noiseSample (double source, double burst, double breath, double ahead)
    {
        const auto time = age + ahead;
        if (consonant == letterS)
            return burst * noiseLevel * smoothstep ((time - 0.5 * approach) / 0.040) * smoothstep ((release + 0.006 - time) / 0.022);
        const auto since = time - release;
        if (since < 0.0)
            return 0.0;
        const auto voiceDelay = timingOf (consonant).voiceDelay;
        const auto aspiration = breath * noiseBreath * smoothstep (since / 0.004) * smoothstep ((voiceDelay + 0.012 - since) / 0.012);
        if (consonant == letterP)
            return aspiration + burst * noiseLevel * std::min (1.0, since / 0.0004) * Math::expP (-since / 0.004);
        const auto puff = source * velarPuff (since);
        return aspiration + cavity[0].next (puff) + cavity[1].next (puff);
    }

private:
    static constexpr double noiseTail = 0.05;    // s: la caída de la explosión puede pasar del final de los formantes
    static constexpr double burstBoost = 2.92;   // dB [E]

    //==========================================================================
    double closure (double time) const // 0: vocal; 1: cerrada
    {
        const auto closes = isFresh ? 1.0 : smoothstep ((time - 0.5 * approach) / 0.012);
        const auto opens = smoothstep ((release - time) / 0.008 + 0.5);
        return amount * std::min (closes, opens);
    }

    Formants formantsAt (double time, const Formants& vowel, const Formants& onset) const
    {
        const auto& timing = timingOf (consonant);
        const auto into = isFresh ? 1.0 : smoothstep (time / approach);
        Formants result {};
        for (size_t n = 0; n < result.size(); ++n)
        {
            const auto progress = juce::jlimit (0.0, 1.0, (time - release - 0.4 * timing.voiceDelay) / (timing.move[n] * speed));
            double sine, cosine;
            Math::sinCos<false> (0.5 * progress, sine, cosine);
            result[n] = mix (vowel[n], onset[n], amount * std::min (into, 0.5 + 0.5 * cosine));
        }
        return result;
    }

    // La envolvente se lee en el eje deformado que lleva target a vowel. Al bajar F1, lo que queda por encima pierde nivel, como en
    // una cascada de resonancias (40 dB por década, al 65 % [E])
    static void moveFormants (std::array<double, kHarm>& harmonics, int count, double f0, const Formants& vowel, const Formants& target)
    {
        constexpr double beyond = 30000.0;
        const double to[] = { 0.0, target[0], std::max (target[1], target[0] + 1.0), std::max (target[2], target[1] + 1.0), std::max (5000.0, target[2] + 600.0), beyond };
        const double from[] = { 0.0, vowel[0], vowel[1], vowel[2], std::max (5000.0, vowel[2] + 600.0), beyond };
        const auto dropDb = 0.65 * 40.0 * std::min (0.0, Math::logP (target[0] / vowel[0]) / Math::logP (10.0));

        std::array<double, kHarm> logs;
        for (int index = 0; index < count; ++index)
            logs[(size_t) index] = Math::logP (harmonics[(size_t) index] + 1.0e-9);
        int piece = 0;
        for (int index = 0; index < count; ++index)
        {
            const auto hz = (index + 1) * f0;
            while (piece < 4 && hz > to[piece + 1])
                ++piece;
            const auto source = mix (from[piece], from[piece + 1], (hz - to[piece]) / (to[piece + 1] - to[piece]));
            const auto place = juce::jlimit (0.0, count - 1.0, source / f0 - 1.0);
            const auto below = std::min ((int) place, count - 1);
            const auto above = std::min (below + 1, count - 1);
            const auto level = mix (logs[(size_t) below], logs[(size_t) above], place - below);
            harmonics[(size_t) index] = Math::expP (level + nepersPerDb * dropDb * smoothstep ((hz / target[0] - 1.0) / 0.8));
        }
    }

    // m: murmullo nasal, igual para todas las vocales
    static double murmurDb (double hz)
    {
        static constexpr double points[][2] = { { 0, -5 }, { 330, -5 }, { 520, -17 }, { 800, -27 }, { 1000, -31 }, { 1250, -24 }, { 2200, -28 }, { 3000, -40 }, { 4500, -62 }, { 6000, -85 } };
        for (size_t n = 1; n < std::size (points); ++n)
            if (hz < points[n][0])
                return mix (points[n - 1][1], points[n][1], (hz - points[n - 1][0]) / (points[n][0] - points[n - 1][0]));
        return points[std::size (points) - 1][1];
    }

    static void blend (double& harmonic, double loudest, double db, double share) // en dB, hacia db bajo el mayor armónico
    {
        const auto own = Math::logP (loudest + 1.0e-9) + nepersPerDb * db;
        harmonic = Math::expP (mix (Math::logP (harmonic + 1.0e-9), own, share));
    }

    static void blendMurmur (std::array<double, kHarm>& harmonics, int count, double f0, double loudest, double closed)
    {
        for (int index = 0; index < count; ++index)
            blend (harmonics[(size_t) index], loudest, murmurDb ((index + 1) * f0), closed);
    }

    static double resonanceDb (double hz, double centre, double width) // 0 dB en continua
    {
        const auto top = square (centre) + 0.25 * square (width);
        return Math::logP (square (top) / (square (hz * hz - top) + square (width * hz) + 1.0)) / (2.0 * nepersPerDb);
    }

    static void blendResonator (std::array<double, kHarm>& harmonics, int count, double f0, double loudest, double closed,
                                const Resonator& own, const Formants& onset, double scale)
    {
        constexpr double voiceSlope = -7.0; // dB por octava
        std::array<double, kHarm> db;
        for (int index = 0; index < count; ++index)
        {
            const auto hz = (index + 1) * f0;
            auto sum = voiceSlope * octaves (std::max (hz, 60.0) / 100.0);
            for (size_t n = 0; n < std::size (own.poles); ++n)
                sum += resonanceDb (hz, n < onset.size() ? onset[n] : own.poles[n].centre * scale, own.poles[n].width);
            if (own.zeroCentre > 0.0)
                sum -= 0.7 * resonanceDb (hz, own.zeroCentre * scale, own.zeroWidth);
            db[(size_t) index] = sum;
        }
        const auto highest = *std::max_element (db.begin(), db.begin() + count);
        const auto level = Math::dbToGain (own.levelDb * closed);
        for (int index = 0; index < count; ++index)
        {
            blend (harmonics[(size_t) index], loudest, db[(size_t) index] - highest, closed);
            harmonics[(size_t) index] *= level;
        }
    }

    //==========================================================================
    double stopGate (double time) const // p, k: silencio hasta la voz
    {
        if (time >= release)
            return smoothstep ((time - release - timingOf (consonant).voiceDelay + 0.003) / 0.014);
        return isFresh ? 0.0 : 1.0 - smoothstep ((time - 0.6 * approach) / 0.012);
    }

    double fricativeGate (double time) const // s: la voz calla mientras dura
    {
        const auto before = isFresh ? 0.0 : 1.0 - smoothstep ((time - 0.5 * approach) / 0.022);
        const auto after = time < release - 0.02 ? 0.0 : smoothstep ((time - release + 0.006) / 0.020);
        return std::max (before, after);
    }

    double trillGate (double time) const // r: tres contactos de la lengua, a unos 26 por segundo
    {
        constexpr int contacts = 3;
        constexpr double halfContact = 0.0145, depth = 0.84;
        const auto period = 0.038 * std::max (speed, 0.8);
        auto gain = 1.0;
        for (int n = 0; n < contacts; ++n)
        {
            const auto centre = release - 0.011 - n * period;
            gain = std::min (gain, 1.0 - depth * smoothstep (2.2 * (1.0 - std::abs (time - centre) / halfContact)));
        }
        return gain;
    }

    //==========================================================================
    // Bandas de ruido (dB respecto a la mayor)
    static double labialBurstDb (double hz) // p: difusa, cae con la frecuencia
    {
        return -6.0 * octaves (std::max (hz, 500.0) / 500.0) - 12.0 * std::max (0.0, octaves (250.0 / hz));
    }

    static double fricationDb (double hz, double centre) // s con la punta de la lengua
    {
        constexpr double width = 0.55; // octavas
        const auto distance = octaves (hz / centre);
        const auto peak = -6.0 * square (distance / width);
        if (distance <= 0.0)
            return std::max (peak, -34.0);
        return std::max (peak, -9.0 * distance - (distance > 0.05 ? 3.0 : 0.0));
    }

    static double aspirationDb (double hz, const Formants& vowel, double scale) // ruido con los formantes de la vocal
    {
        const auto peak = [hz] (double centre, double width) { return -10.0 / Math::logP (10.0) * Math::logP (1.0 + square ((hz - centre) / width)); };
        return std::max ({ peak (vowel[1], 200.0), peak (vowel[2], 300.0) - 5.0, peak (4000.0 * scale, 700.0) - 9.0 });
    }

    //==========================================================================
    // k: un soplo breve por la resonancia de la cavidad de delante y, más débil, por la siguiente
    struct TwoPole
    {
        double gain = 0.0, a1 = 0.0, a2 = 0.0, y1 = 0.0, y2 = 0.0;

        double next (double x)
        {
            const auto y = gain * x + a1 * y1 + a2 * y2;
            y2 = y1;
            y1 = y;
            return y;
        }
    };

    static double velarPuff (double since) // de entrada redondeada: un soplo, no un chasquido
    {
        constexpr double rise = 0.003, fall = 0.008;
        return smoothstep (since / rise) * Math::expP (-since / fall);
    }

    static TwoPole tuned (double hz, double width, double level, double rate)
    {
        constexpr double puffEnergy = 0.0025;   // s: integral de velarPuff al cuadrado
        constexpr double sounding = 0.012;      // s en que el soplo tiene el nivel pedido
        constexpr double noisePower = 1.0 / 3.0;
        const auto radius = Math::expP (-juce::MathConstants<double>::pi * width / rate);
        const auto squared = radius * radius;
        double sine, cosine;
        Math::sinCos<false> (hz / rate, sine, cosine);
        const auto doubled = 2.0 * cosine * cosine - 1.0;
        const auto energy = (1.0 + squared) / ((1.0 - squared) * (1.0 - 2.0 * squared * doubled + squared * squared)); // de su respuesta
        TwoPole result;
        result.gain = level * std::sqrt (sounding / (noisePower * puffEnergy * energy));
        result.a1 = 2.0 * radius * cosine;
        result.a2 = -squared;
        return result;
    }

    void tuneCavity (const Formants& vowel, double scale, double rate, double level)
    {
        constexpr double width = 150.0, secondLevel = 0.22;
        const auto onset = velarFormants (vowel, scale);
        const auto centre = mix (onset[1], onset[2], frontness (vowel, scale));
        cavity[0] = tuned (centre, width, level, rate);
        cavity[1] = tuned (std::min (3.0 * centre, 5200.0 * scale), 3.0 * width, secondLevel * level, rate);
    }

    //==========================================================================
    int consonant = none;
    bool isFresh = true, noiseBuilt = false;
    double age = 0.0, release = 0.0, approach = 0.0, end = 0.0; // s
    double speed = 1.0, amount = 1.0;
    double noiseLevel = 0.0, noiseBreath = 0.0;
    std::array<TwoPole, 2> cavity;
};
} // namespace Ddsp::Speech
