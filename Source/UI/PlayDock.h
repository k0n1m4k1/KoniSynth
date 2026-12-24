// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, tras UI/SequencerPanel.h y antes de UI/Editor.h, dentro de la misma unidad de compilación;
// usa las declaraciones previas (JUCE, Params, Skin, Overlay, Widgets, PresetBar, SeqGrid, ChordMemory). No es una cabecera
// independiente.
#pragma once

//==============================================================================
// Zona PLAY del teclado (KEYS): arpegiador, secuenciador, Chord Memory y macros de interpretación fuera del rack (antes,
// bloques PLAY y MACROS del rack: no procesan audio, se tocan).
// - Baldosas de 100 px de alto con LED On (arpOn / seqOn / chordOn, con su ParamMenu; MACROS no tiene), nombre, flecha, pantalla
//   de fósforo con un resumen y un botón rápido (Latch = arpLatch / seqLatch; Learn en CHORD; Assign... en MACROS). ARP, SEQ y
//   CHORD a la izquierda del teclado acoplado y, a su derecha, junto al teclado, las ruedas de pitch y modulación (PlayWheel,
//   2 · 30 px): ARP, SEQ y CHORD de 108 px, juntas (sin hueco entre ellas), 3 · 108 + 6 + 2 · 30 + 4 = 394 px. MACROS, sola a la
//   derecha del teclado (PlayDock::macroTile, 83 px, un 30 % menos que las 118 de antes): lo que se toca con la mano izquierda
//   (ruedas, patrones) a la izquierda y los mandos de interpretación a la derecha.
// - Capas: clic en la baldosa (fuera de sus botones) abre su capa, un panel que se dibuja POR DELANTE del rack, anclado encima
//   del teclado y con sombra. El rack no cambia de alto ni de disposición: la capa es un hermano posterior del Viewport del
//   rack dentro de 'content' (z-order mayor) y sus límites acaban donde empieza el teclado, así que no lo tapa. Se cierra con
//   la baldosa, con su X, con Esc o con un clic fuera (salvo con la chincheta puesta). ARP y CHORD: 128 px de alto (cabecera
//   de sección + una fila de perillas de 70 px); abiertas a la vez, mitad y mitad en una fila; sola, cada una en su mitad
//   (ARP a la izquierda, CHORD a la derecha), para no saltar de sitio al abrir la otra. SEQ: todo el ancho, 260 px, debajo
//   (junto al teclado) cuando también hay fila corta. MACROS: todo el ancho, 128 px, encima de las demás.
// - Teclado flotante: baldosas y capa viajan a la ventana del teclado (el editor las re-emparenta); la capa crece la ventana
//   hacia abajo. Teclado plegado: las baldosas se pliegan con él y las capas se cierran.
// Los mandos son los mismos parámetros que antes (Section, Knob, ParamMenu de Widgets.h): MIDI Learn, Reset y tooltips.

namespace PlayUi
{
// Longitud del secuenciador: único sitio de esta capa con su parámetro (seqLength, 1-32; seqSteps 1-16 queda como legado)
// y con el número máximo de pasos que dibuja la rejilla, que es el de Params/Layout.h
inline constexpr const char* seqLengthId = "seqLength";
inline constexpr int seqMaxSteps = ::seqMaxSteps;

enum Kind { arp = 0, seq = 1, chord = 2, macros = 3, numKinds = 4 };

inline float raw (APVTS& st, const juce::String& id)
{
    const auto* v = st.getRawParameterValue (id);
    return v != nullptr ? v->load() : 0.0f;
}

inline juce::String valueText (APVTS& st, const juce::String& id)
{
    auto* p = st.getParameter (id);
    return p != nullptr ? p->getCurrentValueAsText() : juce::String();
}

inline juce::String stepId (const char* base, int i) { return juce::String (base) + juce::String (i + 1); }

inline int seqLength (APVTS& st) { return juce::jlimit (1, seqMaxSteps, (int) raw (st, seqLengthId)); }

// Pasos por pulso según Rate (la misma tabla que SeqGrid): 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32
inline int stepsPerBeat (APVTS& st)
{
    static constexpr int perBeat[6] = { 1, 2, 3, 4, 6, 8 };
    return perBeat[juce::jlimit (0, 5, (int) raw (st, "seqRate"))];
}

// Valor real del parámetro como un gesto completo (un paso de deshacer)
inline void setValue (APVTS& st, const juce::String& id, float v)
{
    if (auto* p = st.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (v));
        p->endChangeGesture();
    }
}

// Notas que toca Chord Memory con la tecla key: la misma cuenta que ChordMemory::process (Inversion sube una octava las
// notas más graves; con más inversiones que notas, otra vuelta; Octave transporta). Ordenadas y sin repetir
inline std::vector<int> chordNotes (KoniSynthProcessor& koni, int key)
{
    auto& st = koni.apvts;
    const auto type = (int) raw (st, "chordType");
    const auto& table = ChordMemory::types();
    const std::vector<int> intervals = type <= 0 || type >= (int) table.size()
                                     ? ChordMemory::parse (st.state.getProperty (KoniSynthProcessor::chordLearnedProp).toString())
                                     : table[(size_t) type];
    const auto count = juce::jmin ((int) intervals.size(), ChordMemory::maxNotes);
    const auto inversion = (int) raw (st, "chordInversion"), octave = (int) raw (st, "chordOctave");
    std::vector<int> out;
    for (int i = 0; i < count; ++i)
    {
        const auto up = i < inversion % juce::jmax (1, count) ? 12 : 0;
        const auto lift = 12 * (inversion / juce::jmax (1, count));
        const auto n = key + 12 * octave + intervals[(size_t) i] + up + lift;
        if (n >= 0 && n <= 127 && std::find (out.begin(), out.end(), n) == out.end())
            out.push_back (n);
    }
    std::sort (out.begin(), out.end());
    return out;
}

// Learn de Chord Memory (lo que hacía el botón de la sección del rack): las teclas pulsadas pasan a ser el acorde y el tipo,
// a Learned. Sin teclas pulsadas no cambia nada
inline void learnChord (KoniSynthProcessor& koni)
{
    if (koni.learnChord() > 0)
        setValue (koni.apvts, "chordType", 0.0f);
}

inline juce::Font mono (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), height, bold ? juce::Font::bold : juce::Font::plain));
}

inline juce::String arrow() { return juce::String::fromUTF8 (" \xe2\x86\x92 "); } // " → "

inline juce::String signedText (int v) { return v > 0 ? "+" + juce::String (v) : juce::String (v); }
} // namespace PlayUi

//==============================================================================
// Estado compartido por baldosas y capas: qué capa está abierta o fijada y la tecla de entrada más reciente
struct PlayModel
{
    explicit PlayModel (KoniSynthProcessor& p) : koni (p), state (p.apvts) {}

    KoniSynthProcessor& koni;
    APVTS& state;
    std::array<bool, PlayUi::numKinds> open {}, pinned {};
    int lastKey = -1;                // tecla de entrada más reciente (-1: ninguna)
    std::vector<int> heldBefore;     // teclas pulsadas en la lectura anterior
    std::function<void()> changed;   // se abre o se cierra una capa
    std::function<void()> openSteps; // diálogo Edit Steps... (lo pone el editor)
    std::function<void()> openMacros; // diálogo Assign... de las macros (lo pone el editor)

    bool anyOpen() const { return std::any_of (open.begin(), open.end(), [] (bool o) { return o; }); }

    void setOpen (int k, bool on)
    {
        if (open[(size_t) k] == on)
            return;
        open[(size_t) k] = on;
        if (! on)
            pinned[(size_t) k] = false; // al reabrir, sin chincheta
        if (changed) changed();
    }
    void toggle (int k) { setOpen (k, ! open[(size_t) k]); }

    // Clic fuera o Esc: cierra las capas sin chincheta. Devuelve si cerró alguna
    bool closeUnpinned()
    {
        auto any = false;
        for (size_t k = 0; k < open.size(); ++k)
            if (open[k] && ! pinned[k])
            {
                open[k] = false;
                any = true;
            }
        if (any && changed) changed();
        return any;
    }
    void closeAll()
    {
        const auto any = anyOpen();
        open = {};
        pinned = {};
        if (any && changed) changed();
    }

    // Raíz de la vista del secuenciador: la tecla pulsada o, sin tecla, la de referencia (propiedad seqViewRoot, la misma que
    // la de la rejilla de Edit Steps...; solo de vista, se guarda con la instancia)
    int seqRoot() const { return lastKey >= 0 ? lastKey : (int) state.state.getProperty ("seqViewRoot", 48); }
    // Tecla con la que se dibuja el acorde de Chord Memory: la pulsada o, sin tecla, C4 (60)
    int chordKey() const { return lastKey >= 0 ? lastKey : 60; }

