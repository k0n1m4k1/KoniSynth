// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Ritmos de usuario en ficheros MIDI (banco por motor, 8 ranuras). Cabecera autónoma: usa JUCE (juce_audio_basics) y
// DrumSlot / RhythmPattern de Engines/RhythmPatterns.h, incluida antes; KoniBench la incluye igual (prueba rhythmtest).
#pragma once

//==============================================================================
// Formato: un fichero MIDI estándar por ritmo, editable en cualquier secuenciador.
//   <ajustes de usuario>/KoniSynth/rhythms/<motor>/User 1.mid ... User 8.mid (si falta, la ranura queda vacía)
//   Tipo 0, 96 ticks por negra. Nombre: meta "track name". Batería en el canal 10 con notas GM (las mismas que el teclado)
//   Rejilla según el compás y las posiciones de las notas:
//     4/4, semicorcheas (24 ticks): 16 pasos (un compás) o 32 (dos)
//     3/4, semicorcheas: 12 pasos (vals; el contador salta las posiciones 4-5 y 8-9, como los de fábrica)
//     4/4 con las notas en tresillo de corchea (32 ticks): 12 pasos (shuffle)
//   Niveles por velocity: suave 57, normal 95, acento 127 (los 'o', 'x', 'X' de los patrones de fábrica, ×127). Al leer se
//   cuantiza: < 76 suave, < 111 normal, el resto acento; la posición, al paso más cercano. Notas fuera del mapa o de la
//   longitud: se ignoran (se cuentan en 'ignored')
//   Bajo automático (solo Omnichord): canal 2, escrito en Do: C3 raíz, C2 raíz una octava abajo, G3 quinta, E3 tercera
//   (el motor lo traspone al acorde pulsado); otras notas del canal 2 se ignoran
//   Secciones (formato ampliado, User/Drum Machine/DESIGN-rhythm-format.md): un ritmo puede llevar A, B, FILL A, FILL B e
//   INTRO, una tras otra; cada una empieza con un meta de marcador con su nombre y su meta de rejilla
//   ("KoniSynth rhythm: 20 steps, 4 per beat, part1 16"). Rejilla: 1-32 pasos a 3, 4, 6 u 8 por negra (TR-808 PRE-SCALE
//   1-4 = 3, 6, 4, 8 por negra, Owner's Manual p. 1, 14, 17); part1: largo de la 1.ª parte de la 808 (1st PART, OM
//   p. 16-19). Un fichero sin marcadores es solo la sección A (los de antes)
//   Memoria de la TR-808 (banco tr808): rhythms/TR-808/01.mid ... 16.mid (1-12 BASIC RHYTHM, 13-16 INTRO/FILL IN), cada uno
//   con A y B: los 32 patrones del aparato (OM p. 19, 22). Al principio, los ritmos de fábrica (Tr808Factory)
//   Memoria del TR-909 (banco tr909): rhythms/TR-909/01.mid ... 96.mid (1-48 banco I, 49-96 banco II; 16 por grupo de
//   patrones) y tracks.txt. La cabecera del patrón va en el meta de rejilla ("..., shuffle 3, flam 4, chained"), TOTAL ACCENT
//   en un meta de texto ("KoniSynth accent: X...X..."), y un flam son dos notas: la de adorno (95) en el paso y la principal
//   (127) dos ticks después
//   Memoria del TR-727 (banco tr727): rhythms/TR-727/01.mid ... 64.mid (grupos A-D, 16 cada uno). Igual que el 909; la fila
//   de acento lleva 'x' (débil) o 'X' (fuerte)
// Un banco por motor con ritmos (Spec): carriles que admite, si tiene niveles, bajo y rejilla de tresillo
namespace UserRhythms
{
constexpr int numSlots = 8;
constexpr int ticksPerQuarter = 96;
constexpr int bassChannel = 2;
inline const juce::String gridMark { "KoniSynth rhythm:" }; // meta de texto con la rejilla exacta (ver read)
inline const juce::String accentMark { "KoniSynth accent:" }; // meta de texto con la fila TOTAL ACCENT del TR-909
// Meta de texto con los pasos que el último paso dejó fuera (606, 909: la memoria del aparato los conserva y vuelven al
// alargar el patrón): "KoniSynth kept: <carril>=<celdas> ... A=<TOTAL ACCENT>". No son notas: el motor y un DAW no los tocan
inline const juce::String keptMark { "KoniSynth kept:" };

// tr808 / tr606 / tr909 / tr727 / tr707: memoria de patrones del panel de la 808 / del 606 / del 909 / del 727 / del 707 (no
// son User 1-8). Solo al final
enum class Target { drums, omnichord, vl1, tr808, tr606, tr909, tr727, tr707, count };

// Secciones de un ritmo (formato ampliado). Los nombres son los marcadores del fichero
constexpr int numSections = 5;
enum Section { secA, secB, secFillA, secFillB, secIntro };
inline const char* sectionName (int k)
{
    static const char* names[numSections] { "A", "B", "FILL A", "FILL B", "INTRO" };
    return k >= 0 && k < numSections ? names[k] : "";
}
// Pasos por negra admitidos (808 PRE-SCALE 1-4 = 3, 6, 4, 8) y largo máximo de una sección
inline bool validGrid (int perBeat) { return perBeat == 3 || perBeat == 4 || perBeat == 6 || perBeat == 8; }
constexpr int maxSteps = 32;

struct Spec
{
    const char* folder;   // subcarpeta de rhythms/
    LaneMask lanes;       // bit por DrumSlot admitido (RhythmPatterns.h laneBit)
    bool levels;          // suave / normal / acento; sin niveles, todo golpe es 'x'
    bool bass;            // carril de bajo automático (DrumSlot::Bass)
    bool triplets;        // rejilla de 12 pasos a 3 por tiempo (shuffle)
    bool onePerStep;      // VL-1 sin Poly: un solo sonido por paso (un único generador de ritmo). Lo aplican el motor al
                          // tocar (VL1::hitUserStep) y el editor al dibujar; el fichero guarda todos los golpes
    bool emptyAllowed = false; // 808: un patrón borrado (sin golpes) es válido: tiene largo y rejilla
    bool tr909 = false;        // 909: flam ('F'), TOTAL ACCENT y cabecera (shuffle, flam, cadena); en los demás se quitan
    bool tr727 = false;        // 727: golpe sí / no, flam en congas y timbales, acento débil ('x') o fuerte ('X'), shuffle y flam
    bool tr707 = false;        // 707 (con tr727: la misma plataforma): flam en las cajas y los toms, sus parejas (pairs707)
};

// TR-727: los dos sonidos de un canal (contador y DAC comunes: el segundo corta al primero, HARDWARE.md §9.4) y la quijada
// con la campana (canales distintos, pero una sola fila del LCD: un punto fijo o intermitente por paso [E]): uno por paso
inline const std::array<std::pair<DrumSlot, DrumSlot>, 6>& pairs727()
{
    using S = DrumSlot;
    static const std::array<std::pair<DrumSlot, DrumSlot>, 6> p { { { S::BGH, S::BGL }, { S::CGM, S::CGO }, { S::AGH, S::AGL },
                                                                    { S::CA, S::MA }, { S::WHS, S::WHL }, { S::QJ, S::CHM } } };
    return p;
}
// TR-707, igual (User/Drum Machine/TR-707/RESEARCH.md §2 y §5): bombos, cajas, Rim Shot / Cowbell, Hand Clap / Tambourine y
// charles comparten canal; crash y ride, la fila CYMBAL del LCD
inline const std::array<std::pair<DrumSlot, DrumSlot>, 6>& pairs707()
{
    using S = DrumSlot;
    static const std::array<std::pair<DrumSlot, DrumSlot>, 6> p { { { S::AB, S::BD }, { S::SD, S::ES }, { S::RS, S::CB },
                                                                    { S::CP, S::TB }, { S::CH, S::OH }, { S::CY, S::RD } } };
    return p;
}

// Carriles nuevos (MT, RD, conga alta apagada / abierta, quijada) cuyas notas GM caían antes en otro carril (47 en HT; 51 y
// 59 en CY; 62 y 63 en LC; 58 en MA): los kits anteriores y el Omnichord los tocan con la voz de aquel carril
// (DrumMachine.h slotVoice), así un fichero de antes suena igual
// Igual AB (35) y ES (40), los carriles del bombo 1 y la caja 2 del TR-707, que antes caían en BD y SD
constexpr LaneMask splitLanes = laneBit (DrumSlot::MT) | laneBit (DrumSlot::RD) | laneBit (DrumSlot::CGM) | laneBit (DrumSlot::CGO)
                              | laneBit (DrumSlot::QJ) | laneBit (DrumSlot::AB) | laneBit (DrumSlot::ES);

inline const Spec& spec (Target t)
{
    // VL-1: Pock, Peek y Noise van en los carriles BD, RS y CH (notas GM 36, 37 y 42).
    // Omnichord (su caja de ritmos es la del CR-78): los carriles de siempre y los que se separaron de ellos; los del set
    // latino del 727 se ignoran, como antes sus notas
    static const Spec specs[] = {
        { "Drum Machine", allDrumLanes,                                                 true,  false, true,  false },
        { "Omnichord",    legacyDrumLanes | splitLanes | laneBit (DrumSlot::Bass),      true,  true,  true,  false },
        { "Casio VL-1",   laneBit (DrumSlot::BD) | laneBit (DrumSlot::RS) | laneBit (DrumSlot::CH), false, false, false, true },
        { "TR-808",       allDrumLanes,                                                 true,  false, true,  false, true },
        // TR-606: sus 7 instrumentos (el acento va en los golpes, 'X'); un patrón borrado es válido, como en la 808
        { "TR-606",       laneBit (DrumSlot::BD) | laneBit (DrumSlot::SD) | laneBit (DrumSlot::LT) | laneBit (DrumSlot::HT)
                              | laneBit (DrumSlot::CY) | laneBit (DrumSlot::OH) | laneBit (DrumSlot::CH), true, false, true, false, true },
        // TR-909: sus 11 instrumentos (HC en el carril CP, crash en CY, ride en RD; DrumMachine.h slotVoice)
        { "TR-909",       laneBit (DrumSlot::BD) | laneBit (DrumSlot::SD) | laneBit (DrumSlot::LT) | laneBit (DrumSlot::MT)
                              | laneBit (DrumSlot::HT) | laneBit (DrumSlot::RS) | laneBit (DrumSlot::CP) | laneBit (DrumSlot::CH)
                              | laneBit (DrumSlot::OH) | laneBit (DrumSlot::CY) | laneBit (DrumSlot::RD), true, false, true, false, true, true },
        // TR-727: sus 15 sonidos (DrumMachine.h kitKeyLane, carriles del set latino)
        { "TR-727",       laneBit (DrumSlot::BGH) | laneBit (DrumSlot::BGL) | laneBit (DrumSlot::CGM) | laneBit (DrumSlot::CGO)
                              | laneBit (DrumSlot::LC) | laneBit (DrumSlot::TBH) | laneBit (DrumSlot::TBL) | laneBit (DrumSlot::AGH)
                              | laneBit (DrumSlot::AGL) | laneBit (DrumSlot::CA) | laneBit (DrumSlot::MA) | laneBit (DrumSlot::WHS)
                              | laneBit (DrumSlot::WHL) | laneBit (DrumSlot::QJ) | laneBit (DrumSlot::CHM),
                          true, false, true, false, true, false, true },
        // TR-707: sus 15 sonidos (bombo 1 en AB, bombo 2 en BD, caja 1 en SD, caja 2 en ES; DrumMachine.h kitKeyLane)
        { "TR-707",       laneBit (DrumSlot::AB) | laneBit (DrumSlot::BD) | laneBit (DrumSlot::SD) | laneBit (DrumSlot::ES)
                              | laneBit (DrumSlot::LT) | laneBit (DrumSlot::MT) | laneBit (DrumSlot::HT) | laneBit (DrumSlot::RS)
                              | laneBit (DrumSlot::CB) | laneBit (DrumSlot::CP) | laneBit (DrumSlot::TB) | laneBit (DrumSlot::CH)
                              | laneBit (DrumSlot::OH) | laneBit (DrumSlot::CY) | laneBit (DrumSlot::RD),
                          true, false, true, false, true, false, true, true },
    };
    static_assert (sizeof (specs) / sizeof (specs[0]) == (size_t) Target::count, "una Spec por banco");
    return specs[(size_t) t];
}

// Variable de entorno para las pruebas (Tests/test_rhythms.py): otra carpeta raíz de ritmos, sin tocar la del usuario
inline juce::File rootFolder()
{
    const auto env = juce::SystemStats::getEnvironmentVariable ("KONISYNTH_RHYTHMS_DIR", {});
    if (env.isNotEmpty() && juce::File::isAbsolutePath (env))
        return juce::File (env);
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("KoniSynth").getChildFile ("rhythms");
}

// Bajo: carácter del carril <-> nota del canal 2
inline int bassNote (char c) { return c == 'r' ? 48 : c == 'R' ? 36 : c == 'f' ? 55 : c == 't' ? 52 : -1; }
inline char bassChar (int note) { return note == 48 ? 'r' : note == 36 ? 'R' : note == 55 ? 'f' : note == 52 ? 't' : 0; }

struct Rhythm
{
    juce::String name;
    int numSteps = 16, stepsPerBeat = 4;          // 16/32 a 4 por tiempo; 12 a 4 (vals) o a 3 (tresillo); 808: 1-32 a 3/4/6/8
    int part1 = 0;                                // 808: pasos de la 1.ª parte (1-16); 0 = sin partes (hasta 16, todo es 1.ª)
    std::array<std::string, (size_t) DrumSlot::count> lanes; // un carácter por paso ('.', 'o', 'x', 'X'; 909: 'F' flam); vacío = sin carril
    int ignored = 0;                              // notas descartadas al leer
    // 909: cabecera (shuffle = tecla - 1, flam = tecla - 9; tras CLEAR, 0 y 4: tecla 13) y TOTAL ACCENT ('X' por paso; vacío = ninguno)
    int shuffle = 0, flam = 4;
    bool chained = false;
    std::string totalAccent;

    // Pasos conservados más allá de numSteps (606, 909): kept[carril] = celdas de numSteps en adelante; keptAccent, la fila
    // TOTAL ACCENT. No suenan; vuelven al alargar el patrón (resize)
    std::array<std::string, (size_t) DrumSlot::count> kept;
    std::string keptAccent;

