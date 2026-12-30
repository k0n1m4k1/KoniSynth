// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

//==============================================================================
// UI: tooltip de un parámetro = ayuda (paramHelp) + valor por defecto. Regla del proyecto: todo parámetro con control
// en la UI tiene ayuda; en Debug, un parámetro sin entrada en paramHelp dispara un jassert.
static juce::String paramTooltip (APVTS& s, const juce::String& id)
{
    auto* p = s.getParameter (id);
    const auto help = paramHelp (id);
    jassert (help.isNotEmpty()); // añadir la entrada en paramHelp()
    // Sin parámetro, o con el valor por defecto ya escrito a mano en la ayuda (con matices: "(top)", "(the reference unit)"):
    // tal cual. Antes se añadía siempre y esas 304 ayudas lo mostraban dos veces
    if (p == nullptr || help.contains ("Default:"))
        return help;
    auto def = p->getText (p->getDefaultValue(), 32);
    if (const auto label = p->getLabel(); label.isNotEmpty())
        def << " " << label;
    return help + "\nDefault: " + def;
}

// UI: nombre visible del motor k (selector de motor del editor y navegador de presets). Es propio de la UI (el nombre del
// parámetro, el que ve el DAW, no cambia): fabricante y modelo, el nombre original en ruso de los aparatos soviéticos y el
// año de salida donde el motor es un aparato concreto. Años: los de los manuales (docs/engines: VL-1 1979, Polivoks 1982,
// DX7 1983, ANS 1958, Stylophone 1968, Omnichord OM-27 1981, MT-32 1987, UltraSound 1992) y, las consolas, su salida en
// Japón (Mega Drive 29-10-1988, Super Famicom 21-11-1990, N64 1996: Wikipedia); el Theremin, el año de su invención
// (1920); OPL, el de su primer chip (YM3526, 1984; cada chip lleva el suyo en oplModel); Drum Machine (varios aparatos), el
// intervalo de sus kits (drumModel, Layout.h: Mini Pops 7 1966 ... TR-707 y TR-727 1985). Sin año: KoniSynth, el nombre
// del parámetro (choices)
static juce::String engineDisplayName (int k, const juce::StringArray& choices)
{
    static const std::map<int, juce::String> shown {
        { 1, "Theremin (1920)" }, // Lev Termen, Instituto Fisicotécnico de Petrogrado, octubre de 1920 (Wikipedia)
        { 5, "Drum Machine (1966-1985)" }, // del primer kit al último (cada kit lleva su año en drumModel)
        { 2, "Casio VL-1 (1979)" },
        { 8, juce::String::fromUTF8 ("Polivoks (\xd0\x9f\xd0\xbe\xd0\xbb\xd0\xb8\xd0\xb2\xd0\xbe\xd0\xba\xd1\x81, 1982)") }, // Поливокс; la UI no lleva el nombre de la fábrica (Formanta)
        { 6, "Yamaha DX7 (1983)" },
        { 9, juce::String::fromUTF8 ("ANS (\xd0\x90\xd0\x9d\xd0\xa1, 1958)") }, // АНС
        { 3, "Dubreq Stylophone (1968)" },
        { 4, "Suzuki Omnichord (1981)" }, // el primer modelo, OM-27 (Layout.h, omniModel; cada modelo lleva el suyo)
        // Consolas de Nintendo (Famicom/NES y Game Boy); el VRC6 de los cartuchos es de Konami (lo dice su opción)
        { 7, "Nintendo 8-Bit/DPCM (1983)" }, // el primero de sus chips: el 2A03 de la Famicom (Japón, 15-07-1983; Wikipedia); Game Boy 1989
        { 10, "Sega Mega Drive (1988)" },
        { 11, "Nintendo SNES (1990)" },
        { 12, "Nintendo 64 (1996)" },
        { 14, "Roland MT-32 (1987)" },
        { 15, "Gravis UltraSound (1992)" },
        { 13, "Yamaha OPL (1984)" }, // el primero de la familia, el YM3526 (Layout.h, oplModel)
        { 16, "M-VAVE FM-1 (2026)" }, // presentado a mediados de junio de 2026 (Synth Anatomy, MATRIXSYNTH 27-06-2026)
        // Los dos primeros modelos, ambos de 1970: el prototipo Model C y las primeras unidades de serie del Model D (n.º 1001).
        // El Model D 1978 (placa D) lleva su año en su opción de mmModel, como los chips de OPL o los kits de Drum Machine
        { 17, "Moog Minimoog Model C/D (1970)" },
        // Аэлита. Las fuentes no coinciden en el año: 1980 (synts.ru) o 1983 (rw6ase.narod.ru, «posiblemente»)
        { 19, juce::String::fromUTF8 ("Aelita (\xd0\x90\xd1\x8d\xd0\xbb\xd0\xb8\xd1\x82\xd0\xb0, 1980s)") },
        // Алиса: la 1377 y la 1387 se anunciaron de 1983 en adelante (User/Alisa, investigación)
        { 20, juce::String::fromUTF8 ("Alisa (\xd0\x90\xd0\xbb\xd0\xb8\xd1\x81\xd0\xb0, 1980s)") },
        { 21, "Novation Bass Station Rack (1994)" }, // Engines/BassStation.h
        { 18, "DDSP Neural Network (2020)" } }; // año de la técnica: Engel et al., ICLR 2020
    if (const auto it = shown.find (k); it != shown.end())
        return it->second;
    return juce::isPositiveAndBelow (k, choices.size()) ? choices[k] : juce::String ("?");
}

// UI: menú contextual de un parámetro (clic derecho sobre su control): MIDI Learn, Clear MIDI, escribir el valor exacto
// y restablecer el valor por defecto. Se registra como MouseListener del control (perilla, slider, interruptor o
// selector). paramSource (opcional): el parámetro se decide al abrir el menú (LED de BPM: el reloj del motor activo)
// Submenú con las 11 teclas del teclado numérico; marcada, la que tiene el destino en ese nivel
inline juce::PopupMenu numpadKeyMenu (MidiLearn& learn, int target, MidiLearn::Level level)
{
    const auto scope = learn.scopeForLevel (level);
    const auto current = learn.showing (target, true);
    juce::PopupMenu keys;
    for (int key = 0; key < MidiLearn::numNumpadKeys; ++key)
    {
        const auto isCurrent = current.scope == scope && current.number == key;
        keys.addItem (MidiLearn::numpadText (key), true, isCurrent, [&learn, target, scope, key]
        {
            if (! learn.assign ({ scope, MidiLearn::Kind::numpad, key, target }))
                learn.learnFull.store (true);
        });
    }
    return keys;
}

// Asignar y quitar una tecla del teclado numérico, para lo que se pulsa. La tecla deja de hacer lo que hiciera en ese
// nivel
inline void addNumpadItems (juce::PopupMenu& menu, MidiLearn& learn, int target, const juce::String& suffix)
{
    juce::PopupMenu levels;
    levels.addSubMenu ("This preset (saved with it)", numpadKeyMenu (learn, target, MidiLearn::levelPreset));
    levels.addSubMenu ("This engine", numpadKeyMenu (learn, target, MidiLearn::levelEngine));
    levels.addSubMenu ("All engines (global)", numpadKeyMenu (learn, target, MidiLearn::levelGlobal));
    menu.addSubMenu ("Numpad key" + suffix, levels);
    const auto e = learn.showing (target, true);
    if (e.scope < 0)
    {
        menu.addItem ("Clear numpad key" + suffix, false, false, [] {});
        return;
    }
    const auto details = MidiLearn::numpadText (e.number) + ", " + MidiLearn::levelName (MidiLearn::levelOf (e.scope));
    menu.addItem ("Clear numpad key" + suffix + " (" + details + ")", [&learn, e] { learn.remove (e); });
}

// Entradas de MIDI learn de un destino (parámetro, acción o mando del FM-1), las mismas en todos los menús: MIDI Learn con
// el nivel de la asignación (este preset, este motor o todos; al tocar manda la del preset, luego la del motor, luego la
// global) y Clear MIDI de la que manda ahora. Si se puede pulsar, también las del teclado numérico. what: qué mando, si
// el menú tiene varios ("Pitch (X)")
inline void addMidiLearnItems (juce::PopupMenu& menu, MidiLearn& learn, int target, const juce::String& what = {})
{
    const auto suffix = what.isNotEmpty() ? " " + what : juce::String();
    juce::PopupMenu levels;
    levels.addItem ("This preset (saved with it)", [&learn, target] { learn.startLearn (target, MidiLearn::levelPreset); });
    levels.addItem ("This engine", [&learn, target] { learn.startLearn (target, MidiLearn::levelEngine); });
    levels.addItem ("All engines (global)", [&learn, target] { learn.startLearn (target, MidiLearn::levelGlobal); });
    menu.addSubMenu ("MIDI Learn" + suffix, levels);
    const auto e = learn.showing (target);
    if (e.scope >= 0)
        menu.addItem ("Clear MIDI" + suffix + " (" + MidiLearn::sourceText (e) + ", " + MidiLearn::levelName (MidiLearn::levelOf (e.scope)) + ")",
                      [&learn, e] { learn.remove (e); });
    else if (const auto f = learn.factoryShowing (target); f.target >= 0) // de fábrica: no se borra, se sustituye con Learn
        menu.addItem ("MIDI" + suffix + ": Mod wheel (default; MIDI Learn replaces it)", false, false, [] {});
    else
        menu.addItem ("Clear MIDI" + suffix, false, false, [] {});
    if (learn.acceptsKeys (target))
        addNumpadItems (menu, learn, target, suffix);
}

// Botón de acción con MIDI learn (PANIC, REC, STOP, PLAY): clic derecho = MIDI Learn / Clear MIDI, con las mismas
// palabras que el menú de los parámetros; mientras espera un CC, marco ámbar (lo repinta quien observa 'learning')
template <typename ButtonType>
struct MidiActionButton : ButtonType
{
    using ButtonType::ButtonType;
    MidiLearn* learn = nullptr;
    int action = -1; // MidiLearn::Action; -1 = sin MIDI learn

    bool isLearning() const { return learn != nullptr && action >= 0 && learn->learning.load() == MidiLearn::actionBase + action; }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! e.mods.isPopupMenu() || learn == nullptr || action < 0)
            return ButtonType::mouseDown (e);
        juce::PopupMenu m;
        addMidiLearnItems (m, *learn, MidiLearn::actionBase + action);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this));
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (! e.mods.isPopupMenu() || learn == nullptr || action < 0)
            ButtonType::mouseUp (e);
    }

    void paintOverChildren (juce::Graphics& g) override
    {
        if (isLearning())
        {
            g.setColour (Skin::c (0xffffb000));
            g.drawRoundedRectangle (this->getLocalBounds().toFloat().reduced (1.0f), 0.0f, 2.0f);
        }
    }
};

// Propiedad con el ID del parámetro que ParamMenu pone en su mando: collectParamIds encuentra así los parámetros de un bloque
// o de un diálogo recorriendo sus componentes
inline const juce::Identifier paramIdTag { "koniParamId" };

struct ParamMenu : juce::MouseListener
{
    ParamMenu (APVTS& s, const juce::String& id, juce::Component& target)
        : param (s.getParameter (id)),
          koni (dynamic_cast<KoniSynthProcessor&> (s.processor)),
          learn (koni.midiLearn),
          component (&target)
    {
        target.addMouseListener (this, true);
        target.getProperties().set (paramIdTag, id);
    }

    ~ParamMenu() override
    {
        if (auto* c = component.getComponent())
            c->removeMouseListener (this);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (paramSource)
            param = paramSource();
        if (! e.mods.isPopupMenu() || param == nullptr)
            return;

        juce::PopupMenu menu;
        addMidiLearnItems (menu, learn, param->getParameterIndex()); // (elementos con acción: el resultado llega como -1)
        menu.addSeparator();
        // Valor exacto según el tipo: con etiquetas (selector, LFO Shape, MIDI Ch "Omni"...) = submenú con cada opción;
        // numérico = campo con número, unidad y rango; interruptor = nada (un clic ya lo cambia)
        const auto steps = discreteSteps (*param);
        if (steps.size() > 0)
        {
            juce::PopupMenu values;
            const auto now = param->getValue();
            for (int i = 0; i < steps.size(); ++i)
            {
                const auto v = (float) i / (float) (steps.size() - 1);
                values.addItem (100 + i, steps[i], true, std::abs (v - now) < 0.5f / (float) (steps.size() - 1));
            }
            menu.addSubMenu ("Set value", values);
        }
        else if (dynamic_cast<juce::AudioParameterBool*> (param) == nullptr)
            menu.addItem (4, "Set value...");
        menu.addItem (3, "Reset to default (" + param->getText (param->getDefaultValue(), 32) + ")");
        // Modulaciones de la matriz que mueven este mando (UI/MatrixUi.h): quitar una o todas
        const auto destination = MatrixUi::destinationOf (param->getParameterID());
        const auto modSlots = destination > 0 ? MatrixUi::slotsFor (koni.apvts, destination) : std::vector<int>();
        if (! modSlots.empty())
        {
            menu.addSeparator();
            for (const auto slot : modSlots)
            {
                const auto src = (int) MatrixUi::slotValue (koni.apvts, "mtxSrc", slot);
                const auto amt = MatrixUi::slotValue (koni.apvts, "mtxAmt", slot);
                menu.addItem (300 + slot, "Remove modulation: " + ModMatrix::sourceNames()[src] + " ("
                                              + (amt > 0.0f ? "+" : "") + juce::String (juce::roundToInt (amt * 100.0f)) + " %)");
            }
            if (modSlots.size() > 1)
                menu.addItem (320, "Remove all modulation");
        }
        // Macros de interpretación (Params/PerfMacros.h): asignar este parámetro a una (las macros no se asignan entre sí)
        const auto id = param->getParameterID();
        if (! PerfMacros::isMacroParam (id))
        {
            const auto current = koni.perfMacros.macroOf (id);
            juce::PopupMenu assign;
            for (int m = 0; m < PerfMacros::numMacros; ++m)
                assign.addItem (200 + m, juce::String (m + 1) + "  " + koni.perfMacros.name (m), true, m == current);
            menu.addSeparator();
            menu.addSubMenu ("Assign to macro", assign);
            if (current >= 0)
                menu.addItem (210, "Remove from " + koni.perfMacros.name (current));
        }
        // Junto al mando o, con atMouse, en el punto del clic (mandos grandes con la serigrafía dentro: Polivoks)
        auto options = juce::PopupMenu::Options().withTargetComponent (component.getComponent());
        if (atMouse)
            options = juce::PopupMenu::Options().withTargetScreenArea (juce::Rectangle<int> (e.getScreenX(), e.getScreenY(), 1, 1));
        menu.showMenuAsync (options,
            [this, p = param, safe = component, modSlots] (int result)
            {
                if (safe == nullptr)
                    return;
                if (result >= 300 && result < 300 + ModMatrix::numSlots)
                    MatrixUi::removeSlot (koni.apvts, result - 300);
                else if (result == 320)
                    for (const auto slot : modSlots) MatrixUi::removeSlot (koni.apvts, slot);
                else if (result >= 200 && result < 200 + PerfMacros::numMacros)
                    koni.perfMacros.assign (result - 200, p->getParameterID());
                else if (result == 210)
                    koni.perfMacros.remove (p->getParameterID());
                else if (result >= 100)
                {
                    const auto n = p->getNumSteps();
                    p->beginChangeGesture();
                    p->setValueNotifyingHost ((float) (result - 100) / (float) juce::jmax (1, n - 1));
                    p->endChangeGesture();
                }
                else if (result == 4)
                    askValue (*p, *safe);
                else if (result == 3)
                {
                    p->beginChangeGesture();
                    p->setValueNotifyingHost (p->getDefaultValue());
                    p->endChangeGesture();
                }
            });
    }

    // Número del texto mostrado y su unidad: "2.50 kHz" -> ("2.50", "kHz"); "50 %" -> ("50", "%"); con prefijo de
    // escala ("x1.00", "I 0.00") -> ("1.00", ""). Etiquetas y notas ("Full", "Off (sustain)", "C4", "A"): número vacío
    static std::pair<juce::String, juce::String> splitUnit (const juce::String& text)
    {
        const auto t = text.trim();
        const auto isNum = [] (juce::juce_wchar c) { return juce::CharacterFunctions::isDigit (c) || c == '-' || c == '+' || c == '.'; };
        int i = 0;
        while (i < t.length() && ! isNum (t[i]))
            ++i;
        const auto prefix = t.substring (0, i);
        if (i == t.length() || (prefix.isNotEmpty() && prefix != "x" && ! prefix.endsWithChar (' ')))
            return {};
        int j = i;
        while (j < t.length() && isNum (t[j]))
            ++j;
        return { t.substring (i, j), t.substring (j).trim() };
    }

    // Pasos de un parámetro discreto que se eligen mejor en una lista: con etiquetas (selector, "Sine"/"Free", "Omni"/"1"..)
    // hasta 64 pasos; numéricos (Duty 12.5..75 %) hasta 16. Vacío = campo numérico (continuo o entero largo) o interruptor
    static juce::StringArray discreteSteps (juce::RangedAudioParameter& p)
    {
        if (dynamic_cast<juce::AudioParameterBool*> (&p) != nullptr)
            return {};
        const auto n = p.getNumSteps();
        if (n < 2 || n > 64)
            return {};
        juce::StringArray texts;
        bool labelled = dynamic_cast<juce::AudioParameterChoice*> (&p) != nullptr;
        for (int i = 0; i < n; ++i)
        {
            texts.add (p.getText ((float) i / (float) (n - 1), 64));
            labelled = labelled || splitUnit (texts[i]).first.isEmpty(); // empieza por letra: es una etiqueta
        }
        return labelled || n <= 16 ? texts : juce::StringArray();
    }

    // Campo de valor: solo el número (la unidad va fuera del campo) y el rango a la vista. Valor actual sin número
    // ("Full", "Off (sustain)", "C4"): el campo trae ese texto y la unidad sale del extremo numérico del rango. Lo escrito
    // con unidad o letras ("2 kHz", "C#3") va tal cual al parser del parámetro; sin número no cambia nada, salvo en
    // parámetros de etiquetas (vocal "E"). Fuera de rango: se ajusta al límite
    void askValue (juce::RangedAudioParameter& p, juce::Component& anchor)
    {
        const auto current = p.getCurrentValueAsText();
        auto [number, unit] = splitUnit (current);
        const auto labelled = number.isEmpty();
        if (labelled)
            unit = splitUnit (p.getText (1.0f, 32)).second.isNotEmpty() ? splitUnit (p.getText (1.0f, 32)).second
                                                                        : splitUnit (p.getText (0.0f, 32)).second;
        const auto range = p.getText (0.0f, 32) + "  to  " + p.getText (1.0f, 32);
        overlay = Overlay::create (anchor, p.getName (64), "Range: " + range, labelled ? current : number, "Set", "Cancel",
            [this, pp = &p, u = unit, labelled] (bool ok, const juce::String& text, int)
            {
                const auto t = text.trim();
                const auto hasDigits = t.containsAnyOf ("0123456789");
                if (ok && t.isNotEmpty() && (hasDigits || labelled))
                {
                    const auto hasUnit = t.containsAnyOf ("%abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ#");
                    const auto full = hasUnit || u.isEmpty() ? t : t + " " + u;
                    pp->beginChangeGesture();
                    pp->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, pp->getValueForText (full)));
                    pp->endChangeGesture();
                }
                juce::MessageManager::callAsync ([safe = juce::WeakReference<ParamMenu> (this)] { if (auto* m = safe.get()) m->overlay.reset(); });
            });
        if (overlay != nullptr)
            overlay->setValueField (labelled ? juce::String() : unit); // campo corto y alto con la unidad al lado
    }

    juce::RangedAudioParameter* param;
    KoniSynthProcessor& koni;
    MidiLearn& learn;
    juce::Component::SafePointer<juce::Component> component;
    std::function<juce::RangedAudioParameter*()> paramSource;
    bool atMouse = false; // el menú sale en el punto del clic, no bajo el componente
    std::unique_ptr<Overlay> overlay;
    JUCE_DECLARE_WEAK_REFERENCEABLE (ParamMenu)
};

// Iconos de forma de onda para las elecciones de onda (desplegables, perillas por pasos y teclas): un ciclo dibujado por
// nombre de opción. Las formas del Synth salen de oscillator() (Dsp/OscillatorCore.h, sin BLEP, PW 50 %) con sus mezclas
// medidas; las de OPL siguen las 8 formas del YMF262; S&H, Random y Noise usan valores fijos (el icono no cambia).
// Sin icono (texto como hasta ahora): opciones que no son una forma (Wavetable, Sample, Strings, Organ...) y las de ancho
// no documentado (Pulse 1 / Pulse 2 del Polivoks)
namespace WaveGlyph
{
    static constexpr const char* superSawName = "Super Saw (JP-8000)"; // opción de wave, osc2Wave y osc3Wave (Layout.h)

    // Valor en t ∈ [0, 1) de la forma de 'name'; false si no tiene icono
    static bool sample (juce::String name, double t, double& v)
    {
        constexpr double twoPi = juce::MathConstants<double>::twoPi;
        static constexpr double steps[] = { 0.55, -0.35, 0.9, -0.8, 0.15, 0.7, -0.6, -0.1 }; // S&H y Random
        static constexpr double noise[] = { 0.2, -0.7, 0.9, -0.1, 0.5, -0.9, 0.3, 0.8, -0.4, 0.1, -0.6, 0.7, -0.2, 0.95, -0.8, 0.4,
                                            -0.3, 0.6, -0.95, 0.15, 0.85, -0.5, 0.05, -0.75 };
        name = name.trim();
        if (name.length() > 2 && juce::CharacterFunctions::isDigit (name[0]) && name[1] == ' ') // OPL: "3 Quarter sine"
            name = name.substring (2);
        name = name.upToFirstOccurrenceOf (" (OPL3)", false, false);
        static const std::pair<const char*, int> synth[] = { { "Sine", sine }, { "Triangle", triangle }, { "Saw", saw }, { "Saw Up", saw },
            { "Square", square }, { "Tri-Saw (Minimoog)", triSaw }, { "Saw+Pulse (Prophet 5)", sawPulse }, { "Saw+Tri (Prophet 5)", sawTri },
            { "Tri+Pulse (Prophet 5)", triPulse }, { "Saw+Tri+Pulse (Prophet 5)", sawTriPulse }, { "Saw+Pulse 1:1 (Juno-106)", sawPulseJuno },
            { superSawName, saw } }; // su trazo es propio (path); aquí solo cuenta que tiene icono
        for (const auto& [text, wave] : synth)
            if (name == text) { v = oscillator (wave, t, 0.0, 0.5f, false); return true; }
        const auto s = std::sin (twoPi * t);
        if (name == "Saw Down")      v = 1.0 - 2.0 * t;
        else if (name == "Pulse 25 %") v = t < 0.25 ? 1.0 : -1.0;
        else if (name == "S&H")      v = steps[(int) (t * 8.0) % 8];
        else if (name == "Random")
        {
            const auto x = t * 8.0, f = x - std::floor (x);
            const auto a = steps[(int) x % 8], b = steps[((int) x + 1) % 8];
            v = a + (b - a) * 0.5 * (1.0 - std::cos (juce::MathConstants<double>::pi * f));
        }
        else if (name == "Noise")    v = noise[(int) (t * 24.0) % 24];
        else if (name == "Half sine") v = juce::jmax (0.0, s);
        else if (name == "Abs sine")  v = std::abs (s);
        else if (name == "Quarter sine") v = std::fmod (t, 0.5) < 0.25 ? std::abs (s) : 0.0;
        else if (name == "Alternating")  v = t < 0.5 ? std::sin (2.0 * twoPi * t) : 0.0;
        else if (name == "Camel")        v = t < 0.5 ? std::abs (std::sin (2.0 * twoPi * t)) : 0.0;
        else if (name == "Log saw")      v = t < 0.5 ? std::exp (-10.0 * t) : -std::exp (-10.0 * (1.0 - t));
        else return false;
        return true;
    }

    static bool has (const juce::String& name) { double v; return sample (name, 0.0, v); }

