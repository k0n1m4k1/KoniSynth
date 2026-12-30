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
// 1993; tiempos y niveles, ajustados de oído [E]. b y d: medidas en 47 sílabas cantadas de VocalSet (19 voces; formantes, en las
// de hombre). Niveles, brillo, duraciones y caída de la altura: orientados por unas 18 000 consonantes cantadas en español e
// italiano (GTSinger, 5 cantantes), con la vocal siguiente como referencia. Lo demás, aproximado con la misma base [E]
namespace Ddsp::Speech
{
enum Consonant
{
    none, letterM, letterL, letterR, letterS, letterF, letterP, letterB, letterD, letterT, letterK, letterN, letterV, letterCh,
    letterZ, // zapato
    letterJ, // jota, gente
    letterG, // gato, guerra
    letterY, // yo, llama
    letterTap, // la r de «cara» y «tres»; letterR es la de «rosa» y «carro»
    numConsonants
};
constexpr int numRandomConsonants = letterD; // Random elige entre las ocho primeras: los presets que lo usan no cambian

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
        { 0.105, 0.105, 0.006, { 0.022, 0.045, 0.045 } },  // s castellana. Cantadas, la mitad pasan de 150 ms
        { 0.100, 0.100, 0.004, { 0.022, 0.040, 0.040 } },  // f
        { 0.0, 0.065, 0.010, { 0.020, 0.030, 0.030 } },    // p sin aspirar
        { 0.060, 0.065, 0.004, { 0.030, 0.050, 0.050 } },  // b
        { 0.055, 0.055, 0.008, { 0.050, 0.080, 0.070 } },  // d
        { 0.0, 0.070, 0.014, { 0.025, 0.045, 0.045 } },    // t dental, sin aspirar
        { 0.0, 0.070, 0.024, { 0.025, 0.050, 0.050 } },    // k sin aspirar
        { 0.075, 0.075, 0.0, { 0.020, 0.045, 0.045 } },    // n
        { 0.075, 0.075, 0.0, { 0.022, 0.040, 0.040 } },    // v
        { 0.0, 0.060, 0.080, { 0.025, 0.050, 0.050 } },    // ch: el retardo de la voz es su fricción
        { 0.110, 0.110, 0.004, { 0.022, 0.040, 0.040 } },  // z
        { 0.095, 0.095, 0.010, { 0.025, 0.050, 0.050 } },  // j
        { 0.060, 0.065, 0.006, { 0.028, 0.050, 0.050 } },  // g
        { 0.075, 0.080, 0.0, { 0.035, 0.070, 0.070 } },   // y
        { 0.045, 0.045, 0.0, { 0.014, 0.030, 0.030 } } };  // r suave: un contacto [E]
    return table[consonant];
}

struct Resonator // sonidos con resonancias propias: l, r e y
{
    Resonance poles[5];
    double zeroCentre, zeroWidth; // 0: sin cero
    double vowelPull;             // cuánto sigue su F2 al de la vocal
    double levelDb;
};

inline const Resonator* resonatorOf (int consonant)
{
    static constexpr Resonator lateral { { { 360, 70 }, { 1050, 110 }, { 2800, 200 }, { 3500, 250 }, { 4400, 400 } }, 1900, 350, 0.15, -1.0 };
    static constexpr Resonator trill { { { 450, 90 }, { 1350, 130 }, { 2250, 200 }, { 3400, 300 }, { 4400, 400 } }, 0, 0, 0.35, 0.0 };
    static constexpr Resonator palatal { { { 280, 70 }, { 2150, 150 }, { 2950, 220 }, { 3600, 300 }, { 4400, 400 } }, 0, 0, 0.1, -2.0 };
    switch (consonant)
    {
        case letterL:  return &lateral;
        case letterR:
        case letterTap: return &trill;
        case letterY:  return &palatal;
        default: return nullptr;
    }
}

inline bool isVoicelessFricative (int consonant)
{
    return consonant == letterS || consonant == letterF || consonant == letterZ || consonant == letterJ;
}

inline bool hasFriction (int consonant) // ruido durante el cierre
{
    return isVoicelessFricative (consonant) || consonant == letterV || consonant == letterY;
}