    bool isWaltz() const { return numSteps == 12 && stepsPerBeat == 4; }
    void clear (int steps, int perBeat)
    {
        numSteps = steps; stepsPerBeat = perBeat; part1 = 0;
        shuffle = 0; flam = 4; chained = false;
        totalAccent.clear();
        keptAccent.clear();
        for (auto& l : lanes) l.clear();
        for (auto& k : kept) k.clear();
    }
    // Largo de la 1.ª parte (808): part1, o todo hasta 16 pasos
    int firstPart() const { return part1 > 0 ? juce::jmin (part1, numSteps) : juce::jmin (numSteps, 16); }
    // Cambia el largo (LAST STEP del 606 y del 909, SCALE del 909). Como en la memoria del aparato, los pasos que quedan
    // fuera se conservan (kept) y vuelven al alargar (909: Lemus sequencer.md; 606: la memoria guarda los 16 pasos [E])
    void resize (int steps)
    {
        steps = juce::jlimit (1, maxSteps, steps);
        const auto fit = [this, steps] (std::string& l, std::string& k)
        {
            if (l.empty() && k.empty()) return;
            auto all = l;
            all.resize ((size_t) numSteps, '.');
            all += k;
            if (all.size() < (size_t) steps) all.resize ((size_t) steps, '.');
            l = all.substr (0, (size_t) steps);
            k = all.substr ((size_t) steps);
            if (k.find_first_not_of ('.') == std::string::npos) k.clear();
        };
        for (size_t s = 0; s < lanes.size(); ++s)
            fit (lanes[s], kept[s]);
        fit (totalAccent, keptAccent);
        if (totalAccent.find_first_not_of ('.') == std::string::npos) totalAccent.clear();
        numSteps = steps;
    }
    // Texto del meta keptMark ("" si no hay nada conservado) y su lectura
    juce::String keptText() const
    {
        juce::String out;
        for (size_t s = 0; s < kept.size(); ++s)
            if (kept[s].find_first_not_of ('.') != std::string::npos)
                out << (out.isEmpty() ? "" : " ") << (int) s << "=" << juce::String (kept[s]);
        if (keptAccent.find ('X') != std::string::npos)
            out << (out.isEmpty() ? "" : " ") << "A=" << juce::String (keptAccent);
        return out;
    }
    void readKept (const juce::String& text)
    {
        for (const auto& tok : juce::StringArray::fromTokens (text, " ", {}))
        {
            const auto key = tok.upToFirstOccurrenceOf ("=", false, false);
            const auto cells = tok.fromFirstOccurrenceOf ("=", false, false).substring (0, maxSteps).toStdString();
            if (cells.empty() || cells.find_first_not_of (".xXF") != std::string::npos) continue;
            if (key == "A") keptAccent = cells;
            else if (const auto s = key.getIntValue(); key.containsOnly ("0123456789") && s >= 0 && s < (int) DrumSlot::count)
                kept[(size_t) s] = cells;
        }
    }
    void set (DrumSlot slot, int step, char level)
    {
        auto& l = lanes[(size_t) slot];
        if (l.empty()) l.assign ((size_t) numSteps, '.');
        auto& c = l[(size_t) step];
        const auto rank = [] (char ch) { return ch == 'F' ? 4 : ch == 'X' ? 3 : ch == 'x' ? 2 : ch == 'o' ? 1 : 0; };
        if (rank (level) > rank (c)) c = level; // dos notas en el mismo paso: la más fuerte
    }
    void setBass (int step, char c) // dos notas de bajo en el mismo paso: la última
    {
        auto& l = lanes[(size_t) DrumSlot::Bass];
        if (l.empty()) l.assign ((size_t) numSteps, '.');
        l[(size_t) step] = c;
    }
    int hits() const
    {
        int n = 0;
        for (const auto& l : lanes)
            for (const auto c : l) n += c != '.';
        return n;
    }
};

// Carril -> nota GM al escribir (las del teclado del motor, Engines/DrumMachine.h gmVoice). Un fichero guarda notas, no
// índices de carril: añadir o reordenar carriles no cambia los ficheros escritos
inline int gmNote (DrumSlot s)
{
    static constexpr int notes[] = { 36, 38, 37, 39, 42, 46, 49, 56, 45, 50, 64, 70, 75, 54, 73,
                                     // MT 47 (GM Low-Mid Tom; TR-909 MT 45/47, service notes p.14), RD 51 (GM Ride 1; 909 ride 51),
                                     // set latino del 727: notas GM (User/Drum Machine/TR-727/HARDWARE.md §6, propuesta [E]: el mapa
                                     // del aparato no se ha leído); quijada 58 (Vibraslap, como la del Mini Pops 7) y Star Chime 84
                                     // (GM no tiene campanillas: 84 es Belltree en GS)
                                     47, 51, 60, 61, 62, 63, 65, 66, 67, 68, 69, 71, 72, 58, 84,
                                     // TR-707: bombo 1 en 35 (Acoustic Bass Drum) y caja 2 en 40 (Electric Snare), su mapa de
                                     // fábrica (Setting A, SN p. 13; User/Drum Machine/TR-707/RESEARCH.md §7)
                                     35, 40,
                                     // PAiA 3750: wood block en 76 (GM Hi Wood Block)
                                     76 };
    static_assert (std::size (notes) == (size_t) DrumSlot::Bass, "una nota por carril de percusión");
    const auto i = (size_t) s;
    return i < std::size (notes) ? notes[i] : -1;
}

// Nota GM -> carril al leer (con los alias del mapa GM que el teclado ya acepta); -1 = sin carril. Las notas que en la 1.1.0
// caían en otro carril (47 en HT; 51 y 59 en CY; 58 en MA; 62 y 63 en LC) van ahora a su carril propio (splitLanes), que en los
// kits anteriores suena con la misma voz que antes. 45 sigue en LT: es la nota con la que se han escrito siempre los ficheros
// del carril LT (aunque en el TR-909 la 45 sea el tom medio)
inline int slotForNote (int note)
{
    using S = DrumSlot;
    switch (note)
    {
        case 35:          return (int) S::AB; // TR-707 bombo 1; en los demás kits suena como BD (slotVoice)
        case 36:          return (int) S::BD;
        case 38:          return (int) S::SD;
        case 40:          return (int) S::ES; // TR-707 caja 2; en los demás, como SD
        case 37:          return (int) S::RS;
        case 39:          return (int) S::CP;
        case 42: case 44: return (int) S::CH;
        case 46:          return (int) S::OH;
        case 49: case 52: case 55: case 57: return (int) S::CY;
        case 51: case 59: return (int) S::RD;
        case 56:          return (int) S::CB;
        case 41: case 43: case 45: return (int) S::LT;
        case 47:          return (int) S::MT;
        case 48: case 50: return (int) S::HT;
        case 60:          return (int) S::BGH;
        case 61:          return (int) S::BGL;
        case 62:          return (int) S::CGM;
        case 63:          return (int) S::CGO;
        case 64:          return (int) S::LC;
        case 65:          return (int) S::TBH;
        case 66:          return (int) S::TBL;
        case 67:          return (int) S::AGH;
        case 68:          return (int) S::AGL;
        case 69:          return (int) S::CA;
        case 70:          return (int) S::MA;
        case 71:          return (int) S::WHS;
        case 72:          return (int) S::WHL;
        case 58:          return (int) S::QJ; // quijada (Vibraslap); en el Mini Pops 7 suena su quijada, como antes en el carril MA
        case 84:          return (int) S::CHM;
        case 75:          return (int) S::CL;
        case 76: case 77: return (int) S::WB; // PAiA 3750 (GM Hi / Low Wood Block)
        case 54:          return (int) S::TB;
        case 73: case 74: return (int) S::GU;
        default:          return -1;
    }
}

inline char levelFor (int velocity) { return velocity < 76 ? 'o' : velocity < 111 ? 'x' : 'X'; }
inline int velocityFor (char level) { return level == 'X' ? 127 : level == 'x' ? 95 : level == 'o' ? 57 : 0; }

// Ritmo con secciones (formato ampliado): las que trae el fichero
struct Sections
{
    std::array<Rhythm, numSections> sec;
    std::array<bool, numSections> has {};
};

// Lee las secciones de un MIDI. Devuelve false (con el motivo) si no se puede leer o no tiene ninguna sección con notas del
// mapa ni con rejilla declarada (una sección vacía con su rejilla es válida: un patrón de la 808 borrado tiene largo)
inline bool readSections (juce::InputStream& in, const juce::String& fallbackName, Sections& out, juce::String& error)
{
    juce::MidiFile mf;
    if (! mf.readFrom (in)) { error = "not a MIDI file"; return false; }
    const auto tpq = (int) mf.getTimeFormat();
    if (tpq <= 0) { error = "SMPTE time format is not supported"; return false; }

    // Todas las pistas juntas (un tipo 1 exportado de un DAW suele llevar el tempo aparte)
    juce::MidiMessageSequence all;
    for (int t = 0; t < mf.getNumTracks(); ++t)
        all.addSequence (*mf.getTrack (t), 0.0);
    all.sort();

    struct Raw
    {
        double start = 0.0;
        bool seen = false;
        int markSteps = 0, markPerBeat = 0, markPart1 = 0;
        int markShuffle = 0, markFlam = 4; // 909: cabecera (por defecto, la de CLEAR)
        bool markChained = false;
        juce::String accent;               // 909: fila TOTAL ACCENT
        juce::String kept;                 // pasos conservados más allá del último (keptMark)
        std::vector<std::pair<double, std::pair<int, int>>> notes; // (tick relativo, (nota, velocity)) del canal 10
        std::vector<std::pair<double, int>> bass;                  // (tick relativo, nota) del canal 2
    };
    std::array<Raw, numSections> raw;
    raw[secA].seen = true; // sin marcadores, todo es la sección A
    juce::String name;
    int num = 4, den = 4, cur = secA;
    for (const auto* e : all)
    {
        const auto& m = e->message;
        const auto tick = m.getTimeStamp();
        if (m.isTrackNameEvent() && name.isEmpty()) name = m.getTextFromTextMetaEvent().trim();
        else if (m.isTimeSignatureMetaEvent()) m.getTimeSignatureInfo (num, den);
        else if (m.isMetaEvent() && m.getMetaEventType() == 6) // marcador: empieza una sección
        {
            const auto text = m.getTextFromTextMetaEvent().trim().toUpperCase();
            for (int k = 0; k < numSections; ++k)
                if (text == sectionName (k))
                {
                    cur = k;
                    raw[(size_t) k] = Raw();
                    raw[(size_t) k].seen = true;
                    raw[(size_t) k].start = tick;
                    if (k != secA && raw[secA].notes.empty() && raw[secA].bass.empty() && raw[secA].markSteps == 0)
                        raw[secA].seen = false; // el fichero empieza por otra sección
                }
        }
        else if (m.isTextMetaEvent() && m.getTextFromTextMetaEvent().startsWith (gridMark))
        {
            // Rejilla declarada por KoniSynth al guardar ("KoniSynth rhythm: 12 steps, 3 per beat[, part1 8]"): manda sobre la
            // deducción
            auto& r = raw[(size_t) cur];
            const auto txt = m.getTextFromTextMetaEvent().fromFirstOccurrenceOf (":", false, false);
            r.markSteps = txt.upToFirstOccurrenceOf ("steps", false, false).trim().getIntValue();
            r.markPerBeat = txt.fromFirstOccurrenceOf (",", false, false).trim().getIntValue();
            r.markPart1 = txt.contains ("part1") ? txt.fromFirstOccurrenceOf ("part1", false, false).trim().getIntValue() : 0;
            // 909: ", shuffle s, flam f, chained" (ausentes: los de CLEAR)
            if (txt.contains ("shuffle")) r.markShuffle = juce::jlimit (0, 6, txt.fromFirstOccurrenceOf ("shuffle", false, false).trim().getIntValue());
            if (txt.contains ("flam")) r.markFlam = juce::jlimit (0, 7, txt.fromFirstOccurrenceOf ("flam", false, false).trim().getIntValue());
            r.markChained = txt.contains ("chained");
        }
        else if (m.isTextMetaEvent() && m.getTextFromTextMetaEvent().startsWith (accentMark))
            raw[(size_t) cur].accent = m.getTextFromTextMetaEvent().fromFirstOccurrenceOf (":", false, false).trim();
        else if (m.isTextMetaEvent() && m.getTextFromTextMetaEvent().startsWith (keptMark))
            raw[(size_t) cur].kept = m.getTextFromTextMetaEvent().fromFirstOccurrenceOf (":", false, false).trim();
        else if (m.isNoteOn() && m.getChannel() == 10) raw[(size_t) cur].notes.push_back ({ tick - raw[(size_t) cur].start, { m.getNoteNumber(), m.getVelocity() } });
        else if (m.isNoteOn() && m.getChannel() == bassChannel) raw[(size_t) cur].bass.push_back ({ tick - raw[(size_t) cur].start, m.getNoteNumber() });
    }

    auto any = false;
    for (int k = 0; k < numSections; ++k)
    {
        const auto& r = raw[(size_t) k];
        auto& s = out.sec[(size_t) k];
        out.has[(size_t) k] = false;
        const auto marked = r.markSteps >= 1 && r.markSteps <= maxSteps && validGrid (r.markPerBeat);
        if (! r.seen || (r.notes.empty() && r.bass.empty() && ! marked))
            continue;
        // Rejilla: la declarada; si no, 3/4 = vals; si todas las notas caen en tresillo de corchea y alguna no en
        // semicorchea, shuffle; si no, semicorcheas en 16 o 32 pasos
        const auto q16 = tpq / 4.0, q12 = tpq / 3.0;
        const auto on = [] (double t, double q) { return std::abs (t / q - std::round (t / q)) < 0.1; };
        bool allTriplet = true, someOff16 = false;
        for (const auto& n : r.notes) { allTriplet = allTriplet && on (n.first, q12); someOff16 = someOff16 || ! on (n.first, q16); }
        for (const auto& b : r.bass)  { allTriplet = allTriplet && on (b.first, q12); someOff16 = someOff16 || ! on (b.first, q16); }
        if (marked)
        {
            s.clear (r.markSteps, r.markPerBeat);
            s.part1 = juce::jlimit (0, 16, r.markPart1);
        }
        else if (num == 3 && den == 4) s.clear (12, 4);
        else if (num != 3 && allTriplet && someOff16) s.clear (12, 3);
        else
        {
            double last = 0.0;
            for (const auto& n : r.notes) last = std::max (last, n.first);
            for (const auto& b : r.bass)  last = std::max (last, b.first);
            s.clear (std::round (last / q16) >= 16.0 ? 32 : 16, 4);
        }
        const auto stepTicks = (double) tpq / s.stepsPerBeat;
        s.ignored = 0;
        s.shuffle = r.markShuffle;
        s.flam = r.markFlam;
        s.chained = r.markChained;
        s.readKept (r.kept);
        if (r.accent.isNotEmpty())
        {
            s.totalAccent.assign ((size_t) s.numSteps, '.');
            for (int i = 0; i < juce::jmin (s.numSteps, r.accent.length()); ++i)
                if (r.accent[i] == 'X' || r.accent[i] == 'x') s.totalAccent[(size_t) i] = (char) r.accent[i]; // 727: x = débil
        }
        // Flam: dos notas del mismo carril en un paso, la primera sin acento y la segunda, más tarde, con acento -> 'F'.
        // first[(carril, paso)] = (tick, nivel) de la primera nota leída
        std::map<std::pair<int, int>, std::pair<double, char>> first;
        for (const auto& [tick, nv] : r.notes)
        {
            const auto step = (int) std::round (tick / stepTicks);
            const auto slot = slotForNote (nv.first);
            if (slot < 0 || step < 0 || step >= s.numSteps) { ++s.ignored; continue; }
            const auto level = levelFor (nv.second);
            const auto [it, isFirst] = first.insert ({ { slot, step }, { tick, level } });
            if (! isFirst && level == 'X' && it->second.second != 'X' && tick > it->second.first)
                s.lanes[(size_t) slot][(size_t) step] = 'F';
            else
                s.set ((DrumSlot) slot, step, level);
        }
        for (const auto& [tick, note] : r.bass)
        {
            const auto step = (int) std::round (tick / stepTicks);
            const auto c = bassChar (note);
            if (c == 0 || step < 0 || step >= s.numSteps) { ++s.ignored; continue; }
            s.setBass (step, c);
        }
        s.name = name.isNotEmpty() ? name : fallbackName;
        out.has[(size_t) k] = true;
        any = true;
    }
    if (! any) { error = "no drum notes on MIDI channel 10"; return false; }
    return true;
}

// Lee un ritmo de un MIDI (su sección A). Devuelve false (con el motivo) si no se puede leer o no tiene ninguna nota del
// mapa
inline bool read (juce::InputStream& in, const juce::String& fallbackName, Rhythm& out, juce::String& error)
{
    Sections all;
    if (! readSections (in, fallbackName, all, error)) return false;
    if (! all.has[secA] || all.sec[secA].hits() == 0) { error = "no notes of the drum map inside the pattern length"; return false; }
    out = all.sec[secA];
    return true;
}

inline bool read (const juce::File& file, Rhythm& out, juce::String& error)
{
    juce::FileInputStream in (file);
    if (! in.openedOk()) { error = "cannot open " + file.getFullPathName(); return false; }
    return read (in, file.getFileNameWithoutExtension(), out, error);
}

// Ajusta un ritmo leído a lo que admite un motor: quita carriles que no tiene, aplana niveles y rechaza el tresillo donde
// no cabe. Lo quitado se suma a 'ignored'. Los golpes simultáneos del VL-1 se conservan (con Poly suenan juntos; sin Poly,
// el motor toca el del primer carril: BD, RS, CH)
inline bool restrict (Rhythm& r, const Spec& s, juce::String& error)
{
    if (! s.triplets && r.stepsPerBeat != 4) { error = "the triplet (shuffle) grid is not available on this engine"; return false; }
    // Las rejillas libres (1-32 pasos a 3/4/6/8) son de la memoria de la 808; los bancos User siguen con 16/32 a 4, 12 a 4
    // (vals) y 12 a 3 (tresillo), las que dibujan el editor de ritmos y los contadores de 16
    const auto classic = (r.stepsPerBeat == 4 && (r.numSteps == 16 || r.numSteps == 32 || r.numSteps == 12))
                         || (r.stepsPerBeat == 3 && r.numSteps == 12);
    if (! s.emptyAllowed && ! classic) { error = "this grid (" + juce::String (r.numSteps) + " steps, " + juce::String (r.stepsPerBeat)
                                                 + " per beat) is only for the TR-808 memories"; return false; }
    // Bombo 1 y caja 2 del TR-707 (AB, ES) en un banco que no los tiene pero sí BD y SD: a esos (antes de esos carriles, las
    // notas 35 y 40 se leían como BD y SD), con el golpe más fuerte si coinciden
    for (const auto& [from, to] : { std::pair<DrumSlot, DrumSlot> { DrumSlot::AB, DrumSlot::BD }, { DrumSlot::ES, DrumSlot::SD } })
    {
        auto& l = r.lanes[(size_t) from];
        if (l.empty() || (s.lanes & laneBit (from)) != 0 || (s.lanes & laneBit (to)) == 0) continue;
        for (size_t i = 0; i < l.size(); ++i)
            if (l[i] != '.') r.set (to, (int) i, l[i]);
        l.clear();
    }
    for (int k = 0; k < (int) DrumSlot::count; ++k)
    {
        auto& l = r.lanes[(size_t) k];
        if (l.empty()) continue;
        if ((s.lanes & laneBit ((DrumSlot) k)) == 0)
        {
            for (const auto c : l) r.ignored += c != '.';
            l.clear();
        }
        else if (! s.levels && k != (int) DrumSlot::Bass)
        {
            for (auto& c : l) if (c != '.') c = 'x';
        }
        else if (! s.tr909 && ! s.tr727)
        {
            for (auto& c : l) if (c == 'F') c = 'X'; // flam: solo el 909 y el 727; en los demás, la nota principal
        }
    }
    if (s.tr727) // 727 / 707: golpe sí / no ('x'); flam ('F') en congas y timbales (727) o cajas y toms (707); un sonido por canal y paso
    {
        using S = DrumSlot;
        for (int k = 0; k < (int) DrumSlot::count; ++k)
        {
            const auto slot = (S) k;
            const auto flamOk = s.tr707 ? slot == S::SD || slot == S::ES || slot == S::LT || slot == S::MT || slot == S::HT
                                        : slot == S::CGM || slot == S::CGO || slot == S::LC || slot == S::TBH || slot == S::TBL;
            for (auto& c : r.lanes[(size_t) k])
                if (c != '.') c = flamOk && c == 'F' ? 'F' : 'x';
        }
        for (const auto& [a, b] : s.tr707 ? pairs707() : pairs727())
        {
            auto& la = r.lanes[(size_t) a];
            auto& lb = r.lanes[(size_t) b];
            for (size_t i = 0; i < la.size() && i < lb.size(); ++i)
                if (la[i] != '.' && lb[i] != '.') la[i] = '.'; // los dos de la pareja: queda el segundo (el último escrito)
        }
        for (auto& c : r.totalAccent)
            if (c != '.' && c != 'x' && c != 'X') c = '.';
        r.shuffle = juce::jlimit (0, 4, r.shuffle);
        r.flam = juce::jlimit (0, 4, r.flam); // teclas 9-13 (OM p. 20-21 [L]); sin cabecera, 4 (la de CLEAR del 909)
        // chained: la cadena (OM p. 29), como el 909
    }
    else if (! s.tr909)
    {
        if (! s.levels) r.totalAccent.clear(); // con acentos, la fila es la pista AC del paso (stepVelocity)
        r.shuffle = 0;
        r.flam = 4;
        r.chained = false;
    }
    else // 909: RS, HC, OH, crash y ride solo tienen golpe (sí / no); flam solo en BD, SD y toms
        for (int k = 0; k < (int) DrumSlot::count; ++k)
        {
            const auto slot = (DrumSlot) k;
            const auto onOff = slot == DrumSlot::RS || slot == DrumSlot::CP || slot == DrumSlot::OH || slot == DrumSlot::CY
                            || slot == DrumSlot::RD;
            const auto noFlam = onOff || slot == DrumSlot::CH;
            for (auto& c : r.lanes[(size_t) k])
                if (c != '.' && (onOff || (noFlam && c == 'F')))
                    c = onOff ? 'x' : 'X';
                else if (c == 'o') // sin nivel suave: normal
                    c = 'x';
        }
    if (r.hits() == 0 && ! s.emptyAllowed) { error = "no notes this engine can play"; return false; }
    return true;
}

inline bool read (const juce::File& file, const Spec& s, Rhythm& out, juce::String& error)
{
    return read (file, out, error) && restrict (out, s, error);
}

inline bool readSections (const juce::File& file, Sections& out, juce::String& error)
{
    juce::FileInputStream in (file);
    if (! in.openedOk()) { error = "cannot open " + file.getFullPathName(); return false; }
    return readSections (in, file.getFileNameWithoutExtension(), out, error);
}

// Patrón de duraciones (VL-1: cada paso, un sonido y su duración en ticks) -> rejilla de pasos de stepTicks. Si el patrón
// dura menos que un compás de 16 (o el vals de 12), se repite hasta llenarlo; lo que no cae en la rejilla, false
inline bool fromDurations (const int* lane, const int* ticks, int n, int stepTicks, int ticksPerBeat, Rhythm& out)
{
    int total = 0;
    for (int i = 0; i < n; ++i) total += ticks[i];
    if (stepTicks <= 0 || total % stepTicks != 0) return false;
    const auto steps = total / stepTicks;
    const auto beats = total / ticksPerBeat;
    const auto waltz = total % ticksPerBeat == 0 && beats % 3 == 0 && beats % 4 != 0;
    const auto target = waltz ? 12 : steps <= 16 ? 16 : 32;
    if (target % steps != 0) return false;
    out.clear (target, 4);
    for (int rep = 0; rep < target / steps; ++rep)
    {
        int t = 0;
        for (int i = 0; i < n; ++i)
        {
            out.set ((DrumSlot) lane[i], rep * steps + t / stepTicks, 'x');
            t += ticks[i];
        }
    }
    return true;
}

// Notas de una sección desde el tick 'at' (nota de medio paso de duración, como un disparo de batería); devuelve su largo
inline double addSection (const Rhythm& r, juce::MidiMessageSequence& seq, double at, const char* marker)
{
    if (marker != nullptr)
        seq.addEvent (juce::MidiMessage::textMetaEvent (6, marker), at);
    // Cabecera del 909: solo si no es la de CLEAR (los ficheros de los demás bancos no cambian)
    const auto header = (r.shuffle != 0 ? ", shuffle " + juce::String (r.shuffle) : juce::String())
                      + (r.flam != 4 ? ", flam " + juce::String (r.flam) : juce::String())
                      + (r.chained ? ", chained" : "");
    seq.addEvent (juce::MidiMessage::textMetaEvent (1, gridMark + " " + juce::String (r.numSteps) + " steps, "
                                                       + juce::String (r.stepsPerBeat) + " per beat"
                                                       + (r.part1 > 0 ? ", part1 " + juce::String (r.part1) : juce::String())
                                                       + header), at);
    if (const auto kept = r.keptText(); kept.isNotEmpty())
        seq.addEvent (juce::MidiMessage::textMetaEvent (1, keptMark + " " + kept), at);
    if (r.totalAccent.find_first_not_of ('.') != std::string::npos)
        seq.addEvent (juce::MidiMessage::textMetaEvent (1, accentMark + " " + juce::String (r.totalAccent)), at);
    const auto stepTicks = (double) ticksPerQuarter / juce::jmax (1, r.stepsPerBeat);
    for (int s = 0; s < (int) DrumSlot::count; ++s)
    {
        const auto& lane = r.lanes[(size_t) s];
        const auto note = gmNote ((DrumSlot) s);
        if (lane.empty() || note < 0) continue;
        for (int i = 0; i < r.numSteps && i < (int) lane.size(); ++i)
            if (lane[(size_t) i] == 'F') // flam: adorno normal en el paso y la principal con acento 2 ticks después
            {
                seq.addEvent (juce::MidiMessage::noteOn (10, note, (juce::uint8) velocityFor ('x')), at + i * stepTicks);
                seq.addEvent (juce::MidiMessage::noteOff (10, note), at + i * stepTicks + 1.0);
                seq.addEvent (juce::MidiMessage::noteOn (10, note, (juce::uint8) velocityFor ('X')), at + i * stepTicks + 2.0);
                seq.addEvent (juce::MidiMessage::noteOff (10, note), at + (i + 0.5) * stepTicks);
            }
            else if (const auto v = velocityFor (lane[(size_t) i]); v > 0)
            {
                seq.addEvent (juce::MidiMessage::noteOn (10, note, (juce::uint8) v), at + i * stepTicks);
                seq.addEvent (juce::MidiMessage::noteOff (10, note), at + (i + 0.5) * stepTicks);
            }
    }
    return r.numSteps * stepTicks;
}

// Escribe las secciones presentes, una tras otra, con su marcador
inline bool writeSections (const Sections& sections, const juce::String& name, juce::OutputStream& out)
{
    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::textMetaEvent (3, name.isNotEmpty() ? name : "Pattern"), 0.0);
    seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0.0);
    seq.addEvent (juce::MidiMessage::tempoMetaEvent (500000), 0.0); // 120 BPM, informativo
    double at = 0.0;
    for (int k = 0; k < numSections; ++k)
        if (sections.has[(size_t) k])
            at += addSection (sections.sec[(size_t) k], seq, at, sectionName (k));
    seq.addEvent (juce::MidiMessage::endOfTrack(), at);
    seq.sort();
    seq.updateMatchedPairs();
    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (ticksPerQuarter);
    mf.addTrack (seq);
    return mf.writeTo (out, 0);
}

