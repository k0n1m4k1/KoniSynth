// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp antes de Engines/DrumMachine.h. Usa JUCE, BlepBuffer, Biquad y OnePoleHp.
#pragma once

#include <array>
#include <cmath>
#include <memory>

//==============================================================================
// Oberheim DMX (1981): ocho tarjetas de voz, cada una con su EPROM, su reloj, su DAC y su filtro, y tres variaciones
// por tarjeta (24 teclas). Todos los sonidos salen de las EPROM, que aporta el usuario: no se incluyen (principio 8).
//
// Fuentes: MAME, src/mame/oberheim/dmx.cpp (m1macrophage, BSD-3-Clause), para los circuitos, los valores y los CRC,
// y el manual de servicio de 1981. Las ecuaciones se citan junto a cada función. Lo que MAME no recoge y lo que queda
// sin resolver está en User/Drum Machine/Oberheim DMX/HARDWARE.md.
//
// Sin modelar: el recorte del DAC y del sumador en los golpes más fuertes, deducido de las hojas de datos y sin medir.
//
// Aquí están las voces y el mezclador. Las teclas MIDI y los ritmos son del motor DrumMachine.
namespace Dmx
{
enum Card { bass, snare, hihat, smallToms, largeToms, perc1, perc2, cymbal, numCards };

// Variaciones de una tarjeta: las tres teclas de su columna, de arriba abajo (modos 1, 2 y 3 de MAME)
static constexpr int numVariations = 3;

static constexpr double supplyVolts = 5.0;

// Tensión que alimenta la corriente de referencia del DAC: el emisor de Q1, tras un diodo y una unión base-emisor desde
// los 5 V (manual de servicio, PDF p. 37-44). 0,6 V por unión [E]. MAME usa los 5 V directos, que separan más las
// variaciones: bombo -14,1 / -7,6 / 0 dB en vez de -12,0 / -6,8 / 0
static constexpr double referenceVolts = 3.8;

// Cuándo empieza a caer la envolvente tras el disparo, en pasos del contador: bit 6 o bit 10 (dmx.cpp:578-582)
static constexpr int earlyDecayStart = 1 << 6;
static constexpr int lateDecayStart = 1 << 10;

// Componentes y puentes que distinguen una tarjeta de otra (dmx.cpp:647-747). Resistencias en ohmios, condensadores en
// faradios
struct CardParts
{
    double clockCapacitor;    // C2: con el 555, la velocidad de lectura
    double decayCapacitor;    // C3: con R8 y R9, la caída del volumen; 0 = sin montar, no hay caída
    double r8;                // corriente máxima del DAC
    double r12, r17;          // lo que cambia entre variaciones: el volumen o, en los toms, el tono
    int numSteps;             // muestras de un sonido
    bool hasTwoSounds;        // las variaciones 1 y 2 leen la segunda mitad de la EPROM y la 3, la primera
    bool changesPitch;        // toms: las variaciones cambian el tono en vez del volumen
    bool decaysInVariation3;  // charles: abierto (3) sin caída
    bool startsEarlyInAll;    // la caída empieza en el bit 6 en las tres; si no, solo en la 1
    bool hasBrightFilter;     // filtro de unos 16 kHz; si no, el de unos 10 kHz
};

static const CardParts& partsOf (int card)
{
    // R12 y R17 van intercambiadas respecto a los planos de 1981, que las tienen permutadas (HARDWARE.md §3). R17 sin
    // montar = 100 M. Charles: los valores de tarjetas reales (electrongate.com); el manual da otros, con CLOSED y
    // ACCENT más flojos. Perc 2: los de la orden de cambio ECO 306, que acompañan a su EPROM «SHAKE 6»
    static const std::array<CardParts, numCards> table {{
        { 3.3e-9, 3.3e-6, 2700.0, 750.0,   47.0,    4096,  false, false, true,  true,  false }, // bombo
        { 2.2e-9, 0.0,    2700.0, 1500.0,  15.0,    4096,  false, false, false, false, true  }, // caja
        { 3.3e-9, 2.2e-6, 3600.0, 6800.0,  1.0e8,   4096,  false, false, false, false, true  }, // charles
        { 3.3e-9, 6.8e-6, 2700.0, 33000.0, 18000.0, 4096,  false, true,  true,  true,  false }, // toms agudos
        { 3.3e-9, 6.8e-6, 2700.0, 33000.0, 18000.0, 4096,  false, true,  true,  true,  false }, // toms graves
        { 3.3e-9, 0.0,    2700.0, 1500.0,  30.0,    2048,  true,  false, false, false, true  }, // pandereta y rimshot
        { 4.7e-9, 0.0,    2700.0, 1500.0,  30.0,    2048,  true,  false, false, false, false }, // shaker y palmas
        { 3.3e-9, 0.0,    2700.0, 680.0,   100.0,   16384, true,  false, false, false, true  }, // ride y crash
    }};
    return table[(size_t) card];
}

static double inParallel (double a, double b)
{
    return a * b / (a + b);
}

//==============================================================================
// Reloj de lectura: un 555 (U5) cuya tensión de control cambian las variaciones de los toms

// Tensión de la patilla 5 del 555 (dmx.cpp:354-394)
static double controlVoltage (const CardParts& parts, int variation)
{
    constexpr double internalDivider = 5000.0;
    constexpr double r5 = 3300.0;
    constexpr double diodeDrop = 0.48; // de las simulaciones de MAME con estos circuitos, no los 0,6 V habituales
    if (! parts.changesPitch || variation == 2)
        return supplyVolts * 2.0 / 3.0;
    const auto ratio = variation == 0 ? 1.0 + parts.r12 / parts.r17 : 1.0;
    const auto numerator = (ratio * r5 + parts.r12) * (2.0 * supplyVolts - 3.0 * diodeDrop);
    const auto denominator = 3.0 * ratio * r5 + 3.0 * parts.r12 + 2.0 * ratio * internalDivider;
    return numerator / denominator + diodeDrop;
}

// Segundos por muestra (dmx.cpp:396-457). tune: posición del trimmer T1, de 0 a 1; más alto, más agudo. El manual no da
// su ajuste de fábrica: el centro es lo que cuadra con «up or down half an octave» (manual de usuario, PDF p. 22) [E]
static double samplePeriod (const CardParts& parts, int variation, double tune)
{
    constexpr double r3 = 1000.0;
    constexpr double r4 = 10000.0;
    constexpr double trimmer = 10000.0;
    const auto chargeOhms = r4 + (1.0 - juce::jlimit (0.0, 1.0, tune)) * trimmer;
    const auto dischargeOhms = inParallel (chargeOhms, r3);
    const auto dischargeVolts = supplyVolts * r3 / (chargeOhms + r3);

    // C2 sube de la mitad de la tensión de control hasta ella y vuelve a bajar
    const auto high = controlVoltage (parts, variation);
    const auto low = 0.5 * high;
    const auto chargeTime = chargeOhms * parts.clockCapacitor
                            * std::log ((supplyVolts - low) / (supplyVolts - high));
    const auto dischargeTime = dischargeOhms * parts.clockCapacitor
                               * std::log ((high - dischargeVolts) / (low - dischargeVolts));
    return chargeTime + dischargeTime;
}

//==============================================================================
// Volumen: la corriente de referencia del DAC, que hace de VCA

static constexpr double r9 = 5600.0;

// Corriente de referencia de una variación, en amperios (dmx.cpp:475-507)
static double referenceCurrent (const CardParts& parts, int variation)
{
    constexpr double diodeDrop = 0.6;
    const auto r8 = parts.r8;
    const auto r12 = parts.r12;
    const auto r17 = parts.r17;
    if (parts.changesPitch || variation == 2)
        return referenceVolts / (r8 + r9);
    if (variation == 1)
        return (r12 * referenceVolts + r8 * diodeDrop) / (r12 * r8 + r8 * r9 + r12 * r9);
    const auto numerator = r12 * r17 * referenceVolts + r8 * r12 * diodeDrop + r8 * r17 * diodeDrop;
    const auto denominator = r8 * r12 * r17 + r12 * r17 * r9 + r8 * r17 * r9 + r8 * r12 * r9;
    return numerator / denominator;
}

// Volumen de una variación: 1 es la corriente máxima de una tarjeta con R8 de 2,7 k (todas menos el charles)
static double variationGain (const CardParts& parts, int variation)
{
    constexpr double usualR8 = 2700.0;
    return referenceCurrent (parts, variation) * (usualR8 + r9) / referenceVolts;
}

// Constante de tiempo de la caída en segundos; 0, sin caída (dmx.cpp:509-537)
static double decayTime (const CardParts& parts, int variation)
{
    if (parts.decayCapacitor <= 0.0 || (variation == 2 && ! parts.decaysInVariation3))
        return 0.0;
    auto ohms = r9;
    if (! parts.changesPitch && variation < 2)
        ohms = inParallel (ohms, parts.r12);
    if (! parts.changesPitch && variation == 0)
        ohms = inParallel (ohms, parts.r17);
    return (parts.r8 + ohms) * parts.decayCapacitor;
}

// Salida del DAC AM6070 (compatible con el DAC-76) para un byte de la EPROM, de -1 a 1: bit 7 el signo (1, positivo),
// tres bits de segmento y cuatro de paso, con la ley mu de 255 (hoja de datos del DAC-76)
static double dacLevel (juce::uint8 code)
{
    constexpr double fullScale = 4015.5; // segmento 7, paso 15
    const auto segment = (code >> 4) & 7;
    const auto step = code & 15;
    const auto magnitude = (double) (1 << segment) * (step + 16.5) - 16.5;
    return ((code & 0x80) != 0 ? magnitude : -magnitude) / fullScale;
}

//==============================================================================
// Las 15 EPROM 2732 (4 KiB) de sonido
struct Roms
{
    static constexpr int chipSize = 4096;
    static constexpr int numChips = 15;
    static constexpr int cymbalSize = 8 * chipSize;