    // Tecla más reciente: la que aparece nueva entre las pulsadas (la raíz del secuenciador es la última pulsada,
    // Midi/StepSequencer.h). Sin teclas y sin secuencia sonando (Latch la mantiene), ninguna. Las teclas son las de la entrada
    // tras Transpose y escala (ChordMemory::trackInput, KoniSynth.cpp)
    void track()
    {
        const auto now = koni.chordMemory.heldNotes();
        for (const auto n : now)
            if (std::find (heldBefore.begin(), heldBefore.end(), n) == heldBefore.end())
                lastKey = n;
        if (now.empty() && koni.getSequencerStep() < 0)
            lastKey = -1;
        heldBefore = now;
    }
};

//==============================================================================
// Aspa de cierre de una capa (como la de PanelDialog, About.h): aspa de 2 px en 10 px; al pasar el ratón, fondo rojo tenue
struct PlayCloseButton : juce::Button
{
    PlayCloseButton() : juce::Button ("Close") {}
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        const auto r = getLocalBounds().toFloat().reduced (1.0f);
        if (over || down)
        {
            g.setColour (juce::Colour (0xffd04040).withAlpha (down ? 0.75f : 0.55f));
            g.fillRect (r);
        }
        const auto x = r.withSizeKeepingCentre (9.0f, 9.0f);
        g.setColour (Skin::white().withAlpha (over || down ? 1.0f : 0.7f));
        g.drawLine ({ x.getTopLeft(), x.getBottomRight() }, 2.0f);
        g.drawLine ({ x.getTopRight(), x.getBottomLeft() }, 2.0f);
    }
};

//==============================================================================
// Baldosa de la zona PLAY (100 px de alto): fila de arriba (LED On, nombre y flecha, 3..23 px), pantalla de fósforo
// (26..64 px) y botón rápido (70..96 px)
class PlayTile : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    PlayTile (PlayModel& m, int k) : model (m), kind (k)
    {
        auto& st = m.state;
        if (k != PlayUi::macros) // las macros no se encienden: siempre actúan
        {
            const juce::String onId = k == PlayUi::arp ? "arpOn" : k == PlayUi::seq ? "seqOn" : "chordOn";
            ledAttachment = std::make_unique<APVTS::ButtonAttachment> (st, onId, led);
            ledMenu = std::make_unique<ParamMenu> (st, onId, led);
            led.setTooltip (paramTooltip (st, onId));
            addAndMakeVisible (led);
        }
        if (k == PlayUi::macros)
        {
            quick.setButtonText ("Assign...");
            quick.setTooltip (assignTip);
            quick.onClick = [&m] { if (m.openMacros) m.openMacros(); };
            addAndMakeVisible (quick);
        }
        else if (k == PlayUi::chord)
        {
            // Acción, no interruptor: se ilumina con el acento mientras hay teclas pulsadas (timerCallback), que es cuando
            // hace algo
            quick.setButtonText ("Learn chord");
            quick.setTooltip (learnTip);
            quick.onClick = [&m] { PlayUi::learnChord (m.koni); };
            addAndMakeVisible (quick);
        }
        else
        {
            // Latch es un interruptor: LED como el de On (ToggleButton, KoniLookAndFeel::drawToggleButton)
            const juce::String latchId = k == PlayUi::arp ? "arpLatch" : "seqLatch";
            latch.setButtonText ("Latch");
            quickAttachment = std::make_unique<APVTS::ButtonAttachment> (st, latchId, latch);
            quickMenu = std::make_unique<ParamMenu> (st, latchId, latch);
            latch.setTooltip (paramTooltip (st, latchId));
            addAndMakeVisible (latch);
        }
        static const char* tips[PlayUi::numKinds] = {
            "Arpeggiator (every engine). Click the tile to open its controls above the keyboard. LED: on/off (right-click: MIDI "
            "Learn, reset). The screen shows mode, rate and octaves.",
            "Step sequencer (every engine). Click the tile to open its piano roll above the keyboard. LED: on/off. The screen shows "
            "the steps (height = interval) and the step that plays.",
            chordTip,
            "Performance macros: 8 knobs, each moving several parameters at once. Click the tile to open them above the keyboard. "
            "The screen shows the 8 values." };
        setTooltip (tips[k]);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        startTimerHz (20);
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (0.5f);
        const auto isOpen = model.open[(size_t) kind];
        g.setColour (Skin::c (0xff262c33));
        g.fillRect (r);
        g.setColour (isOpen ? Skin::c (0xffffb000).withAlpha (0.9f) : Skin::white().withAlpha (0.14f));
        g.drawRect (r, isOpen ? 1.5f : 1.0f);
        static const char* names[PlayUi::numKinds] = { "ARP", "SEQ", "CHORD", "MACROS" };
        g.setColour (Skin::white().withAlpha (0.92f));
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        const auto nameX = kind == PlayUi::macros ? 6 : 26; // MACROS no tiene LED: el nombre empieza a la izquierda
        g.drawFittedText (names[kind], juce::Rectangle<int> (nameX, 3, getWidth() - nameX - 22, 20), juce::Justification::centredLeft, 1, 0.8f);
        // Flecha: abajo = cerrada, arriba = abierta (la capa sale por encima del teclado)
        const auto c = chevronArea().toFloat().getCentre();
        juce::Path p;
        if (isOpen) p.addTriangle (c.x - 4.0f, c.y + 2.0f, c.x + 4.0f, c.y + 2.0f, c.x, c.y - 3.0f);
        else        p.addTriangle (c.x - 4.0f, c.y - 2.0f, c.x + 4.0f, c.y - 2.0f, c.x, c.y + 3.0f);
        g.setColour (Skin::white().withAlpha (0.7f));
        g.fillPath (p);
        const auto sc = screenArea().toFloat();
        const Skin::ScreenScope screenScope; // pantalla: colores oscuros también en el skin claro
        Skin::screen (g, sc, 0.0f);
        paintSummary (g, sc.reduced (7.0f, 6.0f));
        Skin::glass (g, sc, 0.0f);
    }

    void resized() override
    {
        led.setBounds (2, 3, 22, 20);
        quick.setBounds (4, getHeight() - 30, getWidth() - 8, 26);
        latch.setBounds (6, getHeight() - 30, getWidth() - 10, 26);
    }

    // Qué hace Learn chord, para la baldosa y la capa
    static constexpr const char* learnTip =
        "Learn chord: hold the notes of a chord on your keyboard (on screen or MIDI) and click. From then on each single key "
        "plays that chord, built on the key you press (Chord Type becomes Learned; saved with the preset). It lights up while "
        "keys are held; with no keys held it does nothing.";
    static constexpr const char* chordTip =
        "Chord memory: each key plays a chord. Click the tile to open its controls above the keyboard. LED: on/off. The screen "
        "shows the chord type and inversion.";
    static constexpr const char* assignTip =
        "Performance macros: names, assigned parameters and their From / To ranges. Assign a parameter with right-click on its "
        "control > Assign to macro.";

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (! e.mods.isPopupMenu() && getLocalBounds().contains (e.getPosition()))
            model.toggle (kind);
    }

