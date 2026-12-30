// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

// MIDI learn: fuente MIDI -> destino (índice de parámetro, acción, mando del FM-1 o rueda de pitch / modulación). La UI escribe "learning" y cambia
// asignaciones; el hilo de audio lee, aprende y aplica. Sin bloqueos ni memoria en el audio.
//
// Fuentes (1.1.0):
//  - CC 0-119 (7 bits, valor / 127). Los CC 120-127 son mensajes de modo de canal (All Sound Off, Reset All Controllers,
//    All Notes Off...): no se pueden asignar.
//  - Par de 14 bits (MIDI 1.0: CC 0-31 = MSB, CC 32-63 = su LSB): al aprender un CC 0-31, si el siguiente CC es su n + 32
//    por el mismo canal antes de que acabe el bloque siguiente, la asignación queda como par. El MSB se aplica al llegar su
//    LSB (un solo valor de 16384 pasos, sin el escalón intermedio de hasta 127/16383 = 0,78 %) o, si no llega en ese bloque,
//    al final del bloque con el LSB a 0 (la norma: un MSB nuevo pone el LSB a 0).
//  - Pitch bend (14 bits; solo el global, no el por nota de MPE) y solo para parámetros: asignado, deja de doblar el tono
//    (el procesador quita sus mensajes, bendTaken). Para aprenderlo hay que moverlo al menos un 25 % desde el centro: un
//    roce de la rueda no se lo queda.
//  - NRPN (CC 99/98 eligen el número, 6/38 el valor de 14 bits, 96/97 suben y bajan un paso). 127/127 es el NRPN nulo
//    (nada elegido). Con un RPN elegido (101/100) el data entry es de los motores (GUS, MT-32): ni se aprende ni se aplica.
//    Sin (N)RPN elegido, los CC 6, 38 y 96/97 son CC normales (asignaciones antiguas y controladores que los usan así).
//    Si el aparato nunca manda el LSB (CC 38), el valor es de 7 bits (CC 6 / 127).
//  - Nota (los pads de un controlador mandan notas, no CC) y tecla del teclado numérico del ordenador (0-9 y el
//    decimal; las lee UI/NumpadKeys.h): solo para lo que se pulsa (acceptsKeys): acciones, botones del FM-1, pulsadores
//    de los paneles y parámetros de dos posiciones, que cambian a la otra con cada pulsación. Una nota asignada deja de
//    sonar por el motor. Un destino puede tener a la vez una fuente MIDI y una tecla numérica: van por separado.
//
// Niveles (1.1.0): cada asignación es de un preset, de un motor o de todos (Global); se elige al aprender. Al buscar manda
// la del preset, luego la del motor actual, luego la global. Las del preset se guardan con él (propiedad "midiMap" del
// estado, la mantiene el procesador); las de motor y globales, en el proyecto y en los presets MIDI. Un estado sin motor en
// la asignación (anterior a 1.1.0) es global: suena como antes.
// El canal MIDI no forma parte de la fuente (como antes); el estado de pares y de (N)RPN sí se sigue por canal.
//
// Cada asignación es una ranura de un atómico de 64 bits: una lectura nunca ve una asignación a medias.
struct MidiLearn
{
    static constexpr int maxEngines = 24;                // índices del parámetro "engine" con hueco para motores futuros
    static constexpr int scopeGlobal = 0;                // ámbitos: 0 global, e + 1 motor e, scopePreset el preset actual
    static constexpr int scopePreset = maxEngines + 1;
    static constexpr int numScopes = maxEngines + 2;
    static constexpr int maxSlots = 1024;                // asignaciones a la vez entre todos los ámbitos
    static constexpr int numCc = 120;

    enum Level { levelGlobal = 0, levelEngine, levelPreset };
    enum class Kind { cc = 0, cc14, bend, nrpn, note, numpad };
    // Teclas del teclado numérico: 0-9 y el decimal
    static constexpr int numpadDecimal = 10;
    static constexpr int numNumpadKeys = 11;
    struct Entry
    {
        int scope = 0;
        Kind kind = Kind::cc;
        int number = 0; // CC (MSB si cc14), NRPN, nota o tecla numérica; 0 en bend
        int target = -1;
        bool operator== (const Entry& o) const { return scope == o.scope && kind == o.kind && number == o.number && target == o.target; }
    };

    MidiLearn()
    {
        heldNoteTarget.fill (-1);
        for (auto& k : fm1KeyState) k = -1;
        for (auto& v : panelValue) v = -1;
        for (auto& c : nrpnSel) c = -1;
        pendingPair.fill (-1);
        pendingNrpnTarget.fill (-1);
    }

    static int engineScope (int engineIndex) { return juce::isPositiveAndBelow (engineIndex, maxEngines) ? engineIndex + 1 : scopeGlobal; }
    static bool isAction (int target) { return target >= actionBase && target < actionBase + numActions; }
    static bool isFm1 (int target) { return target >= fm1Base && target < fm1Base + fm1Count; }
    static bool isWheel (int target) { return target >= wheelBase && target < wheelBase + wheelCount; }
    static bool isPanel (int target) { return target >= panelBase && target < panelBase + panelCount; }
    static bool isParam (int target) { return target >= 0 && target < actionBase; }
    static bool isButton (int target) { return target >= buttonBase && target < buttonBase + LearnButtons::capacity; }
    static bool isNumpad (const Entry& e) { return e.kind == Kind::numpad; }

    // Pulsadores de los paneles de la Drum Machine: destinos buttonBase + número (LearnButtons)
    static constexpr int buttonBase = (1 << 21) + 1024;
    LearnButtons buttons;
    // Lo que toca un pulsador al llegarle una nota o un CC (hilo de audio). Lo instala el procesador
    std::function<void (const LearnButtons::Sound&, bool isDown)> onSound;

    // Parámetros de dos posiciones, por su índice. Al crear el procesador, antes del audio
    void setParameters (const juce::Array<juce::AudioProcessorParameter*>& params)
    {
        isSwitch.clear();
        for (const auto* param : params)
            isSwitch.push_back (param->isBoolean() || param->getNumSteps() == 2);
    }