    struct Chip
    {
        int card;
        int offset;            // sitio en la memoria de la tarjeta
        juce::uint32 crc;      // del volcado de MAME (dmx.cpp:1589-1618)
        const char* dumpName;  // nombre en MAME
        const char* plainName; // nombre que también se acepta, para EPROM propias
        const char* label;     // para la interfaz
    };

    static const std::array<Chip, numChips>& chips()
    {
        static const std::array<Chip, numChips> list {{
            { bass,      0,            0x3ab63275u, "21kick",  "bass",   "bass" },
            { snare,     0,            0xeca57ad7u, "snare6",  "snare",  "snare" },
            { hihat,     0,            0x36e934f9u, "hat1a",   "hihat",  "hi-hat" },
            { smallToms, 0,            0xe8022d72u, "stom5",   "tom1",   "toms 1-3" },
            { largeToms, 0,            0xf5b48db0u, "sfltom2", "tom2",   "toms 4-6" },
            { perc1,     0,            0x61af39e3u, "stik",    "perc1",  "tambourine / rimshot" },
            { perc2,     0,            0x00549f07u, "shake6",  "perc2",  "shaker / claps" },
            { cymbal,    0,            0x40d584afu, "crash1",  "crash1", "crash 1" },
            { cymbal,    chipSize,     0x8daf2447u, "crash2",  "crash2", "crash 2" },
            { cymbal,    2 * chipSize, 0x4a41c86du, "crash3",  "crash3", "crash 3" },
            { cymbal,    3 * chipSize, 0xb30876a9u, "crash4",  "crash4", "crash 4" },
            { cymbal,    4 * chipSize, 0x17c960e8u, "ride2a1", "ride1",  "ride 1" },
            { cymbal,    5 * chipSize, 0x5b2198d0u, "ride2a2", "ride2",  "ride 2" },
            { cymbal,    6 * chipSize, 0x4f67cacbu, "ride2a3", "ride3",  "ride 3" },
            { cymbal,    7 * chipSize, 0x25656751u, "ride2a4", "ride4",  "ride 4" },
        }};
        return list;
    }