private:
    juce::Rectangle<int> chevronArea() const { return { getWidth() - 22, 3, 18, 20 }; }
    juce::Rectangle<int> screenArea() const { return { 4, 26, getWidth() - 8, 38 }; }

    void paintSummary (juce::Graphics& g, juce::Rectangle<float> a)
    {
        auto& st = model.state;
        if (kind == PlayUi::macros)
        {
            // Las 8 macros: barra por valor (0-100 %), con un trazo en la base para las que están a 0
            const auto w = a.getWidth() / (float) PerfMacros::numMacros;
            for (int i = 0; i < PerfMacros::numMacros; ++i)
            {
                const auto v = juce::jlimit (0.0f, 1.0f, model.state.getParameter (PerfMacros::paramId (i))->getValue());
                const auto h = juce::jmax (1.5f, a.getHeight() * v);
                g.setColour (Skin::trace().withAlpha (v > 0.0f ? 1.0f : 0.35f));
                g.fillRect (juce::Rectangle<float> (a.getX() + w * (float) i + 1.0f, a.getBottom() - h, juce::jmax (1.0f, w - 2.0f), h));
            }
            return;
        }
        const auto on = PlayUi::raw (st, kind == PlayUi::arp ? "arpOn" : kind == PlayUi::seq ? "seqOn" : "chordOn") > 0.5f;
        // ARP con el secuenciador encendido: no actúa (KoniSynth.cpp: el arpegiador solo procesa con seqOn apagado)
        // CHORD en un motor de una sola voz: de cada acorde suena una nota (CommonControls.h)
        const auto inert = (kind == PlayUi::arp && PlayUi::raw (st, "seqOn") > 0.5f) || (kind == PlayUi::chord && CommonControls::chordInert (st));
        const auto ink = Skin::trace().withAlpha (inert ? 0.3f : on ? 1.0f : 0.5f);
        if (kind == PlayUi::seq)
        {
            // Pasos: altura = intervalo (-24..+24 st -> 15..100 % del alto); apagado = punto en la base; el que suena, ámbar
            const auto len = PlayUi::seqLength (st);
            const auto w = a.getWidth() / (float) len;
            const auto playing = model.koni.getSequencerStep();
            for (int i = 0; i < len; ++i)
            {
                const auto x = a.getX() + w * (float) i;
                if (PlayUi::raw (st, PlayUi::stepId ("stepOn", i)) > 0.5f)
                {
                    const auto v = PlayUi::raw (st, PlayUi::stepId ("stepNote", i));
                    const auto h = a.getHeight() * juce::jmap (v, -24.0f, 24.0f, 0.15f, 1.0f);
                    g.setColour (i == playing ? Skin::c (0xffffb000) : ink);
                    g.fillRect (juce::Rectangle<float> (x + 0.5f, a.getBottom() - h, juce::jmax (1.0f, w - 1.0f), h));
                }
                else
                {
                    g.setColour (ink.withMultipliedAlpha (0.35f));
                    g.fillRect (juce::Rectangle<float> (x + 0.5f, a.getBottom() - 1.5f, juce::jmax (1.0f, w - 1.0f), 1.5f));
                }
            }
            return;
        }
        g.setColour (ink);
        g.setFont (PlayUi::mono (13.0f));
        g.drawFittedText (summaryText(), a.toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
    }

    juce::String summaryText()
    {
        auto& st = model.state;
        if (kind == PlayUi::arp)
        {
            static const char* modes[5] = { "UP", "DOWN", "UP/DN", "RAND", "PLAYED" };
            return juce::String (modes[juce::jlimit (0, 4, (int) PlayUi::raw (st, "arpMode"))]) + " " + PlayUi::valueText (st, "arpRate")
                 + " x" + juce::String ((int) PlayUi::raw (st, "arpOctaves"));
        }
        // CHORD: tipo (Learned con su número de notas), inversión y octava si no son 0
        const auto type = (int) PlayUi::raw (st, "chordType");
        auto text = PlayUi::valueText (st, "chordType");
        if (type == 0)
            text << " (" << (int) ChordMemory::parse (st.state.getProperty (KoniSynthProcessor::chordLearnedProp).toString()).size() << ")";
        if (const auto inv = (int) PlayUi::raw (st, "chordInversion"); inv > 0)
            text << " inv" << inv;
        if (const auto oct = (int) PlayUi::raw (st, "chordOctave"); oct != 0)
            text << " " << PlayUi::signedText (oct) << "oct";
        return text;
    }

    // Repinta si cambia lo que se muestra (preset, automatización, la capa, el paso que suena)
    void timerCallback() override
    {
        auto& st = model.state;
        if (kind == PlayUi::chord)
        {
            const auto ready = ! model.koni.chordMemory.heldNotes().empty();
            const auto colour = ready ? Skin::accent().withAlpha (0.8f) : Skin::c (0xff3a3f46);
            if (quick.findColour (juce::TextButton::buttonColourId) != colour)
                quick.setColour (juce::TextButton::buttonColourId, colour);
            if (const auto inert = CommonControls::chordInert (st); inert != chordRests || getTooltip().isEmpty())
            {
                chordRests = inert;
                setTooltip (chordTip + (inert ? juce::String (" Dimmed now: this engine plays one note at a time, so only one note of the "
                                                              "chord sounds. Turn ARP on (with Into Arp) to play its notes in turn.") : juce::String()));
            }
        }
        juce::String sig;
        sig << (int) chordRests << (int) model.open[(size_t) kind] << PlayUi::raw (st, "arpOn") << PlayUi::raw (st, "seqOn") << PlayUi::raw (st, "chordOn")
            << Skin::current();
        if (kind == PlayUi::seq)
        {
            sig << "|" << model.koni.getSequencerStep() << "|" << PlayUi::seqLength (st);
            for (int i = 0; i < PlayUi::seqLength (st); ++i)
                sig << "," << PlayUi::raw (st, PlayUi::stepId ("stepNote", i)) << PlayUi::raw (st, PlayUi::stepId ("stepOn", i));
        }
        else if (kind == PlayUi::macros)
            for (int i = 0; i < PerfMacros::numMacros; ++i)
                sig << "," << model.state.getParameter (PerfMacros::paramId (i))->getValue();
        else
            sig << summaryText();
        if (sig != shown)
        {
            shown = sig;
            repaint();
        }
    }

    PlayModel& model;
    const int kind;
    juce::ToggleButton led, latch; // On y, en ARP y SEQ, Latch (los dos con LED)
    juce::TextButton quick;        // CHORD: Learn chord; MACROS: Assign...
    std::unique_ptr<APVTS::ButtonAttachment> ledAttachment, quickAttachment;
    std::unique_ptr<ParamMenu> ledMenu, quickMenu;
    juce::String shown;
    bool chordRests = false; // CHORD sin efecto en este motor (CommonControls::chordInert)
};

// Rueda de pitch o de modulación (KEYS): una fuente MIDI más, como la rueda física. Arrastrar en vertical manda pitch bend
// (0-16383, vuelve al centro al soltar) o CC 1 (0-127, se queda) por KoniSynthProcessor::screenWheel; dibuja el último valor
// que llegó a los motores (wheelShown: controlador, asignaciones, pantalla y .mid). Clic derecho: MIDI Learn por ámbito
// (destino MidiLearn::wheelBase + k) y Clear MIDI; doble clic: al centro (pitch) o a 0 (mod)
class PlayWheel : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    PlayWheel (KoniSynthProcessor& p, int wheel) : koni (p), k (wheel)
    {
        setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (Skin::c (0xff262c33));
        g.fillRect (r);
        const auto learning = koni.midiLearn.learning.load() == MidiLearn::wheelBase + k;
        g.setColour (learning ? Skin::c (0xffffb000).withAlpha (0.9f) : Skin::white().withAlpha (0.14f));
        g.drawRect (r, learning ? 1.5f : 1.0f);
        g.setColour (Skin::white().withAlpha (0.92f));
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        g.drawText (k == MidiLearn::wheelPitch ? "PITCH" : "MOD", r.withHeight (16.0f), juce::Justification::centred);
        // Ranura y rueda: estrías que corren con el valor (la rueda gira ±60° en su recorrido) y una marca clara en el valor
        const auto slot = wheelArea();
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (slot.expanded (2.0f), 3.0f);
        juce::ColourGradient body (juce::Colour (0xff15181b), 0.0f, slot.getY(), juce::Colour (0xff15181b), 0.0f, slot.getBottom(), false);
        body.addColour (0.5, juce::Colour (0xff4a525a)); // cilindro: claro en el centro, oscuro hacia los bordes
        g.setGradientFill (body);
        g.fillRoundedRectangle (slot, 2.0f);
        const auto v = shown();                                   // 0..1
        const auto angle = (v - 0.5f) * juce::MathConstants<float>::pi * 2.0f / 3.0f;
        const auto radius = slot.getHeight() * 0.5f;
        const auto cy = slot.getCentreY();
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        for (int i = -12; i <= 12; ++i)
        {
            const auto a = angle + (float) i * 0.13f;
            if (std::abs (a) >= juce::MathConstants<float>::halfPi * 0.97f)
                continue;
            const auto y = cy - radius * std::sin (a);
            g.drawLine (slot.getX() + 2.0f, y, slot.getRight() - 2.0f, y, 1.0f);
        }
        const auto my = cy - radius * std::sin (angle);
        g.setColour (Skin::c (0xffffb000).withAlpha (0.9f));
        g.fillRect (juce::Rectangle<float> (slot.getX() + 1.0f, my - 1.5f, slot.getWidth() - 2.0f, 3.0f));
        // Centro del pitch: muesca a los lados de la ranura
        if (k == MidiLearn::wheelPitch)
        {
            g.setColour (Skin::white().withAlpha (0.35f));
            g.drawLine (slot.getX() - 4.0f, cy, slot.getX() - 1.0f, cy, 1.0f);
            g.drawLine (slot.getRight() + 1.0f, cy, slot.getRight() + 4.0f, cy, 1.0f);
        }
        // Fuente asignada (vacía: la de fábrica, bend / CC 1)
        const auto src = koni.midiLearn.describeShort (MidiLearn::wheelBase + k);
        g.setColour (Skin::white().withAlpha (0.55f));
        g.setFont (juce::FontOptions (9.0f));
        g.drawText (src.isNotEmpty() ? src : juce::String (k == MidiLearn::wheelPitch ? "PB" : "1"),
                    r.withTrimmedTop (r.getHeight() - 14.0f), juce::Justification::centred);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
        {
            juce::PopupMenu m;
            addMidiLearnItems (m, koni.midiLearn, MidiLearn::wheelBase + k);
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this));
            return;
        }
        dragStart = shown();
        dragging = true;
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragging)
            return;
        // Recorrido completo en el alto de la ranura
        send (juce::jlimit (0.0f, 1.0f, dragStart - (float) e.getDistanceFromDragStartY() / juce::jmax (1.0f, wheelArea().getHeight())));
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (dragging && k == MidiLearn::wheelPitch)
            send (0.5f); // el pitch vuelve al centro, como la rueda con muelle
        dragging = false;
    }

    void mouseDoubleClick (const juce::MouseEvent&) override { send (k == MidiLearn::wheelPitch ? 0.5f : 0.0f); }

