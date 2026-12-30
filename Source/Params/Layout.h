// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

static int midiNoteFromText (const juce::String& text)
{
    const auto t = text.trim().toUpperCase();
    if (t.isEmpty())
        return 60;
    if (juce::CharacterFunctions::isDigit (t[0]))
        return juce::jlimit (0, 127, t.getIntValue());
    static const int pcs[] = { 9, 11, 0, 2, 4, 5, 7 }; // A B C D E F G
    if (t[0] < 'A' || t[0] > 'G')
        return 60;
    auto pc = pcs[t[0] - 'A'];
    int i = 1;
    if (i < t.length() && t[i] == '#') { ++pc; ++i; }
    else if (i < t.length() && t[i] == 'B' && t.length() > 2) { --pc; ++i; }
    return juce::jlimit (0, 127, (t.substring (i).getIntValue() + 1) * 12 + pc);
}

// Output Gain (outputGain, en dB): rango de -30 a +24 dB y conversión a ganancia lineal (sin silencio: -30 dB es ×0,032)
//. gainDbFromLinear: el valor lineal 0..1 del "gain" anterior a la 1.1.0, en dB con el mismo nivel, dentro del rango
// (un gain 0 antiguo, silencio, queda en -30 dB)
static constexpr float gainDbMin = -30.0f, gainDbMax = 24.0f;
static inline float gainLinearFromDb (float db) noexcept { return std::pow (10.0f, db / 20.0f); }
static inline float gainDbFromLinear (float g) noexcept
{
    return g <= 0.0f ? gainDbMin : std::min (gainDbMax, std::max (gainDbMin, 20.0f * std::log10 (g)));
}

// Nivel fijo de cada motor (dB, por índice de "engine"), aplicado a su salida antes de los efectos: que el preset típico de
// cada motor necesite un Output Gain cerca de 0 dB. Es la escala de salida del motor, no del aparato: lo fiel (el balance
// interno de voces y canales, la saturación) va antes y no cambia. Medido 2026-11-20 (Factory.h, comentario de
// factoryPresets): mediana del gain que necesitaban sus presets de fábrica para -23 LUFS, redondeada a 1 dB y fija, más 5 dB
// comunes a todos (el objetivo del banco es -18 LUFS: así sus presets quedan centrados en 0 dB). Antes de esos 5 dB:
// KoniSynth 0 (referencia); Theremin -7 (la mediana era -10,5: suena algo más alto a propósito, su carácter); MT-32 +2
// (mediana de sus 128 programas +2,2, con las ROM del autor); GUS 0 (mediana de sus programas +0,5, pero un acorde a
// velocidad 127 ya llega a 0 dBFS) y FM-1 0 (depende del firmware del usuario: de -13,8 a +11 dB entre 30 firmwares)
static constexpr float engineTrimDb[22] = { 5, -2, -5, 1, -2, -4, 4, 8, -4, 5, -6, -4, 1, -4, 7, 5, 5, 4, 4, -4, 0, -3 };
// Bass Station (21), medido 2026-12-30: mediana de sus 55 presets (40 de fábrica y 15 propios), -2,9 dB para -18 LUFS
// Alisa (20), medido 2026-12-30: mediana de 12 sonidos corrientes de los dos modelos, -18,0 LUFS sin corregir
// Aelita (19), medido 2026-12-30: mediana de las 15 cartas de sonido de su manual, -3,8 dB para -18 LUFS
// Minimoog (17), medido 2026-12-19: mediana de sus 45 presets de fábrica +3,5 dB para -18 LUFS (ya con los 5 dB comunes) -> 4
static inline float engineTrimFor (int engine) noexcept { return engine >= 0 && engine < (int) std::size (engineTrimDb) ? engineTrimDb[engine] : 0.0f; }

// Pasos del secuenciador (stepNote/stepOn/stepTie 1..32). Hasta la 1.1.0 eran 16 (seqSteps 1-16); seqLength (1-32) los
// sustituye. Lo usan el diseño de parámetros, Params, el motor (Midi/StepSequencer.h) y el diálogo (UI/SequencerPanel.h)
static constexpr int seqMaxSteps = 32;

// Compensación de nivel (1.1.0): ganancia en dB que lleva cada capa a la altura de Osc 1 con su Level al 100 % (antes, con el mismo
// Level, Math Model sonaba de 0,4 a 13,7 dB por debajo y dos tablas incluidas de 3,8 a 7,6 dB). Medida con KoniBench (scratchpad
// layer_calib.py): Init, filtro apagado, C3 / C4 / C5 a velocidad 100, frente al seno de Osc 1. Excitaciones sostenidas (Bow,
// E-Bow, Reed, Flute, Brass) por RMS de 0,3 a 1,3 s; percusivas por pico. Tablas: RMS medio de 5 posiciones; solo Harmonic y
// Formant Sweep, cuyo nivel bajo viene de su espectro: Basic Shapes, PWM y Sync son las formas clásicas a pico 1, como Osc 1.
// Va aquí (no en Engines/SynthData.h) porque la usan la voz y la migración de
// PresetManager. Los presets y estados anteriores dividen su Level por esta ganancia (formato 17): suenan igual
namespace LayerMakeup
{
inline float stringDb (int excite)  // índice de stringExcite (0 = None)
{
    static constexpr float db[] { 0.0f, 3.5f, 2.2f, 3.8f, 3.3f, 3.8f, 0.4f, 8.9f, 9.6f, 13.7f, 3.9f, 5.2f, 3.4f };
    return excite >= 0 && excite < (int) std::size (db) ? db[excite] : 0.0f;
}
inline float tableDb (int table)    // índice de wtTable / osc2WtTable / osc3WtTable (0 = None, 6 = Glottal, 7 = User File)
{
    // Glottal (LF), +5,4 dB: RMS medio en potencia de 5 posiciones (-13,2 / -10,7 / -7,9 / -4,8 / -0,8 dB frente al seno de
    // Osc 1 en C3; scratchpad glottal_meas.py, 2026-12-20). Ninguna versión anterior tenía la tabla: sin migración de Level
    static constexpr float db[] { 0.0f, 0.0f, 0.0f, 3.8f, 0.0f, 7.6f, 5.4f, 0.0f };
    return table >= 0 && table < (int) std::size (db) ? db[table] : 0.0f;
}
inline float gain (float db) { return std::pow (10.0f, db / 20.0f); }
} // namespace LayerMakeup

// Rango original de РАССТРОЙКА del Polivoks (manual p. 6, "не менее ±25 %"): 1200·log2(1,25) = +386,3 cents y
// 1200·log2(0,75) = -498,0 cents. Lo usan el motor (límite), el panel (recorrido de la perilla) y la migración de presets
namespace PolivoksRange
{
constexpr float detuneMin = -4.980f, detuneMax = 3.863f; // semitonos
// Recorridos del aparato calculados con el esquema de servicio (ruskeys.net, hojas polcxem*, User/Polivoks/HARDWARE.md §10);
// el cálculo, en Engines/Polivoks.h. Valores nominales: C7 del LFO y los 5 µF de las envolventes son electrolíticos К50-6
// ЧАСТОТА (hoja 15): T = 2·R·C7·ln(1,3), R = R15 6,8 kΩ + R107 0..100 kΩ, C7 10 µF: 28,03 .. 1,784 Hz
constexpr float lfoRateMin = 1.784f, lfoRateMax = 28.03f;              // Hz
// ГЛИССАНДО (hojas 16 y 6): τ = (R24 1 kΩ + R48 0..4,7 MΩ) · C4 0,22 µF
constexpr float glideMax = 1.034f;                                     // s
// Envolventes (hojas 3, 13 y 14), τ = (R serie + reóstato 0..1,0 MΩ) · 5 µF; R serie 200 Ω salvo la caída del filtro (4,3 kΩ)
constexpr float attackMin = 0.0010f, ampDecayMin = 0.0010f, releaseMin = 0.0010f, timeMax = 5.001f;
constexpr float filterDecayMin = 0.0215f, filterDecayMax = 5.022f;     // s
}

// Minimoog Model D: leyes de los mandos del panel, del manual de servicio (SM, esquemas fig. 9-2/9-3/9-7/9-11, tabla 7-3 de
// piezas del panel; cálculo en User/Minimoog/RESEARCH.md §11-12). Los parámetros guardan la posición del dial (0-10, -5..+5)
// como el panel; el motor (Engines/Minimoog.h) y el texto del parámetro convierten con estas funciones
namespace MinimoogLaw
{
// Potenciómetro logarítmico ("audio"): sin tabla del fabricante; curva A de catálogo, 10 % de la resistencia a mitad de giro:
// (b^x - 1)/(b - 1) con b = 81 da 1/(9 + 1) = 0,1 en x = 0,5 [E]
inline double audioTaper (double x) { x = std::clamp (x, 0.0, 1.0); return (std::pow (81.0, x) - 1.0) / 80.0; }
// ATTACK y DECAY: 1 MΩ audio + 100 Ω (R7 / R42; R809 / R829 en 1970) sobre 10 µF (C5 / C2; C803 / C806): τ = 1,0 ms .. 10,0 s
inline double contourTau (double dial) { return (100.0 + 1.0e6 * audioTaper (dial / 10.0)) * 10.0e-6; }
// El ataque carga hacia +9,3 V y conmuta al decay en 5 V: llega al pico en τ·ln(9,3 / 4,3) = 0,7714·τ
constexpr double attackTarget = 9.3 / 5.0;
inline double attackTime (double dial) { return contourTau (dial) * std::log (9.3 / 4.3); }
// GLIDE: 5 MΩ (curva n.º 1, sin tabla: se toma la audio [E]) + R61 330 Ω sobre C6 1 µF (C102 en 1970): τ = 0,33 ms .. 5,0 s
inline double glideTau (double dial) { return (330.0 + 5.0e6 * audioTaper (dial / 10.0)) * 1.0e-6; }
// CUTOFF: 1 oct por división; -1,1 -> 440 Hz (calibración SM §5.13): f = 440·2^(dial + 1,1); 0 -> 943 Hz
inline double cutoffHz (double dialOct) { return 440.0 * std::exp2 (dialOct + 1.1); }
// TUNE: recorrido completo de 4 a 6 semitonos (SM §5.17) -> ±2,5 st. FREQUENCY de Osc 2 y 3: de 14 a 17 st -> ±7,75 st
// (el panel rotula -7..+7); con OSC. 3 CONTROL apagado, el de Osc 3 recorre ±3 oct (SM §2.3): x 36 / 7,75
constexpr float tuneRange = 2.5f, freqRange = 7.75f, osc3FreeRange = 36.0f;
}

// Prefijos de los controladores del modo Function del DX7 (motor FM): rueda (CC 1), foot (CC 4), breath (CC 2), aftertouch
static constexpr const char* fmCtlIds[4] = { "fmWheel", "fmFoot", "fmBreath", "fmAt" };

