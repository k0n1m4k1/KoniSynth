// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde Engines/Ddsp.h, dentro de la unidad de compilación de KoniSynth.cpp. No es una cabecera independiente.
#pragma once

//==============================================================================
// Consonantes en los modelos de voces que conocen los fonemas (formato 2): las canta la propia red. El gesto (DdspConsonants.h)
// solo marca los tiempos. Aquí está lo que la red necesita además: qué fonema es cada consonante, cuánto dura y cuánto baja la
// potencia en ella, que es una entrada de la red y no un resultado.
//
// Duración y potencia: medianas de unas 5 300 consonantes cantadas en español. La v, que el español no tiene, de 370 en italiano.
// Las duraciones de s, k y ch se han acortado para que la vocal no llegue tarde al tocar [E]
namespace Ddsp::Speech
{
// Filas de la tabla de fonemas del modelo que no son una consonante de KoniSynth. Las seis primeras son las vocales a e i o u y una
// central, en el mismo orden que las del formato 1
constexpr int unknownPhone = 46;
constexpr double nextPhoneSeconds = 0.060; // lo que dura el aviso del fonema siguiente al final de cada uno, como en los datos

struct Phone
{
    int row, softRow;                                // en la tabla del modelo; softRow: b, d y g entre vocales
    double afterSilence, closure;                    // s que dura, tras un silencio y si la voz ya sonaba
    std::array<double, 5> levelDb;                   // potencia respecto a la vocal siguiente, en cinco tramos iguales
    double entryDb;                                  // y la de la vocal al empezar
};

inline const Phone& phoneOf (int consonant)
{
    static constexpr Phone table[numConsonants] = {
        { unknownPhone, unknownPhone, 0.0, 0.0, { 0.0, 0.0, 0.0, 0.0, 0.0 }, 0.0 },
        { 7, 7, 0.060, 0.060, { -5.1, -5.4, -5.6, -4.6, -3.9 }, -1.4 },        // m
        { 11, 11, 0.060, 0.060, { -2.9, -3.2, -3.5, -2.5, -1.8 }, 0.0 },       // l
        { 14, 14, 0.080, 0.080, { -5.5, -5.5, -5.9, -5.4, -5.2 }, -2.2 },      // r fuerte
        { 29, 29, 0.120, 0.120, { -10.1, -9.1, -8.9, -9.0, -10.4 }, -5.3 },    // s
        { 31, 31, 0.080, 0.080, { -23.9, -23.5, -23.0, -21.7, -21.5 }, -10.3 }, // f
        { 36, 36, 0.040, 0.070, { -28.6, -29.4, -29.4, -28.0, -25.2 }, -12.7 }, // p
        { 20, 23, 0.060, 0.060, { -12.3, -12.9, -14.3, -11.8, -9.6 }, -1.5 },  // b
        { 21, 24, 0.060, 0.060, { -8.5, -10.2, -12.2, -12.5, -12.3 }, -4.0 },  // d
        { 37, 37, 0.040, 0.070, { -26.3, -27.0, -26.2, -24.2, -21.4 }, -9.6 }, // t
        { 38, 38, 0.040, 0.080, { -29.1, -29.9, -28.2, -23.9, -18.2 }, -6.4 }, // k
        { 8, 8, 0.060, 0.060, { -3.5, -3.7, -3.8, -3.1, -2.7 }, -0.6 },        // n
        { 17, 17, 0.080, 0.080, { -6.4, -8.0, -8.6, -8.7, -6.7 }, -2.6 },      // v
        { 42, 42, 0.090, 0.110, { -24.3, -22.1, -13.2, -8.5, -10.0 }, -4.6 },  // ch
        { 30, 30, 0.100, 0.100, { -22.0, -21.0, -19.0, -18.1, -17.8 }, -7.7 }, // z
        { 32, 32, 0.100, 0.100, { -15.0, -16.5, -18.1, -17.2, -15.9 }, -8.4 }, // j
        { 22, 25, 0.060, 0.060, { -7.9, -8.8, -9.3, -10.5, -10.1 }, -4.5 },    // g
        { 27, 27, 0.060, 0.060, { -2.8, -2.8, -3.1, -2.7, -2.5 }, -1.9 },      // y
        { 13, 13, 0.040, 0.060, { -0.7, -1.7, -2.8, -3.0, -2.7 }, 0.0 } };     // r suave
    return table[consonant];
}

inline Timing phoneTiming (int consonant) // para el gesto: la red pone las transiciones, así que acaba en la suelta
{
    const auto& phone = phoneOf (consonant);
    return { phone.afterSilence, phone.closure, 0.0, { 0.0, 0.0, 0.0 } };
}

// dB que se restan a la potencia que oye la red
inline double phoneLevelDb (int consonant, const Gesture::Phase& phase)
{
    constexpr double entrySeconds = 0.030; // lo que tarda la vocal en llegar a su nivel
    const auto& phone = phoneOf (consonant);
    if (phase.isBefore)
        return 0.0;
    if (! phase.isClosed)
        return phone.entryDb * juce::jlimit (0.0, 1.0, 1.0 - phase.sinceOpen / entrySeconds);
    const auto last = (int) phone.levelDb.size() - 1;
    const auto place = juce::jlimit (0.0, (double) last, phase.progress * (last + 1) - 0.5);
    const auto below = std::min ((int) place, last - 1);
    return mix (phone.levelDb[(size_t) below], phone.levelDb[(size_t) below + 1], place - below);
}
} // namespace Ddsp::Speech