private:
    juce::Rectangle<float> wheelArea() const { return getLocalBounds().toFloat().reduced (7.0f, 0.0f).withTrimmedTop (18.0f).withTrimmedBottom (16.0f); }

    float shown() const
    {
        if (dragging)
            return local;
        const auto v = koni.wheelShown[(size_t) k].load (std::memory_order_relaxed);
        return k == MidiLearn::wheelPitch ? (float) v / 16383.0f : (float) v / 127.0f;
    }

    void send (float v01)
    {
        local = v01;
        // Pitch: el centro exacto (8192) en 0,5
        const auto v = k == MidiLearn::wheelPitch ? (v01 == 0.5f ? 8192 : juce::roundToInt (v01 * 16383.0f)) : juce::roundToInt (v01 * 127.0f);
        koni.screenWheel[(size_t) k].store (v);
        repaint();
    }

    void timerCallback() override
    {
        const auto v = koni.wheelShown[(size_t) k].load (std::memory_order_relaxed);
        const auto learning = koni.midiLearn.learning.load() == MidiLearn::wheelBase + k;
        const auto src = koni.midiLearn.describe (MidiLearn::wheelBase + k);
        // Atenuada si el motor no la sigue (la rueda se puede mover: se graba en el .mid)
        const auto inert = k == MidiLearn::wheelPitch ? CommonControls::pitchWheelInert (koni.apvts) : CommonControls::modWheelInert (koni.apvts);
        if (v != lastShown || learning != lastLearning || src != lastSource || inert != lastInert)
        {
            lastInert = inert;
            setAlpha (inert ? 0.35f : 1.0f);
            lastShown = v; lastLearning = learning; lastSource = src;
            setTooltip (juce::String (k == MidiLearn::wheelPitch ? "Pitch wheel" : "Mod wheel")
                        + ": drag up and down" + (k == MidiLearn::wheelPitch ? " (returns to centre)." : ".")
                        + " Source: " + (src.isNotEmpty() ? src : juce::String (k == MidiLearn::wheelPitch ? "pitch bend" : "CC 1"))
                        + (src.isNotEmpty() ? "" : " (default)") + ". Right-click: MIDI Learn another source."
                        + (inert ? " Dimmed: this engine does not follow it with the current settings." : ""));
            repaint();
        }
    }

    KoniSynthProcessor& koni;
    const int k;
    bool dragging = false, lastLearning = false, lastInert = false;
    float dragStart = 0.0f, local = 0.0f;
    int lastShown = -1;
    juce::String lastSource;
};

// ARP, SEQ y CHORD en fila, juntas, y a su derecha (junto al teclado, a 6 px) las ruedas de pitch y modulación: 3 · 108 + 6 +
// 2 · 30 + 4 = 394 px. La baldosa MACROS va aparte, a la derecha del teclado (PlayDock::macroTile)
class PlayTileStrip : public juce::Component
{
public:
    static constexpr int tileWidth = 108, tileGap = 0, wheelsGap = 6, wheelWidth = 30, wheelGap = 4;
    static constexpr int wheelsWidth = 2 * wheelWidth + wheelGap;
    static constexpr int stripTiles = PlayUi::macros; // ARP, SEQ y CHORD
    static_assert (stripTiles * tileWidth + (stripTiles - 1) * tileGap + wheelsGap == ScaleBar::playColumn); // pie: Transpose bajo PITCH
    static constexpr int preferredWidth = stripTiles * tileWidth + (stripTiles - 1) * tileGap + wheelsGap + wheelsWidth;

    explicit PlayTileStrip (PlayModel& m) : pitch (m.koni, MidiLearn::wheelPitch), mod (m.koni, MidiLearn::wheelMod)
    {
        for (int k = 0; k < stripTiles; ++k)
        {
            tiles[(size_t) k] = std::make_unique<PlayTile> (m, k);
            addAndMakeVisible (*tiles[(size_t) k]);
        }
        addAndMakeVisible (pitch);
        addAndMakeVisible (mod);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        mod.setBounds (r.removeFromRight (wheelWidth));
        r.removeFromRight (wheelGap);
        pitch.setBounds (r.removeFromRight (wheelWidth));
        r.removeFromRight (wheelsGap);
        const auto w = (r.getWidth() - (stripTiles - 1) * tileGap) / stripTiles;
        for (auto& t : tiles)
        {
            t->setBounds (r.removeFromLeft (w));
            r.removeFromLeft (tileGap);
        }
    }

private:
    std::array<std::unique_ptr<PlayTile>, (size_t) stripTiles> tiles;
    PlayWheel pitch, mod;
};

//==============================================================================
// Pantalla de la capa ARP: tempo efectivo y su fuente, y la vista del patrón con las teclas pulsadas
class PlayArpScreen : public juce::Component, private juce::Timer
{
public:
    explicit PlayArpScreen (PlayModel& m) : model (m) { startTimerHz (10); }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        const Skin::ScreenScope screenScope; // pantalla: colores oscuros también en el skin claro
        Skin::screen (g, r, 0.0f);
        auto a = r.reduced (10.0f, 8.0f);
        g.setFont (PlayUi::mono (13.0f));
        g.setColour (Skin::trace());
        const auto lineH = juce::jmin (18.0f, a.getHeight() / 3.0f);
        for (const auto& line : lines())
            g.drawFittedText (line, a.removeFromTop (lineH).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
        Skin::glass (g, r, 0.0f);
    }

private:
    juce::StringArray lines()
    {
        auto& st = model.state;
        juce::StringArray out;
        // Tempo del arpegiador: el del host si lo da; si no, Arp BPM (la perilla Tempo de Master). Params::tempoBpm es ese
        // tempo efectivo (KoniSynth.cpp). Con los motores de ritmo propio (VL-1, Omnichord, Drum Machine) el aviso del display
        // sigue a su reloj; entonces "host" se deduce de que el tempo difiere de Arp BPM (igual al del host: no se distingue)
        const auto tempo = model.koni.getParams().tempoBpm.load();
        const auto arpBpm = (double) PlayUi::raw (st, "arpBpm");
        const auto eng = (int) PlayUi::raw (st, "engine");
        const auto fromHost = eng != 2 && eng != 4 && eng != 5 ? model.koni.isDisplayBpmFromHost() : std::abs (tempo - arpBpm) > 0.01;
        out.add ("Tempo " + juce::String (tempo, 1) + " BPM" + (fromHost ? juce::String (" (host)  clock: host")
                                                                         : juce::String (" (Master Tempo)  clock: internal")));
        if (PlayUi::raw (st, "seqOn") > 0.5f)
        {
            out.add ("Sequencer on: it replaces the arpeggiator.");
            return out;
        }
        const auto& held = model.heldBefore;
        if (held.empty())
        {
            out.add ("Hold keys to see the pattern.");
            return out;
        }
        // Patrón como Midi/Arpeggiator.h: notas ordenadas por octavas; Down al revés; Up/Down sin repetir los extremos
        // (2 · total - 2 pasos); Random y As Played no se pueden prever (el orden de pulsación no se conoce aquí)
        const auto mode = (int) PlayUi::raw (st, "arpMode");
        const auto octaves = juce::jlimit (1, 4, (int) PlayUi::raw (st, "arpOctaves"));
        juce::StringArray in;
        for (const auto n : held) in.add (SeqGrid::noteName (n));
        if (mode == 3 || mode == 4)
        {
            out.add (in.joinIntoString (" ") + PlayUi::arrow() + (mode == 3 ? "random order" : "in the order played")
                     + (octaves > 1 ? ", " + juce::String (octaves) + " octaves" : juce::String()));
            return out;
        }
        std::vector<int> up;
        for (int o = 0; o < octaves; ++o)
            for (const auto n : held)
                if (n + 12 * o <= 127) up.push_back (n + 12 * o);
        auto pattern = up;
        if (mode == 1)
            std::reverse (pattern.begin(), pattern.end());
        else if (mode == 2)
            for (int i = (int) up.size() - 2; i >= 1; --i) pattern.push_back (up[(size_t) i]);
        juce::StringArray steps;
        for (size_t i = 0; i < pattern.size() && i < 12; ++i) steps.add (SeqGrid::noteName (pattern[i]));
        out.add (in.joinIntoString (" ") + PlayUi::arrow() + steps.joinIntoString (" ") + (pattern.size() > 12 ? " ..." : ""));
        return out;
    }