    // Trazo de un ciclo dentro de 'area' (amplitud normalizada al pico); vacío si no tiene icono
    static juce::Path path (const juce::String& name, juce::Rectangle<float> area)
    {
        // Super Saw: tres sierras solapadas, desplazadas 5/26 del ancho (siete no se distinguen en un icono de 26 px, y un
        // ciclo de su suma se confunde con Saw Up)
        if (name.trim() == superSawName)
        {
            juce::Path p;
            for (int i = 0; i < 3; ++i)
            {
                const auto x = area.getX() + area.getWidth() * 5.0f * (float) i / 26.0f, right = x + area.getWidth() * 16.0f / 26.0f;
                p.startNewSubPath (x, area.getBottom());
                p.lineTo (right, area.getY());
                p.lineTo (right, area.getBottom());
            }
            return p;
        }
        constexpr int n = 96; // saltos inclinados 1/96 del ancho: < 0,3 px en un icono de 26 px
        double v[n + 1], peak = 1.0e-9;
        for (int i = 0; i <= n; ++i)
        {
            if (! sample (name, juce::jmin ((double) i / n, 0.99999), v[i]))
                return {};
            peak = juce::jmax (peak, std::abs (v[i]));
        }
        juce::Path p;
        for (int i = 0; i <= n; ++i)
        {
            const juce::Point<float> pt { area.getX() + area.getWidth() * (float) i / n, area.getCentreY() - area.getHeight() * 0.5f * (float) (v[i] / peak) };
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        return p;
    }

    static void draw (juce::Graphics& g, const juce::String& name, juce::Rectangle<float> area, juce::Colour colour, float thickness = 1.5f)
    {
        g.setColour (colour);
        g.strokePath (path (name, area), juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Elección de forma de onda: nombre con Wave, Shape o Source y al menos 2 opciones con icono (las demás elecciones
    // con "Noise" u otra opción suelta no cuentan)
    static bool isWaveChoice (const juce::RangedAudioParameter* p)
    {
        const auto* choice = dynamic_cast<const juce::AudioParameterChoice*> (p);
        if (choice == nullptr || ! (choice->name.contains ("Wave") || choice->name.contains ("Shape") || choice->name.contains ("Source")))
            return false;
        int withGlyph = 0;
        for (const auto& c : choice->choices)
            withGlyph += has (c) ? 1 : 0;
        return withGlyph >= 2;
    }

    // Desplegable de forma: icono en cada opción de la lista (imagen del item) y, con la propiedad, en la caja cerrada
    // (KoniLookAndFeel::drawComboBox)
    static void decorate (juce::ComboBox& combo)
    {
        combo.getProperties().set ("waveGlyphs", true);
        for (juce::PopupMenu::MenuItemIterator it (*combo.getRootMenu()); it.next();)
        {
            auto& item = it.getItem();
            const auto shape = path (item.text, { 0.0f, 0.0f, 26.0f, 12.0f });
            if (shape.isEmpty())
                continue;
            auto icon = std::make_unique<juce::DrawablePath>();
            icon->setPath (shape);
            icon->setFill (juce::FillType (juce::Colours::transparentBlack));
            icon->setStrokeFill (Skin::accent());
            icon->setStrokeType (juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            item.image = std::move (icon);
        }
    }
}

// UI: control de un parámetro continuo con etiqueta: perilla o slider vertical (envolventes). Doble clic = valor por
// defecto. La etiqueta muestra el CC asignado ("Cutoff [74]") o "Learn..." mientras espera un CC.
// Parámetros de los mandos de un árbol de componentes (los marca ParamMenu), sin repetir; también los ocultos (pestañas no
// elegidas)
inline void collectParamIds (const juce::Component& c, juce::StringArray& ids)
{
    if (const auto* id = c.getProperties().getVarPointer (paramIdTag))
        ids.addIfNotAlreadyThere (id->toString());
    for (auto* child : c.getChildren())
        collectParamIds (*child, ids);
}

// Reset de un grupo (marco de un bloque, pestañas de fuente y de bloque, matriz): solo parámetros (no las propiedades del
// preset: receta de Modal, sample, wavetable...), en un solo paso de deshacer. 'engine' nunca: cambiar de motor no es
// restablecer un bloque. Con un preset cargado, cada parámetro vuelve a su valor en ese preset (la referencia del "*" y de
// la marca de los mandos, PresetManager::presetValue); sin preset, a su valor por defecto. Devuelve cuántos cambian
inline juce::StringArray resettableIds (juce::StringArray ids)
{
    ids.removeString ("engine");
    return ids;
}

inline PresetManager& presetsOf (APVTS& s) { return dynamic_cast<KoniSynthProcessor&> (s.processor).presetManager; }

// Valor normalizado al que vuelve p en el Reset de su grupo
inline float groupResetValue (APVTS& s, juce::RangedAudioParameter& p)
{
    const auto v = presetsOf (s).presetValue (p.getParameterID());
    return v.has_value() ? *v : p.getDefaultValue();
}

inline int paramsOffReference (APVTS& s, const juce::StringArray& ids)
{
    auto n = 0;
    for (const auto& id : resettableIds (ids))
        if (auto* p = s.getParameter (id); p != nullptr && std::abs (p->getValue() - groupResetValue (s, *p)) > 1.0e-6f)
            ++n;
    return n;
}

inline int resetParamsToReference (APVTS& s, const juce::StringArray& ids)
{
    auto& undo = dynamic_cast<KoniSynthProcessor&> (s.processor).undoHistory;
    auto n = 0;
    undo.beginGroup();
    for (const auto& id : resettableIds (ids))
        if (auto* p = s.getParameter (id); p != nullptr)
            if (const auto v = groupResetValue (s, *p); std::abs (p->getValue() - v) > 1.0e-6f)
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (v);
                p->endChangeGesture();
                ++n;
            }
    undo.endGroup();
    return n;
}

// Texto de la opción: "Reset <qué> to preset" con un preset cargado, "... to defaults" sin él; y cuántos cambian
inline juce::String groupResetText (APVTS& s, const juce::String& what, int off)
{
    const auto toPreset = presetsOf (s).presetValue ("engine").has_value();
    return "Reset " + what + (toPreset ? " to preset" : " to defaults") + (off > 0 ? " (" + juce::String (off) + " changed)" : juce::String());
}

// Menú de una sola opción "Reset <qué> to preset / to defaults" (atenuada si ya están todos en su valor de referencia)
inline void showResetMenu (APVTS& s, juce::Component& target, const juce::String& what, std::function<juce::StringArray()> ids)
{
    const auto list = ids();
    if (resettableIds (list).isEmpty())
        return;
    const auto off = paramsOffReference (s, list);
    juce::PopupMenu m;
    m.addItem (1, groupResetText (s, what, off), off > 0);
    // Junto al puntero (el marco de un bloque puede medir cientos de px); el componente solo fija la escala del menú
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&target).withMousePosition(),
                     [st = &s, list] (int id) { if (id == 1) resetParamsToReference (*st, list); });
}

// Interruptor de palanca de los diálogos de opciones (Section::switchToggles): placa con ON arriba y OFF abajo grabados,
// casquillo roscado con tuerca y palanca cromada cónica (bat handle) que apunta a la posición elegida, con su sombra hacia
// abajo; lámpara piloto roja junto al rótulo de arriba (rojo fijo, como los LED). Medidas en función del ancho w de la
// caja (64 px máx.). La usan los on/off de los diálogos de opciones y las teclas de dos opciones en modo palanca (Knob)
inline void drawLever (juce::Graphics& g, juce::Rectangle<float> box, bool on, bool enabled, bool highlighted,
                   const juce::String& upText, const juce::String& downText, bool pilotLamp = true)
{
    const auto r = box.reduced (2.0f);
    const auto w = r.getWidth();
    const auto c = r.getCentre();
    // Rótulos grabados
    g.setFont (juce::Font (juce::FontOptions (juce::jmax (9.0f, w * 0.17f), juce::Font::bold)).withExtraKerningFactor (0.1f));
    const auto label = [&] (const juce::String& t, float y, bool lit)
    {
        const juce::Rectangle<float> line (r.getX(), y, w, w * 0.22f);
        g.setColour (Skin::light() ? juce::Colours::white.withAlpha (0.6f) : juce::Colours::black.withAlpha (0.5f)); // grabado: luz debajo en el crema
        g.drawFittedText (t, line.translated (0.0f, 1.0f).toNearestInt(), juce::Justification::centred, 1, 0.6f);
        g.setColour (Skin::white().withAlpha (lit ? 0.95f : 0.45f));
        g.drawFittedText (t, line.toNearestInt(), juce::Justification::centred, 1, 0.6f);
    };
    label (upText, r.getY(), on);
    label (downText, r.getBottom() - w * 0.22f, ! on);
    // Lámpara piloto junto a ON (no en una palanca entre dos opciones con nombre: ninguna es "encendida")
    if (pilotLamp)
    {
        const auto lamp = juce::Rectangle<float> (w * 0.12f, w * 0.12f).withCentre ({ r.getRight() - w * 0.08f, r.getY() + w * 0.11f });
        Skin::ledBack (g, lamp, on, juce::Colour (0xffff3030), 0.35f, 2.5f);
        g.setColour (on ? juce::Colour (0xffff5a4a) : juce::Colour (0xff3a1414));
        g.fillEllipse (lamp);
    }
    // Tuerca hexagonal y casquillo
    const auto nutR = w * 0.26f;
    juce::Path nut;
    for (int k = 0; k < 6; ++k)
    {
        const auto a = juce::MathConstants<float>::pi / 6.0f + (float) k * juce::MathConstants<float>::pi / 3.0f;
        const juce::Point<float> p { c.x + nutR * std::cos (a), c.y + nutR * std::sin (a) };
        if (k == 0) nut.startNewSubPath (p); else nut.lineTo (p);
    }
    nut.closeSubPath();
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillPath (nut, juce::AffineTransform::translation (0.0f, 1.5f));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8dde2), c.x - nutR, c.y - nutR, juce::Colour (0xff6d747c), c.x + nutR, c.y + nutR, false));
    g.fillPath (nut);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.strokePath (nut, juce::PathStrokeType (0.8f));
    const auto bushing = juce::Rectangle<float> (nutR * 1.15f, nutR * 1.15f).withCentre (c);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff9aa1a8), bushing.getX(), bushing.getY(), juce::Colour (0xff3c4248), bushing.getRight(), bushing.getBottom(), false));
    g.fillEllipse (bushing);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.fillEllipse (bushing.reduced (nutR * 0.28f)); // orificio
    // Palanca: cono de la base (0,1·w) a la punta redondeada (0,17·w), hacia ON (arriba) o OFF (abajo)
    const auto dir = on ? -1.0f : 1.0f;
    const auto baseW = w * 0.10f, tipW = w * 0.17f;
    // Sin llegar al rótulo de la opción elegida: 2 px antes de sus letras (altas 0,73 del cuerpo, centradas en su línea)
    const auto toLabel = 0.5f * r.getHeight() - 0.11f * w - 0.365f * juce::jmax (9.0f, w * 0.17f);
    const auto len = juce::jmin (r.getHeight() * 0.36f, toLabel - 0.5f * tipW - 2.0f);
    const juce::Point<float> tip { c.x, c.y + dir * len };
    juce::Path lever;
    lever.startNewSubPath (c.x - baseW * 0.5f, c.y);
    lever.lineTo (tip.x - tipW * 0.5f, tip.y);
    lever.lineTo (tip.x + tipW * 0.5f, tip.y);
    lever.lineTo (c.x + baseW * 0.5f, c.y);
    lever.closeSubPath();
    lever.addEllipse (juce::Rectangle<float> (tipW, tipW).withCentre (tip));
    g.setColour (juce::Colours::black.withAlpha (0.4f)); // sombra hacia abajo
    g.fillPath (lever, juce::AffineTransform::translation (1.5f, 3.0f));
    juce::ColourGradient chrome (juce::Colour (0xff5b6168), tip.x - tipW * 0.5f, 0.0f, juce::Colour (0xff4a5056), tip.x + tipW * 0.5f, 0.0f, false);
    chrome.addColour (0.35, juce::Colour (0xfff4f6f8)); // brillo especular a la izquierda (luz arriba a la izquierda)
    chrome.addColour (0.6, juce::Colour (0xffa3aab1));
    g.setGradientFill (chrome);
    g.fillPath (lever);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.strokePath (lever, juce::PathStrokeType (0.7f));
    if (highlighted && enabled)
    {
        g.setColour (Skin::accent().withAlpha (0.5f));
        g.drawEllipse (juce::Rectangle<float> (tipW, tipW).withCentre (tip).expanded (2.0f), 1.2f);
    }
    if (! enabled)
    {
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRect (r);
    }
}

// Panel de un aparato dibujado a mano (DX7, Polivoks, Omnichord, Stylophone, Theremin, VL-1): su fondo (serigrafía, marcos,
// caja) no hace nada con un arrastre y ahí se arrastra el rack (SmoothViewport::enableInertDrag), como en el fondo de una
// sección. inertAt: false donde el propio panel atiende el clic (p. ej. la tabla de algoritmos del DX7)
struct RackSurface
{
    virtual ~RackSurface() = default;
    virtual bool inertAt (juce::Point<int>) const { return true; }
};

// Slider de las perillas: solo responde sobre el dial (círculo inscrito + 4 px) o el fader (columna de ±22 px), y sobre su
// caja de valor; el resto de la celda deja pasar el clic a la perilla (Knob), que no hace nada con él: ahí se arrastra el
// rack (SmoothViewport::enableInertDrag)
struct DialSlider : juce::Slider
{
    bool hitTest (int x, int y) override
    {
        auto r = getLocalBounds();
        const auto box = r.removeFromBottom (getTextBoxHeight());
        if (box.contains (x, y))
            return std::abs (x - box.getCentreX()) <= getTextBoxWidth() / 2;
        if (getSliderStyle() == LinearVertical)
            return std::abs (x - r.getCentreX()) <= 22;
        const auto radius = (float) juce::jmin (r.getWidth(), r.getHeight()) * 0.5f + 4.0f;
        return r.getCentre().toFloat().getDistanceFrom ({ (float) x, (float) y }) <= radius;
    }

    // Topes suaves (Ratio del Complex): al arrastrar, a menos del 1 % del recorrido (2,5 px) de uno de estos valores, el valor
    // exacto; entre dos muy juntos, como mucho el 35 % de su distancia. Con Mayús, o con la rueda y al escribir, sin topes
    std::vector<double> magnets; // en orden creciente
    double snapValue (double attempted, DragMode mode) override
    {
        if (magnets.empty() || mode != absoluteDrag || juce::ModifierKeys::currentModifiers.isShiftDown())
            return attempted;
        const auto p = valueToProportionOfLength (attempted);
        for (size_t i = 0; i < magnets.size(); ++i)
        {
            const auto m = valueToProportionOfLength (magnets[i]);
            auto reach = 0.01;
            if (i > 0)                  reach = juce::jmin (reach, 0.35 * (m - valueToProportionOfLength (magnets[i - 1])));
            if (i + 1 < magnets.size()) reach = juce::jmin (reach, 0.35 * (valueToProportionOfLength (magnets[i + 1]) - m));
            if (std::abs (p - m) <= reach)
                return magnets[i];
        }
        return attempted;
    }
};

// Componente sobre un aparato oscuro (un antecesor con la propiedad "darkSurface": Stylophone, Theremin): en el skin claro
// sus rótulos y valores se pintan con los colores del skin oscuro (blanco), no con la tinta del crema
inline bool onDarkSurface (const juce::Component& c)
{
    for (auto* p = c.getParentComponent(); p != nullptr; p = p->getParentComponent())
        if ((bool) p->getProperties().getWithDefault ("darkSurface", false))
            return true;
    return false;
}

// Un solo temporizador (10 Hz) para todos los mandos: punto de "valor distinto del preset" y etiqueta de MIDI Learn. Antes
// cada mando tenía el suyo (5-10 Hz) y en cada tic buscaba su valor en el preset y rehacía la etiqueta, también con el
// panel oculto o la ventana minimizada: con cientos de mandos vivos, miles de llamadas por segundo en el hilo de mensajes.
// Ahora el cambio de valor ya avisa al mando (onValueChange); el tic solo compara números: el sello de la referencia del
// preset (PresetManager::referenceStamp, una comprobación por tic y gestor) y la clave de MIDI Learn (versión de las
// asignaciones, destino en espera y motor, del que depende qué asignación se ve). Solo si cambian se rehace el trabajo.
// Lo comparten los mandos de todas las instancias mientras viva alguno (SharedResourcePointer)
struct ParamMarkHub : private juce::Timer
{
    struct Client
    {
        virtual ~Client() = default;
        virtual void markTick (juce::uint64 tick) = 0;
    };

    // Miembro de cada cliente, declarado el último: se da de alta al construirse y de baja antes que el resto del cliente
    struct Registration
    {
        explicit Registration (Client& c) : client (c) { hub->add (&client); }
        ~Registration() { hub->remove (&client); }
        juce::SharedResourcePointer<ParamMarkHub> hub;
        Client& client;
    };

    static juce::int64 learnKey (const MidiLearn& l)
    {
        return ((juce::int64) l.version.load() << 32) ^ ((juce::int64) (l.learning.load() + 2) << 8) ^ (juce::int64) l.currentEngine();
    }

    ~ParamMarkHub() override { stopTimer(); }

private:
    void add (Client* c)
    {
        clients.push_back (c);
        if (! isTimerRunning())
            startTimerHz (10);
    }
    void remove (Client* c)
    {
        if (const auto it = std::find (clients.begin(), clients.end(), c); it != clients.end())
        {
            // Baja durante el recorrido (un mando que destruye a otro): el cursor sigue en el siguiente
            if ((int) (it - clients.begin()) <= cursor)
                --cursor;
            clients.erase (it);
        }
        if (clients.empty())
            stopTimer();
    }
    void timerCallback() override
    {
        ++tick;
        for (cursor = 0; cursor < (int) clients.size(); ++cursor)
            clients[(size_t) cursor]->markTick (tick);
        cursor = -1;
    }

    std::vector<Client*> clients;
    juce::uint64 tick = 0;
    int cursor = -1;
};

struct Knob : juce::Component, public juce::DragAndDropTarget, private ParamMarkHub::Client
{
    enum class Style { rotary, vertical };

    Knob (APVTS& s, const juce::String& id, const juce::String& text, Style st = Style::rotary)
        : apvts (s),
          style (st),
          attachment (s, id, slider),
          menu (s, id, slider),
          name (text),
          learn (dynamic_cast<KoniSynthProcessor&> (s.processor).midiLearn),
          presets (dynamic_cast<KoniSynthProcessor&> (s.processor).presetManager),
          paramIndex (s.getParameter (id)->getParameterIndex()),
          paramId (id)
    {
        auto* p = s.getParameter (id);
        paramPtr = p;
        // Perilla: arrastre vertical (arriba = más) con el valor en una burbuja legible mientras se arrastra
        slider.setSliderStyle (style == Style::rotary ? juce::Slider::RotaryVerticalDrag : juce::Slider::LinearVertical);
        slider.setViewportIgnoreDragFlag (true); // arrastrar un mando no desplaza el panel
        slider.onDragStart = [this] { showBubble (true); };
        slider.onValueChange = [this] { if (bubble.isShowing()) showBubble (true); fitValueBox(); updatePresetMark(); };
        slider.onDragEnd = [this] { showBubble (false); };
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, true, style == Style::rotary ? 70 : 56, 18);
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        const auto tip = paramTooltip (s, id);
        slider.setTooltip (tip);
        label.setTooltip (tip);
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setMinimumHorizontalScale (0.7f);
        addAndMakeVisible (label);