    // ¿Se puede pulsar? Entonces admite una nota o una tecla del teclado numérico
    bool acceptsKeys (int target) const
    {
        if (isParam (target))
            return target < (int) isSwitch.size() && isSwitch[(size_t) target];
        const auto isFm1Button = isFm1 (target) && target - fm1Base < fm1NumKeys;
        return isAction (target) || isFm1Button || isButton (target);
    }

    // Kit de la Drum Machine elegido (parámetro drumModel; lo instala el procesador). Los pulsadores de los demás kits
    // no actúan: así el mismo pad puede servir para uno en cada kit
    const std::atomic<float>* drumModelParam = nullptr;
    bool isKitShown (int button) const
    {
        constexpr int drumMachineEngine = 5;
        return currentEngine() == drumMachineEngine && drumModelParam != nullptr
               && (int) drumModelParam->load (std::memory_order_relaxed) == buttons.kitOfButton (button);
    }

    // Motor actual: lo lee del parámetro "engine" (lo instala el procesador), así la UI ve el ámbito correcto aunque el
    // audio esté parado
    const std::atomic<float>* engineParam = nullptr;
    int currentEngine() const { return engineParam != nullptr ? (int) engineParam->load (std::memory_order_relaxed) : 0; }
    int scopeForLevel (int level) const
    {
        return level == levelPreset ? scopePreset : level == levelEngine ? engineScope (currentEngine()) : scopeGlobal;
    }
    // Nivel de un ámbito (para la UI)
    static int levelOf (int scope) { return scope == scopePreset ? levelPreset : scope == scopeGlobal ? levelGlobal : levelEngine; }

    //==========================================================================
    // Cambios de asignación (hilo de mensajes; Learn, en el de audio)

    // Asigna e (sustituye lo que hubiera en su ámbito para esa fuente y para ese destino). false = sin ranura libre: no
    // cambia nada
    bool assign (const Entry& e)
    {
        if (! valid (e))
            return false;
        const auto packed = pack (e);
        bool placed = false;
        const auto top = highWater.load();
        for (int i = 0; i < top; ++i)
        {
            auto& slot = slots[(size_t) i];
            auto raw = slot.load();
            if (raw == 0)
                continue;
            const auto o = unpack (raw);
            if (o.scope != e.scope)
                continue;
            // Un CC 32-63 suelto en el ámbito de un par: el par pasa a CC de 7 bits (su LSB es ahora otra cosa)
            if (e.kind == Kind::cc && e.number >= 32 && e.number < 64 && o.kind == Kind::cc14 && o.number == e.number - 32
                && o.target != e.target)
            {
                auto plain = o;
                plain.kind = Kind::cc;
                slot.compare_exchange_strong (raw, pack (plain));
                continue;
            }
            const auto isSameControl = o.target == e.target && isNumpad (o) == isNumpad (e);
            const auto isSourceTaken = sameSource (o, e) && ! areInDifferentKits (o.target, e.target);
            const auto isLsbOfPair = e.kind == Kind::cc14 && o.kind == Kind::cc && o.number == e.number + 32;
            if (isSameControl || isSourceTaken || isLsbOfPair)
            {
                if (! placed) { slot.store (packed); placed = true; }
                else          slot.store (0);
            }
        }
        if (! placed)
            placed = storeFree (packed);
        if (placed)
            changed (e.scope);
        return placed;
    }

    void remove (const Entry& e)
    {
        const auto packed = pack (e);
        const auto top = highWater.load();
        for (int i = 0; i < top; ++i)
            if (slots[(size_t) i].load() == packed)
                slots[(size_t) i].store (0);
        changed (e.scope);
    }

    // Quita las fuentes MIDI de un destino en un ámbito
    void removeTarget (int scope, int target)
    {
        forEachSlot ([&] (std::atomic<juce::uint64>& slot, const Entry& o)
                     { if (o.scope == scope && o.target == target && ! isNumpad (o)) slot.store (0); });
        changed (scope);
    }

    // Quita la asignación que manda ahora para un destino (la del preset, la del motor o la global)
    void clear (int target)
    {
        if (const auto s = scopeShowing (target); s >= 0)
            removeTarget (s, target);
    }

    void clearScope (int scope)
    {
        forEachSlot ([&] (std::atomic<juce::uint64>& slot, const Entry& o) { if (o.scope == scope) slot.store (0); });
        changed (scope);
    }

    // Todo menos el preset (cargar un proyecto o un preset MIDI)
    void clearAllButPreset()
    {
        forEachSlot ([] (std::atomic<juce::uint64>& slot, const Entry& o) { if (o.scope != scopePreset) slot.store (0); });
        changed (scopeGlobal);
    }

    // Todas las asignaciones, en el orden de las ranuras
    std::vector<Entry> entries() const
    {
        std::vector<Entry> list;
        const auto top = highWater.load();
        for (int i = 0; i < top; ++i)
            if (const auto raw = slots[(size_t) i].load(); raw != 0)
                list.push_back (unpack (raw));
        return list;
    }

    // La asignación que manda ahora para un destino (preset > motor actual > global); scope -1 si no hay.
    // fromNumpad: la del teclado numérico en vez de la MIDI
    Entry showing (int target, bool fromNumpad = false) const
    {
        Entry best; best.scope = -1;
        int bestRank = 0;
        const auto engine = engineScope (currentEngine());
        const auto top = highWater.load();
        for (int i = 0; i < top; ++i)
            if (const auto raw = slots[(size_t) i].load(); raw != 0)
            {
                const auto o = unpack (raw);
                if (o.target != target || isNumpad (o) != fromNumpad) continue;
                if (const auto r = rankOf (o, engine); r > bestRank) { bestRank = r; best = o; }
            }
        return best;
    }
    int scopeShowing (int target) const { return showing (target).scope; }

    // La asignación MIDI de un destino en un ámbito concreto; scope -1 si no hay
    Entry find (int scope, int target) const
    {
        Entry found; found.scope = -1;
        forEachSlotConst ([&] (const Entry& o)
        {
            if (o.scope == scope && o.target == target && ! isNumpad (o))
                found = o;
        });
        return found;
    }