    // Lee la carpeta (no en el hilo de audio). nullptr si no hay ninguna; report: qué se encontró, para la interfaz
    static std::unique_ptr<Roms> load (const juce::File& folder, juce::String& report)
    {
        if (! folder.isDirectory())
        {
            report = "DMX ROM folder not found: " + folder.getFullPathName();
            return nullptr;
        }
        auto roms = std::make_unique<Roms>();
        const auto files = folder.findChildFiles (juce::File::findFiles, false);
        // Primero los volcados conocidos, por su contenido; después, por el nombre, los que falten
        for (const auto& file : files)
            roms->addFile (file, true);
        for (const auto& file : files)
            roms->addFile (file, false);
        // Imágenes hechas desde grabaciones (tools/make_dmx_rom.py), que se avisan en el panel
        roms->isReconstructed = folder.getChildFile ("RECONSTRUCTED.txt").existsAsFile();
        report = roms->describe (folder);
        if (roms->count() == 0)
            return nullptr;
        return roms;
    }

    int count() const
    {
        int total = 0;
        for (const auto isPresent : present)
            total += isPresent ? 1 : 0;
        return total;
    }

    // Están todos los chips del sonido de esa variación
    bool hasSound (int card, int variation) const
    {
        const auto start = soundStart (card, variation);
        const auto end = start + partsOf (card).numSteps;
        for (size_t i = 0; i < chips().size(); ++i)
        {
            const auto& chip = chips()[i];
            const auto isUsed = chip.card == card && chip.offset < end && chip.offset + chipSize > start;
            if (isUsed && ! present[i])
                return false;
        }
        return true;
    }