        // Elecciones sin valor numérico (AudioParameterChoice, o Bool): 2 opciones = tecla de dos posiciones con LED, o palanca
        // con el nombre de cada opción si no son Off / On (Hold / Smooth, Poly / Mono...); de 3 a 16 = conmutador rotatorio por
        // pasos, con una marca por posición y 28 px de arrastre por paso (antes 250 px el recorrido entero: con 3 opciones,
        // 83 px por paso y sin sensación de posición). Los enteros de 3 a 16 valores (Algorithm, Feedback, Octave...) también
        // van por pasos: son opciones, no un valor continuo. Más de 16, perilla continua
        const auto* choice = dynamic_cast<juce::AudioParameterChoice*> (p);
        options = choice != nullptr ? choice->choices.size() : dynamic_cast<juce::AudioParameterBool*> (p) != nullptr ? 2 : 0;
        int steps = options;
        if (const auto* integer = dynamic_cast<juce::AudioParameterInt*> (p))
            steps = integer->getRange().getLength() + 1;
        if (WaveGlyph::isWaveChoice (p)) // la caja de valor muestra el icono de la forma en vez del nombre
        {
            slider.getProperties().set ("waveGlyphs", true);
            keyValue.getProperties().set ("waveGlyphs", true);
        }
        if (style == Style::rotary && options == 2)
        {
            key.setClickingTogglesState (true);
            key.setTooltip (tip);
            key.setViewportIgnoreDragFlag (true);
            keyAttachment = std::make_unique<APVTS::ButtonAttachment> (s, id, key);
            keyMenu = std::make_unique<ParamMenu> (s, id, key);
            key.onStateChange = [this] { updateKeyText(); updatePresetMark(); };
            keyValue.getProperties().set ("valueBox", true); // KoniLookAndFeel::drawLabel: caja hundida
            keyValue.setJustificationType (juce::Justification::centred);
            updateKeyText();
            addAndMakeVisible (key);
            addAndMakeVisible (keyValue);
            addChildComponent (slider); // sigue conectado (attachment, anillo de la matriz) pero no se ve
            if (p->getText (0.0f, 40) != "Off" || p->getText (1.0f, 40) != "On")
            {
                asLever();
                key.pilotLamp = false;
            }
            return; // etiqueta de MIDI Learn y punto de preset: ParamMarkHub (markTick)
        }
        if (style == Style::rotary && steps >= 3 && steps <= 16)
        {
            slider.getProperties().set ("detents", steps); // KoniLookAndFeel::drawRotarySlider dibuja las marcas
            slider.setMouseDragSensitivity (28 * (steps - 1));
        }
        addAndMakeVisible (slider);
        lampHit.setTooltip ("Modulation sources moving this knob (pilot lamps, glowing with their signal). Click: their "
                            "attenuators. Right-click the knob: remove a modulation.");
        lampHit.setMouseCursor (juce::MouseCursor::PointingHandCursor);
        lampHit.onClick = [this] { openAttenuators(); };
        addChildComponent (lampHit);
    }

    // Tic común (ParamMarkHub, 10 Hz). El cambio de valor ya llega por onValueChange / onStateChange; aquí solo lo que cambia
    // sin que cambie el valor: la asignación de MIDI Learn (también desde el hilo de audio), el preset de referencia y el
    // parpadeo del punto. Sin cambios, dos comparaciones de enteros
    void markTick (juce::uint64 tick) override
    {
        if (const auto lk = ParamMarkHub::learnKey (learn); lk != shownLearnKey)
        {
            shownLearnKey = lk;
            juce::String text = name;
            if (learn.learning.load() == paramIndex)
                text = "Learn...";
            else if (const auto src = learn.describeShort (paramIndex); src.isNotEmpty())
                text << " [" << src << "]";
            if (label.getText() != text)
                label.setText (text, juce::dontSendNotification);
        }
        if (const auto stamp = presets.referenceStamp (tick); stamp != shownStamp)
        {
            shownStamp = stamp;
            updatePresetMark(); // otro preset cargado sin que cambie este valor
        }
        if (presetModified && blinkOn() != dotShown) // parpadeo del punto
            repaint (presetDotArea().getSmallestIntegerContainer().expanded (2));
    }

    // Parpadeo del punto de valor modificado: 0,4 s encendido y 0,4 s apagado, con el reloj del sistema (todos los puntos a la
    // vez). El tic común es de 10 Hz: el cambio llega con 0-100 ms de retraso
    static bool blinkOn() { return (juce::Time::getMillisecondCounter() / 400u) % 2u == 0u; }

    juce::Rectangle<float> presetDotArea() const
    {
        const auto lb = label.getBounds().toFloat();
        const auto tw = juce::jmin (lb.getWidth() - 8.0f, (float) juce::GlyphArrangement::getStringWidth (getLookAndFeel().getLabelFont (const_cast<juce::Label&> (label)), label.getText()));
        const auto x = juce::jmax (lb.getX() + 3.0f, lb.getCentreX() - tw * 0.5f - 6.0f);
        return juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ x, lb.getCentreY() });
    }

    // Valor distinto del preset cargado (la referencia del "*" de la barra de presets): punto del acento junto a la etiqueta
    // y, en perillas continuas y faders, una marca en la posición del valor del preset (propiedad "presetPos" del Slider,
    // que dibuja KoniLookAndFeel). Sin preset cargado, nada. Tolerancia 1e-4 en escala 0..1, como isDirty
    void updatePresetMark()
    {
        const auto ref = presets.presetValue (paramId);
        const auto modified = ref.has_value() && std::abs (paramPtr->getValue() - *ref) > 1.0e-4f;
        const auto pos = modified && options == 0
                       ? (float) slider.valueToProportionOfLength (paramPtr->convertFrom0to1 (*ref)) : -1.0f;
        if (modified == presetModified && std::abs (pos - presetPos) < 1.0e-4f)
            return;
        presetModified = modified;
        presetPos = pos;
        const auto detents = (int) slider.getProperties().getWithDefault ("detents", 0);
        if (pos >= 0.0f && detents == 0) // conmutadores por pasos: solo el punto
            slider.getProperties().set ("presetPos", pos);
        else
            slider.getProperties().remove ("presetPos");
        slider.repaint();
        repaint();
    }

    // Perilla sobre un aparato oscuro (un antecesor con la propiedad "darkSurface": Stylophone...) en el skin claro: su
    // rótulo toma el color del skin oscuro (el blanco de siempre), no la tinta del crema, que no se leería. Al cambiar de
    // skin (lookAndFeelChanged) o de padre se recalcula; fuera de esos aparatos el rótulo sigue al esquema del LookAndFeel
    void parentHierarchyChanged() override { updateSurfaceInk(); }
    void lookAndFeelChanged() override { updateSurfaceInk(); }
    void updateSurfaceInk()
    {
        if (Skin::lightSkin() && onDarkSurface (*this))
        {
            const Skin::ScreenScope screenScope;
            label.setColour (juce::Label::textColourId, Skin::white());
        }
        else
            label.removeColour (juce::Label::textColourId);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        // Perilla de 64 px como mucho (más la etiqueta de 18 px y la caja de valor de ~22): en una ventana grande o una fila
        // alta no crece sin límite (antes ~110 px en Complex frente a ~25 en Osc 1 con dos filas); el bloque va centrado
        if (labelLeft && style == Style::rotary)
        {
            r = r.withSizeKeepingCentre (r.getWidth(), juce::jmin (r.getHeight(), maxDialPx + 22));
            label.setJustificationType (juce::Justification::centredRight);
            // centrado en el alto del dial (sin la caja de valor de 22 px de abajo)
            label.setBounds (r.removeFromLeft (labelLeftWidth).withTrimmedBottom (22).withSizeKeepingCentre (labelLeftWidth, 18));
        }
        else
        {
            if (style == Style::rotary)
                r = r.withSizeKeepingCentre (r.getWidth(), juce::jmin (r.getHeight(), 18 + maxDialPx + 22));
            label.setBounds (r.removeFromTop (18));
        }
        slider.setBounds (r);
        fitValueBox();
        layoutLamps();
        if (key.isVisible())
        {
            // Tecla de 56 × 34 px como mucho en el sitio del dial; debajo, la opción elegida en una caja de valor como la de
            // las perillas (misma altura de fila)
            auto valueArea = r.removeFromBottom (22);
            if (key.lever) // palanca: 2:3 de ancho a alto, hasta 52 × 78 px
            {
                const auto h = juce::jmin (r.getHeight() - 2, 78);
                key.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 6, h * 2 / 3), h));
            }
            else
                key.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 6, 56), juce::jmin (r.getHeight() - 4, 34)));
            keyValue.setBounds (valueArea.withSizeKeepingCentre (valueBoxWidth (keyValue.getText(), 70, valueArea.getWidth() - 4), 18));
        }
    }

    // Caja de valor: su ancho de siempre (70 px; 56 en los faders) o, si el texto no cabe, el que pide, hasta el ancho del
    // mando. Así una opción larga ("Stereo (OPL3)", "Kit (keys)") se lee entera si la celda tiene sitio; si no, drawLabel la
    // estrecha hasta el 60 % y, como último recurso, la corta
    static int valueBoxWidth (const juce::String& text, int base, int avail)
    {
        const auto needed = juce::roundToInt (juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (14.0f)), text)) + 12;
        return juce::jlimit (juce::jmin (base, avail), juce::jmax (base, avail), needed);
    }
    void fitValueBox()
    {
        const auto base = style == Style::rotary ? 70 : 56;
        const auto w = valueBoxWidth (slider.getTextFromValue (slider.getValue()), base, getWidth() - 2);
        if (w != slider.getTextBoxWidth())
            slider.setTextBoxStyle (juce::Slider::TextBoxBelow, true, w, 18);
    }
    static constexpr int maxDial = 64;
    int maxDialPx = maxDial; // los paneles de aparato (ThereminPanel, StylophonePanel) lo ajustan a su alto
    // Nombre a la izquierda del dial (labelLeft, con labelLeftWidth px) en vez de encima; la caja de valor sigue debajo. Para
    // los paneles con la serigrafía al lado de cada perilla (Gen X-2)
    bool labelLeft = false;
    int labelLeftWidth = 64;

    // Tecla de dos opciones como interruptor de palanca (p. ej. Position de la saturación por voz): rótulos de la placa con la
    // primera palabra de cada opción en mayúsculas ("Pre-filter" -> PRE); la opción entera sigue en la caja de debajo
    Knob& asLever()
    {
        if (options == 2 && paramPtr != nullptr)
        {
            // Sin el paréntesis ("Stereo (AV)" -> STEREO); la opción entera si es corta ("8-bit", "Gen X-2"), si no su primera
            // palabra ("Pre-filter" -> PRE, "Full keyboard" -> FULL)
            const auto word = [this] (float v)
            {
                const auto t = paramPtr->getText (v, 40).upToFirstOccurrenceOf (" (", false, false).trim();
                if (t.length() <= 7) return t.toUpperCase();
                return t.upToFirstOccurrenceOf ("-", false, false).upToFirstOccurrenceOf (" ", false, false).toUpperCase();
            };
            key.lever = true;
            key.upText = word (1.0f);
            key.downText = word (0.0f);
            resized();
        }
        return *this;
    }

    // Tecla de dos posiciones con LED, que luce en la segunda opción; la opción elegida se lee debajo (keyValue)
    struct KeySwitch : juce::TextButton
    {
        bool lever = false;              // modo palanca (Knob::asLever): drawLever con los rótulos de sus dos opciones
        bool pilotLamp = true;           // lámpara junto a la opción de arriba (no entre dos opciones con nombre)
        juce::String upText, downText;   // opción 2 arriba (encendida), opción 1 abajo

        void paintButton (juce::Graphics& g, bool over, bool down) override
        {
            // Sobre un aparato oscuro (Stylophone, Theremin), rótulos y tecla con los colores oscuros también en el skin claro
            std::optional<Skin::ScreenScope> screenScope;
            if (Skin::lightSkin() && onDarkSurface (*this))
                screenScope.emplace();
            if (lever)
                return drawLever (g, getLocalBounds().toFloat(), getToggleState(), isEnabled(), over || down, upText, downText, pilotLamp);
            const auto on = getToggleState();
            const auto travel = down ? 1.5f : 0.0f; // la tecla baja al pulsarla
            auto r = getLocalBounds().toFloat().reduced (2.0f, 1.0f).withTrimmedBottom (2.0f);
            if (over && isEnabled()) // hover: halo del acento alrededor de la tecla (sin rueda: no hay estado armado)
            {
                g.setColour (Skin::accent().withAlpha (0.25f));
                g.fillRoundedRectangle (r.expanded (1.8f), 0.0f);
            }
            // Sombra en dos pasadas (ancha y tenue, estrecha y densa): más corta con la tecla pulsada
            g.setColour (juce::Colours::black.withAlpha (0.25f));
            g.fillRoundedRectangle (r.translated (0.0f, 2.5f - travel).expanded (1.0f), 0.0f);
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.fillRoundedRectangle (r.translated (0.0f, 1.2f - travel * 0.6f), 0.0f);
            r = r.translated (0.0f, travel);
            // Material del skin (Skin::material), como las perillas: aluminio claro o topacio; si no, la de siempre
            const auto mat = Skin::material();
            const auto topaz = mat == Skin::Material::topaz, bake = mat == Skin::Material::bakelite;
            const auto light = mat == Skin::Material::aluminium || topaz;
            if (bake)
                g.setGradientFill (juce::ColourGradient (juce::Colour (over ? 0xff47453f : 0xff3a3936), 0.0f, r.getY(),
                                                         juce::Colour (0xff070707), 0.0f, r.getBottom(), false));
            else if (topaz)
                g.setGradientFill (juce::ColourGradient (juce::Colour (over ? 0xffe4a448 : 0xffd08a30), 0.0f, r.getY(),
                                                         juce::Colour (0xff3e1c04), 0.0f, r.getBottom(), false));
            else if (light)
                g.setGradientFill (juce::ColourGradient (juce::Colour (over ? 0xffeef1f4 : 0xffdde1e5), 0.0f, r.getY(),
                                                         juce::Colour (0xff7f868e), 0.0f, r.getBottom(), false));
            else
                g.setGradientFill (juce::ColourGradient (Skin::c (over ? 0xff5a616b : 0xff515861), 0.0f, r.getY(),
                                                         Skin::c (0xff23272d), 0.0f, r.getBottom(), false));
            g.fillRoundedRectangle (r, 0.0f);
            if (topaz) // brillo interior de la gema en la mitad baja (la luz sale por el lado opuesto)
            {
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffc45a).withAlpha (0.4f), r.getCentreX(), r.getBottom() - 3.0f,
                                                         juce::Colour (0xffffc45a).withAlpha (0.0f), r.getCentreX(), r.getCentreY() - 2.0f, false));
                g.fillRoundedRectangle (r, 0.0f);
            }
            g.setColour (juce::Colours::white.withAlpha (light ? 0.5f : bake ? 0.28f : 0.16f)); // canto superior iluminado
            g.drawHorizontalLine (juce::roundToInt (r.getY() + 1.0f), r.getX() + 4.0f, r.getRight() - 4.0f);
            g.setColour (juce::Colours::black.withAlpha (0.7f));
            g.drawRoundedRectangle (r, 0.0f, 1.0f);
            // LED rectangular de 16 × 4 px en el centro (rojo fijo, como los LED de los interruptores)
            const auto led = juce::Rectangle<float> (16.0f, 4.0f).withCentre (r.getCentre());
            if (on)
            {
                g.setColour (juce::Colour (0xffff3030).withAlpha (0.35f));
                g.fillRoundedRectangle (led.expanded (3.0f, 2.5f), 0.0f);
            }
            if (light) // ventana del LED hundida en el aluminio
            {
                g.setColour (juce::Colours::black.withAlpha (0.55f));
                g.fillRoundedRectangle (led.expanded (1.2f), 0.0f);
            }
            g.setColour (on ? juce::Colour (0xffff5a4a) : light ? juce::Colour (0xff3a1414) : Skin::c (0xff3a1414));
            g.fillRoundedRectangle (led, 0.0f);
        }
    };
    void updateKeyText()
    {
        const auto text = paramPtr->getText (key.getToggleState() ? 1.0f : 0.0f, 40);
        keyValue.setText (text, juce::dontSendNotification);
        keyValue.setTooltip (text); // el texto entero si la caja lo recorta
        resized(); // la caja sigue al texto (valueBoxWidth)
    }

    // Burbuja con "Nombre: valor" en 15 px sobre el mando mientras se arrastra (en la ventana de nivel superior, por encima de
    // todo; sigue la escala del editor). Colores fijos de tooltip del skin
    struct Bubble : juce::Component
    {
        juce::String text;
        void paint (juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (Skin::c (0xff101316).withAlpha (0.95f));
            g.fillRoundedRectangle (r, 0.0f);
            g.setColour (Skin::accent());
            g.drawRoundedRectangle (r, 0.0f, 1.2f);
            g.setColour (Skin::white());
            g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
            g.drawText (text, r, juce::Justification::centred, false);
        }
    };
    void showBubble (bool on)
    {
        auto* top = getTopLevelComponent();
        if (! on || top == nullptr) { bubble.setVisible (false); if (auto* p = bubble.getParentComponent()) p->removeChildComponent (&bubble); return; }
        if (bubble.getParentComponent() != top) top->addChildComponent (bubble);
        bubble.setInterceptsMouseClicks (false, false);
        bubble.text = name + ":  " + slider.getTextFromValue (slider.getValue());
        const auto w = juce::roundToInt (juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)), bubble.text)) + 24;
        const auto area = top->getLocalArea (this, slider.getBounds());
        bubble.setBounds (juce::Rectangle<int> (w, 28).withCentre ({ area.getCentreX(), area.getY() - 18 }).constrainedWithin (top->getLocalBounds()));
        bubble.setVisible (true);
        bubble.toFront (false);
        bubble.repaint();
    }
    Bubble bubble;

    float layoutWeight() const { return style == Style::rotary ? 1.0f : 0.9f; } // slider: su caja de valor ("300 ms") necesita ~50 px

    // Anillo de modulación (matriz, UI/MatrixUi.h): rango [lo, hi] y valor en vivo (normalizados; live < 0 = sin punto)
    void setRing (bool on, float lo, float hi, float live)
    {
        if (on == ringOn && std::abs (lo - ringLo) < 1.0e-3f && std::abs (hi - ringHi) < 1.0e-3f && std::abs (live - ringLive) < 1.0e-3f)
            return;
        ringOn = on; ringLo = lo; ringHi = hi; ringLive = live;
        repaint();
    }

    // Lámpara piloto de una fuente que mueve este mando: su color y su brillo (0..1, el valor de la fuente ahora)
    struct Lamp { juce::Colour colour; float glow; };
    // Un punto por voz que suena (normalizados; sustituyen al punto único de setRing) y las lámparas de sus fuentes
    void setModView (std::vector<float> dots, std::vector<Lamp> sources)
    {
        auto same = dots.size() == voiceDots.size() && sources.size() == lamps.size();
        for (size_t i = 0; same && i < dots.size(); ++i) same = std::abs (dots[i] - voiceDots[i]) < 1.0e-3f;
        for (size_t i = 0; same && i < sources.size(); ++i) same = sources[i].colour == lamps[i].colour && std::abs (sources[i].glow - lamps[i].glow) < 0.02f;
        if (same) return;
        voiceDots = std::move (dots);
        lamps = std::move (sources);
        lampHit.setVisible (! lamps.empty());
        layoutLamps();
        repaint();
    }

    // Fuentes de la matriz arrastradas desde Mod Sources ("modsrc:N"): solo los mandos que son destino
    bool isInterestedInDragSource (const SourceDetails& d) override
    {
        return d.description.toString().startsWith ("modsrc:") && MatrixUi::destinationOf (paramId) > 0;
    }
    void itemDragEnter (const SourceDetails&) override { dropHover = true; repaint(); }
    void itemDragExit (const SourceDetails&) override { dropHover = false; repaint(); }
    void itemDropped (const SourceDetails& d) override
    {
        dropHover = false;
        repaint();
        const auto src = d.description.toString().fromFirstOccurrenceOf (":", false, false).getIntValue();
        const auto r = MatrixUi::addRoute (apvts, src, MatrixUi::destinationOf (paramId));
        if (r == MatrixUi::routeExists)
            showMessage (ModMatrix::sourceNames()[src] + " already moves " + name);
        else if (r == MatrixUi::routesFull)
            showMessage ("All 8 matrix slots in use");
    }

    // Aviso breve en la burbuja (1,6 s)
    void showMessage (const juce::String& text)
    {
        showBubble (true);
        bubble.text = text;
        const auto w = juce::roundToInt (juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)), text)) + 24;
        bubble.setSize (w, bubble.getHeight());
        bubble.repaint();
        juce::Timer::callAfterDelay (1600, [safe = juce::Component::SafePointer<Knob> (this)] { if (safe != nullptr) safe->showBubble (false); });
    }

    // Abre la tira de atenuadores de las fuentes de este mando (definida tras AttenuatorStrip)
    void openAttenuators();

    // Arco ámbar por fuera del arco de valor, con la geometría de LookAndFeel_V4::drawRotarySlider tal como lo llama
    // KoniLookAndFeel (rectángulo ampliado 8 px y reducido 10: neto, 2 px por lado). Encima: un punto por voz que suena y,
    // en el hueco inferior del dial (los 90° sin recorrido), las lámparas piloto de las fuentes, que brillan con su valor
    void paintOverChildren (juce::Graphics& g) override
    {
        dotShown = presetModified && blinkOn();
        if (dotShown) // valor distinto del preset cargado: punto del acento a la izquierda del nombre, parpadeando
        {
            const auto dot = presetDotArea();
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.fillEllipse (dot.expanded (1.0f));
            g.setColour (Skin::accent());
            g.fillEllipse (dot);
        }
        if (dropHover) // una fuente arrastrada encima: se puede soltar aquí
        {
            g.setColour (Skin::accent().withAlpha (0.18f));
            g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 0.0f);
            g.setColour (Skin::accent());
            g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 0.0f, 1.2f);
        }
        if (! ringOn || style != Style::rotary)
            return;
        const auto area = slider.getBounds().withTrimmedBottom (18).toFloat().reduced (2.0f);
        const auto radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
        const auto lineW = juce::jmin (8.0f, radius * 0.5f);
        const auto ringR = radius + 1.5f;
        const auto rp = slider.getRotaryParameters();
        const auto angle = [&rp] (float v) { return rp.startAngleRadians + v * (rp.endAngleRadians - rp.startAngleRadians); };
        const auto c = area.getCentre();
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, angle (ringLo), angle (juce::jmax (ringHi, ringLo + 0.004f)), true);
        g.setColour (Skin::c (0xffffb000).withAlpha (0.85f));
        g.strokePath (arc, juce::PathStrokeType (juce::jmax (2.0f, lineW * 0.35f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const auto dot = [&] (float v)
        {
            const auto a = angle (v) - juce::MathConstants<float>::halfPi;
            g.setColour (Skin::white());
            g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ c.x + ringR * std::cos (a), c.y + ringR * std::sin (a) }));
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.drawEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ c.x + ringR * std::cos (a), c.y + ringR * std::sin (a) }), 0.6f);
        };
        if (! voiceDots.empty())
            for (const auto v : voiceDots) dot (v);
        else if (ringLive >= 0.0f)
            dot (ringLive);
        for (size_t i = 0; i < lamps.size(); ++i) // lámparas: halo según el brillo, cuerpo del color y reflejo
        {
            const auto r = lampRect ((int) i);
            const auto glow = juce::jlimit (0.0f, 1.0f, lamps[i].glow);
            g.setColour (lamps[i].colour.withAlpha (0.15f + 0.45f * glow));
            g.fillEllipse (r.expanded (1.5f + 2.5f * glow));
            g.setColour (lamps[i].colour.withMultipliedBrightness (0.45f + 0.55f * glow));
            g.fillEllipse (r);
            g.setColour (juce::Colours::white.withAlpha (0.25f + 0.5f * glow));
            g.fillEllipse (r.reduced (r.getWidth() * 0.3f).translated (-0.8f, -0.8f));
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.drawEllipse (r, 0.7f);
        }
    }

    // Lámpara i: 8 px, separadas 11, centradas en el hueco inferior del dial (0,8 del radio bajo el centro)
    juce::Rectangle<float> lampRect (int i) const
    {
        const auto area = slider.getBounds().withTrimmedBottom (18).toFloat().reduced (2.0f);
        const auto radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
        const auto n = (float) lamps.size();
        const auto x = area.getCentreX() + ((float) i - (n - 1.0f) * 0.5f) * 11.0f;
        return juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ x, area.getCentreY() + radius * 0.8f });
    }
    void layoutLamps()
    {
        if (lamps.empty()) return;
        const auto a = lampRect (0), b = lampRect ((int) lamps.size() - 1);
        lampHit.setBounds (a.getUnion (b).expanded (4.0f, 5.0f).getSmallestIntegerContainer());
        lampHit.toFront (false);
    }

    // Zona de clic de las lámparas (encima del dial): abre la tira de atenuadores
    struct LampHit : juce::Component, juce::SettableTooltipClient
    {
        std::function<void()> onClick;
        void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && contains (e.getPosition()) && onClick) onClick(); }
    };

    APVTS& apvts;
    Style style;
    DialSlider slider;
    juce::Label label;
    APVTS::SliderAttachment attachment; // declarado tras slider: orden de construcción
    ParamMenu menu;
    juce::String name;
    MidiLearn& learn;
    PresetManager& presets;
    int paramIndex;
    juce::String paramId;
    bool ringOn = false, dropHover = false;
    bool presetModified = false;  // updatePresetMark
    bool dotShown = false;        // fase del parpadeo pintada
    juce::int64 shownLearnKey = -1; // markTick: clave de MIDI Learn y sello del preset ya reflejados
    int shownStamp = -1;
    float presetPos = -1.0f;
    float ringLo = 0.0f, ringHi = 0.0f, ringLive = -1.0f;
    std::vector<float> voiceDots;
    std::vector<Lamp> lamps;
    LampHit lampHit;
    juce::RangedAudioParameter* paramPtr = nullptr;
    int options = 0;      // opciones de una elección (0 = valor numérico)
    KeySwitch key;        // solo con 2 opciones
    juce::Label keyValue; // la opción elegida, bajo la tecla
    std::unique_ptr<APVTS::ButtonAttachment> keyAttachment; // tras key: muere antes
    std::unique_ptr<ParamMenu> keyMenu;
    ParamMarkHub::Registration markRegistration { *this }; // el último: baja antes que el resto
};

// Tira de atenuadores de un mando destino: un fader vertical bipolar por cada ranura de la matriz que lo mueve (su cantidad,
// mtxAmtN, ±100 %), rotulado y teñido con el color de la fuente, y "Remove" debajo. Se rehace si cambian las ranuras (5 Hz)
// y se cierra cuando ya no queda ninguna. Se abre en un CallOutBox desde las lámparas del mando (Knob::openAttenuators)
struct AttenuatorStrip : juce::Component, private juce::Timer
{
    AttenuatorStrip (APVTS& s, int dest, const juce::String& knobName) : apvts (s), destination (dest)
    {
        title.setText (knobName + ": attenuators", juce::dontSendNotification);
        title.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        addAndMakeVisible (title);
        rebuild();
        startTimerHz (5);
    }
    ~AttenuatorStrip() override { setLookAndFeel (nullptr); } // el que le da Knob::openAttenuators no es suyo

    void resized() override
    {
        auto r = getLocalBounds().reduced (8);
        title.setBounds (r.removeFromTop (20));
        for (size_t i = 0; i < faders.size(); ++i)
        {
            auto col = r.removeFromLeft (84);
            removes[i]->setBounds (col.removeFromBottom (22).reduced (4, 0));
            faders[i]->setBounds (col);
        }
    }

private:
    juce::String signature() const
    {
        juce::String sig;
        for (const auto slot : MatrixUi::slotsFor (apvts, destination))
            sig << slot << ":" << (int) MatrixUi::slotValue (apvts, "mtxSrc", slot) << ";";
        return sig;
    }

    void rebuild()
    {
        faders.clear();
        removes.clear();
        shown = signature();
        for (const auto slot : MatrixUi::slotsFor (apvts, destination))
        {
            const auto src = (int) MatrixUi::slotValue (apvts, "mtxSrc", slot);
            auto& k = faders.emplace_back (std::make_unique<Knob> (apvts, "mtxAmt" + juce::String (slot + 1), ModMatrix::sourceNames()[src],
                                                                   Knob::Style::vertical));
            k->label.setColour (juce::Label::textColourId, MatrixUi::sourceColour (src));
            addAndMakeVisible (*k);
            auto& b = removes.emplace_back (std::make_unique<juce::TextButton> ("Remove"));
            b->setTooltip ("Remove this modulation (empties its matrix slot).");
            b->onClick = [this, slot] { MatrixUi::removeSlot (apvts, slot); timerCallback(); };
            addAndMakeVisible (*b);
        }
        setSize (16 + 84 * juce::jmax (1, (int) faders.size()), 300);
        resized();
    }

    void timerCallback() override
    {
        if (signature() == shown)
            return;
        if (MatrixUi::slotsFor (apvts, destination).empty())
        {
            if (auto* box = findParentComponentOfClass<juce::CallOutBox>())
                box->dismiss();
            return;
        }
        rebuild();
    }

    APVTS& apvts;
    const int destination;
    juce::Label title;
    juce::String shown;
    std::vector<std::unique_ptr<Knob>> faders;
    std::vector<std::unique_ptr<juce::TextButton>> removes;
};

inline void Knob::openAttenuators()
{
    const auto destination = MatrixUi::destinationOf (paramId);
    auto* top = getTopLevelComponent();
    if (destination <= 0 || top == nullptr || MatrixUi::slotsFor (apvts, destination).empty())
        return;
    // Con el LookAndFeel de este mando (el del editor: faders de consola): la ventana de nivel superior del standalone tiene
    // el de JUCE por defecto y la tira lo heredaría. setLookAndFeel no la posee: KoniLookAndFeel vive mientras el editor
    auto strip = std::make_unique<AttenuatorStrip> (apvts, destination, name);
    strip->setLookAndFeel (&getLookAndFeel());
    juce::CallOutBox::launchAsynchronously (std::move (strip), top->getLocalArea (this, lampHit.getBounds()), top);
}

// Lista de valores con nombre para un parámetro entero, en la fila de controles (Program del MT-32: "1 - Acou Piano 1"):
// etiqueta arriba como en las perillas y un desplegable de una línea. Un elemento por paso del parámetro; los textos se
// cambian con setItemTexts sin tocar la selección. Mismo menú contextual (Reset, valor, MIDI Learn) y ayuda que una perilla
struct ListControl : juce::Component, private ParamMarkHub::Client
{
    ListControl (APVTS& s, const juce::String& id, const juce::String& text, float weight)
        : name (text),
          learn (dynamic_cast<KoniSynthProcessor&> (s.processor).midiLearn),
          paramIndex (s.getParameter (id)->getParameterIndex()),
          paramId (id),
          width (weight)
    {
        auto* p = s.getParameter (id);
        const auto steps = juce::jmax (2, p->getNumSteps());
        for (int i = 0; i < steps; ++i) // los items deben existir antes del attachment
            combo.addItem (p->getText ((float) i / (float) (steps - 1), 32), i + 1);
        attachment = std::make_unique<APVTS::ComboBoxAttachment> (s, id, combo);
        menu = std::make_unique<ParamMenu> (s, id, combo);
        const auto tip = paramTooltip (s, id);
        combo.setTooltip (tip);
        label.setTooltip (tip);
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setMinimumHorizontalScale (0.7f);
        combo.setSize (200, 26); // la fuente del ComboBox sale de su alto: con 0, preferredWidth daba solo la flecha
        addAndMakeVisible (combo);
        addAndMakeVisible (label); // etiqueta de MIDI Learn: ParamMarkHub (markTick)
    }

    void setItemTexts (const juce::StringArray& texts)
    {
        // El elegido se lee antes: getSelectedId/getSelectedItemIndex dan 0/-1 en cuanto el texto visible deja de coincidir
        // con el del elemento, y changeItemText cambia el elemento pero no el texto visible (juce_ComboBox.cpp)
        const auto selectedId = combo.getSelectedId();
        for (int i = 0; i < juce::jmin (texts.size(), combo.getNumItems()); ++i)
            if (combo.getItemText (i) != texts[i])
                combo.changeItemText (i + 1, texts[i]);
        if (selectedId != 0)
            combo.setSelectedId (selectedId, juce::dontSendNotification);
        resized(); // el ancho sigue al texto más largo
        combo.resized(); // la lista de fósforo recalcula su letra con los nombres nuevos (positionComboBoxText)
        if (auto* parent = getParentComponent()) parent->resized();
    }

    void markTick (juce::uint64) override
    {
        const auto key = ParamMarkHub::learnKey (learn);
        if (key == shownLearnKey)
            return;
        shownLearnKey = key;
        juce::String text = name;
        if (learn.learning.load() == paramIndex)
            text = "Learn...";
        else if (const auto src = learn.describeShort (paramIndex); src.isNotEmpty())
            text << " [" << src << "]";
        if (label.getText() != text)
            label.setText (text, juce::dontSendNotification);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (18));
        const auto w = phosphor() ? r.getWidth() - 8 : juce::jmin (r.getWidth() - 8, preferredWidth()); // la grande llena su celda
        combo.setBounds (r.withSizeKeepingCentre (w, juce::jmin (comboHeight, r.getHeight())));
    }

    // Lista grande con aspecto de pantalla de fósforo (KoniLookAndFeel, propiedad "phosphor"): ocupa el ancho de su peso
    // (no se ensancha con el texto: el espacio de al lado es de otros) y crece en alto; letra monoespaciada de 0,54 del
    // alto (56 px -> 30 px), menor si el nombre más largo no cabe a lo ancho
    void setPhosphor (int height)
    {
        comboHeight = height;
        combo.getProperties().set ("phosphor", true);
        combo.setSize (200, height); // la fuente sale del alto (preferredWidth)
        resized();
    }

    // Ancho del texto más largo de la lista más la flecha y los márgenes del ComboBox (~34 px)
    int preferredWidth() const
    {
        const auto font = getLookAndFeel().getComboBoxFont (const_cast<juce::ComboBox&> (combo));
        float widest = 0.0f;
        for (int i = 0; i < combo.getNumItems(); ++i)
            widest = juce::jmax (widest, juce::GlyphArrangement::getStringWidth (font, combo.getItemText (i)));
        return juce::roundToInt (widest) + (combo.getProperties().contains ("phosphor") ? 12 + 50 : 34);
    }

    // Peso en la fila: el de 'width' perillas o lo que pide el texto más largo (60 px por unidad, como layoutWeight de Section)
    float layoutWeight() const { return phosphor() ? width : juce::jmax (width, (float) preferredWidth() / 60.0f); }
    bool phosphor() const { return combo.getProperties().contains ("phosphor"); }

    juce::ComboBox combo;
    juce::Label label;
    std::unique_ptr<APVTS::ComboBoxAttachment> attachment; // tras combo: muere antes
    std::unique_ptr<ParamMenu> menu;
    juce::String name;
    MidiLearn& learn;
    int paramIndex;
    juce::String paramId;
    float width;
    int comboHeight = 26; // alto del desplegable (setPhosphor lo agranda)
    juce::int64 shownLearnKey = -1;
    ParamMarkHub::Registration markRegistration { *this }; // el último: baja antes que el resto
};

// Interruptor LED de un parámetro on/off fuera de la cabecera fija de la sección (p. ej. como selector de cabecera con
// withHeaderControl, cuando el segundo interruptor ya está ocupado): tooltip, menú contextual (Reset, MIDI Learn) y adjunto
struct ParamToggle : juce::ToggleButton
{
    ParamToggle (APVTS& s, const juce::String& id, const juce::String& text)
        : attachment (s, id, *this), menu (s, id, *this)
    {
        setButtonText (text);
        setTooltip (paramTooltip (s, id));
    }
    APVTS::ButtonAttachment attachment;
    ParamMenu menu;
};

// Conmutador de dos posiciones de un parámetro on/off con el nombre de cada opción a su lado ("FM/AM  o--*  4-Op"): se lee
// qué hay a cada lado y cuál está elegida (texto encendido). lock (0 / 1) lo bloquea en la única opción que admite el estado
// actual: la marca, apaga la otra y dibuja un candado; el parámetro conserva su valor (vuelve a contar al desbloquear).
// inverted: la opción "encendida" del parámetro se dibuja a la izquierda (p. ej. oplOutput: 1 = Mono, a la izquierda de
// Stereo, que es lo que más da); las posiciones de lock son siempre las dibujadas
struct SlideSwitch : juce::ToggleButton
{
    SlideSwitch (APVTS& s, const juce::String& id, const juce::String& leftText, const juce::String& rightText, bool inverted = false)
        : attachment (s, id, *this), menu (s, id, *this), texts { leftText, rightText }, invert (inverted)
    {
        setTooltip (paramTooltip (s, id));
    }

    void setTexts (const juce::String& offText, const juce::String& onText)
    {
        if (texts[0] == offText && texts[1] == onText) return;
        texts = { offText, onText };
        repaint();
    }

    // -1: libre; 0 / 1: bloqueado en esa posición
    void setLock (int position)
    {
        if (lock == position) return;
        lock = position;
        setEnabled (lock < 0);
        repaint();
    }

    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        drawSlide (g, getLocalBounds().toFloat(), texts, lock >= 0 ? lock : (getToggleState() != invert ? 1 : 0), lock, over);
    }

    // Dibujo del conmutador (también lo usan conmutadores que no son de un parámetro: modo PLAY/CAL del VL-1)
    static void drawSlide (juce::Graphics& g, juce::Rectangle<float> r, const std::array<juce::String, 2>& texts, int pos, int lock, bool over)
    {
        const auto font = juce::Font (juce::FontOptions (14.0f));
        const auto lockW = lock >= 0 ? 16.0f : 0.0f;
        const auto trackW = 34.0f, trackH = 14.0f;
        const auto w0 = juce::GlyphArrangement::getStringWidth (font, texts[0]), w1 = juce::GlyphArrangement::getStringWidth (font, texts[1]);
        const auto total = w0 + 8.0f + trackW + 8.0f + w1 + lockW;
        auto x = r.getCentreX() - total * 0.5f;
        const auto on = Skin::white(), off = Skin::white().withAlpha (0.3f);
        g.setFont (font);
        g.setColour (pos == 0 ? on : off);
        g.drawText (texts[0], juce::Rectangle<float> (x, r.getY(), w0 + 1.0f, r.getHeight()), juce::Justification::centredLeft);
        x += w0 + 8.0f;
        const juce::Rectangle<float> track (x, r.getCentreY() - trackH * 0.5f, trackW, trackH);
        g.setColour (Skin::black().withAlpha (0.55f));
        g.fillRoundedRectangle (track, 0.0f);
        g.setColour (Skin::c (0xff42a2c8).withAlpha (lock >= 0 ? 0.35f : over ? 1.0f : 0.8f));
        g.drawRoundedRectangle (track, 0.0f, 1.2f);
        const auto d = trackH - 4.0f;
        const auto cx = pos == 0 ? track.getX() + 2.0f : track.getRight() - 2.0f - d;
        g.setColour (lock >= 0 ? Skin::white().withAlpha (0.55f) : Skin::c (0xff42a2c8));
        g.fillEllipse (cx, track.getY() + 2.0f, d, d);
        x += trackW + 8.0f;
        g.setColour (pos == 1 ? on : off);
        g.drawText (texts[1], juce::Rectangle<float> (x, r.getY(), w1 + 1.0f, r.getHeight()), juce::Justification::centredLeft);
        if (lock >= 0) // candado: cuerpo y arco
        {
            x += w1 + 6.0f;
            const juce::Rectangle<float> body (x, r.getCentreY() - 2.0f, 9.0f, 7.0f);
            g.setColour (Skin::white().withAlpha (0.55f));
            g.fillRoundedRectangle (body, 0.0f);
            juce::Path arc;
            arc.addCentredArc (body.getCentreX(), body.getY(), 3.0f, 3.5f, 0.0f, -juce::MathConstants<float>::halfPi,
                               juce::MathConstants<float>::halfPi, true);
            g.strokePath (arc, juce::PathStrokeType (1.4f));
        }
    }

    // Ancho justo (sin candado ni holgura): los dos textos, la pista y sus separaciones; módulos estrechos (Path de Noise)
    int compactWidth() const
    {
        const auto font = juce::Font (juce::FontOptions (14.0f));
        return juce::roundToInt (juce::GlyphArrangement::getStringWidth (font, texts[0]) + juce::GlyphArrangement::getStringWidth (font, texts[1])) + 8 + 34 + 8 + 4;
    }

    // Ancho para la cabecera: los dos textos, la pista y el candado
    int preferredWidth() const
    {
        const auto font = juce::Font (juce::FontOptions (14.0f));
        return juce::roundToInt (juce::GlyphArrangement::getStringWidth (font, texts[0]) + juce::GlyphArrangement::getStringWidth (font, texts[1])) + 34 + 16 + 16 + 12;
    }