    //==========================================================================
    // Ruedas de pitch y de modulación (1.1.0; KEYS, UI/PlayDock.h): destinos wheelBase + k. No son parámetros: lo asignado a
    // una rueda se traduce en el flujo MIDI a pitch bend (canal del mensaje) o CC 1, como si se moviera la rueda física, y así
    // llega igual a todos los motores (también a los que leen el MIDI tal cual: MT-32, GUS, DX7, chips). Fuente de fábrica:
    // el pitch bend y el CC 1 del controlador; asignar otra fuente a la rueda, o esa fuente a otro destino, la sustituye (el
    // procesador quita sus mensajes: pitchTaken, modTaken). Se guardan por su id ("wheel:pitch", "wheel:mod")
    static constexpr int wheelBase = (1 << 21) + 64, wheelPitch = 0, wheelMod = 1, wheelCount = 2; // (tras los del FM-1)
    static juce::String wheelId (int k) { return k == wheelPitch ? "wheel:pitch" : "wheel:mod"; }
    static int wheelFromId (const juce::String& id) { return id == "wheel:pitch" ? wheelPitch : id == "wheel:mod" ? wheelMod : -1; }
    static juce::String wheelName (int k) { return k == wheelPitch ? "Pitch wheel" : "Mod wheel"; }
    bool wheelAssigned (int k) const { return showing (wheelBase + k).scope >= 0; }
    // ¿El pitch bend / el CC 1 del controlador dejan de ser la rueda? (asignados a otro destino, u otra fuente a la rueda)
    bool pitchTaken() const { return bendTaken() || wheelAssigned (wheelPitch); }
    bool modTaken() const { return ccTaken (1) || wheelAssigned (wheelMod); }
    // Valor pendiente de una rueda por lo asignado (pitch 0-16383, mod 0-127) y su canal; -1 nada (solo hilo de audio)
    int takeWheel (int k, int& channel)
    {
        channel = wheelChannel[(size_t) k];
        return std::exchange (wheelOut[(size_t) k], -1);
    }

    // Asignaciones de fábrica (1.1.0): un control del aparato que sigue a la rueda de modulación (el PEDAL del Polivoks),
    // como hacen los sintetizadores comerciales. No ocupan ranura ni se guardan. Mandan solo con su motor y si el destino no
    // tiene una asignación del usuario (preset, motor actual o global): aprender una fuente para él la sustituye. Las aplica
    // el procesador con el valor final de la rueda (followsModWheel)
    struct Factory { int engine = -1; int target = -1; };
    static constexpr int maxFactory = 4;
    void addFactory (int engineIndex, int target) // al crear el procesador, antes del audio
    {
        if (numFactory < maxFactory && isParam (target))
            factory[(size_t) numFactory++] = { engineIndex, target };
    }
    // La de fábrica que manda ahora para un destino; target -1 si no hay
    Factory factoryShowing (int target) const
    {
        if (showing (target).scope >= 0)
            return {};
        for (int i = 0; i < numFactory; ++i)
            if (const auto& f = factory[(size_t) i]; f.target == target && f.engine == currentEngine())
                return f;
        return {};
    }
    // Destino de fábrica que sigue ahora a la rueda de modulación; -1 si no hay
    int followsModWheel() const
    {
        for (int i = 0; i < numFactory; ++i)
            if (const auto& f = factory[(size_t) i]; f.engine == currentEngine() && showing (f.target).scope < 0)
                return f.target;
        return -1;
    }

    // Texto de las fuentes que mandan ahora ("CC 7", "CC 1+33", "Bend", "NRPN 1234", "Note 36", "Numpad 5"); vacío si
    // no hay
    juce::String describe (int target) const
    {
        juce::StringArray sources;
        if (const auto e = showing (target); e.scope >= 0)
            sources.add (sourceText (e));
        else if (factoryShowing (target).target >= 0)
            sources.add ("Mod wheel");
        if (const auto e = showing (target, true); e.scope >= 0)
            sources.add (sourceText (e));
        return sources.joinIntoString (", ");
    }
    static juce::String numpadText (int key) { return key == numpadDecimal ? juce::String (".") : juce::String (key); }

    static juce::String sourceText (const Entry& e)
    {
        switch (e.kind)
        {
            case Kind::cc:   return "CC " + juce::String (e.number);
            case Kind::cc14: return "CC " + juce::String (e.number) + "+" + juce::String (e.number + 32);
            case Kind::bend: return "Bend";
            case Kind::nrpn: return "NRPN " + juce::String (e.number);
            case Kind::note:
            {
                constexpr int octaveOfMiddleC = 4;
                const auto name = juce::MidiMessage::getMidiNoteName (e.number, true, true, octaveOfMiddleC);
                return "Note " + juce::String (e.number) + " (" + name + ")";
            }
            case Kind::numpad: return "Numpad " + numpadText (e.number);
        }
        return {};
    }
    // Corto, para la etiqueta de un mando ("74", "1+33", "PB", "N1234", "n36", "KP5"); vacío si no hay
    juce::String describeShort (int target) const
    {
        juce::StringArray sources;
        if (const auto e = showing (target); e.scope >= 0)
            sources.add (shortText (e));
        else if (factoryShowing (target).target >= 0)
            sources.add ("MW");
        if (const auto e = showing (target, true); e.scope >= 0)
            sources.add (shortText (e));
        return sources.joinIntoString (" ");
    }
    static juce::String shortText (const Entry& e)
    {
        switch (e.kind)
        {
            case Kind::cc:   return juce::String (e.number);
            case Kind::cc14: return juce::String (e.number) + "+" + juce::String (e.number + 32);
            case Kind::bend: return "PB";
            case Kind::nrpn: return "N" + juce::String (e.number);
            case Kind::note: return "n" + juce::String (e.number);
            case Kind::numpad: return "KP" + numpadText (e.number);
        }
        return {};
    }
    static juce::String levelName (int level) { return level == levelPreset ? "Preset" : level == levelEngine ? "Engine" : "Global"; }