    void timerCallback() override
    {
        if (! isShowing()) // capa cerrada: nada que repintar
            return;
        const auto text = lines().joinIntoString ("\n") + juce::String (Skin::current());
        if (text != shown)
        {
            shown = text;
            repaint();
        }
    }

    PlayModel& model;
    juce::String shown;
};

//==============================================================================
// Pantalla de la capa CHORD: el acorde de la tecla pulsada (sin tecla, C4) en un teclado pequeño y en texto
class PlayChordKeys : public juce::Component, private juce::Timer
{
public:
    explicit PlayChordKeys (PlayModel& m) : model (m) { startTimerHz (10); }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        const Skin::ScreenScope screenScope; // pantalla: colores oscuros también en el skin claro
        Skin::screen (g, r, 0.0f);
        auto a = r.reduced (9.0f, 7.0f);
        const auto key = model.chordKey();
        const auto notes = PlayUi::chordNotes (model.koni, key);
        // Teclado: de la C de la octava más grave (tecla o acorde) a 2 octavas como mínimo o hasta la nota más aguda
        auto lo = notes.empty() ? key : juce::jmin (key, notes.front());
        lo -= lo % 12;
        auto hi = juce::jmax (lo + 23, notes.empty() ? key : notes.back());
        hi = juce::jmin (127, hi + 11 - hi % 12);
        int whites = 0;
        for (int n = lo; n <= hi; ++n) whites += juce::MidiMessage::isMidiNoteBlack (n) ? 0 : 1;
        const auto kb = a.removeFromLeft (juce::jmin (a.getWidth() * 0.55f, (float) whites * 13.0f));
        a.removeFromLeft (10.0f);
        const auto ww = kb.getWidth() / (float) juce::jmax (1, whites);
        const auto inChord = [&notes] (int n) { return std::find (notes.begin(), notes.end(), n) != notes.end(); };
        int w = 0;
        for (int n = lo; n <= hi; ++n) // blancas
        {
            if (juce::MidiMessage::isMidiNoteBlack (n)) continue;
            const juce::Rectangle<float> k (kb.getX() + ww * (float) w++, kb.getY(), ww - 1.0f, kb.getHeight());
            g.setColour (inChord (n) ? Skin::c (0xffffb000) : Skin::white().withAlpha (0.8f));
            g.fillRect (k);
            if (n == key) { g.setColour (Skin::trace()); g.drawRect (k, 1.5f); }
        }
        w = 0;
        for (int n = lo; n <= hi; ++n) // negras, sobre la junta de su blanca anterior
        {
            if (! juce::MidiMessage::isMidiNoteBlack (n)) { ++w; continue; }
            const juce::Rectangle<float> k (kb.getX() + ww * (float) w - ww * 0.32f, kb.getY(), ww * 0.64f, kb.getHeight() * 0.6f);
            g.setColour (inChord (n) ? Skin::c (0xffb07800) : Skin::black());
            g.fillRect (k);
            if (n == key) { g.setColour (Skin::trace()); g.drawRect (k, 1.5f); }
        }
        g.setFont (PlayUi::mono (13.0f));
        g.setColour (Skin::trace());
        const auto lineH = juce::jmin (18.0f, a.getHeight() / 2.0f);
        auto& st = model.state;
        if (notes.empty())
        {
            g.drawFittedText ("Learned: no chord yet. Hold its keys and click Learn chord.", a.toNearestInt(), juce::Justification::centredLeft, 2, 0.7f);
        }
        else
        {
            juce::StringArray names, steps;
            for (const auto n : notes) { names.add (SeqGrid::noteName (n)); steps.add (PlayUi::signedText (n - key)); }
            const auto inv = (int) PlayUi::raw (st, "chordInversion");
            g.drawFittedText (SeqGrid::noteName (key) + PlayUi::arrow() + names.joinIntoString (" ") + (inv > 0 ? " (inv " + juce::String (inv) + ")" : juce::String()),
                              a.removeFromTop (lineH).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
            g.drawFittedText ("intervals " + steps.joinIntoString (" ") + (model.lastKey < 0 ? "  (no key held: C4)" : ""),
                              a.removeFromTop (lineH).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
        }
        Skin::glass (g, r, 0.0f);
    }

private:
    void timerCallback() override
    {
        if (! isShowing())
            return;
        juce::String sig;
        for (const auto n : PlayUi::chordNotes (model.koni, model.chordKey())) sig << n << ",";
        sig << model.chordKey() << "|" << model.lastKey << "|" << PlayUi::raw (model.state, "chordInversion") << Skin::current();
        if (sig != shown)
        {
            shown = sig;
            repaint();
        }
    }

    PlayModel& model;
    juce::String shown;
};

//==============================================================================
// Capa SEQ: piano roll pequeño. Filas = semitonos (25 = dos octavas alrededor de la raíz: +12 arriba, -12 abajo; teclas
// negras sombreadas; rótulo en cada C y en la raíz); columnas = pasos agrupados por pulso según Rate (4 px entre pulsos),
// seqMaxSteps columnas (16 o 32: ~80 o ~40 px en una ventana maximizada). Paso activo = celda iluminada en su fila con el
// nombre de la nota encima; Tie = la celda llega hasta el paso siguiente; apagado = sin celda; el que suena, en ámbar; los de
// más allá de la longitud, atenuados. Intervalo fuera de ±12 (el rango es ±24): flecha en el borde con el nombre de la nota.
// Debajo de cada columna: LED On (stepOnN) y TIE (stepTieN), con MIDI Learn y Reset.
// Edición como en SeqGrid (UI/SequencerPanel.h): clic en una celda = ese intervalo (y enciende el paso); arrastre vertical =
// sigue al ratón fila a fila (pasado el borde, hasta ±24; Shift: por octavas desde el valor del clic); rueda = ±1 st (Shift
// ±12); doble clic = 0; clic derecho = paso encendido / apagado. Las notas se nombran desde la tecla pulsada; sin tecla, desde
// la raíz de referencia (seqViewRoot)
class PlaySeqRoll : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit PlaySeqRoll (PlayModel& m) : model (m)
    {
        auto& st = m.state;
        for (int i = 0; i < PlayUi::seqMaxSteps; ++i)
        {
            auto& c = cols[(size_t) i];
            const auto onId = PlayUi::stepId ("stepOn", i), tieId = PlayUi::stepId ("stepTie", i);
            if (st.getParameter (onId) != nullptr) // (con más columnas que parámetros, la columna queda sin mandos)
            {
                c.onAttachment = std::make_unique<APVTS::ButtonAttachment> (st, onId, c.on);
                c.onMenu = std::make_unique<ParamMenu> (st, onId, c.on);
                c.on.setTooltip (paramTooltip (st, onId));
                addAndMakeVisible (c.on);
            }
            if (st.getParameter (tieId) != nullptr)
            {
                c.tie.setClickingTogglesState (true);
                c.tieAttachment = std::make_unique<APVTS::ButtonAttachment> (st, tieId, c.tie);
                c.tieMenu = std::make_unique<ParamMenu> (st, tieId, c.tie);
                c.tie.setTooltip (paramTooltip (st, tieId));
                addAndMakeVisible (c.tie);
            }
        }
        setTooltip ("Step piano roll: click a cell to set that step's interval (from the key you hold; with no key, from Root). Drag "
                    "up/down: semitones (Shift: octaves); wheel: +/-1 st (Shift: 12); double-click: 0; right-click: step on/off. "
                    "Arrows at the edges: steps beyond +/-12 st.");
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        auto& st = model.state;
        const auto sc = screenArea().toFloat();
        const Skin::ScreenScope screenScope; // pantalla: colores oscuros también en el skin claro
        Skin::screen (g, sc, 0.0f);
        const auto a = rollArea().toFloat();
        const auto rh = a.getHeight() / 25.0f;
        const auto root = model.seqRoot();
        g.setFont (juce::FontOptions (10.0f));
        for (int r = 0; r < 25; ++r) // filas: +12 arriba ... -12 abajo
        {
            const auto v = 12 - r, n = root + v;
            const juce::Rectangle<float> row (a.getX(), a.getY() + rh * (float) r, a.getWidth(), rh);
            if (n < 0 || n > 127)
                continue;
            if (juce::MidiMessage::isMidiNoteBlack (n))
            {
                g.setColour (Skin::black().withAlpha (0.35f));
                g.fillRect (row);
            }
            if (n % 12 == 0 || v == 0)
            {
                g.setColour (Skin::trace().withAlpha (v == 0 ? 0.22f : 0.12f));
                g.fillRect (row.withY (row.getBottom() - 1.0f).withHeight (1.0f));
                g.setColour (Skin::trace().withAlpha (v == 0 ? 0.9f : 0.6f));
                g.drawText (SeqGrid::noteName (n), juce::Rectangle<float> (sc.getX() + 6.0f, row.getCentreY() - 6.0f, (float) gutter - 4.0f, 12.0f),
                            juce::Justification::centredLeft);
            }
        }
        const auto len = PlayUi::seqLength (st), perBeat = PlayUi::stepsPerBeat (st);
        for (int i = 0; i < PlayUi::seqMaxSteps; ++i) // pulsos y paso que suena
        {
            const auto col = column (i);
            if (i > 0 && i % perBeat == 0)
            {
                g.setColour (Skin::trace().withAlpha (0.18f));
                g.fillRect (juce::Rectangle<float> (col.getX() - (float) beatGap * 0.5f - 0.5f, a.getY(), 1.0f, a.getHeight()));
            }
            if (i == playing && i < len)
            {
                g.setColour (Skin::c (0xff42a2c8).withAlpha (0.22f));
                g.fillRect (col);
            }
        }
        for (int i = 0; i < PlayUi::seqMaxSteps; ++i) // celdas
        {
            if (! on (i))
                continue;
            const auto col = column (i);
            const auto v = note (i);
            const auto active = i < len;
            const auto ink = (i == playing && active ? Skin::c (0xffffb000) : Skin::trace()).withAlpha (active ? 1.0f : 0.4f);
            const auto name = SeqGrid::noteName (root + v);
            g.setColour (ink);
            if (std::abs (v) <= 12)
            {
                const auto y = a.getY() + rh * (float) (12 - v);
                // Ligadura: la celda llega al comienzo del paso siguiente (el último paso ligado, al final de su columna)
                const auto right = tie (i) ? (i + 1 < PlayUi::seqMaxSteps ? column (i + 1).getX() + 1.0f : col.getRight()) : col.getRight() - 2.0f;
                g.fillRoundedRectangle (juce::Rectangle<float> (col.getX() + 1.0f, y + 1.0f, right - col.getX() - 1.0f, juce::jmax (2.0f, rh - 2.0f)), 1.5f);
                if (col.getWidth() >= 16.0f)
                    g.drawText (name, juce::Rectangle<float> (col.getX() + 1.0f, y - 11.0f, col.getWidth() + 14.0f, 11.0f), juce::Justification::centredLeft);
            }
            else // fuera de ±12: flecha en el borde y el nombre junto a ella
            {
                const auto top = v > 0;
                const auto cx = col.getCentreX(), tipY = top ? a.getY() + 2.0f : a.getBottom() - 2.0f;
                juce::Path p;
                p.addTriangle (cx - 4.0f, tipY + (top ? 6.0f : -6.0f), cx + 4.0f, tipY + (top ? 6.0f : -6.0f), cx, tipY);
                g.fillPath (p);
                g.drawText (name, juce::Rectangle<float> (col.getX(), top ? tipY + 7.0f : tipY - 18.0f, col.getWidth() + 14.0f, 11.0f),
                            juce::Justification::centredLeft);
            }
        }
        for (int i = len; i < PlayUi::seqMaxSteps; ++i) // más allá de la longitud: atenuados
        {
            g.setColour (Skin::black().withAlpha (0.45f));
            g.fillRect (column (i));
        }
        g.setColour (Skin::trace().withAlpha (0.55f));
        g.drawText (model.lastKey >= 0 ? "Key " + SeqGrid::noteName (root) : "Root " + SeqGrid::noteName (root) + " (no key held)",
                    juce::Rectangle<float> (a.getRight() - 170.0f, a.getY(), 166.0f, 12.0f), juce::Justification::centredRight);
        Skin::glass (g, sc, 0.0f);
    }