private:
    APVTS::ButtonAttachment attachment;
    ParamMenu menu;
    std::array<juce::String, 2> texts;
    bool invert = false;
    int lock = -1;
};

// Decoración de los módulos de efectos (maqueta User/UI/FX v2): dibujo de línea fina de 1 px en el tono del texto del skin,
// sin marcas ni logotipos. glyph: icono de 54 × 14 px en la banda del título (Section::withGlyph); springTank y cassette:
// dibujos grandes donde el módulo tiene sitio (FxDecor, UI/FxViews.h)
namespace FxDeco
{
inline juce::Colour ink() { return Skin::white().withAlpha (0.42f); }

inline void glyph (juce::Graphics& g, const juce::String& kind, juce::Point<float> o)
{
    const juce::PathStrokeType thin (1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    const auto X = o.x, Y = o.y;
    const auto P = [X, Y] (float x, float y) { return juce::Point<float> (X + x, Y + y); };
    juce::Path p, faint; // faint: trazos secundarios, a media intensidad
    const auto wave = [&] (juce::Path& dst, float phase, float amp, float period, float yOff)
    {
        for (int i = 0; i <= 50; i += 2)
        {
            const auto q = P (2.0f + (float) i, 7.0f + yOff - amp * std::sin ((float) i / period + phase));
            i == 0 ? dst.startNewSubPath (q) : dst.lineTo (q);
        }
    };
    if (kind == "bits")
    {
        p.startNewSubPath (P (4, 13));
        for (const auto& [x, y] : std::initializer_list<std::pair<float, float>> { { 4.0f, 10.0f }, { 14.0f, 10.0f }, { 14.0f, 7.0f }, { 24.0f, 7.0f }, { 24.0f, 4.0f }, { 34.0f, 4.0f }, { 34.0f, 1.0f }, { 48.0f, 1.0f } })
            p.lineTo (P (x, y));
    }
    else if (kind == "formant")
    {
        p.startNewSubPath (P (2, 13));
        p.quadraticTo (P (10, -4), P (16, 11));
        p.quadraticTo (P (24, -1), P (30, 11));
        p.quadraticTo (P (38, 4), P (52, 13));
    }
    else if (kind == "valve" || kind == "valve2")
    {
        for (int k = 0; k < (kind == "valve" ? 1 : 2); ++k)
        {
            const auto vx = 22.0f + 16.0f * (float) k;
            p.startNewSubPath (P (vx, 13));
            p.lineTo (P (vx, 4));
            p.quadraticTo (P (vx, 0), P (vx + 5, 0));
            p.quadraticTo (P (vx + 10, 0), P (vx + 10, 4));
            p.lineTo (P (vx + 10, 13));
            p.closeSubPath();
            faint.startNewSubPath (P (vx + 3, 11)); faint.lineTo (P (vx + 3, 5));
            faint.startNewSubPath (P (vx + 7, 11)); faint.lineTo (P (vx + 7, 5));
            faint.startNewSubPath (P (vx + 2, 8));  faint.lineTo (P (vx + 8, 8));
            p.startNewSubPath (P (vx - 2, 13)); p.lineTo (P (vx + 12, 13));
        }
    }
    else if (kind == "eqsl")
    {
        const float caps[5] = { 9, 5, 7, 4, 8 };
        for (int k = 0; k < 5; ++k)
        {
            const auto fx = 8.0f + 9.0f * (float) k;
            faint.startNewSubPath (P (fx, 1)); faint.lineTo (P (fx, 13));
            p.addRectangle (X + fx - 3.0f, Y + caps[k] - 1.5f, 6.0f, 3.0f);
        }
    }
    else if (kind == "spike")
    {
        p.startNewSubPath (P (2, 13)); p.lineTo (P (12, 13)); p.lineTo (P (14, 1));
        p.quadraticTo (P (18, 11), P (30, 12)); p.lineTo (P (52, 13));
    }
    else if (kind == "deess") // banda dinámica: recta con una campana de corte y su flecha hacia abajo
    {
        p.startNewSubPath (P (2, 4)); p.lineTo (P (16, 4)); p.quadraticTo (P (26, 4), P (28, 12)); p.quadraticTo (P (30, 4), P (40, 4));
        p.lineTo (P (52, 4));
        faint.startNewSubPath (P (44, 7)); faint.lineTo (P (44, 13)); faint.startNewSubPath (P (42, 11)); faint.lineTo (P (44, 13));
        faint.lineTo (P (46, 11));
    }
    else if (kind == "key")
    {
        p.addEllipse (X + 7.0f, Y + 2.0f, 10.0f, 10.0f);
        p.startNewSubPath (P (17, 7)); p.lineTo (P (44, 7));
        p.startNewSubPath (P (36, 7)); p.lineTo (P (36, 11));
        p.startNewSubPath (P (41, 7)); p.lineTo (P (41, 12));
    }
    else if (kind == "needle")
    {
        p.addCentredArc (X + 28.0f, Y + 21.0f, 18.0f, 18.0f, 0.0f, -0.87f, 0.87f, true);
        p.startNewSubPath (P (28, 14)); p.lineTo (P (36, 3));
        for (int k = 0; k < 5; ++k)
        {
            const auto a = juce::degreesToRadians (-50.0f + 25.0f * (float) k);
            faint.startNewSubPath (P (28.0f + 18.0f * std::sin (a), 21.0f - 18.0f * std::cos (a)));
            faint.lineTo (P (28.0f + 15.0f * std::sin (a), 21.0f - 15.0f * std::cos (a)));
        }
    }
    else if (kind == "phase")
    {
        wave (p, 0.0f, 5.0f, 7.0f, 0.0f);
        wave (faint, 1.6f, 5.0f, 7.0f, 0.0f);
    }
    else if (kind == "comb")
    {
        for (int k = 0; k < 9; ++k)
        {
            const auto h = 3.0f + 9.0f * std::abs (std::sin ((float) k * 0.7f));
            p.startNewSubPath (P (4.0f + 5.5f * (float) k, 13)); p.lineTo (P (4.0f + 5.5f * (float) k, 13.0f - h));
        }
    }
    else if (kind == "shift")
    {
        p.startNewSubPath (P (8, 13));  p.lineTo (P (8, 3));
        p.startNewSubPath (P (30, 13)); p.lineTo (P (30, 3));
        p.startNewSubPath (P (12, 7));  p.lineTo (P (26, 7));
        p.startNewSubPath (P (22, 4));  p.lineTo (P (26, 7)); p.lineTo (P (22, 10));
    }
    else if (kind == "chorus")
    {
        wave (p, 0.0f, 4.0f, 6.0f, 0.0f);
        wave (faint, 0.88f, 4.0f, 6.0f, 0.66f);
        wave (faint, 1.76f, 4.0f, 6.0f, 1.32f);
    }
    else if (kind == "rotor") // bocina doble sobre el eje y tambor debajo (silueta genérica de un altavoz giratorio)
    {
        p.startNewSubPath (P (27, 1)); p.lineTo (P (27, 13));
        p.addTriangle (P (27, 4), P (8, 2), P (8, 7));
        p.addTriangle (P (27, 4), P (46, 2), P (46, 7));
        p.addEllipse (X + 16.0f, Y + 8.5f, 22.0f, 5.0f);
    }
    else if (kind == "reels")
    {
        for (const auto cx : { 13.0f, 41.0f })
        {
            p.addEllipse (X + cx - 6.0f, Y + 1.0f, 12.0f, 12.0f);
            p.addEllipse (X + cx - 1.5f, Y + 5.5f, 3.0f, 3.0f);
        }
        p.startNewSubPath (P (13, 13)); p.lineTo (P (41, 13));
        p.addRectangle (X + 24.0f, Y + 10.0f, 6.0f, 4.0f);
    }
    else if (kind == "plate")
    {
        p.addRectangle (X + 10.0f, Y + 3.0f, 34.0f, 9.0f);
        for (const auto& [a, b] : std::initializer_list<std::pair<juce::Point<float>, juce::Point<float>>> {
                 { { 10.0f, 3.0f }, { 5.0f, 0.0f } }, { { 44.0f, 3.0f }, { 49.0f, 0.0f } }, { { 10.0f, 12.0f }, { 5.0f, 14.0f } }, { { 44.0f, 12.0f }, { 49.0f, 14.0f } } })
        {
            faint.startNewSubPath (P (a.x, a.y)); faint.lineTo (P (b.x, b.y));
        }
    }
    else if (kind == "coil")
    {
        for (int i = 0; i <= 92; ++i)
        {
            const auto q = P (4.0f + 0.5f * (float) i, 7.0f - 5.0f * std::sin ((float) i * 0.55f));
            i == 0 ? p.startNewSubPath (q) : p.lineTo (q);
        }
    }
    else if (kind == "cassette")
    {
        p.addRoundedRectangle (X + 8.0f, Y + 1.0f, 38.0f, 12.0f, 1.5f);
        p.addEllipse (X + 16.5f, Y + 3.5f, 5.0f, 5.0f);
        p.addEllipse (X + 32.5f, Y + 3.5f, 5.0f, 5.0f);
        p.startNewSubPath (P (15, 13)); p.lineTo (P (18, 10)); p.lineTo (P (36, 10)); p.lineTo (P (39, 13));
    }
    else if (kind == "fader")
    {
        p.startNewSubPath (P (12, 7)); p.lineTo (P (46, 7));
        p.addRectangle (X + 30.0f, Y + 2.0f, 5.0f, 10.0f);
    }
    else if (kind == "brick")
    {
        for (int r = 0; r < 3; ++r)
            for (int k = 0; k < 4; ++k)
                faint.addRectangle (X + 8.0f + 10.0f * (float) k + (r % 2 != 0 ? 5.0f : 0.0f), Y + 1.0f + 4.3f * (float) r, 10.0f, 4.3f);
    }
    else if (kind == "jack")
    {
        p.addEllipse (X + 21.0f, Y + 1.0f, 12.0f, 12.0f);
        p.addEllipse (X + 24.5f, Y + 4.5f, 5.0f, 5.0f);
    }
    else if (kind == "mic")
    {
        p.addRoundedRectangle (X + 23.0f, Y, 8.0f, 9.0f, 4.0f);
        p.startNewSubPath (P (20, 6)); p.quadraticTo (P (20, 12), P (27, 12)); p.quadraticTo (P (34, 12), P (34, 6));
        p.startNewSubPath (P (27, 12)); p.lineTo (P (27, 14));
    }
    else if (kind == "meters")
    {
        for (int k = 0; k < 3; ++k)
        {
            p.addRectangle (X + 16.0f + 9.0f * (float) k, Y + 1.0f, 6.0f, 12.0f);
            const auto lvl = 4.0f + 3.0f * (float) k;
            faint.addRectangle (X + 17.5f + 9.0f * (float) k, Y + lvl, 3.0f, 12.0f - lvl);
        }
    }
    g.setColour (ink().withMultipliedAlpha (0.55f));
    g.strokePath (faint, thin);
    g.setColour (ink());
    g.strokePath (p, thin);
}

// Tanque de muelles visto desde arriba: caja, dos muelles en hélice y sus transductores a los lados
inline void springTank (juce::Graphics& g, juce::Rectangle<float> r)
{
    const juce::PathStrokeType thin (1.0f);
    const auto box = r.reduced (4.0f, 8.0f);
    juce::Path p;
    p.addRoundedRectangle (box, 3.0f);
    for (int k = 0; k < 2; ++k)
    {
        const auto y = box.getY() + box.getHeight() * (k == 0 ? 0.36f : 0.64f);
        p.addRectangle (box.getX() + 6.0f, y - 6.0f, 10.0f, 12.0f);
        p.addRectangle (box.getRight() - 16.0f, y - 6.0f, 10.0f, 12.0f);
        const auto x0 = box.getX() + 18.0f, x1 = box.getRight() - 18.0f;
        const auto turns = juce::jmax (6, juce::roundToInt ((x1 - x0) / 5.0f));
        for (int i = 0; i <= turns * 6; ++i)
        {
            const auto q = juce::Point<float> (x0 + (x1 - x0) * (float) i / (float) (turns * 6),
                                               y - 5.0f * std::sin ((float) i * juce::MathConstants<float>::pi / 3.0f + (float) k));
            i == 0 ? p.startNewSubPath (q) : p.lineTo (q);
        }
    }
    g.setColour (ink());
    g.strokePath (p, thin);
}

// Casete de frente: carcasa, ventana, ruedas de los carretes y la boca del cabezal (genérica, sin rótulos de marca)
inline void cassette (juce::Graphics& g, juce::Rectangle<float> r)
{
    const juce::PathStrokeType thin (1.0f);
    const auto cw = juce::jmin (r.getWidth() - 16.0f, (r.getHeight() - 8.0f) / 0.63f);
    const auto c = juce::Rectangle<float> (cw, cw * 0.63f).withCentre (r.getCentre());
    juce::Path p, faint;
    p.addRoundedRectangle (c, 5.0f);
    faint.addRoundedRectangle (c.getX() + c.getWidth() * 0.08f, c.getY() + c.getHeight() * 0.1f, c.getWidth() * 0.84f, c.getHeight() * 0.5f, 3.0f);
    p.addRoundedRectangle (c.getX() + c.getWidth() * 0.28f, c.getY() + c.getHeight() * 0.22f, c.getWidth() * 0.44f, c.getHeight() * 0.26f, 3.0f);
    for (const auto fx : { 0.36f, 0.64f })
    {
        const auto rr = c.getHeight() * 0.08f;
        p.addEllipse (c.getX() + c.getWidth() * fx - rr, c.getY() + c.getHeight() * 0.35f - rr, 2.0f * rr, 2.0f * rr);
    }
    p.startNewSubPath (c.getX() + c.getWidth() * 0.2f, c.getBottom());
    p.lineTo (c.getX() + c.getWidth() * 0.26f, c.getY() + c.getHeight() * 0.78f);
    p.lineTo (c.getX() + c.getWidth() * 0.74f, c.getY() + c.getHeight() * 0.78f);
    p.lineTo (c.getX() + c.getWidth() * 0.8f, c.getBottom());
    for (const auto fx : { 0.33f, 0.67f })
        faint.addEllipse (c.getX() + c.getWidth() * fx - 2.5f, c.getY() + c.getHeight() * 0.89f - 2.5f, 5.0f, 5.0f);
    g.setColour (ink().withMultipliedAlpha (0.55f));
    g.strokePath (faint, thin);
    g.setColour (ink());
    g.strokePath (p, thin);
}
} // namespace FxDeco

// UI: aspecto. Interruptores con LED rojo (encendido: rojo con halo; apagado: granate oscuro).
struct KoniLookAndFeel : juce::LookAndFeel_V4
{
    KoniLookAndFeel() { applySkin(); }

    // Esquema de colores de JUCE y los propios en el skin actual (UI/Skin.h); el editor lo llama al cambiar de skin
    void applySkin()
    {
        setColourScheme (Skin::scheme());
        setColour (juce::TooltipWindow::backgroundColourId, Skin::c (0xff1b1f24));
        setColour (juce::TooltipWindow::textColourId, Skin::white());
        setColour (juce::TooltipWindow::outlineColourId, Skin::c (0xff42a2c8));
    }

    // Tooltips legibles: JUCE los centra en un bloque de 400 px. Aquí, alineados a la izquierda en 380 px como máximo; el
    // nombre del control ("Nombre: ayuda", DkControl y otros) en negrita y en su línea; los párrafos (\n) separados y la
    // línea "Default:" atenuada. getTooltipBounds y drawTooltip usan la misma maquetación
    static juce::TextLayout tooltipLayout (const juce::String& text, juce::Colour colour)
    {
        constexpr float maxWidth = 380.0f, size = 13.5f;
        const juce::Font normal { juce::FontOptions { size } }, bold { juce::FontOptions { size, juce::Font::bold } }, gap { juce::FontOptions { 5.0f } };
        juce::AttributedString s;
        s.setJustification (juce::Justification::topLeft);
        s.setWordWrap (juce::AttributedString::byWord);
        s.setLineSpacing (1.5f);
        auto paragraphs = juce::StringArray::fromLines (text);
        paragraphs.trim();
        paragraphs.removeEmptyStrings();
        for (int i = 0; i < paragraphs.size(); ++i)
        {
            const auto& p = paragraphs[i];
            if (i > 0)
            {
                s.append ("\n", normal, colour);
                s.append ("\n", gap, colour); // media línea entre párrafos
            }
            if (p.startsWith ("Default:"))
            {
                s.append (p, normal, colour.withMultipliedAlpha (0.65f));
                continue;
            }
            const auto colon = p.indexOf (": ");
            const auto head = p.substring (0, juce::jmax (0, colon));
            if (i == 0 && colon > 0 && colon <= 40 && ! head.containsAnyOf (".,;()"))
            {
                s.append (head, bold, colour);
                s.append ("\n", normal, colour);
                s.append (p.substring (colon + 2), normal, colour);
            }
            else
                s.append (p, normal, colour);
        }
        juce::TextLayout layout;
        layout.createLayout (s, maxWidth);
        return layout;
    }

    static float tooltipTextWidth (const juce::TextLayout& layout)
    {
        auto w = 0.0f;
        for (int i = 0; i < layout.getNumLines(); ++i)
            w = juce::jmax (w, layout.getLine (i).getLineBoundsX().getEnd());
        return w;
    }