    // Fuente como texto estable para guardar ("cc74", "cc1+33", "bend", "nrpn1234", "note36", "numpad5", "numpaddot") y
    // su lectura (scope y target, de quien llama)
    static juce::String sourceId (const Entry& e)
    {
        switch (e.kind)
        {
            case Kind::cc:   return "cc" + juce::String (e.number);
            case Kind::cc14: return "cc" + juce::String (e.number) + "+" + juce::String (e.number + 32);
            case Kind::bend: return "bend";
            case Kind::nrpn: return "nrpn" + juce::String (e.number);
            case Kind::note: return "note" + juce::String (e.number);
            case Kind::numpad:
                return e.number == numpadDecimal ? juce::String ("numpaddot") : "numpad" + juce::String (e.number);
        }
        return {};
    }
    static std::optional<Entry> parseSource (const juce::String& text)
    {
        Entry e;
        const auto t = text.trim().toLowerCase();
        if (t == "bend") { e.kind = Kind::bend; return e; }
        if (t.startsWith ("nrpn") && t.substring (4).containsOnly ("0123456789") && t.length() > 4)
        {
            e.kind = Kind::nrpn; e.number = t.substring (4).getIntValue();
            return juce::isPositiveAndBelow (e.number, 16383) ? std::optional<Entry> (e) : std::nullopt;
        }
        if (t.startsWith ("note"))
            return numberedSource (Kind::note, t.substring (4), 128);
        if (t == "numpaddot")
            return Entry { 0, Kind::numpad, numpadDecimal, -1 };
        if (t.startsWith ("numpad"))
            return numberedSource (Kind::numpad, t.substring (6), numpadDecimal);
        if (t.startsWith ("cc"))
        {
            const auto body = t.substring (2);
            const auto msb = body.upToFirstOccurrenceOf ("+", false, false);
            if (msb.isEmpty() || ! msb.containsOnly ("0123456789")) return std::nullopt;
            e.number = msb.getIntValue();
            e.kind = body.contains ("+") ? Kind::cc14 : Kind::cc;
            if (e.kind == Kind::cc14 && (e.number >= 32 || body.fromFirstOccurrenceOf ("+", false, false).getIntValue() != e.number + 32))
                return std::nullopt;
            return juce::isPositiveAndBelow (e.number, numCc) ? std::optional<Entry> (e) : std::nullopt;
        }
        return std::nullopt;
    }

    static std::optional<Entry> numberedSource (Kind kind, const juce::String& digits, int limit)
    {
        if (digits.isEmpty() || ! digits.containsOnly ("0123456789") || digits.getIntValue() >= limit)
            return std::nullopt;
        return Entry { 0, kind, digits.getIntValue(), -1 };
    }

    // Avisos a quien muestra o guarda: version cambia con cada asignación; presetChanged, si fue en el preset (el procesador
    // lo pasa a la propiedad "midiMap" en el hilo de mensajes)
    std::atomic<int> version { 0 };
    std::atomic<bool> presetChanged { false };

    //==========================================================================
    // Hilo de audio

    // ¿El pitch bend está asignado ahora (preset, motor actual o global)? Entonces el procesador quita sus mensajes
    bool bendTaken() const { return bendTarget() >= 0; }

    // ¿Hay que mirar las notas? (alguna está asignada, o se espera una)
    bool watchesNotes() const
    {
        auto found = acceptsKeys (learning.load());
        forEachSlotConst ([&found] (const Entry& o) { found = found || o.kind == Kind::note; });
        return found;
    }

    // Destino de una tecla del teclado numérico; -1 si no tiene (cualquier hilo)
    int numpadTarget (int key) const { return targetOf (Kind::numpad, key); }

    // Aprender: destino y nivel (Level). La UI llama a startLearn; el hilo de audio lo resuelve con el primer mensaje válido
    void startLearn (int target, int level)
    {
        learnLevel.store (juce::jlimit (0, 2, level));
        learning.store (target);
    }

    // m: un mensaje del controlador o del host. globalBend: el procesador dice si un pitch bend es el global (con MPE, el
    // de los canales de nota no es fuente). setValueNotifyingHost desde el hilo de audio es el patrón habitual en JUCE (el
    // wrapper encola el aviso)
    // Devuelve true si el mensaje es una nota asignada: ya no suena por el motor
    bool handle (const juce::MidiMessage& m, const juce::Array<juce::AudioProcessorParameter*>& params, bool globalBend)
    {
        if (m.isNoteOnOrOff())
            return handleNote (m, params);
        if (m.isPitchWheel())
        {
            if (! globalBend)
                return false;
            const auto v = m.getPitchWheelValue(); // 0-16383
            msgChannel = m.getChannel();
            // Learn: solo parámetros (y las ruedas) y con la rueda movida >= 25 % (4096 de 8192) desde el centro
            if (auto target = learning.load(); (isParam (target) || isWheel (target)) && std::abs (v - 8192) >= 2048)
                if (const auto t = target; learning.compare_exchange_strong (target, -1))
                    learnAssign ({ 0, Kind::bend, 0, t });
            if (const auto t = bendTarget(); isParam (t))
                setParam (t, (float) v / 16383.0f, params);
            else if (isWheel (t))
                apply (t, (float) v / 16383.0f, v >> 7, params, true);
            return false;
        }
        if (! m.isController())
            return false;
        const auto c = m.getControllerNumber();
        const auto v = m.getControllerValue();
        const auto ch = (size_t) juce::jlimit (1, 16, m.getChannel()) - 1;
        msgChannel = (int) ch + 1;
        if (c >= numCc)
        {
            if (learning.load() >= 0)
                rejectedCc.store (c); // la UI avisa; el parámetro sigue esperando un CC válido
            return false;
        }

        // (N)RPN: 99/98 eligen un NRPN (127/127, el nulo: nada), 101/100 un RPN (de los motores)
        switch (c)
        {
            case 99: case 98:
                nrpnSel[ch] = c == 99 ? (nrpnSel[ch] < 0 ? v << 7 : (v << 7) | (nrpnSel[ch] & 127))
                                      : (nrpnSel[ch] < 0 ? v : (nrpnSel[ch] & ~127) | v);
                if (nrpnSel[ch] == 16383) nrpnSel[ch] = -1;
                rpnSel[ch] = false;
                return false;
            case 101: case 100:
                rpnSel[ch] = true;
                nrpnSel[ch] = -1;
                return false;
            case 6: case 38: case 96: case 97:
                if (rpnSel[ch])
                    return false; // data entry de un RPN: de los motores
                if (nrpnSel[ch] >= 0)
                {
                    handleNrpn (c, v, ch, params);
                    return false;
                }
                break;      // sin (N)RPN elegido: CC normal
            default: break;
        }

        // Par de 14 bits recién aprendido: si este CC es el LSB del aprendido (mismo canal), la asignación pasa a par
        if (pairPending >= 0)
        {
            if (c == pairPending + 32 && (int) ch == pairChannel)
            {
                Entry plain { pairScope, Kind::cc, pairPending, pairTarget };
                auto pair = plain; pair.kind = Kind::cc14;
                if (findSlot (pack (plain)) >= 0)
                    assign (pair);
            }
            pairPending = -1;
        }

        if (c < 32)
            msbValue[ch][(size_t) c] = v; // siempre: el LSB que llegue después lo necesita aunque el MSB no esté asignado

        if (auto target = learning.load(); target >= 0)
            if (const auto t = target; learning.compare_exchange_strong (target, -1))
                if (const auto s = learnAssign ({ 0, Kind::cc, c, t }); s >= 0 && c < 32)
                {
                    pairPending = c; pairScope = s; pairTarget = t; pairChannel = (int) ch; pairBlocks = 2;
                }

        // Qué asignación manda para este CC: como MSB o CC suelto (número c) o como LSB de un par (número c - 32)
        const auto engine = engineScope (currentEngine());
        Entry best; int bestRank = 0;
        forEachSlotConst ([&] (const Entry& o)
        {
            const auto asMsb = (o.kind == Kind::cc || o.kind == Kind::cc14) && o.number == c;
            const auto asLsb = o.kind == Kind::cc14 && c >= 32 && c < 64 && o.number == c - 32;
            if (! asMsb && ! asLsb) return;
            if (const auto r = rankOf (o, engine); r > bestRank) { bestRank = r; best = o; }
        });
        if (bestRank == 0)
            return false;
        if (best.kind == Kind::cc14 && isParam (best.target))
        {
            const auto base = (size_t) best.number;
            if (best.number == c) // MSB: espera a su LSB (este bloque) o al final del bloque
            {
                pendingPair[base] = best.target;
                pendingPairValue[base] = v << 7;
            }
            else                  // LSB: un solo valor con su MSB
            {
                pendingPair[base] = -1;
                setParam (best.target, (float) ((msbValue[ch][base] << 7) | v) / 16383.0f, params);
            }
            return false;
        }
        if (best.kind == Kind::cc14 && best.number != c)
            return false; // LSB de un par asignado a una acción o al FM-1: son de 7 bits, solo el MSB
        apply (best.target, (float) v / 127.0f, v, params);
        return false;
    }