inline bool writeSections (const Sections& sections, const juce::String& name, const juce::File& file)
{
    file.getParentDirectory().createDirectory();
    juce::TemporaryFile tmp (file); // escritura atómica
    {
        juce::FileOutputStream out (tmp.getFile());
        if (! out.openedOk() || ! writeSections (sections, name, out)) return false;
    }
    return tmp.overwriteTargetFileWithTemporary();
}

// Escribe un ritmo como MIDI tipo 0 (nota de medio paso de duración, como un disparo de batería)
inline bool write (const Rhythm& r, juce::OutputStream& out)
{
    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::textMetaEvent (3, r.name.isNotEmpty() ? r.name : "User Rhythm"), 0.0);
    seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (r.isWaltz() ? 3 : 4, 4), 0.0);
    seq.addEvent (juce::MidiMessage::textMetaEvent (1, gridMark + " " + juce::String (r.numSteps) + " steps, "
                                                       + juce::String (r.stepsPerBeat) + " per beat"
                                                       + (r.part1 > 0 ? ", part1 " + juce::String (r.part1) : juce::String())), 0.0);
    seq.addEvent (juce::MidiMessage::tempoMetaEvent (500000), 0.0); // 120 BPM, informativo: el motor usa su propio tempo
    const auto stepTicks = (double) ticksPerQuarter / juce::jmax (1, r.stepsPerBeat);
    for (int s = 0; s < (int) DrumSlot::count; ++s)
    {
        const auto& lane = r.lanes[(size_t) s];
        const auto note = gmNote ((DrumSlot) s);
        if (lane.empty() || note < 0) continue;
        for (int i = 0; i < r.numSteps && i < (int) lane.size(); ++i)
            if (const auto v = velocityFor (lane[(size_t) i]); v > 0)
            {
                seq.addEvent (juce::MidiMessage::noteOn (10, note, (juce::uint8) v), i * stepTicks);
                seq.addEvent (juce::MidiMessage::noteOff (10, note), (i + 0.5) * stepTicks);
            }
    }
    // Bajo automático en el canal 2, una corchea de duración como mínimo audible (el motor fija la suya)
    const auto& bassLane = r.lanes[(size_t) DrumSlot::Bass];
    for (int i = 0; i < r.numSteps && i < (int) bassLane.size(); ++i)
        if (const auto note = bassNote (bassLane[(size_t) i]); note >= 0)
        {
            seq.addEvent (juce::MidiMessage::noteOn (bassChannel, note, (juce::uint8) 95), i * stepTicks);
            seq.addEvent (juce::MidiMessage::noteOff (bassChannel, note), (i + 0.5) * stepTicks);
        }
    seq.addEvent (juce::MidiMessage::endOfTrack(), r.numSteps * stepTicks);
    seq.sort();
    seq.updateMatchedPairs();
    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (ticksPerQuarter);
    mf.addTrack (seq);
    return mf.writeTo (out, 0);
}