    // Primera dirección del sonido de una variación (dmx.cpp:566)
    static int soundStart (int card, int variation)
    {
        const auto& parts = partsOf (card);
        return parts.hasTwoSounds && variation != 2 ? parts.numSteps : 0;
    }

    juce::uint8 read (int card, int address) const
    {
        if (card == cymbal)
            return cymbalData[(size_t) address];
        return cardData[(size_t) card][(size_t) address];
    }

    bool isReconstructed = false;

private:
    void addFile (const juce::File& file, bool byContent)
    {
        if (file.getSize() != chipSize)
            return;
        juce::MemoryBlock block;
        if (! file.loadFileAsData (block) || block.getSize() != (size_t) chipSize)
            return;
        const auto* bytes = static_cast<const juce::uint8*> (block.getData());
        const auto name = file.getFileNameWithoutExtension();
        const auto crc = byContent ? crc32 (bytes, chipSize) : 0u;
        for (size_t i = 0; i < chips().size(); ++i)
        {
            const auto& chip = chips()[i];
            const auto isNamed = name.equalsIgnoreCase (chip.dumpName) || name.equalsIgnoreCase (chip.plainName);
            if (present[i] || (byContent ? crc != chip.crc : ! isNamed))
                continue;
            std::copy (bytes, bytes + chipSize, destination (chip));
            present[i] = true;
        }
    }

    juce::uint8* destination (const Chip& chip)
    {
        if (chip.card == cymbal)
            return cymbalData.data() + chip.offset;
        return cardData[(size_t) chip.card].data();
    }

    juce::String describe (const juce::File& folder) const
    {
        if (count() == 0)
            return "No DMX ROMs in " + folder.getFullPathName();
        juce::StringArray missing;
        for (size_t i = 0; i < chips().size(); ++i)
            if (! present[i])
                missing.add (chips()[i].label);
        auto text = "DMX ROMs: " + juce::String (count()) + " of " + juce::String (numChips);
        if (! missing.isEmpty())
            text << "; missing " << missing.joinIntoString (", ");
        if (isReconstructed)
            text << ". Reconstructed from recordings: approximate";
        return text;
    }

    static juce::uint32 crc32 (const juce::uint8* bytes, int numBytes)
    {
        juce::uint32 crc = 0xffffffffu;
        for (int i = 0; i < numBytes; ++i)
        {
            crc ^= bytes[i];
            for (int bit = 0; bit < 8; ++bit)
                crc = (crc >> 1) ^ ((crc & 1u) != 0 ? 0xedb88320u : 0u);
        }
        return ~crc;
    }