    // Al final de los mensajes del bloque: aplica los MSB que no tuvieron LSB y caduca la espera del par recién aprendido
    void endBlock (const juce::Array<juce::AudioProcessorParameter*>& params)
    {
        for (size_t b = 0; b < pendingPair.size(); ++b)
            if (const auto t = std::exchange (pendingPair[b], -1); t >= 0)
                setParam (t, (float) pendingPairValue[b] / 16383.0f, params);
        for (size_t ch = 0; ch < 16; ++ch)
            if (const auto t = std::exchange (pendingNrpnTarget[ch], -1); t >= 0)
                apply (t, nrpnSeenLsb[ch] ? (float) (pendingNrpnValue[ch] << 7) / 16383.0f : (float) pendingNrpnValue[ch] / 127.0f,
                       pendingNrpnValue[ch], params, nrpnSeenLsb[ch]);
        if (pairPending >= 0 && --pairBlocks <= 0)
            pairPending = -1;
    }

    // Acciones sin parámetro (PANIC y transporte): destinos actionBase + k (los parámetros nunca llegan ahí). El hilo de
    // audio marca actionPending; PANIC lo consume el propio processBlock y el transporte, el hilo de mensajes
    // (KoniSynthProcessor::pollActions, 50 Hz)
    // actionRevoke: Take back control de la sesión del agente (Agent/AgentSession.h). Se guardan por su id: solo al final
    // actionFm1Panic: el PANIC del panel del FM-1 (reinicia la máquina; KoniSynthProcessor::fm1Panic)
    // actionVl1Reset..actionVl1OneKey: la botonera del VL-1 (KoniSynthProcessor::vl1Key), en el orden del panel.
    // actionVl1Adsr: enciende y apaga el selector ADSR del VL-1 (KoniSynthProcessor::setVl1Adsr)
    // actionVl1RhythmRun: Play/Stop de la caja de ritmos del VL-1 (KoniSynthProcessor::toggleVl1Rhythm)
    enum Action { actionPanic = 0, actionRecord, actionStop, actionPlay, actionRevoke, actionFm1Panic,
                  actionVl1Reset, actionVl1Del, actionVl1TempoUp, actionVl1TempoDown, actionVl1Rhythm, actionVl1Mlc,
                  actionVl1Music, actionVl1AutoPlay, actionVl1OneKey, actionVl1Adsr, actionVl1RhythmRun, numActions };
    static constexpr int actionBase = 1 << 20;
    static const char* actionId (int k)
    {
        static const char* ids[numActions] { "panic", "record", "stop", "play", "revoke", "fm1panic",
                                             "vl1reset", "vl1del", "vl1tempoup", "vl1tempodown", "vl1rhythm", "vl1mlc",
                                             "vl1music", "vl1autoplay", "vl1onekey", "vl1adsr", "vl1rhythmrun" };
        return ids[k];
    }
    // Nombre visible de una acción (ventana MIDI Mappings)
    static juce::String actionName (int k)
    {
        static const char* names[numActions] { "PANIC", "Record", "Stop", "Play", "Take back control (agent)", "FM-1 PANIC",
                                               "VL-1 RESET", "VL-1 DEL", "VL-1 TEMPO up", "VL-1 TEMPO down", "VL-1 RHYTHM",
                                               "VL-1 ML-C", "VL-1 MUSIC", "VL-1 AUTO PLAY", "VL-1 ONE KEY PLAY", "VL-1 ADSR",
                                               "VL-1 Rhythm Play/Stop" };
        return juce::isPositiveAndBelow (k, (int) numActions) ? juce::String (names[k]) : juce::String ("?");
    }
    bool takeAction (int k) { return actionPending[(size_t) k].exchange (false); }
    std::array<std::atomic<bool>, numActions> actionPending {};
    std::array<int, numActions> actionLast {}; // último valor (7 bits) de la fuente (solo hilo de audio)

