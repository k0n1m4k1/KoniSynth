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
//   con A y B: los 32 patrones del aparato (OM p. 19, 22). Vacía al principio, como la 808
// Un banco por motor con ritmos (Spec): carriles que admite, si tiene niveles, bajo y rejilla de tresillo
namespace UserRhythms
{
constexpr int numSlots = 8;
constexpr int ticksPerQuarter = 96;
constexpr int bassChannel = 2;
inline const juce::String gridMark { "KoniSynth rhythm:" }; // meta de texto con la rejilla exacta (ver read)

// tr808 / tr606: memoria de patrones del panel de la 808 / del 606 (no son User 1-8)
enum class Target { drums, omnichord, vl1, tr808, tr606, count };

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
};

// Carriles nuevos (MT, RD, conga alta apagada / abierta, quijada) cuyas notas GM caían antes en otro carril (47 en HT; 51 y
// 59 en CY; 62 y 63 en LC; 58 en MA): los kits anteriores y el Omnichord los tocan con la voz de aquel carril
// (DrumMachine.h slotVoice), así un fichero de antes suena igual
constexpr LaneMask splitLanes = laneBit (DrumSlot::MT) | laneBit (DrumSlot::RD) | laneBit (DrumSlot::CGM) | laneBit (DrumSlot::CGO)
                              | laneBit (DrumSlot::QJ);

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
    std::array<std::string, (size_t) DrumSlot::count> lanes; // un carácter por paso ('.', 'o', 'x', 'X'); vacío = sin carril
    int ignored = 0;                              // notas descartadas al leer

    bool isWaltz() const { return numSteps == 12 && stepsPerBeat == 4; }
    void clear (int steps, int perBeat)
    {
        numSteps = steps; stepsPerBeat = perBeat; part1 = 0;
        for (auto& l : lanes) l.clear();
    }
    // Largo de la 1.ª parte (808): part1, o todo hasta 16 pasos
    int firstPart() const { return part1 > 0 ? juce::jmin (part1, numSteps) : juce::jmin (numSteps, 16); }
    // Cambia el largo conservando los golpes que caben (808 STEP NO.)
    void resize (int steps)
    {
        numSteps = juce::jlimit (1, maxSteps, steps);
        for (auto& l : lanes)
            if (! l.empty()) l.resize ((size_t) numSteps, '.');
    }
    void set (DrumSlot slot, int step, char level)
    {
        auto& l = lanes[(size_t) slot];
        if (l.empty()) l.assign ((size_t) numSteps, '.');
        auto& c = l[(size_t) step];
        const auto rank = [] (char ch) { return ch == 'X' ? 3 : ch == 'x' ? 2 : ch == 'o' ? 1 : 0; };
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
                                     47, 51, 60, 61, 62, 63, 65, 66, 67, 68, 69, 71, 72, 58, 84 };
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
        case 35: case 36: return (int) S::BD;
        case 38: case 40: return (int) S::SD;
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
        }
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
        for (const auto& [tick, nv] : r.notes)
        {
            const auto step = (int) std::round (tick / stepTicks);
            const auto slot = slotForNote (nv.first);
            if (slot < 0 || step < 0 || step >= s.numSteps) { ++s.ignored; continue; }
            s.set ((DrumSlot) slot, step, levelFor (nv.second));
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
    seq.addEvent (juce::MidiMessage::textMetaEvent (1, gridMark + " " + juce::String (r.numSteps) + " steps, "
                                                       + juce::String (r.stepsPerBeat) + " per beat"
                                                       + (r.part1 > 0 ? ", part1 " + juce::String (r.part1) : juce::String())), at);
    const auto stepTicks = (double) ticksPerQuarter / juce::jmax (1, r.stepsPerBeat);
    for (int s = 0; s < (int) DrumSlot::count; ++s)
    {
        const auto& lane = r.lanes[(size_t) s];
        const auto note = gmNote ((DrumSlot) s);
        if (lane.empty() || note < 0) continue;
        for (int i = 0; i < r.numSteps && i < (int) lane.size(); ++i)
            if (const auto v = velocityFor (lane[(size_t) i]); v > 0)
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
inline juce::File folder (Target t) { return rootFolder().getChildFile (spec (t).folder); }
inline juce::File tracksFile() { return folder (Target::tr808).getChildFile ("tracks.txt"); }
// Ficheros de un banco: 8 ranuras User; la 808, sus 16 memorias (01.mid ... 16.mid, cada una con A y B); el 606, sus 32
// patrones (01.mid ... 32.mid: 1-16 grupo I, 17-32 grupo II; solo la sección A)
inline int numFiles (Target t) { return t == Target::tr808 ? 16 : t == Target::tr606 ? 32 : numSlots; }
inline juce::File slotFile (Target t, int slot)
{
    if (t == Target::tr808 || t == Target::tr606) return folder (t).getChildFile (juce::String (slot + 1).paddedLeft ('0', 2) + ".mid");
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
constexpr int maxBankSlots = 32;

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
// Banco publicado al hilo de audio (DataSlot): ritmos leídos y su vista como RhythmPattern (punteros a sus cadenas; el
// banco no cambia tras publicarse)
struct Bank
{
    std::array<Rhythm, maxBankSlots> rhythms;
    std::array<bool, maxBankSlots> present {};
    std::array<RhythmPattern, maxBankSlots> views;
    std::array<juce::String, maxBankSlots> errors;
    std::array<std::string, maxBankSlots> names; // copia estable en std::string para RhythmPattern::name
    int count = numSlots;                        // ranuras de este banco (8; la 808 y el 606, 32 patrones)
    Tracks tracks {};                            // 808: sus pistas (RHYTHM TRACK)
    Tr606Tracks::Data tracks606 {};              // 606: sus pistas y marcas D.S. / D.C.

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
    if (t == Target::tr606) // 32 patrones, la sección A de cada fichero
    {
        bank->count = maxBankSlots;
        Tr606Factory::seedIfMissing(); // primera vez: los ejemplos del OM
        bank->tracks606 = Tr606Tracks::read();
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
    if (t == Target::tr808 || t == Target::tr606)
        if (const auto f = t == Target::tr808 ? tracksFile() : Tr606Tracks::file(); f.existsAsFile())
            s << "tracks" << f.getSize() << "@" << juce::String (f.getLastModificationTime().toMilliseconds());
    return s;
}
} // namespace UserRhythms