    std::array<bool, numChips> present {};
    std::array<std::array<juce::uint8, chipSize>, cymbal> cardData {};
    std::array<juce::uint8, cymbalSize> cymbalData {};
};

//==============================================================================
// Una tarjeta de voz sonando. Una variación nueva corta la anterior: comparten contador
class VoiceCard
{
public:
    void prepare (int cardIndex, double hostRate)
    {
        card = cardIndex;
        sampleRate = hostRate;
        steps.prepare (1); // se lee de muestra en muestra
        prepareFilters();
        coupling.set (couplingHz, sampleRate);
        reset();
    }

    void reset()
    {
        isCounting = false;
        held = 0.0;
        previous = 0.0;
        tail = 0;
        steps.reset();
        coupling.x1 = 0.0;
        coupling.y1 = 0.0;
        for (auto& filter : filters)
            filter.clear();
    }

    void trigger (const Roms& roms, int variation, double tune, double level)
    {
        if (! roms.hasSound (card, variation))
            return; // sin su EPROM, la tarjeta calla
        const auto& parts = partsOf (card);
        currentVariation = variation;
        start = Roms::soundStart (card, variation);
        numSteps = parts.numSteps;
        const auto secondsPerStep = samplePeriod (parts, variation, tune);
        stepLength = secondsPerStep * sampleRate;
        gain = level * variationGain (parts, variation);
        const auto decay = decayTime (parts, variation);
        decayPerStep = decay > 0.0 ? std::exp (-secondsPerStep / decay) : 1.0;
        decayStart = parts.startsEarlyInAll || variation == 0 ? earlyDecayStart : lateDecayStart;

        // El disparo pone el contador a 0 y la primera muestra suena hasta el pulso siguiente. El 555 corre libre: en
        // el aparato ese primer paso dura entre 0 y uno entero (0,05 ms). Aquí dura siempre uno entero, para que dos
        // bounces sean idénticos
        counter = 0;
        isCounting = true;
        nextStep = 0.0;
        outputCurrentByte (roms);
        nextStep = stepLength;
    }

    bool isActive() const noexcept { return isCounting || tail > 0; }
    int variationPlaying() const noexcept { return currentVariation; }
    bool isPlaying() const noexcept { return isCounting; }

    // Una muestra del host. roms es nullptr si se han retirado mientras sonaba: la tarjeta se para ahí.
    // isSmooth: líneas rectas entre muestras en vez de la retención del DAC (más limpio que el original)
    double render (const Roms* roms, bool isSmooth)
    {
        if (roms == nullptr)
            stop();
        while (isCounting && nextStep < 1.0)
        {
            advance (*roms);
            nextStep += stepLength;
        }
        const auto line = interpolated();
        nextStep -= 1.0;

        float stepped = 0.0f;
        steps.read (1, &stepped); // también con Smooth: así el cambio de modo no deja escalones pendientes
        auto output = isSmooth ? line : (double) stepped;
        for (auto& filter : filters)
            output = filter.process (output);
        if (! isCounting && tail > 0)
            --tail;
        return coupling.process (output);
    }

private:
    // Tres Sallen-Key en cascada, con ganancia 1: R y R de entrada, C de realimentación y C a masa (dmx.cpp:606-645 y
    // esquema de las tarjetas, manual de servicio, PDF p. 37-44)
    void prepareFilters()
    {
        struct Stage
        {
            double brightOhms[2];
            double darkOhms[2];
            double feedbackFarads;
            double groundFarads;
        };
        static constexpr std::array<Stage, 3> stages {{
            { { 4700.0, 4700.0 }, { 6800.0, 6200.0 }, 10.0e-9, 4.7e-9 },
            { { 5600.0, 5600.0 }, { 9100.0, 9100.0 }, 10.0e-9, 0.56e-9 },
            { { 3300.0, 3300.0 }, { 5100.0, 5100.0 }, 47.0e-9, 0.2e-9 },
        }};
        for (size_t i = 0; i < stages.size(); ++i)
        {
            const auto& stage = stages[i];
            const auto* ohms = partsOf (card).hasBrightFilter ? stage.brightOhms : stage.darkOhms;
            const auto product = std::sqrt (ohms[0] * ohms[1] * stage.feedbackFarads * stage.groundFarads);
            const auto cutoff = 1.0 / (juce::MathConstants<double>::twoPi * product);
            const auto resonance = product / (stage.groundFarads * (ohms[0] + ohms[1]));
            filters[i].set (1, cutoff, resonance, sampleRate);
        }
    }