    // Mandos del panel del FM-1 (Engines/Fm1.h; no son parámetros): destinos fm1Base + k. k 0-13 botones (tecla de la
    // matriz: pulsado mientras el valor >= 64), 16-22 encoders (el valor absoluto se toma como diferencia: kFm1EncSpan clics
    // de 0 a 127), 24 MASTER (0-127 -> ADC 0-1023). El hilo de audio deja lo pendiente; el de mensajes lo manda al aparato
    // (KoniSynthProcessor::pollActions). Se guardan por su id ("fm1:key:N", "fm1:enc:N", "fm1:master")
    static constexpr int fm1Base = 1 << 21, fm1Count = 25, fm1NumKeys = 14, fm1EncFirst = 16, fm1Master = 24;
    static constexpr float kFm1EncSpan = 48.0f;
    static juce::String fm1Id (int k)
    {
        return k < 14 ? "fm1:key:" + juce::String (k) : k < fm1Master ? "fm1:enc:" + juce::String (k - fm1EncFirst) : juce::String ("fm1:master");
    }
    static int fm1FromId (const juce::String& id)
    {
        if (id == "fm1:master") return fm1Master;
        if (id.startsWith ("fm1:key:")) return juce::jlimit (0, 13, id.getTrailingIntValue());
        if (id.startsWith ("fm1:enc:")) return fm1EncFirst + juce::jlimit (0, 6, id.getTrailingIntValue());
        return -1;
    }
    std::array<std::atomic<int>, 14> fm1KeyState; // -1 nada (MidiLearn())
    std::array<std::atomic<int>, 7> fm1Clicks {};          // clics pendientes por encoder
    std::atomic<int> fm1MasterValue { -1 };                // ADC pendiente; -1 nada
    std::array<int, 7> fm1EncLast = [] { std::array<int, 7> a; a.fill (-1); return a; }(); // (solo hilo de audio)
    std::array<float, 7> fm1EncAcc {};
    std::array<int, 14> fm1KeyLast {};

    void handleFm1 (int k, int v)
    {
        if (k < 14)
        {
            const auto down = v >= 64 ? 1 : 0;
            if (down != fm1KeyLast[(size_t) k])
            {
                fm1KeyLast[(size_t) k] = down;
                fm1KeyState[(size_t) k].store (down);
            }
        }
        else if (k < fm1Master)
        {
            const auto e = (size_t) (k - fm1EncFirst);
            if (fm1EncLast[e] >= 0)
            {
                fm1EncAcc[e] += (float) (v - fm1EncLast[e]) * kFm1EncSpan / 127.0f;
                const auto d = (int) fm1EncAcc[e]; // (hacia cero: el resto queda para el siguiente)
                if (d != 0)
                {
                    fm1EncAcc[e] -= (float) d;
                    fm1Clicks[e].fetch_add (d);
                }
            }
            fm1EncLast[e] = v; // (el primer valor solo sitúa el mando)
        }
        else
            fm1MasterValue.store (juce::roundToInt ((float) v * 1023.0f / 127.0f));
    }

    // Mandos de panel que no son parámetros: estado de edición de las caras de la Drum Machine (UI/DrumKitPanel.h) y el
    // SELECT/VOLUME del MT-32 (UI/Mt32Panel.h). Destinos panelBase + k (tras las ruedas). Conmutadores: se guarda el último
    // valor 0-127 y el panel lo reparte entre sus n posiciones; el SELECT, como los encoders del FM-1 (el valor absoluto
    // como diferencia: kPanelEncSpan pasos de 0 a 127). Lo aplica el panel abierto, a 30 Hz: son mandos de edición, sin el
    // panel no tienen efecto; al crearse el panel descarta lo pendiente. Se guardan por su id ("panel:<id>"); solo al final
    enum Panel { panel808Mode = 0, panel808Inst, panel808PreScale, panel78Inst, panel78Lock, panel78Ab, panelMpRow,
                 panelMt32Select, panel606Mode, panel606Inst, panel606Scale, panelCount };
    static constexpr int panelBase = (1 << 21) + 128;
    static constexpr float kPanelEncSpan = 32.0f;
    static const char* panelId (int k)
    {
        static const char* ids[panelCount] { "808mode", "808inst", "808prescale", "cr78inst", "cr78lock", "cr78ab", "minipopsrow",
                                             "mt32select", "606mode", "606inst", "606scale" };
        return ids[k];
    }
    static int panelFromId (const juce::String& id)
    {
        if (id.startsWith ("panel:"))
            for (int k = 0; k < panelCount; ++k)
                if (id.fromFirstOccurrenceOf (":", false, false) == panelId (k))
                    return k;
        return -1;
    }
    static juce::String panelName (int k)
    {
        static const char* names[panelCount] { "TR-808 PATTERN WRITE", "TR-808 INSTRUMENT-SELECT", "TR-808 PRE-SCALE",
                                               "CR-78 instrument", "CR-78 MEMORY W/D / PLAY / ALL", "CR-78 RHYTHM A / B",
                                               "Mini Pops row", "MT-32 SELECT/VOLUME", "TR-606 MODE", "TR-606 TRACK/INSTRUMENT",
                                               "TR-606 SCALE" };
        return juce::isPositiveAndBelow (k, (int) panelCount) ? juce::String (names[k]) : juce::String ("?");
    }
    int takePanel (int k) { return panelValue[(size_t) k].exchange (-1); }
    int takePanelClicks() { return panelClicks.exchange (0); }
    std::array<std::atomic<int>, panelCount> panelValue; // último valor 0-127 pendiente; -1 nada (MidiLearn())
    std::atomic<int> panelClicks { 0 };                  // pasos pendientes del SELECT/VOLUME del MT-32
    int panelEncLast = -1;                               // (solo hilo de audio)
    float panelEncAcc = 0.0f;

    void handlePanel (int k, int v)
    {
        if (k != panelMt32Select)
        {
            panelValue[(size_t) k].store (v);
            return;
        }
        if (panelEncLast >= 0)
        {
            panelEncAcc += (float) (v - panelEncLast) * kPanelEncSpan / 127.0f;
            if (const auto d = (int) panelEncAcc; d != 0) // (hacia cero: el resto queda para el siguiente)
            {
                panelEncAcc -= (float) d;
                panelClicks.fetch_add (d);
            }
        }
        panelEncLast = v; // (el primer valor solo sitúa el mando)
    }