inline bool write (const Rhythm& r, const juce::File& file)
{
    file.getParentDirectory().createDirectory();
    juce::TemporaryFile tmp (file); // escritura atómica: el vigilante nunca lee un fichero a medias
    {
        juce::FileOutputStream out (tmp.getFile());
        if (! out.openedOk() || ! write (r, out)) return false;
    }
    return tmp.overwriteTargetFileWithTemporary();
}

// Carpeta del banco de un motor y fichero de una ranura (0..7)
inline bool isMemory (Target t) { return t == Target::tr808 || t == Target::tr606 || t == Target::tr909 || t == Target::tr727 || t == Target::tr707; }
inline juce::File folder (Target t) { return rootFolder().getChildFile (spec (t).folder); }
inline juce::File tracksFile() { return folder (Target::tr808).getChildFile ("tracks.txt"); }
// Ficheros de un banco: 8 ranuras User; la 808, sus 16 memorias (01.mid ... 16.mid, cada una con A y B); el 606, sus 32
// patrones (01.mid ... 32.mid: 1-16 grupo I, 17-32 grupo II; solo la sección A); el 909, sus 96 (01.mid ... 96.mid: banco I
// grupos 1-3 y banco II grupos 1-3, 16 cada uno; solo la sección A)
inline int numFiles (Target t) { return t == Target::tr808 ? 16 : t == Target::tr606 ? 32 : t == Target::tr909 ? 96 : t == Target::tr727 || t == Target::tr707 ? 64 : numSlots; }
inline juce::File slotFile (Target t, int slot)
{
    if (isMemory (t))
        return folder (t).getChildFile (juce::String (slot + 1).paddedLeft ('0', 2) + ".mid");
    return folder (t).getChildFile ("User " + juce::String (slot + 1) + ".mid");
}
// Pistas de la 808 (RHYTHM TRACK, OM p. 19-22): 12 pistas de 64 compases = 768; cada compás guarda el número del patrón
// (1-12 BASIC, 13-16 INTRO/FILL IN; la variación no se graba) y 0 marca el final. Una composición de más de 64 compases
// sigue en la pista siguiente. Fichero rhythms/TR-808/tracks.txt, una línea por pista: "Track 1: 13 1 1 2"
constexpr int numTracks = 12, trackMeasures = 64, trackSlots = numTracks * trackMeasures;
using Tracks = std::array<juce::uint8, (size_t) trackSlots>;
inline Tracks readTracks()
{
    Tracks tr {};
    juce::StringArray lines;
    tracksFile().readLines (lines);
    for (const auto& line : lines)
    {
        if (! line.startsWithIgnoreCase ("Track")) continue;
        const auto n = line.fromFirstOccurrenceOf ("Track", false, true).upToFirstOccurrenceOf (":", false, false).trim().getIntValue();
        if (n < 1 || n > numTracks) continue;
        auto tokens = juce::StringArray::fromTokens (line.fromFirstOccurrenceOf (":", false, false), " ", {});
        tokens.removeEmptyStrings();
        for (int i = 0; i < juce::jmin (trackMeasures, tokens.size()); ++i)
            tr[(size_t) ((n - 1) * trackMeasures + i)] = (juce::uint8) juce::jlimit (0, 16, tokens[i].getIntValue());
    }
    return tr;
}
inline bool writeTracks (const Tracks& tr)
{
    juce::String text ("# TR-808 rhythm tracks (KoniSynth): pattern number per measure, 1-12 BASIC RHYTHM, 13-16 INTRO/FILL IN, "
                       "0 = end. A composition longer than 64 measures goes on in the next track.\n");
    for (int n = 0; n < numTracks; ++n)
    {
        int last = trackMeasures; // sin ceros finales
        while (last > 0 && tr[(size_t) (n * trackMeasures + last - 1)] == 0) --last;
        text << "Track " << (n + 1) << ":";
        for (int i = 0; i < last; ++i) text << " " << (int) tr[(size_t) (n * trackMeasures + i)];
        text << "\n";
    }
    const auto file = tracksFile();
    file.getParentDirectory().createDirectory();
    juce::TemporaryFile tmp (file); // escritura atómica
    return tmp.getFile().replaceWithText (text) && tmp.overwriteTargetFileWithTemporary();
}

// Patrón de la 808: memoria 1-16 (1-12 BASIC, 13-16 INTRO/FILL IN) y variación 0 A / 1 B -> índice del banco (0..31)
inline int memorySlot (int number, int variation) { return (number - 1) * 2 + variation; }
constexpr int maxBankSlots = 96; // los 96 patrones del 909 (la 808 y el 606 usan 32)

// Pistas del TR-606 (OM p. 29-31; User/Drum Machine/TR-606/HARDWARE.md, Panel y funcionamiento §2): 8 pistas, 1-7 de 64
// compases y la 8 de 256, en una memoria lineal de 704 compases; una canción que llena su pista sigue sola en la siguiente,
// hasta 256 compases (4 pistas). Cada compás guarda su patrón, 1-32 (1-16 = I-1 ... I-16, 17-32 = II-1 ... II-16; una
// cadena ocupa un compás por patrón); 0 marca el final. Por pista, un compás D.S. (segno) y uno D.C. (1-256 contados desde
// el principio de la pista; 0 = ninguno). Fichero rhythms/TR-606/tracks.txt: "Track 1: 1 1 2 3" y "Marks 1: DS 3 DC 8"
namespace Tr606Tracks
{
    constexpr int numTracks = 8, shortMeasures = 64, maxSong = 256, slots = 7 * shortMeasures + maxSong; // 704
    inline int base (int track) { return (juce::jlimit (1, numTracks, track) - 1) * shortMeasures; }
    inline int ownLength (int track) { return track >= numTracks ? maxSong : shortMeasures; }
    // Compases que puede ocupar una canción que empieza en la pista: 256, o lo que quede de memoria
    inline int songLength (int track) { return juce::jmin (maxSong, slots - base (track)); }
    inline juce::File file() { return folder (Target::tr606).getChildFile ("tracks.txt"); }

    struct Data
    {
        std::array<juce::uint8, (size_t) slots> bars {};
        std::array<int, numTracks> segno {}, dc {};
    };

    inline Data read()
    {
        Data d;
        juce::StringArray lines;
        file().readLines (lines);
        for (const auto& line : lines)
        {
            const auto isTrack = line.startsWithIgnoreCase ("Track"), isMarks = line.startsWithIgnoreCase ("Marks");
            if (! isTrack && ! isMarks) continue;
            const auto n = line.fromFirstOccurrenceOf (isTrack ? "Track" : "Marks", false, true).upToFirstOccurrenceOf (":", false, false).trim().getIntValue();
            if (n < 1 || n > numTracks) continue;
            auto tokens = juce::StringArray::fromTokens (line.fromFirstOccurrenceOf (":", false, false), " ", {});
            tokens.removeEmptyStrings();
            if (isTrack)
            {
                for (int i = 0; i < juce::jmin (ownLength (n), tokens.size()); ++i)
                    d.bars[(size_t) (base (n) + i)] = (juce::uint8) juce::jlimit (0, 32, tokens[i].getIntValue());
                continue;
            }
            for (int i = 0; i + 1 < tokens.size(); i += 2)
            {
                const auto bar = juce::jlimit (0, songLength (n), tokens[i + 1].getIntValue());
                if (tokens[i].equalsIgnoreCase ("DS")) d.segno[(size_t) (n - 1)] = bar;
                else if (tokens[i].equalsIgnoreCase ("DC")) d.dc[(size_t) (n - 1)] = bar;
            }
        }
        return d;
    }

    inline bool write (const Data& d)
    {
        juce::String text ("# TR-606 tracks (KoniSynth): pattern per bar, 1-16 = I-1 ... I-16, 17-32 = II-1 ... II-16, 0 = end. "
                           "Tracks 1-7 hold 64 bars, track 8 holds 256; a longer song goes on in the next track (256 bars at "
                           "most). Marks: D.S. and D.C. bar of each track, counted from its first bar (0 = none).\n");
        for (int n = 1; n <= numTracks; ++n)
        {
            auto last = ownLength (n); // sin ceros finales
            while (last > 0 && d.bars[(size_t) (base (n) + last - 1)] == 0) --last;
            text << "Track " << n << ":";
            for (int i = 0; i < last; ++i) text << " " << (int) d.bars[(size_t) (base (n) + i)];
            text << "\n";
            if (d.segno[(size_t) (n - 1)] > 0 || d.dc[(size_t) (n - 1)] > 0)
                text << "Marks " << n << ": DS " << d.segno[(size_t) (n - 1)] << " DC " << d.dc[(size_t) (n - 1)] << "\n";
        }
        const auto f = file();
        f.getParentDirectory().createDirectory();
        juce::TemporaryFile tmp (f); // escritura atómica
        return tmp.getFile().replaceWithText (text) && tmp.overwriteTargetFileWithTemporary();
    }
}