    void resized() override
    {
        const auto y = getHeight() - strip;
        for (int i = 0; i < PlayUi::seqMaxSteps; ++i)
        {
            const auto col = column (i);
            auto b = juce::Rectangle<int> (juce::roundToInt (col.getX()), y, juce::roundToInt (col.getWidth()), strip).reduced (1, 2);
            auto& c = cols[(size_t) i];
            c.on.setBounds (b.removeFromLeft (16));
            c.tie.setBounds (b.removeFromLeft (juce::jmin (b.getWidth(), 34)));
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        dragStep = -1;
        const auto i = stepAt (e.position);
        if (i < 0)
            return;
        if (e.mods.isPopupMenu())
        {
            PlayUi::setValue (model.state, PlayUi::stepId ("stepOn", i), on (i) ? 0.0f : 1.0f);
            return;
        }
        if (! on (i))
            PlayUi::setValue (model.state, PlayUi::stepId ("stepOn", i), 1.0f);
        dragStartValue = intervalAt (e.position.y);
        if (auto* p = param ("stepNote", i))
        {
            dragStep = i;
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 ((float) dragStartValue));
        }
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        auto* p = dragStep >= 0 ? param ("stepNote", dragStep) : nullptr;
        if (p == nullptr)
            return;
        auto v = intervalAt (e.position.y);
        if (e.mods.isShiftDown())
            v = dragStartValue + 12 * juce::roundToInt ((float) (v - dragStartValue) / 12.0f);
        p->setValueNotifyingHost (p->convertTo0to1 ((float) juce::jlimit (-24, 24, v)));
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (auto* p = dragStep >= 0 ? param ("stepNote", dragStep) : nullptr)
            p->endChangeGesture();
        dragStep = -1;
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        if (const auto i = stepAt (e.position); i >= 0)
            PlayUi::setValue (model.state, PlayUi::stepId ("stepNote", i), 0.0f);
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        const auto i = stepAt (e.position);
        if (i < 0 || w.deltaY == 0.0f || ! on (i))
            return;
        PlayUi::setValue (model.state, PlayUi::stepId ("stepNote", i),
                          (float) juce::jlimit (-24, 24, note (i) + (w.deltaY > 0.0f ? 1 : -1) * (e.mods.isShiftDown() ? 12 : 1)));
    }

private:
    static constexpr int gutter = 34, strip = 24, beatGap = 4;

    // Geometría: pantalla arriba (la tira de LED / TIE debajo, 24 px); dentro, columna de rótulos (34 px) y la rejilla
    juce::Rectangle<int> screenArea() const { return getLocalBounds().withTrimmedBottom (strip + 2); }
    juce::Rectangle<int> rollArea() const { return screenArea().reduced (4).withTrimmedLeft (gutter).withTrimmedTop (10); }
    juce::Rectangle<float> column (int i) const
    {
        const auto a = rollArea().toFloat();
        const auto perBeat = PlayUi::stepsPerBeat (model.state);
        const auto groups = (PlayUi::seqMaxSteps + perBeat - 1) / perBeat;
        const auto w = (a.getWidth() - (float) (beatGap * (groups - 1))) / (float) PlayUi::seqMaxSteps;
        return { a.getX() + w * (float) i + (float) (beatGap * (i / perBeat)), a.getY(), w, a.getHeight() };
    }
    int stepAt (juce::Point<float> p) const
    {
        if (! screenArea().toFloat().contains (p))
            return -1;
        for (int i = 0; i < PlayUi::seqMaxSteps; ++i)
            if (p.x >= column (i).getX() && p.x < column (i).getRight() + (float) beatGap)
                return i;
        return -1;
    }
    // Intervalo de la fila bajo y (fuera de la rejilla sigue contando filas: hasta ±24)
    int intervalAt (float y) const
    {
        const auto a = rollArea().toFloat();
        return juce::jlimit (-24, 24, 12 - (int) std::floor ((y - a.getY()) / (a.getHeight() / 25.0f)));
    }

    juce::RangedAudioParameter* param (const char* base, int i) const { return model.state.getParameter (PlayUi::stepId (base, i)); }
    int note (int i) const { return (int) PlayUi::raw (model.state, PlayUi::stepId ("stepNote", i)); }
    bool on (int i) const { return PlayUi::raw (model.state, PlayUi::stepId ("stepOn", i)) > 0.5f; }
    bool tie (int i) const { return PlayUi::raw (model.state, PlayUi::stepId ("stepTie", i)) > 0.5f; }