    // Un pulso del 555: avanza el contador y pone el byte siguiente en el DAC (dmx.cpp:551-599)
    void advance (const Roms& roms)
    {
        ++counter;
        if (counter >= numSteps)
        {
            counter = 0; // el contador se para y el DAC se queda con la primera muestra
            isCounting = false;
        }
        if (counter >= decayStart || ! isCounting)
            gain *= decayPerStep;
        outputCurrentByte (roms);
    }

    void outputCurrentByte (const Roms& roms)
    {
        setOutput (gain * dacLevel (roms.read (card, start + counter)));
    }

    void stop()
    {
        if (! isCounting)
            return;
        isCounting = false;
        nextStep = 0.0;
        setOutput (0.0);
    }

    // El valor retenido no se borra al acabar el sonido: el siguiente golpe parte de él, sin salto
    void setOutput (double value)
    {
        steps.addDelta (nextStep, value - held);
        previous = held;
        held = value;
        tail = juce::roundToInt (tailSeconds * sampleRate);
    }

    // Modo Smooth: del valor anterior al actual en lo que dura un paso
    double interpolated() const
    {
        if (! isCounting)
            return held;
        const auto elapsed = juce::jlimit (0.0, 1.0, 1.0 - nextStep / stepLength);
        return previous + (held - previous) * elapsed;
    }

    // C10, 33 uF, entre la tarjeta y el mezclador: quita la continua que deja el DAC al parar en una muestra que no es
    // cero. De 0,5 a 1,4 Hz según el deslizador: aquí fijo, porque no se oye
    static constexpr double couplingHz = 1.4;
    // Tras el último paso, la continua tarda en irse: con 1,4 Hz (0,114 s), un segundo son -76 dB
    static constexpr double tailSeconds = 1.0;

    int card = bass;
    double sampleRate = 48000.0;
    int currentVariation = 0;
    int start = 0;
    int numSteps = 0;
    int counter = 0;
    int decayStart = earlyDecayStart;
    bool isCounting = false;
    double nextStep = 0.0;   // muestras del host hasta el próximo pulso
    double stepLength = 1.0; // muestras del host por pulso
    double gain = 0.0;
    double decayPerStep = 1.0;
    double held = 0.0;       // valor retenido por el DAC
    double previous = 0.0;   // el anterior, para el modo Smooth
    int tail = 0;            // muestras del host que quedan por calcular tras el sonido
    BlepBuffer steps;        // la retención del DAC, con sus imágenes y sin aliasing
    std::array<Biquad, 3> filters;
    OnePoleHp coupling;
};

//==============================================================================
// Mezclador estéreo del panel (manual de servicio, PDF p. 14, 25 y 36; dmx.cpp:908-919 y 1188-1244): cada deslizador
// reparte su tarjeta a los dos buses con dos resistencias fijas, que son el panorama del aparato
struct MixerInput
{
    double leftOhms;
    double rightOhms;
};

static const MixerInput& mixerInputOf (int card)
{
    static const std::array<MixerInput, numCards> table {{
        { 10000.0, 10000.0 },  // bombo: centro
        { 8200.0, 20000.0 },   // caja: algo a la izquierda
        { 20000.0, 8200.0 },   // charles: algo a la derecha
        { 6800.0, 100000.0 },  // toms agudos: izquierda
        { 100000.0, 6800.0 },  // toms graves: derecha
        { 6800.0, 100000.0 },  // pandereta y rimshot: izquierda
        { 100000.0, 6800.0 },  // shaker y palmas: derecha
        { 8200.0, 20000.0 },   // platos: algo a la izquierda
    }};
    return table[(size_t) card];
}

// Ley de los deslizadores y del volumen, de 0 a 1. La pieza es «10K 15A» (manual de servicio, PDF p. 25). Leer 15A como
// 15 % a medio recorrido es la convención habitual, no un dato de su hoja [E]
static double faderLaw (double position)
{
    constexpr double base = 32.111; // (1 / 0,15 - 1) al cuadrado
    return (std::pow (base, juce::jlimit (0.0, 1.0, position)) - 1.0) / (base - 1.0);
}

struct StereoGain
{
    double left = 0.0;
    double right = 0.0;
};

// Ganancia de una entrada a cada bus. Los sumadores invierten la fase de todas por igual: aquí no se invierte
static StereoGain mixerGain (const MixerInput& input, double sourceOhms, double faderPosition)
{
    constexpr double faderOhms = 10000.0;
    constexpr double feedbackOhms = 27000.0; // de la lista de piezas; el esquema de 1981 dibuja 47 k
    const auto lowerOhms = faderOhms * faderLaw (faderPosition);
    if (lowerOhms <= 0.0)
        return {};
    const auto upperOhms = faderOhms - lowerOhms;
    const auto loadOhms = inParallel (lowerOhms, inParallel (input.leftOhms, input.rightOhms));
    const auto divider = loadOhms / (upperOhms + sourceOhms + loadOhms);
    return { divider * feedbackOhms / input.leftOhms, divider * feedbackOhms / input.rightOhms };
}

//==============================================================================
// Metrónomo (dmx.cpp:894-897 y 1021-1080, con la orden de cambio ECO 304): un pulso de 1 ms en dos niveles, 2,5 V en el
// primer tiempo y 1,25 V en los demás. El mismo circuito da el pitido de aviso con pulsos seguidos. Sin su paso alto de
// 7 Hz, que en 1 ms no se oye
class Metronome
{
public:
    void prepare (double sampleRate)
    {
        pulseSamples = juce::jmax (1, juce::roundToInt (0.001 * sampleRate));
        reset();
    }