inline bool isRolled (int consonant) { return consonant == letterR || consonant == letterTap; }
inline bool hasVoicedFriction (int consonant) { return consonant == letterV || consonant == letterY; }

// Cents que baja la altura con la boca cerrada: hay menos presión en la glotis. Medianas cantadas (la v, a la baja: 118 medidos)
inline double pitchDipCents (int consonant)
{
    switch (consonant)
    {
        case letterM:
        case letterN:
        case letterL:   return 30.0;
        case letterR:
        case letterTap: return 20.0;
        case letterB:
        case letterD:
        case letterG:   return 50.0;
        case letterV:   return 80.0;
        default:        return 0.0;
    }
}

inline bool isNasal (int consonant) { return consonant == letterM || consonant == letterN; }
inline bool isVoicelessStop (int consonant) { return consonant == letterP || consonant == letterT || consonant == letterK || consonant == letterCh; }
inline bool isVoicedStop (int consonant) { return consonant == letterB || consonant == letterD || consonant == letterG; } // cierran sin callar la voz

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
        case letterF:  return { std::min (vowel[0], 340.0), locus (1000.0, 0.7), vowel[2] - 200.0 };
        case letterB:  return { std::min (vowel[0], 330.0), locus (720.0, 0.85), vowel[2] - 150.0 };
        case letterD:
        case letterT:  return { std::min (vowel[0], 300.0), locus (1800.0, 0.25), mix (vowel[2], 2650.0 * scale, 0.5) };
        case letterN:  return { 280.0, locus (1700.0, 0.35), mix (vowel[2], 2650.0 * scale, 0.5) };
        case letterV:  return { std::min (vowel[0], 300.0), locus (1100.0, 0.7), vowel[2] - 200.0 };
        case letterCh: return { std::min (vowel[0], 300.0), locus (1900.0, 0.3), mix (vowel[2], 2750.0 * scale, 0.6) };
        case letterZ:  return { std::min (vowel[0], 340.0), locus (1400.0, 0.5), mix (vowel[2], 2600.0 * scale, 0.5) };
        case letterJ:
        case letterG:
        case letterK: // F2 y F3 casi se juntan: el cierre está en el velo, más adelante ante e, i
        {
            const auto second = std::max (locus (1700.0, 0.8), vowel[1]);
            return { std::min (vowel[0], 300.0), second, std::max (second + 250.0, mix (vowel[2], second, 0.5)) };
        }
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
    bool isSettled() const { return ! isActive() || age > end; } // la vocal ya está en su sitio
    bool isClosing() const { return isActive() && isCoda; }
    int current() const { return consonant; }

    // afterSilence: la voz no sonaba. gap: s desde la sílaba anterior (las notas rápidas la acortan). amount: 0..1
    // followsClosed: la boca ya está cerrada por otra consonante (la n de «can-ta», la s de «sta»): de una a otra, sin pasar por la vocal
    // isBetweenVowels: la b, la d y la g de «lobo», «nada» y «lago», que no llegan a cerrar
    void start (int newConsonant, bool afterSilence, double gap, double newAmount, bool followsClosed = false, bool isBetweenVowels = false,
                const Timing* ownTiming = nullptr)
    {
        constexpr double unhurried = 0.25, fastest = 0.55;
        voiceBefore = followsClosed ? voiceGain (0.0) : 1.0;
        breathBefore = followsClosed ? breathGain (0.0) : 1.0;
        isLinked = followsClosed;
        consonant = newConsonant;
        isFresh = afterSilence;
        amount = newAmount;
        speed = juce::jlimit (fastest, 1.0, gap / unhurried);
        reach = mix (hurriedReach, 1.0, (speed - fastest) / (1.0 - fastest));
        isSoft = isBetweenVowels && ! afterSilence && isVoicedStop (newConsonant);
        isCoda = false;
        timing = ownTiming != nullptr ? *ownTiming : timingOf (consonant);
        release = speed * (isFresh ? timing.onset : timing.closure);
        opensAt = release;
        approach = isFresh ? 0.0 : 0.022 * speed;
        closing = 0.012;
        end = release + timing.voiceDelay + *std::max_element (std::begin (timing.move), std::end (timing.move));
        age = 0.0;
        noiseBuilt = false;
    }

    // Consonante final: se cierra y ya no se abre, la nota se apaga en ella. newSpeed: por debajo de 1, más corta
    void startCoda (int newConsonant, double newAmount, double newSpeed = 1.0, const Timing* ownTiming = nullptr)
    {
        consonant = newConsonant;
        timing = ownTiming != nullptr ? *ownTiming : timingOf (consonant);
        isFresh = false;
        isCoda = true;
        isLinked = false;
        amount = newAmount;
        speed = newSpeed;
        reach = 1.0;
        isSoft = false;
        approach = speed * codaApproach (consonant); // 100 ms en total: la sílaba siguiente no la corta
        closing = 0.045 * speed;
        release = approach + speed * codaHold (consonant);
        opensAt = std::numeric_limits<double>::max();
        end = std::numeric_limits<double>::max();
        age = 0.0;
        noiseBuilt = false;
    }

    // La final se abre en la vocal que sigue: «lumen est» se canta «lume-nest»
    void openCoda()
    {
        isCoda = false;
        opensAt = age + 0.010;
        end = opensAt + timing.voiceDelay + *std::max_element (std::begin (timing.move), std::end (timing.move));
    }

    static double codaLength (int consonant) // s que necesita una final para oírse entera
    {
        constexpr double sonorantHold = 0.030, burst = 0.015;
        const auto isStop = isVoicelessStop (consonant) || isVoicedStop (consonant);
        const auto hold = std::min (codaHold (consonant), isStop || hasFriction (consonant) || isRolled (consonant) ? 1.0 : sonorantHold);
        return codaApproach (consonant) + hold + (isStop ? burst : 0.0);
    }

    void stop() { consonant = none; }

    void advance (double seconds)
    {
        age += seconds;
        if (age > end + noiseTail)
            stop();
    }

    // Para los modelos que cantan los fonemas (DdspPhones.h): dónde está la consonante dentro de ahead s
    struct Phase
    {
        bool isBefore = false, isClosed = false; // aún en la vocal anterior; en la consonante
        double progress = 0.0;                   // parte de la consonante que ha pasado
        double untilOpen = 0.0, sinceOpen = 0.0; // s
    };

    Phase phaseAt (double ahead) const
    {
        const auto time = age + ahead;
        const auto closes = startsClosed() ? 0.0 : approach;
        const auto length = isCoda ? speed * timing.closure : opensAt - closes; // una final no se abre: se queda en su último tramo
        Phase phase;
        phase.isBefore = time < closes;
        phase.isClosed = ! phase.isBefore && time < opensAt;
        phase.progress = (time - closes) / std::max (1.0e-6, length);
        phase.untilOpen = opensAt - time;
        phase.sinceOpen = time - opensAt;
        return phase;
    }

    double secondsLeft() const { return release - age; } // hasta la suelta
    double share() const { return amount; }
    bool isSoftened() const { return isSoft; }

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
        if (isNasal (consonant))
        {
            const auto share = std::max (closed, nasalVowelShare (time));
            blendMurmur (harmonics, count, f0, loudest, share, consonant == letterM ? labialMurmurDb : alveolarMurmurDb);
            return;
        }
        if (closed <= 0.0)
            return;
        if (consonant == letterV)
            blendVoicedFriction (harmonics, count, loudest, closed);
        else if (isVoicedStop (consonant))
            blendVoiceBar (harmonics, count, loudest, closed, juce::jlimit (0.0, 1.0, time / release));
        else if (const auto* own = resonatorOf (consonant))
            blendResonator (harmonics, count, f0, loudest, closed, *own, onset, scale);
    }

    double voiceGain (double ahead) const // de armónicos y soplo
    {
        const auto time = age + ahead;
        const auto entry = isFresh && ! isVoicelessStop (consonant) ? smoothstep (time / 0.012) : 1.0;
        const auto gain = entry * (1.0 - amount * (1.0 - voiceGate (time)));
        return isLinked ? mix (voiceBefore, gain, linkShare (time)) : gain;
    }

    double breathGain (double ahead) const // del soplo de la voz, además: el cierre lo tapa
    {
        const auto gain = Math::dbToGain (closedBreathDb() * closure (age + ahead));
        return isLinked ? mix (breathBefore, gain, linkShare (age + ahead)) : gain;
    }

    double pitchCents (double ahead) const // lo que baja la altura, en negativo
    {
        constexpr double sinking = 0.020, recovery = 0.035; // s [E]
        const auto time = age + ahead;
        const auto sinks = startsClosed() ? 1.0 : smoothstep (time / (approach + sinking));
        const auto recovers = isCoda ? 1.0 : 1.0 - smoothstep ((time - opensAt + 0.010) / recovery);
        return isActive() ? -amount * pitchDipCents (consonant) * std::min (sinks, recovers) : 0.0;
    }

    //==========================================================================
    // Ruido de la consonante

    // En v e y el aire sale a golpes, con cada pulso de la voz. cosine: el de la fase del primer armónico
    double noisePulse (double cosine) const
    {
        constexpr double depth = 0.7; // [E]
        return hasVoicedFriction (consonant) ? 1.0 + depth * cosine : 1.0;
    }

    // La fricción suena antes de la suelta; la explosión, desde ella. m, n, l y r no llevan ruido
    bool needsNoise() const
    {
        if (hasFriction (consonant))
            return true;
        const auto bursts = isVoicelessStop (consonant) || (isVoicedStop (consonant) && ! isSoft);
        return bursts && isReleased();
    }

    // Prepara los filtros una vez, con la vocal de ese momento. reference: RMS de la vocal. toFilter pasa 65 bandas (dB) a un FIR y
    // devuelve la raíz de su energía
    template <typename BandsToFilter>
    void buildNoise (const Formants& vowel, double scale, double reference, BandsToFilter&& toFilter)
    {
        if (noiseBuilt)
            return;
        noiseBuilt = true;
        noiseLevel = noiseBreath = 0.0;
        constexpr double codaDb = -6.0; // al final de la sílaba queda menos aire [E]
        reference *= isCoda ? Math::dbToGain (codaDb) : 1.0;
        const auto gainFor = [this, reference] (double db, double filterRms) { return amount * reference * Math::dbToGain (db) / std::max (filterRms, 1.0e-9); };
        const auto aspirate = [&] (double db) { noiseBreath = gainFor (db, toFilter (true, [&vowel, scale] (double hz) { return aspirationDb (hz, vowel, scale); })); };
        const auto alveolarBurst = [scale] (double hz) { return alveolarBurstDb (hz, scale); };
        switch (consonant)
        {
            case letterS:
                noiseLevel = gainFor (-15.0, toFilter (false, [scale] (double hz) { return fricationDb (hz, 6000.0 * scale); }));
                break;
            case letterF:
                noiseLevel = gainFor (-26.0, toFilter (false, labiodentalDb)); // 10 dB bajo la s
                break;
            case letterV:
                noiseLevel = gainFor (-45.0, toFilter (false, labiodentalDb));
                break;
            case letterZ: // 5 dB bajo la s en 121 cantadas; hablando, de 11 a 21
                noiseLevel = gainFor (-22.0, toFilter (false, [scale] (double hz) { return dentalDb (hz, scale); }));
                break;
            case letterJ: // 5 dB bajo la s en 100 cantadas; hablando, de 11 a 17. Aquí, 9: por encima de 4 kHz ya las iguala
                noiseLevel = gainFor (-24.0, toFilter (false, [&vowel, scale] (double hz)
                {
                    return velarFricationDb (hz, vowel, scale);
                }));
                break;
            case letterY: // un roce, bajo la voz [E]
                noiseLevel = gainFor (-30.0, toFilter (false, [scale] (double hz) { return fricationDb (hz, 3300.0 * scale); }));
                break;
            case letterG:
                noiseLevel = gainFor (-19.0 + burstBoost, toFilter (false, [&vowel] (double hz) { return velarBurstDb (hz, vowel); }));
                break;
            case letterB:
                noiseLevel = gainFor (-22.0 + burstBoost, toFilter (false, labialBurstDb));
                break;
            case letterD:
                noiseLevel = gainFor (-18.0 + burstBoost, toFilter (false, alveolarBurst));
                break;
            case letterT:
                aspirate (-24.0 + burstBoost);
                noiseLevel = gainFor (-10.0 + burstBoost, toFilter (false, alveolarBurst));
                break;
            case letterK:
                aspirate (-22.0 + burstBoost);
                noiseLevel = gainFor (-10.0 + burstBoost, toFilter (false, [&vowel] (double hz) { return velarBurstDb (hz, vowel); }));
                break;
            case letterCh: // la fricción ocupa el sitio de la aspiración
                noiseBreath = gainFor (-18.0, toFilter (true, [scale] (double hz) { return fricationDb (hz, 3300.0 * scale); }));
                noiseLevel = gainFor (-16.0 + burstBoost, toFilter (false, alveolarBurst));
                break;
            default: // p
                aspirate (-26.0 + burstBoost);
                noiseLevel = gainFor (-13.0 + burstBoost, toFilter (false, labialBurstDb));
                break;
        }
    }

    bool isNoiseBuilt() const { return noiseBuilt; }

    // Una muestra: burst y breath son el mismo ruido blanco por los dos filtros
    double noiseSample (double burst, double breath, double ahead) const
    {
        const auto time = age + ahead;
        if (hasFriction (consonant))
            return burst * noiseLevel * smoothstep ((time - 0.5 * approach) / 0.040) * smoothstep ((release + 0.006 - time) / 0.022);
        const auto since = time - release;
        if (since < 0.0)
            return 0.0;
        const auto voiceDelay = timing.voiceDelay;
        const auto aspiration = breath * noiseBreath * smoothstep (since / 0.004) * smoothstep ((voiceDelay + 0.012 - since) / 0.012);
        return aspiration + burst * noiseLevel * std::min (1.0, since / 0.0004) * Math::expP (-since / 0.004);
    }