    juce::Rectangle<int> getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos, juce::Rectangle<int> parentArea) override
    {
        const auto layout = tooltipLayout (tipText, juce::Colours::white);
        const auto w = (int) std::ceil (tooltipTextWidth (layout)) + 20, h = (int) std::ceil (layout.getHeight()) + 14;
        return juce::Rectangle<int> (screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 12) : screenPos.x + 24,
                                     screenPos.y > parentArea.getCentreY() ? screenPos.y - (h + 6) : screenPos.y + 6, w, h)
            .constrainedWithin (parentArea);
    }

    void drawTooltip (juce::Graphics& g, const juce::String& text, int width, int height) override
    {
        const auto area = juce::Rectangle<int> (width, height).toFloat();
        g.setColour (findColour (juce::TooltipWindow::backgroundColourId));
        g.fillRoundedRectangle (area, 4.0f);
        g.setColour (findColour (juce::TooltipWindow::outlineColourId));
        g.drawRoundedRectangle (area.reduced (0.5f), 4.0f, 1.0f);
        tooltipLayout (text, findColour (juce::TooltipWindow::textColourId)).draw (g, area.reduced (10.0f, 7.0f));
    }

    // LookAndFeel_V4 reduce 10 px por lado el área de la perilla (juce_LookAndFeel_V4.cpp:1079): con ~40 px de alto solo quedaba
    // un punto. Aquí el margen es de 2 px (se amplía el rectángulo 8 px antes de llamar al original)
    // Perilla dibujada (escala con la ventana; tono original en todos los skins). De fuera a dentro, sobre el radio r:
    // - arco de valor fino (trazo 0,1·r, entre 2 y 3,5 px) en el borde; el anillo ámbar de la matriz queda fuera de él;
    // - hueco libre hasta el cuerpo (0,62·r): el cuerpo no toca el arco;
    // - faldón con estrías y tapa con indicador. Faldón, estrías e indicador giran con el valor; la luz es fija (arriba a la
    //   izquierda): cada estría se ilumina según su ángulo absoluto, así que al girar pasan por la luz como en una pieza real
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos, float startAngle,
                           float endAngle, juce::Slider& slider) override
    {
        if (const auto* kind = slider.getProperties().getVarPointer ("stripBar")) // barra de la tira SIGNAL (UI/SignalStrip.h)
        {
            drawStripBar (g, juce::Rectangle<int> (x, y, width, height).toFloat(), sliderPos, (int) *kind, slider);
            return;
        }
        const auto bounds = juce::Rectangle<int> (x - 8, y - 8, width + 16, height + 16).toFloat().reduced (10.0f);
        const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        if (radius < 4.0f)
            return;
        const auto c = bounds.getCentre();
        const auto lineW = juce::jlimit (2.0f, 3.5f, radius * 0.1f);
        const auto arcR = radius - lineW * 0.5f;
        const auto angle = startAngle + sliderPos * (endAngle - startAngle);
        const auto enabled = slider.isEnabled();
        const auto bodyR = radius * 0.62f;
        const auto pi = juce::MathConstants<float>::pi;
        const auto halfPi = juce::MathConstants<float>::halfPi;
        const auto lightA = -0.75f * pi; // dirección de la luz (pantalla, y hacia abajo): arriba a la izquierda

        const int detents = slider.getProperties().getWithDefault ("detents", 0);
        const bool endless = slider.getProperties().getWithDefault ("endless", false); // encoder sin fin: solo el cuerpo
        const auto armed = WheelGate::armed (slider);
        slider.setScrollWheelEnabled (armed); // la rueda, solo con el mando armado (UI/WheelGate.h)
        if (enabled && (armed || slider.isMouseOverOrDragging (true)))
        {
            // Hover: halo del acento en el anillo entre el cuerpo y el borde (no tiñe el cuerpo). Armado (300 ms quieto, la
            // rueda ya cambia el valor): más intenso y con un aro fino en el borde
            juce::Path ring;
            ring.addEllipse (juce::Rectangle<float> (2.0f * radius, 2.0f * radius).withCentre (c));
            ring.addEllipse (juce::Rectangle<float> (2.0f * bodyR, 2.0f * bodyR).withCentre (c));
            ring.setUsingNonZeroWinding (false);
            g.setColour (Skin::accent().withAlpha (armed ? 0.22f : 0.10f));
            g.fillPath (ring);
            if (armed)
            {
                g.setColour (Skin::accent().withAlpha (0.8f));
                g.drawEllipse (juce::Rectangle<float> (2.0f * radius - 1.0f, 2.0f * radius - 1.0f).withCentre (c), 1.0f);
            }
        }
        if (endless)
        {
        }
        else if (detents > 0)
        {
            // Conmutador por pasos (Knob: elecciones de 3 a 10 opciones): una marca radial por posición en el hueco, en lugar
            // del arco; la elegida, en el acento con halo
            const auto chosen = juce::roundToInt (sliderPos * (float) (detents - 1));
            const auto r0 = bodyR + (radius - bodyR) * 0.4f;
            for (int k = 0; k < detents; ++k)
            {
                const auto a = startAngle + (endAngle - startAngle) * (float) k / (float) (detents - 1) - halfPi;
                const juce::Point<float> p0 { c.x + std::cos (a) * r0, c.y + std::sin (a) * r0 },
                                         p1 { c.x + std::cos (a) * radius, c.y + std::sin (a) * radius };
                if (k == chosen && enabled)
                {
                    g.setColour (Skin::accent().withAlpha (0.3f));
                    g.drawLine ({ p0, p1 }, 4.5f);
                }
                g.setColour (k == chosen && enabled ? Skin::accent() : Skin::white().withAlpha (0.35f));
                g.drawLine ({ p0, p1 }, k == chosen ? 2.2f : 1.4f);
            }
        }
        else
        {
            // Arco: pista hundida y valor con halo
            const juce::PathStrokeType stroke (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
            juce::Path track;
            track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
            g.setColour (juce::Colour (0xff0d0f12));
            g.strokePath (track, stroke);
            if (enabled)
            {
                juce::Path value;
                value.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, angle, true);
                g.setColour (Skin::accent().withAlpha (0.22f));
                g.strokePath (value, juce::PathStrokeType (lineW * 2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour (Skin::accent());
                g.strokePath (value, stroke);
            }
            // Valor del preset cargado si el actual difiere (Knob::updatePresetMark): marca radial clara cruzando el arco
            if (enabled && slider.getProperties().contains ("presetPos"))
            {
                const auto pa = startAngle + (float) (double) slider.getProperties()["presetPos"] * (endAngle - startAngle) - halfPi;
                const auto r0 = arcR - lineW * 1.6f, r1 = arcR + lineW * 0.5f;
                const juce::Line<float> tick (c.x + std::cos (pa) * r0, c.y + std::sin (pa) * r0, c.x + std::cos (pa) * r1, c.y + std::sin (pa) * r1);
                g.setColour (juce::Colours::black.withAlpha (0.6f));
                g.drawLine (tick, juce::jmax (2.4f, lineW * 0.9f));
                g.setColour (Skin::white().withAlpha (0.9f));
                g.drawLine (tick, juce::jmax (1.2f, lineW * 0.45f));
            }
        }

        if (bodyR < 3.0f)
            return;
        const auto body = juce::Rectangle<float> (2.0f * bodyR, 2.0f * bodyR).withCentre (c);
        {
            // Sombra proyectada hacia abajo (luz alta): desenfoque gaussiano de radio 0,45·r desplazado 0,22·r, y sombra de
            // contacto pegada al borde
            juce::Path disc;
            disc.addEllipse (body);
            juce::DropShadow (juce::Colours::black.withAlpha (0.75f), juce::jmax (2, juce::roundToInt (bodyR * 0.45f)),
                              { 0, juce::jmax (1, juce::roundToInt (bodyR * 0.22f)) }).drawForPath (g, disc);
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.fillEllipse (body.translated (0.0f, 1.0f).expanded (0.6f));
        }
        // Faldón con luz fija, del material del skin (Skin::material): metal oscuro, aluminio claro, topacio o baquelita
        const auto mat = Skin::material();
        const auto light = mat == Skin::Material::aluminium, topaz = mat == Skin::Material::topaz, bake = mat == Skin::Material::bakelite;
        g.setGradientFill (juce::ColourGradient (juce::Colour (light ? 0xffe2e6ea : topaz ? 0xffb8741e : bake ? 0xff3a3936 : 0xff4a5059), body.getX(), body.getY(),
                                                 juce::Colour (light ? 0xff6f767e : topaz ? 0xff2e1503 : bake ? 0xff050505 : 0xff0e1013), body.getRight(), body.getBottom(), false));
        g.fillEllipse (body);
        if (topaz)
        {
            // Gema: la luz entra por arriba a la izquierda y sale refractada por el lado opuesto: brillo interior cálido
            // desplazado 0,3·r hacia abajo a la derecha, que se apaga antes del borde
            const juce::Point<float> glow { c.x + bodyR * 0.3f, c.y + bodyR * 0.3f };
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffc45a).withAlpha (0.55f), glow.x, glow.y,
                                                     juce::Colour (0xffffc45a).withAlpha (0.0f), glow.x + bodyR * 0.9f, glow.y, true));
            g.fillEllipse (body);
        }
        // Estrías: n surcos que giran con el valor; cada uno con un canto de luz cuyo brillo es el coseno entre su ángulo
        // absoluto y la luz (0,03 de alfa a contraluz, 0,19 de frente)
        const auto capR = bodyR * 0.74f;
        const int flutes = bodyR < 14.0f ? 20 : 28;
        const auto step = juce::MathConstants<float>::twoPi / (float) flutes;
        const auto fluteW = juce::jmax (0.7f, bodyR * 0.045f);
        for (int k = 0; k < flutes; ++k)
        {
            const auto a = angle + step * (float) k;
            const auto lit = 0.5f + 0.5f * std::cos (a - lightA);
            const auto ca = std::cos (a), sa = std::sin (a);
            g.setColour ((topaz ? juce::Colour (0xff2a1002) : juce::Colours::black).withAlpha (light ? 0.22f : topaz ? 0.35f : bake ? 0.55f : 0.32f));
            g.drawLine (c.x + ca * (capR + 0.5f), c.y + sa * (capR + 0.5f), c.x + ca * (bodyR - 0.5f), c.y + sa * (bodyR - 0.5f), fluteW);
            const auto b = a + step * 0.28f;
            const auto cb = std::cos (b), sb = std::sin (b);
            g.setColour ((topaz ? juce::Colour (0xfffff0c8) : juce::Colours::white)
                             .withAlpha ((light ? 0.10f : topaz || bake ? 0.04f : 0.03f) + (light ? 0.35f : topaz ? 0.40f : bake ? 0.30f : 0.16f)
                                         * lit * (topaz || bake ? lit : 1.0f)));
            g.drawLine (c.x + cb * (capR + 0.5f), c.y + sb * (capR + 0.5f), c.x + cb * (bodyR - 0.5f), c.y + sb * (bodyR - 0.5f), fluteW * 0.7f);
        }
        g.setColour (bake ? juce::Colour (0xff6a655d) : juce::Colours::black.withAlpha (0.8f)); // baquelita: canto gris cálido
        g.drawEllipse (body, 1.0f);
        {
            // Luz de canto en el borde del faldón, del lado de la luz (±70° alrededor de ella)
            juce::Path rim;
            rim.addCentredArc (c.x, c.y, bodyR - 0.7f, bodyR - 0.7f, 0.0f, lightA + halfPi - 1.22f, lightA + halfPi + 1.22f, true);
            g.setColour (juce::Colours::white.withAlpha (bake ? 0.4f : 0.2f));
            g.strokePath (rim, juce::PathStrokeType (1.0f));
        }
        // Tapa: cóncava (más oscura del lado de la luz que el faldón), con bisel claro arriba a la izquierda y oscuro abajo
        const auto cap = juce::Rectangle<float> (2.0f * capR, 2.0f * capR).withCentre (c);
        if (topaz) // tabla de la gema: oscura del lado de la luz y encendida por dentro del opuesto (refracción)
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff6c060), c.x + capR * 0.35f, c.y + capR * 0.4f,
                                                     juce::Colour (0xff4a2205), c.x - capR, c.y - capR, true));
        else if (bake) // inserto de aluminio torneado: claro arriba a la izquierda (convexo, no cóncavo)
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffeceef0), cap.getX(), cap.getY(),
                                                     juce::Colour (0xff80868c), cap.getRight(), cap.getBottom(), false));
        else
            g.setGradientFill (juce::ColourGradient (juce::Colour (light ? 0xffa9b0b7 : 0xff2a2e34), cap.getX(), cap.getY(),
                                                     juce::Colour (light ? 0xffeef1f4 : 0xff474d56), cap.getRight(), cap.getBottom(), false));
        g.fillEllipse (cap);
        if (bake) // surcos del torneado: anillos concéntricos alternos, finos
            for (int k = 1; k <= 4; ++k)
            {
                g.setColour (k % 2 ? juce::Colours::black.withAlpha (0.10f) : juce::Colours::white.withAlpha (0.18f));
                g.drawEllipse (cap.reduced (capR * 0.18f * (float) k), 0.6f);
            }
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.3f), cap.getX(), cap.getY(),
                                                 juce::Colours::black.withAlpha (0.6f), cap.getRight(), cap.getBottom(), false));
        g.drawEllipse (cap.reduced (0.5f), 1.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.14f), c.x - capR * 0.35f, c.y - capR * 0.45f,
                                                 juce::Colours::white.withAlpha (0.0f), c.x, c.y + capR * 0.2f, true));
        g.fillEllipse (cap.reduced (capR * 0.12f)); // reflejo fijo: no gira
        if (topaz) // destello especular de la gema: pequeño y nítido, arriba a la izquierda
        {
            const auto spot = juce::Rectangle<float> (capR * 0.42f, capR * 0.26f).withCentre ({ c.x - capR * 0.38f, c.y - capR * 0.44f });
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.85f), spot.getCentreX(), spot.getCentreY(),
                                                     juce::Colours::white.withAlpha (0.0f), spot.getRight(), spot.getCentreY(), true));
            g.fillEllipse (spot);
        }
        // Indicador: surco oscuro con línea clara, del centro de la tapa al borde del faldón; gira con el valor
        const auto ia = angle - halfPi;
        const juce::Point<float> p0 { c.x + std::cos (ia) * capR * 0.2f, c.y + std::sin (ia) * capR * 0.2f },
                                 p1 { c.x + std::cos (ia) * (bodyR - 1.2f), c.y + std::sin (ia) * (bodyR - 1.2f) };
        // (en aluminio claro, al revés: surco claro y línea negra, que es la que contrasta)
        g.setColour (light || bake ? juce::Colours::white.withAlpha (0.55f) : juce::Colours::black.withAlpha (topaz ? 0.5f : 0.65f));
        g.drawLine ({ p0, p1 }, juce::jmax (2.6f, bodyR * 0.17f));
        const auto mark = light || bake ? juce::Colour (0xff15181b) : topaz ? juce::Colour (0xfffff3dc) : juce::Colours::white;
        g.setColour (enabled ? mark : mark.withAlpha (0.5f));
        g.drawLine ({ p0, p1 }, juce::jmax (1.3f, bodyR * 0.08f));
    }


    // Barra de nivel de la tira SIGNAL (un Slider de arrastre vertical dibujado como barra). kind: 0 nivel (relleno desde la
    // izquierda), 1 atenuación (relleno lleno con 0 = más fuerte: TL), 2 bipolar (desde el centro), 3 vertical (registros
    // del ANS, sin texto). Texto: el valor del parámetro. Hover: borde de acento; armado (la rueda ya cambia el valor), más
    // intenso
    void drawStripBar (juce::Graphics& g, juce::Rectangle<float> r, float pos, int kind, juce::Slider& slider)
    {
        const auto armed = WheelGate::armed (slider);
        slider.setScrollWheelEnabled (armed); // la rueda, solo con el mando armado (UI/WheelGate.h)
        const auto enabled = slider.isEnabled();
        g.setColour (Skin::c (0xff0b0d10));
        g.fillRoundedRectangle (r, 0.0f);
        juce::Rectangle<float> f;
        if (kind == 3)      f = r.withTop (r.getBottom() - r.getHeight() * pos);
        else if (kind == 1) f = r.withWidth (r.getWidth() * (1.0f - pos));
        else if (kind == 2)
        {
            const auto cx = r.getCentreX(), px = r.getX() + r.getWidth() * pos;
            f = juce::Rectangle<float>::leftTopRightBottom (juce::jmin (cx, px), r.getY(), juce::jmax (cx, px), r.getBottom());
        }
        else                f = r.withWidth (r.getWidth() * pos);
        g.setColour (Skin::accent().withAlpha (enabled ? 0.55f : 0.25f));
        g.fillRect (f);
        if (kind == 2)
        {
            g.setColour (Skin::white().withAlpha (0.35f));
            g.drawVerticalLine (juce::roundToInt (r.getCentreX()), r.getY(), r.getBottom());
        }
        if (kind != 3)
        {
            g.setFont (juce::FontOptions (12.0f));
            g.setColour (Skin::white().withAlpha (enabled ? 0.92f : 0.5f));
            g.drawFittedText (slider.getTextFromValue (slider.getValue()), r.toNearestInt().reduced (3, 0), juce::Justification::centred, 1, 0.7f);
        }
        if (enabled && (armed || slider.isMouseOverOrDragging (true)))
        {
            g.setColour (Skin::accent().withAlpha (armed ? 0.9f : 0.45f));
            g.drawRoundedRectangle (r.reduced (0.5f), 0.0f, armed ? 1.5f : 1.0f);
        }
    }

    // Fader de consola (vertical u horizontal; otros estilos, V4): escala de 11 marcas a cada lado (cada 10 %, más largas en
    // 0, 50 y 100 %), ranura hundida de 3 px con el relleno de valor, y tapa de 18 px con dos caras talladas hacia la línea
    // central (la que mira a la luz, clara; la otra, oscura) y sombra proyectada hacia abajo. La tapa cabe en el recorrido:
    // JUCE deja getSliderThumbRadius (12 px en V4) en cada extremo y media tapa son 9 px
    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos, float minSliderPos,
                           float maxSliderPos, juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        const auto armed = WheelGate::armed (slider);
        slider.setScrollWheelEnabled (armed); // la rueda, solo con el mando armado (UI/WheelGate.h)
        if (style != juce::Slider::LinearVertical && style != juce::Slider::LinearHorizontal)
        {
            LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
            // Barras (LinearBar: tira SIGNAL, ANS): hover = borde de acento; armado (la rueda ya cambia el valor), más intenso
            if (slider.isEnabled() && (armed || slider.isMouseOverOrDragging (true)))
            {
                g.setColour (Skin::accent().withAlpha (armed ? 0.9f : 0.45f));
                g.drawRect (juce::Rectangle<int> (x, y, width, height).toFloat().reduced (0.5f), armed ? 1.5f : 1.0f);
            }
            return;
        }
        const auto vertical = style == juce::Slider::LinearVertical;
        const auto enabled = slider.isEnabled();
        const auto area = juce::Rectangle<int> (x, y, width, height).toFloat();
        const auto p0 = (float) slider.getPositionOfValue (slider.getMinimum()), p1 = (float) slider.getPositionOfValue (slider.getMaximum());
        // Escala: marcas a ambos lados de la ranura, a 5 px de su eje
        const auto mid = vertical ? area.getCentreX() : area.getCentreY();
        for (int k = 0; k <= 10; ++k)
        {
            const auto pos = p0 + (p1 - p0) * (float) k / 10.0f;
            const auto len = (k % 5 == 0) ? 5.0f : 3.0f;
            g.setColour (juce::Colours::white.withAlpha (k % 5 == 0 ? 0.30f : 0.16f));
            for (int side = -1; side <= 1; side += 2)
            {
                const auto a = mid + (float) side * 5.0f, b = a + (float) side * len;
                if (vertical) g.drawLine (a, pos, b, pos, 1.0f);
                else          g.drawLine (pos, a, pos, b, 1.0f);
            }
        }
        // Ranura hundida: fondo casi negro, sombra interior arriba y luz abajo
        const auto grooveW = 3.0f;
        const auto groove = vertical ? juce::Rectangle<float> (mid - grooveW * 0.5f, area.getY(), grooveW, area.getHeight())
                                     : juce::Rectangle<float> (area.getX(), mid - grooveW * 0.5f, area.getWidth(), grooveW);
        g.setColour (juce::Colour (0xff07090b));
        g.fillRoundedRectangle (groove.expanded (1.0f), 0.0f);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawRoundedRectangle (groove.expanded (1.0f).translated (0.0f, -0.5f), 0.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawRoundedRectangle (groove.expanded (1.5f).translated (0.0f, 0.8f), 0.0f, 0.8f);
        if (enabled) // relleno desde el mínimo, dentro de la ranura
        {
            const auto fill = vertical ? groove.withTop (sliderPos) : groove.withRight (sliderPos);
            g.setColour (Skin::accent().withAlpha (0.25f)); // halo
            g.fillRoundedRectangle (fill.expanded (2.0f), 0.0f);
            g.setColour (Skin::accent());
            g.fillRoundedRectangle (fill.reduced (vertical ? 0.5f : 0.0f, vertical ? 0.0f : 0.5f), 0.0f);
        }
        if (enabled && slider.getProperties().contains ("presetPos")) // valor del preset cargado: raya clara que cruza la ranura
        {
            const auto pp = p0 + (p1 - p0) * (float) (double) slider.getProperties()["presetPos"];
            const auto tick = vertical ? juce::Line<float> (mid - 7.0f, pp, mid + 7.0f, pp) : juce::Line<float> (pp, mid - 7.0f, pp, mid + 7.0f);
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.drawLine (tick, 3.0f);
            g.setColour (Skin::white().withAlpha (0.9f));
            g.drawLine (tick, 1.4f);
        }
        // Tapa
        const auto across = juce::jmin ((vertical ? area.getWidth() : area.getHeight()) * 0.85f, 26.0f);
        const auto along = 18.0f;
        const auto cap = juce::Rectangle<float> (vertical ? across : along, vertical ? along : across)
                             .withCentre (vertical ? juce::Point<float> { mid, sliderPos } : juce::Point<float> { sliderPos, mid });
        {
            juce::Path shape;
            shape.addRoundedRectangle (cap, 0.0f);
            if (enabled && (armed || slider.isMouseOverOrDragging (true))) // hover: halo del acento alrededor de la tapa
            {
                g.setColour (Skin::accent().withAlpha (armed ? 0.45f : 0.22f));
                g.fillRoundedRectangle (cap.expanded (armed ? 4.0f : 3.0f), 0.0f);
                if (armed)
                {
                    g.setColour (Skin::accent().withAlpha (0.8f));
                    g.drawRoundedRectangle (cap.expanded (4.0f), 0.0f, 1.0f);
                }
            }
            juce::DropShadow (juce::Colours::black.withAlpha (0.7f), 6, { 0, 4 }).drawForPath (g, shape); // proyectada
            g.setColour (juce::Colours::black.withAlpha (0.55f)); // de contacto
            g.fillRoundedRectangle (cap.translated (0.0f, 1.2f).expanded (0.6f), 0.0f);
        }
        const auto mat = Skin::material(); // material del skin (Skin::material)
        const auto light = mat == Skin::Material::aluminium, topaz = mat == Skin::Material::topaz, bake = mat == Skin::Material::bakelite;
        g.setGradientFill (juce::ColourGradient (juce::Colour (light ? 0xffd2d7dc : topaz ? 0xffc0802a : bake ? 0xff2c2b29 : 0xff4d535b), cap.getX(), cap.getY(),
                                                 juce::Colour (light ? 0xff7c838b : topaz ? 0xff3a1a04 : bake ? 0xff050505 : 0xff1a1d21), cap.getX(), cap.getBottom(), false));
        g.fillRoundedRectangle (cap, 0.0f);
        // Caras talladas: mitad hacia la luz (arriba, o izquierda en horizontal) clara y la otra oscura, cada una con
        // degradado hacia la línea central (el fondo del tallado)
        const auto inner = cap.reduced (1.5f);
        auto firstHalf = inner, secondHalf = inner;
        if (vertical) { firstHalf = inner.withBottom (inner.getCentreY()); secondHalf = inner.withTop (inner.getCentreY()); }
        else          { firstHalf = inner.withRight (inner.getCentreX()); secondHalf = inner.withLeft (inner.getCentreX()); }
        const auto grad = [vertical] (juce::Rectangle<float> r, juce::Colour from, juce::Colour to, bool towardsEnd)
        {
            const auto a = towardsEnd ? r.getTopLeft() : (vertical ? r.getBottomLeft() : r.getTopRight());
            const auto b = towardsEnd ? (vertical ? r.getBottomLeft() : r.getTopRight()) : r.getTopLeft();
            return juce::ColourGradient (from, a, to, b, false);
        };
        g.setGradientFill (grad (firstHalf, juce::Colour (light ? 0xfff4f6f8 : topaz ? 0xfff8d68e : bake ? 0xff55524d : 0xff8a919a),
                                 juce::Colour (light ? 0xffb4bac1 : topaz ? 0xffb06a18 : bake ? 0xff1c1b19 : 0xff50565e), true));
        g.fillRoundedRectangle (firstHalf, 0.0f);
        // Topacio: la cara de sombra se enciende hacia el fondo del tallado (la luz atraviesa la gema)
        g.setGradientFill (grad (secondHalf, juce::Colour (light ? 0xff9ba1a8 : topaz ? 0xffe09a36 : bake ? 0xff141312 : 0xff3a3f46),
                                 juce::Colour (light ? 0xff767d85 : topaz ? 0xff5a2a06 : bake ? 0xff060606 : 0xff23272c), false));
        g.fillRoundedRectangle (secondHalf, 0.0f);
        // Luz en el canto superior y contorno
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.drawHorizontalLine (juce::roundToInt (cap.getY() + 0.5f), cap.getX() + 2.5f, cap.getRight() - 2.5f);
        g.setColour (bake ? juce::Colour (0xff6a655d) : juce::Colours::black.withAlpha (0.75f)); // baquelita: canto gris cálido
        g.drawRoundedRectangle (cap, 0.0f, 0.9f);
        // Línea central: surco oscuro con el trazo blanco
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        if (vertical) g.fillRect (juce::Rectangle<float> (inner.getWidth(), 2.4f).withCentre (cap.getCentre()));
        else          g.fillRect (juce::Rectangle<float> (2.4f, inner.getHeight()).withCentre (cap.getCentre()));
        g.setColour ((light ? juce::Colour (0xff15181b) : topaz ? juce::Colour (0xfffff3dc) : juce::Colours::white)
                     .withAlpha (enabled ? 0.92f : 0.45f)); // aluminio: trazo negro
        if (vertical) g.fillRect (juce::Rectangle<float> (inner.getWidth() - 2.0f, 1.0f).withCentre (cap.getCentre()));
        else          g.fillRect (juce::Rectangle<float> (1.0f, inner.getHeight() - 2.0f).withCentre (cap.getCentre()));
    }

    // On/off de los diálogos de opciones (Section::switchToggles): la palanca, con ON arriba y OFF abajo
    static void drawLeverSwitch (juce::Graphics& g, juce::ToggleButton& b, bool highlighted)
    {
        drawLever (g, b.getLocalBounds().toFloat(), b.getToggleState(), b.isEnabled(), highlighted, "ON", "OFF");
    }

    // Botón de texto (Edit..., VCA...): el fondo de LookAndFeel_V4 con esquinas rectas (V4 redondea 6 px)
    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour, bool highlighted, bool down) override
    {
        const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f, 0.5f);
        auto base = backgroundColour.withMultipliedSaturation (button.hasKeyboardFocus (true) ? 1.3f : 0.9f)
                                    .withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.5f);
        if (down || highlighted)
            base = base.contrasting (down ? 0.2f : 0.05f);
        g.setColour (base);
        g.fillRect (bounds);
        g.setColour (button.findColour (juce::ComboBox::outlineColourId));
        g.drawRect (bounds, 1.0f);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool down) override
    {
        if (b.getProperties()["classicSwitch"])
            return drawLeverSwitch (g, b, highlighted || down);
        const auto r = b.getLocalBounds().toFloat();
        const auto d = juce::jmin (12.0f, r.getHeight() - 6.0f);
        const auto led = juce::Rectangle<float> (d, d).withCentre ({ r.getX() + 4.0f + d * 0.5f, r.getCentreY() });
        const auto on = b.getToggleState();

        // Phosphor Green, Amber y Vintage: el LED va engastado en un bisel (aluminio claro, topacio o cromado), de luz arriba
        // a la izquierda
        if (const auto mat = Skin::material(); mat != Skin::Material::darkMetal)
        {
            const auto bezel = led.expanded (2.2f);
            const auto topaz = mat == Skin::Material::topaz; // aluminio y baquelita: bisel cromado
            g.setGradientFill (juce::ColourGradient (juce::Colour (topaz ? 0xfff2c470 : 0xffeef1f4), bezel.getX(), bezel.getY(),
                                                     juce::Colour (topaz ? 0xff4a2205 : 0xff6f767e), bezel.getRight(), bezel.getBottom(), false));
            g.fillEllipse (bezel);
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.drawEllipse (bezel, 0.8f);
        }
        // LED rojo fijo: no sigue el skin (el contraste del rojo sobre los skins monocromos); halo o, en el crema, casquillo
        Skin::ledBack (g, led, on, juce::Colour (0xffff3030), 0.35f, 3.0f);
        g.setGradientFill (juce::ColourGradient (on ? juce::Colour (0xffff8a80) : juce::Colour (0xff5a1e1e),
                                                 led.getX() + d * 0.3f, led.getY() + d * 0.3f,
                                                 on ? juce::Colour (0xffd01010) : juce::Colour (0xff2a0c0c),
                                                 led.getRight(), led.getBottom(), true));
        g.fillEllipse (led);
        g.setColour (Skin::black().withAlpha (0.6f));
        g.drawEllipse (led, 1.0f);

        g.setColour (b.findColour (juce::ToggleButton::textColourId).withAlpha (b.isEnabled() ? (highlighted || down ? 1.0f : 0.85f) : 0.4f));
        g.setFont (juce::FontOptions (14.0f));
        g.drawFittedText (b.getButtonText(), r.withTrimmedLeft (d + 10.0f).toNearestInt(), juce::Justification::centredLeft, 1);
    }

    // Marco de sección como panel en relieve (antes, la línea de 1 px de V4 cortada por el título): sombra proyectada hacia
    // abajo, cara con degradado vertical del skin (Skin::panelFace; en Brushed Metal, con vetas y un brillo diagonal de
    // metal pulido), banda de título de 19 px algo más clara, chaflán claro 1 px por dentro del canto, luz en el canto
    // superior y contorno oscuro; dos tornillos en las esquinas de la banda y el título tras el izquierdo. Todo dentro de los límites del componente: 1,5 px de margen y 5 px de sombra abajo
    // (el borde inferior del panel coincide con el de los displays a ras, Section::resized). La sombra son 5 capas
    // apiladas y no un desenfoque: el marco se repinta bajo cada perilla que cambia y DropShadow difuminaría el panel entero
    void drawGroupComponentOutline (juce::Graphics& g, int width, int height, const juce::String& text,
                                    const juce::Justification&, juce::GroupComponent& group) override
    {
        // Unión de bloques (propiedades de la sección dueña): joinBottom, el canto de abajo pegado al bloque de debajo (las
        // pestañas de Osc 1 sobre el Complex, LFO 1 y LFO 2 sobre el patch); joinTop, el de arriba; joinLeft / joinRight, los
        // laterales (LFO 1 junto a LFO 2). En el canto unido: la tarjeta hasta el borde, sin sombra, filos ni tornillos, y una
        // línea grabada de subdivisión (la del marco MOD) en los cantos de arriba e izquierdo (cada junta se pinta una vez): un
        // solo panel con zonas serigrafiadas, no paneles sueltos
        const auto* owner = group.getParentComponent();
        const auto joined = [owner] (const char* side) { return owner != nullptr && owner->getProperties().contains (side); };
        const auto joinTop = joined ("joinTop"), joinBottom = joined ("joinBottom"), joinLeft = joined ("joinLeft"), joinRight = joined ("joinRight");
        auto card = juce::Rectangle<float> ((float) width, (float) height).reduced (1.5f).withTrimmedBottom (3.5f);
        const auto titleHeight = joined ("tallTitle") ? 25.0f : 19.0f; // alta: lleva controles (Section::withControlsInTitle)
        if (joinTop)    card.setTop (0.0f);
        if (joinBottom) card.setBottom ((float) height);
        if (joinLeft)   card.setLeft (0.0f);
        if (joinRight)  card.setRight ((float) width);
        constexpr float radius = 0.0f; // esquinas rectas (antes 7 px)
        const auto shapeOf = [joinTop, joinBottom, joinLeft, joinRight] (juce::Rectangle<float> rc, float rad)
        {
            juce::ignoreUnused (rad); // esquinas rectas en toda la UI
            juce::Path p;
            p.addRoundedRectangle (rc.getX(), rc.getY(), rc.getWidth(), rc.getHeight(), 0.0f, 0.0f, ! joinTop && ! joinLeft, ! joinTop && ! joinRight,
                                   ! joinBottom && ! joinLeft, ! joinBottom && ! joinRight);
            return p;
        };
        const auto cardShape = shapeOf (card, radius);
        // Trazo del contorno y del chaflán sin el canto unido (recorte de 2 px en ese lado: el chaflán va a 1,1-1,9 px)
        const auto outlineClip = card.expanded (2.0f).withTrimmedTop (joinTop ? 4.0f : 0.0f).withTrimmedBottom (joinBottom ? 4.0f : 0.0f)
                                     .withTrimmedLeft (joinLeft ? 4.0f : 0.0f).withTrimmedRight (joinRight ? 4.0f : 0.0f).toNearestInt();
        const auto edgeX0 = card.getX() + (joinLeft ? 0.0f : radius), edgeX1 = card.getRight() - (joinRight ? 0.0f : radius);
        for (int k = joinBottom ? 0 : 5; k >= 1; --k) // capa k: 0,9·k px más abajo, 0,3·k px más ancha, 9 % de negro (acumulado ≈ 38 %)
        {
            g.setColour (juce::Colours::black.withAlpha (0.09f));
            g.fillRoundedRectangle (card.translated (0.0f, 0.9f * (float) k).expanded (0.3f * (float) k, 0.0f), 0.0f);
        }
        g.setColour (juce::Colours::black.withAlpha (joinBottom ? 0.0f : 0.3f)); // de contacto
        g.fillPath (shapeOf (card.translated (0.0f, 0.8f), radius));
        const auto face = Skin::panelFace();
        g.setGradientFill (juce::ColourGradient (face.top.withAlpha (0.94f), 0.0f, card.getY(), face.bottom.withAlpha (0.94f), 0.0f, card.getBottom(), false));
        g.fillPath (cardShape);
        if (Skin::current() == Skin::metal)
        {
            // Vetas del cepillado (las del fondo de ventana) y brillo de metal pulido: banda diagonal blanca al 12 % en el
            // 40 % del recorrido de la esquina superior izquierda a la inferior derecha
            g.setTiledImageFill (Skin::brushedTile(), 0, 0, 1.0f);
            g.fillPath (cardShape);
            juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.0f), card.getTopLeft(), juce::Colours::white.withAlpha (0.0f), card.getBottomRight(), false);
            sheen.addColour (0.4, juce::Colours::white.withAlpha (0.12f));
            g.setGradientFill (sheen);
            g.fillPath (cardShape);
        }
        if (Skin::current() == Skin::vintage)
        {
            // Placa de aluminio anodizado en negro: vetas del cepillado (las de Brushed Metal, que sobre el grafito quedan
            // en ±5 % de luz) y un brillo diagonal tenue (blanco al 6 % en el 35 % del recorrido), más suave que el pulido de metal
            g.setTiledImageFill (Skin::brushedTile(), 0, 0, 1.0f);
            g.fillPath (cardShape);
            juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.0f), card.getTopLeft(), juce::Colours::white.withAlpha (0.0f), card.getBottomRight(), false);
            sheen.addColour (0.35, juce::Colours::white.withAlpha (0.06f));
            g.setGradientFill (sheen);
            g.fillPath (cardShape);
            // Filete de aluminio cepillado en el canto superior (1,5 px, entre los radios de las esquinas; sombra de 0,8 px
            // debajo), como el de los paneles de módulos de finales de los 60. En el canto y no bajo la banda de título: los
            // controles de cabecera empiezan a 20 px (Section::resized) y una línea bajo la banda de título los cruzaba
            const auto y = card.getY() + 0.8f;
            const auto x0 = edgeX0, x1 = edgeX1;
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd2d5d9), x0, y, juce::Colour (0xff8a8e93), x1, y, false));
            g.fillRect (juce::Rectangle<float> (x0, y, x1 - x0, 1.5f));
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.fillRect (juce::Rectangle<float> (x0, y + 1.5f, x1 - x0, 0.8f));
        }
        {
            juce::Graphics::ScopedSaveState state (g);
            g.reduceClipRegion (card.withHeight (titleHeight).toNearestInt());
            g.setColour (juce::Colours::white.withAlpha (0.035f));
            g.fillPath (cardShape);
        }
        g.setColour (juce::Colours::white.withAlpha (joinTop ? 0.0f : 0.10f));
        g.drawHorizontalLine (juce::roundToInt (card.getY() + 1.0f), edgeX0, edgeX1);
        // Chaflán: línea clara 1 px por dentro del canto, de 14 % arriba a nada abajo
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.14f), 0.0f, card.getY(), juce::Colours::white.withAlpha (0.0f), 0.0f, card.getBottom(), false));
        {
            juce::Graphics::ScopedSaveState state (g);
            g.reduceClipRegion (outlineClip);
            g.strokePath (shapeOf (card.reduced (1.5f), radius - 1.5f), juce::PathStrokeType (0.8f));
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.strokePath (cardShape, juce::PathStrokeType (1.0f));
        }
        // Tornillos de cabeza ranurada (Ø 7 px) en las esquinas de la banda de título, con la ranura a 35° y -20°. Acero
        // blanco azulado en todos los skins (sin Skin::c), como el cuerpo de las perillas
        for (const auto [cx, slot] : { std::pair<float, float> { card.getX() + 9.5f, 0.61f }, { card.getRight() - 9.5f, -0.35f } })
        {
            if (joinTop || (cx < card.getCentreX() && joinLeft) || (cx > card.getCentreX() && joinRight))
                continue; // sin tornillo en el canto unido (ni en la banda de una zona que cuelga de otra)
            const auto head = juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ cx, card.getY() + 0.5f * titleHeight });
            g.setColour (juce::Colours::black.withAlpha (0.45f)); // avellanado: sombra arriba, luz abajo
            g.fillEllipse (head.expanded (1.0f).translated (0.0f, -0.4f));
            g.setColour (juce::Colours::white.withAlpha (0.12f));
            g.drawEllipse (head.expanded (0.8f).translated (0.0f, 0.5f), 0.6f);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe8f0fa), head.getX() + 1.5f, head.getY() + 1.0f, juce::Colour (0xff66778c), head.getRight(), head.getBottom(), true));
            g.fillEllipse (head);
            const juce::Point<float> d { 2.6f * std::cos (slot), 2.6f * std::sin (slot) };
            g.setColour (juce::Colours::black.withAlpha (0.7f));
            g.drawLine ({ head.getCentre() - d, head.getCentre() + d }, 1.2f);
            g.setColour (juce::Colours::white.withAlpha (0.25f));
            g.drawLine ({ head.getCentre() - d + juce::Point<float> { 0.0f, 0.8f }, head.getCentre() + d + juce::Point<float> { 0.0f, 0.8f } }, 0.5f);
        }
        // Subdivisión: línea negra de 1,3 px con un filo claro de 1 px abajo a la derecha (grabada, como el marco MOD)
        if (joinTop || joinLeft)
        {
            juce::Path seam;
            if (joinTop)
            {
                seam.startNewSubPath (card.getX() + (joinLeft ? 0.0f : 1.0f), 0.7f);
                seam.lineTo (card.getRight() - (joinRight ? 0.0f : 1.0f), 0.7f);
            }
            if (joinLeft)
            {
                seam.startNewSubPath (0.7f, card.getY());
                seam.lineTo (0.7f, card.getBottom() - (joinBottom ? 0.0f : 1.0f));
            }
            g.setColour (juce::Colours::white.withAlpha (0.10f));
            g.strokePath (seam, juce::PathStrokeType (1.0f), juce::AffineTransform::translation (0.8f, 0.8f));
            g.setColour (juce::Colours::black.withAlpha (0.85f));
            g.strokePath (seam, juce::PathStrokeType (1.3f));
        }
        if (text.isNotEmpty())
        {
            g.setColour (group.findColour (juce::GroupComponent::textColourId).withAlpha (group.isEnabled() ? 0.95f : 0.45f));
            g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
            g.drawText (text, card.withHeight (titleHeight).withTrimmedLeft (19.0f).toNearestInt(), juce::Justification::centredLeft, true);
        }
        // Glifo del módulo (Section::withGlyph) en la banda del título, antes del tornillo de la derecha, si cabe tras el título
        if (owner != nullptr && owner->getProperties().contains ("fxGlyph"))
        {
            const auto titleW = juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)), text);
            const auto x = card.getRight() - 9.5f - 12.0f - 54.0f;
            if (x > card.getX() + 19.0f + titleW + 12.0f)
                FxDeco::glyph (g, owner->getProperties()["fxGlyph"].toString(), { x, card.getY() + 2.5f });
        }
    }

    // Desplegable de forma de onda (propiedad waveGlyphs, WaveGlyph::decorate): icono de la opción elegida a la izquierda
    // del texto, en una franja de 30 px
    void drawComboBox (juce::Graphics& g, int width, int height, bool down, int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override
    {
        if (phosphorStyle (box)) // pantalla oscura con borde y flecha de fósforo: todos salvo los marcados "classic"
        {
            const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (1.0f);
            const auto lcd = Skin::mono() ? Skin::ramp().bg : juce::Colour (0xff03080c);
            g.setColour (lcd);
            g.fillRoundedRectangle (r, 0.0f);
            g.setColour (Skin::trace().withAlpha (box.isEnabled() ? (down ? 0.9f : 0.45f) : 0.2f));
            g.drawRoundedRectangle (r, 0.0f, height >= 40 ? 1.5f : 1.0f);
            const auto aw = juce::jmax (8.0f, (float) height * 0.25f), ah = juce::jmax (5.0f, (float) height * 0.14f);
            const auto a = juce::Rectangle<float> (aw, ah).withCentre ({ (float) width - (float) phosphorArrowWidth (height) * 0.46f, (float) height * 0.5f });
            juce::Path arrow;
            arrow.addTriangle (a.getX(), a.getY(), a.getRight(), a.getY(), a.getCentreX(), a.getBottom());
            g.setColour (Skin::trace().withAlpha (box.isEnabled() ? 0.85f : 0.3f));
            g.fillPath (arrow);
            if (box.getProperties().contains ("waveGlyphs")) // icono de la forma de onda, en el color del texto
                WaveGlyph::draw (g, box.getText(), juce::Rectangle<float> ((float) phosphorPad (height), 0.0f, 22.0f, (float) height)
                                                     .reduced (0.0f, (float) height * 0.3f),
                                 Skin::trace().withMultipliedAlpha (box.isEnabled() ? 1.0f : 0.4f));
            return;
        }
        // Clásico: el de LookAndFeel_V4 con esquinas rectas (V4 redondea 3 px): caja, contorno de 1 px y flecha en V
        {
            const auto boxBounds = juce::Rectangle<int> (0, 0, width, height).toFloat();
            g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
            g.fillRect (boxBounds);
            g.setColour (box.findColour (juce::ComboBox::outlineColourId));
            g.drawRect (boxBounds.reduced (0.5f, 0.5f), 1.0f);
            const juce::Rectangle<int> arrowZone (width - 30, 0, 20, height);
            juce::Path path;
            path.startNewSubPath ((float) arrowZone.getX() + 3.0f, (float) arrowZone.getCentreY() - 2.0f);
            path.lineTo ((float) arrowZone.getCentreX(), (float) arrowZone.getCentreY() + 3.0f);
            path.lineTo ((float) arrowZone.getRight() - 3.0f, (float) arrowZone.getCentreY() - 2.0f);
            g.setColour (box.findColour (juce::ComboBox::arrowColourId).withAlpha (box.isEnabled() ? 0.9f : 0.2f));
            g.strokePath (path, juce::PathStrokeType (2.0f));
            juce::ignoreUnused (down, buttonX, buttonY, buttonW, buttonH);
        }
        if (box.getProperties().contains ("waveGlyphs"))
            WaveGlyph::draw (g, box.getText(), juce::Rectangle<float> (7.0f, 0.0f, 22.0f, (float) height).reduced (0.0f, (float) height * 0.3f),
                             Skin::accent().withMultipliedAlpha (box.isEnabled() ? 1.0f : 0.4f));
    }

    // Todos los desplegables tienen aspecto de pantalla de fósforo salvo los marcados con la propiedad "classic" (barra
    // superior y barra de escala)
    static bool phosphorStyle (const juce::Component& c) { return ! c.getProperties().contains ("classic"); }

    // Desplegable de fósforo: margen izquierdo y franja de la flecha, proporcionales al alto (56 px -> 12 y 50 px; 24 px -> 5 y 22)
    static int phosphorPad (int height) { return juce::jmax (5, juce::roundToInt ((float) height * 0.21f)); }
    static int phosphorArrowWidth (int height) { return juce::jmax (20, juce::roundToInt ((float) height * 0.9f)); }

    juce::Font getComboBoxFont (juce::ComboBox& box) override
    {
        if (phosphorStyle (box))
        {
            // 0,54 del alto (11 px como mínimo). En las listas grandes (40 px o más), reducida para que el nombre más largo quepa entre el margen y
            // la flecha; en las de cabecera (24 px, 13 px de letra) no: un nombre largo se estrecha o se corta (drawLabel)
            juce::Font font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), juce::jmax (11.0f, (float) box.getHeight() * 0.54f),
                                                juce::Font::plain));
            if (box.getHeight() < 40)
                return font;
            float widest = 1.0f;
            for (int i = 0; i < box.getNumItems(); ++i)
                widest = juce::jmax (widest, juce::GlyphArrangement::getStringWidth (font, box.getItemText (i)));
            const auto avail = (float) (box.getWidth() - phosphorPad (box.getHeight()) - phosphorArrowWidth (box.getHeight()));
            if (widest > avail && avail > 0.0f)
                font = font.withHeight (juce::jmax (12.0f, font.getHeight() * avail / widest));
            return font;
        }
        return LookAndFeel_V4::getComboBoxFont (box);
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        if (phosphorStyle (box))
        {
            const auto pad = phosphorPad (box.getHeight()) + (box.getProperties().contains ("waveGlyphs") ? 26 : 0); // tras el icono
            label.setBounds (pad, 1, box.getWidth() - pad - phosphorArrowWidth (box.getHeight()), box.getHeight() - 2);
            label.setFont (getComboBoxFont (box));
            return;
        }
        LookAndFeel_V4::positionComboBoxText (box, label);
        if (box.getProperties().contains ("waveGlyphs"))
            label.setBounds (label.getBounds().withTrimmedLeft (28));
    }

    // Texto sin selección ("(none saved)", "Load a .syx"...) en un desplegable de fósforo: el de V2 usa
    // ComboBox::textColourId al 50 %, que en los skins claros es tinta oscura sobre la pantalla negra (ilegible). Aquí, el
    // trazo de fósforo atenuado al 55 % (como el texto de las opciones, drawLabel), en el sitio de la etiqueta
    void drawComboBoxTextWhenNothingSelected (juce::Graphics& g, juce::ComboBox& box, juce::Label& label) override
    {
        if (! phosphorStyle (box))
            return LookAndFeel_V4::drawComboBoxTextWhenNothingSelected (g, box, label);
        g.setColour (Skin::trace().withMultipliedAlpha (box.isEnabled() ? 0.55f : 0.3f));
        g.setFont (label.getFont());
        g.drawFittedText (box.getTextWhenNothingSelected(), label.getBounds(), juce::Justification::centredLeft, 1, 0.8f);
    }

    // Opción de menú con icono (formas de onda): franja de 34 px para el icono en vez del cuadrado de una línea de V4, y la
    // opción elegida con el texto en el acento (el icono ocupa el sitio de la marca). Sin icono, como V4
    void drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted,
                            bool isTicked, bool hasSubMenu, const juce::String& text, const juce::String& shortcutKeyText,
                            const juce::Drawable* icon, const juce::Colour* textColour) override
    {
        if (icon == nullptr || isSeparator)
        {
            LookAndFeel_V4::drawPopupMenuItem (g, area, isSeparator, isActive, isHighlighted, isTicked, hasSubMenu, text, shortcutKeyText, icon, textColour);
            return;
        }
        auto r = area.reduced (1);
        if (isHighlighted && isActive)
        {
            g.setColour (findColour (juce::PopupMenu::highlightedBackgroundColourId));
            g.fillRect (r);
        }
        icon->drawWithin (g, r.removeFromLeft (34).reduced (5, 0).toFloat().reduced (0.0f, (float) r.getHeight() * 0.22f),
                          juce::RectanglePlacement::stretchToFit, isActive ? 1.0f : 0.5f);
        auto colour = isTicked ? Skin::accent() : findColour (isHighlighted ? juce::PopupMenu::highlightedTextColourId : juce::PopupMenu::textColourId);
        g.setColour (colour.withMultipliedAlpha (isActive ? 1.0f : 0.5f));
        g.setFont (getPopupMenuFont().withHeight (juce::jmin ((float) r.getHeight() / 1.3f, 17.0f)));
        g.drawFittedText (text, r.withTrimmedRight (3), juce::Justification::centredLeft, 1);
    }

    // Caja de valor de un Slider: la de JUCE (LookAndFeel_V2::SliderLabelComp, juce_LookAndFeel_V2.cpp:1628) tiene un
    // mouseWheelMove vacío que se traga la rueda: encima de la caja, ni cambiaba el valor ni desplazaba el panel. Esta la pasa
    // al Slider (Component::mouseWheelMove), que con el mando sin armar la sube al Viewport (UI/WheelGate.h). Mismos
    // colores y ajustes que la de V4, copiados de ella
    struct WheelPassLabel final : juce::Label
    {
        std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override
        {
            return createIgnoredAccessibilityHandler (*this); // como SliderLabelComp: el Slider ya es accesible
        }
    };
    juce::Label* createSliderTextBox (juce::Slider& slider) override
    {
        std::unique_ptr<juce::Label> base (LookAndFeel_V4::createSliderTextBox (slider));
        auto* l = new WheelPassLabel();
        l->setJustificationType (base->getJustificationType());
        l->setKeyboardType (juce::TextInputTarget::decimalKeyboard);
        for (const int id : { (int) juce::Label::textColourId, (int) juce::Label::backgroundColourId, (int) juce::Label::outlineColourId,
                              (int) juce::TextEditor::textColourId, (int) juce::TextEditor::backgroundColourId,
                              (int) juce::TextEditor::outlineColourId, (int) juce::TextEditor::highlightColourId })
            if (base->isColourSpecified (id))
                l->setColour (id, base->findColour (id));
        return l;
    }

    // Caja de valor de perillas y faders: hundida (fondo oscuro, sombra interior arriba, luz abajo) en vez del contorno de V4.
    // Las demás etiquetas y la caja mientras se edita, como V4
    void drawLabel (juce::Graphics& g, juce::Label& label) override
    {
        if (auto* box = dynamic_cast<juce::ComboBox*> (label.getParentComponent());
            box != nullptr && phosphorStyle (*box) && ! label.isBeingEdited())
        {
            // Texto de fósforo con un halo tenue (el trazo de las pantallas del skin)
            const auto ink = Skin::trace().withMultipliedAlpha (box->isEnabled() ? 1.0f : 0.4f);
            g.setFont (label.getFont());
            g.setColour (ink.withAlpha (0.18f * ink.getFloatAlpha()));
            for (const auto& d : { juce::Point<int> (-1, 0), juce::Point<int> (1, 0), juce::Point<int> (0, -1), juce::Point<int> (0, 1) })
                g.drawFittedText (label.getText(), label.getLocalBounds().translated (d.x, d.y), juce::Justification::centredLeft, 1, 0.8f);
            g.setColour (ink);
            g.drawFittedText (label.getText(), label.getLocalBounds(), juce::Justification::centredLeft, 1, 0.8f);
            return;
        }
        if ((dynamic_cast<juce::Slider*> (label.getParentComponent()) == nullptr && ! label.getProperties().contains ("valueBox"))
            || label.isBeingEdited())
        {
            LookAndFeel_V4::drawLabel (g, label);
            return;
        }
        const auto r = label.getLocalBounds().toFloat().reduced (1.0f, 0.5f);
        g.setColour (juce::Colours::black.withAlpha (0.42f));
        g.fillRoundedRectangle (r, 0.0f);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawHorizontalLine (juce::roundToInt (r.getY() + 0.5f), r.getX() + 3.0f, r.getRight() - 3.0f);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawHorizontalLine (juce::roundToInt (r.getBottom() - 1.0f), r.getX() + 3.0f, r.getRight() - 3.0f);
        auto colour = label.findColour (juce::Label::textColourId).withMultipliedAlpha (label.isEnabled() ? 1.0f : 0.5f);
        if (Skin::lightSkin() && onDarkSurface (label)) // caja oscura sobre un aparato oscuro: el valor en blanco
        {
            const Skin::ScreenScope screenScope;
            colour = Skin::white().withMultipliedAlpha (label.isEnabled() ? 1.0f : 0.5f);
        }
        const auto* parent = label.getParentComponent();
        if ((label.getProperties().contains ("waveGlyphs") || (parent != nullptr && parent->getProperties().contains ("waveGlyphs")))
            && WaveGlyph::has (label.getText()))
        {
            // Elección de forma de onda: el trazo en lugar del nombre (el nombre sigue en el tooltip y en el menú Set value)
            WaveGlyph::draw (g, label.getText(), r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 8.0f, 30.0f), r.getHeight() * 0.56f), colour);
            return;
        }
        g.setColour (colour);
        g.setFont (getLabelFont (label));
        g.drawFittedText (label.getText(), r.reduced (3.0f, 0.0f).toNearestInt(), juce::Justification::centred, 1, 0.6f);
    }
};