    void reset()
    {
        pulsesLeft = 0;
        position = 0;
    }

    void click (bool isAccent) { start (1, isAccent ? loudLevel : quietLevel); }

    // Frecuencia y duración del pitido estimadas [E]: 500 Hz y 0,1 s
    void beep() { start (50, loudLevel); }

    bool isActive() const noexcept { return pulsesLeft > 0; }

    double render()
    {
        if (pulsesLeft == 0)
            return 0.0;
        const auto isHigh = position < pulseSamples;
        if (++position == 2 * pulseSamples)
        {
            position = 0;
            --pulsesLeft;
        }
        return isHigh ? level : 0.0;
    }

    // R25 y R26: al centro. Sin la resistencia de salida de las tarjetas
    static constexpr MixerInput input { 10000.0, 10000.0 };
    static constexpr double sourceOhms = 0.0;

private:
    void start (int numPulses, double newLevel)
    {
        reset();
        pulsesLeft = numPulses;
        level = newLevel;
    }

    // Una tarjeta a fondo de escala da 4,17 V con la corriente de referencia de este modelo [C]: es el 1 de VoiceCard
    static constexpr double loudLevel = 2.5 / 4.17;
    static constexpr double quietLevel = 1.25 / 4.17;

    int pulseSamples = 48;
    int pulsesLeft = 0;
    int position = 0;
    double level = 0.0;
};

//==============================================================================
// Mandos de la DMX, todos de 0 a 1. Las tarjetas, en el orden de Card
struct Controls
{
    std::array<float, numCards> level {};
    std::array<float, numCards> tune {};
    float metronome = 0.0f;
    float volume = 1.0f;
    bool isMono = false;
    bool isSmooth = false;
};

struct StereoSample
{
    double left = 0.0;
    double right = 0.0;
};

// Las ocho tarjetas y el mezclador. Hilo de audio
class Machine
{
public:
    void prepare (double sampleRate)
    {
        for (int card = 0; card < numCards; ++card)
            cards[(size_t) card].prepare (card, sampleRate);
        metronome.prepare (sampleRate);
        glide = 1.0 - std::exp (-1.0 / (glideSeconds * sampleRate));
        reset();
    }