private:
    static constexpr double noiseTail = 0.05;    // s: la caída de la explosión puede pasar del final de los formantes
    static constexpr double burstBoost = 2.92;   // dB [E]
    static constexpr double hurriedReach = 0.75; // con prisa, la boca se queda a tres cuartos del camino [E]
    static constexpr double softClosure = 0.28;  // lo que cierran b, d y g entre vocales [E]

    //==========================================================================
    static double codaApproach (int consonant) { return hasFriction (consonant) ? 0.030 : 0.060; } // s

    static double codaHold (int consonant) // s: del cierre a la explosión, o lo que dura la fricción o la r. Las demás se apagan con la nota
    {
        if (isVoicelessStop (consonant) || isVoicedStop (consonant))
            return 0.055;
        if (hasFriction (consonant))
            return 0.070;
        if (isRolled (consonant))
            return consonant == letterR ? 0.110 : 0.045;
        return std::numeric_limits<double>::max();
    }

    double closedBreathDb() const
    {
        if (isVoicedStop (consonant))
            return -40.0;
        return resonatorOf (consonant) != nullptr ? -6.0 : -18.0;
    }

    bool startsClosed() const { return isFresh || isLinked; }
    static double linkShare (double time) { return smoothstep (time / 0.012); }

    double closure (double time) const // 0: vocal; 1: cerrada
    {
        const auto opening = isVoicedStop (consonant) ? 0.004 : 0.008;
        const auto closes = startsClosed() ? 1.0 : smoothstep ((time - 0.5 * approach) / closing);
        const auto opens = isCoda ? 1.0 : smoothstep ((opensAt - time) / opening + 0.5);
        return amount * (isSoft ? softClosure : 1.0) * std::min (closes, opens);
    }

    double nasalVowelShare (double time) const // el velo se abre antes de cerrar la boca y se cierra después: tiñe la vocal
    {
        constexpr double depth = 0.12, velumClosing = 0.040; // [E]; s
        const auto before = startsClosed() ? 1.0 : smoothstep (time / approach);
        const auto after = isCoda ? 1.0 : 1.0 - smoothstep ((time - opensAt) / velumClosing);
        return amount * depth * std::min (before, after);
    }

    Formants formantsAt (double time, const Formants& vowel, const Formants& onset) const
    {
        const auto into = startsClosed() ? 1.0 : smoothstep (time / approach);
        Formants result {};
        for (size_t n = 0; n < result.size(); ++n)
        {
            const auto progress = isCoda ? 0.0 : juce::jlimit (0.0, 1.0, (time - opensAt - 0.4 * timing.voiceDelay) / (timing.move[n] * speed));
            double sine, cosine;
            Math::sinCos<false> (0.5 * progress, sine, cosine);
            result[n] = mix (vowel[n], onset[n], amount * reach * std::min (into, 0.5 + 0.5 * cosine));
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

    // Murmullo nasal, igual para todas las vocales. El hueco del espectro es la boca cerrada: más corta detrás de la lengua, más agudo
    using MurmurPoints = double[10][2]; // Hz, dB
    static double murmurAt (const MurmurPoints& points, double hz)
    {
        for (size_t n = 1; n < std::size (points); ++n)
            if (hz < points[n][0])
                return mix (points[n - 1][1], points[n][1], (hz - points[n - 1][0]) / (points[n][0] - points[n - 1][0]));
        return points[std::size (points) - 1][1];
    }

    static double labialMurmurDb (double hz) // m
    {
        static constexpr MurmurPoints points { { 0, 1 }, { 330, 1 }, { 520, -15 }, { 800, -30 }, { 1000, -36 }, { 1250, -31 }, { 2200, -36 }, { 3000, -44 }, { 4500, -60 }, { 6000, -80 } };
        return murmurAt (points, hz);
    }

    static double alveolarMurmurDb (double hz) // n [E]
    {
        static constexpr MurmurPoints points { { 0, 1 }, { 330, 1 }, { 520, -16 }, { 800, -29 }, { 1100, -31 }, { 1700, -43 }, { 2200, -35 }, { 3000, -44 }, { 4500, -58 }, { 6000, -80 } };
        return murmurAt (points, hz);
    }

    static void blend (double& harmonic, double loudest, double db, double share) // en dB, hacia db bajo el mayor armónico
    {
        const auto own = Math::logP (loudest + 1.0e-9) + nepersPerDb * db;
        harmonic = Math::expP (mix (Math::logP (harmonic + 1.0e-9), own, share));
    }

    static void blendMurmur (std::array<double, kHarm>& harmonics, int count, double f0, double loudest, double closed, double (*murmurDb) (double))
    {
        for (int index = 0; index < count; ++index)
            blend (harmonics[(size_t) index], loudest, murmurDb ((index + 1) * f0), closed);
    }

    static void blendVoicedFriction (std::array<double, kHarm>& harmonics, int count, double loudest, double closed) // v: la voz sigue, apagada
    {
        constexpr double firstDb = -3.0, slope = -12.5; // ajustado a la media de 573 cantadas
        for (int index = 0; index < count; ++index)
            blend (harmonics[(size_t) index], loudest, firstDb + slope * octaves (index + 1.0), closed);
    }

    // b, d: la voz que se oye a través de las mejillas y el cuello; se apaga según se llena la boca. progress: 0..1 del cierre
    static void blendVoiceBar (std::array<double, kHarm>& harmonics, int count, double loudest, double closed, double progress)
    {
        constexpr double firstDb = -12.0, slope = -12.5, fallDb = -5.0; // el primer armónico, dB por octava y lo que cae
        for (int index = 0; index < count; ++index)
            blend (harmonics[(size_t) index], loudest, firstDb + fallDb * progress + slope * octaves (index + 1.0), closed);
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
    double voiceGate (double time) const // lo que la consonante deja pasar de la voz
    {
        if (isVoicelessStop (consonant))
            return stopGate (time);
        if (isVoicelessFricative (consonant))
            return fricativeGate (time);
        return isRolled (consonant) ? trillGate (time) : 1.0;
    }

    double stopGate (double time) const // p, t, k, ch: silencio hasta la voz
    {
        if (time >= opensAt && ! isCoda)
            return smoothstep ((time - opensAt - timing.voiceDelay + 0.003) / 0.014);
        return startsClosed() ? 0.0 : 1.0 - smoothstep ((time - 0.6 * approach) / 0.012);
    }

    double fricativeGate (double time) const // s, f, z, j: la voz calla mientras dura
    {
        const auto before = startsClosed() ? 0.0 : 1.0 - smoothstep ((time - 0.5 * approach) / 0.022);
        const auto after = isCoda || time < opensAt - 0.02 ? 0.0 : smoothstep ((time - opensAt + 0.006) / 0.020);
        return std::max (before, after);
    }

    double trillGate (double time) const // r: contactos de la lengua, tres en la fuerte (a unos 26 por segundo) y uno en la suave
    {
        constexpr double halfContact = 0.0145, depth = 0.7;
        const auto contacts = consonant == letterR ? 3 : 1;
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

    static double velarBurstDb (double hz, const Formants& vowel) // k: compacta, junto al F2 de la vocal
    {
        constexpr double width = 0.5; // octavas
        return std::max (-30.0, -6.0 * square (octaves (std::max (hz, 100.0) / std::max (1.15 * vowel[1], 1100.0)) / width));
    }

    static double alveolarBurstDb (double hz, double scale) // d, t, ch: ancha, con el centro hacia 4 kHz
    {
        constexpr double width = 1.3; // octavas
        return -6.0 * square (octaves (std::max (hz, 100.0) / (4000.0 * scale)) / width);
    }

    static double fricationDb (double hz, double centre) // s con la punta de la lengua
    {
        constexpr double width = 0.6; // octavas
        const auto distance = octaves (hz / centre);
        const auto peak = -6.0 * square (distance / width);
        if (distance <= 0.0)
            return std::max (peak, -34.0);
        return std::max (peak, -9.0 * distance - (distance > 0.05 ? 3.0 : 0.0));
    }

    static double labiodentalDb (double hz) // f: débil y casi plana, sin pico [E]
    {
        return -12.0 * std::max (0.0, octaves (1200.0 / std::max (hz, 100.0))) - 6.0 * std::max (0.0, octaves (hz / 8000.0));
    }

    // z: sin el pico de la s, sube hacia los agudos. Densidad media de «zapato» y «zeta» (una voz de Castilla) respecto a
    // 8-15,5 kHz: -4 dB en 4,5-8 kHz, -7 en 2,5-4,5 y unos -10 por debajo
    static double dentalDb (double hz, double scale)
    {
        constexpr double slopeDb = 5.5, floorDb = -10.0; // dB por octava
        const auto below = std::max (0.0, octaves (10500.0 * scale / std::max (hz, 100.0)));
        return std::max (floorDb, -slopeDb * below);
    }

    static double velarFricationDb (double hz, const Formants& vowel, double scale) // j: junto al F2 de la vocal, con un segundo pico [E]
    {
        constexpr double width = 0.55, secondDb = -9.0; // octavas y dB
        const auto front = -6.0 * square (octaves (std::max (hz, 100.0) / std::max (1.1 * vowel[1], 1200.0)) / width);
        const auto back = secondDb - 6.0 * square (octaves (std::max (hz, 100.0) / (3600.0 * scale)) / width);
        return std::max ({ -32.0, front, back });
    }

    static double aspirationDb (double hz, const Formants& vowel, double scale) // ruido con los formantes de la vocal
    {
        const auto peak = [hz] (double centre, double width) { return -10.0 / Math::logP (10.0) * Math::logP (1.0 + square ((hz - centre) / width)); };
        return std::max ({ peak (vowel[1], 200.0), peak (vowel[2], 300.0) - 5.0, peak (4000.0 * scale, 700.0) - 9.0 });
    }

    //==========================================================================
    int consonant = none;
    Timing timing {};
    bool isFresh = true, isCoda = false, noiseBuilt = false;
    bool isLinked = false;                       // empieza cerrada, desde otra consonante
    double age = 0.0, release = 0.0, approach = 0.0, end = 0.0; // s
    double opensAt = 0.0;                        // s: la suelta, o cuando una final se abre en la vocal siguiente
    double closing = 0.012;                      // s que tarda en cerrarse
    double voiceBefore = 1.0, breathBefore = 1.0; // ganancias de la consonante anterior
    double speed = 1.0, amount = 1.0;
    double reach = 1.0;                          // parte del camino que hacen los formantes
    bool isSoft = false;                         // b, d o g entre vocales
    double noiseLevel = 0.0, noiseBreath = 0.0;
};
} // namespace Ddsp::Speech