// UI: sección con marco, interruptor On opcional, selector opcional y N controles (perillas y sliders).
// Todos los controles llevan tooltip y menú contextual de parámetro.
// ComboBox que puede mostrar el desplegable en orden alfabético sin reordenar sus items: ComboBoxAttachment trabaja con
// índices, así que el valor del parámetro no cambia. "Off" (si es el primero) se queda arriba.
// Con itemTooltips, cada opción del desplegable lleva su propio tooltip y el del control añade el de la opción elegida.
struct SortableComboBox : juce::ComboBox
{
    bool alphabetical = false;
    juce::StringArray itemTooltips; // por índice de item; vacío = sin tooltips por opción
    std::vector<int> displayOrder;  // orden del desplegable (índices de item); vacío = el de los items
    // Opciones que se ofrecen y su texto en el desplegable según el estado (p. ej. las del chip elegido). Los items no se quitan
    // del combo: el attachment traduce índice <-> valor con todos ellos
    std::function<bool (int)> itemVisible;
    std::function<juce::String (int)> itemText;
    std::function<void (int)> onPick; // el usuario eligió el item (índice) en el desplegable, antes de aplicarlo
    // Secciones con cabecera (p. ej. el origen de los ritmos): grupo de cada item (índice en groupNames; -1 = sin grupo, arriba
    // sin cabecera). Los items van por grupos y, con alphabetical, en orden alfabético dentro de cada uno
    std::function<int (int)> itemGroup;
    juce::StringArray groupNames;

    juce::String getTooltip() override
    {
        const auto base = juce::ComboBox::getTooltip();
        const auto i = getSelectedItemIndex();
        return juce::isPositiveAndBelow (i, itemTooltips.size()) && itemTooltips[i].isNotEmpty()
                   ? base + "\n\n" + getItemText (i) + ": " + itemTooltips[i] : base;
    }

    // Opción del desplegable con tooltip: dibujada con el LookAndFeel como una normal; el clic la elige (PopupMenu)
    struct TooltipItem : juce::PopupMenu::CustomComponent, juce::SettableTooltipClient
    {
        TooltipItem (const juce::String& t, const juce::String& tip, bool tick) : text (t), ticked (tick) { setTooltip (tip); }

        void getIdealSize (int& w, int& h) override { getLookAndFeel().getIdealPopupMenuItemSize (text, false, -1, w, h); }

        void paint (juce::Graphics& g) override
        {
            getLookAndFeel().drawPopupMenuItem (g, getLocalBounds(), false, true, isItemHighlighted(), ticked, false, text, {}, nullptr, nullptr);
        }

        juce::String text;
        bool ticked;
    };

    void showPopup() override
    {
        if (! alphabetical && itemTooltips.isEmpty() && displayOrder.empty() && itemVisible == nullptr && itemText == nullptr && onPick == nullptr
            && itemGroup == nullptr)
        {
            juce::ComboBox::showPopup();
            return;
        }
        std::vector<int> order;
        for (int i = 0; i < getNumItems(); ++i)
            order.push_back (i);
        if (! displayOrder.empty()) // orden dado (índices de item); los que falten, al final en su orden
        {
            order = displayOrder;
            for (int i = 0; i < getNumItems(); ++i)
                if (std::find (order.begin(), order.end(), i) == order.end())
                    order.push_back (i);
            order.erase (std::remove_if (order.begin(), order.end(), [this] (int i) { return ! juce::isPositiveAndBelow (i, getNumItems()); }),
                         order.end());
        }
        const auto first = getNumItems() > 0 && getItemText (0) == "Off" ? 1 : 0;
        // Las ranuras de usuario ("User N") van al final, en su orden, detrás de las de fábrica ya ordenadas
        const auto isUser = [this] (int i) { return getItemText (i).startsWith ("User "); };
        if (alphabetical)
            std::stable_sort (order.begin() + first, order.end(), [this, &isUser] (int a, int b)
                              {
                                  if (isUser (a) != isUser (b)) return isUser (b);
                                  return ! isUser (a) && getItemText (a).compareNatural (getItemText (b)) < 0;
                              });
        if (itemGroup != nullptr) // estable: conserva el orden anterior dentro de cada grupo
            std::stable_sort (order.begin(), order.end(), [this] (int a, int b) { return itemGroup (a) < itemGroup (b); });
        juce::PopupMenu m;
        auto shownGroup = -1;
        for (const auto i : order)
        {
            if (itemVisible != nullptr && ! itemVisible (i))
                continue;
            if (itemGroup != nullptr)
                if (const auto grp = itemGroup (i); grp != shownGroup)
                {
                    shownGroup = grp;
                    if (juce::isPositiveAndBelow (grp, groupNames.size()))
                        m.addSectionHeader (groupNames[grp]);
                }
            const auto ticked = getItemId (i) == getSelectedId();
            const auto shownText = itemText != nullptr ? itemText (i) : getItemText (i);
            if (juce::isPositiveAndBelow (i, itemTooltips.size()) && itemTooltips[i].isNotEmpty())
                m.addCustomItem (getItemId (i), std::make_unique<TooltipItem> (shownText, itemTooltips[i], ticked), nullptr, shownText);
            else // deshabilitado (setItemEnabled): atenuado y no se puede elegir
                m.addItem (getItemId (i), shownText, isItemEnabled (getItemId (i)), ticked);
        }
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth())
                                                   .withItemThatMustBeVisible (getSelectedId()),
                         [safe = SafePointer<SortableComboBox> (this)] (int id)
                         {
                             if (safe == nullptr)
                                 return;
                             // hidePopup() limpia ComboBox::menuActive (lo activa showPopupIfNotActive). Sin esto, tras el
                             // primer despliegue el combo ignoraba clics y rueda hasta reiniciar (juce_ComboBox.cpp:495, 604)
                             safe->hidePopup();
                             if (id != 0 && safe->onPick != nullptr)
                                 safe->onPick (safe->indexOfItemId (id));
                             if (id != 0)
                                 safe->setSelectedId (id);
                         });
    }
};

// Desplegable unido a un parámetro de elección en el que la elección del usuario llama a onPick (p. ej. cargar el preset
// representativo de un motor) además de escribir el parámetro. Los cambios externos (preset, host, automatización,
// MIDI Learn, Reset) solo actualizan el desplegable, sin onPick: así cargar un preset no encadena otra carga.
struct PickComboAttachment
{
    PickComboAttachment (juce::RangedAudioParameter& p, juce::ComboBox& c, std::function<void (int)> onPick)
        : combo (c), pick (std::move (onPick)),
          attachment (p, [this] (float v) { combo.setSelectedId (juce::roundToInt (v) + 1, juce::dontSendNotification); })
    {
        // Por id (índice del parámetro + 1), no por posición: el desplegable puede tener otro orden y cabeceras
        combo.onChange = [this]
        {
            const auto id = combo.getSelectedId();
            if (id <= 0)
                return;
            attachment.setValueAsCompleteGesture ((float) (id - 1));
            pick (id - 1);
        };
        attachment.sendInitialUpdate();
    }

    ~PickComboAttachment() { combo.onChange = nullptr; }

    juce::ComboBox& combo;
    std::function<void (int)> pick;
    juce::ParameterAttachment attachment;
};

// Selector segmentado de un parámetro de elección (2-6 opciones): una fila de teclas que se excluyen entre sí, como los
// botones Chorus I / II del Juno-60 o el conmutador de velocidad de un Leslie. Un clic elige; la elegida va hundida, con su
// LED rojo encendido (función activa). Clic derecho: el menú de siempre (MIDI Learn, Set value, Reset). Rótulos cortos propios
// (labels) o, si no se dan, el texto de cada opción
struct SegmentedChoice : juce::Component, juce::SettableTooltipClient
{
    SegmentedChoice (APVTS& s, const juce::String& id, juce::StringArray shortLabels = {})
        : param (dynamic_cast<juce::AudioParameterChoice*> (s.getParameter (id))),
          attachment (*s.getParameter (id), [this] (float v) { selected = juce::roundToInt (v); repaint(); }),
          menu (s, id, *this)
    {
        jassert (param != nullptr);
        labels = shortLabels.isEmpty() && param != nullptr ? param->choices : shortLabels;
        jassert (param == nullptr || labels.size() == param->choices.size());
        setTooltip (paramTooltip (s, id));
        attachment.sendInitialUpdate();
    }

    // Ancho que necesita: el rótulo más largo en cada tecla (13 pt, negrita) y 14 px de margen, mínimo 44 px por tecla
    int preferredWidth() const
    {
        const juce::Font f (juce::FontOptions (12.0f, juce::Font::bold));
        float widest = 0.0f;
        for (const auto& t : labels)
            widest = juce::jmax (widest, juce::GlyphArrangement::getStringWidth (f, t));
        return labels.size() * juce::jmax (44, juce::roundToInt (widest) + 18);
    }