    void reset()
    {
        for (auto& card : cards)
            card.reset();
        metronome.reset();
    }

    // Una vez por bloque
    void setControls (const Controls& newControls)
    {
        controls = newControls;
        const auto volume = faderLaw (controls.volume) * kitTrim;
        for (int card = 0; card < numCards; ++card)
        {
            const auto i = (size_t) card;
            constexpr double cardOhms = 47.0; // R21, a la salida de cada tarjeta
            const auto gain = mixerGain (mixerInputOf (card), cardOhms, controls.level[i]);
            targets[i] = { gain.left * volume, gain.right * volume };
            if (! cards[i].isActive())
                gains[i] = targets[i]; // callada: sin deslizamiento
        }
        metronomeGain = mixerGain (Metronome::input, Metronome::sourceOhms, controls.metronome).left * volume;
    }

    void click (bool isAccent) { metronome.click (isAccent); }
    void beep() { metronome.beep(); }

    // voice: tarjeta * 3 + variación (0 a 23). level: de 0 a 1, para la velocidad continua
    void strike (const Roms* roms, int voice, double level)
    {
        if (roms == nullptr || ! juce::isPositiveAndBelow (voice, numCards * numVariations))
            return;
        const auto card = (size_t) (voice / numVariations);
        cards[card].trigger (*roms, voice % numVariations, controls.tune[card], level);
    }

    bool isActive() const noexcept
    {
        for (const auto& card : cards)
            if (card.isActive())
                return true;
        return metronome.isActive();
    }

    // Una muestra de la mezcla
    StereoSample render (const Roms* roms)
    {
        StereoSample mix;
        renderCards (roms, [&mix] (size_t, StereoSample sample)
        {
            mix.left += sample.left;
            mix.right += sample.right;
        });
        return atOutput (mix);
    }

    // Una muestra de cada parte por separado: add (tarjeta, muestra), y detrás de las tarjetas el metrónomo. Llevan su
    // deslizador, el volumen y su sitio en el estéreo: juntas suenan como la mezcla
    template <typename Add>
    void renderParts (const Roms* roms, Add&& add)
    {
        renderCards (roms, [this, &add] (size_t part, StereoSample sample) { add (part, atOutput (sample)); });
    }

    // Lo que suena, para las luces del panel: un bit por voz
    juce::uint32 playingVoices() const
    {
        juce::uint32 bits = 0;
        for (int card = 0; card < numCards; ++card)
        {
            const auto& voiceCard = cards[(size_t) card];
            if (voiceCard.isPlaying())
                bits |= 1u << (card * numVariations + voiceCard.variationPlaying());
        }
        return bits;
    }

private:
    template <typename Add>
    void renderCards (const Roms* roms, Add&& add)
    {
        for (size_t i = 0; i < cards.size(); ++i)
        {
            if (! cards[i].isActive())
                continue;
            const auto sample = cards[i].render (roms, controls.isSmooth);
            gains[i].left += glide * (targets[i].left - gains[i].left);
            gains[i].right += glide * (targets[i].right - gains[i].right);
            add (i, StereoSample { gains[i].left * sample, gains[i].right * sample });
        }
        const auto clicks = metronomeGain * metronome.render();
        add (cards.size(), StereoSample { clicks, clicks });
    }

    // En mono, el conector del aparato suma los dos canales por resistencias iguales
    StereoSample atOutput (StereoSample sample) const
    {
        if (! controls.isMono)
            return sample;
        const auto mono = 0.5 * (sample.left + sample.right);
        return { mono, mono };
    }

    // Nivel del kit como el de la TR-808: con sus teclas y tres ritmos, medidos en LUFS, la mediana de la diferencia es 0
    static constexpr double kitTrim = 0.215;
    // Los deslizadores llegan una vez por bloque: sin este deslizamiento se oirían los escalones
    static constexpr double glideSeconds = 0.005;

    std::array<VoiceCard, numCards> cards;
    std::array<StereoGain, numCards> gains {};
    std::array<StereoGain, numCards> targets {};
    Metronome metronome;
    double metronomeGain = 0.0;
    Controls controls;
    double glide = 1.0;
};
} // namespace Dmx