    // Repinta si cambia el paso que suena o cualquier valor (como SeqGrid); con otro Rate, recoloca los LED / TIE
    void timerCallback() override
    {
        if (! isShowing())
            return;
        auto& st = model.state;
        const auto perBeat = PlayUi::stepsPerBeat (st), len = PlayUi::seqLength (st);
        if (perBeat != shownPerBeat)
        {
            shownPerBeat = perBeat;
            resized();
        }
        if (len != shownLength)
        {
            shownLength = len;
            for (int i = 0; i < PlayUi::seqMaxSteps; ++i)
            {
                cols[(size_t) i].on.setAlpha (i < len ? 1.0f : 0.45f);
                cols[(size_t) i].tie.setAlpha (i < len ? 1.0f : 0.45f);
            }
        }
        double h = model.koni.getSequencerStep() * 7.0 + len * 131.0 + perBeat * 977.0 + model.seqRoot() * 3.0 + (model.lastKey >= 0 ? 0.5 : 0.0)
                 + Skin::current() * 7919.0;
        for (int i = 0; i < PlayUi::seqMaxSteps; ++i) h = h * 1.0001 + note (i) * 3.0 + (on (i) ? 1.0 : 0.0) + (tie (i) ? 2.0 : 0.0);
        if (h != lastHash)
        {
            lastHash = h;
            playing = model.koni.getSequencerStep();
            repaint();
        }
    }

    // TIE en una columna estrecha (con 32 pasos quedan unos 22 px junto al LED): el texto de TextButton de V4 deja 7 px de
    // margen por lado y se queda en "..."; aquí, letra de 10 px sin margen lateral y estrechable hasta el 60 %
    struct TieButton : juce::TextButton
    {
        TieButton() : juce::TextButton ("TIE") {}
        void paintButton (juce::Graphics& g, bool over, bool down) override
        {
            getLookAndFeel().drawButtonBackground (g, *this, findColour (getToggleState() ? buttonOnColourId : buttonColourId), over, down);
            g.setColour (findColour (getToggleState() ? textColourOnId : textColourOffId).withMultipliedAlpha (isEnabled() ? 1.0f : 0.5f));
            g.setFont (juce::FontOptions (juce::jmin (10.0f, (float) getHeight() * 0.6f)));
            g.drawFittedText (getButtonText(), getLocalBounds().reduced (1, 0), juce::Justification::centred, 1, 0.6f);
        }
    };

    struct Column
    {
        juce::ToggleButton on;
        TieButton tie;
        std::unique_ptr<APVTS::ButtonAttachment> onAttachment, tieAttachment;
        std::unique_ptr<ParamMenu> onMenu, tieMenu;
    };

    PlayModel& model;
    std::array<Column, (size_t) PlayUi::seqMaxSteps> cols;
    int playing = -1, dragStep = -1, dragStartValue = 0, shownPerBeat = -1, shownLength = -1;
    double lastHash = -1.0;
};

//==============================================================================
// Una capa: la sección (Section de Widgets.h, con sus mandos, MIDI Learn y Reset con el clic derecho en el marco) y, en la
// banda del título, la chincheta y la X
class PlayCard : public juce::Component
{
public:
    PlayCard (PlayModel& m, int k, const juce::String& title) : section (title), model (m), kind (k)
    {
        addAndMakeVisible (section);
        pin.setClickingTogglesState (true);
        pin.setTooltip ("Pin: keep this panel open while you play (a click outside does not close it).");
        pin.onClick = [this] { model.pinned[(size_t) kind] = pin.getToggleState(); };
        addAndMakeVisible (pin);
        closeButton.setTooltip ("Close (also Esc, a click outside or its tile).");
        closeButton.onClick = [this] { model.setOpen (kind, false); };
        addAndMakeVisible (closeButton);
    }

    void paint (juce::Graphics& g) override { Skin::paintBackground (g, getLocalBounds(), juce::Colour (0xff22272e)); }

    void resized() override
    {
        section.setBounds (getLocalBounds());
        // A la izquierda del tornillo de la derecha de la banda (Ø 7 px centrado a 11 px del borde, con el avellanado de
        // width - 15,5 a width - 6,5 px; KoniLookAndFeel::drawGroupComponentOutline): la X acaba a 17 px del borde
        closeButton.setBounds (getWidth() - 39, 1, 22, 18);
        pin.setBounds (getWidth() - 63, 1, 22, 18);
    }

    void syncPin() { pin.setToggleState (model.pinned[(size_t) kind], juce::dontSendNotification); }

    Section section;

private:
    PlayModel& model;
    const int kind;
    PresetBar::IconButton pin { PresetBar::IconButton::Icon::pin, "Pin" };
    PlayCloseButton closeButton;
};

//==============================================================================
// Las capas, por delante del rack. El componente no recibe clics fuera de sus tarjetas (setInterceptsMouseClicks (false,
// true)): el margen de la sombra deja pasar el ratón al rack. Su área la da el editor (setAnchor): el hueco entre el borde
// de arriba del rack y el teclado; las tarjetas se apilan desde abajo
class PlayLayer : public juce::Component, private juce::Timer
{
public:
    static constexpr int shortHeight = 128, seqHeight = 260, gap = 6, shadow = 12, macroCardWidth = 640;

    explicit PlayLayer (PlayModel& m) : model (m), arpScreen (m), chordKeys (m), roll (m),
                                        arpCard (m, PlayUi::arp, "Arpeggiator"), seqCard (m, PlayUi::seq, "Sequencer"),
                                        chordCard (m, PlayUi::chord, "Chord Memory"), macroCard (m, PlayUi::macros, "Macros")
    {
        auto& st = m.state;
        setInterceptsMouseClicks (false, true);
        // Arpegiador: todos sus mandos; su tempo (arpBpm) es la perilla Tempo de Master: aquí solo se muestra (pantalla)
        arpCard.section.withToggle (st, "arpOn").withCombo (st, "arpMode").withExtraToggle (st, "arpLatch", "Latch")
                       .withKnob (st, "arpRate", "Rate").withKnob (st, "arpOctaves", "Octaves").withKnob (st, "arpGate", "Gate")
                       .withKnob (st, "arpOneShot", "1-Shot").withRightBody (arpScreen, 240);
        // Chord Memory (Midi/ChordMemory.h): Learn toma las teclas pulsadas (y pasa el tipo a Learned)
        chordCard.section.withToggle (st, "chordOn").withCombo (st, "chordType").withExtraToggle (st, "chordIntoArp", "Into Arp")
                         .withHeaderButton ("Learn chord", PlayTile::learnTip, [&m] { PlayUi::learnChord (m.koni); })
                         .withKnob (st, "chordInversion", "Inversion").withKnob (st, "chordOctave", "Octave")
                         .withRightBody (chordKeys, 240);
        // Secuenciador: On, Latch, Edit Steps... (el diálogo de siempre: rejilla con teclado, copiar / pegar), Root de la vista,
        // Rate, Gate y la longitud; a la derecha, el piano roll. El Reset de la sección incluye las notas de los pasos (sus
        // On y Tie ya están en la sección: sus mandos)
        for (int n = 24; n <= 84; ++n) rootBox.addItem (SeqGrid::noteName (n), n + 1);
        rootBox.setTooltip ("Root used to name the notes when no key is held (view only: the sequence always follows the key you "
                            "play). The same reference as in Edit Steps...");
        rootBox.onChange = [this] { model.state.state.setProperty ("seqViewRoot", rootBox.getSelectedId() - 1, nullptr); roll.repaint(); };
        seqCard.section.withToggle (st, "seqOn").withExtraToggle (st, "seqLatch", "Latch")
                       .withHeaderButton ("Edit Steps...", "Open the step sequencer dialog: the step grid with keyboard editing, copy and "
                                          "paste, and the slider view.", [&m] { if (m.openSteps) m.openSteps(); })
                       .withResetSource ([]
                                         {
                                             juce::StringArray ids;
                                             for (int i = 0; i < PlayUi::seqMaxSteps; ++i) ids.add (PlayUi::stepId ("stepNote", i));
                                             return ids;
                                         })
                       .withHeaderControl ("Root", rootBox, 72)
                       .withKnob (st, "seqRate", "Rate").withKnob (st, "seqGate", "Gate").withKnob (st, "seqLegato", "Legato")
                       .withKnob (st, PlayUi::seqLengthId, "Length")
                       .withRightBody (roll, 400);
        // Macros de interpretación (Params/PerfMacros.h): 8 perillas con el nombre de cada macro (timerCallback lo sigue)
        macroCard.section.withHeaderButton ("Assign...", PlayTile::assignTip, [&m] { if (m.openMacros) m.openMacros(); });
        for (int k = 0; k < PerfMacros::numMacros; ++k)
            macroCard.section.withKnob (st, PerfMacros::paramId (k), m.koni.perfMacros.name (k));
        for (auto* c : { &arpCard, &seqCard, &chordCard, &macroCard })
            addChildComponent (*c);
        startTimerHz (10);
    }

    bool available = true; // el teclado acoplado o flotante (plegado: false)