    void paint (juce::Graphics& g) override
    {
        // Teclas de aparato (Juno-60, Leslie): oscuras con rótulo blanco en todos los skins, también sobre el crema
        const Skin::ScreenScope screenScope;
        const auto n = juce::jmax (1, labels.size());
        const auto r = getLocalBounds().toFloat().reduced (0.5f);
        const auto w = r.getWidth() / (float) n;
        g.setColour (juce::Colours::black.withAlpha (0.55f)); // ranura del panel donde van las teclas
        g.fillRoundedRectangle (r, 4.0f);
        for (int k = 0; k < n; ++k)
        {
            const auto on = k == selected;
            auto key = juce::Rectangle<float> (r.getX() + w * (float) k, r.getY(), w, r.getHeight()).reduced (1.5f);
            if (on) key = key.translated (0.0f, 1.0f); // hundida
            juce::ColourGradient body (Skin::c (on ? 0xff3a4048 : 0xff4a5059), key.getX(), key.getY(),
                                       Skin::c (on ? 0xff2c3138 : 0xff353a41), key.getX(), key.getBottom(), false);
            g.setGradientFill (body);
            g.fillRoundedRectangle (key, 3.0f);
            g.setColour (Skin::white().withAlpha (on ? 0.06f : 0.16f)); // filo de luz arriba
            g.drawLine (key.getX() + 3.0f, key.getY() + 0.8f, key.getRight() - 3.0f, key.getY() + 0.8f, 1.0f);
            // LED: rojo encendido en la elegida, apagado en las demás
            const auto led = juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ key.getX() + 8.0f, key.getCentreY() });
            g.setColour (on ? juce::Colour (0xffff3b2f) : juce::Colour (0xff4a1d1a));
            g.fillEllipse (led);
            if (on)
            {
                g.setColour (juce::Colour (0xffff3b2f).withAlpha (0.25f));
                g.fillEllipse (led.expanded (2.5f));
            }
            g.setColour (Skin::white().withAlpha (on ? 0.95f : 0.62f));
            g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
            g.drawFittedText (labels[k], key.withTrimmedLeft (13.0f).toNearestInt(), juce::Justification::centred, 1, 0.75f);
        }
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu() || ! getLocalBounds().contains (e.getPosition()) || labels.isEmpty())
            return;
        const auto k = juce::jlimit (0, labels.size() - 1, (int) ((float) e.x * (float) labels.size() / (float) juce::jmax (1, getWidth())));
        if (k != selected)
            attachment.setValueAsCompleteGesture ((float) k);
    }

    juce::AudioParameterChoice* param;
    juce::StringArray labels;
    int selected = 0;
    juce::ParameterAttachment attachment;
    ParamMenu menu;
};

// Proporción de los paneles de aparato: con el ajuste encendido (menú Options, uno para todos los proyectos) cada
// panel se queda con la suya, centrado en su módulo; apagado, llena el módulo. Solo en el hilo de mensajes
struct PanelProportions
{
    // Ancho entre alto del hueco con la ventana maximizada en una pantalla de 16:10, medido en capturas: ahí el panel
    // llena el módulo, y en las demás ventanas conserva esa forma
    static constexpr float maximized = 3.03f;

    static bool areKept() { return kept(); }

    static void keep (bool shouldKeep)
    {
        kept() = shouldKeep;
        setConfigText (key, shouldKeep ? "1" : "0");
    }

    // El hueco del panel dentro de area. proportion: ancho entre alto; 0, sin proporción propia. narrowest (px): el
    // ancho del que no baja un panel que no encoge sus mandos
    static juce::Rectangle<int> fit (juce::Rectangle<int> area, float proportion, int narrowest = 0)
    {
        if (! kept() || proportion <= 0.0f || area.isEmpty())
            return area;
        const auto wanted = juce::roundToInt ((float) area.getHeight() * proportion);
        const auto width = juce::jmin (area.getWidth(), juce::jmax (narrowest, wanted));
        const auto height = juce::jmin (area.getHeight(), juce::roundToInt ((float) width / proportion));
        return area.withSizeKeepingCentre (width, height);
    }

private:
    static constexpr const char* key = "keepPanelProportions";

    static bool& kept() // encendido si no se ha tocado; se lee una vez, no en cada recolocación
    {
        static bool isKept = configText (key) != "0";
        return isKept;
    }
};

// Panel de aparato que solo existe mientras su motor está elegido: el editor lo crea al elegir el motor (setActive (true)) y
// lo destruye al cambiar a otro (setActive (false)), con sus mandos, timers, imágenes y la memoria que Direct2D guarda para
// dibujarlo. El estado vive en los parámetros: al volver, el panel se rehace igual. 'make' construye el panel y 'setup' le
// pone las acciones que dependen del editor (se llama tras cada creación). Hace de cuerpo de la sección en su lugar
template <typename PanelType>
struct LazyPanel : juce::Component
{
    std::function<std::unique_ptr<PanelType>()> make;
    std::function<void (PanelType&)> setup;

    PanelType* get() const noexcept { return panel.get(); }

    void setActive (bool on)
    {
        if (on && panel == nullptr && make)
        {
            panel = make();
            if (setup) setup (*panel);
            addAndMakeVisible (*panel);
            panel->setBounds (getLocalBounds());
        }
        else if (! on && panel != nullptr)
            panel.reset();
    }

    void resized() override
    {
        if (panel != nullptr) panel->setBounds (getLocalBounds());
    }

private:
    std::unique_ptr<PanelType> panel;
};

// Aviso breve en una línea: negro sobre el color de acento (se lee en todos los skins, también sobre el aluminio claro).
// Sin texto no se ve; no recibe el ratón
struct NoticeBar : juce::Component
{
    NoticeBar() { setInterceptsMouseClicks (false, false); }
    static juce::Font font() { return juce::Font (juce::FontOptions (13.0f, juce::Font::bold)); }
    int idealWidth() const { return juce::roundToInt (juce::GlyphArrangement::getStringWidth (font(), text)) + 14; }
    void setText (const juce::String& t)
    {
        text = t;
        setVisible (text.isNotEmpty());
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (Skin::accent());
        g.setColour (juce::Colours::black);
        g.setFont (font());
        g.drawFittedText (text, getLocalBounds().reduced (6, 0), juce::Justification::centredLeft, 1, 0.75f);
    }
    juce::String text;
};

struct Section : juce::Component
{
    explicit Section (const juce::String& title)
    {
        group.setText (title);
        group.setInterceptsMouseClicks (false, false); // el clic derecho en el marco llega a la sección (mouseDown)
        addAndMakeVisible (group);
        modFrame.setInterceptsMouseClicks (false, false);
        addChildComponent (modFrame); // tras el marco y antes de los mandos: queda debajo de ellos
        unisonFrame.text = "UNISON";
        unisonFrame.setInterceptsMouseClicks (false, false);
        addChildComponent (unisonFrame);
        addChildComponent (notice);
    }

    // Aviso en la línea del título, a su derecha (vacío = quitarlo)
    void setNotice (const juce::String& text)
    {
        notice.setText (text);
        layoutNotice();
        notice.toFront (false);
    }
    // Donde acaba el texto del título, con su separación (px)
    int titleEnd() const
    {
        const juce::Font font (juce::FontOptions (14.0f, juce::Font::bold));
        return 19 + juce::roundToInt (juce::GlyphArrangement::getStringWidth (font, group.getText())) + 12;
    }

    // La banda del título, entre su texto y el tornillo derecho
    juce::Rectangle<int> titleControlsArea() const
    {
        constexpr int top = 3, controlHeight = 22, screwWidth = 20;
        return getLocalBounds().withTrimmedLeft (titleEnd()).withTrimmedRight (screwWidth).withY (top).withHeight (controlHeight);
    }

    void layoutNotice() { layoutNotice (titleControlsArea()); }

    void layoutNotice (juce::Rectangle<int> freeArea)
    {
        constexpr int noticeHeight = 17;
        const auto width = juce::jlimit (0, juce::jmax (0, freeArea.getWidth()), notice.idealWidth());
        const auto top = controlsInTitle ? freeArea.getCentreY() - noticeHeight / 2 : 2;
        notice.setBounds (freeArea.getX(), top, width, noticeHeight);
    }
    bool controlsInTitle = false;
    static constexpr const char* tallTitleProperty = "tallTitle";
    NoticeBar notice;

    // Clic derecho en el marco o en un hueco de la sección: "Reset <título> to preset" (o "to defaults" sin preset cargado)
    // con los parámetros de sus mandos y de sus diálogos (withResetSource)
    void mouseDown (const juce::MouseEvent& e) override
    {
        // Solo si el clic es en la propia sección (marco, título, hueco): sobre un mando o una vista con su propio menú
        // contextual, ese menú tiene prioridad y este no aparece
        if (e.mods.isPopupMenu() && paramState != nullptr && e.originalComponent == this)
            showResetMenu (*paramState, *this, group.getText().isNotEmpty() ? group.getText() : juce::String ("block"),
                           [this] { return resetIds(); });
    }

    juce::StringArray resetIds() const
    {
        juce::StringArray ids;
        collectParamIds (*this, ids);
        for (const auto& source : resetSources)
            for (const auto& id : source())
                ids.addIfNotAlreadyThere (id);
        return ids;
    }

    // Parámetros de un diálogo de la sección (Edit..., Operators...), que no están en el panel: entran en su Reset
    Section& withResetSource (std::function<juce::StringArray()> ids)
    {
        resetSources.push_back (std::move (ids));
        return *this;
    }

    // En seco (ParamPanel solo para saber qué parámetros tiene un diálogo): withBody y withSideBody no se apropian de
    // componentes ajenos
    bool dryRun = false;

    Section& withToggle (APVTS& s, const juce::String& id)
    {
        toggle.setButtonText ("On");
        addAndMakeVisible (toggle);
        toggleAttachment = std::make_unique<APVTS::ButtonAttachment> (s, id, toggle);
        decorate (s, id, toggle);
        return *this;
    }

    // Igual que withCombo, con el desplegable en orden alfabético (listas largas: patrones, ritmos)
    Section& withSortedCombo (APVTS& s, const juce::String& id)
    {
        combo.alphabetical = true;
        return withCombo (s, id);
    }