static APVTS::ParameterLayout createLayout()
{
    using namespace juce;

    auto skewed = [] (float lo, float hi, float centre)
    {
        NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    };

    auto seconds = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return v < 0.01f ? String (v * 1000.0f, 1) + " ms" : v < 1.0f ? String (roundToInt (v * 1000.0f)) + " ms" : String (v, 2) + " s"; }), true);
    auto percent = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return String (roundToInt (v * 100.0f)) + " %"; }));
    auto hertz = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return String (v, 2) + " Hz"; }));
    auto millis = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return String (roundToInt (v)) + " ms"; }));
    auto freq = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return v >= 1000.0f ? String (v / 1000.0f, 2) + " kHz" : String (roundToInt (v)) + " Hz"; }));
    auto decibels = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return String (v, 1) + " dB"; }));

    // On/off que en realidad elige entre dos modos: el texto de cada valor (la UI los dibuja como palanca con esos nombres;
    // el valor guardado sigue siendo 0 / 1, presets y automatización intactos). Texto a valor: primero las dos etiquetas; el
    // respaldo numérico solo con un número sin más ("1 dB" empieza por 1 y es la etiqueta de apagado de OPL Deep Tremolo)
    auto twoModes = [] (const String& off, const String& on)
    {
        return AudioParameterBoolAttributes().withStringFromValueFunction ([off, on] (bool v, int) { return v ? on : off; })
                                             .withValueFromStringFunction ([off, on] (const String& text)
        {
            const auto t = text.trim();
            if (t.equalsIgnoreCase (on)) return true;
            if (t.equalsIgnoreCase (off)) return false;
            return t.containsOnly ("0123456789.") && t.getFloatValue() >= 0.5f;
        });
    };
    APVTS::ParameterLayout l;
    // Output Gain en dB, 0 dB por defecto (unidad), como el volumen de salida de otros instrumentos y los faders de una DAW;
    // de -30 a +24 dB (sin silencio). Sustituye a "gain" (lineal 0..1, 0,5 = -6 dB por defecto): ID nuevo para que las
    // automatizaciones y los MIDI Learn guardados con el normalizado antiguo no cambien de significado (un 1,0 = 0 dB habría
    // pasado a ser el tope); quedan sin efecto. Los presets de usuario (formato 11) y los estados guardados (sin outputGain)
    // se convierten al cargar con el mismo nivel, descontando el nivel fijo del motor (engineTrimDb)
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "outputGain", 1 }, "Gain", NormalisableRange<float> (gainDbMin, gainDbMax, 0.1f), 0.0f,
        AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; })
            .withValueFromStringFunction ([] (const String& text)
                { return text.containsIgnoreCase ("inf") ? gainDbMin : jlimit (gainDbMin, gainDbMax, text.retainCharacters ("+-.0123456789").getFloatValue()); })));
    // Suma a mono al final de la cadena (comprobar la compatibilidad mono de la mezcla)
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "monoOut", 1 }, "Mono Output", false));
    // Graves en mono (OUTPUT, antes de Mono y del limitador): paso alto Linkwitz-Riley de 4.º orden en el lado (L - R) / 2.
    // Por debajo de la frecuencia el sonido queda en el centro; por encima, el estéreo no cambia de nivel. Apagado por defecto
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "monoBass", 1 }, "Mono Bass", false));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "monoBassFreq", 1 }, "Mono Bass Freq", skewed (40.0f, 300.0f, 120.0f), 120.0f, freq));
    // Mute de las fuentes del Synth (pestañas Osc 1 / Wavetable / Sample / String): apagados por defecto, los presets no cambian
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "osc1Mute", 1 },   "Osc1 Mute", false));
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "wtMute", 1 },     "Wavetable Mute", false));
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "sampleMute", 1 }, "Sample Mute", false));
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "stringMute", 1 }, "String Mute", false));
    // N64 (libultra + microcódigo de audio): fuente, tasas, VADPCM, envolvente de libultra (tiempos en ms, volúmenes 0-127),
    // canal (volumen, paneo 0-127), efecto de libultra y su envío (fxMix 0-127)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "n64Source", 1 }, "N64 Source", StringArray { "Square", "Saw", "Sine", "Strings", "Choir", "Bass", "User Sample" }, 3));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "n64SourceRate", 1 }, "N64 Sample Rate", StringArray { "8 kHz", "11 kHz", "16 kHz", "22 kHz", "32 kHz" }, 3));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "n64OutputRate", 1 }, "N64 Output Rate", StringArray { "22.05 kHz", "32 kHz", "44.1 kHz" }, 1));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "n64Adpcm", 1 }, "N64 VADPCM", true));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "n64Dac", 1 }, "N64 DAC", StringArray { "Hold", "Smooth" }, 0)); // como snesDac
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "n64Attack", 1 },  "N64 Attack Time", NormalisableRange<float> (0.0f, 5000.0f, 0.0f, 0.3f), 5.0f, millis));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "n64Decay", 1 },   "N64 Decay Time", NormalisableRange<float> (0.0f, 5000.0f, 0.0f, 0.3f), 0.0f, millis));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "n64Release", 1 }, "N64 Release Time", NormalisableRange<float> (0.0f, 5000.0f, 0.0f, 0.3f), 200.0f, millis));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "n64AttackVolume", 1 }, "N64 Attack Volume", 0, 127, 127));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "n64DecayVolume", 1 },  "N64 Decay Volume", 0, 127, 127));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "n64Volume", 1 }, "N64 Volume", 0, 127, 100));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "n64Pan", 1 },    "N64 Pan", 0, 127, 64));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "n64Spread", 1 }, "N64 Spread", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "n64Fx", 1 },     "N64 Effect", StringArray { "None", "Small Room", "Big Room", "Echo", "Chorus", "Flange" }, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "n64FxMix", 1 },  "N64 Effect Mix", 0, 127, 40));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "n64Velocity", 1 }, "N64 Velocity", true));
    // Salidas reales de las consolas estéreo (verificadas: Wikipedia "Sega Genesis", Pan Docs, fullsnes): la mono es L+R
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mdOutput", 1 },   "MD Output", StringArray { "Stereo (headphones / Model 2 AV)", "Mono (Model 1 AV, RF)" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "snesOutput", 1 }, "SNES Output", StringArray { "Stereo (AV)", "Mono (RF)" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chipOutput", 1 }, "GB Output", StringArray { "Headphones (stereo)", "Speaker (mono)" }, 0));

    // Motor de sonido (excluyentes). Sustituye a thereminOn: estados (setStateInformation) y presets de usuario
    // (PresetManager::targetValues) antiguos se migran
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "engine", 1 }, "Engine", StringArray { "KoniSynth", "Theremin", "Casio VL-1", "Stylophone", "Omnichord", "Drum Machine", "Yamaha DX7 (FM 6-Op)", "8-Bit/DPCM", "Polivoks", "ANS", "Mega Drive", "SNES", "N64", "OPL (AdLib / Sound Blaster)", "Roland MT-32", "Gravis UltraSound", "M-VAVE FM-1", "Minimoog Model D", "DDSP Neural Network", "Aelita", "Alisa", "Bass Station Rack" }, 0));

    // Oscilador + envolvente. Drift: deriva 1/f por voz, común y de Osc 2 (modelo y cifras: Synth.h, comentario de updateDrift)
    // Tri-Saw (triángulo/sierra del Minimoog) y después las mezclas Saw+Pulse, Saw+Tri, Tri+Pulse, Saw+Tri+Pulse (Prophet-5) y
    // Formas (formato 13, en su orden lógico y el mismo en osciladores y LFO): Sine, Triangle, Saw Up, Saw Down, Square,
    // Tri-Saw (Minimoog), mezclas del Prophet 5, Saw+Pulse 1:1 (Juno-106). Saw Down = la sierra invertida (waveSign,
    // Dsp/OscillatorCore.h). Desde el formato 12, los índices desde Square suben uno (PresetManager::sawDownFromFormat12).
    // Saw+Pulse (Juno) añadidas al final de wave, osc2Wave, osc3Wave y modWave en la 1.0.0-alpha: los presets guardan el
    // índice y no cambian; las automatizaciones grabadas sí (JUCE normaliza como índice / (n - 1)). Super Saw (JP-8000, 1996)
    // al final de wave, osc2Wave y osc3Wave en la 1.1.x: es también su sitio cronológico (Minimoog, Prophet 5, Juno-106,
    // JP-8000); modWave no la lleva (siete sierras no sirven de modulador). Mismo efecto en las automatizaciones (10 -> 11 pasos)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "wave", 1 }, "Wave", StringArray { "Sine", "Triangle", "Saw Up", "Saw Down", "Square", "Tri-Saw (Minimoog)", "Saw+Pulse (Prophet 5)", "Saw+Tri (Prophet 5)", "Tri+Pulse (Prophet 5)", "Saw+Tri+Pulse (Prophet 5)", "Saw+Pulse 1:1 (Juno-106)", "Super Saw (JP-8000)" }, 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "attack", 1 },  "Attack",  skewed (0.0002f, 5.0f, 0.2f), 0.01f, seconds));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "decay", 1 },   "Decay",   skewed (0.0002f, 20.0f, 0.2f), 0.1f,  seconds));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "sustain", 1 }, "Sustain", NormalisableRange<float> (0.0f, 1.0f), 0.8f, percent));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "release", 1 }, "Release", skewed (0.0002f, 20.0f, 0.4f), 0.3f,  seconds));
    // Curva de las envolventes del Synth (amplitud y filtro): Linear = la de siempre (presets sin cambios); Analog RC = CEM3310
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "envCurve", 1 }, "Env Curve", StringArray { "Linear", "Analog RC" }, 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "drift", 1 },   "Drift",   NormalisableRange<float> (0.0f, 1.0f), 0.2f, percent));

    // Sustractivo: PW/PWM (ondas cuadradas de Osc 1 y Osc 2; PWM desde el LFO), Osc 2, sub-oscilador, ruido y mezclador
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "osc1Level", 1 },   "Osc1 Level",  NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pulseWidth", 1 },  "Pulse Width", NormalisableRange<float> (0.05f, 0.95f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pwmDepth", 1 },    "PWM Depth",   NormalisableRange<float> (0.0f, 0.45f), 0.0f, percent));
    // Las formas en el orden de wave. Hasta el formato de preset 7, Wavetable y Sample eran las dos últimas opciones (10, 11);
    // desde el 8 (1.0.1) son fuentes propias con su nivel (osc2WtLevel, osc2SampleLevel): PresetManager::splitOscFamilies migra
    // presets y proyectos. Quitarlas del final no mueve las demás; las automatizaciones grabadas sí (11 -> 9 pasos)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "osc2Wave", 1 },    "Osc2 Wave",   StringArray { "Sine", "Triangle", "Saw Up", "Saw Down", "Square", "Tri-Saw (Minimoog)", "Saw+Pulse (Prophet 5)", "Saw+Tri (Prophet 5)", "Tri+Pulse (Prophet 5)", "Saw+Tri+Pulse (Prophet 5)", "Saw+Pulse 1:1 (Juno-106)", "Super Saw (JP-8000)" }, 2));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "osc2Octave", 1 },  "Osc2 Octave", -2, 2, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "osc2Semi", 1 },    "Osc2 Semi",   -12, 12, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "osc2Fine", 1 },    "Osc2 Fine",   NormalisableRange<float> (-50.0f, 50.0f), 0.0f,
                                                   parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " ct"; }))));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "osc2Level", 1 },   "Osc2 Level",  NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "osc2Sync", 1 },    "Osc2 Sync", false));
    // Nivel de Osc 3: conserva el ID del antiguo Sub (subLevel) para no tocar presets, proyectos ni perfiles MIDI
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "subLevel", 1 },    "Osc3 Level",  NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    // Octava de Osc 3, como la de Osc 2 pero con -1 por defecto (el sub de siempre). Sustituye a subOctave ("-1 oct" / "-2 oct")
    // en la 1.0.1: PresetManager::osc3FromSub migra presets (formato 7) y proyectos
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "osc3Octave", 1 },  "Osc3 Octave", -2, 2, -1));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "noiseLevel", 1 },  "Noise Level", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    // LFSR: ruido digital de 15 bits de los chips de 8 bits (NES 2A03, nesdev.org/wiki/APU_Noise): realimentación bit0 XOR bit1
    // (modo largo, 32767 pasos) o bit0 XOR bit6 (modo corto, 93 pasos: tonal). Reloj ligado a la nota (diseño propio:
    // largo = f·8; corto = f·93, para que el tono del modo corto sea la nota tocada). Crackle (1.0.1, al final): chasquidos
    // aleatorios (diseño propio; Engines/Synth.h, nextNoise)
    // Brown, Blue, Violet, Grey y Velvet (1.1.0): al final (los índices guardados no cambian; una automatización ya grabada del
    // color se desplaza: índice / (n - 1))
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "noiseColor", 1 },  "Noise Color", StringArray { "White", "Pink", "LFSR", "LFSR Short", "Crackle", "Brown", "Blue", "Violet", "Grey", "Velvet" }, 0));

    // Fuente Sample (mezclador del motor Synth). El fichero no es un parámetro: va en el estado (propiedad samplePath)
    auto noteName = AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int)
        { return MidiMessage::getMidiNoteName (v, true, true, 4); })
        .withValueFromStringFunction ([] (const String& t) { return midiNoteFromText (t); });
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "sampleLevel", 1 }, "Sample Level", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "sampleRoot", 1 },  "Sample Root", 0, 127, 60, noteName));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "sampleStart", 1 }, "Sample Start", NormalisableRange<float> (0.0f, 0.99f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "sampleLoop", 1 },  "Sample Loop", false));
    // Modo LA (síntesis "Linear Arithmetic" del Roland MT-32/D-50: transitorio PCM corto + parciales sintetizados en el sostenido):
    // Length > 0 corta el sample a ese tiempo con un fundido de 10 ms; 0 = sample completo
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "sampleLength", 1 }, "Sample Length", skewed (0.0f, 2000.0f, 150.0f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v < 0.5f ? String ("Full") : String (roundToInt (v)) + " ms"; }))));

    // Oscilador de wavetable (mezclador del motor Synth): tabla incluida o fichero del usuario (ruta en el estado, wtPath)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "wtLevel", 1 },    "Wavetable Level", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    // Tablas (wtTable, osc2WtTable, osc3WtTable): None (1.1.0, delante, por decisión del autor) = sin tabla, la capa calla; por
    // defecto. Los presets (formato 12) y los estados anteriores (sin la marca noneFirst) suben un índice
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "wtTable", 1 },    "Wavetable",
        StringArray { "None", "Basic Shapes", "PWM Sweep", "Harmonic Sweep", "Sync Sweep", "Formant Sweep", "Glottal (LF)", "User File" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "wtPosition", 1 }, "Wavetable Position", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    // Aliento de la tabla Glottal (LF) (wtBreath, osc2WtBreath, osc3WtBreath): ruido blanco modulado por el flujo glotal de la
    // tabla (WavetableData::flowAt), como la breathiness del KlattGrid de Praat. Con otras tablas no hace nada. 0 por defecto
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "wtBreath", 1 },   "Wavetable Breath", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));

    // Cuerda pulsada (Karplus-Strong extendido) en el mezclador del motor Synth: clave, guitarra, arpa
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "stringLevel", 1 },  "String Level", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "stringDecay", 1 },  "String Decay", skewed (0.1f, 20.0f, 2.0f), 3.0f, seconds));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "stringBright", 1 }, "String Brightness", NormalisableRange<float> (0.0f, 1.0f), 0.6f, percent));
    // Pastilla magnética (posición desde el puente; 0 = sin pastilla) y pérdida de agudos en el lazo (0 = la de siempre)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "stringPickup", 1 }, "String Pickup", NormalisableRange<float> (0.0f, 0.5f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v < 0.005f ? String ("Off") : String (roundToInt (v * 100.0f)) + " %"; }))));
    // Modelo de Math Models: las dos primeras de la 1.0; Bow, Hammer, E-Bow, Modal, Reed, Flute, Brass, Banded, Shaker y Mallet al final (1.0.2).
    // Ampliar la lista cambia el significado de una automatización ya grabada de Pick en el DAW (índice / (n - 1)); aceptado por
    // el autor. Presets y estados guardan el índice. None (1.1.0, delante, por decisión del autor): capa apagada, por defecto;
    // los presets (formato 12) y los estados anteriores (sin la marca noneFirst) suben un índice
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "stringExcite", 1 }, "String Excite",
                                                   StringArray { "None", "Noise Burst", "Pick", "Bow", "Hammer", "E-Bow", "Modal", "Reed",
                                                                 "Flute", "Brass", "Banded", "Shaker", "Mallet" }, 0));
    // Un mando por modelo (no uno compartido que cambie de significado): presión del arco, dureza del fieltro, fuerza del electroimán
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "stringBowPressure", 1 }, "String Bow Pressure", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "stringHammerFelt", 1 }, "String Hammer Felt", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "stringEbowDrive", 1 }, "String E-Bow Drive", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    // Puente de sitar (0 = sin contacto) y armónico tocando un nodo (Off o el nodo 1/n)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "stringBuzz", 1 }, "String Buzz", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "stringHarmonic", 1 }, "String Harmonic", StringArray { "Off", "2", "3", "4", "5" }, 0));
    // Rigidez (inarmonicidad B de 1e-5 a 1e-3; 0 = cuerda ideal) y modulación de tensión (0 = lineal) de las cuerdas
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "stringStiff", 1 },  "String Stiffness", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "stringTension", 1 }, "String Tension Modulation", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "stringDamping", 1 }, "String Damping", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "stringPick", 1 },   "String Pick Position", NormalisableRange<float> (0.02f, 0.5f), 0.13f, percent));
    // Viento de Math Models (sus perillas solo se ven con su modelo), normalizados a 0-1: Reed Embouchure = ζ de 0,15 a 0,45 (0,25 por defecto, 1/3);
    // Noise; Flute Jet = Jet Delay de STK 0,08 + 0,48·x (0,32); Lip Tension en la nota (4^0) y Slide Length x1
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "reedEmbouchure", 1 }, "Reed Embouchure", NormalisableRange<float> (0.0f, 1.0f), 1.0f / 3.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "reedNoise", 1 },     "Reed Noise", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "fluteJet", 1 },      "Flute Jet", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "fluteNoise", 1 },    "Flute Noise", NormalisableRange<float> (0.0f, 1.0f), 0.375f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "brassLip", 1 },      "Brass Lip", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "brassSlide", 1 },    "Brass Slide", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    // Banded: preset de STK BandedWG (Tuned Bar por defecto, la barra de vibráfono) y golpe o arco (la presión es Press).
    // Shaker: instrumento de STK Shakers; Objects = piezas x1/4 a x4, Shake = decaimiento del sistema (STK, 0,5 = el suyo),
    // Tone = resonancias x4^(x - 0,5)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "bandedShape", 1 },   "Banded Shape",
                                                   StringArray { "Uniform Bar", "Tuned Bar", "Glass Harmonica", "Tibetan Bowl" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "bandedExcite", 1 },  "Banded Excite", StringArray { "Strike", "Bow" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "shakerType", 1 },    "Shaker Type",
                                                   StringArray { "Maraca", "Cabasa", "Sekere", "Tambourine", "Sleigh Bells", "Bamboo Chimes" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "shakerObjects", 1 }, "Shaker Objects", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "shakerShake", 1 },   "Shaker Shake", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    // Mallet: tiempo de contacto de 10 ms a 0,3 ms, masa de 0,01 a 10 (0,1 por defecto, 1/3) y disipación μ de 0 a 1,5 (0,3)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "malletHardness", 1 }, "Mallet Hardness", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "malletMass", 1 },    "Mallet Mass", NormalisableRange<float> (0.0f, 1.0f), 1.0f / 3.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "malletDamp", 1 },    "Mallet Damp", NormalisableRange<float> (0.0f, 1.0f), 0.2f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "shakerTone", 1 },    "Shaker Tone", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));

    // Entrada de audio (micro/línea): ganancia, monitor (a la cadena de efectos) y vocoder de canales
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "inputGain", 1 },    "Input Gain", NormalisableRange<float> (-12.0f, 36.0f), 0.0f, decibels));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "inputMonitor", 1 }, "Input Monitor", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    // Monitor en estéreo: L a L y R a R (procesar una mezcla o un instrumento estéreo). Mono por defecto: la media de los
    // canales, como siempre (un micro en un solo canal de una entrada estéreo suena en los dos lados). Vocoder, Polivoks y la
    // llave del compresor siguen usando la media
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "inputStereo", 1 },  "Input Stereo", false, twoModes ("Mono", "Stereo")));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "vocoderOn", 1 },    "Vocoder On", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "vocoderBank", 1 },  "Vocoder Bank", StringArray { "VP-330 10", "16 Band", "32 Band" }, 1));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "vocoderMix", 1 },   "Vocoder Mix", NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "vocoderAttack", 1 }, "Vocoder Attack", skewed (0.5f, 50.0f, 5.0f), 5.0f, millis));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "vocoderRelease", 1 }, "Vocoder Release", skewed (5.0f, 500.0f, 50.0f), 50.0f, millis));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "vocoderFormant", 1 }, "Vocoder Formant", NormalisableRange<float> (-12.0f, 12.0f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " st"; }))));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "vocoderSibilance", 1 }, "Vocoder Sibilance", NormalisableRange<float> (0.0f, 1.0f), 0.3f, percent));

    // Unísono: N osciladores por voz, desafinados ±Detune cents y abiertos en estéreo ±Spread
    auto cents = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return String (v, 1) + " ct"; }));
    l.add (std::make_unique<AudioParameterInt>   (ParameterID { "unisonVoices", 1 }, "Unison Voices", 1, 7, 1));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "unisonDetune", 1 }, "Unison Detune", NormalisableRange<float> (0.0f, 50.0f), 12.0f, cents));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "unisonSpread", 1 }, "Unison Spread", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    // Unison Humanize: cada copia del unísono (Osc 1, 2 y 3) con su deriva lenta y su vibrato, como las voces de un coro o los
    // músicos de una sección (Synth.h, stepHumanize). A 100 %: 14 cents de desviación típica y ±10 cents a 5-7 Hz. 0 = copias
    // fijas, como hasta la 1.2.1 (sin cambios en presets ni estados)
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "unisonHumanize", 1 }, "Unison Humanize", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    // Super Saw (forma "Super Saw (JP-8000)" de Osc 1, Osc 2 y Osc 3): Detune y Mix del JP-8000, 0..1 como sus 128 pasos /
    // 127 (Szabo 2010, tabla 2). Valores por defecto: el centro del recorrido (elección propia: no hay patch Init publicado)
    for (const auto* o : { "", "osc2", "osc3" })
    {
        const auto id = String (o).isEmpty() ? String ("superSaw") : String (o) + "SuperSaw";
        const auto n = String (o).isEmpty() ? String ("Super Saw") : String (o).replace ("osc", "Osc") + " Super Saw";
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "Detune", 1 }, n + " Detune", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "Mix", 1 }, n + " Mix", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    }
    // Paneo por voz (Synth): cada nota recibe una posición en ±Voice Pan al empezar: alterna L/R, sigue al teclado
    // (C2 izquierda .. C6 derecha) o al azar. Ley equal-power con ganancia 1 en el centro; 0 = todas al centro (como antes)
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "voicePan", 1 }, "Voice Pan", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "voicePanMode", 1 }, "Voice Pan Mode", StringArray { "Alternate", "Keyboard", "Random" }, 0));

    // Media: soporte de grabación al final de la cadena (ver struct Media)
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "mediaOn", 1 },    "Media On", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mediaType", 1 },  "Media Type", StringArray { "Cassette", "Vinyl", "Reel 38", "Reel 19", "Reel 9.5", "Underwater" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "mediaAge", 1 },   "Media Age",   NormalisableRange<float> (0.0f, 1.0f), 0.3f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "mediaNoise", 1 }, "Media Noise", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "mediaWow", 1 },   "Media Wow",   NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "mediaDrive", 1 }, "Media Drive", NormalisableRange<float> (0.0f, 1.0f), 0.3f, percent));

    // Chorus / ensemble (ver struct Chorus para el origen de cada cifra)
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "chorusOn", 1 },    "Chorus On", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chorusMode", 1 },  "Chorus Mode", StringArray { "Chorus I", "Chorus II", "Chorus I+II", "Ensemble" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "chorusMix", 1 },   "Chorus Mix",   NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "chorusDepth", 1 }, "Chorus Depth", NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));

    // Filtro ladder. Env: ±5 octavas a ±100 %; Key: seguimiento de teclado (100 % = 1 oct/oct, referencia C4)
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "filterOn", 1 },     "Filter On", true));
    // LP 18 y LP 6 del ladder (formato 14), en su orden: las pendientes de mayor a menor (PresetManager::ladderPolesFromFormat13)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "filterMode", 1 },   "Filter Mode", StringArray { "LP 24", "LP 18", "LP 12", "LP 6", "BP 12", "HP 12",
        "SVF LP", "SVF BP", "SVF HP", "SVF Notch", "MS-20 LP", "MS-20 HP", "Comb +", "Comb -", "Dual BP", "Dual LP" }, 0)); // ladder + Dsp/Filters.h
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "filterSpread", 1 }, "Filter Spread", NormalisableRange<float> (0.0f, 4.0f), 1.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 2) + " oct"; }))));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "cutoff", 1 },       "Cutoff",    skewed (20.0f, 20000.0f, 1000.0f), 20000.0f, freq));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "resonance", 1 },    "Resonance", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "filterDrive", 1 },  "Filter Drive", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "filterEnv", 1 },    "Filter Env",   NormalisableRange<float> (-1.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "filterAttack", 1 }, "Filter Attack", skewed (0.0002f, 5.0f, 0.2f), 0.005f, seconds));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "filterDecay", 1 },  "Filter Decay",  skewed (0.0002f, 20.0f, 0.4f), 0.3f, seconds));
    // Compensación de la caída de graves del ladder con resonancia: entrada × (1 + c·k); 50 % = la de siempre (1 + 0,5·k)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "filterBassComp", 1 }, "Filter Bass Comp", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "filterKey", 1 },    "Filter Key",    NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    // Envolvente de filtro ADSR completa (antes AD: sustain 0, release = decay) y velocity -> cantidad de envolvente
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "filterSustain", 1 }, "Filter Sustain", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "filterRelease", 1 }, "Filter Release", skewed (0.0002f, 20.0f, 0.4f), 0.3f, seconds));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "velToFilter", 1 },   "Vel To Filter",  NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));

    // Theremin: sustituye a las voces del teclado. Pitch/Volume los escribe el pad XY (automatizables, fuera de los presets)
    auto octaves = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return String (v, 1) + " oct"; }));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "thereminRange", 1 },  "Theremin Range", NormalisableRange<float> (1.0f, 5.0f), 3.0f, octaves));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "thereminGlide", 1 },  "Theremin Glide", skewed (1.0f, 1000.0f, 100.0f), 60.0f, millis));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "thereminTone", 1 },   "Theremin Tone",  NormalisableRange<float> (0.0f, 1.0f), 0.25f, percent));
    // Modelo físico: Field = d0 (más alto = campo más lineal), Lock = rango de enganche de Adler, Zero = distancia de batido cero
    auto centimetres = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return String (v, 1) + " cm"; }));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "thereminModel", 1 }, "Theremin Model", StringArray { "Physical", "Ideal" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "thereminField", 1 }, "Theremin Field", NormalisableRange<float> (2.0f, 40.0f), 10.0f, centimetres));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "thereminLock", 1 },  "Theremin Lock",  NormalisableRange<float> (0.0f, 60.0f), 12.0f, hertz));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "thereminZero", 1 },  "Theremin Zero",  NormalisableRange<float> (20.0f, 90.0f), 60.0f, centimetres));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "thereminPitch", 1 },  "Theremin Pitch", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "thereminVolume", 1 }, "Theremin Volume", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    // Pad X/Y de los demás motores (UI/XyPad.h): altura continua y nivel (0 = callado, como la mano lejos de la antena en el Theremin). Interpretación: fuera de los presets
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "padX", 1 }, "Pad Pitch", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "padY", 1 }, "Pad Level", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    const StringArray padOctaves { "C-1", "C0", "C1", "C2", "C3", "C4", "C5", "C6", "C7", "C8", "C9" }; // PadHand::Range
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "padLow", 1 }, "Pad Lowest Note", padOctaves, 2));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "padHigh", 1 }, "Pad Highest Note", padOctaves, 8));

    // Casio VL-1: sustituye a las voces (monofónico). Dígitos 0..9 como el código ADSR de 8 cifras del VL-1
    // (sonido, A, D, SL, ST, R, V, T). Tempo -9..9 del VL-1: tick = 192·(15 - T) ciclos de 200 kHz (Engines/VL1.h)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "vl1Sound", 1 },  "VL-1 Sound",
        StringArray { "Piano", "Fantasy", "Violin", "Flute", "Guitar 1", "Guitar 2", "Horn", "Electro 1", "Electro 2", "Electro 3" }, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "vl1Octave", 1 }, "VL-1 Octave", -1, 1, 0));
    struct Digit { const char* id; const char* name; int def; }; // valores por defecto: Piano 00453200
    for (const auto& d : { Digit { "vl1Attack", "VL-1 Attack", 0 }, Digit { "vl1Decay", "VL-1 Decay", 4 },
                           Digit { "vl1SustainLevel", "VL-1 Sustain Level", 5 }, Digit { "vl1SustainTime", "VL-1 Sustain Time", 3 },
                           Digit { "vl1Release", "VL-1 Release", 2 }, Digit { "vl1Vibrato", "VL-1 Vibrato", 0 },
                           Digit { "vl1Tremolo", "VL-1 Tremolo", 0 } })
        l.add (std::make_unique<AudioParameterInt> (ParameterID { d.id, 1 }, d.name, 0, 9, d.def));
    {
        // Ranuras del banco de usuario (Engines/UserRhythms.h) tras los 10 de fábrica (VL1::patterns, en este orden)
        StringArray rhythms { "Off", "March", "Waltz", "4 Beat", "Swing", "Rock 1", "Rock 2", "Bossanova", "Samba", "Rhumba", "Beguine" };
        for (int i = 1; i <= UserRhythms::numSlots; ++i) rhythms.add ("User " + String (i));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "vl1Rhythm", 1 }, "VL-1 Rhythm", rhythms, 0));
    }
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "vl1Tempo", 1 },   "VL-1 Tempo", -9, 9, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "vl1Balance", 1 }, "VL-1 Balance", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    // Poly: opción de KoniSynth (el VL-1 es monofónico), apagada por defecto: hasta VL1::maxVoices voces iguales
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "vl1Poly", 1 },    "VL-1 Poly", false, twoModes ("Mono", "Poly")));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "vl1Voices", 1 },  "VL-1 Voices", 2, 16, 8)); // con Poly
    // Ritmos de los motores emulados (VL-1, Omnichord, Drum Machine): encendido, siguen el tempo y la posición del host mientras
    // reproduce; apagado, su propio reloj (su perilla Tempo), como el aparato aunque haya host
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "rhythmSync", 1 }, "Rhythm Sync", true));
    // Con Sync y el host parado, el ritmo suena igualmente, al tempo del host
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "rhythmFree", 1 }, "Rhythm Free Run", false));

    // Stylophone: sustituye a las voces (monofónico). Modelos: el de 1968 (registro = rango de 20 teclas de cada versión:
    // Standard, Bass, Treble) y el Gen X-2 (experimental)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "styloModel", 1 },   "Stylophone Model", StringArray { "1968", "S-1", "Gen X-2 (experimental)" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "styloRegister", 1 }, "Stylophone Register", StringArray { "Standard (A2-E4)", "Bass (A1-E3)", "Treble (A3-E5)" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "styloRange", 1 },   "Stylophone Range", StringArray { "Original (20 keys)", "Full keyboard" }, 0));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "styloVibrato", 1 }, "Stylophone Vibrato", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "styloVibDepth", 1 }, "Stylophone Vibrato Depth", NormalisableRange<float> (0.0f, 100.0f), 30.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " ct"; }))));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "styloTuning", 1 },  "Stylophone Tuning", StringArray { "Vintage", "Equal" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "styloOutput", 1 },  "Stylophone Output", StringArray { "Speaker", "Line" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "styloClick", 1 },   "Stylophone Click", NormalisableRange<float> (0.0f, 1.0f), 0.3f, percent));
    // Gen X-2 (2025, experimental): mandos del manual oficial; rangos estimados (el manual no da cifras)
    auto decaySeconds = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return v < 0.0005f ? String ("Off (sustain)") : v < 1.0f ? String (roundToInt (v * 1000.0f)) + " ms" : String (v, 2) + " s"; }), true);
    auto genxSemis = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " st"; }));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "genxPwm", 1 },     "Gen X-2 PWM", false));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "genxSub1", 1 },    "Gen X-2 Sub -1", false));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "genxSub2", 1 },    "Gen X-2 Sub -2", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "genxAttack", 1 },  "Gen X-2 Attack", skewed (0.001f, 2.0f, 0.1f), 0.001f, seconds));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "genxDecay", 1 },   "Gen X-2 Decay", skewed (0.0f, 4.0f, 0.5f), 0.0f, decaySeconds));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "genxPitch", 1 },   "Gen X-2 Env Pitch", NormalisableRange<float> (0.0f, 24.0f), 0.0f, genxSemis));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "genxLfoWave", 1 }, "Gen X-2 LFO Wave", StringArray { "Triangle", "Square" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "genxLfoRate", 1 }, "Gen X-2 LFO Rate", skewed (0.1f, 30.0f, 4.0f), 5.0f, hertz));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "genxLfoDepth", 1 }, "Gen X-2 LFO Depth", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "genxCutoff", 1 },  "Gen X-2 Cutoff", skewed (30.0f, 12000.0f, 1200.0f), 12000.0f, hertz));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "genxRes", 1 },     "Gen X-2 Resonance", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "genxDelay", 1 },   "Gen X-2 Delay On", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "genxTime", 1 },    "Gen X-2 Delay Time", skewed (40.0f, 400.0f, 150.0f), 200.0f, millis));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "genxRepeats", 1 }, "Gen X-2 Delay Repeats", NormalisableRange<float> (0.0f, 0.9f), 0.4f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "genxLevel", 1 },   "Gen X-2 Delay Level", NormalisableRange<float> (0.0f, 1.0f), 0.4f, percent));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "genxStrip", 1 },   "Gen X-2 Strip", StringArray { "Filter", "Osc", "LFO" }, 1));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "genxOctave", 1 },  "Gen X-2 Octave", -1, 1, 0));
    // Posición del dedo en la tira de expresión (-1 izquierda .. +1 derecha, 0 = centro / sin tocar): parámetro para poder
    // asignarle un CC (MIDI Learn) o automatizarla; el pad la escribe como gesto y la devuelve al centro al soltar
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "genxStripPos", 1 }, "Gen X-2 Strip Position", NormalisableRange<float> (-1.0f, 1.0f), 0.0f, percent)); // -100 .. +100 %

    // Omnichord: por debajo de Split, botones de acorde; desde Split, las 13 zonas del arpa
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "omniSustain", 1 },    "Omnichord Sustain", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "omniHarpLevel", 1 },  "Omnichord Harp", NormalisableRange<float> (0.0f, 1.0f), 0.8f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "omniChordLevel", 1 }, "Omnichord Chord", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "omniBassLevel", 1 },  "Omnichord Bass", NormalisableRange<float> (0.0f, 1.0f), 0.6f, percent));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "omniHarpOctave", 1 }, "Omnichord Harp Octave", -2, 1, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "omniSplit", 1 },      "Omnichord Split", 36, 84, 60, noteName));
    // Modelo, por año (el OM-300, digital, irá detrás). OM-27: 1981 (esquema firmado "11-AUG-1981"; Circuit Bending Wiki).
    // OM-84: 1984 (Circuit Bending Wiki; códigos de fecha 8425 y 8429 en los chips de una placa, foto de studiorepair.com).
    // OM-27: 27 botones (9 columnas, Eb..B) sin combinaciones documentadas; OM-84: 36 botones y 84 acordes
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "omniModel", 1 },      "Omnichord Model", StringArray { "OM-27 (1981)", "OM-84 (1984)" }, 1));
    // Mandos del aparato (User/Omnichord/CIRCUIT.md): VOICE 1 del OM-84 (anillo del mando concéntrico SonicStrings; 0 % por
    // defecto: los presets suenan con VOICE 2, la de siempre), AUTO BASS (OM-27 "AUTO-BASS CHORD", OM-84 "CHORD ONLY / AUTO
    // BASS"), MEMORY y SYNCHRO START del OM-27 (también actúan en el OM-84: extra)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "omniVoice1Level", 1 }, "Omnichord Voice 1", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "omniAutoBass", 1 },    "Omnichord Auto Bass", true));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "omniMemory", 1 },      "Omnichord Memory", false));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "omniSynchroStart", 1 }, "Omnichord Synchro Start", false));
    {
        StringArray rhythms { "Off" };
        for (const auto& r : omnichordPatterns()) rhythms.add (r.name);
        for (int i = 1; i <= UserRhythms::numSlots; ++i) rhythms.add ("User " + String (i)); // banco de usuario, al final
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "omniRhythm", 1 }, "Omnichord Rhythm", rhythms, 0));
        // Segundo ritmo a la vez (1.2.1): el OM-27 suma dos botones de ritmo ("You can also press any 2 rhythms
        // simultaneously", Owner's Guide; combinación OR en el AY-5-1315). En el OM-84, extra: su manual no lo menciona
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "omniRhythm2", 1 }, "Omnichord Rhythm 2", rhythms, 0));
    }
    auto bpm = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " BPM"; }));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "omniTempo", 1 },       "Omnichord Tempo", NormalisableRange<float> (60.0f, 240.0f, 1.0f), 100.0f, bpm));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "omniRhythmLevel", 1 }, "Omnichord Rhythm Level", NormalisableRange<float> (0.0f, 1.0f), 0.7f, percent));

    // Caja de ritmos: kit desde el teclado (mapa GM) y patrones.
    // drumKit: el selector de la 1.1.0 y anteriores (3 kits). Sigue registrado (los ID no se borran: un proyecto que lo trae
    // carga sin avisos), pero ya no tiene efecto ni control: solo se lee al cargar un estado o un preset sin drumModel, para
    // derivarlo (KoniSynth.cpp setStateInformation, PresetManager::targetValues). Su automatización grabada ya no elige kit
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "drumKit", 1 }, "Drum Kit (legacy)", StringArray { "Mini Pops 7 (1966)", "CR-78 (1978)", "TR-808 (1980)" }, 2));
    // drumModel (1.1.0): los kits por año; los índices 0-2 son los de drumKit. Es el único que elige kit (DrumMachine.h
    // kitFromModel). Insertarlo aquí y no al final no cambia la identidad de los demás en VST3, CLAP ni AU: JUCE los identifica
    // por el hash de su ID (JUCE_FORCE_USE_LEGACY_PARAM_IDS = 0). El TR-707 (2026-12-12) va en su orden, antes del 727 (índice
    // 5; el 727 pasa al 6): los presets se migran (PresetManager, formato 24) y los estados guardados (KoniSynth.cpp,
    // drumModel707); una automatización grabada del selector cambia de significado. La DMX (2026-12-29) entra igual, en
    // el índice 4: del TR-606 en adelante, uno más (formato 29 de los presets y atributo drumModelDmx de los estados).
    // El Simmons SDS-V (2026-12-30), en el índice 6: del TR-909 en adelante, uno más (formato 30 y atributo drumModelSdsv)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "drumModel", 1 }, "Drum Kit",
                                                   StringArray { "Korg Mini Pops 7 (1966)", "PAiA 3750 Drum Set (1977)",
                                                                 "Roland CR-78 (1978)", "Roland TR-808 (1980)",
                                                                 "Oberheim DMX (1981)", "Roland TR-606 (1981)",
                                                                 "Simmons SDS-V (1981)", "Roland TR-909 (1983)",
                                                                 "Roland TR-707 (1985)", "Roland TR-727 (1985)" },
                                                   3)); // DrumMachine.h kitFromModel
    {
        StringArray patterns { "Off" };
        for (const auto& r : rhythmLibrary()) patterns.add (r.name);
        // Ranuras del banco de usuario (ficheros MIDI, Engines/UserRhythms.h), al final: los índices de fábrica no cambian
        for (int i = 1; i <= UserRhythms::numSlots; ++i) patterns.add ("User " + String (i));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "drumPattern", 1 }, "Drum Pattern", patterns, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "drumPattern2", 1 }, "Drum Pattern 2", patterns, 0));
    }
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "drumTempo", 1 },  "Drum Tempo", NormalisableRange<float> (30.0f, 300.0f, 1.0f), 120.0f, bpm)); // 30-300: cubre el TR-606 (40-300), el TR-909 (37-290) y el TR-727 (38-250)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "drumSwing", 1 },  "Drum Swing", NormalisableRange<float> (0.0f, 0.5f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "drumTune", 1 },   "Drum Tune", NormalisableRange<float> (-12.0f, 12.0f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " st"; }))));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "drumDecay", 1 },  "Drum Decay", NormalisableRange<float> (-1.0f, 1.0f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return "x" + String (std::exp2 (2.0f * v), 2); })
                                       .withValueFromStringFunction ([] (const String& t) // "x2.00" -> log2(2)/2 = 0,5
                                           { const auto m = t.retainCharacters ("0123456789.").getFloatValue();
                                             return m > 0.0f ? jlimit (-1.0f, 1.0f, 0.5f * std::log2 (m)) : 0.0f; })));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "drumTone", 1 },   "Drum Tone", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "drumSnappy", 1 }, "Drum Snappy", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "drumAccent", 1 }, "Drum Accent", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    // Velocidad MIDI continua (apagado = como el aparato: nivel normal o acento)
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "drumVelocity", 1 }, "Drum Velocity", false));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "drumCh10", 1 }, "Drum Channel 10", false)); // solo el canal 10 (percusión GM)
    // TR-606: los seis mandos de nivel del panel, en su orden (ACCENT, BD, SD, L/H TOM, CY, O/C HIHAT; service notes, spec).
    // Posición del mando 0..1; la ley de cada potenciómetro (carga del mezclador) y la del acento están en DrumMachine.h
    // (Tr606). Centro = la posición de las especificaciones de salida
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d606Accent", 1 },   "TR-606 Accent", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d606BdLevel", 1 },  "TR-606 BD Level", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d606SdLevel", 1 },  "TR-606 SD Level", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d606TomLevel", 1 }, "TR-606 L/H Tom Level", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d606CyLevel", 1 },  "TR-606 CY Level", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d606HatLevel", 1 }, "TR-606 O/C Hi-Hat Level", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    // TR-606: secuenciador de su memoria (DrumMachine.h; User/Drum Machine/TR-606/HARDWARE.md, Panel y funcionamiento §4):
    // patrón que suena en PATTERN PLAY / WRITE y TRACK WRITE (el grupo I / II va en el valor; Off = parado), largo de la
    // cadena desde él (recortada a su bloque de 4 teclas) y pista de TRACK PLAY (manda sobre el patrón)
    {
        StringArray patterns { "Off" };
        for (const auto* group : { "I", "II" })
            for (int i = 1; i <= 16; ++i) patterns.add (String (group) + "-" + String (i));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d606Pattern", 1 }, "TR-606 Pattern", patterns, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d606Chain", 1 }, "TR-606 Chain", StringArray { "1", "2", "3", "4" }, 0));
        StringArray tracks { "Off" };
        for (int i = 1; i <= 8; ++i) tracks.add ("Track " + String (i));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d606Track", 1 }, "TR-606 Track", tracks, 0));
    }
    // TR-909: fila de mandos de instrumento de las voces analógicas, en el orden del panel (service notes; User/Drum
    // Machine/TR-909/HARDWARE.md §9.1). Giro 0..1; las leyes, en DrumMachine.h (Tr909). Centro por defecto
    {
        const auto knob909 = [&l, &percent] (ParameterID id, const char* name)
        { l.add (std::make_unique<AudioParameterFloat> (id, name, NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent)); };
        knob909 (ParameterID { "d909BdTune", 1 }, "TR-909 BD Tune");
        knob909 (ParameterID { "d909BdLevel", 1 }, "TR-909 BD Level");
        knob909 (ParameterID { "d909BdAttack", 1 }, "TR-909 BD Attack");
        knob909 (ParameterID { "d909BdDecay", 1 }, "TR-909 BD Decay");
        knob909 (ParameterID { "d909SdTune", 1 }, "TR-909 SD Tune");
        knob909 (ParameterID { "d909SdLevel", 1 }, "TR-909 SD Level");
        knob909 (ParameterID { "d909SdTone", 1 }, "TR-909 SD Tone");
        knob909 (ParameterID { "d909SdSnappy", 1 }, "TR-909 SD Snappy");
        knob909 (ParameterID { "d909LtTune", 1 }, "TR-909 LT Tune");
        knob909 (ParameterID { "d909LtLevel", 1 }, "TR-909 LT Level");
        knob909 (ParameterID { "d909LtDecay", 1 }, "TR-909 LT Decay");
        knob909 (ParameterID { "d909MtTune", 1 }, "TR-909 MT Tune");
        knob909 (ParameterID { "d909MtLevel", 1 }, "TR-909 MT Level");
        knob909 (ParameterID { "d909MtDecay", 1 }, "TR-909 MT Decay");
        knob909 (ParameterID { "d909HtTune", 1 }, "TR-909 HT Tune");
        knob909 (ParameterID { "d909HtLevel", 1 }, "TR-909 HT Level");
        knob909 (ParameterID { "d909HtDecay", 1 }, "TR-909 HT Decay");
        knob909 (ParameterID { "d909RsLevel", 1 }, "TR-909 Rim Shot Level");
        knob909 (ParameterID { "d909HcLevel", 1 }, "TR-909 Hand Clap Level");
        knob909 (ParameterID { "d909HhLevel", 1 }, "TR-909 Hi-Hat Level");
        knob909 (ParameterID { "d909ChDecay", 1 }, "TR-909 CH Decay");
        knob909 (ParameterID { "d909OhDecay", 1 }, "TR-909 OH Decay");
        knob909 (ParameterID { "d909CrLevel", 1 }, "TR-909 Crash Level");
        knob909 (ParameterID { "d909CrTune", 1 }, "TR-909 Crash Tune");
        knob909 (ParameterID { "d909RdLevel", 1 }, "TR-909 Ride Level");
        knob909 (ParameterID { "d909RdTune", 1 }, "TR-909 Ride Tune");
    }
    // TR-909: secuenciador de su memoria (DrumMachine.h; User/Drum Machine/TR-909/HARDWARE.md §3): patrón de PATTERN PLAY
    // (banco, grupo y tecla van en el valor: "I 1-5" = banco I, grupo 1, tecla 5; Off = parado) y pista de TRACK PLAY
    // (manda sobre el patrón)
    {
        StringArray patterns { "Off" };
        for (const auto* bank : { "I", "II" })
            for (int g = 1; g <= 3; ++g)
                for (int i = 1; i <= 16; ++i) patterns.add (String (bank) + " " + String (g) + "-" + String (i));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d909Pattern", 1 }, "TR-909 Pattern", patterns, 0));
        StringArray tracks { "Off" };
        for (const auto* bank : { "I", "II" })
            for (int i = 1; i <= 4; ++i) tracks.add (String (bank) + " Track " + String (i));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d909Track", 1 }, "TR-909 Track", tracks, 0));
    }
    // TR-727: deslizadores de nivel de sus diez canales, en el orden del panel (BG, HC, LC, HTB, LTB, AG, CS/MC, WHIS,
    // QUIJADA, CHIME; User/Drum Machine/TR-727/HARDWARE.md §9.1). Posición 0..1, ley lineal (potenciómetro B en la
    // realimentación); arriba del todo por defecto, como MAME (PORT_ADJUSTER(100))
    for (const auto& [id, name] : std::initializer_list<std::pair<const char*, const char*>> {
             { "d727BgLevel", "TR-727 Bongo Level" }, { "d727HcLevel", "TR-727 Hi Conga Level" }, { "d727LcLevel", "TR-727 Low Conga Level" },
             { "d727HtbLevel", "TR-727 Hi Timbale Level" }, { "d727LtbLevel", "TR-727 Low Timbale Level" }, { "d727AgLevel", "TR-727 Agogo Level" },
             { "d727CsMcLevel", "TR-727 Cabasa/Maracas Level" }, { "d727WhisLevel", "TR-727 Whistle Level" },
             { "d727QuijadaLevel", "TR-727 Quijada Level" }, { "d727ChimeLevel", "TR-727 Star Chime Level" } })
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
    // TR-727: DAC Hold (retención de cada muestra, como el aparato) o Smooth (interpolación lineal: más limpio que el original,
    // apagado por defecto: principio 1); teclas MIDI: mapa de fábrica "727" (60-74) o "Setting B" (las notas del TR-707)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d727Interp", 1 }, "TR-727 DAC", StringArray { "Hold", "Smooth" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d727NoteMap", 1 }, "TR-727 Keys", StringArray { "727 (60-74)", "Setting B (707)" }, 0));
    // TR-727: patrón de su memoria que suena en PATTERN PLAY y STEP WRITE (grupo A-D y tecla 1-16; Off = parado; User/Drum
    // Machine/TR-727/HARDWARE.md §9.1)
    {
        StringArray patterns { "Off" };
        for (const auto* group : { "A", "B", "C", "D" })
            for (int i = 1; i <= 16; ++i) patterns.add (String (group) + "-" + String (i));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d727Pattern", 1 }, "TR-727 Pattern", patterns, 0));
        // TR-727: pista que suena en TRACK PLAY (I-IV; Off = ninguna; OM p. 22-23)
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d727Track", 1 }, "TR-727 Track", StringArray { "Off", "I", "II", "III", "IV" }, 0));
    }
    // TR-707: lo mismo para su panel (User/Drum Machine/TR-707/RESEARCH.md §5): deslizadores BD, SD, LT, MT, HT, RIM/COW,
    // HCP/TAMB, HH, CRASH, RIDE (ley lineal, arriba por defecto), DAC, teclas MIDI (Setting A, el de fábrica: las notas GM de
    // batería; Setting B: 36-50 en el orden de las teclas; SN p. 13), patrón y pista de su memoria
    for (const auto& [id, name] : std::initializer_list<std::pair<const char*, const char*>> {
             { "d707BdLevel", "TR-707 Bass Drum Level" }, { "d707SdLevel", "TR-707 Snare Drum Level" }, { "d707LtLevel", "TR-707 Low Tom Level" },
             { "d707MtLevel", "TR-707 Mid Tom Level" }, { "d707HtLevel", "TR-707 Hi Tom Level" }, { "d707RimCowLevel", "TR-707 Rim Shot/Cowbell Level" },
             { "d707HcpTambLevel", "TR-707 Hand Clap/Tambourine Level" }, { "d707HhLevel", "TR-707 Hi-Hat Level" },
             { "d707CrashLevel", "TR-707 Crash Level" }, { "d707RideLevel", "TR-707 Ride Level" } })
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d707Interp", 1 }, "TR-707 DAC", StringArray { "Hold", "Smooth" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d707NoteMap", 1 }, "TR-707 Keys", StringArray { "Setting A (GM)", "Setting B (36-50)" }, 0));
    {
        StringArray patterns { "Off" };
        for (const auto* group : { "A", "B", "C", "D" })
            for (int i = 1; i <= 16; ++i) patterns.add (String (group) + "-" + String (i));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d707Pattern", 1 }, "TR-707 Pattern", patterns, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d707Track", 1 }, "TR-707 Track", StringArray { "Off", "I", "II", "III", "IV" }, 0));
    }
    // Oberheim DMX (User/Drum Machine/Oberheim DMX/HARDWARE.md): deslizadores de las ocho tarjetas y volumen general,
    // arriba por defecto como en los demás kits de ROM. Afinación de cada tarjeta (su trimmer T1, dentro de la caja), en el
    // centro. Salida de mezcla estéreo o mono, DAC Hold o Smooth (más limpio que el original, apagado) y mapa de teclas
    for (const auto& [id, name] : std::initializer_list<std::pair<const char*, const char*>> {
             { "dmxBassLevel", "DMX Bass Level" }, { "dmxSnareLevel", "DMX Snare Level" },
             { "dmxHihatLevel", "DMX Hi-Hat Level" }, { "dmxTom1Level", "DMX Toms 1-3 Level" },
             { "dmxTom2Level", "DMX Toms 4-6 Level" }, { "dmxPerc1Level", "DMX Perc 1 Level" },
             { "dmxPerc2Level", "DMX Perc 2 Level" }, { "dmxCymbalLevel", "DMX Cymbal Level" },
             { "dmxVolume", "DMX Volume" } })
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
                                                      NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
    for (const auto& [id, name] : std::initializer_list<std::pair<const char*, const char*>> {
             { "dmxBassTune", "DMX Bass Tune" }, { "dmxSnareTune", "DMX Snare Tune" },
             { "dmxHihatTune", "DMX Hi-Hat Tune" }, { "dmxTom1Tune", "DMX Toms 1-3 Tune" },
             { "dmxTom2Tune", "DMX Toms 4-6 Tune" }, { "dmxPerc1Tune", "DMX Perc 1 Tune" },
             { "dmxPerc2Tune", "DMX Perc 2 Tune" }, { "dmxCymbalTune", "DMX Cymbal Tune" } })
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
                                                      NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    // Su secuenciador: volumen del metrónomo y qué suena de su memoria (Engines/DmxMemory.h). Off = parado; la canción
    // manda sobre la secuencia
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "dmxMetronome", 1 }, "DMX Metronome",
                                                  NormalisableRange<float> (0.0f, 1.0f), 0.7f, percent));
    {
        const auto offAndNumbers = [] (int count)
        {
            StringArray options { "Off" };
            for (int i = 0; i < count; ++i)
                options.add (String (i).paddedLeft ('0', 2));
            return options;
        };
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "dmxSequence", 1 }, "DMX Sequence",
                                                       offAndNumbers (100), 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "dmxSong", 1 }, "DMX Song",
                                                       offAndNumbers (50), 0));
    }
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "dmxMix", 1 }, "DMX Mix Output",
                                                   StringArray { "Stereo", "Mono" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "dmxInterp", 1 }, "DMX DAC",
                                                   StringArray { "Hold", "Smooth" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "dmxNoteMap", 1 }, "DMX Keys",
                                                   StringArray { "GM drum map", "24 keys (36-59)" }, 0));
    // Simmons SDS-V (Params/SdsvParams.h): por cada módulo, la memoria elegida, los seis mandos de las memorias 2, 3 y 4,
    // y sus dos mandos del mezclador
    for (int module = 0; module < Sdsv::numModules; ++module)
    {
        const auto addKnob = [&l, &percent] (const String& id, const String& name, float start)
        {
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
                                                          NormalisableRange<float> (0.0f, 1.0f), start, percent));
        };
        const auto name = SdsvParams::shownModule (module);
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { SdsvParams::memoryId (module), 1 },
                                                       name + " Memory",
                                                       StringArray { "1 (factory)", "2", "3", "4" }, 0));
        for (int memory = SdsvParams::firstEditableMemory; memory < SdsvParams::numMemories; ++memory)
            for (int knob = 0; knob < SdsvParams::numKnobs; ++knob)
                addKnob (SdsvParams::knobId (module, memory, knob), SdsvParams::shownKnob (module, memory, knob),
                         SdsvParams::knobDefault (module, memory, knob));
        addKnob (SdsvParams::sensitivityId (module), name + " Sens", SdsvParams::defaultSensitivity);
        addKnob (SdsvParams::volumeId (module), name + " Vol", SdsvParams::defaultVolume);
    }
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { SdsvParams::outputId, 1 }, "SDS-V Output",
                                                   StringArray { "Mix", "Stereo" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { SdsvParams::pedalId, 1 }, "SDS-V Hi-Hat Pedal",
                                                   StringArray { "Closed", "Open" }, 0));
    // PAiA 3750: los trimmers internos de sustain (R7, R15, R23, R31, R39; giro hacia la flecha = más sustain) y el del ruido
    // del SNARE (R48), MANUAL-NOTES.md §2.3. Por defecto, la posición de la unidad del vídeo de referencia (Paia3750::Osc)
    for (const auto& [id, name, def] : std::initializer_list<std::tuple<const char*, const char*, float>> {
             { "paiaWbSustain", "PAiA Wood Block Sustain", 0.0f }, { "paiaClaveSustain", "PAiA Clave Sustain", 0.2176f },
             { "paiaTomSustain", "PAiA Tom Sustain", 0.886f }, { "paiaCongaSustain", "PAiA Conga Sustain", 0.6988f },
             { "paiaBassSustain", "PAiA Bass Sustain", 0.7662f }, { "paiaSnareNoise", "PAiA Snare Noise", 0.0f } })
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 1.0f), def, percent));
    // TR-808: mandos de sonido del panel (leyes en DrumMachine.h Tr808Panel). Centro = sonido de fábrica del motor
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808BdLevel", 1 }, "TR-808 BD Level", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808SdLevel", 1 }, "TR-808 SD Level", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808LtLevel", 1 }, "TR-808 Low Tom/Conga Level", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808MtLevel", 1 }, "TR-808 Mid Tom/Conga Level", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808HtLevel", 1 }, "TR-808 Hi Tom/Conga Level", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808RsLevel", 1 }, "TR-808 Rim Shot/Claves Level", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808CpLevel", 1 }, "TR-808 Hand Clap/Maracas Level", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808CbLevel", 1 }, "TR-808 Cow Bell Level", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808CyLevel", 1 }, "TR-808 Cymbal Level", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808OhLevel", 1 }, "TR-808 Open Hi-Hat Level", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808ChLevel", 1 }, "TR-808 Closed Hi-Hat Level", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808BdTone", 1 }, "TR-808 BD Tone", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808BdDecay", 1 }, "TR-808 BD Decay", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808SdTone", 1 }, "TR-808 SD Tone", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808SdSnappy", 1 }, "TR-808 SD Snappy", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808LtTune", 1 }, "TR-808 Low Tom/Conga Tuning", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808MtTune", 1 }, "TR-808 Mid Tom/Conga Tuning", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808HtTune", 1 }, "TR-808 Hi Tom/Conga Tuning", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808CyTone", 1 }, "TR-808 Cymbal Tone", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808CyDecay", 1 }, "TR-808 Cymbal Decay", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808OhDecay", 1 }, "TR-808 Open Hi-Hat Decay", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "d808Fine", 1 }, "TR-808 Fine Tempo", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    // Mini Pops 7 (User/Drum Machine/Mini Pops 7/HARDWARE.md): QUIJADA, GUIRO y TAMBOURINE = nivel de tres voces que suenan
    // con su patrón fijo (0 = calladas, el cursor a masa); BALANCE = fundido BD <-> HH + CY1 + CY2 (centro = los dos enteros)
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "drumQuijada", 1 }, "Drum Quijada", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "drumGuiro", 1 }, "Drum Guiro", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "drumTambourine", 1 }, "Drum Tambourine", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "drumBalance", 1 }, "Drum Balance", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    // CR-78 (User/Drum Machine/CR-78/HARDWARE.md): teclas de ritmo por fila (Cr78Rhythms; Off = CANCEL de la fila), RHYTHM
    // A/B, VARIATION (orden del mando, en sentido horario desde abajo), MEASURE, AUTO/MANUAL, FADE IN/OUT (orden de la palanca,
    // de arriba abajo) y METALLIC BEAT. TAMBOURINE, GUIRO y BALANCE: drumTambourine, drumGuiro, drumBalance (como el Mini Pops)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "cr78Row1", 1 }, "CR-78 Rhythm Row 1",
                                                   StringArray { "Off", "Rock-1", "Rock-2", "Rock-3", "Rock-4", "Disco-1", "Disco-2" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "cr78Row2", 1 }, "CR-78 Rhythm Row 2",
                                                   StringArray { "Off", "Waltz", "Shuffle", "Slow Rock", "Swing", "Fox Trot / Tango", "Boogie",
                                                                 "Enka", "Bossa Nova", "Samba", "Mambo / Cha Cha", "Beguine / Rhumba" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "cr78Ab", 1 }, "CR-78 Rhythm A/B", StringArray { "A", "B" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "cr78Variation", 1 }, "CR-78 Variation",
                                                   StringArray { "Off", "Rhythm A/B", "Break", "Fill In 1", "Fill In 2", "Fill In 3", "Fill In 4",
                                                                 "Fill In 5", "Fill In 6", "Fill In 7", "Rolling HB", "Rolling SD" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "cr78Measure", 1 }, "CR-78 Measure", StringArray { "2", "4", "8", "12", "16" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "cr78FillMode", 1 }, "CR-78 Auto/Manual", StringArray { "Auto", "Manual" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "cr78FadeIn", 1 }, "CR-78 Fade In", StringArray { "Long", "Short", "Off" }, 2));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "cr78FadeOut", 1 }, "CR-78 Fade Out", StringArray { "Long", "Short", "Off" }, 2));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "cr78Metallic", 1 }, "CR-78 Metallic Beat", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    // CR-78: CANCEL VOICE (4 teclas de enclavamiento, OM p. 3; SN PDF p. 9): callan un grupo en los ritmos preset, al instante
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "cr78CancelCyHh", 1 }, "CR-78 Cancel Cymbal/Hi-Hat", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "cr78CancelBd", 1 }, "CR-78 Cancel Bass Drum", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "cr78CancelSd", 1 }, "CR-78 Cancel Snare Drum", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "cr78CancelCbCl", 1 }, "CR-78 Cancel Cow Bell/Claves", false));
    // TR-808: secuenciador de la memoria (DrumMachine.h): BASIC RHYTHM (teclas 1-12 en PLAY), INTRO/FILL IN elegido (teclas
    // 13-16), BASIC-VARIATION, I/F-VARIATION y MEASURES / AUTO FILL IN, en el orden del panel
    {
        StringArray basic { "Off" };
        for (int i = 1; i <= 12; ++i) basic.add (String (i));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d808Basic", 1 }, "TR-808 Basic Rhythm", basic, 0));
    }
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d808IfPattern", 1 }, "TR-808 Intro/Fill In", StringArray { "13", "14", "15", "16" }, 0));
    {
        StringArray tracks { "Off" }; // RHYTHM TRACK PLAY: la pista que suena (manda sobre el BASIC RHYTHM)
        for (int i = 1; i <= 12; ++i) tracks.add ("Track " + String (i));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d808Track", 1 }, "TR-808 Rhythm Track", tracks, 0));
    }
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d808BasicVar", 1 }, "TR-808 Basic Variation", StringArray { "A", "AB", "B" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d808IfVar", 1 }, "TR-808 I/F Variation", StringArray { "A", "B" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d808Measures", 1 }, "TR-808 Auto Fill In", StringArray { "Manual", "2", "4", "8", "12", "16" }, 0));
    // TR-808: los 5 conmutadores de instrumento del panel. Opciones en el orden del panel (arriba: conga / claves / maracas;
    // abajo: tom / rim shot / palmada); por defecto, abajo
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d808LtSel", 1 }, "TR-808 Low Tom/Conga", StringArray { "Low Conga", "Low Tom" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d808MtSel", 1 }, "TR-808 Mid Tom/Conga", StringArray { "Mid Conga", "Mid Tom" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d808HtSel", 1 }, "TR-808 Hi Tom/Conga", StringArray { "Hi Conga", "Hi Tom" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d808RsSel", 1 }, "TR-808 Rim Shot/Claves", StringArray { "Claves", "Rim Shot" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "d808CpSel", 1 }, "TR-808 Hand Clap/Maracas", StringArray { "Maracas", "Hand Clap" }, 1));

    // Efectos nuevos: flanger de BBD, desplazador de frecuencia, Leslie y muelles
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "flangerOn", 1 },    "Flanger On", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "flangerRate", 1 },  "Flanger Rate", skewed (0.07f, 10.0f, 1.0f), 0.3f, hertz));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "flangerRange", 1 }, "Flanger Range", NormalisableRange<float> (0.0f, 1.0f), 0.6f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "flangerColor", 1 }, "Flanger Color", NormalisableRange<float> (0.0f, 0.95f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "flangerMatrix", 1 }, "Flanger Filter Matrix", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "flangerMix", 1 },   "Flanger Mix", NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "fshiftOn", 1 },     "Freq Shift On", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "fshiftHz", 1 },     "Freq Shift Amount",
        NormalisableRange<float> (-5000.0f, 5000.0f,
            [] (float, float, float x) { const auto u = 2.0f * x - 1.0f; return 5000.0f * u * std::abs (u); },          // cuadrática: fino cerca de 0
            [] (float, float, float v) { return 0.5f + 0.5f * std::copysign (std::sqrt (std::abs (v) / 5000.0f), v); }), 0.0f, hertz));
    // Up/Down: peso de cada banda lateral, (1 ± b) / 2 (Effects/FrequencyShifter.h): +1 = solo la de arriba, 0 = las dos al
    // 50 %, -1 = solo la de abajo. Se muestra el peso de la que domina ("Up 75 %" = b 0,5); solo cambia el texto
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "fshiftBalance", 1 }, "Freq Shift Up/Down", NormalisableRange<float> (-1.0f, 1.0f), 1.0f,
        AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int)
            {
                const auto pct = roundToInt (50.0f * (1.0f + std::abs (v)));
                return pct == 50 ? String ("Both") : String (v > 0.0f ? "Up " : "Down ") + String (pct) + " %";
            })
            .withValueFromStringFunction ([] (const String& text)
            {
                const auto t = text.trim().toLowerCase();
                if (t.startsWith ("both")) return 0.0f;
                const auto n = t.retainCharacters ("0123456789.-").getFloatValue();
                if (t.startsWith ("up"))   return jlimit (0.0f, 1.0f, n / 50.0f - 1.0f);
                if (t.startsWith ("down")) return jlimit (-1.0f, 0.0f, 1.0f - n / 50.0f);
                return jlimit (-1.0f, 1.0f, n); // número suelto: el valor del parámetro (-1..1)
            })));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "fshiftMix", 1 },    "Freq Shift Mix", NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "leslieOn", 1 },     "Leslie On", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "leslieSpeed", 1 },  "Leslie Speed", StringArray { "Stop", "Chorale", "Tremolo" }, 1));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "leslieDrive", 1 },  "Leslie Drive", NormalisableRange<float> (0.0f, 1.0f), 0.2f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "leslieMix", 1 },    "Leslie Mix", NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "springOn", 1 },     "Spring On", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "springDecay", 1 },  "Spring Decay", NormalisableRange<float> (1.2f, 4.0f), 3.0f, seconds));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "springMix", 1 },    "Spring Mix", NormalisableRange<float> (0.0f, 1.0f), 0.3f, percent));

    // Válvula (post-mezcla, 2x oversampling). Bias: asimetría -> armónicos pares
    // Crush: reducción de resolución (bits) y de frecuencia de muestreo (sample & hold), sin filtro antialias: carácter de
    // chips de 8 bits y samplers antiguos. Antes de la válvula
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "crushOn", 1 },   "Crush On", false));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "crushBits", 1 }, "Crush Bits", NormalisableRange<float> (1.0f, 16.0f, 1.0f), 8.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " bit"; }))));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "crushRate", 1 }, "Crush Rate", skewed (500.0f, 48000.0f, 8000.0f), 22050.0f, freq));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "crushMix", 1 },  "Crush Mix", NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
    // Drive: ganancia antes de cuantizar, compensada después. Las voces salen a ±0,2 (0,2 × velocity): sin ganancia, 4 bits
    // usarían 3 de los 16 niveles; con +12 dB (×4) la señal llega a ±0,8
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "crushDrive", 1 }, "Crush Drive", NormalisableRange<float> (0.0f, 24.0f), 12.0f, decibels));

    // Phaser de 4 etapas (arquitectura del EHX Small Stone: 4 etapas OTA; ehx.com, rockboard.de). Antes del chorus
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "phaserOn", 1 },       "Phaser On", false));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "phaserRate", 1 },     "Phaser Rate", skewed (0.05f, 10.0f, 1.0f), 0.5f, hertz));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "phaserDepth", 1 },    "Phaser Depth", NormalisableRange<float> (0.0f, 1.0f), 0.7f, percent));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "phaserFeedback", 1 }, "Phaser Color", NormalisableRange<float> (0.0f, 0.9f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "phaserMix", 1 },      "Phaser Mix", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));

    // Filtro de formantes (vocales cantadas): 3 pasa-banda en paralelo con F, ancho de banda y nivel de la tabla de formantes del
    // manual de Csound (csound.com/docs/manual/MiscFormants.html): voz Male = "bass", Female = "soprano"
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "formantOn", 1 },    "Formant On", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "formantVoice", 1 }, "Formant Voice", StringArray { "Male", "Female" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "formantVowel", 1 }, "Formant Vowel", NormalisableRange<float> (0.0f, 4.0f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        {
            static const char* names[] = { "A", "E", "I", "O", "U" };
            const auto i = juce::jlimit (0, 4, roundToInt (v));
            return std::abs (v - (float) i) < 0.05f ? String (names[i]) : String (v, 2);
        }).withValueFromStringFunction ([] (const String& t)
        {
            const auto i = String ("AEIOU").indexOfChar (t.trim().toUpperCase()[0]);
            return i >= 0 ? (float) i : t.getFloatValue();
        })));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "formantShift", 1 }, "Formant Shift", NormalisableRange<float> (-12.0f, 12.0f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " st"; }))));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "formantRate", 1 },  "Formant Morph Rate", skewed (0.02f, 10.0f, 1.0f), 0.5f, hertz));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "formantDepth", 1 }, "Formant Morph Depth", NormalisableRange<float> (0.0f, 2.0f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 2) + " v"; }))));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "formantMix", 1 },   "Formant Mix", NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
    // Tune F1: F1 sube hasta la nota más aguda que suena cuando esta lo supera, como hacen las sopranos (FormantFilter). Apagado
    // por defecto: los presets y estados anteriores no cambian
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "formantTune", 1 },  "Formant Tune F1", false));
    // Modelo del filtro de formantes: Table = tabla cantada de Csound en paralelo (el de siempre); Tract = tracto vocal físico
    // (funciones de área de Story 2008 por un modelo de línea de transmisión) en cascada (Effects/Formant.h)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "formantModel", 1 }, "Formant Model", StringArray { "Table", "Tract" }, 0));

    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "tubeOn", 1 },    "Tube On", false));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "tubeDrive", 1 }, "Tube Drive", NormalisableRange<float> (0.0f, 24.0f), 9.0f, decibels));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "tubeBias", 1 },  "Tube Bias",  NormalisableRange<float> (0.0f, 1.0f), 0.3f, percent));
    // Ecualizador paramétrico (Effects/Equalizer.h), tras la válvula: cortes Butterworth, estantes y dos picos
    {
        const StringArray slopes { "12 dB/oct", "24 dB/oct", "48 dB/oct", "6 dB/oct" }; // 6 dB/oct al final (un polo; índices guardados)
        auto q = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return "Q " + String (v, 2); }));
        auto gainRange = NormalisableRange<float> (-18.0f, 18.0f);
        l.add (std::make_unique<AudioParameterBool>   (ParameterID { "eqOn", 1 },           "EQ On", false));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "eqLowCut", 1 },       "EQ Low Cut", skewed (20.0f, 1000.0f, 100.0f), 20.0f, freq));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "eqLowCutSlope", 1 },  "EQ Low Cut Slope", slopes, 1));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "eqLowFreq", 1 },      "EQ Low Freq", skewed (30.0f, 600.0f, 120.0f), 100.0f, freq));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "eqLowGain", 1 },      "EQ Low Gain", gainRange, 0.0f, decibels));
        // Forma de la banda Low: estante (por defecto, los presets no cambian) o campana con su Q, para los subgraves (30-600 Hz;
        // Mid 1 empieza en 80 Hz). Parámetros nuevos en vez de ampliar el rango de Mid 1: las automatizaciones guardan el normalizado
        l.add (std::make_unique<AudioParameterBool>   (ParameterID { "eqLowBell", 1 },      "EQ Low Shape", false, twoModes ("Shelf", "Bell")));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "eqLowQ", 1 },         "EQ Low Q", skewed (0.3f, 10.0f, 1.5f), 1.0f, q));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "eqMid1Freq", 1 },     "EQ Mid 1 Freq", skewed (80.0f, 4000.0f, 500.0f), 400.0f, freq));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "eqMid1Gain", 1 },     "EQ Mid 1 Gain", gainRange, 0.0f, decibels));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "eqMid1Q", 1 },        "EQ Mid 1 Q", skewed (0.3f, 10.0f, 1.5f), 1.0f, q));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "eqMid2Freq", 1 },     "EQ Mid 2 Freq", skewed (300.0f, 12000.0f, 2500.0f), 2500.0f, freq));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "eqMid2Gain", 1 },     "EQ Mid 2 Gain", gainRange, 0.0f, decibels));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "eqMid2Q", 1 },        "EQ Mid 2 Q", skewed (0.3f, 10.0f, 1.5f), 1.0f, q));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "eqHighFreq", 1 },     "EQ High Freq", skewed (1000.0f, 18000.0f, 6000.0f), 8000.0f, freq));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "eqHighGain", 1 },     "EQ High Gain", gainRange, 0.0f, decibels));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "eqHighCut", 1 },      "EQ High Cut", skewed (1000.0f, 20000.0f, 8000.0f), 20000.0f, freq));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "eqHighCutSlope", 1 }, "EQ High Cut Slope", slopes, 1));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "eqOutput", 1 },       "EQ Output", gainRange, 0.0f, decibels));
        // Bypass por etapa (encendidas por defecto: los presets no cambian)
        const char* bandIds[6] = { "eqLowCutOn", "eqLowOn", "eqMid1On", "eqMid2On", "eqHighOn", "eqHighCutOn" };
        const char* bandNames[6] = { "EQ Low Cut On", "EQ Low On", "EQ Mid 1 On", "EQ Mid 2 On", "EQ High On", "EQ High Cut On" };
        for (int b = 0; b < 6; ++b)
            l.add (std::make_unique<AudioParameterBool> (ParameterID { bandIds[b], 1 }, bandNames[b], true));
    }
    // Ampli + pantalla (Effects/AmpSim.h): tras COLOR, antes de la dinámica. Los mandos del tone stack, 0-1 como los potenciómetros
    {
        l.add (std::make_unique<AudioParameterBool>   (ParameterID { "ampOn", 1 },       "Amp On", false));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ampModel", 1 },    "Amp Model", StringArray { "Bassman 59", "Twin 69", "JCM800", "Mark", "SLO-100", "VL501" }, 2));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "ampGain", 1 },     "Amp Gain", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "ampBass", 1 },     "Amp Bass", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "ampMid", 1 },      "Amp Mid", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "ampTreble", 1 },   "Amp Treble", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "ampPresence", 1 }, "Amp Presence", NormalisableRange<float> (0.0f, 1.0f), 0.3f, percent));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "ampMaster", 1 },   "Amp Master", NormalisableRange<float> (0.0f, 1.0f), 0.4f, percent));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "ampSag", 1 },      "Amp Sag", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    // Válvula de las etapas del previo (1.1.0): Classic, la de siempre (de comportamiento); Koren 12AX7, el modelo de triodo de
    // Koren con carga de 150 kΩ y 350 V (Effects/AmpSim.h, Dsp/VoiceSaturator.h). Classic por defecto: los presets no cambian
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ampValve", 1 },    "Amp Valve", StringArray { "Classic", "Koren 12AX7" }, 0));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "ampOutput", 1 },   "Amp Output", NormalisableRange<float> (-24.0f, 12.0f), 0.0f, decibels));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "cabType", 1 },     "Cabinet", StringArray { "Off", "1x12 Open", "2x12 Open", "4x12 Closed", "1x15 Bass", "8x10 Bass", "User IR" }, 3));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "cabMix", 1 },      "Cabinet Mix", NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
    }
    // Dinámica (Effects/Dynamics.h): modelador de transitorios y compresor tras el EQ; limitador al final, tras el Gain
    {
        auto ms2 = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v < 1.0f ? String (v, 2) + " ms" : v < 100.0f ? String (v, 1) + " ms" : String (roundToInt (v)) + " ms"; }));
        auto ratio = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return String (v, v < 10.0f ? 1 : 0) + ":1"; }));
        auto hpf = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v < 20.5f ? String ("Off") : String (roundToInt (v)) + " Hz"; }));
        l.add (std::make_unique<AudioParameterBool>   (ParameterID { "transOn", 1 },       "Transient On", false));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "transAttack", 1 },   "Transient Attack", NormalisableRange<float> (-1.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "transSustain", 1 },  "Transient Sustain", NormalisableRange<float> (-1.0f, 1.0f), 0.0f, percent));
        // De-esser / banda dinámica (Effects/Dynamics.h): campana que solo baja cuando la banda pasa del umbral (sibilantes,
        // platos ásperos, picos de 2,5-8 kHz). Tras el transient y antes del compresor
        l.add (std::make_unique<AudioParameterBool>   (ParameterID { "deessOn", 1 },        "De-esser On", false));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "deessFreq", 1 },      "De-esser Freq", skewed (1000.0f, 16000.0f, 5000.0f), 6000.0f, freq));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "deessThreshold", 1 }, "De-esser Threshold", NormalisableRange<float> (-60.0f, 0.0f), -30.0f, decibels));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "deessRange", 1 },     "De-esser Range", NormalisableRange<float> (0.0f, 24.0f), 6.0f, decibels));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "deessQ", 1 },         "De-esser Q", skewed (0.5f, 6.0f, 1.5f), 1.4f,
            parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return "Q " + String (v, 2); }))));
        l.add (std::make_unique<AudioParameterBool>   (ParameterID { "compOn", 1 },        "Comp On", false));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "compMode", 1 },      "Comp Mode", StringArray { "VCA", "Opto", "FET" }, 0));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "compThreshold", 1 }, "Comp Threshold", NormalisableRange<float> (-60.0f, 0.0f), -18.0f, decibels));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "compRatio", 1 },     "Comp Ratio", skewed (1.0f, 20.0f, 4.0f), 4.0f, ratio));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "compAttack", 1 },    "Comp Attack", skewed (0.02f, 200.0f, 10.0f), 10.0f, ms2));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "compRelease", 1 },   "Comp Release", skewed (10.0f, 3000.0f, 200.0f), 150.0f, ms2));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "compKnee", 1 },      "Comp Knee", NormalisableRange<float> (0.0f, 24.0f), 6.0f, decibels));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "compMakeup", 1 },    "Comp Makeup", NormalisableRange<float> (0.0f, 24.0f), 0.0f, decibels));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "compMix", 1 },       "Comp Mix", NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "compScHpf", 1 },     "Comp SC HPF", skewed (20.0f, 500.0f, 100.0f), 20.0f, hpf));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "compSource", 1 },    "Comp Key", StringArray { "Internal", "Audio In" }, 0));
        l.add (std::make_unique<AudioParameterBool>   (ParameterID { "limOn", 1 },         "Limiter On", false));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "limCeiling", 1 },    "Limiter Ceiling", NormalisableRange<float> (-12.0f, 0.0f), -0.3f, decibels));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "limRelease", 1 },    "Limiter Release", skewed (1.0f, 1000.0f, 80.0f), 60.0f, ms2));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "limLookahead", 1 },  "Limiter Lookahead", StringArray { "Off", "1 ms", "2 ms", "5 ms" }, 0));
    }

    // LFO (vibrato: ±2 semitonos a depth 100 %; tremolo: amplitud mínima 1 - depth; filter: ±2 octavas de cutoff)
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "lfoOn", 1 },     "LFO On", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "lfoTarget", 1 }, "LFO Target", StringArray { "Vibrato", "Tremolo", "Filter" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "lfoRate", 1 },   "LFO Rate",  skewed (0.02f, 100.0f, 4.0f), 5.0f, hertz));
    // Formas: S&H = valor aleatorio nuevo por ciclo; Random = aleatorio con transición suave (coseno) entre valores.
    // Sync: el periodo es una figura musical al tempo del host (o Arp BPM sin host); Free = Rate en Hz
    // Formas del LFO (formato 13): Saw Up delante de Saw Down, como en los osciladores; la "Saw" de antes bajaba (1 - 2·fase)
    const StringArray lfoShapes { "Sine", "Triangle", "Saw Up", "Saw Down", "Square", "S&H", "Random" };
    const StringArray syncDivisions { "Free", "4/1", "2/1", "1/1", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "lfoShape", 1 },  "LFO Shape", lfoShapes, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "lfoSync", 1 },   "LFO Sync", syncDivisions, 0));
    // LFO 2: destinos propios (PWM y tono solo del Osc 2, como piden varias recetas)
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "lfo2On", 1 },     "LFO 2 On", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "lfo2Target", 1 }, "LFO 2 Target", StringArray { "Vibrato", "Tremolo", "Filter", "PWM", "Osc 2 Pitch", "WT Position" }, 2));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "lfo2Shape", 1 },  "LFO 2 Shape", lfoShapes, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "lfo2Rate", 1 },   "LFO 2 Rate", skewed (0.02f, 100.0f, 4.0f), 0.5f, hertz));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "lfo2Sync", 1 },   "LFO 2 Sync", syncDivisions, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "lfo2Depth", 1 },  "LFO 2 Depth", NormalisableRange<float> (0.0f, 1.0f), 0.3f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "fineTune", 1 },   "Fine Tune", NormalisableRange<float> (-100.0f, 100.0f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " ct"; }))));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "lfoDepth", 1 },  "LFO Depth", NormalisableRange<float> (0.0f, 1.0f), 0.3f, percent));

    // Escala de las notas de entrada (pie del teclado; Midi/ScaleQuantizer.h): transposición en semitonos y, con Mode Round,
    // la nota fuera de la escala va a la más cercana de la escala (Rounding: Nearest con empate hacia abajo, Down o Up); con
    // Filter, no suena. Escalas como grados en semitonos sobre Root (ScaleQuantizer::masks). Antes del secuenciador y el arpegiador
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "keyTranspose", 1 }, "Key Transpose", -24, 24, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "scaleMode", 1 },  "Scale Mode", StringArray { "Off", "Round", "Filter" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "scaleRoot", 1 },  "Scale Root",
        StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "scaleType", 1 },  "Scale Type",
        StringArray { "Major", "Minor", "Harmonic Minor", "Melodic Minor", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Locrian",
                      "Major Pentatonic", "Minor Pentatonic", "Blues", "Whole Tone", "Phrygian Dominant" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "scaleRound", 1 }, "Scale Rounding", StringArray { "Nearest", "Down", "Up" }, 0));

    // Arpegiador (antes del motor). Rate en fracciones de negra; Arp BPM solo sin tempo del host
    // Chord Memory (1.1.0; Midi/ChordMemory.h): cada tecla toca un acorde. Tipos en orden lógico: el aprendido, intervalos de dos
    // notas, tríadas, cuatriadas y novenas. Inversion: notas graves una octava arriba; Octave: transporte del acorde
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "chordOn", 1 },    "Chord On", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chordType", 1 },  "Chord Type", StringArray { "Learned", "Octave", "Fifth",
        "Major", "Minor", "Sus2", "Sus4", "Dim", "Aug", "7", "Maj7", "m7", "m7b5", "Dim7", "9", "Maj9", "m9" }, 3));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "chordInversion", 1 }, "Chord Inversion", 0, 3, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "chordOctave", 1 }, "Chord Octave", -2, 2, 0));
    // Orden con el arpegiador: encendido (por defecto), el acorde entra al arpegiador (una tecla = un acorde arpegiado; sirve
    // también a los motores monofónicos); apagado, cada nota del arpegio suena como acorde. Con el secuenciador, siempre después
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "chordIntoArp", 1 }, "Chord Into Arp", true));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "arpOn", 1 },      "Arp On", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "arpMode", 1 },    "Arp Mode", StringArray { "Up", "Down", "Up/Down", "Random", "As Played" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "arpRate", 1 },    "Arp Rate", StringArray { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 3));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "arpOctaves", 1 }, "Arp Octaves", 1, 4, 1));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "arpGate", 1 },    "Arp Gate", NormalisableRange<float> (0.05f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "arpLatch", 1 },   "Arp Latch", false));
    // One Shot: el patrón suena una vez por pulsación (efectos de juego: moneda, power-up) en lugar de repetirse
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "arpOneShot", 1 }, "Arp One Shot", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "arpBpm", 1 },     "Arp BPM", NormalisableRange<float> (40.0f, 240.0f, 1.0f), 120.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " BPM"; }))));

    // Voz: modo (Poly / Mono con prioridad a la última nota / Legato sin reinicio de envolventes), glide desde la última
    // nota (constante de tiempo exponencial en el dominio de semitonos) y envolvente de tono (baterías, zaps)
    // Unison (1.1.0): las 8 voces en una sola nota, cada una con su filtro y sus envolventes (PRO-800, Prophet-5). Paraphonic
    // (1.1.0): una nota por voz, pero las envolventes de amplitud y de filtro son una sola para todas (Neutron, Polysix-style
    // strings). Duophonic (1.1.0): una voz; Osc 1 toca la tecla más grave y Osc 2 la más aguda (ARP Odyssey). Al final: Mono y
    // Legato son variantes de una voz, Unison, Paraphonic y Duophonic modos aparte; los índices guardados no cambian
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "voiceMode", 1 },   "Voice Mode", StringArray { "Poly", "Mono", "Legato", "Unison", "Paraphonic", "Duophonic" }, 0));
    // Voces por nota en Unison (1.1.0): 8 = las 8 voces en una nota (línea monofónica con Key Priority, por defecto: el Unison
    // de siempre); 4, 2 = Unison polifónico de 2 o 4 notas a la vez; 1 = una voz por nota (como Poly)
    // Número de voces del Synth (1.1.0): 8 por defecto (los presets no cambian; PRO-800, Prophet-5 Rev 3 de 5...), 12 o 16.
    // Las 16 se crean siempre; las que no se usan no gastan CPU (medida en el commit)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "voiceCount", 1 }, "Voice Count", StringArray { "8", "12", "16" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "unisonStack", 1 }, "Unison Stack", StringArray { "1", "2", "4", "8" }, 3));
    // Desafinación entre las voces de Unison: reparto lineal de -Detune a +Detune cents (0 = solo la deriva de cada voz)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "voiceDetune", 1 }, "Voice Detune", NormalisableRange<float> (0.0f, 50.0f), 8.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " ct"; }))));
    // Prioridad de tecla en Mono / Legato (1.1.0; Midi/MonoNoteFilter.h): Last por defecto (la de siempre: los presets no cambian)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "keyPriority", 1 }, "Key Priority", StringArray { "Last", "Low", "High" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "glide", 1 },       "Glide", skewed (0.0f, 2000.0f, 200.0f), 0.0f, millis));
    // Desde dónde se desliza cada nota (1.1.0): Last Note, desde la última nota pulsada (cualquier voz; el de siempre, por
    // defecto); Per Voice, cada voz desde la última nota que tocó ella (glide polifónico: en un acorde, cada voz a su nota nueva)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "glideMode", 1 },  "Glide Mode", StringArray { "Last Note", "Per Voice" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pitchEnvAmount", 1 }, "Pitch Env Amount", NormalisableRange<float> (-48.0f, 48.0f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " st"; }))));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pitchEnvDecay", 1 }, "Pitch Env Decay", skewed (1.0f, 2000.0f, 100.0f), 50.0f, millis));

    // Secuenciador por pasos (antes del motor; si está activo sustituye al arpegiador). Transpone el patrón con la tecla pulsada:
    // el paso con tono 0 suena en la nota tocada. Tie liga el paso con el siguiente (con Voice Mode Legato: slide tipo TB-303)
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "seqOn", 1 },    "Seq On", false));
    // seqSteps: la longitud de la 1.1.0 y anteriores (1-16). Sigue registrado (los ID no se borran: un proyecto que lo trae
    // carga sin avisos), pero ya no tiene efecto ni control: solo se lee al cargar un estado o un preset sin seqLength, que
    // toma su valor (KoniSynth.cpp setStateInformation, PresetManager formato 19)
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "seqSteps", 1 }, "Seq Steps (legacy)", 1, 16, 16));
    // seqLength: pasos del patrón, 1-32 (seqMaxSteps). El defecto, 16, es el de seqSteps: un patrón antiguo dura lo mismo
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "seqLength", 1 }, "Seq Length", 1, seqMaxSteps, 16));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "seqRate", 1 },  "Seq Rate", StringArray { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 3));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "seqGate", 1 },  "Seq Gate", NormalisableRange<float> (0.05f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "seqLatch", 1 }, "Seq Latch", false));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "seqLegato", 1 }, "Seq Legato", false));
    // Chip: APU del NES / Famicom y de la Game Boy. Rangos de los registros del hardware (volumen y envolvente de 4 bits...)
    // Paneo NR51 de la Game Boy por canal (Pulse 1, Pulse 2, Wave, Noise); el NES es mono
    {
        const char* names[] = { "Pulse 1", "Pulse 2", "Wave", "Noise" };
        for (int k = 0; k < 4; ++k)
            l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chipPan" + String (k + 1), 1 }, String ("8-Bit/DPCM Pan ") + names[k],
                                                           StringArray { "Center", "Left", "Right", "Off" }, 0));
    }
    // Años en el texto (solo el texto: los índices no cambian), salida de cada consola: Famicom 15-07-1983 (Japón), NES
    // 18-10-1985 (Nueva York), NES PAL 01-09-1986 (Europa), Game Boy 21-04-1989 (Japón), Game Boy Color 21-10-1998 (Japón).
    // Fuentes: Wikipedia ("Nintendo Entertainment System", "Game Boy", "Game Boy Color"), Giant Bomb, Codex Gamicus. PAL
    // Unadapted (juego NTSC en una NES PAL) lleva el de la NES PAL
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chipModel", 1 },  "8-Bit/DPCM Model",
        StringArray { "NES NTSC (2A03, 1985)", "NES PAL (2A07, 1986)", "Famicom (2A03, 1983)", "Game Boy (DMG, 1989)", "GB Color (CGB, 1998)", "PAL Unadapted (1986)" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chipVoice", 1 },  "8-Bit/DPCM Voice",
        StringArray { "Pulse", "Triangle / Wave", "Noise", "Poly", "MIDI Channels", "DPCM (NES)", "VRC6 Pulse", "VRC6 Saw", "Poly + VRC6" }, 0));
    // Expansión VRC6 (solo Famicom): duty de sus pulsos (1/16 a 8/16) y sierra con desbordamiento del acumulador
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chipExpansion", 1 }, "8-Bit/DPCM Expansion", StringArray { "None", "VRC6 (Famicom)" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chipVrc6Duty", 1 }, "VRC6 Pulse Duty",
        StringArray { "1/16", "2/16", "3/16", "4/16", "5/16", "6/16", "7/16", "8/16" }, 7));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "chipVrc6Overdrive", 1 }, "VRC6 Saw Overdrive", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chipDuty", 1 },   "8-Bit/DPCM Duty", StringArray { "12.5 %", "25 %", "50 %", "75 %" }, 2));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "chipVolume", 1 }, "8-Bit/DPCM Volume", 0, 15, 12));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chipEnvelope", 1 }, "8-Bit/DPCM Envelope", StringArray { "Constant", "Decay", "Loop / Rise" }, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "chipEnvRate", 1 }, "8-Bit/DPCM Envelope Rate", 0, 15, 4));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "chipRelease", 1 }, "8-Bit/DPCM Release", 0, 60, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "chipSweep", 1 },   "8-Bit/DPCM Sweep", -7, 7, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "chipSweepRate", 1 }, "8-Bit/DPCM Sweep Rate", 0, 7, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chipArp", 1 },     "8-Bit/DPCM Arpeggio", StringArray { "Off", "Up", "Down" }, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "chipArpSpeed", 1 }, "8-Bit/DPCM Arpeggio Speed", 1, 8, 1));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "chipVibDepth", 1 }, "8-Bit/DPCM Vibrato Depth", NormalisableRange<float> (0.0f, 100.0f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " ct"; }))));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "chipVibRate", 1 }, "8-Bit/DPCM Vibrato Rate", NormalisableRange<float> (0.5f, 15.0f), 6.0f, hertz));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "chipVibDelay", 1 }, "8-Bit/DPCM Vibrato Delay", 0, 60, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chipNoiseMode", 1 }, "8-Bit/DPCM Noise Mode", StringArray { "Long", "Short" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chipWave", 1 },    "8-Bit/DPCM Wave",
        StringArray { "Triangle", "Saw", "Sine", "Square", "Pulse 25 %", "Organ", "Boot RAM" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chipWaveLevel", 1 }, "8-Bit/DPCM Wave Level", StringArray { "100 %", "50 %", "25 %" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chipDpcm", 1 },    "8-Bit/DPCM DMC Sample",
        StringArray { "Kit (keys)", "Kick", "Snare", "Tom", "Timpani", "Slap Bass", "User Sample" }, 0));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "chipDpcmLoop", 1 }, "8-Bit/DPCM DMC Loop", false));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "chipVelocity", 1 }, "8-Bit/DPCM Velocity", true));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "chipFilter", 1 },  "8-Bit/DPCM Console Filter", true));

    // Polivoks: rangos amplios; el modo Original (pvRangeMode) limita a los del aparato (PolivoksRange, arriba)
    {
        const StringArray waves { "Triangle", "Saw", "Square", "Pulse 1", "Pulse 2" }, ranges { "32'", "16'", "8'", "4'", "2'" };
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "pvVoice", 1 },  "Polivoks Voice", StringArray { "Mono", "Duo" }, 0));
        // Poly (1.2.1, apagado por defecto; el aparato es duofónico): voces completas, cada una con sus 2 VCO y su filtro a 4×
        l.add (std::make_unique<AudioParameterBool>   (ParameterID { "pvPoly", 1 },   "Polivoks Poly", false, twoModes ("Off", "Poly")));
        l.add (std::make_unique<AudioParameterInt>    (ParameterID { "pvVoices", 1 }, "Polivoks Voices", 2, 8, 4));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "pvWave1", 1 },  "Polivoks VCO1 Wave", waves, 1));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "pvRange1", 1 }, "Polivoks VCO1 Range", ranges, 2));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "pvWave2", 1 },  "Polivoks VCO2 Wave", waves, 1));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "pvRange2", 1 }, "Polivoks VCO2 Range", ranges, 2));
    }
    auto semis = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 2) + " st"; }));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pvDetune", 1 }, "Polivoks VCO2 Detune", NormalisableRange<float> (-12.0f, 12.0f), 0.0f, semis));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pvFm", 1 },     "Polivoks FM", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pvGlide", 1 },  "Polivoks Glide", skewed (0.0f, 2.0f, 0.2f), 0.0f, seconds));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pvDrift", 1 },  "Polivoks Drift", NormalisableRange<float> (0.0f, 1.0f), 0.3f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pvMix1", 1 },   "Polivoks Mix VCO1", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pvMix2", 1 },   "Polivoks Mix VCO2", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pvNoise", 1 },  "Polivoks Noise", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "pvFilterMode", 1 }, "Polivoks Filter Mode", StringArray { "LP", "BP" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pvCutoff", 1 }, "Polivoks Cutoff", skewed (100.0f, 10000.0f, 1000.0f), 1500.0f, hertz));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pvReso", 1 },   "Polivoks Resonance", NormalisableRange<float> (0.0f, 1.0f), 0.2f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pvEnvAmount", 1 }, "Polivoks Env Amount", NormalisableRange<float> (-10000.0f, 10000.0f), 3000.0f, hertz));
    for (const auto* pre : { "pvF", "pvA" })
    {
        const String id (pre), nm (id == "pvF" ? "Polivoks Filter " : "Polivoks Amp ");
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "Attack", 1 },  nm + "Attack",  skewed (0.0005f, 3.0f, 0.2f), 0.005f, seconds));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "Decay", 1 },   nm + "Decay",   skewed (0.0005f, 12.0f, 0.5f), 0.4f, seconds));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "Sustain", 1 }, nm + "Sustain", NormalisableRange<float> (0.0f, 1.0f), id == "pvF" ? 0.2f : 0.8f, percent));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "Release", 1 }, nm + "Release", skewed (0.0005f, 12.0f, 0.5f), 0.2f, seconds));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { id + "Loop", 1 },    nm + "Repeat", false));
    }
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "pvLfoWave", 1 }, "Polivoks LFO Wave", StringArray { "Triangle", "Square", "Noise", "S&H" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pvLfoRate", 1 }, "Polivoks LFO Rate", skewed (0.1f, 30.0f, 4.0f), 5.0f, hertz));
    for (const auto* t : { "Vco1", "Vco2", "Vcf", "Vca" })
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { String ("pvLfo") + t, 1 }, String ("Polivoks LFO to ") + String (t).toUpperCase(),
                                                      NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    // НАСТРОЙКА (afinación del aparato): manual soviético p. 6, "не менее ±12 %" = al menos +196 / -221 cents. ±221 cents
    // cumple las dos cotas con el 0 en el centro de la escala bipolar impresa (User/Polivoks/PANEL.md, escala SBI)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pvTune", 1 }, "Polivoks Tune", NormalisableRange<float> (-221.0f, 221.0f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (juce::roundToInt (v)) + " ct"; }))));
    // ВКЛ. (manual p. 14): simula una tecla pulsada; suena la última nota y las dos envolventes funcionan
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "pvKeyOn", 1 }, "Polivoks Key On", false));
    // ВНЕШ. (manual p. 11): nivel de la entrada externa (ВХОД) en el mezclador, antes del filtro
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pvExt", 1 },   "Polivoks Mix Aux In", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    // ПЕДАЛЬ (manual p. 13, toma trasera): pisarla sube el corte. Parámetro propio para asignarle por MIDI Learn el control
    // que tenga cada uno (pedal de expresión, rueda...); el recorrido de fábrica no se ha encontrado (HARDWARE.md, punto 7)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "pvPedal", 1 }, "Polivoks Pedal", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    // Rango de los mandos. Original (por defecto): РАССТРОЙКА ±25 % = +386 / -498 cents (manual p. 6), ОГИБАЮЩАЯ solo hacia
    // arriba (manual p. 12; SOS 2018), y ЧАСТОТА del LFO, ГЛИССАНДО y los tiempos de las envolventes según el esquema
    // (PolivoksRange). Extended: los rangos amplios de antes (±12 st, ±10000 Hz, 0,1-30 Hz, 0-2 s, 0,5 ms-12 s). Los parámetros
    // conservan su rango amplio para no cambiar el significado de automatizaciones grabadas; el motor limita y la perilla
    // recorre solo el rango del modo
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "pvRangeMode", 1 }, "Polivoks Range Mode",
                                                   StringArray { "Original range", "Extended range" }, 0));

    // ANS: partitura (de fábrica o pintada), velocidad de la placa 0-24 mm/s, 20 registros de media octava
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ansScore", 1 }, "ANS Score",
        StringArray { "Cluster", "Glissandi", "Drone", "Bells", "Noise Bands", "72-Step Scale", "User" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "ansSpeed", 1 }, "ANS Speed", NormalisableRange<float> (0.0f, 24.0f), 12.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " mm/s"; }))));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "ansHold", 1 },  "ANS Hold", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "ansEmulsion", 1 }, "ANS Emulsion", NormalisableRange<float> (0.0f, 1.0f), 0.2f, percent));
    for (int b = 1; b <= 20; ++b)
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ansReg" + String (b), 1 }, "ANS Register " + String (b),
                                                      NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));

    // FM 6-Op (tipo DX7): rangos del DX7 (0..99, detune -7..7, curvas de level scaling). Por defecto, INIT VOICE: algoritmo 1,
    // OP1 a nivel 99 y el resto a 0, EG 99/99/99/99 - 99/99/99/0, ratio 1, break point C3 (Yamaha) = MIDI 60
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "fmMode", 1 },      "FM Mode", StringArray { "DX7", "Clean" }, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "fmAlgorithm", 1 }, "FM Algorithm", 1, 32, 1));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "fmFeedback", 1 },  "FM Feedback", 0, 7, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "fmLfoWave", 1 },  "FM LFO Wave", StringArray { "Triangle", "Saw Down", "Saw Up", "Square", "Sine", "S&H" }, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "fmLfoSpeed", 1 }, "FM LFO Speed", 0, 99, 35));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "fmLfoDelay", 1 }, "FM LFO Delay", 0, 99, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "fmLfoPmd", 1 },   "FM LFO Pitch Depth", 0, 99, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "fmLfoAmd", 1 },   "FM LFO Amp Depth", 0, 99, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "fmLfoPms", 1 },   "FM Pitch Mod Sens", 0, 7, 3));
    // Resto de la voz del DX7 (VCED 126-133 pitch EG, 136 osc key sync, 141 LFO key sync, 144 transpose). Por defecto, el
    // INIT VOICE del DX7: pitch EG plano (L = 50, sin efecto), osc sync on, LFO sync on (manual p. 43) y transpose 0
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "fmTranspose", 1 }, "FM Transpose", -24, 24, 0));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "fmOscSync", 1 },   "FM Osc Key Sync", true));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "fmLfoSync", 1 },   "FM LFO Key Sync", true));
    for (int k = 1; k <= 4; ++k)
    {
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "fmPR" + String (k), 1 }, "FM Pitch EG Rate " + String (k), 0, 99, 99));
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "fmPL" + String (k), 1 }, "FM Pitch EG Level " + String (k), 0, 99, 50));
    }
    for (int op = 1; op <= 6; ++op)
    {
        const auto id = [op] (const char* name) { return ParameterID { "fm" + String (op) + name, 1 }; };
        const auto nm = [op] (const char* name) { return "FM OP" + String (op) + " " + name; };
        l.add (std::make_unique<AudioParameterInt> (id ("Coarse"), nm ("Coarse"), 0, 31, 1));
        l.add (std::make_unique<AudioParameterInt> (id ("Fine"),   nm ("Fine"), 0, 99, 0));
        l.add (std::make_unique<AudioParameterInt> (id ("Detune"), nm ("Detune"), -7, 7, 0));
        l.add (std::make_unique<AudioParameterBool> (id ("Fixed"), nm ("Fixed"), false));
        l.add (std::make_unique<AudioParameterInt> (id ("Level"),  nm ("Level"), 0, 99, op == 1 ? 99 : 0));
        for (int k = 1; k <= 4; ++k)
        {
            l.add (std::make_unique<AudioParameterInt> (ParameterID { "fm" + String (op) + "R" + String (k), 1 }, nm ("Rate ") + String (k), 0, 99, 99));
            l.add (std::make_unique<AudioParameterInt> (ParameterID { "fm" + String (op) + "L" + String (k), 1 }, nm ("Level ") + String (k), 0, 99, k == 4 ? 0 : 99));
        }
        l.add (std::make_unique<AudioParameterInt> (id ("Vel"),       nm ("Velocity Sens"), 0, 7, 0));
        l.add (std::make_unique<AudioParameterInt> (id ("RateScale"), nm ("Rate Scaling"), 0, 7, 0));
        l.add (std::make_unique<AudioParameterInt> (id ("Ams"),       nm ("Amp Mod Sens"), 0, 3, 0));
        l.add (std::make_unique<AudioParameterInt> (id ("Break"),     nm ("Break Point"), 21, 120, 60, noteName));
        l.add (std::make_unique<AudioParameterInt> (id ("LDepth"),    nm ("Left Depth"), 0, 99, 0));
        l.add (std::make_unique<AudioParameterInt> (id ("RDepth"),    nm ("Right Depth"), 0, 99, 0));
        l.add (std::make_unique<AudioParameterChoice> (id ("LCurve"), nm ("Left Curve"), StringArray { "-LIN", "-EXP", "+EXP", "+LIN" }, 0));
        l.add (std::make_unique<AudioParameterChoice> (id ("RCurve"), nm ("Right Curve"), StringArray { "-LIN", "-EXP", "+EXP", "+LIN" }, 0));
    }
    // Modo Function del DX7 (owner's manual: MODULATION WHEEL, FOOT CONTROL, BREATH CONTROL, AFTER TOUCH; rango 0-99 y
    // asignación a PITCH / AMPLITUDE / EG BIAS). No son parámetros de voz. Por defecto, rango 99 y solo la rueda a PITCH
    // (mismos prefijos y orden que fmCtlIds)
    for (const auto* pre : { "fmWheel", "fmFoot", "fmBreath", "fmAt" })
    {
        const String id (pre);
        const String nm = id == "fmWheel" ? "FM Mod Wheel" : id == "fmFoot" ? "FM Foot" : id == "fmBreath" ? "FM Breath" : "FM Aftertouch";
        l.add (std::make_unique<AudioParameterInt>  (ParameterID { id + "Range", 1 }, nm + " Range", 0, 99, 99));
        l.add (std::make_unique<AudioParameterBool> (ParameterID { id + "Pitch", 1 }, nm + " Pitch", id == "fmWheel"));
        l.add (std::make_unique<AudioParameterBool> (ParameterID { id + "Amp", 1 },   nm + " Amp", false));
        l.add (std::make_unique<AudioParameterBool> (ParameterID { id + "Eg", 1 },    nm + " EG Bias", false));
    }
    // Modo Function del DX7: POLY/MONO, PORTAMENTO MODE (en poly Retain / Follow, en mono Fingered / Full Time; el firmware
    // usa la misma variable), PORTAMENTO TIME y GLISSANDO. Pedal: el interruptor de portamento enganchado (además del CC 65)
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "fmMono", 1 },       "FM Mono", false, twoModes ("Poly", "Mono")));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "fmPortaMode", 1 },  "FM Portamento Mode", StringArray { "Retain / Fingered", "Follow / Full Time" }, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "fmPortaTime", 1 },  "FM Portamento Time", 0, 99, 0));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "fmGlissando", 1 },  "FM Glissando", false));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "fmPortaPedal", 1 }, "FM Portamento Pedal", false));
    // PITCH BEND RANGE (0-12 semitonos) y STEP (0 = continuo; 1-12 = saltos de N semitonos) del modo Function. El firmware no
    // trae valores de fábrica (RAM con pila; si no son válidos, 0): 2 y 0, los habituales (supuesto)
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "fmPbRange", 1 },    "FM Pitch Bend Range", 0, 12, 2));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "fmPbStep", 1 },     "FM Pitch Bend Step", 0, 12, 0));

    // Mega Drive (YM2612 / YM3438): rangos nativos de los registros (plutiedev.com "YM2612 registers"). Por defecto, el
    // equivalente al INIT VOICE: algoritmo 0 con OP1-OP3 en silencio (TL 127) y OP4 = seno, AR 31, RR 15
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mdModel", 1 },     "MD Model", StringArray { "Model 1 (YM2612)", "Model 2 (YM3438)", "Clean (YM3438)" }, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "mdAlgorithm", 1 }, "MD Algorithm", 0, 7, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "mdFeedback", 1 },  "MD Feedback", 0, 7, 0));
    // LFO: 53 267 Hz / (128 pasos · 108, 77, 71, 67, 62, 44, 8, 5 muestras)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mdLfo", 1 },       "MD LFO",
        StringArray { "Off", "3.85 Hz", "5.40 Hz", "5.86 Hz", "6.21 Hz", "6.71 Hz", "9.46 Hz", "52.0 Hz", "83.2 Hz" }, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "mdPms", 1 },       "MD LFO Pitch Sens", 0, 7, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "mdAms", 1 },       "MD LFO Amp Sens", 0, 3, 0));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "mdVelocity", 1 },  "MD Velocity", true));
    // Paneo del YM2612: registro B4h (L/R por canal, solo duro). El driver de KoniSynth lo reparte entre las 6 voces
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mdPan", 1 },       "MD Pan", StringArray { "Center", "Left", "Right", "Alternate L/R", "Spread L/C/R" }, 0));
    // Voces: FM, PSG SN76489 (tono, ruido), DAC del canal 6 y canal 3 especial (Engines/MegaDrive.h)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mdVoice", 1 },     "MD Voice",
        StringArray { "FM (6 ch)", "FM + PSG", "PSG Tone (3 ch)", "PSG Noise", "DAC Sample (ch 6)", "FM Ch3 Special" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mdPsgNoise", 1 },  "MD PSG Noise", StringArray { "White", "Periodic" }, 0));
    // Ruido: desplazamientos del LFSR a 3 579 545 Hz / 512, 1024, 2048, o al ritmo del tono 3 (sigue la tecla)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mdPsgNoiseRate", 1 }, "MD PSG Noise Rate", StringArray { "Key (tone 3)", "6991 Hz", "3496 Hz", "1748 Hz" }, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "mdPsgAttack", 1 }, "MD PSG Attack", 0, 15, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "mdPsgDecay", 1 },  "MD PSG Decay", 0, 15, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "mdPsgSustain", 1 }, "MD PSG Sustain", 0, 15, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "mdPsgRelease", 1 }, "MD PSG Release", 0, 15, 2));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mdDacRate", 1 },   "MD DAC Rate", StringArray { "6.5 kHz", "8 kHz", "11 kHz", "16 kHz", "22 kHz" }, 1));
    for (int op = 1; op <= 3; ++op)
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "mdCh3Op" + String (op), 1 }, "MD Ch3 OP" + String (op) + " Semitones", -24, 24, 0));
    for (int op = 1; op <= 4; ++op)
    {
        const auto id = [op] (const char* name) { return ParameterID { "md" + String (op) + name, 1 }; };
        const auto nm = [op] (const char* name) { return "MD OP" + String (op) + " " + name; };
        l.add (std::make_unique<AudioParameterInt>  (id ("Tl"),  nm ("Total Level"), 0, 127, op == 4 ? 0 : 127));
        l.add (std::make_unique<AudioParameterInt>  (id ("Ar"),  nm ("Attack Rate"), 0, 31, 31));
        l.add (std::make_unique<AudioParameterInt>  (id ("Dr"),  nm ("Decay Rate"), 0, 31, 0));
        l.add (std::make_unique<AudioParameterInt>  (id ("Sr"),  nm ("Sustain Rate"), 0, 31, 0));
        l.add (std::make_unique<AudioParameterInt>  (id ("Sl"),  nm ("Sustain Level"), 0, 15, 0));
        l.add (std::make_unique<AudioParameterInt>  (id ("Rr"),  nm ("Release Rate"), 0, 15, 15));
        l.add (std::make_unique<AudioParameterInt>  (id ("Mul"), nm ("Multiple"), 0, 15, 1));
        l.add (std::make_unique<AudioParameterInt>  (id ("Dt"),  nm ("Detune"), -3, 3, 0));
        l.add (std::make_unique<AudioParameterInt>  (id ("Ks"),  nm ("Key Scale"), 0, 3, 0));
        l.add (std::make_unique<AudioParameterBool> (id ("Am"),  nm ("AM"), false));
        l.add (std::make_unique<AudioParameterChoice> (id ("Ssg"), nm ("SSG-EG"),
            StringArray { "Off", "0 Repeat", "1 Once", "2 Alternate", "3 Once, High", "4 Repeat Inv", "5 Once Inv, High", "6 Alternate Inv", "7 Once Inv" }, 0));
    }

    // OPL (YM3812 / YMF262): registros nativos (Nuked-OPL3, datasheets). Por defecto: 2 operadores en FM con el modulador en
    // silencio (TL 63) y la portadora en seno, AR 15, RR 7, EGT (sostiene)
    // Canal MIDI de entrada: Omni o 1-16 (los teclados con acompañamiento lo mandan por otros canales: Casio CT-S400)
    {
        StringArray channels { "Omni" };
        for (int c = 1; c <= 16; ++c) channels.add (String (c));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "midiInChannel", 1 }, "MIDI Input Channel", channels, 0));
    }
    // Años en el texto (solo el texto: los índices no cambian): YM3526 1984 (docs/engines/opl.md), YM3812 1985, YM2413 1986
    // (Wikipedia, "Yamaha OPL" y "Yamaha YM2413"), YMF262 1990 (Wikipedia; otras fuentes dan 1988 por su primer uso o 1994)
    // y VRC7 1991, su primer uso, en Lagrange Point (ymfm; una tabla da 1990 para el chip)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "oplModel", 1 },     "OPL Model", StringArray { "OPL (YM3526, 1984)", "OPL2 (YM3812, 1985)", "OPL3 (YMF262, 1990)", "OPLL (YM2413, 1986)", "VRC7 (Konami, 1991)" }, 1));
    // OPL (YM3526) delante de OPL2 en la 1.0.0 (formato de preset 10, marca de proyecto oplModel5); por defecto, OPL2
    // OPLL / VRC7: instrumento de la ROM (0 = el de usuario, con los mandos de OP1/OP2), volumen del canal (pasos de 3 dB),
    // SUS (release lento al soltar) y percusión del YM2413 (canal MIDI 10)
    {
        StringArray inst { "0 User" };
        static const char* names[15] = { "Violin", "Guitar", "Piano", "Flute", "Clarinet", "Oboe", "Trumpet", "Organ", "Horn",
                                         "Synthesizer", "Harpsichord", "Vibraphone", "Synth Bass", "Acoustic Bass", "Electric Guitar" };
        for (int i = 1; i <= 15; ++i) inst.add (String (i) + " " + names[i - 1]);
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "opllInstrument", 1 }, "OPLL Instrument", inst, 3));
    }
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "opllVolume", 1 },  "OPLL Volume Attenuation", 0, 15, 0));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "opllSustain", 1 }, "OPLL Sustain (SUS)", false));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "opllRhythm", 1 },  "OPLL Rhythm (YM2413)", false));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "oplFourOp", 1 },    "OPL 4-Op", false));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "oplGm", 1 },        "OPL Multitimbral", false)); // OPL3: driver DMX + DMXOPL3
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "oplAlgorithm", 1 }, "OPL Algorithm", 0, 3, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "oplFeedback", 1 },  "OPL Feedback", 0, 7, 0));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "oplDeepTremolo", 1 }, "OPL Deep Tremolo", false, twoModes ("1 dB", "4.8 dB")));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "oplDeepVibrato", 1 }, "OPL Deep Vibrato", false, twoModes ("7 cents", "14 cents")));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "oplVelocity", 1 },  "OPL Velocity", true));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "oplPan", 1 },       "OPL Pan", StringArray { "Center", "Left", "Right", "Alternate L/R" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "oplOutput", 1 },    "OPL Output", StringArray { "Stereo (OPL3)", "Mono" }, 0));
    // Modo ritmo del OPL2/OPL3 (registro BDh): tambores por el canal MIDI 10 y su atenuación (TL, 0,75 dB por paso)
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "oplRhythm", 1 },    "OPL Rhythm", false));
    for (const auto* d : { "Bd", "Sd", "Tom", "Cy", "Hh" })
        l.add (std::make_unique<AudioParameterInt> (ParameterID { String ("opl") + d + "Tl", 1 }, String ("OPL Rhythm ") + String (d).toUpperCase() + " TL", 0, 63, 0));
    // AdLib Gold (Engines/OplGold.h): etapa TDA8425 y surround SP2 (YM7128B) tras el OPL3; apagada por defecto
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "oplGold", 1 },      "OPL AdLib Gold", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "oplGoldBass", 1 },  "OPL Gold Bass", NormalisableRange<float> (-12.0f, 15.0f, 3.0f), 0.0f, decibels));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "oplGoldTreble", 1 }, "OPL Gold Treble", NormalisableRange<float> (-12.0f, 12.0f, 3.0f), 0.0f, decibels));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "oplGoldStereo", 1 }, "OPL Gold Stereo", StringArray { "Forced Mono", "Linear Stereo", "Pseudo Stereo", "Spatial Stereo" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "oplGoldSurround", 1 }, "OPL Gold Surround", StringArray { "Off", "Narrow", "Wide", "Room", "Hall" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "oplGoldLevel", 1 }, "OPL Gold Surround Level", NormalisableRange<float> (-60.0f, 0.0f, 2.0f), 0.0f, decibels));

    // Roland MT-32 / CM-32L (Engines/Mt32.h, Munt): modelo de ROM, destino del teclado, programa, reverb del aparato y DAC
    // Años en el texto (solo el texto: los índices no cambian): MT-32 1987 (docs/engines/mt32.md), CM-32L 1989 (Wikipedia,
    // "Roland MT-32" y "Roland LAPC-I"; DOS Days)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mt32Model", 1 },   "MT-32 Model", StringArray { "MT-32 (1987)", "CM-32L (1989)" }, 0));
    // ROM de control concreta (las 12 que reconoce Munt, ROMInfo.cpp); Auto: la preferida del modelo. En el orden de
    // Mt32Machine::romNames (el índice - 1 es su posición)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mt32Rom", 1 },     "MT-32 ROM", StringArray { "Auto",
               "MT-32 1.04", "MT-32 1.05", "MT-32 1.06", "MT-32 1.07", "MT-32 Blue Ridge", "MT-32 2.03", "MT-32 2.04", "MT-32 2.06",
               "MT-32 2.07", "CM-32L 1.00", "CM-32L 1.02", "CM-32LN 1.00" }, 0));
    // Teclado -> parte 1 o ritmo; Multi (enrutado aparte): canales MIDI tal cual, para ficheros .mid
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mt32Mode", 1 },    "MT-32 Keys", StringArray { "Part", "Rhythm" }, 0)); // "Part 1" hasta la 1.1.0: la parte la elige mt32Part (solo cambia el texto)
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "mt32Multi", 1 },   "MT-32 Multitimbral", false));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "mt32Program", 1 }, "MT-32 Program", 1, 128, 1));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "mt32Reverb", 1 },  "MT-32 Reverb", true));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mt32Dac", 1 },     "MT-32 DAC", StringArray { "Auto", "Nice", "Pure", "Gen 1", "Gen 2" }, 0));
    // Embellecimientos de Munt, apagados: por defecto, el aparato tal cual (regla de KoniSynth: fiel; quien quiera, configura)
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "mt32NiceAmp", 1 }, "MT-32 Nice Amp Ramp", false));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "mt32NicePan", 1 }, "MT-32 Nice Panning", false));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "mt32NiceMix", 1 }, "MT-32 Nice Partial Mixing", false));
    for (int op = 1; op <= 4; ++op)
    {
        const auto id = [op] (const char* name) { return ParameterID { "opl" + String (op) + name, 1 }; };
        const auto nm = [op] (const char* name) { return "OPL OP" + String (op) + " " + name; };
        l.add (std::make_unique<AudioParameterBool> (id ("Am"),   nm ("Tremolo"), false));
        l.add (std::make_unique<AudioParameterBool> (id ("Vib"),  nm ("Vibrato"), false));
        l.add (std::make_unique<AudioParameterBool> (id ("Egt"),  nm ("Sustain (EGT)"), true));
        l.add (std::make_unique<AudioParameterBool> (id ("Ksr"),  nm ("Key Scale Rate"), false));
        l.add (std::make_unique<AudioParameterInt>  (id ("Mult"), nm ("Multiple"), 0, 15, 1));
        l.add (std::make_unique<AudioParameterChoice> (id ("Ksl"), nm ("Key Scale Level"), StringArray { "0", "1.5 dB/oct", "3 dB/oct", "6 dB/oct" }, 0));
        l.add (std::make_unique<AudioParameterInt>  (id ("Tl"),   nm ("Total Level"), 0, 63, (op % 2 == 1) ? 63 : 0));
        l.add (std::make_unique<AudioParameterInt>  (id ("Ar"),   nm ("Attack Rate"), 0, 15, 15));
        l.add (std::make_unique<AudioParameterInt>  (id ("Dr"),   nm ("Decay Rate"), 0, 15, 0));
        l.add (std::make_unique<AudioParameterInt>  (id ("Sl"),   nm ("Sustain Level"), 0, 15, 0));
        l.add (std::make_unique<AudioParameterInt>  (id ("Rr"),   nm ("Release Rate"), 0, 15, 7));
        l.add (std::make_unique<AudioParameterChoice> (id ("Wave"), nm ("Waveform"),
            StringArray { "0 Sine", "1 Half sine", "2 Abs sine", "3 Quarter sine", "4 Alternating (OPL3)", "5 Camel (OPL3)", "6 Square (OPL3)", "7 Log saw (OPL3)" }, 0));
    }

    // SNES (S-DSP): registros nativos (fullsnes). Por defecto: cuadrada, gaussiana, ADSR A15 D7 SL7 SR0 (órgano), sin eco
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "snesSource", 1 },  "SNES Source", StringArray { "Square", "Saw", "Sine", "Strings", "Choir", "Bass", "User Sample" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "snesUserRate", 1 }, "SNES User Rate", StringArray { "32 kHz", "16 kHz", "8 kHz" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "snesInterp", 1 },  "SNES Interpolation", StringArray { "Gaussian", "Linear", "None" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "snesEnvMode", 1 }, "SNES Envelope Mode", StringArray { "ADSR", "Direct Gain", "Linear Down", "Exp Down", "Linear Up", "Bent Up" }, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "snesAttack", 1 },       "SNES Attack", 0, 15, 15));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "snesDecay", 1 },        "SNES Decay", 0, 7, 7));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "snesSustainLevel", 1 }, "SNES Sustain Level", 0, 7, 7));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "snesSustainRate", 1 },  "SNES Sustain Rate", 0, 31, 0));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "snesGainRate", 1 },     "SNES Gain Rate", 0, 31, 16));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "snesDirectGain", 1 },   "SNES Direct Gain", 0, 127, 127));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "snesNoise", 1 },        "SNES Noise", false));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "snesNoiseRate", 1 },    "SNES Noise Rate", 0, 31, 28));
    // VxVOL 40 (antes 80, 1.1.0): margen de mezcla como el de los drivers de los juegos. Con 80, una voz a velocidad 100 llega al
    // 36 % del fondo de escala del S-DSP y tres en fase pasan del 100 % y recortan (medido: residuo -54 dBFS con Bass, -32 dBFS
    // con Square); con 40, cinco en fase caben (5 x 0,18 = 0,9). Los presets de fábrica del SNES compensan con outputGain +6 dB
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "snesVolume", 1 },       "SNES Voice Volume", 0, 127, 40));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "snesMainVolume", 1 },   "SNES Main Volume", 0, 127, 127));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "snesVelocity", 1 },     "SNES Velocity", true));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "snesEcho", 1 },         "SNES Echo", false));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "snesEdl", 1 },          "SNES Echo Delay", 0, 15, 5));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "snesEfb", 1 },          "SNES Echo Feedback", -128, 127, 64));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "snesEvol", 1 },         "SNES Echo Volume", -128, 127, 48));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "snesFir", 1 },          "SNES Echo FIR", StringArray { "Flat", "Low-pass" }, 1));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "snesFilter", 1 },       "SNES Output Filter", true));
    // DAC: Hold = retención como un DAC sin sobremuestreo (por defecto, fiel); Smooth = sinc de bajada (quita las imágenes y
    // recorta desde ~12 kHz): embellecimiento opcional
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "snesDac", 1 },          "SNES DAC", StringArray { "Hold", "Smooth" }, 0));
    // Volumen L/R por voz (VxVOLL/VxVOLR): balance y separación entre voces sucesivas (driver de KoniSynth)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "snesPan", 1 },    "SNES Pan", NormalisableRange<float> (-1.0f, 1.0f), 0.0f));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "snesSpread", 1 }, "SNES Spread", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));

    // Pasos 1-32 (17-32 desde la 1.1.0, con sus mismos rangos y defectos: un preset antiguo no los trae y quedan por defecto;
    // con seqLength <= 16 nunca suenan). Los ID de host son hash del ID de texto: añadir no mueve los de 1-16
    for (int i = 1; i <= seqMaxSteps; ++i)
    {
        l.add (std::make_unique<AudioParameterInt>  (ParameterID { "stepNote" + String (i), 1 }, "Step " + String (i) + " Note", -24, 24, 0));
        l.add (std::make_unique<AudioParameterBool> (ParameterID { "stepOn" + String (i), 1 },   "Step " + String (i) + " On", true));
        l.add (std::make_unique<AudioParameterBool> (ParameterID { "stepTie" + String (i), 1 },  "Step " + String (i) + " Tie", false));
    }

    // Controlador MIDI: rango del pitch bend (semitonos) y profundidad de la rueda de modulación (CC 1 -> vibrato a la
    // velocidad del LFO, ±1 semitono con rueda y Mod Wheel al 100 %; funciona aunque el LFO esté apagado)
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "bendRange", 1 },     "Bend Range", 0, 24, 2));
    // MPE (zona inferior: canal 1 maestro, 2-16 miembros): bend, presión y CC74 por nota en el motor Synth
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "mpeOn", 1 },         "MPE", false));
    // Voces del motor Synth: asignación, fase de los osciladores al pulsar y tolerancias (por nota o por tarjeta de voz)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "voiceAssign", 1 },   "Voice Assign", StringArray { "Lowest Free", "Reuse Same Note", "Round Robin" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "oscPhase", 1 },      "Osc Phase", StringArray { "Auto", "Reset", "Free Running", "Random" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "voiceTolerance", 1 }, "Tolerances", StringArray { "Per Note", "Per Voice Card" }, 0));
    // Entrada del filtro limpia: con Drive 0 % la etapa tanh de entrada desaparece (por defecto apagado: carácter de siempre)
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "filterCleanDrive", 1 }, "Filter Clean Drive", false));
    // Saturación por voz (motor Synth, entre filtro y VCA): curva y drive (0 dB = apagada)
    // Triode (1.1.0): al final (los índices guardados no cambian; una automatización ya grabada de la curva se desplaza:
    // índice / (n - 1))
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "voiceSatMode", 1 },  "Voice Sat Mode", StringArray { "Soft", "Diode", "Hard", "Fold", "Triode", "Diode Clipper" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "voiceSatDrive", 1 }, "Voice Sat Drive", NormalisableRange<float> (0.0f, 36.0f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v < 0.05f ? String ("Off") : String (v, 1) + " dB"; }))));
    // Posición de la saturación por voz: tras el filtro (la de siempre) o antes (el filtro suaviza los armónicos que añade)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "voiceSatPos", 1 },   "Voice Sat Position", StringArray { "Post-filter", "Pre-filter" }, 0));
    // Controles generales de la saturación por voz (1.1.0; Dsp/VoiceSaturator.h). Por defecto, transparentes (el sonido de
    // siempre, muestra a muestra): Bias 0 (curvas simétricas), Tone 0 (sin énfasis), Mix 100 %, Output 0 dB
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "voiceSatBias", 1 },   "Voice Sat Bias", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    // Focus (ID voiceSatTone): qué banda satura. En la UI "Focus" con Lows / Even / Highs y no "Tone": el resultado tonal es
    // el inverso del de un mando de tono (Highs suena más oscuro), así que el nombre dice dónde actúa, no cómo suena
    // Texto a valor propio: parsing() toma solo el número y perdía el signo de "Lows" ("Lows 100 %" -> +1, clap-validator
    // param-conversions). "Even" = 0, "Lows N %" = -N/100, "Highs N %" = +N/100; un número suelto se lee como antes
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "voiceSatTone", 1 },   "Voice Sat Focus", NormalisableRange<float> (-1.0f, 1.0f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return std::abs (v) < 0.005f ? String ("Even") : (v < 0.0f ? "Lows " : "Highs ") + String (juce::roundToInt (std::abs (v) * 100.0f)) + " %"; })
                                       .withValueFromStringFunction ([] (const String& text)
            {
                const auto t = text.trim();
                if (t.equalsIgnoreCase ("Even")) return 0.0f;
                const auto lows = t.startsWithIgnoreCase ("Lows"), highs = t.startsWithIgnoreCase ("Highs");
                const auto rest = lows || highs ? t.fromFirstOccurrenceOf (" ", false, false).trim() : t;
                auto v = rest.getFloatValue();
                if (rest.contains ("%")) v /= 100.0f;
                return lows ? -std::abs (v) : highs ? std::abs (v) : v;
            })));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "voiceSatMix", 1 },    "Voice Sat Mix", NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
    // Tensión de placa (B+) del modo Triode: 150-400 V; 350 V por defecto (Koren, figura 1: 12AX7 con 350 V y 150 kΩ)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "voiceSatPlate", 1 },  "Voice Sat Plate", NormalisableRange<float> (150.0f, 400.0f, 1.0f), 350.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (juce::roundToInt (v)) + " V"; }))));
    // Corte del RC del modo Diode Clipper (varía C con R = 2,2 kΩ): 1-20 kHz; 7234 Hz por defecto (Yeh et al.: 2,2 kΩ, 0,01 µF)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "voiceSatClipFreq", 1 }, "Voice Sat Clipper RC", NormalisableRange<float> (1000.0f, 20000.0f, 0.0f, 0.3f), 7234.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v >= 1000.0f ? String (v / 1000.0f, 2) + " kHz" : String (juce::roundToInt (v)) + " Hz"; }))));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "voiceSatOutput", 1 }, "Voice Sat Output", NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return (v > 0.0f ? "+" : "") + String (v, 1) + " dB"; }))));
    // VCA analógico (motor Synth): feedthrough del control ("click"/thump) y fuga con el VCA cerrado (bleed). Off por defecto
    // Feedback (1.1.0): la salida de la voz tras el VCA vuelve al mezclador, como el truco del Minimoog (auriculares ->
    // External In). 0 = apagado (por defecto). Ley del preamplificador del Minimoog desde el formato 27 (Synth.h)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "voiceFeedback", 1 }, "Voice Feedback", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "vcaClick", 1 },      "VCA Click", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "vcaLeak", 1 },       "VCA Leak", NormalisableRange<float> (-100.0f, -30.0f), -100.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v <= -99.5f ? String ("Off") : String (v, 1) + " dB"; }))));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "mpeBendRange", 1 },  "MPE Bend Range", 0, 96, 48));
    // Aftertouch (presión de canal o polifónica, la mayor de las dos): filtro +3 oct, vibrato ±1 st (a la velocidad del LFO 1)
    // y volumen hasta +6 dB, como los faders "After" del Yamaha CS-80
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "atFilter", 1 },  "Aftertouch Filter", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "atVibrato", 1 }, "Aftertouch Vibrato", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "atAmp", 1 },     "Aftertouch Volume", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    // Matriz de modulación del motor Synth (Dsp/ModMatrix.h): 8 ranuras fuente -> destino × cantidad, por voz
    for (int m = 1; m <= ModMatrix::numSlots; ++m)
    {
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mtxSrc" + String (m), 1 }, "Matrix " + String (m) + " Source", ModMatrix::sourceNames(), 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mtxDst" + String (m), 1 }, "Matrix " + String (m) + " Dest", ModMatrix::destinationNames(), 0));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "mtxAmt" + String (m), 1 }, "Matrix " + String (m) + " Amount", NormalisableRange<float> (-1.0f, 1.0f), 0.0f, percent));
    }
    // Random Fade: el valor aleatorio por nota de la matriz se desvanece con la envolvente de filtro (0 = fijo toda la nota)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "mtxRandomFade", 1 }, "Matrix Random Fade", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    // Macros de interpretación (Params/PerfMacros.h): 8 mandos que mueven a la vez los parámetros asignados
    for (int m = 1; m <= 8; ++m)
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "macro" + String (m), 1 }, "Macro " + String (m),
                                                      NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "modWheelDepth", 1 }, "Mod Wheel Depth", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));

    // Echo de cinta. Feedback > 100 % = autooscilación acotada por la saturación del lazo.
    // Tone: pasa-bajos en el lazo; Wow: modulación del tiempo (wow 0,5 Hz ±2 ms + flutter 6,3 Hz ±0,15 ms a 100 %)
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "echoOn", 1 },       "Echo On", false));
    // Modo (1.1.0): Tape, el de siempre (por defecto: los presets no cambian); BBD, línea de bucket brigade analógica con sus
    // filtros (Effects/BbdDelay.h): Time de 25 a 640 ms, Tone = corte de los filtros, Wow modula el reloj
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "echoMode", 1 },   "Echo Mode", StringArray { "Tape", "BBD" }, 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "echoTime", 1 },     "Echo Time",     skewed (10.0f, 1000.0f, 250.0f), 350.0f, millis));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "echoFeedback", 1 }, "Echo Feedback", NormalisableRange<float> (0.0f, 1.1f), 0.4f, percent));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "echoMix", 1 },      "Echo Mix",      NormalisableRange<float> (0.0f, 1.0f), 0.35f, percent));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "echoTone", 1 },     "Echo Tone",     skewed (800.0f, 12000.0f, 3000.0f), 4500.0f, freq));
    // Sync del eco a figuras musicales (D = con puntillo, T = tresillo); Free = Echo Time en ms. Máximo 1000 ms
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "echoSync", 1 },     "Echo Sync",
        StringArray { "Free", "1/4", "1/8D", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "echoWow", 1 },      "Echo Wow",      NormalisableRange<float> (0.0f, 1.0f), 0.3f, percent));
    // Ping-Pong: las repeticiones alternan entre izquierda y derecha (entrada sumada a mono a la línea izquierda; cada línea
    // realimenta a la otra). Apagado por defecto: los presets anteriores suenan igual
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "echoPingPong", 1 }, "Echo Ping-Pong", false));

    // Reverb de placa (Dattorro 1997, ver struct PlateReverb). Se conservan los ID ambient* por compatibilidad de presets.
    auto rt60 = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return String (v, v < 10.0f ? 2 : 1) + " s"; }), true); // en segundos: "900 ms" = 0,9 s (antes, 900 -> 30 s)
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "ambientOn", 1 },       "Reverb On", false));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ambientSize", 1 },     "Reverb Size", NormalisableRange<float> (0.0f, 1.0f), 0.6f, percent));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ambientMix", 1 },      "Reverb Mix",  NormalisableRange<float> (0.0f, 1.0f), 0.3f, percent));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "reverbDecay", 1 },     "Reverb Decay", skewed (0.2f, 30.0f, 3.0f), 2.5f, rt60));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "reverbPredelay", 1 },  "Reverb Predelay", skewed (0.0f, 250.0f, 40.0f), 10.0f, millis));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "reverbDiffusion", 1 }, "Reverb Diffusion", NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "reverbDamp", 1 },      "Reverb Damp", skewed (500.0f, 20000.0f, 4000.0f), 9000.0f, freq));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "reverbTone", 1 },      "Reverb Tone", skewed (500.0f, 20000.0f, 4000.0f), 16000.0f, freq));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "reverbMod", 1 },       "Reverb Mod",  NormalisableRange<float> (0.0f, 2.0f), 1.0f, percent));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "reverbWidth", 1 },     "Reverb Width", NormalisableRange<float> (0.0f, 1.5f), 1.0f, percent));
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "reverbFreeze", 1 },    "Reverb Freeze", false));

    // Oscilador complejo (estilo Buchla 259): oscilador modulador -> FM lineal (atraviesa cero), AM/ring y Timbre
    // del principal; wavefolder (Timbre) con Symmetry; sync duro del principal al modulador.
    auto ratio = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return String (v, 3) + "x"; }));
    auto index = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return "I " + String (v, 2); }));
    auto bipolar = parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return String (roundToInt (v * 100.0f)) + " %"; }));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "complexOn", 1 },  "Complex On", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "modWave", 1 },    "Mod Wave", StringArray { "Sine", "Triangle", "Saw Up", "Saw Down", "Square", "Tri-Saw (Minimoog)", "Saw+Pulse (Prophet 5)", "Saw+Tri (Prophet 5)", "Tri+Pulse (Prophet 5)", "Saw+Tri+Pulse (Prophet 5)", "Saw+Pulse 1:1 (Juno-106)" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "modRatio", 1 },   "Mod Ratio", skewed (0.125f, 16.0f, 1.0f), 1.0f, ratio));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "fmIndex", 1 },    "FM Index",  skewed (0.0f, 10.0f, 2.0f), 0.0f, index));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "amDepth", 1 },    "AM Depth",  NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "timbre", 1 },     "Timbre",    NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "symmetry", 1 },   "Symmetry",  NormalisableRange<float> (-1.0f, 1.0f), 0.0f, percent)); // -100 .. +100 %
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "timbreMod", 1 },  "Timbre Mod", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "modSync", 1 },    "Mod Sync", false));
    // Pasa-bajos de un polo sobre el modulador del Complex (interno, Osc 2 u Osc 3) antes de la FM y la AM: arriba del todo,
    // apagado (sin efecto, bit a bit)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "modLp", 1 },      "Mod LP", skewed (20.0f, 20000.0f, 1000.0f), 20000.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v >= 19999.0f ? String ("Off") : v >= 1000.0f ? String (v / 1000.0f, 2) + " kHz" : String (roundToInt (v)) + " Hz"; }), false, true)));
    // Fase de Osc 1 al empezar la nota, con el modulador en 0: por debajo de 0, Free (la de siempre: al azar con Drift). Los 10
    // pasos de Free son un tope de 7 px en la perilla
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "modPhase", 1 },   "Mod Phase", NormalisableRange<float> (-10.0f, 360.0f, 1.0f), -10.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v < 0.0f ? String ("Free") : String (roundToInt (v)) + String::charToString ((juce_wchar) 0xb0); }))));
    // Modulador interno a una frecuencia fija en Hz en vez de Ratio. 0,25-7040 Hz: los dos rangos del modulador del Buchla 259e
    // (0,25-64 Hz y 27-7040 Hz, manual del 259e)
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "modFixed", 1 },   "Mod Fixed", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "modFixedHz", 1 }, "Mod Fixed Freq", skewed (0.25f, 7040.0f, 220.0f), 220.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v >= 1000.0f ? String (v / 1000.0f, 3) + " kHz" : String (v, v < 10.0f ? 2 : 1) + " Hz"; }))));
    // Plegador: el senoidal de siempre o el del Buchla 259 (Dsp/Buchla259.h), y si pliega la suma del unísono o cada voz
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "foldModel", 1 },  "Fold Model", StringArray { "Sine", "Buchla 259" }, 0));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "foldPerVoice", 1 }, "Fold Per Voice", false));

    // Osc 2 en modo Wavetable (osc2Wave = Wavetable): su propia tabla (las incluidas o un fichero, ruta osc2WtPath en el
    // estado), independiente de la de la fuente Wavetable, como su sample, y su posición en ella
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "osc2WtPosition", 1 }, "Osc2 WT Position", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "osc2WtTable", 1 },    "Osc2 Wavetable",
        StringArray { "None", "Basic Shapes", "PWM Sweep", "Harmonic Sweep", "Sync Sweep", "Formant Sweep", "Glottal (LF)", "User File" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "osc2WtBreath", 1 },   "Osc2 WT Breath", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));

    // Osc 3: un oscilador completo, como Osc 2 (subLevel es su nivel). Por defecto, la cuadrada al 50 % una octava por debajo: el
    // sub de siempre. f3 = f1 · 2^(osc3Octave + (semi + fine/100)/12): Oct -2..+2 y Semi -12..+12 cubren de -3 a +3 octavas,
    // como Osc 2 (en la 1.0.0-beta, Semi ±24 sobre una base de -1 o -2 octavas: de -4 a +1).
    // Sus Wavetable (tabla propia, osc3WtTable, fichero osc3WtPath) y Sample (fichero propio, osc3SamplePath) son fuentes con su
    // nivel (osc3WtLevel, osc3SampleLevel) desde el formato 8, como en Osc 2
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "osc3Wave", 1 }, "Osc3 Wave", StringArray { "Sine", "Triangle", "Saw Up", "Saw Down", "Square", "Tri-Saw (Minimoog)", "Saw+Pulse (Prophet 5)", "Saw+Tri (Prophet 5)", "Tri+Pulse (Prophet 5)", "Saw+Tri+Pulse (Prophet 5)", "Saw+Pulse 1:1 (Juno-106)", "Super Saw (JP-8000)" }, 4));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "osc3Semi", 1 }, "Osc3 Semi", -12, 12, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "osc3Fine", 1 }, "Osc3 Fine", NormalisableRange<float> (-50.0f, 50.0f), 0.0f,
                                                   parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " ct"; }))));

    // Ancho de pulso propio de Osc 2 y Osc 3 (formato 27): antes Osc 2 usaba pulseWidth (el de Osc 1) y Osc 3 iba siempre al
    // 50 %. Los presets y estados anteriores copian pulseWidth en osc2PulseWidth (suenan igual); osc3PulseWidth, 50 %
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "osc2PulseWidth", 1 }, "Osc2 Pulse Width", NormalisableRange<float> (0.05f, 0.95f), 0.5f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "osc3PulseWidth", 1 }, "Osc3 Pulse Width", NormalisableRange<float> (0.05f, 0.95f), 0.5f, percent));
    // Osc 3 sin teclado y en registro bajo (formato 27), como OSC 3 CONTROL y el rango LO del Minimoog: Fixed = tono fijo
    // respecto a C4 (Oct, Semi y Fine lo mueven; no sigue a la nota ni al glide); Low = 4 octavas abajo (LFO audible y
    // modulador lento). Por defecto, el de siempre
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "osc3Keyboard", 1 }, "Osc3 Keyboard", StringArray { "Track", "Fixed" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "osc3Range", 1 },    "Osc3 Range",    StringArray { "Audio", "Low" }, 0));
    // Forma del triángulo por oscilador (Dsp/OscillatorCore.h, shapeTriangle): asimetría (armónicos pares) y redondeo de las
    // puntas (impares más bajos). 0 % = triángulo ideal de siempre; Sym 50-60 % y Round 0-20 % = el medido en dos Minimoog Model D a través del filtro
    // (su etapa tanh ya redondea las puntas; con el filtro apagado, Round 30-50 %)
    for (const auto* o : { "osc1", "osc2", "osc3" })
    {
        const auto n = String (o).replace ("osc", "Osc");
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { String (o) + "TriSym", 1 },   n + " Tri Symmetry", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { String (o) + "TriRound", 1 }, n + " Tri Round",    NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    }

    // Unísono propio de Osc 2 y Osc 3 (como unisonVoices / Detune / Spread de Osc 1, mismos rangos y valores por defecto): solo
    // la forma del oscilador; su Wavetable y su Sample no se multiplican (tampoco en Osc 1). 1 voz = la ruta de siempre
    for (const auto* o : { "osc2", "osc3" })
    {
        const auto n = String (o).replace ("osc", "Osc");
        l.add (std::make_unique<AudioParameterInt>   (ParameterID { String (o) + "UnisonVoices", 1 }, n + " Unison Voices", 1, 7, 1));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { String (o) + "UnisonDetune", 1 }, n + " Unison Detune", NormalisableRange<float> (0.0f, 50.0f), 12.0f, cents));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { String (o) + "UnisonSpread", 1 }, n + " Unison Spread", NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent));
    }

    // Mute de las fuentes del segundo grupo de pestañas (Osc 2 | Osc 3 | Noise), como osc1Mute, wtMute, sampleMute y stringMute
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "osc2Mute", 1 },  "Osc2 Mute", false));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "osc3Mute", 1 },  "Osc3 Mute", false));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "noiseMute", 1 }, "Noise Mute", false));

    // Modulador del Complex Oscillator: el interno (Mod Wave, Ratio), Osc 2 / Osc 3 tal como suenan (afinación, forma), el ruido
    // de la voz con su color (Noise) o el Wavetable o el Sample de la familia de Osc 2 / Osc 3 (formato 8). Noise y las cuatro
    // últimas, añadidas al final en la 1.0.1: las automatizaciones grabadas cambian
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "complexModSource", 1 }, "Complex Mod Source",
        StringArray { "Internal", "Osc 2", "Osc 3", "Noise", "Osc 2 WT", "Osc 2 Sample", "Osc 3 WT", "Osc 3 Sample" }, 0));

    // Osc 2 en modo Sample (osc2Wave = Sample): mismos controles que la fuente Sample, con su propio fichero (osc2SamplePath) y
    // la afinación, la deriva, el nivel y el Mute de Osc 2
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "osc2SampleRoot", 1 },  "Osc2 Sample Root", 0, 127, 60, noteName));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "osc2SampleStart", 1 }, "Osc2 Sample Start", NormalisableRange<float> (0.0f, 0.99f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "osc2SampleLoop", 1 },  "Osc2 Sample Loop", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "osc2SampleLength", 1 }, "Osc2 Sample Length", skewed (0.0f, 2000.0f, 150.0f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v < 0.5f ? String ("Full") : String (roundToInt (v)) + " ms"; }))));

    // Sample propio de cada motor de consola, con su fichero (dpcmSamplePath, mdSamplePath, snesSamplePath, n64SamplePath): hasta
    // la 1.0.0 usaban el de la fuente Sample del Synth. El DPCM no tiene Root (la tecla elige la tasa) y su bucle es chipDpcmLoop
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "dpcmSampleStart", 1 }, "8-Bit/DPCM User Sample Start", NormalisableRange<float> (0.0f, 0.99f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "dpcmSampleLength", 1 }, "8-Bit/DPCM User Sample Length", skewed (0.0f, 2000.0f, 150.0f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v < 0.5f ? String ("Full") : String (roundToInt (v)) + " ms"; }))));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "mdSampleRoot", 1 }, "MD Sample Root", 0, 127, 60, noteName));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "mdSampleStart", 1 }, "MD Sample Start", NormalisableRange<float> (0.0f, 0.99f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "mdSampleLoop", 1 }, "MD Sample Loop", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "mdSampleLength", 1 }, "MD Sample Length", skewed (0.0f, 2000.0f, 150.0f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v < 0.5f ? String ("Full") : String (roundToInt (v)) + " ms"; }))));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "snesSampleRoot", 1 }, "SNES Sample Root", 0, 127, 60, noteName));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "snesSampleStart", 1 }, "SNES Sample Start", NormalisableRange<float> (0.0f, 0.99f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "snesSampleLoop", 1 }, "SNES Sample Loop", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "snesSampleLength", 1 }, "SNES Sample Length", skewed (0.0f, 2000.0f, 150.0f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v < 0.5f ? String ("Full") : String (roundToInt (v)) + " ms"; }))));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "n64SampleRoot", 1 }, "N64 Sample Root", 0, 127, 60, noteName));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "n64SampleStart", 1 }, "N64 Sample Start", NormalisableRange<float> (0.0f, 0.99f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "n64SampleLoop", 1 }, "N64 Sample Loop", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "n64SampleLength", 1 }, "N64 Sample Length", skewed (0.0f, 2000.0f, 150.0f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v < 0.5f ? String ("Full") : String (roundToInt (v)) + " ms"; }))));

    // Osc 3 con las mismas opciones que Osc 2 (1.0.1): sync duro a Osc 1, tabla propia en modo Wavetable (ruta osc3WtPath en el
    // estado) con su posición, y fichero propio en modo Sample (osc3SamplePath) con su región. Con la afinación, el nivel
    // (subLevel) y el Mute de Osc 3. Por defecto apagados: sin cambio de sonido
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "osc3Sync", 1 },       "Osc3 Sync", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "osc3WtPosition", 1 }, "Osc3 WT Position", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "osc3WtTable", 1 },    "Osc3 Wavetable",
        StringArray { "None", "Basic Shapes", "PWM Sweep", "Harmonic Sweep", "Sync Sweep", "Formant Sweep", "Glottal (LF)", "User File" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "osc3WtBreath", 1 },   "Osc3 WT Breath", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "osc3SampleRoot", 1 },  "Osc3 Sample Root", 0, 127, 60, noteName));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "osc3SampleStart", 1 }, "Osc3 Sample Start", NormalisableRange<float> (0.0f, 0.99f), 0.0f, percent));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "osc3SampleLoop", 1 },  "Osc3 Sample Loop", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "osc3SampleLength", 1 }, "Osc3 Sample Length", skewed (0.0f, 2000.0f, 150.0f), 0.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v < 0.5f ? String ("Full") : String (roundToInt (v)) + " ms"; }))));

    // MT-32: tamaño de la cola de eventos MIDI de Munt (Engines/Mt32.h). 1024 es el de Munt (globals.h,
    // DEFAULT_MIDI_EVENT_QUEUE_SIZE); 4096 da margen a flujos muy densos (ráfagas de CC o aftertouch por encima de unos
    // 1300 mensajes/s, el ritmo del cable MIDI emulado). Con la cola llena, el evento se ejecuta sin cola y una nota que
    // necesite cortar otra puede perderse. Cambiarlo reconstruye la máquina (los patches cargados por SysEx se pierden)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mt32Queue", 1 }, "MT-32 MIDI Queue", StringArray { "512", "1024", "2048", "4096" }, 1)); // hasta el formato 8: { 1024, 4096 } (PresetManager::mt32QueueFromFormat8)

    // Bloque Noise del Synth (Engines/Synth.h, prepareNoise / shapeNoise). Por defecto, todo neutro: suena como antes
    // Tone: -100 % oscuro (pasa-bajos de 1 polo hasta 50 Hz) .. +100 % brillante (pasa-altos de 1 polo hasta 5 kHz), con el nivel
    // audible compensado; en Crackle, la densidad de chasquidos (2 a 2000 por segundo)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "noiseTone", 1 }, "Noise Tone", NormalisableRange<float> (-1.0f, 1.0f), 0.0f, percent));
    // Band: paso banda resonante en la nota × 2^(st/12) (de -24 a +36 st); el tope inferior (-25) es Off
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "noiseBand", 1 }, "Noise Band", NormalisableRange<float> (-25.0f, 36.0f), -25.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v < -24.5f ? String ("Off") : (v > 0.05f ? "+" : "") + String (v, 1) + " st"; }))));
    // Width: Q del paso banda (0,5 ancho .. 30 casi un silbido)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "noiseWidth", 1 }, "Noise Width", skewed (0.5f, 30.0f, 4.0f), 2.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return "Q " + String (v, v < 10.0f ? 2 : 1); }))));
    // Envolvente propia del ruido: ataque lineal y caída exponencial (Decay = tiempo hasta -60 dB); Decay en el tope = Off (sin
    // caída propia: sigue a la envolvente de amplitud)
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "noiseAttack", 1 }, "Noise Attack", skewed (0.0f, 5.0f, 0.3f), 0.0f, seconds));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "noiseDecay", 1 }, "Noise Decay", skewed (0.001f, 10.0f, 0.5f), 10.0f,
        parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v >= 9.99f ? String ("Off") : v < 0.01f ? String (v * 1000.0f, 1) + " ms" : v < 1.0f ? String (roundToInt (v * 1000.0f)) + " ms"
                                                                                              : String (v, 2) + " s"; }), true, true)));
    // Path: el ruido entra antes del filtro (como siempre) o se suma después (siseo brillante en un patch oscuro)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "noisePath", 1 }, "Noise Path", StringArray { "Pre Filter", "Post Filter" }, 0));

    // Familias de Osc 2 y Osc 3 (formato 8): su Wavetable y su Sample, fuentes con nivel y Mute propios que siguen la afinación,
    // la fase, la deriva y el sync de su oscilador (Engines/Synth.h, renderMonoSources)
    for (const auto* o : { "osc2", "osc3" })
    {
        const auto n = String (o).replace ("osc", "Osc");
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { String (o) + "WtLevel", 1 },     n + " WT Level", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { String (o) + "SampleLevel", 1 }, n + " Sample Level", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { String (o) + "WtMute", 1 },      n + " WT Mute", false));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { String (o) + "SampleMute", 1 },  n + " Sample Mute", false));
    }

    // MT-32: retardo del cable MIDI emulado por Munt (MIDIDelayMode: IMMEDIATE, DELAY_SHORT_MESSAGES_ONLY, DELAY_ALL). Por
    // defecto el de Munt (Short Messages): los mensajes cortos llegan al ritmo de un cable de 31 250 baudios y el SysEx al instante
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mt32MidiDelay", 1 }, "MT-32 MIDI Delay", StringArray { "Off", "Short Messages", "All" }, 1));

    // Gravis UltraSound (Engines/Gus.h): modelo (acota la RAM), RAM de la tarjeta, voces activas del GF1 (frecuencia de salida),
    // teclado como el MT-32 (Keys con el programa del panel / Rhythm) y Multi (16 canales GM)
    // Años en el texto (solo el texto: los índices no cambian): Classic 1992, MAX 1994 (Wikipedia, "Gravis Ultrasound"; museo
    // de York y Computer History Museum) y Extreme 1996 (Wikipedia; DOS Days da 1995 para VIP / ViperMAX / Extreme)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "gusModel", 1 }, "GUS Model", StringArray { "Classic (1992)", "MAX (1994)", "Extreme (1996)" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "gusRam", 1 }, "GUS RAM", StringArray { "256 KB", "512 KB", "768 KB", "1 MB" }, 3));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "gusVoices", 1 }, "GUS Voices", 14, 32, 24,
        AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int)
            { return String (v) + " (" + String (1.0e6 / (1.619695497 * v) / 1000.0, 1) + " kHz)"; })));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "gusMode", 1 }, "GUS Keys", StringArray { "Program", "Rhythm" }, 0));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "gusMulti", 1 }, "GUS Multitimbral", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "gusProgram", 1 }, "GUS Program", [] { StringArray names; for (int k = 0; k < 128; ++k)
        names.add (String (k + 1) + " - " + GeneralMidi::programName (k)); return names; }(), 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "gusPatchBits", 1 }, "GUS Patch Bits", StringArray { "8-bit", "16-bit" }, 0));
    // ULTRAMID (fiel): la tabla de ULTRAMID.INI para la RAM elegida, también sus silencios ("blank"); All patches (no lo hacía
    // el aparato): cada programa con su propio patch, sin límite de RAM
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "gusLibrary", 1 }, "GUS Library", StringArray { "ULTRAMID", "All patches" }, 0));

    // MT-32: los botones PART 1-5, VOLUME y MASTER VOLUME del panel del aparato. Parámetros nuevos (1.1.0) en vez de ampliar
    // mt32Mode (Part / Rhythm): así los presets, los proyectos y las automatizaciones grabadas no cambian de significado.
    //  - mt32Part: la parte que toca el teclado con Keys = Part (parte n = canal MIDI n + 1, la asignación de fábrica 2-9).
    //  - mt32PartVolume: el volumen de esa parte (o del ritmo), 0-100 como en el LCD; se envía como CC 7 = v · 127 / 100. 80 =
    //    el de arranque (CC 7 = 102 -> 102 · 100 / 127 = 80,3 -> 80: Part::setVolume, Synth::open).
    //  - mt32MasterVolume: MASTER VOLUME del área de sistema (dirección 10 00 16, Structures.h MemParams::System), 0-100;
    //    100 = el de arranque (Synth.cpp DEFAULT_MASTER_VOLUME, "Confirmed")
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "mt32Part", 1 }, "MT-32 Part", 1, 5, 1));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "mt32PartVolume", 1 }, "MT-32 Part Volume", 0, 100, 80));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "mt32MasterVolume", 1 }, "MT-32 Master Volume", 0, 100, 100));

    // SNES: Clean Mix (1.1.0). Apagado = el S-DSP tal cual: recorta a 16 bits al sumar las voces, en el eco y a la salida, y la
    // suma de los 7 primeros taps del FIR da la vuelta (fullsnes). Encendido: las mismas sumas sin recorte ni desbordamiento.
    // Más limpio que el aparato: opción apagada por defecto (principio 1)
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "snesCleanMix", 1 }, "SNES Clean Mix", false));

    // Edición del sample del Synth (1.1.0), para la fuente Sample, Osc 2 y Osc 3 en modo Sample (diálogo Edit Sample...). Todo
    // apagado o neutro por defecto: suena igual que antes, bit a bit.
    //  - Fine: afinación fina en cents; Keytrack apagado: suena siempre a su Root (el vibrato, el bend y la deriva siguen).
    //  - Reverse: el fichero al revés; Start, Length y los puntos de bucle se cuentan en el sentido en que suena.
    //  - Fade In / Fade Out: rampas lineales sobre el propio sample (ms del fichero) desde Start y hasta el final sin bucle.
    //  - Normalize: la región que suena (Start..Length o hasta el final) a pico 1. El fichero ya se normaliza entero al cargarlo.
    //  - Loop Start / Loop End: bucle propio (fracción del fichero); 0 y 100 % = el de siempre (el del formato, o Start-final).
    //  - Loop X-Fade: fundido lineal de la vuelta, con el tramo anterior al comienzo del bucle; Ping-Pong: ida y vuelta.
    //  - Keep Length: cambia el tono sin cambiar la duración (WSOLA en tiempo real, sin latencia ni memoria extra)
    for (const auto* pre : { "sample", "osc2Sample", "osc3Sample" })
    {
        const String id (pre), nm (id == "sample" ? "Sample " : id == "osc2Sample" ? "Osc2 Sample " : "Osc3 Sample ");
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "Fine", 1 },       nm + "Fine", NormalisableRange<float> (-100.0f, 100.0f), 0.0f, cents));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { id + "Keytrack", 1 },   nm + "Keytrack", true));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { id + "Reverse", 1 },    nm + "Reverse", false));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "FadeIn", 1 },     nm + "Fade In", skewed (0.0f, 2000.0f, 150.0f), 0.0f, millis));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "FadeOut", 1 },    nm + "Fade Out", skewed (0.0f, 2000.0f, 150.0f), 0.0f, millis));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { id + "Normalize", 1 },  nm + "Normalize", false));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "LoopStart", 1 },  nm + "Loop Start", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "LoopEnd", 1 },    nm + "Loop End", NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "LoopXfade", 1 },  nm + "Loop X-Fade", skewed (0.0f, 500.0f, 50.0f), 0.0f, millis));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { id + "PingPong", 1 },   nm + "Ping-Pong", false));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { id + "KeepLength", 1 }, nm + "Keep Length", false));
    }

    // Minimoog Model D (motor 17): los mandos del panel con la posición del dial; MinimoogLaw (arriba) da su efecto
    {
        auto dial = [] (std::function<String (float)> what)
        {
            return parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([what] (float v, int)
                { return String (v, 1) + (what ? " (" + what (v) + ")" : String()); }));
        };
        auto secs = [] (double t) { return t < 1.0 ? String (roundToInt (t * 1000.0)) + " ms" : String (t, 2) + " s"; };
        auto stSign = [] (float v) { return (v > 0.0f ? "+" : "") + String (v, 2) + " st"; };
        const auto plain = dial ({});
        const auto timeDial = dial ([secs] (float v) { return secs (MinimoogLaw::contourTau (v)); });
        const StringArray ranges { "Lo", "32'", "16'", "8'", "4'", "2'" };
        const StringArray waves12 { "Triangle", "Tri-Saw", "Saw", "Square", "Wide Pulse", "Narrow Pulse" };
        const StringArray waves3 { "Triangle", "Reverse Saw", "Saw", "Square", "Wide Pulse", "Narrow Pulse" };
        // Tres modelos, en orden cronológico (fijados antes de la primera versión publicada: no se añaden más en medio)
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mmModel", 1 }, "Minimoog Model",
            StringArray { "Model C (1970 prototype)", "Model D (1970)", "Model D (1978)" }, 1));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mmTune", 1 }, "Minimoog Tune",
            NormalisableRange<float> (-MinimoogLaw::tuneRange, MinimoogLaw::tuneRange), 0.0f,
            parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([stSign] (float v, int) { return stSign (v); }))));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mmGlide", 1 }, "Minimoog Glide", NormalisableRange<float> (0.0f, 10.0f), 0.0f,
            dial ([secs] (float v) { return secs (MinimoogLaw::glideTau (v)); })));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mmModMix", 1 }, "Minimoog Modulation Mix", NormalisableRange<float> (0.0f, 10.0f), 0.0f, plain));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { "mmOscMod", 1 }, "Minimoog Oscillator Modulation", false));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { "mmOsc3Ctrl", 1 }, "Minimoog Osc 3 Control", true));
        for (int o = 1; o <= 3; ++o)
        {
            const String n (o), nm ("Minimoog Osc " + n + " ");
            l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mmRange" + n, 1 }, nm + "Range", ranges, 3));
            if (o > 1)
                l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mmFreq" + n, 1 }, nm + "Frequency",
                    NormalisableRange<float> (-MinimoogLaw::freqRange, MinimoogLaw::freqRange), 0.0f,
                    parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([stSign] (float v, int) { return stSign (v); }))));
            l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mmWave" + n, 1 }, nm + "Waveform", o == 3 ? waves3 : waves12, 2));
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mmVol" + n, 1 }, nm + "Volume", NormalisableRange<float> (0.0f, 10.0f), 10.0f, plain));
            l.add (std::make_unique<AudioParameterBool>  (ParameterID { "mmOn" + n, 1 }, nm + "On", o == 1));
        }
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mmExt", 1 }, "Minimoog External Input Volume", NormalisableRange<float> (0.0f, 10.0f), 0.0f, plain));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { "mmExtOn", 1 }, "Minimoog External Input On", false));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mmNoise", 1 }, "Minimoog Noise Volume", NormalisableRange<float> (0.0f, 10.0f), 0.0f, plain));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { "mmNoiseOn", 1 }, "Minimoog Noise On", false));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mmNoiseColor", 1 }, "Minimoog Noise Color", StringArray { "White", "Pink" }, 0));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { "mmFilterMod", 1 }, "Minimoog Filter Modulation", false));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { "mmKbd1", 1 }, "Minimoog Keyboard Control 1", false));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { "mmKbd2", 1 }, "Minimoog Keyboard Control 2", false));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mmCutoff", 1 }, "Minimoog Cutoff Frequency", NormalisableRange<float> (-5.0f, 5.0f), 0.0f,
            dial ([] (float v) { return String (roundToInt (MinimoogLaw::cutoffHz (v))) + " Hz"; })));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mmEmphasis", 1 }, "Minimoog Emphasis", NormalisableRange<float> (0.0f, 10.0f), 0.0f, plain));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mmContour", 1 }, "Minimoog Amount of Contour", NormalisableRange<float> (0.0f, 10.0f), 5.0f, plain));
        for (const auto* pre : { "mmF", "mmL" })
        {
            const String id (pre), nm (id == "mmF" ? "Minimoog Filter " : "Minimoog Loudness ");
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "Attack", 1 },  nm + "Attack Time", NormalisableRange<float> (0.0f, 10.0f), 0.0f,
                dial ([secs] (float v) { return secs (MinimoogLaw::attackTime (v)); })));
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "Decay", 1 },   nm + "Decay Time", NormalisableRange<float> (0.0f, 10.0f), 4.0f, timeDial));
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "Sustain", 1 }, nm + "Sustain Level", NormalisableRange<float> (0.0f, 10.0f), id == "mmF" ? 5.0f : 10.0f, plain));
        }
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mmVolume", 1 }, "Minimoog Volume", NormalisableRange<float> (0.0f, 10.0f), 8.0f, plain));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { "mmMainOn", 1 }, "Minimoog Main Output", true));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { "mmA440", 1 }, "Minimoog A-440", false));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { "mmGlideOn", 1 }, "Minimoog Glide Switch", false));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { "mmDecayOn", 1 }, "Minimoog Decay Switch", false));
        // Lo que no está en el panel: la salida devuelta a EXTERNAL INPUT (el cable del truco de la realimentación) y la deriva
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { "mmFeedback", 1 }, "Minimoog Output Feedback", false));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mmDrift", 1 }, "Minimoog Drift", NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
        // Poly (1.2.1, apagado por defecto): varias voces completas, cada una con sus 3 osciladores, filtro y contornos. El
        // Model D es monofónico; 6 voces por defecto, las del Memorymoog (Moog, 1982: 6 voces de 3 osciladores)
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { "mmPoly", 1 }, "Minimoog Poly", false, twoModes ("Mono", "Poly")));
        l.add (std::make_unique<AudioParameterInt>   (ParameterID { "mmVoices", 1 }, "Minimoog Voices", 2, 16, 6));
    }
    AelitaParams::addTo (l); // Aelita (motor 19; Params/AelitaParams.h)
    AlisaParams::addTo (l);  // Alisa 1377 y 1387 (motor 20; Params/AlisaParams.h)
    BassStationParams::addTo (l); // Novation Bass Station Rack (motor 21; Params/BassStationParams.h)
    // DDSP Neural Network (motor 18; Engines/Ddsp.h). Los rótulos de registro, color y técnica los declara el modelo cargado:
    // aquí son ranuras numeradas
    {
        auto unit = [] (const char* suffix, int decimals)
        {
            const String u (suffix);
            return parsing (AudioParameterFloatAttributes().withStringFromValueFunction ([u, decimals] (float v, int)
                { return (decimals == 0 ? String (roundToInt (v)) : String (v, decimals)) + u; }));
        };
        auto character = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v < 0.02f ? String ("Typical") : std::abs (v - 1.0f) < 0.02f ? String ("Average") : v > 1.98f ? String ("Generic") : String (v, 2); })
            .withValueFromStringFunction ([] (const String& t)
            { const auto s = t.trim(); return s.startsWithIgnoreCase ("T") ? 0.0f : s.startsWithIgnoreCase ("A") ? 1.0f : s.startsWithIgnoreCase ("G") ? 2.0f : s.getFloatValue(); });
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspFamily", 1 }, "DDSP Family", StringArray { "Voices", "Strings", "Brass", "Woodwinds", "Saxophones" }, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspRegister", 1 }, "DDSP Register", StringArray { "1", "2", "3", "4", "5" }, 0));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspCharacter", 1 }, "DDSP Character", NormalisableRange<float> (0.0f, 2.0f), 1.0f, character));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspRegisterB", 1 }, "DDSP Register B", StringArray { "1", "2", "3", "4", "5" }, 1));
        l.add (std::make_unique<AudioParameterBool> (ParameterID { "ddspAutoReg", 1 }, "DDSP Auto by pitch", false));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspRegBlend", 1 }, "DDSP Register Blend", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspRangeGuard", 1 }, "DDSP Out of Range", StringArray { "Off", "Warn", "Fold Octave" }, 1));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspColorFrom", 1 }, "DDSP Colour From", StringArray { "1", "2", "3", "4", "5", "6" }, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspColorTo", 1 }, "DDSP Colour To", StringArray { "1", "2", "3", "4", "5", "6" }, 3));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspColorMorph", 1 }, "DDSP Colour Morph", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspColorModSrc", 1 }, "DDSP Colour Mod Source", StringArray { "Off", "LFO", "Mod Wheel", "Aftertouch", "Velocity", "Note Random" }, 0));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspColorModDepth", 1 }, "DDSP Colour Mod Depth", NormalisableRange<float> (-1.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspColorModRate", 1 }, "DDSP Colour Mod Rate", skewed (0.02f, 8.0f, 0.4f), 0.3f, hertz));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspColorLfoMode", 1 }, "DDSP Colour LFO Mode", StringArray { "Per Voice", "Global" }, 0));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspColorSlew", 1 }, "DDSP Colour Slew", NormalisableRange<float> (0.0f, 500.0f), 40.0f, millis));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspColorKeyTrack", 1 }, "DDSP Colour Key Track", NormalisableRange<float> (-1.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterBool> (ParameterID { "ddspRandomVowel", 1 }, "DDSP Random Vowel", false));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspConsonant", 1 }, "DDSP Consonant", StringArray { "Off", "Random", "M", "L", "R", "S", "F", "P", "B", "D" }, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspSolfege", 1 }, "DDSP Solfege", StringArray { "Off", "Do Re Mi", "Tonal Do" }, 0));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspConsonantAmount", 1 }, "DDSP Consonant Amount", NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
        // Lyrics: el texto y sus correcciones son propiedades del estado (ddspLyricsProp en KoniSynth.cpp)
        l.add (std::make_unique<AudioParameterBool> (ParameterID { "ddspLyricsOn", 1 }, "DDSP Lyrics", false));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspLyricsLanguage", 1 }, "DDSP Lyrics Pronunciation",
                                                       StringArray { "Latin", "Classical Latin", "Spanish", "As Written" }, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspLyricsUnit", 1 }, "DDSP Lyrics Each Key Sings",
                                                       StringArray { "Syllable", "Word", "Phrase" }, 0));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspLyricsSpeed", 1 }, "DDSP Lyrics Speed",
                                                      skewed (0.5f, 12.0f, 4.0f), 4.0f, unit (" /s", 1)));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspLyricsOrder", 1 }, "DDSP Lyrics Order",
                                                       StringArray { "In Order", "Random Syllable", "Random Word" }, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspLyricsLegato", 1 }, "DDSP Lyrics Legato Notes",
                                                       StringArray { "Next", "Hold" }, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspLyricsEnd", 1 }, "DDSP Lyrics At The End",
                                                       StringArray { "Loop", "Hold", "Stop" }, 0));
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "ddspLyricsLine", 1 }, "DDSP Lyrics Line", 1, 32, 1));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspTechA", 1 }, "DDSP Tech A", StringArray { "1", "2", "3", "4", "5", "6" }, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspTechB", 1 }, "DDSP Tech B", StringArray { "1", "2", "3", "4", "5", "6" }, 2));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspTechBlend", 1 }, "DDSP Tech Blend", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspEffort", 1 }, "DDSP Effort", NormalisableRange<float> (-100.0f, 100.0f), 0.0f, unit ("", 0)));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspVelEffort", 1 }, "DDSP Vel to Effort", NormalisableRange<float> (-1.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspOnsetTech", 1 }, "DDSP Onset Tech", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspOnsetTime", 1 }, "DDSP Onset Time", skewed (10.0f, 1000.0f, 100.0f), 120.0f, millis));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspReleaseTech", 1 }, "DDSP Release Tech", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspAtEffort", 1 }, "DDSP AT to Effort", NormalisableRange<float> (-1.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspGlideMode", 1 }, "DDSP Glide Mode", StringArray { "Always", "Legato Only" }, 1));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspGlide", 1 }, "DDSP Glide", skewed (0.0f, 2000.0f, 250.0f), 50.0f, millis));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspScoop", 1 }, "DDSP Scoop", NormalisableRange<float> (0.0f, 200.0f), 0.0f, unit (" ct", 1)));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspScoopTime", 1 }, "DDSP Scoop Time", NormalisableRange<float> (10.0f, 500.0f), 80.0f, millis));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspDrift", 1 }, "DDSP Drift", NormalisableRange<float> (0.0f, 20.0f), 3.0f, unit (" ct", 1)));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspFall", 1 }, "DDSP Fall", NormalisableRange<float> (0.0f, 1200.0f), 0.0f, unit (" ct", 1)));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspFallTime", 1 }, "DDSP Fall Time", skewed (20.0f, 1000.0f, 141.421356f), 200.0f, millis));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspOvershoot", 1 }, "DDSP Overshoot", NormalisableRange<float> (0.0f, 100.0f), 0.0f, unit (" ct", 1)));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspJitter", 1 }, "DDSP Jitter", NormalisableRange<float> (0.0f, 20.0f), 0.0f, unit (" ct", 1)));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspVibRate", 1 }, "DDSP Vibrato Rate", NormalisableRange<float> (0.0f, 12.0f), 5.5f, hertz));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspVibDepth", 1 }, "DDSP Vibrato Depth", NormalisableRange<float> (0.0f, 150.0f), 30.0f, unit (" ct", 1)));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspVibDelay", 1 }, "DDSP Vibrato Delay", NormalisableRange<float> (0.0f, 3000.0f), 350.0f, millis));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspVibFade", 1 }, "DDSP Vibrato Fade In", NormalisableRange<float> (0.0f, 3000.0f), 400.0f, millis));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspVibRateVar", 1 }, "DDSP Vibrato Rate Var", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspVibLoud", 1 }, "DDSP Vib to Loud", NormalisableRange<float> (0.0f, 6.0f), 0.0f, decibels));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspWheelVib", 1 }, "DDSP Wheel to Vib", NormalisableRange<float> (0.0f, 150.0f), 0.0f, unit (" ct", 1)));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspAtVib", 1 }, "DDSP AT to Vib", NormalisableRange<float> (0.0f, 150.0f), 0.0f, unit (" ct", 1)));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspExprSource", 1 }, "DDSP Expression Source", StringArray { "Off", "CC11 Expression", "CC2 Breath", "CC7 Volume", "Aftertouch", "MPE Pressure" }, 1));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspAttack", 1 }, "DDSP Attack", skewed (1.0f, 5000.0f, 70.710678f), 60.0f, millis));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspDecay", 1 }, "DDSP Decay", skewed (1.0f, 5000.0f, 70.710678f), 300.0f, millis));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspSustain", 1 }, "DDSP Sustain", NormalisableRange<float> (-40.0f, 0.0f), -3.0f, decibels));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspRelease", 1 }, "DDSP Release", skewed (10.0f, 5000.0f, 223.606798f), 250.0f, millis));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspLevel", 1 }, "DDSP Model Level", NormalisableRange<float> (-40.0f, 0.0f), -15.0f, decibels));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspVelLoud", 1 }, "DDSP Vel to Loud", NormalisableRange<float> (0.0f, 40.0f), 18.0f, decibels));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspExprDepth", 1 }, "DDSP Expr Depth", NormalisableRange<float> (0.0f, 40.0f), 24.0f, decibels));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspTimbreFollow", 1 }, "DDSP Timbre Follow", NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspExprEffort", 1 }, "DDSP Expr to Effort", NormalisableRange<float> (-1.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspNoise", 1 }, "DDSP Noise Level", NormalisableRange<float> (-24.0f, 12.0f), 0.0f, decibels));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspBright", 1 }, "DDSP Bright", NormalisableRange<float> (-6.0f, 6.0f), 0.0f, unit (" dB/oct", 1)));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspFormant", 1 }, "DDSP Formant", NormalisableRange<float> (-12.0f, 12.0f), 0.0f, unit (" st", 1)));
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "ddspHarmonics", 1 }, "DDSP Harmonics", 8, 80, 80));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspOutLevel", 1 }, "DDSP Output Level", NormalisableRange<float> (-24.0f, 12.0f), 0.0f, decibels));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspPolyMode", 1 }, "DDSP Voice Mode", StringArray { "Poly", "Mono", "Legato" }, 0));
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "ddspVoices", 1 }, "DDSP Voices", 1, 16, 8));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspPriority", 1 }, "DDSP Priority", StringArray { "Last", "Low", "High" }, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspSlur", 1 }, "DDSP Slur", StringArray { "Keep State", "Re-attack" }, 0));
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "ddspOctave", 1 }, "DDSP Octave", -2, 2, 0));
        l.add (std::make_unique<AudioParameterBool> (ParameterID { "ddspEnsOn", 1 }, "DDSP Ensemble", false));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspEnsMode", 1 }, "DDSP Ensemble Mode", StringArray { "Unison", "SATB", "SATB + Unison" }, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspEnsCast", 1 }, "DDSP Ensemble Cast", StringArray { "Character Only", "Round Robin", "Random in Register", "Blend in Register" }, 1));
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "ddspEnsSize", 1 }, "DDSP Ensemble Size", 1, 8, 4));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspEnsDetune", 1 }, "DDSP Ensemble Detune", NormalisableRange<float> (0.0f, 30.0f), 8.0f, unit (" ct", 1)));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspEnsTiming", 1 }, "DDSP Ensemble Timing", NormalisableRange<float> (0.0f, 100.0f), 20.0f, millis));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspEnsWidth", 1 }, "DDSP Ensemble Width", NormalisableRange<float> (0.0f, 1.0f), 0.7f, percent));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspEnsVibSpread", 1 }, "DDSP Ensemble Vib Spread", NormalisableRange<float> (0.0f, 1.0f), 0.3f, percent));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspSatbAssign", 1 }, "DDSP SATB Assign", StringArray { "Top Down", "By Range", "Auto Harmony" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspHarmKey", 1 }, "DDSP Harmony Key", StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspHarmScale", 1 }, "DDSP Harmony Scale", StringArray { "Major", "Minor" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspLead", 1 }, "DDSP Harmony Lead", StringArray { "Soprano", "Alto", "Tenor", "Bass" }, 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspFollow", 1 }, "DDSP Harmony Follow", NormalisableRange<float> (0.0f, 1000.0f), 0.0f, millis));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspFollowers", 1 }, "DDSP Harmony Followers", StringArray { "All", "Lower Voices" }, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspPartFamS", 1 }, "DDSP S Family", StringArray { "Same", "Voices", "Strings", "Brass", "Woodwinds", "Saxophones" }, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspPartFamA", 1 }, "DDSP A Family", StringArray { "Same", "Voices", "Strings", "Brass", "Woodwinds", "Saxophones" }, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspPartFamT", 1 }, "DDSP T Family", StringArray { "Same", "Voices", "Strings", "Brass", "Woodwinds", "Saxophones" }, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ddspPartFamB", 1 }, "DDSP B Family", StringArray { "Same", "Voices", "Strings", "Brass", "Woodwinds", "Saxophones" }, 0));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspEnsColorSpread", 1 }, "DDSP Ensemble Colour Spread", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspEnsEffortSpread", 1 }, "DDSP Ensemble Effort Spread", NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspEnsLoudSpread", 1 }, "DDSP Ensemble Loud Spread", NormalisableRange<float> (0.0f, 6.0f), 0.0f, decibels));
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "ddspMaxInstances", 1 }, "DDSP Max Instances", 4, 64, 32));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspPartLevelS", 1 }, "DDSP S Level", NormalisableRange<float> (-12.0f, 10.0f), 0.0f, decibels));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspPartLevelA", 1 }, "DDSP A Level", NormalisableRange<float> (-12.0f, 10.0f), 0.0f, decibels));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspPartLevelT", 1 }, "DDSP T Level", NormalisableRange<float> (-12.0f, 10.0f), 0.0f, decibels));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ddspPartLevelB", 1 }, "DDSP B Level", NormalisableRange<float> (-12.0f, 10.0f), 0.0f, decibels));
    }
    return l;
}