// Memoria de fábrica del TR-606: los ejemplos "SAMPLE RHYTHMS" del Owner's Manual (p. 34-40), transcritos de sus rejillas
// de pasos (User/Drum Machine/TR-606/HARDWARE.md, laguna 8: el contenido de la memoria del aparato al salir de fábrica no
// consta; estos son del manual, no de una ROM). Acento: 'X' en los pasos de la fila AC. Los ejemplos de dos o tres compases
// van en teclas seguidas del mismo bloque de 4, para tocarlos como cadena. Nombres: Rock 1 = ej. 10, Rock 2 = 11, Intro/Fill
// In 3 = 12, Rock 3 = 18, Rock 4 = 19 (su variante de la derecha no cabe en las 32 teclas), Two Scales 1/2 = 20/21. Se
// escribe una vez, si la carpeta TR-606 no existe; después la memoria es del usuario
namespace Tr606Factory
{
    inline const std::vector<RhythmPattern>& patterns()
    {
        using S = DrumSlot;
        static const std::vector<RhythmPattern> list {
            { "Tango", 16, 4, { { S::BD, "x...x...x...x.X." }, { S::SD, "x...x...x...x.X." } } }, // I-1, SCALE 1
            { "Enka", 16, 4, { { S::BD, "X.....x.X...x..." }, { S::SD, "..xxx.....x...x." }, { S::CH, "X.x.x.x.X.x.x.x." } } }, // I-2, SCALE 1
            { "Habanera", 16, 4, { { S::BD, "x.....X.x.....X." }, { S::SD, "x..xx.X.x..xx.X." }, { S::CH, "x...x...x...x..." } } }, // I-3, SCALE 1
            { "Mambo", 16, 4, { { S::BD, "X.....X.X.....X." }, { S::LT, "............x.X." }, { S::HT, "......X.X......." }, { S::OH, "X...x...X...x..." }, { S::CH, "X.x.x.X.X.x.x.X." } } }, // I-4, SCALE 1
            { "Disco", 16, 4, { { S::BD, "X......xX......." }, { S::SD, "....X.......X..." }, { S::OH, ".............X.." }, { S::CH, "X.x.X.x.X.x.X.x." } } }, // I-5, SCALE 1
            { "Rock'n Roll", 16, 4, { { S::BD, "X.....X.X......." }, { S::SD, "....x.X.....X..." }, { S::CH, "X.x.x.X.X.x.X.x." } } }, // I-6, SCALE 1
            { "Intro/Fill In 1", 16, 4, { { S::BD, ".X...X...X.x.x.." }, { S::SD, "X..xX..xX......X" }, { S::OH, ".X...X...X.x.x.." }, { S::CH, "X.x...x...x.x.x." } } }, // I-7, SCALE 1
            { "Intro/Fill In 2", 16, 4, { { S::BD, "X...X...X...X..." }, { S::SD, "Xxxx....Xx......" }, { S::LT, "............Xxxx" }, { S::HT, "....Xxxx..xx...." } } }, // I-8, SCALE 1
            { "Bossa Nova A", 16, 4, { { S::BD, "x..xx..Xx..xx..X" }, { S::SD, "x..x..x...x..x.." }, { S::OH, "..X......X....xX" }, { S::CH, "xxXxxxxXxXxxxxxX" } } }, // I-9, SCALE 1
            { "Bossa Nova B", 16, 4, { { S::BD, "x..xx..Xx..xx..X" }, { S::SD, "x.x..x..x..x..x." }, { S::OH, ".X.....X.X...X.X" }, { S::CH, "xXxxxxxXxXxxxXxX" } } }, // I-10, SCALE 1
            { "Rock 1 (1/2)", 16, 8, { { S::BD, "X.............x." }, { S::SD, "........X......." }, { S::OH, "....X.......X..." }, { S::CH, "X.x...x.Xxx...x." } } }, // I-11, SCALE 2
            { "Rock 1 (2/2)", 16, 8, { { S::BD, "X...X.....X....." }, { S::SD, "........X...Xxx." }, { S::OH, "....X.......X..." }, { S::CH, "X.x...x.X.X..xxx" } } }, // I-12, SCALE 2
            { "Rock 2 (1/2)", 16, 8, { { S::BD, "X..............." }, { S::SD, "....x.....x....." }, { S::OH, "X..............." }, { S::CH, ".xxx..x.X.x.x.x." } } }, // I-13, SCALE 2
            { "Rock 2 (2/2)", 16, 8, { { S::BD, "........X......." }, { S::SD, "X..............." }, { S::OH, "....x.......x..." }, { S::CH, "X.x...x.X.x...x." } } }, // I-14, SCALE 2
            { "Intro/Fill In 3 (1/2)", 16, 8, { { S::SD, "Xxxxx.x.X.x.x.x." } } }, // I-15, SCALE 2
            { "Intro/Fill In 3 (2/2)", 16, 8, { { S::BD, "....x.X.....x.X." }, { S::SD, "X..............." }, { S::LT, "..........x....." }, { S::HT, "..x.....X......." } } }, // I-16, SCALE 2
            { "Rock 7/4 (1/2)", 12, 3, { { S::BD, "x.......xx.." }, { S::SD, "..X..xXxx..X" }, { S::CH, "x.Xx.xX.xx.X" } } }, // II-1, SCALE 3
            { "Rock 7/4 (2/2)", 9, 3, { { S::BD, "........x" }, { S::SD, ".x.X.XXx." }, { S::CH, "x.XX.XX.x" } } }, // II-2, SCALE 3
            { "Slow Rock", 12, 3, { { S::BD, "X....xX...xx" }, { S::SD, "...X.....X.." }, { S::CH, "XxxXxxXxxXxx" } } }, // II-3, SCALE 3
            { "Shuffle", 12, 3, { { S::BD, "X....xX....." }, { S::SD, "...X.....X.." }, { S::CH, "X.xX.xX.xX.x" } } }, // II-4, SCALE 3
            { "Rock 3 (1/2)", 12, 6, { { S::BD, "X..........." }, { S::SD, "......X....." }, { S::OH, "X..........." }, { S::CH, ".xxxxxXxxxxx" } } }, // II-5, SCALE 4
            { "Rock 3 (2/2)", 12, 6, { { S::BD, "X......x...." }, { S::SD, "......X....." }, { S::OH, "X..........." }, { S::CH, ".xxxxxXxxxxx" } } }, // II-6, SCALE 4
            { "Rock 4 (1/2)", 12, 6, { { S::BD, "X..........x" }, { S::SD, "......X....." }, { S::CH, "X..X.....X.." } } }, // II-7, SCALE 4
            { "Rock 4 (2/2)", 12, 6, { { S::BD, "X..........X" }, { S::SD, "......X..X.." }, { S::OH, "...........X" }, { S::CH, "...x.....X.." } } }, // II-8, SCALE 4
            { "Two Scales 1 (1/2)", 16, 8, { { S::SD, "Xxxxxxxxxxxxxxx." } } }, // II-9, SCALE 2
            { "Two Scales 1 (2/2)", 12, 6, { { S::BD, "......X....." }, { S::LT, "...xxx......" }, { S::HT, "Xxx........." }, { S::CY, "......X....." } } }, // II-10, SCALE 4
            { "Rock 5/4 A", 15, 3, { { S::BD, "X.......xX..X.." }, { S::SD, "..X...X...xX.xX" }, { S::CY, "X.X..xX.xX..X.." } } }, // II-11, SCALE 3
            { "Rock 5/4 B", 15, 3, { { S::BD, "X.......xX..X.." }, { S::SD, "..X...X...xX..." }, { S::LT, ".............xX" }, { S::CY, "X.X..xX.xX..X.." } } }, // II-12, SCALE 3
            { "Two Scales 2 (1/3)", 4, 4, { { S::BD, "x..." }, { S::OH, "..X." }, { S::CH, "xx.." } } }, // II-13, SCALE 1
            { "Two Scales 2 (2/3)", 6, 6, { { S::SD, "x....." }, { S::OH, "...X.." }, { S::CH, "xxx..." } } }, // II-14, SCALE 4
            { "Two Scales 2 (3/3)", 16, 8, { { S::BD, "x...X..........." }, { S::SD, "........x......." }, { S::LT, "............X..." }, { S::HT, "..........x....." }, { S::OH, "........x......." }, { S::CH, "xxxxXxxx....X.xx" } } }, // II-15, SCALE 2
            { "Boogie", 12, 3, { { S::BD, "X.....X.x..." }, { S::SD, "...x.....x.." }, { S::OH, "X..x..X..x.." } } }, // II-16, SCALE 3
        };
        return list;
    }

    inline void seedIfMissing()
    {
        const auto dir = folder (Target::tr606);
        if (dir.isDirectory() || ! dir.createDirectory())
            return;
        const auto& list = patterns();
        for (int i = 0; i < juce::jmin ((int) list.size(), numFiles (Target::tr606)); ++i)
        {
            const auto& p = list[(size_t) i];
            Sections secs;
            auto& r = secs.sec[(size_t) secA];
            r.clear (p.numSteps, p.stepsPerBeat);
            r.name = p.name;
            for (const auto& [slot, cells] : p.lanes)
                r.lanes[(size_t) slot] = cells;
            secs.has[(size_t) secA] = true;
            writeSections (secs, r.name, slotFile (Target::tr606, i));
        }
    }
}

// Pistas del TR-909 (OM p. 15-18; User/Drum Machine/TR-909/HARDWARE.md §3): 4 por banco, que comparten los 896 compases del
// banco (en el aparato van seguidas desde C00h; firmware.md "RAM layout"). Cada compás guarda un patrón de su banco, 1-48
// (grupo 1-3 × tecla 1-16: (grupo - 1)·16 + tecla). Cada pista guarda además un tempo (TEMPO + ENTER), en BPM. Pistas
// 0-3 = banco I (I-1 ... I-4), 4-7 = banco II. Fichero rhythms/TR-909/tracks.txt: "Track I-1: 5 1 2" y "Tempo I-1: 110"
namespace Tr909Tracks
{
    constexpr int numBanks = 2, perBank = 4, numTracks = numBanks * perBank, bankMeasures = 896, perBankPatterns = 48;
    inline juce::File file() { return folder (Target::tr909).getChildFile ("tracks.txt"); }
    inline juce::String name (int track) { return juce::String (track < perBank ? "I-" : "II-") + juce::String (track % perBank + 1); }
    // Patrón (0..95) de un compás de la pista: el código 1-48 dentro del banco de la pista; -1 si no hay
    inline int slotOf (int track, int code) { return code >= 1 && code <= perBankPatterns ? track / perBank * perBankPatterns + code - 1 : -1; }

    struct Data
    {
        std::array<std::array<juce::uint8, (size_t) bankMeasures>, (size_t) numTracks> bars {};
        std::array<int, numTracks> length {}; // compases escritos
        std::array<int, numTracks> tempo {};  // tempo guardado (BPM, 0 = ninguno)
        // Compases que ocupan las 4 pistas del banco (de 896)
        int used (int bank) const
        {
            int n = 0;
            for (int k = 0; k < perBank; ++k) n += length[(size_t) (bank * perBank + k)];
            return n;
        }
    };

    inline Data read()
    {
        Data d;
        juce::StringArray lines;
        file().readLines (lines);
        for (const auto& line : lines)
        {
            const auto isTrack = line.startsWithIgnoreCase ("Track"), isTempo = line.startsWithIgnoreCase ("Tempo");
            if (! isTrack && ! isTempo) continue;
            const auto id = line.fromFirstOccurrenceOf (isTrack ? "Track" : "Tempo", false, true).upToFirstOccurrenceOf (":", false, false).trim();
            int t = -1;
            for (int k = 0; k < numTracks; ++k)
                if (id.equalsIgnoreCase (name (k))) t = k;
            if (t < 0) continue;
            auto tokens = juce::StringArray::fromTokens (line.fromFirstOccurrenceOf (":", false, false), " ", {});
            tokens.removeEmptyStrings();
            if (isTempo)
            {
                d.tempo[(size_t) t] = tokens.isEmpty() ? 0 : juce::jlimit (0, 300, tokens[0].getIntValue());
                continue;
            }
            // Lo que no cabe en los 896 compases del banco se descarta (memoria llena, OM p. 17)
            d.length[(size_t) t] = 0;
            const auto room = bankMeasures - d.used (t / perBank);
            int n = 0;
            for (const auto& tok : tokens)
                if (const auto code = tok.getIntValue(); code >= 1 && code <= perBankPatterns && n < room)
                    d.bars[(size_t) t][(size_t) n++] = (juce::uint8) code;
            d.length[(size_t) t] = n;
        }
        return d;
    }

    inline bool write (const Data& d)
    {
        juce::String text ("# TR-909 tracks (KoniSynth): pattern per bar, 1-48 = group 1-3 x key 1-16 of the track's bank "
                           "((group - 1) x 16 + key). The 4 tracks of a bank share its 896 bars. Tempo: the tempo stored in "
                           "the track (BPM).\n");
        for (int t = 0; t < numTracks; ++t)
        {
            text << "Track " << name (t) << ":";
            for (int i = 0; i < d.length[(size_t) t]; ++i) text << " " << (int) d.bars[(size_t) t][(size_t) i];
            text << "\n";
            if (d.tempo[(size_t) t] > 0)
                text << "Tempo " << name (t) << ": " << d.tempo[(size_t) t] << "\n";
        }
        const auto f = file();
        f.getParentDirectory().createDirectory();
        juce::TemporaryFile tmp (f); // escritura atómica
        return tmp.getFile().replaceWithText (text) && tmp.overwriteTargetFileWithTemporary();
    }
}

// Pistas del TR-727 (OM p. 22-28 [L]): 4 pistas que comparten 998 compases ("4 Tracks retaining 998 bars in all", p. 22).
// Cada compás guarda un patrón (1-64 = A-1 ... D-16); si está en una cadena, el compás toca la cadena entera (p. 22, 29).
// Fichero rhythms/TR-727/tracks.txt, una línea por pista: "Track I: 1 1 2 17". El TR-707 es igual (misma memoria: 64
// patrones y 4 pistas de 998 compases en total; User/Drum Machine/TR-707/RESEARCH.md §1): rhythms/TR-707/tracks.txt
namespace Tr727Tracks
{
    constexpr int numTracks = 4, totalMeasures = 998, numPatterns = 64;
    inline juce::File file (Target t = Target::tr727) { return folder (t).getChildFile ("tracks.txt"); }
    inline juce::String name (int track) { static const char* n[] { "I", "II", "III", "IV" }; return n[juce::jlimit (0, 3, track)]; }

    struct Data
    {
        std::array<std::array<juce::uint8, (size_t) totalMeasures>, (size_t) numTracks> bars {};
        std::array<int, numTracks> length {}; // compases escritos
        int used() const { int n = 0; for (const auto l : length) n += l; return n; }
    };

    inline Data read (Target target = Target::tr727)
    {
        Data d;
        juce::StringArray lines;
        file (target).readLines (lines);
        for (const auto& line : lines)
        {
            if (! line.startsWithIgnoreCase ("Track")) continue;
            const auto id = line.fromFirstOccurrenceOf ("Track", false, true).upToFirstOccurrenceOf (":", false, false).trim();
            int t = -1;
            for (int k = 0; k < numTracks; ++k)
                if (id.equalsIgnoreCase (name (k))) t = k;
            if (t < 0) continue;
            auto tokens = juce::StringArray::fromTokens (line.fromFirstOccurrenceOf (":", false, false), " ", {});
            tokens.removeEmptyStrings();
            // Lo que no cabe en los 998 compases se descarta (memoria llena: "no more Patterns can be written", p. 25)
            d.length[(size_t) t] = 0;
            const auto room = totalMeasures - d.used();
            int n = 0;
            for (const auto& tok : tokens)
                if (const auto code = tok.getIntValue(); code >= 1 && code <= numPatterns && n < room)
                    d.bars[(size_t) t][(size_t) n++] = (juce::uint8) code;
            d.length[(size_t) t] = n;
        }
        return d;
    }

    inline bool write (const Data& d, Target target = Target::tr727)
    {
        juce::String text (juce::String ("# ") + (target == Target::tr707 ? "TR-707" : "TR-727") + " tracks (KoniSynth): pattern per bar, 1-64 = A-1 ... D-16 ((group - 1) x 16 + key). A bar "
                           "whose pattern is in a chain plays the whole chain. The 4 tracks share 998 bars.\n");
        for (int t = 0; t < numTracks; ++t)
        {
            text << "Track " << name (t) << ":";
            for (int i = 0; i < d.length[(size_t) t]; ++i) text << " " << (int) d.bars[(size_t) t][(size_t) i];
            text << "\n";
        }
        const auto f = file (target);
        f.getParentDirectory().createDirectory();
        juce::TemporaryFile tmp (f); // escritura atómica
        return tmp.getFile().replaceWithText (text) && tmp.overwriteTargetFileWithTemporary();
    }
}

// Memoria de fábrica del TR-909. El aparato salía de fábrica con los patrones 1-8 del grupo 1 del banco I y la pista I-1
// ("BANK I, TRACK 1", SN p. 7; "simple demonstration data", OM p. 7); TRACK 1 + PATTERN 1 al encender la recarga. Esos
// datos están en el ROM de programa v1.0 (tr909_v1.ic609, 8 KiB, CRC32 bfb9682b), no en el manual: la v4.0 los quitó. Aquí
// se leen del ROM que aporte el usuario (principio 8: no se incluyen). Formato (Lemus, docs/firmware.md "RAM layout" y
// "Factory patterns"; comprobado con el ROM: 65 compases desde el patrón 5, tempo 110 BPM, como dice Lemus):
// - 1D8Eh: 128 bytes de BD / SD / LT / MT (2 bits cada uno: 2 normal, 1 acento, 3 flam), 16 por patrón
// - 1E0Eh: 128 de HT (2 bits), RS (bit 2), HC (bit 3), charles (bits 4-5: 2 CH, 1 CH con acento, 3 OH), crash (6), ride (7)
// - 1E8Eh: 128 bytes de C00h: bit 0 TOTAL ACCENT; los bits 7-2 son además los compases de la pista (7-4 patrón - 1, 3-2
//   grupo - 1)
// - 1F0Eh: cabeceras de los patrones 1-8, 2 bytes (byte 0: bit 7 cadena, 5-4 escala, 3-0 último paso - 1; byte 1: 6-4 flam,
//   2-0 shuffle); 1F1Eh: 8 pares de F86h + 8p: fin de la pista I-1 (16 bits LE, dirección de su último compás) y en el par
//   1 su tempo (valor del A/D; BPM = valor + 36, sequencer.md §5)
namespace Tr909Factory
{
    constexpr juce::uint32 romV1Crc = 0xbfb9682bu;
    constexpr int romSize = 8192;