    std::atomic<int> learning { -1 };     // destino esperando una fuente; -1 = ninguno
    std::atomic<int> learnLevel { levelEngine };
    std::atomic<int> rejectedCc { -1 };   // último CC 120-127 recibido durante MIDI Learn (lo consume la UI)
    std::atomic<bool> learnFull { false }; // un Learn no cupo (maxSlots asignaciones): lo consume la UI

private:
    // Ranura: bit 63 ocupada, 56-60 ámbito, 40-53 número, 36-38 tipo, 0-21 destino (parámetro < 2^20, acción 2^20 + k,
    // FM-1 2^21 + k)
    static juce::uint64 pack (const Entry& e)
    {
        return (1ull << 63) | ((juce::uint64) (e.scope & 31) << 56) | ((juce::uint64) (e.number & 16383) << 40)
             | ((juce::uint64) ((int) e.kind & 7) << 36) | (juce::uint64) (e.target & 0x3fffff);
    }
    static Entry unpack (juce::uint64 raw)
    {
        Entry e;
        e.scope = (int) ((raw >> 56) & 31);
        e.number = (int) ((raw >> 40) & 16383);
        e.kind = (Kind) ((raw >> 36) & 7);
        e.target = (int) (raw & 0x3fffff);
        return e;
    }
    bool valid (const Entry& e) const
    {
        if (! juce::isPositiveAndBelow (e.scope, numScopes) || e.target < 0 || e.target >= (1 << 22))
            return false;
        switch (e.kind)
        {
            case Kind::cc:   return juce::isPositiveAndBelow (e.number, numCc);
            case Kind::cc14: return juce::isPositiveAndBelow (e.number, 32);
            case Kind::bend: return e.number == 0 && (isParam (e.target) || isWheel (e.target));
            case Kind::nrpn: return juce::isPositiveAndBelow (e.number, 16383);
            case Kind::note: return juce::isPositiveAndBelow (e.number, 128) && acceptsKeys (e.target);
            case Kind::numpad: return juce::isPositiveAndBelow (e.number, numNumpadKeys) && acceptsKeys (e.target);
        }
        return false;
    }

    // Dos pulsadores de kits distintos nunca están a la vez en pantalla: pueden compartir la fuente
    bool areInDifferentKits (int targetA, int targetB) const
    {
        return isButton (targetA) && isButton (targetB)
               && buttons.kitOfButton (targetA - buttonBase) != buttons.kitOfButton (targetB - buttonBase);
    }
    // Misma fuente: CC y par comparten el número del MSB
    static bool sameSource (const Entry& a, const Entry& b)
    {
        const auto ccA = a.kind == Kind::cc || a.kind == Kind::cc14, ccB = b.kind == Kind::cc || b.kind == Kind::cc14;
        if (ccA && ccB) return a.number == b.number;
        return a.kind == b.kind && a.number == b.number;
    }
    // Prioridad de un ámbito con el motor actual: preset 3, motor 2, global 1; otro motor 0 (no cuenta)
    static int rank (int scope, int engine)
    {
        return scope == scopePreset ? 3 : scope == scopeGlobal ? 1 : scope == engine ? 2 : 0;
    }
    // La de una asignación: la de su ámbito, y 0 si es un pulsador de un kit que no se ve
    int rankOf (const Entry& e, int engine) const
    {
        if (isButton (e.target) && ! isKitShown (e.target - buttonBase))
            return 0;
        return rank (e.scope, engine);
    }

    template <typename F> void forEachSlot (F&& f)
    {
        const auto top = highWater.load();
        for (int i = 0; i < top; ++i)
            if (const auto raw = slots[(size_t) i].load(); raw != 0)
                f (slots[(size_t) i], unpack (raw));
    }
    template <typename F> void forEachSlotConst (F&& f) const
    {
        const auto top = highWater.load();
        for (int i = 0; i < top; ++i)
            if (const auto raw = slots[(size_t) i].load(); raw != 0)
                f (unpack (raw));
    }
    int findSlot (juce::uint64 packed) const
    {
        const auto top = highWater.load();
        for (int i = 0; i < top; ++i)
            if (slots[(size_t) i].load() == packed) return i;
        return -1;
    }
    // Primera ranura libre (compare_exchange: la UI y el Learn del audio no se quedan la misma)
    bool storeFree (juce::uint64 packed)
    {
        for (int i = 0; i < maxSlots; ++i)
        {
            juce::uint64 expected = 0;
            if (slots[(size_t) i].compare_exchange_strong (expected, packed))
            {
                for (auto top = highWater.load(); top < i + 1 && ! highWater.compare_exchange_weak (top, i + 1);) {}
                return true;
            }
        }
        return false;
    }
    void changed (int scope)
    {
        version.fetch_add (1);
        if (scope == scopePreset)
            presetChanged.store (true);
    }

    // Learn en el hilo de audio: el ámbito sale del nivel elegido; -1 si no cupo
    int learnAssign (Entry e)
    {
        e.scope = scopeForLevel (learnLevel.load());
        if (assign (e))
            return e.scope;
        learnFull.store (true);
        return -1;
    }

    // ¿Alguna asignación del usuario que manda ahora usa este CC (suelto, MSB o LSB de un par)?
    bool ccTaken (int c) const
    {
        const auto engine = engineScope (currentEngine());
        bool taken = false;
        forEachSlotConst ([&] (const Entry& o)
        {
            const auto uses = ((o.kind == Kind::cc || o.kind == Kind::cc14) && o.number == c)
                           || (o.kind == Kind::cc14 && c >= 32 && c < 64 && o.number == c - 32);
            taken = taken || (uses && rankOf (o, engine) > 0);
        });
        return taken;
    }

    std::array<Factory, maxFactory> factory {};
    int numFactory = 0; // (solo se escribe al crear el procesador)
    std::array<int, wheelCount> wheelOut { -1, -1 }, wheelChannel { 1, 1 }; // (solo hilo de audio)
    int msgChannel = 1;                                                     // canal del mensaje en curso

    // Destino que manda ahora para una fuente; -1 si no hay
    int targetOf (Kind kind, int number) const
    {
        const auto engine = engineScope (currentEngine());
        int best = -1, bestRank = 0;
        forEachSlotConst ([&] (const Entry& o)
        {
            if (o.kind != kind || o.number != number)
                return;
            if (const auto r = rankOf (o, engine); r > bestRank)
            {
                bestRank = r;
                best = o.target;
            }
        });
        return best;
    }
    int bendTarget() const { return targetOf (Kind::bend, 0); }
    int nrpnTarget (int number) const { return targetOf (Kind::nrpn, number); }