    Section& withCombo (APVTS& s, const juce::String& id)
    {
        jassert (comboAttachment == nullptr); // un solo desplegable por sección: un segundo mezclaría sus opciones en el mismo
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter (id)))
            combo.addItemList (choice->choices, 1); // los items deben existir antes del attachment
        addAndMakeVisible (combo);
        comboAttachment = std::make_unique<APVTS::ComboBoxAttachment> (s, id, combo);
        if (WaveGlyph::isWaveChoice (s.getParameter (id)))
            WaveGlyph::decorate (combo);
        decorate (s, id, combo);
        return *this;
    }

    // Igual que withCombo, pero la elección del usuario llama además a onPick (ver PickComboAttachment)
    Section& withPickCombo (APVTS& s, const juce::String& id, std::function<void (int)> onPick)
    {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter (id)))
            combo.addItemList (choice->choices, 1);
        addAndMakeVisible (combo);
        pickAttachment = std::make_unique<PickComboAttachment> (*s.getParameter (id), combo, std::move (onPick));
        if (WaveGlyph::isWaveChoice (s.getParameter (id)))
            WaveGlyph::decorate (combo);
        decorate (s, id, combo);
        return *this;
    }

    // Texto visible de cada opción del desplegable (el del parámetro, para el host y el agente, no cambia)
    Section& withItemLabels (const juce::StringArray& labels)
    {
        for (int i = 0; i < labels.size(); ++i)
            combo.changeItemText (i + 1, labels[i]);
        // changeItemText no actualiza el texto visible: la opción ya elegida seguía con su nombre de parámetro. El id se lee
        // del Value: getSelectedId() da 0 justo cuando el texto visible ya no coincide con el de la opción
        if (const int id = combo.getSelectedIdAsValue().getValue(); id != 0)
            combo.setSelectedId (id, juce::dontSendNotification);
        return *this;
    }

    // Orden en que el desplegable muestra las opciones (índices del parámetro): solo presentación, el valor no cambia
    Section& withItemOrder (std::vector<int> order)
    {
        combo.displayOrder = std::move (order);
        return *this;
    }

    // Ancho del desplegable de la cabecera: el del texto más largo (se lee entero) con margen, icono de onda y flecha, al
    // menos 110 px (140 con icono), sin quitar el sitio de los botones y el conmutador de la cabecera: si no cabe, lo que
    // quede. La fuente es la de fósforo de un desplegable de 24 px (monoespaciada, 0,54 × 24 = 13 px): con getComboBoxFont
    // del propio desplegable, en la primera maquetación su alto aún es 0 y el texto medía casi nada
    int comboHeaderWidth (int headerWidth) const
    {
        const auto glyph = combo.getProperties().contains ("waveGlyphs");
        const auto base = glyph ? 140 : 110; // +30: icono
        const juce::Font font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 24.0f * 0.54f, juce::Font::plain));
        float widest = 0.0f;
        for (int i = 0; i < combo.getNumItems(); ++i)
            widest = juce::jmax (widest, juce::GlyphArrangement::getStringWidth (font, combo.getItemText (i)));
        auto reserved = extraToggle.isVisible() ? extraToggleWidth() : 0;
        for (const auto& b : headerButtons)
            reserved += buttonWidth (*b);
        const auto needed = juce::roundToInt (widest) + 5 + 22 + 8 + (glyph ? 26 : 0); // margen 5, flecha 22, holgura 8
        return juce::jlimit (base, juce::jmax (base, headerWidth - reserved), needed);
    }

    // Tooltip por opción del desplegable de la cabecera (en el orden de sus items)
    Section& withItemTooltips (const juce::StringArray& tips)
    {
        combo.itemTooltips = tips;
        return *this;
    }

    Section& withKnob (APVTS& s, const juce::String& id, const juce::String& text)
    {
        paramState = &s;
        knobs.push_back (std::make_unique<Knob> (s, id, text));
        addAndMakeVisible (*knobs.back());
        row.push_back ({ knobs.back().get(), [k = knobs.back().get()] { return k->layoutWeight(); } });
        return *this;
    }

    // Perilla alternativa: comparte el hueco de la última añadida, sin fila ni ancho propios (Tri Sym / SS Detune: cada una
    // solo actúa con su forma de onda). Empieza oculta; showAlternate elige cuál de las dos se ve
    Section& withAlternate (APVTS& s, const juce::String& id, const juce::String& text)
    {
        jassert (! row.empty() && row.back().alternate == nullptr);
        knobs.push_back (std::make_unique<Knob> (s, id, text));
        addChildComponent (*knobs.back());
        row.back().alternate = knobs.back().get();
        return *this;
    }

    void showAlternate (const juce::String& id, bool on)
    {
        auto* k = knobFor (id);
        for (auto& item : row)
            if (k != nullptr && item.alternate == k && (k->isVisible() != on || item.component->isVisible() == on))
            {
                k->setVisible (on);
                item.component->setVisible (! on);
            }
    }

    // Slider vertical (envolventes ADSR, como en los paneles de hardware)
    Section& withSlider (APVTS& s, const juce::String& id, const juce::String& text)
    {
        paramState = &s;
        knobs.push_back (std::make_unique<Knob> (s, id, text, Knob::Style::vertical));
        addAndMakeVisible (*knobs.back());
        row.push_back ({ knobs.back().get(), [k = knobs.back().get()] { return k->layoutWeight(); } });
        return *this;
    }

    // Lista con nombres en la fila de controles (ListControl), con el ancho de 'weight' perillas
    Section& withList (APVTS& s, const juce::String& id, const juce::String& text, float weight)
    {
        paramState = &s;
        lists.push_back (std::make_unique<ListControl> (s, id, text, weight));
        addAndMakeVisible (*lists.back());
        row.push_back ({ lists.back().get(), [l = lists.back().get()] { return l->layoutWeight(); } });
        return *this;
    }

    // Componente a todo el ancho entre la cabecera y la fila de controles (LCD del MT-32); no es propiedad de la sección.
    // height 0: ocupa todo el alto disponible; bodyAboveControls (-1): lo que dejan libre sus filas de mandos (controlRowPx
    // cada una; módulos verticales del rack: el display arriba); bodyHalfAboveControls (-2): la mitad de eso (Osc 2 / Osc 3:
    // Wavetable y Sample con el mismo alto); bodyTwoThirdsAboveControls (-3): dos tercios (Crush). Lo que el display no usa
    // va a las filas de mandos, que crecen. minWidth: el ancho que necesita (cuenta para el ancho y el peso de la sección)
    static constexpr int bodyAboveControls = -1, bodyHalfAboveControls = -2, bodyTwoThirdsAboveControls = -3, controlRowPx = 74;
    Section& withBody (juce::Component& c, int height, int minWidth)
    {
        if (dryRun) return *this;
        body = &c;
        bodyHeight = height;
        bodyMinWidth = minWidth;
        addAndMakeVisible (c);
        return *this;
    }

    // Los selectores y botones de cabecera van en la banda del título, tras su texto, y no en una fila propia: el cuerpo
    // gana 20 px de alto. La banda crece para que quepan (KoniLookAndFeel::drawGroupComponentOutline)
    Section& withControlsInTitle()
    {
        controlsInTitle = true;
        getProperties().set (tallTitleProperty, true);
        return *this;
    }

    // El cuerpo es un panel de aparato con esa proporción (PanelProportions). El que no encoge sus mandos no baja del
    // ancho mínimo de withBody
    Section& withBodyProportion (float proportion, bool shrinksItsControls = true)
    {
        bodyProportion = proportion;
        bodyNarrowest = shrinksItsControls ? 0 : bodyMinWidth;
        return *this;
    }

    // Componente a la izquierda de los controles, con su ancho en px y todo el alto bajo la cabecera (mini-display del
    // filtro); no es propiedad de la sección
    // tall: el componente ocupa todo el alto de la caja y la cabecera pasa a su derecha (envolventes, LFO)
    Section& withSideBody (juce::Component& c, int width, bool tall = false)
    {
        if (dryRun) return *this;
        sideBody = &c;
        sideBodyWidth = width;
        sideBodyTall = tall;
        addAndMakeVisible (c);
        return *this;
    }

    // Componente a la derecha de los controles, todo el alto bajo la cabecera, con el ancho que sobra de los controles (mínimo
    // minWidth px): display de la Gravis UltraSound. No es propiedad de la sección
    Section& withRightBody (juce::Component& c, int minWidth)
    {
        if (dryRun) return *this;
        rightBody = &c;
        rightBodyMinWidth = minWidth;
        addAndMakeVisible (c);
        return *this;
    }

    // Dos filas de controles: los n primeros en la primera, el resto en la segunda (selector de programa sobre las perillas)
    Section& withRowBreak (int n)
    {
        rowBreak = juce::jmax (0, n);
        return *this;
    }

    // Ancho del segundo interruptor: 80 px, o su texto + LED y márgenes si es más largo ("Multitimbral")
    int extraToggleWidth() const
    {
        const auto text = juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (14.0f)), extraToggle.getButtonText());
        return juce::jmax (80, juce::roundToInt (text) + 40);
    }

    // Segundo interruptor en la cabecera (Sync, Freeze...)
    Section& withExtraToggle (APVTS& s, const juce::String& id, const juce::String& text)
    {
        extraToggle.setButtonText (text);
        addAndMakeVisible (extraToggle);
        extraToggleAttachment = std::make_unique<APVTS::ButtonAttachment> (s, id, extraToggle);
        decorate (s, id, extraToggle);
        return *this;
    }

    // Botón de cabecera que abre un diálogo de parámetros: sus parámetros entran además en el Reset de la sección
    struct Dialog { std::function<void()> open; std::function<juce::StringArray()> ids; };
    Section& withHeaderButton (const juce::String& text, const juce::String& tooltip, Dialog dialog)
    {
        withResetSource (std::move (dialog.ids));
        return withHeaderButton (text, tooltip, std::move (dialog.open));
    }

    // Botones de acción en la cabecera (Load / Clear...) y texto informativo que ocupa el resto
    Section& withHeaderButton (const juce::String& text, const juce::String& tooltip, std::function<void()> onClick)
    {
        auto& b = headerButtons.emplace_back (std::make_unique<juce::TextButton> (text));
        b->onClick = std::move (onClick);
        b->setTooltip (tooltip);
        addAndMakeVisible (*b);
        return *this;
    }

    // Selector de cabecera con su etiqueta, tras los botones (un ajuste que no es un parámetro, p. ej. Ladder quality)
    Section& withHeaderControl (const juce::String& labelText, juce::Component& c, int width)
    {
        headerLabel.setText (labelText, juce::dontSendNotification);
        headerLabel.setFont (juce::FontOptions (13.0f));
        headerLabel.setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (headerLabel);
        addAndMakeVisible (c);
        headerControl = &c;
        headerControlWidth = width;
        return *this;
    }

    // Interruptor extra y control de cabecera a la derecha de la cabecera (el resto sigue a la izquierda)
    Section& withHeaderRight() { headerRight = true; return *this; }

    // Glifo decorativo en la banda del título (FxDeco::glyph: "bits", "valve", "reels"...); lo dibuja el marco si cabe
    Section& withGlyph (const char* kind)
    {
        getProperties().set ("fxGlyph", kind);
        return *this;
    }

    // Atenúa el selector de cabecera y su etiqueta sin desactivarlos (sigue respondiendo a los clics)
    void setHeaderControlAlpha (float alpha)
    {
        if (headerControl == nullptr || headerControl->getAlpha() == alpha) return;
        headerControl->setAlpha (alpha);
        headerLabel.setAlpha (alpha);
    }

    // Lo mismo para el segundo interruptor de la cabecera (withExtraToggle)
    void setExtraToggleAlpha (float alpha)
    {
        if (extraToggle.getAlpha() != alpha) extraToggle.setAlpha (alpha);
    }

    void setInfo (const juce::String& text)
    {
        if (! info.isVisible())
        {
            info.setFont (juce::FontOptions (13.0f));
            info.setMinimumHorizontalScale (0.6f);
            addAndMakeVisible (info);
            resized();
        }
        info.setText (text, juce::dontSendNotification);
        info.setTooltip (text);
    }

    void resized() override
    {
        group.setBounds (getLocalBounds());
        layoutNotice();

        auto r = getLocalBounds().reduced (10).withTrimmedTop (controlsInTitle ? 18 : 10); // 2 px de respiro bajo la línea del título
        // Componente lateral alto (withSideBody, tall): todo el alto de la caja, a 5 px del marco a los lados y abajo y bajo
        // la línea del título; la cabecera y los controles quedan a su derecha
        if (sideBody != nullptr && sideBodyTall)
        {
            sideBody->setBounds (getLocalBounds().withTrimmedTop (20).withTrimmedBottom (5).withTrimmedLeft (5).withWidth (sideBodyWidth));
            r.setLeft (sideBody->getRight() + 8);
        }
        // Componente de la derecha (withRightBody): todo el alto de la caja bajo la línea del título, con el ancho que no
        // necesitan los controles a su unidad máxima (o su mínimo); la cabecera y los controles quedan a su izquierda
        if (rightBody != nullptr)
        {
            const auto controlsPx = juce::roundToInt (juce::jmax (controlsWeight() * unitCap, headerPixels() - 34.0f));
            const auto w = juce::jmin (r.getWidth(), juce::jmax (rightBodyMinWidth, r.getWidth() - controlsPx - 8));
            rightBody->setBounds (getLocalBounds().withTrimmedTop (20).withTrimmedBottom (5).withTrimmedRight (5)
                                      .removeFromRight (w));
            r.setRight (rightBody->getX() - 8);
        }
        // Diálogo de opciones con un on/off como único control: interruptor de palanca en todo el cuerpo (classicSwitch, lo
        // dibuja KoniLookAndFeel::drawToggleButton), no el LED de cabecera
        const auto lever = soloSwitch();
        toggle.getProperties().set ("classicSwitch", lever);
        if (lever)
        {
            toggle.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth(), 64), juce::jmin (r.getHeight(), 96)));
            return;
        }
        // Cabecera solo si tiene controles: sin ella, perillas y sliders ganan 28 px de alto
        if (toggle.isVisible() || combo.isVisible() || extraToggle.isVisible() || ! headerButtons.empty() || headerControl != nullptr)
        {
            auto header = controlsInTitle ? titleControlsArea() : r.removeFromTop (24);
            if (toggle.isVisible()) toggle.setBounds (header.removeFromLeft (60));
            if (headerRight) // interruptor extra y control de cabecera pegados al borde derecho (withHeaderRight)
            {
                if (headerControl != nullptr)
                {
                    headerControl->setBounds (header.removeFromRight (headerControlWidth).withTrimmedLeft (4));
                    headerLabel.setBounds (header.removeFromRight (headerLabelWidth()));
                }
                if (extraToggle.isVisible()) extraToggle.setBounds (header.removeFromRight (extraToggleWidth()).withTrimmedLeft (10));
            }
            if (combo.isVisible())  combo.setBounds (header.removeFromLeft (comboHeaderWidth (header.getWidth())));
            if (extraToggle.isVisible() && ! headerRight) extraToggle.setBounds (header.removeFromLeft (extraToggleWidth()).withTrimmedLeft (10));
            for (auto& b : headerButtons)
                b->setBounds (header.removeFromLeft (buttonWidth (*b)).withTrimmedLeft (6));
            if (headerControl != nullptr && ! headerRight)
            {
                headerLabel.setBounds (header.removeFromLeft (headerLabelWidth()));
                headerControl->setBounds (header.removeFromLeft (headerControlWidth).withTrimmedLeft (4));
            }
            if (info.isVisible()) info.setBounds (header.withTrimmedLeft (6));
            if (controlsInTitle)
                layoutNotice (header.withTrimmedLeft (12)); // el aviso, en lo que queda libre
            else
                r.removeFromTop (4);
        }
        if (controlsWidth > 0) // el resto, a la derecha bajo la cabecera, queda libre (panel PATCH del complejo)
            r.setWidth (juce::jmin (r.getWidth(), controlsWidth));
        if (body != nullptr && bodyFlush) // a ras del marco: todo el alto y el ancho de la caja, a 5 px, bajo la línea del título
            body->setBounds (getLocalBounds().withTrimmedTop (20).withTrimmedBottom (5).reduced (5, 0));
        else if (body != nullptr)
        {
            body->setBounds (bodyHeight > 0 ? r.removeFromTop (bodyHeight)
                             : bodyHeight == bodyAboveControls ? r.removeFromTop (juce::jmax (40, r.getHeight() - controlRows * controlRowH - 4))
                             : bodyHeight == bodyHalfAboveControls ? r.removeFromTop (juce::jmax (40, (r.getHeight() - controlRows * controlRowH - 4) / 2))
                             : bodyHeight == bodyTwoThirdsAboveControls ? r.removeFromTop (juce::jmax (40, (r.getHeight() - controlRows * controlRowH - 4) * 2 / 3))
                             : r);
            r.removeFromTop (4);
        }
        if (body != nullptr)
            body->setBounds (PanelProportions::fit (body->getBounds(), bodyProportion, bodyNarrowest));
        if (sideBody != nullptr && ! sideBodyTall) // a la izquierda de los controles, todo su alto (bajo la cabecera)
        {
            sideBody->setBounds (r.removeFromLeft (sideBodyWidth));
            r.removeFromLeft (8);
        }

        modFrame.setVisible (false);
        unisonFrame.setVisible (false);
        if (row.empty())
            return;
        // Tras colocar los mandos, en cualquier salida (el recuadro UNISON, después: mira dónde quedó el MOD)
        const juce::ScopeGuard placeModFrame { [this]
        {
            for (auto& item : row)
                if (item.alternate != nullptr) item.alternate->setBounds (item.component->getBounds());
            layoutModFrame();
            layoutUnisonFrame();
        } };
        if (rowBreak > 0) // dos filas partidas por rowBreak, con la misma unidad (la de la fila más ancha)
        {
            const auto unit = juce::jmin (unitCap, (float) r.getWidth() / juce::jmax (0.01f, controlsWeight()));
            const auto rowH = r.getHeight() / 2;
            auto line = r.removeFromTop (rowH);
            for (size_t k = 0; k < row.size(); ++k)
            {
                if ((int) k == rowBreak) line = r;
                row[k].component->setBounds (line.removeFromLeft (juce::roundToInt (unit * row[k].weight())));
            }
            return;
        }

        // Como mucho maxControlUnit px por unidad: con pocos controles en una sección ancha no se estiran hasta el borde; el
        // hueco queda al final (en las filas llenas la unidad real es ~55-70 px y no cambia nada). Con varias filas
        // (withControlRows), la misma unidad en todas: la de la fila más ancha
        const auto unit = juce::jmin (unitCap, (float) r.getWidth() / juce::jmax (0.01f, controlsWeight()));
        const auto perRow = controlsPerRow();
        const auto rowH = r.getHeight() / juce::jmax (1, controlRows);
        // withCentredRows: la fila, con el ancho de sus mandos, centrada
        const auto fit = [&] (juce::Rectangle<int> line, float weightSum)
        {
            return centredRows ? line.withSizeKeepingCentre (juce::jmin (line.getWidth(), juce::roundToInt (unit * weightSum)), line.getHeight())
                               : line;
        };
        if (slotsPerRow > 0)
        {
            // Huecos fijos: solo las visibles, en su orden, perRow por fila; el ancho de la sección no cambia
            std::vector<size_t> visible;
            for (size_t k = 0; k < row.size(); ++k)
                if (row[k].shown()) visible.push_back (k);
            for (size_t i = 0; i < visible.size(); i += perRow)
            {
                const auto end = juce::jmin (visible.size(), i + perRow);
                float weightSum = 0.0f;
                for (size_t k = i; k < end; ++k) weightSum += row[visible[k]].weight();
                auto line = fit (r.removeFromTop (rowH), weightSum);
                for (size_t k = i; k < end; ++k)
                    row[visible[k]].component->setBounds (line.removeFromLeft (juce::roundToInt (unit * row[visible[k]].weight())));
            }
            return;
        }
        for (size_t i = 0; i < row.size(); i += perRow)
        {
            const auto end = juce::jmin (row.size(), i + perRow);
            float weightSum = 0.0f;
            for (size_t k = i; k < end; ++k) weightSum += row[k].weight();
            auto line = fit (controlRows > 1 ? r.removeFromTop (rowH) : r, weightSum);
            for (size_t k = i; k < end; ++k)
                row[k].component->setBounds (line.removeFromLeft (juce::roundToInt (unit * row[k].weight())));
        }
    }

    // Marco del grupo modulable, como la serigrafía de un panel: línea negra de perímetro (con un filo claro por fuera, como
    // grabada) alrededor de las perillas que son destino de la matriz (se les puede soltar una fuente de la barra MOD), y el
    // rótulo "MOD" cortando la línea de abajo a la izquierda; si debajo hay otra fila de mandos (Osc 1, Complex), en vertical
    // sobre la línea izquierda, leído de abajo arriba. Las perillas del grupo van juntas en el orden de la sección (Editor)
    // El mismo marco, con otro rótulo, agrupa el unísono de cada oscilador (Voices, Detune, Spread: recuadro "UNISON",
    // withUnisonFrame); su rótulo puede ir también en la línea derecha (rightLabel)
    struct ModFrame : juce::Component
    {
        bool sideLabel = false, rightLabel = false;
        juce::String text { "MOD" };
        // 10,5 pt con un 18 % de espacio entre letras: a 9,5 pt sin espaciar se leía mal
        static juce::Font labelFont() { return juce::Font (juce::FontOptions (10.5f, juce::Font::bold)).withExtraKerningFactor (0.18f); }
        float labelWidth() const { return juce::GlyphArrangement::getStringWidth (labelFont(), text) + 8.0f; }
        void paint (juce::Graphics& g) override
        {
            if (sideLabel || rightLabel)
            {
                paintSide (g);
                return;
            }
            const auto font = labelFont();
            const auto r = getLocalBounds().toFloat().reduced (1.0f).withTrimmedBottom (6.0f); // la línea de abajo, a media altura del rótulo
            const auto textW = labelWidth();
            const auto gapX = r.getX() + 9.0f;
            // Perímetro sin el tramo del rótulo: desde el final del hueco, en sentido antihorario, hasta su comienzo
            juce::Path p;
            const auto rad = 5.0f;
            p.startNewSubPath (gapX + textW, r.getBottom());
            p.lineTo (r.getRight() - rad, r.getBottom());
            p.quadraticTo (r.getRight(), r.getBottom(), r.getRight(), r.getBottom() - rad);
            p.lineTo (r.getRight(), r.getY() + rad);
            p.quadraticTo (r.getRight(), r.getY(), r.getRight() - rad, r.getY());
            p.lineTo (r.getX() + rad, r.getY());
            p.quadraticTo (r.getX(), r.getY(), r.getX(), r.getY() + rad);
            p.lineTo (r.getX(), r.getBottom() - rad);
            p.quadraticTo (r.getX(), r.getBottom(), r.getX() + rad, r.getBottom());
            p.lineTo (gapX, r.getBottom());
            g.setColour (juce::Colours::white.withAlpha (0.10f)); // filo claro, 1 px abajo a la derecha: línea grabada
            g.strokePath (p, juce::PathStrokeType (1.0f), juce::AffineTransform::translation (0.8f, 0.8f));
            g.setColour (juce::Colours::black.withAlpha (0.85f));
            g.strokePath (p, juce::PathStrokeType (1.3f));
            g.setColour (Skin::white().withAlpha (0.7f));
            g.setFont (font);
            g.drawText (text, juce::Rectangle<float> (gapX, r.getBottom() - 7.0f, textW, 14.0f), juce::Justification::centred);
        }

        // Rótulo en la línea izquierda (o en la derecha, rightLabel): el perímetro deja un hueco en ella, abajo, y el texto va
        // girado -90° (leído de abajo arriba)
        void paintSide (juce::Graphics& g)
        {
            const auto font = labelFont();
            const auto full = getLocalBounds().toFloat().reduced (1.0f);
            const auto r = rightLabel ? full.withTrimmedRight (6.0f) : full.withTrimmedLeft (6.0f);
            const auto textW = labelWidth();
            const auto gapY = r.getBottom() - 9.0f; // el hueco acaba 9 px sobre la esquina de abajo
            const auto lineX = rightLabel ? r.getRight() : r.getX();
            // Perímetro desde el final del hueco (arriba del rótulo) hasta su comienzo; en la derecha, el mismo recorrido al revés
            juce::Path p;
            const auto rad = 5.0f;
            const auto near = lineX, far = rightLabel ? r.getX() : r.getRight();
            const auto toFar = rightLabel ? -rad : rad;
            p.startNewSubPath (near, gapY - textW);
            p.lineTo (near, r.getY() + rad);
            p.quadraticTo (near, r.getY(), near + toFar, r.getY());
            p.lineTo (far - toFar, r.getY());
            p.quadraticTo (far, r.getY(), far, r.getY() + rad);
            p.lineTo (far, r.getBottom() - rad);
            p.quadraticTo (far, r.getBottom(), far - toFar, r.getBottom());
            p.lineTo (near + toFar, r.getBottom());
            p.quadraticTo (near, r.getBottom(), near, r.getBottom() - rad);
            p.lineTo (near, gapY);
            g.setColour (juce::Colours::white.withAlpha (0.10f));
            g.strokePath (p, juce::PathStrokeType (1.0f), juce::AffineTransform::translation (0.8f, 0.8f));
            g.setColour (juce::Colours::black.withAlpha (0.85f));
            g.strokePath (p, juce::PathStrokeType (1.3f));
            const juce::Graphics::ScopedSaveState state (g);
            g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, lineX, gapY));
            g.setColour (Skin::white().withAlpha (0.7f));
            g.setFont (font);
            g.drawText (text, juce::Rectangle<float> (lineX, gapY - 7.0f, textW, 14.0f), juce::Justification::centred);
        }
    };
    void layoutModFrame()
    {
        juce::Rectangle<int> area;
        for (auto& k : knobs)
            if (k->isVisible() && k->style == Knob::Style::rotary && MatrixUi::destinationOf (k->paramId) > 0)
                area = area.isEmpty() ? k->getBounds() : area.getUnion (k->getBounds());
        modFrame.setVisible (! area.isEmpty());
        if (area.isEmpty())
            return;
        // ¿Otro mando justo debajo (12 px)? Entonces el rótulo, en la línea izquierda
        const auto below = juce::Rectangle<int> (area.getX(), area.getBottom(), area.getWidth(), 12);
        modFrame.sideLabel = false;
        for (auto& item : row)
            if (item.shown() && item.component->getBounds().intersects (below))
                modFrame.sideLabel = true;
        // Rótulo abajo: 3 px por los lados, 2 arriba y 8 abajo. A la izquierda: 8 a la izquierda y 3 en el resto
        modFrame.setBounds (modFrame.sideLabel ? area.withTrimmedLeft (-8).expanded (0, 2).withTrimmedRight (-3)
                                               : area.expanded (3, 0).withTop (area.getY() - 2).withBottom (area.getBottom() + 8));
        modFrame.repaint();
    }
    ModFrame modFrame;

    // Recuadro UNISON: las perillas del unísono de un oscilador (Voices, Detune, Spread), seguidas en una fila o en una columna
    Section& withUnisonFrame (std::initializer_list<const char*> ids)
    {
        for (const auto* id : ids)
            unisonIds.add (id);
        return *this;
    }
    void layoutUnisonFrame()
    {
        juce::Rectangle<int> area;
        for (auto& k : knobs)
            if (k->isVisible() && unisonIds.contains (k->paramId))
                area = area.isEmpty() ? k->getBounds() : area.getUnion (k->getBounds());
        unisonFrame.setVisible (! area.isEmpty());
        if (area.isEmpty())
            return;
        // Rótulo abajo si no hay otro mando justo debajo (12 px) y cabe; si no, en la línea derecha (la izquierda puede ser
        // la del marco MOD de al lado, Osc 1), si cabe en su alto
        const auto below = juce::Rectangle<int> (area.getX(), area.getBottom(), area.getWidth(), 12);
        auto blocked = false;
        for (auto& item : row)
            if (item.shown() && item.component->getBounds().intersects (below))
                blocked = true;
        const auto textW = unisonFrame.labelWidth();
        unisonFrame.sideLabel = false;
        unisonFrame.rightLabel = blocked || (float) area.getWidth() < textW + 18.0f;
        if (unisonFrame.rightLabel && (float) area.getHeight() < textW + 14.0f && ! blocked)
            unisonFrame.rightLabel = false;
        // Pegado a un marco MOD por la izquierda: 4 px hacia dentro, para que las dos líneas no se monten
        const auto touchesMod = modFrame.isVisible() && modFrame.getRight() > area.getX() - 3 && modFrame.getX() < area.getX();
        const auto left = touchesMod ? area.getX() + 4 : area.getX() - 3;
        unisonFrame.setBounds (unisonFrame.rightLabel ? juce::Rectangle<int>::leftTopRightBottom (left, area.getY() - 2, area.getRight() + 8, area.getBottom() + 2)
                                                      : juce::Rectangle<int>::leftTopRightBottom (left, area.getY() - 2, area.getRight() + 3, area.getBottom() + 8));
        unisonFrame.repaint();
    }
    juce::StringArray unisonIds;
    ModFrame unisonFrame;

    // Controles en n filas (en el orden en que se añadieron, ⌈N/n⌉ por fila): la sección pide el ancho de la fila más
    // ancha. Para secciones con muchas perillas en una fila alta (Osc 1 junto al display de onda)
    Section& withControlRows (int n)
    {
        controlRows = juce::jlimit (1, 4, n);
        return *this;
    }

    // Alto de cada fila de mandos bajo un cuerpo bodyAboveControls (por defecto controlRowPx = 74 px): con filas más altas el
    // cuerpo encoge y las perillas crecen (dial = fila - 18 px de etiqueta - 22 de valor, hasta su dial máximo)
    Section& withControlRowHeight (int px)
    {
        controlRowH = juce::jmax (40, px);
        return *this;
    }

    // Cada fila de mandos centrada en el ancho de la sección (por defecto, pegada a la izquierda)
    Section& withCentredRows()
    {
        centredRows = true;
        return *this;
    }

    // Dial máximo de las perillas ya añadidas (px; por defecto Knob::maxDial = 64): perillas grandes en módulos estrechos
    Section& withDialMax (int px)
    {
        for (auto& k : knobs)
            k->maxDialPx = juce::jmax (24, px);
        return *this;
    }

    // Huecos fijos por fila (withSlotsPerRow): para secciones que muestran u ocultan mandos según un selector (Math Models). Las
    // visibles se colocan en orden en filas de n; la sección pide siempre el ancho de n mandos
    Section& withSlotsPerRow (int n)
    {
        slotsPerRow = juce::jmax (1, n);
        return *this;
    }

    // Peso de los controles: el de su fila (o el de la fila más ancha si hay varias)
    float controlsWeight() const
    {
        if (rowBreak > 0)
        {
            float first = 0.0f, second = 0.0f;
            for (size_t k = 0; k < row.size(); ++k)
                if (row[k].shown()) ((int) k < rowBreak ? first : second) += row[k].weight();
            return juce::jmax (first, second);
        }
        if (slotsPerRow > 0)
        {
            float widest = 0.0f;
            for (const auto& item : row)
                widest = juce::jmax (widest, item.weight());
            return widest * (float) slotsPerRow;
        }
        const auto perRow = controlsPerRow();
        float widest = 0.0f;
        for (size_t i = 0; i < row.size(); i += perRow)
        {
            float w = 0.0f;
            for (size_t k = i; k < juce::jmin (row.size(), i + perRow); ++k)
                if (row[k].shown()) w += row[k].weight();
            widest = juce::jmax (widest, w);
        }
        return widest;
    }
    size_t controlsPerRow() const
    {
        if (slotsPerRow > 0) return (size_t) slotsPerRow;
        return juce::jmax ((size_t) 1, (row.size() + (size_t) controlRows - 1) / (size_t) controlRows);
    }
    int controlRows = 1, slotsPerRow = 0, rowBreak = 0;
    int controlRowH = controlRowPx; // withControlRowHeight
    bool centredRows = false;       // withCentredRows
    juce::Component* rightBody = nullptr;
    int rightBodyMinWidth = 0;
    // Ancho máximo de cuerpo y controles (px, 0 = todo): lo de su derecha lo ocupa otro componente (panel PATCH, PatchBay)
    int controlsWidth = 0;
    // Elástica: si su fila cabe a ancho natural, se queda con el sobrante (Editor::layoutRow)
    bool stretchToFill = false;
    // A ras del marco: el cuerpo ocupa la caja entera bajo la línea del título (display de onda; sin cabecera ni controles)
    bool bodyFlush = false;

    // Muestra u oculta los controles (interruptor, selector, segundo interruptor y mandos) dejando los botones de cabecera
    // y el texto: la sección conserva su marco y su ancho (layoutWeight) pasa a ser el de lo visible
    void showControls (bool on)
    {
        if (on == controlsShown) return;
        controlsShown = on;
        toggle.setVisible (on && toggleAttachment != nullptr);
        combo.setVisible (on && (comboAttachment != nullptr || pickAttachment != nullptr));
        extraToggle.setVisible (on && extraToggleAttachment != nullptr);
        for (auto& item : row)
        {
            item.component->setVisible (on);
            if (item.alternate != nullptr) item.alternate->setVisible (false); // showAlternate la repone
        }
        resized();
    }
    bool controlsShown = true;

    juce::TextButton* headerButton (size_t i) { return i < headerButtons.size() ? headerButtons[i].get() : nullptr; }

    // Para atenuar controles sin efecto (el editor decide cuándo)
    juce::Component& comboComponent() { return combo; }
    juce::Component& extraToggleComponent() { return extraToggle; }
    Knob* knobFor (const juce::String& id)
    {
        for (auto& k : knobs)
            if (k->paramId == id) return k.get();
        return nullptr;
    }
    ListControl* listFor (const juce::String& id)
    {
        for (auto& l : lists)
            if (l->paramId == id) return l.get();
        return nullptr;
    }

    // Ancho relativo en su fila: el mayor entre sus controles (1 por perilla, 0,75 por slider) y lo que pide la cabecera en
    // píxeles (On 60, selector 110, segundo interruptor 80, botón 64, texto informativo 110, márgenes 20) a 60 px por unidad
    // (unidad real en las filas más llenas: ~55–70 px; con 76 se cortaban el botón Edit... de Wavetable y el selector de Chorus).
    // Mínimo 1,3: con 1 potenciómetro el título ("Master") salía cortado
    virtual float layoutWeight() const
    {
        // Con el componente lateral alto, la cabecera comparte fila con él: su ancho también se suma
        return juce::jmax (controlsWeight() + (sidePixels() + rightPixels()) / 60.0f, (headerPixels() + (sideBodyTall ? sidePixels() : 0.0f)) / 60.0f,
                           ((float) bodyMinWidth + 34.0f) / 60.0f, 1.3f);
    }

    // Lo que pide la cabecera en píxeles, márgenes incluidos: 20 del marco + 14 de la celda en layoutRow (con 20 se cortaba
    // el Edit... del Vocoder)
    float headerPixels() const
    {
        auto headerPx = controlsInTitle ? 34.0f + (float) titleEnd() : 34.0f;
        if (toggle.isVisible())      headerPx += 60.0f;
        if (combo.isVisible())       headerPx += 110.0f;
        if (extraToggle.isVisible()) headerPx += 80.0f;
        for (auto& b : headerButtons)
            headerPx += (float) buttonWidth (*b);
        if (info.isVisible())        headerPx += 110.0f;
        if (headerControl != nullptr) headerPx += (float) (headerLabelWidth() + headerControlWidth);
        return headerPx;
    }

    // Etiqueta del selector de cabecera: su texto entero más 18 px de separación
    int headerLabelWidth() const
    {
        if (headerLabel.getText().isEmpty()) return 6; // sin etiqueta: solo la separación
        return juce::roundToInt (juce::GlyphArrangement::getStringWidth (headerLabel.getFont(), headerLabel.getText())) + 18;
    }

    // Unidad máxima de los controles (px por perilla): con pocos controles no se estiran hasta el borde
    static constexpr float maxControlUnit = 110.0f;
    float unitCap = maxControlUnit;

    // Unidad máxima propia (px por perilla, menos que maxControlUnit): módulos compactos del rack de efectos, con las perillas
    // en rejilla junto a su pantalla (72-90 px, como en la maqueta User/UI/FX)
    Section& withControlUnit (float px)
    {
        unitCap = juce::jlimit (40.0f, maxControlUnit, px);
        return *this;
    }

    // Ancho natural en px (márgenes incluidos) con la unidad máxima: lo mayor entre cabecera, cuerpo y controles. layoutRow
    // lo usa cuando todas las secciones de la fila caben así; si no, reparte por layoutWeight
    virtual float naturalWidth() const
    {
        return juce::jmax (headerPixels() + (sideBodyTall ? sidePixels() : 0.0f), (float) bodyMinWidth + 34.0f,
                           controlsWeight() * unitCap + sidePixels() + rightPixels() + 34.0f, 1.3f * 60.0f);
    }
    // Ancho del componente lateral (withSideBody) con su separación
    float sidePixels() const { return sideBody != nullptr ? (float) sideBodyWidth + 8.0f : 0.0f; }
    // Ancho mínimo del componente de la derecha (withRightBody) con su separación
    float rightPixels() const { return rightBody != nullptr ? (float) rightBodyMinWidth + 8.0f : 0.0f; }

    // Ancho de un botón de cabecera: 64 px o lo que pida su texto ("Frame Macros...") más el margen izquierdo de 6
    static int buttonWidth (juce::TextButton& b) { return juce::jmax (64, b.getBestWidthForHeight (24) + 6); }

protected:
    // Sin marco ni título (contenedores como SourceTabs, cuyo contenido son otras secciones)
    void hideFrame() { group.setVisible (false); }

public:
    // Perilla i-ésima (nullptr si no existe): las macros renombran la etiqueta
    Knob* knob (size_t i) { return i < knobs.size() ? knobs[i].get() : nullptr; }

    // Título del marco (SourceTabs lo vacía: sus pestañas ocupan la línea del título)
    void setTitle (const juce::String& text)
    {
        group.setText (text);
        if (controlsInTitle)
            resized(); // los controles van tras el texto
    }

    // Texto de la opción index (desde 0) del desplegable de cabecera, solo en la UI (el parámetro y sus textos no cambian);
    // p. ej. marcar un kit pendiente. Si es la elegida, se pone también el texto visible: changeItemText no lo cambia, y
    // getSelectedId da 0 en cuanto el texto visible deja de coincidir con el del elemento (se lee antes)
    Section& withComboItemText (int index, const juce::String& text)
    {
        const auto selected = combo.getSelectedId() == index + 1;
        combo.changeItemText (index + 1, text);
        if (selected)
            combo.setText (text, juce::dontSendNotification);
        return *this;
    }

private:
    void decorate (APVTS& s, const juce::String& id, juce::Component& c)
    {
        if (auto* tc = dynamic_cast<juce::SettableTooltipClient*> (&c))
            tc->setTooltip (paramTooltip (s, id));
        menus.push_back (std::make_unique<ParamMenu> (s, id, c));
        paramState = &s;
    }

public:
    bool switchToggles = false; // ParamPanel: un on/off solo en su sección se dibuja como interruptor de palanca
private:
    bool soloSwitch() const
    {
        return switchToggles && toggle.isVisible() && ! combo.isVisible() && ! extraToggle.isVisible() && headerButtons.empty()
            && headerControl == nullptr && row.empty() && body == nullptr && sideBody == nullptr;
    }

    // Destrucción en orden inverso: los menús primero; cada attachment muere antes que su control.
    juce::GroupComponent group;
    juce::ToggleButton toggle;
    std::unique_ptr<APVTS::ButtonAttachment> toggleAttachment;
    SortableComboBox combo;
    std::unique_ptr<APVTS::ComboBoxAttachment> comboAttachment;
    std::unique_ptr<PickComboAttachment> pickAttachment;
    juce::ToggleButton extraToggle;
    std::unique_ptr<APVTS::ButtonAttachment> extraToggleAttachment;
    std::vector<std::unique_ptr<juce::TextButton>> headerButtons;
    juce::Label headerLabel;                // etiqueta del selector de cabecera (withHeaderControl)
    juce::Component* headerControl = nullptr; // propiedad del editor
    int headerControlWidth = 0;
    bool headerRight = false; // withHeaderRight
    juce::Label info;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<ListControl>> lists;
    struct RowItem
    {
        juce::Component* component;
        std::function<float()> weight;
        juce::Component* alternate = nullptr; // withAlternate: en el mismo hueco, se ve una de las dos
        bool shown() const { return component->isVisible() || (alternate != nullptr && alternate->isVisible()); }
    };
    std::vector<RowItem> row; // perillas, sliders y listas en el orden en que se añadieron
    juce::Component* body = nullptr;
    int bodyHeight = 0, bodyMinWidth = 0;
    float bodyProportion = 0.0f; // withBodyProportion; 0, la del módulo
    int bodyNarrowest = 0;
    juce::Component* sideBody = nullptr;
    int sideBodyWidth = 0;
    bool sideBodyTall = false;
    std::vector<std::unique_ptr<ParamMenu>> menus;
    APVTS* paramState = nullptr; // el de sus parámetros (Reset ... to preset / to defaults); nulo en una sección sin mandos de parámetro
    std::vector<std::function<juce::StringArray()>> resetSources;
};

// Cuerpo de los diálogos "Edit..." de las secciones del panel: los parámetros de escenario (los que se ajustan antes de
// tocar, no mientras) salen del panel y viven aquí. Siguen siendo parámetros del plugin: automatización, MIDI learn y
// menú contextual igual que en el panel. Secciones en una fila, cada una con el ancho de su peso
struct ParamPanel : juce::Component
{
    ParamPanel() = default;
    // En seco: solo para saber qué parámetros tiene el diálogo (Reset ... to preset / to defaults de su sección); no se muestra
    explicit ParamPanel (bool dry) : dryRun (dry) {}
    const bool dryRun = false;

    Section& add (const juce::String& title)
    {
        sections.push_back (std::make_unique<Section> (title));
        sections.back()->dryRun = dryRun;
        sections.back()->switchToggles = true; // on/off de opciones: interruptor clásico
        addAndMakeVisible (*sections.back());
        return *sections.back();
    }

    float weight() const
    {
        float w = 0.0f;
        for (auto& s : sections) w += s->layoutWeight();
        return w;
    }

    // Perilla de un parámetro en cualquiera de sus secciones (el editor atenúa los mandos inertes también en los diálogos)
    Knob* knobFor (const juce::String& id)
    {
        for (auto& s : sections)
            if (auto* k = s->knobFor (id)) return k;
        return nullptr;
    }

    void resized() override
    {
        auto r = getLocalBounds();
        const auto unit = (float) r.getWidth() / juce::jmax (1.0f, weight());
        for (auto& s : sections)
            s->setBounds (r.removeFromLeft (juce::roundToInt (unit * s->layoutWeight())).reduced (4, 0));
    }

private:
    std::vector<std::unique_ptr<Section>> sections;
};

// UI: ventana flotante (bloque desacoplado, teclado, superficie, display) con barra de título de JUCE: la nativa de Windows
// no admite botones propios. No queda encima de las demás por defecto; la chincheta de la barra, a la izquierda de los
// botones de la ventana, la fija encima (setAlwaysOnTop) y la suelta. El estado no se guarda: cada ventana nueva, suelta
struct PinnableWindow : juce::DocumentWindow
{
    PinnableWindow (const juce::String& name, juce::Colour background, int buttons)
        : juce::DocumentWindow (name, background, buttons)
    {
        setUsingNativeTitleBar (false);
        setTitleBarHeight (26);
        pin.setClickingTogglesState (true);
        pin.setTooltip ("Keep this window on top of other windows.");
        pin.onClick = [this] { setAlwaysOnTop (pin.getToggleState()); };
        juce::Component::addAndMakeVisible (pin); // sobre la barra, fuera del contenido (ResizableWindow avisa si no)
    }

    void resized() override
    {
        juce::DocumentWindow::resized();
        const auto bar = getTitleBarArea();
        auto right = bar.getRight();
        for (auto* b : { getCloseButton(), getMaximiseButton(), getMinimiseButton() })
            if (b != nullptr && b->isVisible())
                right = juce::jmin (right, b->getX());
        pin.setBounds (right - bar.getHeight() - 4, bar.getY(), bar.getHeight(), bar.getHeight());
        pin.toFront (false);
    }

    // Chincheta: suelta, inclinada 45° y gris; fijada, vertical, en el acento del skin y con el fondo marcado
    struct Pin : juce::Button
    {
        Pin() : juce::Button ("Pin") {}
        void paintButton (juce::Graphics& g, bool over, bool down) override
        {
            const auto on = getToggleState();
            const auto r = getLocalBounds().toFloat().reduced (3.0f);
            if (on || over || down)
            {
                g.setColour (juce::Colours::white.withAlpha (on ? 0.16f : 0.08f));
                g.fillRoundedRectangle (r, 0.0f);
            }
            // Dibujada vertical en un cuadro de 12 × 16 px centrado, y girada si está suelta
            const auto c = r.getCentre();
            juce::Path head, needle;
            head.addRoundedRectangle (c.x - 4.0f, c.y - 8.0f, 8.0f, 3.0f, 0.0f);   // cabeza
            head.addRectangle (c.x - 2.5f, c.y - 5.0f, 5.0f, 5.0f);                // cuerpo
            head.addRoundedRectangle (c.x - 5.5f, c.y, 11.0f, 2.2f, 0.0f);         // collar
            needle.startNewSubPath (c.x, c.y + 2.2f);
            needle.lineTo (c.x, c.y + 8.0f);
            const auto t = on ? juce::AffineTransform() : juce::AffineTransform::rotation (juce::MathConstants<float>::pi * 0.25f, c.x, c.y);
            const auto colour = on ? Skin::accent() : juce::Colours::white.withAlpha (over ? 0.9f : 0.6f);
            g.setColour (colour);
            g.fillPath (head, t);
            g.strokePath (needle, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), t);
        }
    };
    Pin pin;
};