    inline juce::uint32 crc32 (const juce::uint8* p, size_t n)
    {
        juce::uint32 c = 0xffffffffu;
        for (size_t i = 0; i < n; ++i)
        {
            c ^= p[i];
            for (int k = 0; k < 8; ++k)
                c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1u)));
        }
        return ~c;
    }

    // El ROM v1.0 en la carpeta (cualquier nombre: se reconoce por tamaño y CRC). Vacío si no está
    inline juce::MemoryBlock findV1 (const juce::File& romFolder)
    {
        if (! romFolder.isDirectory())
            return {};
        for (const auto& f : romFolder.findChildFiles (juce::File::findFiles, false))
            if (f.getSize() == romSize)
            {
                juce::MemoryBlock mb;
                if (f.loadFileAsData (mb) && crc32 ((const juce::uint8*) mb.getData(), mb.getSize()) == romV1Crc)
                    return mb;
            }
        return {};
    }

    struct Memory
    {
        std::array<Rhythm, 8> patterns;
        std::vector<juce::uint8> track; // compases de la pista I-1 (1-48)
        int tempo = 0;                  // BPM
    };

    inline bool decode (const juce::MemoryBlock& rom, Memory& m)
    {
        if (rom.getSize() != (size_t) romSize || crc32 ((const juce::uint8*) rom.getData(), rom.getSize()) != romV1Crc)
            return false;
        const auto* b = (const juce::uint8*) rom.getData();
        const auto* v1 = b + 0x1D8E;
        const auto* v2 = b + 0x1E0E;
        const auto* ac = b + 0x1E8E;
        const auto* hdr = b + 0x1F0E;
        const auto* ends = b + 0x1F1E;
        using S = DrumSlot;
        const auto two = [] (int bits) { return bits == 1 ? 'X' : bits == 2 ? 'x' : bits == 3 ? 'F' : '.'; };
        static constexpr int perBeat[4] { 4, 8, 3, 6 }; // 16th, 32nd, tresillo de corchea, tresillo de semicorchea
        for (int p = 0; p < 8; ++p)
        {
            auto& r = m.patterns[(size_t) p];
            const auto h0 = hdr[2 * p], h1 = hdr[2 * p + 1];
            r.clear (16, perBeat[(h0 >> 4) & 3]);
            r.name = "Factory " + juce::String (p + 1);
            r.chained = (h0 & 0x80) != 0;
            r.flam = (h1 >> 4) & 7;
            r.shuffle = juce::jmin (6, h1 & 7);
            for (const auto s : { S::BD, S::SD, S::LT, S::MT, S::HT, S::RS, S::CP, S::CH, S::OH, S::CY, S::RD })
                r.lanes[(size_t) s].assign (16, '.');
            r.totalAccent.assign (16, '.');
            for (int i = 0; i < 16; ++i)
            {
                const auto a = v1[16 * p + i], c = v2[16 * p + i];
                const auto at = (size_t) i;
                r.lanes[(size_t) S::BD][at] = two (a & 3);
                r.lanes[(size_t) S::SD][at] = two ((a >> 2) & 3);
                r.lanes[(size_t) S::LT][at] = two ((a >> 4) & 3);
                r.lanes[(size_t) S::MT][at] = two ((a >> 6) & 3);
                r.lanes[(size_t) S::HT][at] = two (c & 3);
                if ((c & 0x04) != 0) r.lanes[(size_t) S::RS][at] = 'x';
                if ((c & 0x08) != 0) r.lanes[(size_t) S::CP][at] = 'x';
                if (const auto hh = (c >> 4) & 3; hh == 3) r.lanes[(size_t) S::OH][at] = 'x';
                else if (hh != 0) r.lanes[(size_t) S::CH][at] = hh == 1 ? 'X' : 'x';
                if ((c & 0x40) != 0) r.lanes[(size_t) S::CY][at] = 'x';
                if ((c & 0x80) != 0) r.lanes[(size_t) S::RD][at] = 'x';
                if ((ac[16 * p + i] & 1) != 0) r.totalAccent[at] = 'X';
            }
            r.resize ((h0 & 0x0f) + 1);
            for (auto& l : r.lanes) // carriles sin golpes: fuera (el fichero solo lleva los que suenan)
                if (l.find_first_not_of ('.') == std::string::npos) l.clear();
            if (r.totalAccent.find ('X') == std::string::npos) r.totalAccent.clear();
        }
        // Pista I-1: desde C00h hasta su fin (incluido); como mucho los 128 bytes leídos
        const auto end = (int) (ends[0] | (ends[1] << 8));
        for (int i = 0; i <= end - 0x0C00 && i < 128; ++i)
            m.track.push_back ((juce::uint8) (((ac[i] >> 2) & 3) * 16 + (ac[i] >> 4) + 1));
        m.tempo = ends[2] + 36; // par 1 = F8Eh, tempo de la pista 1
        return true;
    }

    inline void writeClassics(); // abajo, con su lista

    // Como TRACK 1 + PATTERN 1 al encender (SN p. 7): borra el banco I (sus 48 patrones y sus 4 pistas) y escribe la memoria
    // de fábrica. false (sin tocar nada) si la carpeta no tiene el ROM v1.0
    inline bool loadFactory (const juce::File& romFolder)
    {
        Memory m;
        if (! decode (findV1 (romFolder), m))
            return false;
        for (int i = 0; i < Tr909Tracks::perBankPatterns; ++i)
            slotFile (Target::tr909, i).deleteFile();
        for (int p = 0; p < 8; ++p)
        {
            Sections secs;
            secs.sec[(size_t) secA] = m.patterns[(size_t) p];
            secs.has[(size_t) secA] = true;
            writeSections (secs, m.patterns[(size_t) p].name, slotFile (Target::tr909, p));
        }
        auto d = Tr909Tracks::read();
        for (int t = 0; t < Tr909Tracks::perBank; ++t)
        {
            d.length[(size_t) t] = 0;
            d.tempo[(size_t) t] = 0;
        }
        for (size_t i = 0; i < m.track.size(); ++i)
            d.bars[0][i] = m.track[i];
        d.length[0] = (int) m.track.size();
        d.tempo[0] = m.tempo;
        writeClassics(); // y los clásicos del banco II que falten (sin tocar lo que haya en sus teclas)
        return Tr909Tracks::write (d);
    }

    // Patrones clásicos del 909 (RhythmPatterns.h tr909Classics: datos, fuente y tempos) en el banco II, grupo 1, teclas 1-16.
    // Los de 32 pasos son dos patrones de 16 encadenados ("... A" con cadena y "... B"). Solo en las teclas libres: nunca
    // pisan un patrón del usuario
    inline void writeClassics()
    {
        int key = 0;
        const auto put = [&key] (const RhythmPattern& c, int from, const juce::String& name, bool chained)
        {
            const auto file = slotFile (Target::tr909, Tr909Tracks::perBankPatterns + key++);
            if (file.existsAsFile())
                return;
            Sections secs;
            auto& r = secs.sec[(size_t) secA];
            r.clear (16, 4);
            r.name = name;
            r.shuffle = c.shuffle;
            r.chained = chained;
            for (const auto& [slot, cells] : c.lanes)
                r.lanes[(size_t) slot] = std::string (cells).substr ((size_t) from, 16);
            secs.has[(size_t) secA] = true;
            writeSections (secs, r.name, file);
        };
        for (const auto& c : tr909Classics())
        {
            if (c.numSteps == 32)
            {
                put (c, 0, juce::String (c.name) + " A", true);
                put (c, 16, juce::String (c.name) + " B", false);
            }
            else
                put (c, 0, c.name, false);
        }
        jassert (key == 16); // el grupo entero
    }

    // Primera vez (sin carpeta TR-909): los clásicos (banco II, grupo 1) y la memoria de fábrica si está el ROM v1.0.
    // Después la memoria es del usuario
    inline void seedIfMissing (const juce::File& romFolder)
    {
        const auto dir = folder (Target::tr909);
        if (dir.isDirectory() || ! dir.createDirectory())
            return;
        writeClassics();
        loadFactory (romFolder);
    }
}

// Memoria de fábrica del TR-727. El ROM de programa OS v1.0 (IC13, HN4827128, 16 KiB, CRC32 49954161; MAME roland_tr707.cpp
// set tr727) guarda una imagen de la RAM con pila que el firmware copia al encender con dos teclas pulsadas (0xC0B6:
// $53 == 0x12; lo cita "TRACK + PATTERN A al encender", MatrixSynth 2017-07 "TR-707 & TR-727 Factory Demos"): borra
// 2000h-2EFFh (0xE030) y copia F313h-FB12h -> 2000h, FB13h-FE12h -> 2800h y FE13h-FE92h -> 2E40h (0xE03C, 0xE051, 0xE066);
// después pone el fin de las 4 pistas en 004Bh (0xC0D7): la pista I tiene 75 compases y las demás quedan vacías.
// Formato, leído en el código (CPU vista en C000h-FFFFh; desensamblado propio, User/Drum Machine/TR-727/HARDWARE.md):
// - patrón p = grupo x 16 + tecla (0xDA0A); plano 0: 2000h + grupo x 200h + tecla x 16, un byte por paso (0xDDFD); plano 1:
//   el mismo + 100h (0xDE13); plano 2: 2800h + (p mod 32) x 16, un nibble por paso (bajo en A y B, alto en C y D; 0xDE1B,
//   0xDE33)
// - bits de voz (salida MIDI 0xE1FD con la tabla de notas FFA6h, Setting A): plano 0 = Hi Bongo, Mute Hi Conga, Low Conga,
//   Hi Timbale, Low Timbale, Short Whistle, Hi Agogo, Cabasa (bits 0-7); plano 1 = Low Bongo (0), Open Hi Conga (1), Long
//   Whistle (5), Low Agogo (6), Maracas (7); nibble = Quijada (2), Star Chime (3)
// - flam: el mismo bit en los planos 0 y 1 (bits 1-4: conga, Low Conga, timbales; 0xDD89 y 0xE1CD). En la conga son los dos
//   sonidos a la vez: el firmware conmuta el de la pareja entre los dos golpes (0xDD6C); aquí va en Open Hi Conga [E]
// - acento: bits 0-1 del nibble (0 ninguno, 1 débil, 2-3 fuerte; 0xE1B4)
// - 2E40h + p: bit 6 encadenado con el siguiente (0xD97F), bits 5-4 escala (0xC7B7: 16, 32, tresillo de corchea, de
//   semicorchea; pulsos por paso en FE93h), bits 3-0 último paso. 2E80h + p (tecla SHUFFLE/FLAM, 0xC7FF): bit 7 shuffle con
//   la cantidad en los bits 5-4 (teclas 2-5), bit 3 flam con la cantidad en los bits 1-0 (teclas 10-13); apagados: teclas 1
//   y 9. Un flam apagado toca el paso una vez: los 'F' de esos patrones pasan a 'x'
// - pistas desde 2A00h, un byte por compás (patrón 0-63; ADDD #29FFh con el compás desde 1)
// TR-707: el mismo aparato con otro firmware (User/Drum Machine/TR-707/RESEARCH.md §6; su demo ocupa las pistas I, II y III,
// OM p. 8) y sin volcado analizado aquí. Por eso las direcciones no se fijan: se buscan en el ROM las tres rutinas de copia
// (el mismo código que el 727 en 0xE03C: LDX #origen / LDAA 0,X / PSHX / XGDX / SUBD #desplazamiento / XGDX / STAA 0,X /
// PULX / INX / CPX #fin / BNE / RTS) y, tras las tres llamadas, los LDD #n / STD de los finales de pista; con el ROM del 727
// la búsqueda da exactamente las direcciones de arriba (Tests/test_tr707.py). Formato de la memoria y bits de voz del 707:
// los del 727 con sus canales (plano 0 = el primer sonido de cada canal: BD1, SD1, LT, MT, HT, CH, Rim Shot, Hand Clap;
// plano 1 = el segundo: BD2 (0), SD2 (1), OH (5), Cowbell (6), Tambourine (7); nibble = Crash (2), Ride (3); flam en la
// caja (SD2), LT, MT y HT), deducidos de la misma placa [E]: sin verificar en su firmware
namespace Tr727Factory
{
    constexpr juce::uint32 romCrc = 0x49954161u;    // TR-727 OS v1.0
    constexpr juce::uint32 romCrc707 = 0x3517ea00u; // TR-707 (MAME set tr707, versión no indicada; RESEARCH.md §6.1)
    constexpr int romSize = 16384;

    // Copia de la imagen de fábrica: de [src, end) del ROM (direcciones de la CPU) a dest
    struct Copy { int src = 0, end = 0, dest = 0; };
    struct Layout { std::vector<Copy> copies; std::vector<std::pair<int, int>> trackEnds; }; // (dirección del STD, valor)