    // Una nota: si está asignada, pulsa o suelta su destino. La suelta va al que se pulsó, aunque entre medias haya
    // cambiado el kit o la asignación
    bool handleNote (const juce::MidiMessage& m, const juce::Array<juce::AudioProcessorParameter*>& params)
    {
        const auto note = m.getNoteNumber();
        auto& heldTarget = heldNoteTarget[(size_t) note];
        if (! m.isNoteOn())
        {
            const auto released = std::exchange (heldTarget, -1);
            if (released >= 0)
                press (released, false, params);
            return released >= 0;
        }
        auto waiting = learning.load();
        if (const auto target = waiting; acceptsKeys (target) && learning.compare_exchange_strong (waiting, -1))
            learnAssign ({ 0, Kind::note, note, target });
        const auto target = targetOf (Kind::note, note);
        if (target < 0)
            return false;
        heldTarget = target;
        press (target, true, params);
        return true;
    }

    // Pulsa o suelta un destino que se puede pulsar
    void press (int target, bool isDown, const juce::Array<juce::AudioProcessorParameter*>& params)
    {
        if (isButton (target))
            buttons.press (target - buttonBase, isDown, onSound);
        else if (isFm1 (target))
            handleFm1 (target - fm1Base, isDown ? 127 : 0);
        else if (isAction (target) && isDown)
            actionPending[(size_t) (target - actionBase)].store (true);
        else if (isParam (target) && isDown && target < params.size())
            setParam (target, params[target]->getValue() < 0.5f ? 1.0f : 0.0f, params);
    }

    void handleNrpn (int c, int v, size_t ch, const juce::Array<juce::AudioProcessorParameter*>& params)
    {
        const auto number = nrpnSel[ch];
        if (auto target = learning.load(); target >= 0)
            if (const auto t = target; learning.compare_exchange_strong (target, -1))
                learnAssign ({ 0, Kind::nrpn, number, t });
        const auto t = nrpnTarget (number);
        if (c == 6) // MSB: espera a su LSB (este bloque) o al final del bloque
        {
            nrpnMsb[ch] = v;
            pendingNrpnTarget[ch] = t;
            pendingNrpnValue[ch] = v;
        }
        else if (c == 38)
        {
            nrpnSeenLsb[ch] = true;
            pendingNrpnTarget[ch] = -1;
            const auto data = (nrpnMsb[ch] << 7) | v;
            if (t >= 0)
                apply (t, (float) data / 16383.0f, data >> 7, params, true);
        }
        else if (isParam (t) && t < params.size()) // 96 / 97: un paso desde el valor actual del parámetro
        {
            // Paso: el de un parámetro discreto (hasta 128 valores); si no, 1/127 (un paso de 7 bits: con 1/16383 un
            // encoder necesitaría 16383 clics para recorrer el rango)
            auto* prm = params[t];
            const auto steps = prm->getNumSteps();
            const auto step = steps > 1 && steps <= 128 ? 1.0f / (float) (steps - 1) : 1.0f / 127.0f;
            prm->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, prm->getValue() + (c == 96 ? step : -step)));
        }
    }

    void setParam (int index, float v01, const juce::Array<juce::AudioProcessorParameter*>& params)
    {
        if (index >= 0 && index < params.size())
            params[index]->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v01));
    }

    // Aplica a un destino: v01 al parámetro; raw7 (0-127) a acciones (flanco en 64) y mandos del FM-1. Ruedas: mod = raw7;
    // pitch = v01 en 14 bits si la fuente es de 14 bits (fine), y si es de 7 bits, con el 64 en el centro exacto (8192:
    // 0-63 -> 0-8064 en pasos de 128, 64-127 -> 8192-16383), como hacen los controladores que mandan el bend en 7 bits
    void apply (int index, float v01, int raw7, const juce::Array<juce::AudioProcessorParameter*>& params, bool fine = false)
    {
        if (isWheel (index))
        {
            const auto k = (size_t) (index - wheelBase);
            wheelOut[k] = k == (size_t) wheelMod ? raw7
                        : fine ? juce::jlimit (0, 16383, juce::roundToInt (v01 * 16383.0f))
                        : raw7 < 64 ? raw7 * 128 : 8192 + (raw7 - 64) * 8191 / 63;
            wheelChannel[k] = msgChannel;
        }
        else if (isFm1 (index))
            handleFm1 (index - fm1Base, raw7);
        else if (isPanel (index))
            handlePanel (index - panelBase, raw7);
        else if (isButton (index)) // un pad o pedal que manda CC: pulsa al llegar a 64 y suelta por debajo
        {
            auto& wasDown = isButtonDown[(size_t) (index - buttonBase)];
            const auto isDown = raw7 >= 64;
            if (isDown != wasDown)
                press (index, isDown, params);
            wasDown = isDown;
        }
        else if (isAction (index)) // botón de acción: se dispara al cruzar 64 hacia arriba
        {
            const auto k = (size_t) (index - actionBase);
            if (raw7 >= 64 && actionLast[k] < 64)
                actionPending[k].store (true);
            actionLast[k] = raw7;
        }
        else
            setParam (index, v01, params);
    }

    std::vector<bool> isSwitch; // por índice de parámetro (solo se escribe al crear el procesador)
    std::array<std::atomic<juce::uint64>, maxSlots> slots {};
    std::atomic<int> highWater { 0 }; // ranuras usadas alguna vez: se recorre hasta aquí

    // Solo hilo de audio
    std::array<int, 128> heldNoteTarget; // destino que pulsó cada nota; -1 ninguno
    std::array<bool, (size_t) LearnButtons::capacity> isButtonDown {}; // último estado por CC
    std::array<std::array<int, 32>, 16> msbValue {};
    std::array<int, 32> pendingPair {}, pendingPairValue {};   // MSB de par a la espera de su LSB (destino, valor 14 bits)
    std::array<int, 16> nrpnSel {}, nrpnMsb {}, pendingNrpnTarget {}, pendingNrpnValue {};
    std::array<bool, 16> rpnSel {}, nrpnSeenLsb {};
    int pairPending = -1, pairScope = 0, pairTarget = -1, pairChannel = -1, pairBlocks = 0;
};