    int wantedHeight() const
    {
        const auto shortOpen = model.open[PlayUi::arp] || model.open[PlayUi::chord];
        const auto parts = (int) model.open[PlayUi::seq] + (int) shortOpen + (int) model.open[PlayUi::macros];
        return (model.open[PlayUi::seq] ? seqHeight : 0) + (shortOpen ? shortHeight : 0) + (model.open[PlayUi::macros] ? shortHeight : 0)
             + juce::jmax (0, parts - 1) * gap;
    }

    // Área en la que puede ir la capa (coordenadas del padre); se ancla abajo
    void setAnchor (juce::Rectangle<int> a)
    {
        anchor = a;
        place();
    }
    int anchorHeight() const { return anchor.getHeight(); }

    void place()
    {
        const auto wanted = wantedHeight();
        const auto show = wanted > 0 && available && ! anchor.isEmpty();
        setVisible (show);
        for (auto* c : { &arpCard, &seqCard, &chordCard, &macroCard })
            c->syncPin();
        if (! show)
            return;
        const auto cards = anchor.withTop (juce::jmax (anchor.getY(), anchor.getBottom() - wanted));
        setBounds (cards.withTop (cards.getY() - shadow).expanded (shadow, 0)); // margen de la sombra arriba y a los lados
        auto local = cards.translated (-getX(), -getY());
        const auto shortOpen = model.open[PlayUi::arp] || model.open[PlayUi::chord];
        seqCard.setVisible (model.open[PlayUi::seq]);
        arpCard.setVisible (model.open[PlayUi::arp]);
        chordCard.setVisible (model.open[PlayUi::chord]);
        macroCard.setVisible (model.open[PlayUi::macros]);
        if (model.open[PlayUi::seq]) // SEQ abajo, junto al teclado; si no cabe todo, cede alto (mínimo 120 px)
        {
            const auto h = juce::jmin (seqHeight, local.getHeight() - (shortOpen ? shortHeight + gap : 0));
            seqCard.setBounds (local.removeFromBottom (juce::jmax (120, h)));
            local.removeFromBottom (gap);
        }
        if (shortOpen) // ARP a la izquierda y CHORD a la derecha, mitad y mitad
        {
            const auto row = local.removeFromBottom (juce::jmin (shortHeight, juce::jmax (0, local.getHeight())));
            const auto half = (row.getWidth() - gap) / 2;
            arpCard.setBounds (row.withWidth (half));
            chordCard.setBounds (row.withTrimmedLeft (row.getWidth() - half));
            local.removeFromBottom (gap);
        }
        if (model.open[PlayUi::macros]) // MACROS arriba, a la derecha (sobre su baldosa): 8 perillas
            macroCard.setBounds (local.removeFromBottom (juce::jmin (shortHeight, juce::jmax (0, local.getHeight())))
                                      .removeFromRight (juce::jmin (local.getWidth(), macroCardWidth)));
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        // Sombra proyectada hacia arriba (la capa flota sobre el rack, anclada al teclado)
        for (auto* c : { &arpCard, &seqCard, &chordCard, &macroCard })
            if (c->isVisible())
                juce::DropShadow (juce::Colours::black.withAlpha (0.7f), shadow, { 0, -3 }).drawForRectangle (g, c->getBounds());
    }

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey)
            return model.closeUnpinned();
        return false;
    }

private:
    // Mandos sin efecto atenuados al 35 % (como updateInert del editor): con el secuenciador encendido, el arpegiador no actúa
    // (KoniSynth.cpp lo salta); su On sigue a pleno para poder apagarlo. Además, la Root de la vista sigue a la propiedad si la
    // cambia Edit Steps...
    void timerCallback() override
    {
        auto inert = PlayUi::raw (model.state, "seqOn") > 0.5f;
        const auto dim = [&inert] (juce::Component* c) { if (c != nullptr && c->getAlpha() != (inert ? 0.35f : 1.0f)) c->setAlpha (inert ? 0.35f : 1.0f); };
        auto& sec = arpCard.section;
        dim (&sec.comboComponent());
        dim (&sec.extraToggleComponent());
        for (const auto* id : { "arpRate", "arpOctaves", "arpGate", "arpOneShot" })
            dim (sec.knobFor (id));
        // Chord Memory en un motor de una sola voz; Into Arp sigue a pleno: con ARP encendido, es lo que lo hace útil
        inert = CommonControls::chordInert (model.state);
        dim (&chordCard.section.comboComponent());
        for (const auto* id : { "chordInversion", "chordOctave" })
            dim (chordCard.section.knobFor (id));
        for (int k = 0; k < PerfMacros::numMacros; ++k) // nombres de las macros (editados en Assign... o al cargar un preset)
            if (auto* knob = macroCard.section.knob ((size_t) k); knob != nullptr && knob->name != model.koni.perfMacros.name (k))
            {
                knob->name = model.koni.perfMacros.name (k);
                knob->repaint();
            }
        const auto root = (int) model.state.state.getProperty ("seqViewRoot", 48) + 1;
        if (rootBox.getSelectedId() != root)
            rootBox.setSelectedId (root, juce::dontSendNotification);
    }

    PlayModel& model;
    juce::Rectangle<int> anchor;
    // Cuerpos de las secciones antes que las tarjetas: se destruyen después
    PlayArpScreen arpScreen;
    PlayChordKeys chordKeys;
    PlaySeqRoll roll;
    juce::ComboBox rootBox;
    PlayCard arpCard, seqCard, chordCard, macroCard;
};

//==============================================================================
// Conjunto que usa el editor: las baldosas (tiles) y la capa (layer), con el estado compartido. El editor coloca las
// baldosas en la banda del teclado y da a la capa su área (setAnchor); onLayerChanged le avisa al abrir o cerrar (ventana del
// teclado flotante: crece o encoge)
class PlayDock : private juce::Timer
{
public:
    static constexpr int tilesWidth = PlayTileStrip::preferredWidth; // 394 px (baldosas y ruedas, a la izquierda del teclado)
    static constexpr int macroWidth = 83;                            // baldosa MACROS, a la derecha del teclado (118 · 0,7)

    PlayDock (KoniSynthProcessor& p, std::function<void()> openStepsDialog) : model (p), tiles (model), macroTile (model, PlayUi::macros), layer (model)
    {
        model.openSteps = std::move (openStepsDialog);
        model.changed = [this]
        {
            layer.place();
            tiles.repaint();
            macroTile.repaint();
            if (onLayerChanged) onLayerChanged();
        };
        outside.down = [this] (const juce::MouseEvent& e) { clickedSomewhere (e); };
        juce::Desktop::getInstance().addGlobalMouseListener (&outside);
        startTimerHz (30);
    }

    ~PlayDock() override { juce::Desktop::getInstance().removeGlobalMouseListener (&outside); }

    // Contenedor del editor ('content'): un clic en su ventana fuera de capas y baldosas cuenta como "fuera"
    void setHome (juce::Component& c) { home = &c; }
    void setAnchor (juce::Rectangle<int> a) { layer.setAnchor (a); }
    // Teclado plegado: sin baldosas ni capas
    void setAvailable (bool on)
    {
        if (on == layer.available)
            return;
        layer.available = on;
        if (! on)
            model.closeAll();
        layer.place();
    }
    int wantedLayerHeight() const { return layer.wantedHeight(); }
    int anchorHeight() const { return layer.anchorHeight(); }
    // Esc en el editor: cierra las capas sin chincheta (true si cerró alguna)
    bool closeLayers() { return model.closeUnpinned(); }

    std::function<void()> onLayerChanged;
    PlayModel model;
    PlayTileStrip tiles;
    PlayTile macroTile;
    PlayLayer layer;

private:
    struct Outside : juce::MouseListener
    {
        std::function<void (const juce::MouseEvent&)> down;
        void mouseDown (const juce::MouseEvent& e) override { if (down) down (e); }
    };

    // Clic fuera: en la ventana del editor o en la de la capa (teclado flotante), fuera de capas y baldosas, y no en un aviso
    // (Overlay: Set value...). Menús emergentes, desplegables y otras ventanas no cuentan
    void clickedSomewhere (const juce::MouseEvent& e)
    {
        if (! model.anyOpen())
            return;
        auto* c = e.eventComponent;
        if (c == nullptr || c == &layer || layer.isParentOf (c) || c == &tiles || tiles.isParentOf (c) || c == &macroTile || macroTile.isParentOf (c))
            return;
        if (dynamic_cast<Overlay*> (c) != nullptr || c->findParentComponentOfClass<Overlay>() != nullptr)
            return;
        auto* top = c->getTopLevelComponent();
        if (top != layer.getTopLevelComponent() && (home == nullptr || top != home->getTopLevelComponent()))
            return;
        model.closeUnpinned();
    }

    void timerCallback() override { model.track(); }

    Outside outside;
    juce::Component* home = nullptr;
};