    // Busca las rutinas de copia y los finales de pista (ver arriba). Vacío si el ROM no tiene la forma esperada
    inline Layout findLayout (const juce::uint8* b, size_t n)
    {
        Layout l;
        if (n != (size_t) romSize)
            return l;
        static constexpr int pat[] { 0xCE, -1, -1, 0xA6, 0x00, 0x3C, 0x18, 0x83, -1, -1, 0x18, 0xA7, 0x00, 0x38, 0x08, 0x8C, -1, -1, 0x26, 0xEF, 0x39 };
        constexpr auto len = (int) std::size (pat);
        std::vector<int> routines; // direcciones de la CPU de cada rutina
        for (int i = 0; i + len <= romSize; ++i)
        {
            auto ok = true;
            for (int k = 0; k < len && ok; ++k)
                ok = pat[k] < 0 || b[i + k] == pat[k];
            if (! ok) continue;
            const auto word = [b] (int at) { return (b[at] << 8) | b[at + 1]; };
            Copy c;
            c.src = word (i + 1);
            c.dest = (c.src - word (i + 8)) & 0xffff;
            c.end = word (i + 16);
            if (c.src >= 0xC000 && c.end > c.src && c.end <= 0x10000 && c.dest >= 0x2000 && c.dest + (c.end - c.src) <= 0x2F00)
            {
                l.copies.push_back (c);
                routines.push_back (0xC000 + i);
            }
        }
        if (l.copies.size() != 3)
            return {};
        // Las tres llamadas seguidas (JSR ext, BD hh ll) y, después, LDD #n (CC) / STD ext (FD) hasta otra instrucción
        for (int i = 0; i + 9 <= romSize; ++i)
        {
            auto calls = true;
            for (int k = 0; k < 3 && calls; ++k)
                calls = b[i + 3 * k] == 0xBD && ((b[i + 3 * k + 1] << 8) | b[i + 3 * k + 2]) == routines[(size_t) k];
            if (! calls) continue;
            int d = -1;
            for (int at = i + 9; at + 3 <= romSize;)
            {
                if (b[at] == 0xCC) d = (b[at + 1] << 8) | b[at + 2];
                else if (b[at] == 0xFD && d >= 0) l.trackEnds.push_back ({ (b[at + 1] << 8) | b[at + 2], d });
                else break;
                at += 3;
            }
            break;
        }
        std::sort (l.trackEnds.begin(), l.trackEnds.end());
        return l;
    }

    // El ROM de programa del modelo (727 o 707) en su carpeta de ROM (cualquier nombre: se reconoce por tamaño y CRC; para el
    // 707, también otra versión de su firmware en la que se encuentren las rutinas). Vacío si no está
    inline juce::MemoryBlock findProgram (const juce::File& romFolder, Target model = Target::tr727)
    {
        if (! romFolder.isDirectory())
            return {};
        for (const auto& f : romFolder.findChildFiles (juce::File::findFiles, false))
            if (f.getSize() == romSize)
            {
                juce::MemoryBlock mb;
                if (! f.loadFileAsData (mb))
                    continue;
                const auto crc = Tr909Factory::crc32 ((const juce::uint8*) mb.getData(), mb.getSize());
                if (model == Target::tr727 ? crc == romCrc
                                           : crc == romCrc707 || (crc != romCrc && ! findLayout ((const juce::uint8*) mb.getData(), mb.getSize()).copies.empty()))
                    return mb;
            }
        return {};
    }

    struct Memory
    {
        std::array<Rhythm, 64> patterns;
        std::array<bool, 64> used {};                       // con algún golpe; los vacíos no se escriben (memoria borrada = sin fichero)
        std::array<std::vector<juce::uint8>, 4> tracks;     // pistas I-IV: patrón por compás (1-64)
    };

    inline bool decode (const juce::MemoryBlock& rom, Memory& m, Target model = Target::tr727)
    {
        if (rom.getSize() != (size_t) romSize)
            return false;
        const auto* b = (const juce::uint8*) rom.getData();
        const auto crc = Tr909Factory::crc32 (b, rom.getSize());
        if (model == Target::tr727 ? crc != romCrc : crc == romCrc)
            return false;
        const auto layout = findLayout (b, rom.getSize());
        if (layout.copies.empty())
            return false;
        // RAM 2000h-2EFFh como la deja el firmware (el ROM se ve en C000h: la dirección a de la CPU está en a - C000h)
        std::array<juce::uint8, 0x1000> ram {};
        for (const auto& c : layout.copies)
            std::copy (b + (c.src - 0xC000), b + (c.end - 0xC000), ram.begin() + (c.dest - 0x2000));
        using S = DrumSlot;
        const auto is707 = model == Target::tr707;
        static constexpr S plane0[2][8] { { S::BGH, S::CGM, S::LC, S::TBH, S::TBL, S::WHS, S::AGH, S::CA },
                                          { S::AB, S::SD, S::LT, S::MT, S::HT, S::CH, S::RS, S::CP } };
        static constexpr std::pair<int, S> plane1[2][5] { { { 0, S::BGL }, { 1, S::CGO }, { 5, S::WHL }, { 6, S::AGL }, { 7, S::MA } },
                                                          { { 0, S::BD }, { 1, S::ES }, { 5, S::OH }, { 6, S::CB }, { 7, S::TB } } };
        static constexpr S nibble[2][2] { { S::QJ, S::CHM }, { S::CY, S::RD } }; // bits 2 y 3
        static constexpr S flamLane[2][5] { { S::BGH, S::CGO, S::LC, S::TBH, S::TBL }, { S::AB, S::ES, S::LT, S::MT, S::HT } }; // bits 1-4
        static constexpr S pairFirst[2] { S::CGM, S::SD }; // bit 1 de flam: la pareja suena en un solo carril (ver arriba)
        static constexpr S lanes707[15] { S::AB, S::BD, S::SD, S::ES, S::LT, S::MT, S::HT, S::RS, S::CB, S::CP, S::TB, S::CH, S::OH, S::CY, S::RD };
        static constexpr S lanes727[15] { S::BGH, S::BGL, S::CGM, S::CGO, S::LC, S::TBH, S::TBL, S::AGH, S::AGL, S::CA, S::MA, S::WHS, S::WHL, S::QJ, S::CHM };
        const auto mi = is707 ? 1 : 0;
        static constexpr int perBeat[4] { 4, 8, 3, 6 };
        for (int p = 0; p < 64; ++p)
        {
            auto& r = m.patterns[(size_t) p];
            const auto hdr = ram[(size_t) (0xE40 + p)], fx = ram[(size_t) (0xE80 + p)];
            r.clear (16, perBeat[(hdr >> 4) & 3]);
            r.name = "Factory " + juce::String::charToString ((juce::juce_wchar) ('A' + p / 16)) + "-" + juce::String (p % 16 + 1);
            r.chained = (hdr & 0x40) != 0;
            r.shuffle = (fx & 0x80) != 0 ? ((fx >> 4) & 3) + 1 : 0;
            r.flam = (fx & 0x08) != 0 ? (fx & 3) + 1 : 0;
            for (const auto s : is707 ? lanes707 : lanes727)
                r.lanes[(size_t) s].assign (16, '.');
            r.totalAccent.assign (16, '.');
            const auto a0 = (size_t) ((p / 16) * 0x200 + (p % 16) * 16), a1 = a0 + 0x100, a2 = (size_t) (0x800 + (p % 32) * 16);
            for (size_t i = 0; i < 16; ++i)
            {
                const auto x0 = ram[a0 + i], x1 = ram[a1 + i];
                const auto nib = p >= 32 ? ram[a2 + i] >> 4 : ram[a2 + i] & 15;
                for (int bit = 0; bit < 8; ++bit)
                    if ((x0 >> bit) & 1) r.lanes[(size_t) plane0[mi][bit]][i] = 'x';
                for (const auto& [bit, s] : plane1[mi])
                    if ((x1 >> bit) & 1) r.lanes[(size_t) s][i] = 'x';
                if ((nib & 4) != 0) r.lanes[(size_t) nibble[mi][0]][i] = 'x';
                if ((nib & 8) != 0) r.lanes[(size_t) nibble[mi][1]][i] = 'x';
                for (int bit = 1; bit <= 4; ++bit)
                    if (((x0 & x1) >> bit) & 1)
                    {
                        if (bit == 1) r.lanes[(size_t) pairFirst[mi]][i] = '.';
                        r.lanes[(size_t) flamLane[mi][bit]][i] = r.flam > 0 ? 'F' : 'x';
                    }
                r.totalAccent[i] = (nib & 3) == 0 ? '.' : (nib & 3) == 1 ? 'x' : 'X';
            }
            for (const auto& l : r.lanes)
                m.used[(size_t) p] = m.used[(size_t) p] || l.find_first_not_of ('.') != std::string::npos;
            r.resize ((hdr & 0x0f) + 1);
            for (auto& l : r.lanes) // carriles sin golpes: fuera (el fichero solo lleva los que suenan)
                if (l.find_first_not_of ('.') == std::string::npos) l.clear();
            if (r.totalAccent.find_first_not_of ('.') == std::string::npos) r.totalAccent.clear();
        }
        // Pistas: los finales (en compases, acumulados) de las pistas I-IV, en el orden de sus direcciones; compases desde 2A00h
        int start = 0;
        for (size_t t = 0; t < m.tracks.size() && t < layout.trackEnds.size(); ++t)
        {
            const auto end = juce::jlimit (start, (int) Tr727Tracks::totalMeasures, layout.trackEnds[t].second);
            for (int i = start; i < end && 0xA00 + i < (int) ram.size(); ++i)
                m.tracks[t].push_back ((juce::uint8) (juce::jlimit (0, 63, (int) ram[(size_t) (0xA00 + i)]) + 1));
            start = end;
        }
        return true;
    }

    // Como encender con las dos teclas: borra los 64 patrones y las 4 pistas y escribe la memoria de fábrica. false (sin tocar
    // nada) si la carpeta no tiene el ROM de programa
    inline bool loadFactory (const juce::File& romFolder, Target model = Target::tr727)
    {
        Memory m;
        if (! decode (findProgram (romFolder, model), m, model))
            return false;
        for (int p = 0; p < 64; ++p)
        {
            slotFile (model, p).deleteFile();
            if (! m.used[(size_t) p])
                continue;
            Sections secs;
            secs.sec[(size_t) secA] = m.patterns[(size_t) p];
            secs.has[(size_t) secA] = true;
            writeSections (secs, m.patterns[(size_t) p].name, slotFile (model, p));
        }
        Tr727Tracks::Data d;
        for (size_t t = 0; t < m.tracks.size(); ++t)
        {
            const auto room = Tr727Tracks::totalMeasures - d.used();
            const auto n = juce::jmin ((int) m.tracks[t].size(), room);
            for (int i = 0; i < n; ++i)
                d.bars[t][(size_t) i] = m.tracks[t][(size_t) i];
            d.length[t] = n;
        }
        return Tr727Tracks::write (d, model);
    }

    // Primera vez (sin carpeta del modelo, o con la carpeta vacía: la creaban versiones anteriores a la memoria de fábrica):
    // la memoria de fábrica si está el ROM de programa. Después la memoria es del usuario (vaciarla deja el fichero de pistas)
    inline void seedIfMissing (const juce::File& romFolder, Target model = Target::tr727)
    {
        const auto dir = folder (model);
        if (dir.isDirectory() ? dir.getNumberOfChildFiles (juce::File::findFiles) > 0 : ! dir.createDirectory())
            return;
        loadFactory (romFolder, model);
    }
}
// Ritmos de fábrica de la TR-808: lo que traía su memoria al salir de fábrica ("Some commonly used Rhythm patterns have
// already been programmed into your TR-808", OM p. 11). Los patrones viven en la RAM con pila (4 x uPD444C, SN p. 5), no en
// la ROM de la CPU. Datos de las hojas de ritmos que venían con el aparato (Rhythm Chart, RC p. 2-7), transcritos por el
// proyecto Lemus (ro-drums-808 v0.1.11, AGPL-3.0, machines/tr808/core/factory.cpp; copia en
// User/Drum Machine/TR-808/ref/web/lemus-ro-drums-808/). Coinciden con el manual: BASIC RHYTHM 3 es un rock de BD, SD y
// charles y la 12 tiene todas las voces a la vez (OM p. 11). Memoria según la lista de RC p. 1: BASIC RHYTHM 1, 2 e
// INTRO/FILL IN 4 vacías ("Practice Program"); 3-6 ROCK, BOSSA NOVA, MAMBO, SAMBA; 7-11 los ritmos de las pistas de
// fábrica; 12 "Checking Sounds"; I/F 1-3 "Fill in 1-3" (B solo en la 1). Las dos pistas de fábrica no están en ningún
// documento: quedan vacías. Fila por instrumento ('x' golpe; AC = acento: los golpes de ese paso, 'X'); '|' cierra la 1.ª
// parte. LT, MT, HT, RS y CP son las filas de la RAM (LC, MC, HC, CL y MA según los conmutadores, DrumMachine.h channel808)
namespace Tr808Factory
{
    struct Chart
    {
        int key;       // 0-11 BASIC RHYTHM 1-12, 12-15 INTRO/FILL IN 1-4
        int preScale;  // 0-3 = PRE-SCALE 1-4 (3, 6, 4 y 8 pasos por negra)
        int variation; // 0 A, 1 B
        const char* rows;
    };
    inline const std::vector<Chart>& charts()
    {
        static const std::vector<Chart> list {
        // BR-3 ROCK (4/4 = 16 steps, pre-scale 3) [RC p.2]
        { 2, 2, 0, "BD x......xx....x.. SD ....x.xx.x..x.x. CH x.xxx.xxx.xxx.xx AC a...........a.a." },
        { 2, 2, 1, "BD x.x..x.xx.x..x.. SD ....xx.x.x..xx.x OH ..x...x...x...x. CH xx..xx..xx..xx.. AC a........a..a..." },
        // BR-4 BOSSA NOVA (4/4 = 16 steps, pre-scale 3) [RC p.2]
        { 3, 2, 0, "BD x..xx..xx..xx..x RS x..x..x...x..x.. CP xxxxxxxxxxxxxxxx CH x.x.x.x.x.x.x.x. AC .......a.......a" },
        { 3, 2, 1, "BD x..xx..xx..xx..x RS x.x..x..x..x..x. CP xxxxxxxxxxxxxxxx CH x.x.x.x.x.x.x.x. AC .......a.......a" },
        // BR-5 MAMBO (4/4 = 16 steps, pre-scale 3) [RC p.3]
        { 4, 2, 0, "BD x.......x.....x. LT ............x.x. MT ......x.x....... CP x.x.x.x.x.x.x.x. CB x...x...x...x... CH x.x.x.x.x.x.x.x. AC ......a.a.....a." },
        { 4, 2, 1, "BD x.....x.x.....x. LT ............x.x. MT ......x...x..... CP x.x.x.x.x.x.x.x. CB x...x...x...x... CH x.x.x.x.x.x.x.x. AC ......a...a...a." },
        // BR-6 SAMBA (4/4 = 16 steps, pre-scale 3) [RC p.3]
        { 5, 2, 0, "BD x.......x..x...x MT ....xx......xxx. HT .......x.x.x.... CP xxxxxxxxxxxxxxxx CB x.x....x.x.x.... CH x.x.x.x.x.x.x.x. AC ..a...a...a...a." },
        { 5, 2, 1, "BD x...x...x..xx..x SD ...xxxx..xxxxx.x MT ......xx......xx HT ...xx......xx... CP x.xxx.xxx.xxx.xx CB x.x.xx.x.xx.x.x. CH x.x.x.x.x.x.x.x. AC ..a...a...a...a." },
        // BR-7 (track rhythm) (4/4 = 16 steps, pre-scale 3) [RC p.4]
        { 6, 2, 0, "BD x...x...x...x... SD ....x.......x.xx OH ..x...x...x...x. AC a.a.a.a.a...a.a." },
        { 6, 2, 1, "CP x..x..x...x.x... AC a..............." },
        // BR-8 (track rhythm) (4/4 = 16 steps, pre-scale 3) [RC p.4]
        { 7, 2, 0, "BD x...x...x...x... SD ....x.......x... OH ..x...x.......x. CH ........xxxx.... AC a.a.a.a.a.a.a.a." },
        { 7, 2, 1, "BD x...x...x...x... CP x..x..x...x.x... OH ..........x..... CH xxxxxxxxxx.xxxxx" },
        // BR-9 (track rhythm) (4/4 = 16 steps, pre-scale 3) [RC p.5]
        { 8, 2, 0, "BD x..x.....x.x..x. SD ....x.......x... OH .........x.x.... CH xxxxxxxxx.x.xxxx AC a.aaa.a..a.aa.a." },
        { 8, 2, 1, "BD x...x...x...x... LT ......xx......xx MT ..x.......x..... CP x..x..x...x.x... OH ..........x..... CH xxxxxxxxxx.xxxxx AC a.........a....." },
        // BR-10 (track rhythm) (4/4 = 16 steps, pre-scale 3) [RC p.5]
        { 9, 2, 0, "BD x..x....x.x..x.. SD ....x.......x... CY x.x.x.x.x.x.x.x. CH .x.x.x.x.x.x.x.x AC a.a.a.a...a.a.a." },
        { 9, 2, 1, "BD x...x...x...x... LT ......xx......xx MT ..x.......x..... RS x..x..x...x.x... CP x..x..x...x.x... CB x.x.xx.xx.xx.x.x OH ..........x..... CH xxxxxxxxxx.xxxxx" },
        // BR-11 (track rhythm) (4/4 = 16 steps, pre-scale 3) [RC p.6]
        { 10, 2, 0, "BD x............... CY x............... AC a..............." },
        { 10, 2, 1, "BD x...x...x...x... MT x.x.xx.xx....... RS x.x.xx.xx....... CP x.x.xx.xx....... CB x.x.xx.xx....... OH ............x... CH xxxxxxxxx....... AC ........a...a..." },
        // BR-12 "The Rhythm For Checking Sounds" [RC p.6]: notation only, every voice on all 16
        // sixteenths, B a repeat of A. Whether it accents can't be read from it; it doesn't here.
        { 11, 2, 0, "BD xxxxxxxxxxxxxxxx SD xxxxxxxxxxxxxxxx LT xxxxxxxxxxxxxxxx MT xxxxxxxxxxxxxxxx HT xxxxxxxxxxxxxxxx RS xxxxxxxxxxxxxxxx CP xxxxxxxxxxxxxxxx CB xxxxxxxxxxxxxxxx CY xxxxxxxxxxxxxxxx OH xxxxxxxxxxxxxxxx CH xxxxxxxxxxxxxxxx" },
        { 11, 2, 1, "BD xxxxxxxxxxxxxxxx SD xxxxxxxxxxxxxxxx LT xxxxxxxxxxxxxxxx MT xxxxxxxxxxxxxxxx HT xxxxxxxxxxxxxxxx RS xxxxxxxxxxxxxxxx CP xxxxxxxxxxxxxxxx CB xxxxxxxxxxxxxxxx CY xxxxxxxxxxxxxxxx OH xxxxxxxxxxxxxxxx CH xxxxxxxxxxxxxxxx" },
        // I/F-1 "Fill in 1" (4/4 = 16 steps, pre-scale 3) [RC p.7]
        { 12, 2, 0, "BD .........x.x.x.x SD xx......x....... LT ......xx........ MT ....xx.......... HT ..xx............ OH .........x.x.x.. AC a.a.a.a.aa.a.a.." },
        { 12, 2, 1, "BD x...x...x...x... LT x...xx......xx.x MT ...x..xx..xxxx.x HT ..x.....xx...... CP ............xx.x CB ............xx.x OH ..........x..... CH xxxxxxxxxx.xxxxx AC ..a............." },
        // I/F-2 "Fill in 2" (4/4 = 16 steps, pre-scale 3, A only charted) [RC p.7]
        { 13, 2, 0, "BD .x.x.x.x.x.x.x.x SD x............... OH .x.x.x.x.x.x.x.x AC a..............." },
        // I/F-3 "Fill in 3" (4/4 = 24 steps, 1st 12 | 2nd 12, pre-scale 2, A only charted) [RC p.7]
        { 14, 1, 0, "SD xxxxxx......|............ LT ............|......xxxxxx MT ............|xxxxxx...... HT ......xxxxxx|............ AC a.....a.....|a.....a....." },
        };
        return list;
    }

    inline int laneOf (const juce::String& name)
    {
        static const std::pair<const char*, DrumSlot> rows[] { { "BD", DrumSlot::BD }, { "SD", DrumSlot::SD }, { "LT", DrumSlot::LT },
            { "MT", DrumSlot::MT }, { "HT", DrumSlot::HT }, { "RS", DrumSlot::RS }, { "CP", DrumSlot::CP }, { "CB", DrumSlot::CB },
            { "CY", DrumSlot::CY }, { "OH", DrumSlot::OH }, { "CH", DrumSlot::CH } };
        for (const auto& [n, slot] : rows)
            if (name == n) return (int) slot;
        return -1;
    }

    // Escribe las 16 memorias (A y B) como salieron de fábrica: cada una como la deja PATTERN CLEAR (16 pasos a PRE-SCALE 3)
    // y encima su hoja. Las pistas no se tocan. false si no se pudo escribir alguna
    inline bool write()
    {
        static constexpr int grid[] { 3, 6, 4, 8 };
        std::array<Sections, 16> mem;
        for (auto& secs : mem)
            for (const auto k : { secA, secB })
            {
                secs.sec[(size_t) k].clear (16, 4);
                secs.has[(size_t) k] = true;
            }
        for (const auto& c : charts())
        {
            auto& r = mem[(size_t) c.key].sec[(size_t) (c.variation == 0 ? secA : secB)];
            auto tokens = juce::StringArray::fromTokens (c.rows, " ", {});
            tokens.removeEmptyStrings();
            std::string accent;
            std::array<std::string, 2> parts;
            for (int t = 0; t + 1 < tokens.size(); t += 2)
            {
                const auto cells = tokens[t + 1].toStdString();
                const auto bar = cells.find ('|');
                if (bar != std::string::npos) { parts[0] = cells.substr (0, bar); parts[1] = cells.substr (bar + 1); }
            }
            const auto first = parts[0].empty() ? 0 : (int) parts[0].size();
            for (int t = 0; t + 1 < tokens.size(); t += 2)
            {
                auto cells = tokens[t + 1].toStdString();
                cells.erase (std::remove (cells.begin(), cells.end(), '|'), cells.end());
                if (tokens[t] == "AC") { accent = cells; continue; }
                if (const auto slot = laneOf (tokens[t]); slot >= 0)
                {
                    if (r.numSteps != (int) cells.size() || r.stepsPerBeat != grid[c.preScale])
                    {
                        r.clear ((int) cells.size(), grid[c.preScale]);
                        r.part1 = first;
                    }
                    std::string lane;
                    for (const auto ch : cells) lane += ch == '.' ? '.' : 'x';
                    r.lanes[(size_t) slot] = lane;
                }
            }
            for (size_t i = 0; i < accent.size(); ++i)
                if (accent[i] != '.')
                    for (auto& l : r.lanes)
                        if (i < l.size() && l[i] == 'x') l[i] = 'X';
        }
        // I/F 2 y 3 (solo A en las hojas): su B vacía con el largo y la rejilla de A (la 808 los comparte)
        for (const auto key : { 13, 14 })
        {
            const auto& a = mem[(size_t) key].sec[(size_t) secA];
            auto& b = mem[(size_t) key].sec[(size_t) secB];
            b.clear (a.numSteps, a.stepsPerBeat);
            b.part1 = a.part1;
        }
        auto ok = true;
        for (int i = 0; i < 16; ++i)
            ok = writeSections (mem[(size_t) i], "TR-808 " + juce::String (i + 1), slotFile (Target::tr808, i)) && ok;
        return ok;
    }

    // Primera vez (sin carpeta TR-808): la memoria de fábrica. Después es del usuario
    inline void seedIfMissing()
    {
        const auto dir = folder (Target::tr808);
        if (dir.isDirectory() || ! dir.createDirectory())
            return;
        write();
    }
}
// Banco publicado al hilo de audio (DataSlot): ritmos leídos y su vista como RhythmPattern (punteros a sus cadenas; el
// banco no cambia tras publicarse)
struct Bank
{
    std::array<Rhythm, maxBankSlots> rhythms;
    std::array<bool, maxBankSlots> present {};
    std::array<RhythmPattern, maxBankSlots> views;
    std::array<juce::String, maxBankSlots> errors;
    std::array<std::string, maxBankSlots> names; // copia estable en std::string para RhythmPattern::name
    int count = numSlots;                        // ranuras de este banco (8; la 808 y el 606, 32 patrones; el 909, 96)
    Tracks tracks {};                            // 808: sus pistas (RHYTHM TRACK)
    Tr606Tracks::Data tracks606 {};              // 606: sus pistas y marcas D.S. / D.C.
    Tr909Tracks::Data tracks909 {};              // 909: sus 8 pistas y sus tempos
    Tr727Tracks::Data tracks727 {};              // 727 y 707: sus 4 pistas (el banco es de uno de los dos)

    void buildViews()
    {
        for (int i = 0; i < count; ++i)
        {
            auto& v = views[(size_t) i];
            const auto& r = rhythms[(size_t) i];
            names[(size_t) i] = r.name.toStdString();
            v.name = names[(size_t) i].c_str();
            v.numSteps = r.numSteps;
            v.stepsPerBeat = r.stepsPerBeat;
            v.shuffle = r.shuffle;
            v.flam = r.flam;
            v.chained = r.chained;
            v.totalAccent = r.totalAccent.empty() ? nullptr : r.totalAccent.c_str();
            v.lanes.clear();
            if (present[(size_t) i])
                for (int s = 0; s < (int) DrumSlot::count; ++s)
                    if (! r.lanes[(size_t) s].empty())
                        v.lanes.push_back ({ (DrumSlot) s, r.lanes[(size_t) s].c_str() });
        }
    }

    const RhythmPattern* pattern (int slot) const
    {
        return slot >= 0 && slot < count && present[(size_t) slot] ? &views[(size_t) slot] : nullptr;
    }
};

inline std::unique_ptr<Bank> loadBank (Target t)
{
    auto bank = std::make_unique<Bank>();
    if (t == Target::tr808) // 16 memorias con A y B: el patrón 2n es A, 2n + 1 es B
    {
        bank->count = maxBankSlots;
        bank->tracks = readTracks();
        for (int i = 0; i < numFiles (t); ++i)
        {
            const auto f = slotFile (t, i);
            Sections secs;
            juce::String error;
            if (! f.existsAsFile() || ! readSections (f, secs, error))
                continue;
            for (int v = 0; v < 2; ++v)
            {
                const auto k = (size_t) memorySlot (i + 1, v);
                auto& r = bank->rhythms[k];
                r = secs.sec[(size_t) (v == 0 ? secA : secB)];
                bank->present[k] = secs.has[(size_t) (v == 0 ? secA : secB)] && restrict (r, spec (t), bank->errors[k]);
            }
        }
        bank->buildViews();
        return bank;
    }
    if (t == Target::tr606 || t == Target::tr909 || t == Target::tr727 || t == Target::tr707) // 32 / 96 / 64 patrones, la sección A de cada fichero
    {
        bank->count = numFiles (t);
        if (t == Target::tr606)
        {
            Tr606Factory::seedIfMissing(); // primera vez: los ejemplos del OM
            bank->tracks606 = Tr606Tracks::read();
        }
        else if (t == Target::tr909) // 909: la memoria de fábrica la siembra el procesador (Tr909Factory::seedIfMissing)
            bank->tracks909 = Tr909Tracks::read();
        else
            bank->tracks727 = Tr727Tracks::read (t);
        for (int i = 0; i < numFiles (t); ++i)
        {
            const auto f = slotFile (t, i);
            Sections secs;
            auto& r = bank->rhythms[(size_t) i];
            if (! f.existsAsFile() || ! readSections (f, secs, bank->errors[(size_t) i]) || ! secs.has[(size_t) secA])
                continue;
            r = secs.sec[(size_t) secA];
            bank->present[(size_t) i] = restrict (r, spec (t), bank->errors[(size_t) i]);
        }
        bank->buildViews();
        return bank;
    }
    for (int i = 0; i < numSlots; ++i)
    {
        const auto f = slotFile (t, i);
        if (f.existsAsFile())
            bank->present[(size_t) i] = read (f, spec (t), bank->rhythms[(size_t) i], bank->errors[(size_t) i]);
    }
    bank->buildViews();
    return bank;
}

// Firma del banco en disco (tamaño y fecha de cada ranura): si cambia, se vuelve a leer
inline juce::String signature (Target t)
{
    juce::String s;
    for (int i = 0; i < numFiles (t); ++i)
    {
        const auto f = slotFile (t, i);
        s << (f.existsAsFile() ? juce::String (f.getSize()) + "@" + juce::String (f.getLastModificationTime().toMilliseconds()) : "-") << ";";
    }
    if (t == Target::tr808 || t == Target::tr606 || t == Target::tr909 || t == Target::tr727 || t == Target::tr707)
        if (const auto f = t == Target::tr808 ? tracksFile() : t == Target::tr606 ? Tr606Tracks::file()
                           : t == Target::tr909 ? Tr909Tracks::file() : Tr727Tracks::file (t); f.existsAsFile())
            s << "tracks" << f.getSize() << "@" << juce::String (f.getLastModificationTime().toMilliseconds());
    return s;
}
} // namespace UserRhythms
