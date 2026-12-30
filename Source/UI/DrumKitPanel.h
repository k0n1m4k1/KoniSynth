// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (JUCE, Params, Widgets, Overlay, RhythmPatterns,
// UserRhythms y DrumMachine ya incluidos). No es una cabecera independiente.
#pragma once

// Paneles propios de los kits de la Drum Machine que ya suenan: TR-808, CR-78 y Mini Pops 7 (User/Drum Machine/DESIGN-kits-ui.md
// §8, §10 y §11; maquetas tr808_v1, cr78_v1 y minipops7_v1, 1556 x 500 px lógicos; fotos y medidas en <kit>/Panel/SOURCES.md).
// Un único componente (DrumKitPanel) con una cara por kit: al cambiar drumModel se muestra la que toca sin reabrir nada; los
// kits sin cara (TR-727) siguen con las secciones Drum Kit y Pattern de siempre (Editor.h decide cuál se ve).
// Cada cara reproduce la disposición del aparato (rack-original-layout) con su serigrafía de marca y modelo en texto plano,
// nunca el logotipo gráfico (la decisión 13, sin nombres comerciales, se anuló el 2026-12-10).
// A la derecha, un bloque de software común: patrón, + Pattern, Sync, Swing y EXTRAS (Tune, Decay, Tone y, según el kit,
// Snappy y Accent), atenuados mientras están en su valor neutro.
// Mandos de la maqueta sin parámetro todavía (§10.2: niveles por voz, BALANCE, variaciones, fill-in...): dibujados al 35 %,
// sin parámetro y con el tooltip "Planned: ...". Mandos sin sentido en software (§10.3: POWER, FINE, PRE-SCALE...): igual,
// con su explicación. Colores fijos (fotos de los paneles): no siguen el skin
namespace DkLook
{
    // Tipografía geométrica de rótulos técnicos, la misma que PolivoksPanel (Bahnschrift en Windows; en otro sistema, la
    // que JUCE sustituya)
    inline juce::FontOptions font (float px, bool bold = true)
    {
        return juce::FontOptions ("Bahnschrift", px, bold ? juce::Font::bold : juce::Font::plain);
    }

    // Cuerpo en pantalla de un rótulo de la maqueta: x1,3 para leerse como los del Polivoks (rótulo principal 10 -> 13 px,
    // el del Polivoks). Los logotipos (14 px o más) conservan su tamaño: ya ocupan su sitio en la maqueta
    inline float silkPx (float px) { return px < 14.0f ? px * 1.3f : px; }

    inline int steps (const juce::RangedAudioParameter& p) { return juce::jmax (2, p.getNumSteps()); }
    inline int index (const juce::RangedAudioParameter& p) { return juce::roundToInt (p.getValue() * (float) (steps (p) - 1)); }
    inline void setNormalised (juce::RangedAudioParameter& p, float v)
    {
        p.beginChangeGesture();
        p.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v));
        p.endChangeGesture();
    }
    inline void setIndex (juce::RangedAudioParameter& p, int i)
    {
        setNormalised (p, (float) juce::jlimit (0, steps (p) - 1, i) / (float) (steps (p) - 1));
    }
    // Opción de un parámetro de elección por índice (drumPattern / drumPattern2: 0 = Off); cada llamada es un paso de deshacer
    inline void setChoice (APVTS& s, const char* id, int i)
    {
        if (auto* p = s.getParameter (id))
            if (index (*p) != i)
                setIndex (*p, i);
    }
    inline int choice (const APVTS& s, const char* id) { return juce::roundToInt (s.getRawParameterValue (id)->load()); }

    // Patrón de fábrica por nombre (Engines/RhythmPatterns.h): su índice en drumPattern (1..), 0 si no hay ninguno así
    inline int patternByName (const char* name)
    {
        if (name == nullptr) return 0;
        const auto& list = rhythmLibrary();
        for (size_t i = 0; i < list.size(); ++i)
            if (juce::String (name) == list[i].name)
                return (int) i + 1;
        return 0;
    }

    // Texto con la línea base en at.y, como el SVG de las maquetas. anchor: -1 empieza en x, 0 centrado, 1 acaba en x
    inline void text (juce::Graphics& g, juce::Point<float> at, const juce::String& t, float px, juce::Colour c, bool bold,
                      int anchor, float s, bool grow = true)
    {
        g.setColour (c);
        if (grow) px = silkPx (px); // grow = false: posiciones de conmutador giratorio, apretadas alrededor del mando
        g.setFont (font (px * s, bold));
        const auto w = 420.0f * s, h = px * s * 1.3f;
        const auto x = anchor < 0 ? at.x : anchor > 0 ? at.x - w : at.x - w * 0.5f;
        const auto just = anchor < 0 ? juce::Justification::centredLeft : anchor > 0 ? juce::Justification::centredRight
                                                                                       : juce::Justification::centred;
        g.drawText (t, juce::Rectangle<float> (x, at.y - px * s, w, h), just, false); // centro del texto ~ 0,35 cuerpos sobre la base
    }

    inline juce::Point<float> polar (juce::Point<float> c, float r, float degrees)
    {
        const auto a = juce::degreesToRadians (degrees);
        return { c.x + r * std::sin (a), c.y - r * std::cos (a) };
    }

    inline juce::String utf8 (const char* t) { return juce::String (juce::CharPointer_UTF8 (t)); }

    // Tooltip de un mando planeado (parámetro nuevo de §10.2, aún sin DSP)
    inline juce::String planned (const juce::String& what) { return "Planned: " + what + " (a new parameter, not built yet)."; }
    inline const juce::String noPattern { "No KoniSynth pattern with this name yet (patterns are KoniSynth's own, not ROM transcriptions)." };

    // Tecla pulsada: sombra interior arriba (el borde superior tapa la luz) y reflejo abajo (bisel). overlay: además oscurece
    // lo que hay debajo (una zona transparente sobre una tecla que pinta la cara)
    inline void sunk (juce::Graphics& g, juce::Rectangle<float> area, bool isRound, float s, float op, bool overlay)
    {
        const auto rad = isRound ? area.getHeight() * 0.5f : 2.0f * s;
        juce::Path shape;
        if (isRound) shape.addEllipse (area);
        else shape.addRoundedRectangle (area, rad);
        const juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (shape);
        if (overlay)
        {
            g.setColour (juce::Colours::black.withAlpha (0.22f * op));
            g.fillPath (shape);
        }
        const auto depth = juce::jmin (area.getHeight() * 0.45f, 7.0f * s);
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.38f * op), area.getCentreX(), area.getY(),
                                                 juce::Colours::transparentBlack, area.getCentreX(), area.getY() + depth, false));
        g.fillRect (area.withHeight (depth));
        g.setColour (juce::Colours::white.withAlpha (0.22f * op));
        g.drawLine (area.getX() + rad, area.getBottom() - 1.0f * s, area.getRight() - rad, area.getBottom() - 1.0f * s, 1.2f * s);
    }

    // Sombra de una tecla en reposo sobre el panel (desaparece al hundirla)
    inline void keyShadow (juce::Graphics& g, juce::Rectangle<float> area, float s, float op)
    {
        g.setColour (juce::Colours::black.withAlpha (0.30f * op));
        g.fillRoundedRectangle (area.translated (1.0f * s, 2.5f * s), 2.5f * s);
        g.setColour (juce::Colours::black.withAlpha (0.15f * op));
        g.fillRoundedRectangle (area.translated (1.5f * s, 3.5f * s).expanded (0.5f * s), 3.0f * s);
    }
}

//==============================================================================
// Un mando de las caras: perilla, conmutador giratorio con rótulos alrededor, deslizador vertical, tecla o palanca de 2-4
// posiciones. Con parámetro: arrastre vertical (Mayúsculas: 5 veces más fino), rueda tras 300 ms quieto (WheelGate), doble
// clic en perilla o deslizador = teclear el valor, clic derecho = menú del parámetro (MIDI Learn, Set value, Reset), burbuja
// con el valor mientras se mueve y punto parpadeante si el valor difiere del preset. Sin parámetro: o un estado de la
// interfaz (instrumento elegido, modo, fila; bindState) o inerte (planeado o sin sentido en software: 35 %, solo tooltip).
// Las teclas llaman a onPress / onRelease
struct DkControl : juce::Component, public juce::SettableTooltipClient
{
    enum class Kind { knob, rotary, slider, key, lever };
    struct Position { float angle; juce::String text; int anchor = 0; }; // ángulo en grados, 0 = 12 en punto

    DkControl (KoniSynthProcessor& p, const juce::String& paramId, Kind k, juce::String shownName, const juce::String& tip)
        : koni (p), kind (k), name (std::move (shownName))
    {
        param = paramId.isEmpty() ? nullptr : koni.apvts.getParameter (paramId);
        if (param != nullptr)
        {
            menu = std::make_unique<ParamMenu> (koni.apvts, paramId, *this);
            WheelGate::enable (*this);
        }
        setTooltip (tip.isNotEmpty() || param == nullptr ? tip : name + ": " + paramTooltip (koni.apvts, paramId));
    }

    // Sin parámetro (planeado o sin sentido en software): atenuado y sin respuesta, dibujado en esa posición o valor
    DkControl& makeInert (int shownIndex = 0, float shownValue = 0.0f)
    {
        inert = true;
        fixedIndex = shownIndex;
        fixedValue = shownValue;
        return *this;
    }

    // Estado de la interfaz con n posiciones (no es un parámetro: no se guarda ni se automatiza)
    DkControl& bindState (int n, std::function<int()> get, std::function<void (int)> set)
    {
        count = n;
        getIndex = std::move (get);
        setIndexFn = std::move (set);
        WheelGate::enable (*this);
        return *this;
    }

    // Pulsador o palanca que se puede asignar a un pad, un pedal o una tecla del teclado numérico. label: su rótulo en
    // el panel. Con el kit forma el id que se guarda (LearnButtons): cambiarlo rompe las asignaciones hechas
    DkControl& named (const juce::String& label)
    {
        learned = std::make_unique<LearnedButton> (koni.midiLearn, kitName, label);
        return *this;
    }

    // Pulsador que toca un instrumento. sound: lo que sonaría ahora (vacío si la pulsación haría otra cosa); suena sin
    // esperar a la interfaz. played: lo que enseña el panel cuando ya ha sonado
    DkControl& plays (std::function<LearnButtons::Sound()> sound, std::function<void()> played = {})
    {
        soundNow = std::move (sound);
        onPlayed = std::move (played);
        return *this;
    }

    // MIDI Learn de un mando sin parámetro (MidiLearn::Panel): clic derecho = MIDI Learn / Clear MIDI; el valor que llega lo
    // aplica refresh (30 Hz). Lo pendiente de antes de crear el mando se descarta
    DkControl& learnable (int panelK)
    {
        panelTarget = panelK;
        koni.midiLearn.takePanel (panelK);
        return *this;
    }

    bool interactive() const { return ! inert && (param != nullptr || setIndexFn != nullptr || onPress != nullptr); }

    int positionsCount() const
    {
        if (param != nullptr) return DkLook::steps (*param);
        return count > 0 ? count : juce::jmax (1, (int) positions.size());
    }

    int currentIndex() const
    {
        if (param != nullptr) return DkLook::index (*param);
        if (getIndex) return getIndex();
        return fixedIndex;
    }

    float opacity() const
    {
        if (inert || (dimmed && dimmed())) return 0.35f;
        // EXTRAS: atenuado mientras está en su valor neutro (el del aparato)
        if (dimAtDefault && param != nullptr && std::abs (param->getValue() - param->getDefaultValue()) < 1.0e-4f) return 0.35f;
        return 1.0f;
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        const auto op = opacity();
        switch (kind)
        {
            case Kind::knob:   paintKnob (g, op); break;
            case Kind::rotary: paintRotary (g, op); break;
            case Kind::slider: paintSlider (g, op); break;
            case Kind::key:    paintKey (g, op); break;
            case Kind::lever:  paintLever (g, op); break;
        }
        if (learningNow()) // esperando un CC (MIDI Learn): marco ámbar, como el resto de mandos
        {
            g.setColour (Skin::c (0xffffb000));
            g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 3.0f, 2.0f);
        }
        // Valor distinto del preset cargado: punto del acento arriba a la izquierda del mando, parpadeando (como Knob)
        if (dotShown)
        {
            const auto ext = extent();
            const auto dot = juce::Rectangle<float> (5.0f * s, 5.0f * s).withCentre (centre.translated (-(ext.x + 5.0f) * s, -ext.y * s));
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.fillEllipse (dot.expanded (1.0f));
            g.setColour (Skin::accent());
            g.fillEllipse (dot);
        }
    }

    // Repinta solo si cambió algo de lo que se ve (la cara lo llama a 30 Hz)
    void refresh()
    {
        if (panelTarget >= 0 && setIndexFn) // valor del CC asignado: 0-127 repartido entre las posiciones
            if (const auto cc = koni.midiLearn.takePanel (panelTarget); cc >= 0)
                setIdx (juce::roundToInt ((float) cc * (float) (positionsCount() - 1) / 127.0f), false);
        pollLearned();
        const auto v = param != nullptr ? param->getValue() : 0.0f;
        auto modified = false;
        if (param != nullptr)
            if (const auto ref = koni.presetManager.presetValue (param->getParameterID()); ref.has_value())
                modified = std::abs (v - *ref) > 1.0e-4f; // tolerancia de isDirty, en escala 0..1
        const std::array<float, 8> now { v, (float) currentIndex(), lit && lit() ? 1.0f : 0.0f, down && down() ? 1.0f : 0.0f,
                                         WheelGate::armed (*this) ? 1.0f : 0.0f, modified && Knob::blinkOn() ? 1.0f : 0.0f, opacity(),
                                         learningNow() ? 1.0f : 0.0f };
        if (now != shown)
        {
            shown = now;
            dotShown = now[5] > 0.5f;
            repaint();
            if (bubble.isShowing())
                showBubble (true);
        }
    }

    void mouseEnter (const juce::MouseEvent&) override { hovered = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hovered = false; repaint(); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu() && param == nullptr && panelTarget >= 0 && ! inert)
        {
            juce::PopupMenu m;
            m.addSectionHeader (MidiLearn::panelName (panelTarget));
            addMidiLearnItems (m, koni.midiLearn, MidiLearn::panelBase + panelTarget);
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this));
            return;
        }
        if (e.mods.isPopupMenu() && learned != nullptr && ! inert)
        {
            learned->showMenu (*this);
            return;
        }
        if (e.mods.isPopupMenu() || ! interactive())
            return; // el menú contextual lo abre ParamMenu
        dragged = false;
        if (kind == Kind::key || kind == Kind::lever)
        {
            press (e.mods);
            return;
        }
        dragStartIndex = currentIndex();
        if (param != nullptr)
        {
            dragStartValue = param->getValue();
            param->beginChangeGesture();
            gesture = true;
        }
        if (kind == Kind::knob || kind == Kind::slider)
            showBubble (true);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! interactive() || kind == Kind::key || kind == Kind::lever || e.mods.isPopupMenu())
            return;
        const auto dy = (float) -e.getDistanceFromDragStartY();
        if (std::abs (dy) > 3.0f)
            dragged = true;
        if (kind == Kind::rotary) // 28 px por posición, como los conmutadores del resto de la interfaz
            setIdx (dragStartIndex + (int) std::floor (dy / 28.0f + 0.5f), gesture);
        else if (param != nullptr) // recorrido entero en 250 px (perilla) o en su alto (deslizador); Mayúsculas: 5 veces más fino
        {
            const auto span = (kind == Kind::slider ? juce::jmax (60.0f, h * s) : 250.0f) * (e.mods.isShiftDown() ? 5.0f : 1.0f);
            param->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, dragStartValue + dy / span));
            showBubble (true);
        }
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (kind == Kind::key)
        {
            release();
            return;
        }
        if (gesture && param != nullptr)
            param->endChangeGesture();
        gesture = false;
        showBubble (false);
        if (kind == Kind::rotary && ! dragged && interactive() && ! e.mods.isPopupMenu())
            showChoiceMenu(); // clic sin arrastrar: lista de las posiciones
    }

    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        if ((kind == Kind::knob || kind == Kind::slider) && param != nullptr && menu != nullptr && ! inert)
            menu->askValue (*param, *this);
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
    {
        if (! WheelGate::armed (*this) || ! interactive() || wheel.deltaY == 0.0f || kind == Kind::key)
        {
            juce::Component::mouseWheelMove (e, wheel); // sin armar: la rueda desplaza el rack
            return;
        }
        if (kind == Kind::rotary || kind == Kind::lever)
            setIdx (currentIndex() + (wheel.deltaY > 0.0f ? 1 : -1), false);
        else if (param != nullptr)
            DkLook::setNormalised (*param, param->getValue() + (wheel.deltaY > 0.0f ? 0.01f : -0.01f));
    }

    KoniSynthProcessor& koni;
    juce::RangedAudioParameter* param = nullptr;
    Kind kind;
    juce::String name;
    bool inert = false, dimAtDefault = false;
    int fixedIndex = 0, count = 0;
    float fixedValue = 0.0f;
    std::function<int()> getIndex;
    std::function<void (int)> setIndexFn;
    std::function<bool (int)> positionEnabled; // conmutador: posiciones sin efecto, rótulo atenuado
    std::function<bool()> dimmed;              // atenuado según el estado (tecla de un ritmo que no existe)
    int panelTarget = -1;                      // MidiLearn::Panel del mando sin parámetro; -1 = sin MIDI Learn
    juce::String kitName;                      // el de su cara (DkFace::make); con el rótulo, el id de named

    // Geometría en px de diseño; la cara pone la escala s y el centro (coordenadas locales)
    float s = 1.0f;
    juce::Point<float> centre;
    float r = 12.0f, w = 40.0f, h = 40.0f;
    // Perilla y conmutador
    juce::Colour skirt { 0xff151515 }, cap { 0xff2d2d2d }, pointer { 0xfff2f2f2 }, arc { 0xfff07c2a }, tick { 0xffd8d8d0 };
    bool ticks = true, arcShown = true, capRing = true;
    std::vector<Position> positions;
    float labelR = 28.0f, labelPx = 7.5f;
    juce::Colour labelColour { 0xffe9e9e4 }, selColour { 0xfff07c2a };
    // Deslizador
    juce::Colour track { 0xff2b2b2b }, capFill { 0xfff1f1ec }, capLine { 0xff888888 };
    bool chromeCap = false;
    float capW = 18.0f, capH = 14.0f;
    // Tecla
    juce::Colour fill { 0xffcccccc }, captionColour { 0xff222222 }, frame { 0x88000000 };
    bool round = false;
    float downShift = 3.0f, captionPx = 9.0f;
    // Tecla enclavada (down): cuánto se oscurece y un aro de color (transparente = sin aro) para que su estado se vea sin
    // escuchar (CANCEL VOICE del CR-78: rojo = voz callada; regla de color de los LED, rojo = función encendida)
    float downDarken = 0.12f;
    juce::Colour downRing { juce::Colours::transparentBlack };
    bool shadow = false; // sombra sobre el panel en reposo (808)
    juce::String caption, caption2;
    std::function<bool()> lit, down;
    std::function<void (juce::ModifierKeys)> onPress;
    std::function<void()> onRelease;
    // Palanca
    bool horizontal = false;
    juce::Colour slot { 0xff1d1d1d }, thumb { 0xffe8e8e2 };

private:
    bool learningNow() const
    {
        if (learned != nullptr && learned->isLearning())
            return true;
        return panelTarget >= 0 && koni.midiLearn.learning.load() == MidiLearn::panelBase + panelTarget;
    }

    // Pulsar una tecla, o pasar una palanca a la posición siguiente
    void press (juce::ModifierKeys mods)
    {
        if (kind == Kind::lever)
        {
            setIdx ((currentIndex() + 1) % positionsCount(), false);
            return;
        }
        pressed = true;
        if (onPress)
            onPress (mods);
        repaint();
    }

    void release()
    {
        if (pressed && onRelease)
            onRelease();
        pressed = false;
        repaint();
    }

    // Lo que llega desde un pad, un pedal o el teclado numérico (30 Hz). Un golpe corto pulsa y suelta entre dos
    // lecturas: se suelta en la siguiente, para que la tecla se vea hundida
    void pollLearned()
    {
        if (learned == nullptr || inert)
            return;
        learned->publish (soundNow ? soundNow() : LearnButtons::Sound {});
        if (std::exchange (isReleasePending, false))
            release();
        const auto events = learned->takeEvents();
        for (int i = 0; i < events.presses; ++i)
            press (juce::ModifierKeys::getCurrentModifiers().withoutMouseButtons());
        if (events.played > 0)
        {
            pressed = true;
            if (onPlayed)
                onPlayed();
            repaint();
        }
        isReleasePending = events.releases > 0;
    }

    // Semiextensión del cuerpo del mando (px de diseño), para el punto de preset
    juce::Point<float> extent() const
    {
        switch (kind)
        {
            case Kind::knob: case Kind::rotary: return { r + 4.0f, r };
            case Kind::slider: return { capW * 0.5f + 2.0f, h * 0.5f };
            case Kind::key: case Kind::lever: return { w * 0.5f, h * 0.5f };
        }
        return {};
    }

    void setIdx (int i, bool inGesture)
    {
        i = juce::jlimit (0, positionsCount() - 1, i);
        if (positionEnabled && ! positionEnabled (i))
            return;
        if (param != nullptr)
        {
            if (inGesture) param->setValueNotifyingHost ((float) i / (float) (positionsCount() - 1));
            else DkLook::setIndex (*param, i);
        }
        else if (setIndexFn)
        {
            setIndexFn (i);
            repaint();
        }
    }

    void halo (juce::Graphics& g, float radius) const
    {
        if (interactive() && (hovered || WheelGate::armed (*this)))
        {
            g.setColour (juce::Colours::white.withAlpha (WheelGate::armed (*this) ? 0.22f : 0.11f));
            g.fillEllipse (juce::Rectangle<float> (2.0f * radius + 6.0f * s, 2.0f * radius + 6.0f * s).withCentre (centre));
        }
    }

    void body (juce::Graphics& g, float op) const
    {
        const auto rr = r * s;
        g.setColour (skirt.withMultipliedAlpha (op));
        g.fillEllipse (juce::Rectangle<float> (2.0f * rr, 2.0f * rr).withCentre (centre));
        const auto cr = rr * 0.68f;
        g.setColour (cap.withMultipliedAlpha (op));
        g.fillEllipse (juce::Rectangle<float> (2.0f * cr, 2.0f * cr).withCentre (centre));
        if (capRing)
        {
            g.setColour (juce::Colour (0xff111111).withMultipliedAlpha (op));
            g.drawEllipse (juce::Rectangle<float> (2.0f * cr, 2.0f * cr).withCentre (centre), 0.6f);
        }
    }

    void paintKnob (juce::Graphics& g, float op) const
    {
        const auto rr = r * s;
        const auto v = param != nullptr ? param->getValue() : fixedValue;
        const auto a = -135.0f + 270.0f * v;
        halo (g, rr);
        if (ticks) // 11 marcas de -135 a +135 grados
        {
            g.setColour (tick.withMultipliedAlpha (op * 0.8f));
            for (int i = 0; i <= 10; ++i)
            {
                const auto d = -135.0f + 27.0f * (float) i;
                g.drawLine (juce::Line<float> (DkLook::polar (centre, rr + 3.0f * s, d), DkLook::polar (centre, rr + 6.0f * s, d)), 1.0f);
            }
        }
        if (arcShown && v > 0.001f) // arco del valor
        {
            juce::Path p;
            p.addCentredArc (centre.x, centre.y, rr + 1.5f * s, rr + 1.5f * s, 0.0f, juce::degreesToRadians (-135.0f),
                             juce::degreesToRadians (a), true);
            g.setColour (arc.withMultipliedAlpha (op));
            g.strokePath (p, juce::PathStrokeType (2.2f * s));
        }
        body (g, op);
        g.setColour (pointer.withMultipliedAlpha (op));
        g.drawLine (juce::Line<float> (DkLook::polar (centre, rr * 0.15f, a), DkLook::polar (centre, rr * 0.62f, a)), 2.0f * s);
    }

    void paintRotary (juce::Graphics& g, float op) const
    {
        const auto sel = juce::jlimit (0, juce::jmax (0, (int) positions.size() - 1), currentIndex());
        for (int i = 0; i < (int) positions.size(); ++i)
        {
            const auto& p = positions[(size_t) i];
            const auto enabled = ! positionEnabled || positionEnabled (i);
            const auto at = DkLook::polar (centre, labelR * s, p.angle).translated (0.0f, 3.0f * s);
            const auto c = (i == sel ? selColour : labelColour).withMultipliedAlpha (op * (enabled ? 1.0f : 0.4f));
            DkLook::text (g, at, p.text, labelPx, c, true, p.anchor, s, false); // x1,3 se solapaban y salían del componente (TR-808)
        }
        const auto rr = r * s;
        halo (g, rr);
        body (g, op);
        const auto a = positions.empty() ? 0.0f : positions[(size_t) sel].angle;
        g.setColour (pointer.withMultipliedAlpha (op));
        g.drawLine (juce::Line<float> (DkLook::polar (centre, rr * 0.33f, a), DkLook::polar (centre, rr - 2.5f * s, a)), 2.5f * s);
    }

    void paintSlider (juce::Graphics& g, float op) const
    {
        const auto top = centre.y - h * 0.5f * s, bottom = centre.y + h * 0.5f * s;
        const auto v = param != nullptr ? param->getValue() : fixedValue;
        if (chromeCap) // Mini Pops 7: ranura negra ancha, tapa cromada con inserto de color
        {
            g.setColour (juce::Colour (0xff151515).withMultipliedAlpha (op));
            g.fillRoundedRectangle (juce::Rectangle<float> (8.0f * s, (h + 12.0f) * s).withCentre (centre), 3.0f * s);
        }
        else
        {
            if (ticks)
            {
                g.setColour (tick.withMultipliedAlpha (op));
                for (int i = 0; i <= 10; ++i)
                {
                    const auto y = top + (bottom - top) * (float) i / 10.0f;
                    g.drawLine (centre.x - 11.0f * s, y, centre.x - 6.0f * s, y, 0.8f);
                }
            }
            g.setColour (track.withMultipliedAlpha (op));
            g.fillRoundedRectangle (juce::Rectangle<float> (4.0f * s, h * s).withCentre (centre), 1.0f * s);
        }
        const auto cy = bottom - (bottom - top) * v;
        const auto capArea = juce::Rectangle<float> (capW * s, capH * s).withCentre ({ centre.x, cy });
        if (interactive() && (hovered || WheelGate::armed (*this)))
        {
            g.setColour (juce::Colours::white.withAlpha (WheelGate::armed (*this) ? 0.25f : 0.12f));
            g.fillRoundedRectangle (capArea.expanded (3.0f * s), 3.0f * s);
        }
        if (chromeCap)
        {
            g.setColour (juce::Colour (0xffd9dadb).withMultipliedAlpha (op));
            g.fillRoundedRectangle (capArea, 9.0f * s);
            g.setColour (juce::Colour (0xff777777).withMultipliedAlpha (op));
            g.drawRoundedRectangle (capArea, 9.0f * s, 1.0f);
            g.setColour (capFill.withMultipliedAlpha (op));
            g.fillRoundedRectangle (capArea.withSizeKeepingCentre (capW * 0.72f * s, capH * 0.55f * s), 6.0f * s);
        }
        else
        {
            g.setColour (capFill.withMultipliedAlpha (op));
            g.fillRoundedRectangle (capArea, 2.0f * s);
            g.setColour (juce::Colour (0xff111111).withMultipliedAlpha (op));
            g.drawRoundedRectangle (capArea, 2.0f * s, 1.0f);
            g.setColour (capLine.withMultipliedAlpha (op));
            g.drawLine (capArea.getX() + 1.0f * s, cy, capArea.getRight() - 1.0f * s, cy, 1.5f * s);
        }
    }

    void paintKey (juce::Graphics& g, float op) const
    {
        const auto isDown = (down && down()) || pressed;
        auto area = juce::Rectangle<float> (w * s, h * s).withCentre (centre);
        if (isDown)
            area = area.withTrimmedTop (downShift * s);
        if (shadow && ! isDown)
            DkLook::keyShadow (g, area, s, op);
        auto c = fill;
        if (isDown) c = c.darker (downDarken);
        if (interactive() && hovered) c = c.brighter (0.08f);
        g.setColour (c.withMultipliedAlpha (op));
        if (round) g.fillEllipse (area);
        else g.fillRoundedRectangle (area, 2.0f * s);
        g.setColour (frame.withMultipliedAlpha (op));
        if (round) g.drawEllipse (area, 1.0f);
        else g.drawRoundedRectangle (area, 2.0f * s, 1.0f);
        if (isDown) // hundida: sombra interior arriba (el borde superior tapa la luz) y reflejo abajo (bisel)
            DkLook::sunk (g, area, round, s, op, fill.getAlpha() == 0);
        if (isDown && down && down() && downRing.getAlpha() > 0) // enclavada (no solo pulsada): aro de estado
        {
            g.setColour (downRing.withMultipliedAlpha (op));
            if (round) g.drawEllipse (area.reduced (2.0f * s), 2.5f * s);
            else g.drawRoundedRectangle (area.reduced (2.0f * s), 2.0f * s, 2.5f * s);
        }
        if (lit && lit()) // tecla elegida: marco blanco interior
        {
            g.setColour (juce::Colours::white.withMultipliedAlpha (op));
            if (round) g.drawEllipse (area.reduced (1.5f * s), 1.5f * s);
            else g.drawRoundedRectangle (area.reduced (1.5f * s), 1.5f * s, 1.5f * s);
        }
        if (caption2.isNotEmpty()) // dos líneas con una raya entre ellas (START / STOP)
        {
            const auto mid = area.getCentreY();
            DkLook::text (g, { area.getCentreX(), mid - 3.0f * s }, caption, captionPx, captionColour.withMultipliedAlpha (op), true, 0, s);
            g.setColour (captionColour.withMultipliedAlpha (op));
            g.drawLine (area.getCentreX() - area.getWidth() * 0.28f, mid + 2.0f * s, area.getCentreX() + area.getWidth() * 0.28f, mid + 2.0f * s, 0.8f * s);
            DkLook::text (g, { area.getCentreX(), mid + 15.0f * s }, caption2, captionPx, captionColour.withMultipliedAlpha (op), true, 0, s);
        }
        else if (caption.isNotEmpty())
            DkLook::text (g, { area.getCentreX(), area.getCentreY() + DkLook::silkPx (captionPx) * 0.38f * s }, caption, captionPx,
                          captionColour.withMultipliedAlpha (op), true, 0, s);
    }

    void paintLever (juce::Graphics& g, float op) const
    {
        const auto n = positionsCount();
        const auto i = juce::jlimit (0, n - 1, currentIndex());
        const auto area = juce::Rectangle<float> (w * s, h * s).withCentre (centre);
        const auto rad = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
        g.setColour (slot.withMultipliedAlpha (op));
        g.fillRoundedRectangle (area, rad);
        g.setColour (juce::Colour (0xff555555).withMultipliedAlpha (op));
        g.drawRoundedRectangle (area, rad, 1.0f);
        const auto t = n > 1 ? (float) i / (float) (n - 1) : 0.0f;
        juce::Rectangle<float> knobArea;
        if (horizontal)
        {
            const auto len = juce::jmax (area.getHeight() - 2.0f * s, area.getWidth() / (float) (n + 1));
            knobArea = { area.getX() + 1.0f * s + t * (area.getWidth() - 2.0f * s - len), area.getY() + 1.0f * s, len, area.getHeight() - 2.0f * s };
        }
        else
        {
            const auto len = juce::jmax (area.getWidth() - 2.0f * s, area.getHeight() / (float) (n + 1));
            knobArea = { area.getX() + 1.0f * s, area.getY() + 1.0f * s + t * (area.getHeight() - 2.0f * s - len), area.getWidth() - 2.0f * s, len };
        }
        auto c = thumb;
        if (interactive() && (hovered || WheelGate::armed (*this))) c = c.brighter (0.15f);
        g.setColour (c.withMultipliedAlpha (op));
        g.fillRoundedRectangle (knobArea, juce::jmin (knobArea.getWidth(), knobArea.getHeight()) * 0.4f);
    }

    void showChoiceMenu()
    {
        juce::PopupMenu m;
        const auto now = currentIndex();
        const auto* choiceParam = dynamic_cast<juce::AudioParameterChoice*> (param);
        for (int i = 0; i < positionsCount(); ++i)
        {
            auto text = choiceParam != nullptr ? choiceParam->choices[i] : i < (int) positions.size() ? positions[(size_t) i].text : juce::String (i + 1);
            m.addItem (i + 1, text, ! positionEnabled || positionEnabled (i), i == now);
        }
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                         [safe = juce::Component::SafePointer<DkControl> (this)] (int result)
                         {
                             if (safe != nullptr && result > 0)
                                 safe->setIdx (result - 1, false);
                         });
    }

    // Burbuja "Nombre: valor" sobre el mando mientras se mueve (la de Knob, en la ventana de nivel superior)
    void showBubble (bool on)
    {
        auto* top = getTopLevelComponent();
        if (! on || top == nullptr || param == nullptr)
        {
            bubble.setVisible (false);
            if (auto* p = bubble.getParentComponent()) p->removeChildComponent (&bubble);
            return;
        }
        if (bubble.getParentComponent() != top) top->addChildComponent (bubble);
        bubble.setInterceptsMouseClicks (false, false);
        bubble.text = name + ":  " + param->getCurrentValueAsText();
        const auto bw = juce::roundToInt (juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)), bubble.text)) + 24;
        const auto ext = extent();
        const auto area = top->getLocalArea (this, juce::Rectangle<float> (2.0f * ext.x * s, 2.0f * ext.y * s).withCentre (centre).toNearestInt());
        bubble.setBounds (juce::Rectangle<int> (bw, 28).withCentre ({ area.getCentreX(), area.getY() - 22 }).constrainedWithin (top->getLocalBounds()));
        bubble.setVisible (true);
        bubble.toFront (false);
        bubble.repaint();
    }

    std::unique_ptr<ParamMenu> menu;
    std::unique_ptr<LearnedButton> learned;
    std::function<LearnButtons::Sound()> soundNow;
    std::function<void()> onPlayed;
    bool isReleasePending = false;
    Knob::Bubble bubble;
    bool hovered = false, gesture = false, dragged = false, pressed = false, dotShown = false;
    float dragStartValue = 0.0f;
    int dragStartIndex = 0;
    std::array<float, 8> shown { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f };
};

// TR-727: sonido de cada tecla de paso (recuadros bajo las teclas; SN p. 13). Las teclas 12 y 13 dan el silbato corto
// (HARDWARE.md §9.6, MAME); INSTRUMENT + tecla elige ese sonido. TR-707: igual, con el charles cerrado en las teclas 12 y 13
// (User/Drum Machine/TR-707/RESEARCH.md §2)
namespace Tr727Keys
{
    inline DrumSlot slot (int k, bool is707 = false)
    {
        using S = DrumSlot;
        static constexpr S slots[16] { S::BGH, S::BGL, S::CGM, S::CGO, S::LC, S::TBH, S::TBL, S::AGH,
                                       S::AGL, S::CA, S::MA, S::WHS, S::WHS, S::WHL, S::QJ, S::CHM };
        static constexpr S slots707[16] { S::AB, S::BD, S::SD, S::ES, S::LT, S::MT, S::HT, S::RS,
                                          S::CB, S::CP, S::TB, S::CH, S::CH, S::OH, S::CY, S::RD };
        return (is707 ? slots707 : slots)[juce::jlimit (0, 15, k)];
    }
}


//==============================================================================
// Estado común de las tres caras: el ritmo que suena (leído para dibujar sus pasos) y lo que no es parámetro (instrumento
// elegido, modo de la 808, interruptor del CR-78, fila del Mini Pops). Hilo de mensajes.
// - El paso en curso sale de los atómicos del motor (DrumMachine::currentLed / currentStep, vía getDrumLed y getRhythmStep):
//   nunca bloquea el audio.
// - Los pasos se leen del patrón de fábrica (drumPatterns) o del fichero de la ranura User (UserRhythms::read; se relee si
//   cambia su fecha, cada 0,5 s), no del banco publicado al hilo de audio.
// - Editar escribe el fichero de la ranura User (escritura atómica de UserRhythms::write) y pide al procesador que relea el
//   banco (updateUserRhythms), como el editor de ritmos. Un ritmo de fábrica no se edita: antes del primer cambio se copia a
//   la primera ranura User libre, que pasa a sonar, con un aviso (decisión 8 de §11)
struct DkModel
{
    explicit DkModel (KoniSynthProcessor& p) : koni (p), factoryCount ((int) rhythmLibrary().size()) {}

    KoniSynthProcessor& koni;
    const int factoryCount;

    // Estado de la interfaz (no son parámetros: no van en el preset y se pierden al cerrar el editor)
    DrumSlot lane = DrumSlot::BD;  // instrumento que editan los pasos y que toca TAP
    bool accentLane = false;       // posición AC / ACCENT del selector: los pasos editan el acento
    int mode808 = 0;               // 0 1st PART, 1 2nd PART, 2 MANUAL PLAY, 3 PLAY, 4 COMPOSE (sin función), 5 CLEAR
    int lock78 = 0;                // 0 MEMORY W/D (escribe), 1 PLAY (solo muestra), 2 ALL (CLEAR borra todo el ritmo)
    int rowMp = 0;                 // 0 fila negra, 1 fila roja
    int dual78 = 0;                // RHYTHM A / B: nombre de las cuatro teclas dobles del CR-78
    std::array<int, 2> parked { 0, 0 }; // START/STOP: Pattern y + Pattern guardados al parar
    bool last606 = true;                // kit 606: lo último que sonó fue su memoria (si no, la lista del lateral)
    std::array<int, 2> lastList808 { 0, 0 };
    std::array<int, 2> lastList78 { -1, -1 }, lastRows78 { -1, -1 }; // CR-78: Pattern / + Pattern y teclas de ritmo (-1: sin leer)
    bool last808 = true;                // 808: lo último que sonó fue su memoria o pista (si no, la lista del lateral)
    std::array<int, 2> lastList606 { 0, 0 };
    int version = 0;               // cambia con cada lectura o edición del ritmo (las caras repintan)

    // TR-808, memoria de patrones (UserRhythms::Target::tr808; HARDWARE.md §10). Con un BASIC RHYTHM elegido (d808Basic) o
    // parado con START/STOP (parked808), las teclas muestran y escriben la memoria edit808 (1-16: la última tecla de ritmo
    // pulsada en PLAY, como en el aparato), en su variación: BASIC-VARIATION para 1-12 (AB escribe A), I/F-VARIATION para
    // 13-16. Estado de la interfaz, no del preset
    int edit808 = 1;
    int parked808 = 0;             // START/STOP: BASIC RHYTHM guardado al parar
    int lastBasic808 = -1;         // d808Basic visto: si cambia (automatización, preset), edit808 lo sigue
    int preScale808 = 2;           // PRE-SCALE 1-4 (índice 0-3) = 3, 6, 4, 8 pasos por negra; 3 = semicorcheas
    bool stepNo808 = false;        // CLEAR pulsado en 1st / 2nd PART: la siguiente tecla de paso fija el largo (STEP NO.)
    bool loopIf808 = false;        // enviado al motor: escribiendo un INTRO/FILL IN, suena ese I/F
    bool memory = false;           // views[0] es un patrón de la memoria de la 808
    // Pistas (RHYTHM TRACK, OM p. 19-21): la elegida con INSTRUMENT/TRACK en PLAY y COMPOSE; COMPOSE en curso (desde START):
    // su primer compás, si el motor ya graba, y la copia de las pistas que se completa con lo grabado y se guarda al parar
    int track808 = 1;
    bool composeUi = false, composeSeen = false, composeEdit = false;
    int composeStart = 0;
    UserRhythms::Tracks tracks808 {};
    int memKey = -1;               // patrón cargado (UserRhythms::memorySlot)
    UserRhythms::Sections memSecs; // el fichero de la memoria edit808 entero (A, B...): guardar reescribe las dos variaciones

    struct View
    {
        int index = -2;          // valor de drumPattern / drumPattern2 leído (0 = Off)
        bool user = false;
        int slot = -1;           // ranura User (0..7)
        bool present = false;    // hay pasos que mostrar
        UserRhythms::Rhythm rhythm;
        juce::Time fileTime;
    };
    std::array<View, 2> views;   // [0] Pattern, [1] + Pattern
    int led = -1;                // LED en curso (0..15 entre las posiciones que suenan; -1 parado)
    long long step = -1;         // pasos disparados desde el inicio (-1 parado)
    int ticks = 0;

    // Avisos de la interfaz (los pone DrumKitPanel: Overlay sobre el editor)
    std::function<void (const juce::String&, const juce::String&)> notify;
    std::function<void (const juce::String&, const juce::String&, const juce::String&, std::function<void()>)> confirm;

    int patternParam (int k) const { return DkLook::choice (koni.apvts, k == 0 ? "drumPattern" : "drumPattern2"); }
    int drumModel() const { return DkLook::choice (koni.apvts, "drumModel"); }
    int userIndex (int slot) const { return 1 + factoryCount + slot; }

    void update()
    {
        const auto poll = ++ticks % 15 == 0; // 0,5 s: un fichero de usuario cambiado fuera (editor de ritmos, otro programa)
        pollCompose();
        if (kitDmxShown())
            updateDmx();
        if (kit606Shown()) // 606: las teclas muestran y escriben su memoria
        {
            update606 (poll);
            return;
        }
        if (kit909Shown()) // 909: las teclas muestran su memoria
        {
            update909 (poll);
            return;
        }
        if (kit727Shown()) // 727: el LCD y las teclas muestran su memoria
        {
            update727 (poll);
            return;
        }
        if (memory606 || memory909 || memory727) // vuelta a otro kit: se releen los ritmos de la lista
        {
            memory606 = memory909 = memory727 = false;
            views[0].index = views[1].index = -2;
        }
        const auto basic = param808 ("d808Basic");
        if (basic != lastBasic808)
        {
            if (basic > 0) edit808 = basic;
            if (basic > 0 && kit808Shown() && listRunning()) // memoria elegida con la lista sonando: se para la lista
                parkList();
            if (basic > 0) last808 = true;
            lastBasic808 = basic;
        }
        // Pattern / + Pattern elegidos en el lateral con la memoria o una pista de la 808 sonando: se paran (el motor daría
        // prioridad a la memoria sin que se viera)
        if (const std::array<int, 2> list { patternParam (0), patternParam (1) }; list != lastList808)
        {
            if ((list[0] > 0 || list[1] > 0) && kit808Shown() && running808())
            {
                parked808 = basic;
                DkLook::setChoice (koni.apvts, "d808Basic", 0);
                DkLook::setChoice (koni.apvts, "d808Track", 0);
            }
            if (list[0] > 0 || list[1] > 0) last808 = false;
            lastList808 = list;
        }
        // CR-78: el motor toca las teclas de ritmo (cr78Row1/2) si hay alguna y, si no, Pattern y + Pattern (PROGRAM RHYTHM I-IV
        // o la Rhythm Library; DrumMachine.h, next78). Lo último que se elige manda: elegir Pattern con una tecla de ritmo puesta
        // suelta las teclas, y pulsar una tecla de ritmo quita Pattern y + Pattern. Antes, tras una tecla de ritmo, PROGRAM
        // RHYTHM y la lista no cambiaban lo que sonaba. Si cambian los dos a la vez (un preset), se respeta lo que trae
        if (koni.getDrumKit() == kitCR78)
        {
            const std::array<int, 2> list { patternParam (0), patternParam (1) };
            const std::array<int, 2> rows { DkLook::choice (koni.apvts, "cr78Row1"), DkLook::choice (koni.apvts, "cr78Row2") };
            const auto listChanged = list != lastList78, rowsChanged = rows != lastRows78;
            const auto anyList = list[0] > 0 || list[1] > 0, anyRow = rows[0] > 0 || rows[1] > 0;
            const auto seen = lastList78[0] >= 0; // el primer tick solo lee el estado
            if (seen && listChanged && ! rowsChanged && anyList && anyRow)
            {
                DkLook::setChoice (koni.apvts, "cr78Row1", 0);
                DkLook::setChoice (koni.apvts, "cr78Row2", 0);
            }
            else if (seen && rowsChanged && ! listChanged && anyRow && anyList)
            {
                DkLook::setChoice (koni.apvts, "drumPattern", 0);
                DkLook::setChoice (koni.apvts, "drumPattern2", 0);
            }
            lastList78 = list; // lo que se acaba de soltar se lee en el tick siguiente: cambia a 0 y no suelta nada más
            lastRows78 = rows;
        }
        // 1st / 2nd PART con un INTRO/FILL IN elegido: el motor toca ese I/F en bucle (OM p. 16, "Programming is done in both
        // BASIC RHYTHM and INTRO/FILL IN positions in exactly the same manner")
        if (const auto loopIf = kit808Shown() && mode808 <= 1 && edit808 > 12; loopIf != loopIf808)
        {
            loopIf808 = loopIf;
            koni.set808LoopIf (loopIf);
        }
        if (memoryShown())
        {
            const auto file = UserRhythms::slotFile (UserRhythms::Target::tr808, edit808 - 1);
            if (! memory || UserRhythms::memorySlot (edit808, memVariation()) != memKey
                || (poll && file.getLastModificationTime() != views[0].fileTime))
                loadMemory();
            led = koni.getDrumLed();
            step = koni.getRhythmStep (UserRhythms::Target::drums);
            return;
        }
        if (memory) // vuelta a los ritmos de la lista: se releen
        {
            memory = false;
            stepNo808 = false;
            views[0].index = views[1].index = -2;
        }
        for (int k = 0; k < 2; ++k)
        {
            auto& v = views[(size_t) k];
            const auto idx = patternParam (k);
            if (idx != v.index
                || (poll && v.user && UserRhythms::slotFile (UserRhythms::Target::drums, v.slot).getLastModificationTime() != v.fileTime))
                load (k, idx);
        }
        led = koni.getDrumLed();
        step = koni.getRhythmStep (UserRhythms::Target::drums);
    }

    void load (int k, int idx)
    {
        auto& v = views[(size_t) k];
        v = View();
        v.index = idx;
        ++version;
        if (idx <= 0)
            return;
        if (idx <= factoryCount)
        {
            const auto& p = rhythmLibrary()[(size_t) (idx - 1)];
            v.rhythm.name = p.name;
            v.rhythm.clear (p.numSteps, p.stepsPerBeat);
            for (const auto& [slotId, laneText] : p.lanes)
                v.rhythm.lanes[(size_t) slotId] = laneText;
            v.present = true;
            return;
        }
        v.user = true;
        v.slot = idx - 1 - factoryCount;
        const auto file = UserRhythms::slotFile (UserRhythms::Target::drums, v.slot);
        v.fileTime = file.getLastModificationTime();
        juce::String error;
        v.present = file.existsAsFile() && UserRhythms::read (file, UserRhythms::spec (UserRhythms::Target::drums), v.rhythm, error);
    }

    int param808 (const char* id) const { return DkLook::choice (koni.apvts, id); }
    // 808: las teclas muestran y escriben siempre su memoria (edit808), suene o no, y aunque suene la Rhythm Library: la
    // biblioteca no es del aparato y sus controles no la tocan (como el 606 y el 909)
    bool memoryShown() const { return kit808Shown(); }
    bool running808() const { return param808 ("d808Basic") > 0 || param808 ("d808Track") > 0; }
    bool trackModes() const { return mode808 == 3 || mode808 == 4; } // PLAY (RHYTHM TRACK) y COMPOSE: el selector elige pista

    // COMPOSE / PLAY con START/STOP (OM p. 19-22). COMPOSE: arranca grabando en la pista elegida (edición si ya tiene
    // compases) con el BASIC RHYTHM elegido; parar guarda la pista. PLAY: toca la pista elegida (d808Track)
    void startStop808Track()
    {
        if (mode808 == 3)
        {
            DkLook::setChoice (koni.apvts, "d808Basic", 0);
            DkLook::setChoice (koni.apvts, "d808Track", param808 ("d808Track") > 0 ? 0 : track808);
            return;
        }
        if (running808()) // parar (y terminar la composición)
        {
            if (composeUi && ! composeSeen) { koni.cancel808Compose(); composeUi = false; }
            if (const auto b = param808 ("d808Basic"); b > 0) parked808 = b;
            DkLook::setChoice (koni.apvts, "d808Basic", 0);
            DkLook::setChoice (koni.apvts, "d808Track", 0);
            return;
        }
        tracks808 = UserRhythms::readTracks();
        composeStart = (track808 - 1) * UserRhythms::trackMeasures;
        const auto edit = tracks808[(size_t) composeStart] != 0;
        composeEdit = edit;
        koni.arm808Compose (composeStart, edit);
        composeUi = true;
        composeSeen = false;
        const auto basic = parked808 > 0 ? parked808 : edit808 <= 12 ? edit808 : 1;
        parked808 = 0;
        DkLook::setChoice (koni.apvts, "d808Basic", basic);
    }
    // Recoge lo grabado; al terminar (STOP, final de la pista al editar, memoria llena) marca el final y guarda
    void pollCompose()
    {
        if (! composeUi) return;
        const auto composingNow = koni.is808Composing();
        composeSeen = composeSeen || composingNow;
        const auto end = juce::jmax (composeStart, koni.get808ComposeEnd()); // siguiente compás por grabar
        for (int i = composeStart; i < juce::jmin (UserRhythms::trackSlots, end + 1); ++i)
            if (const auto v = koni.take808Composed (i); v > 0)
                tracks808[(size_t) i] = (juce::uint8) v;
        if (! composeSeen || composingNow) return;
        composeUi = false;
        koni.take808ComposeEnded();
        // Grabación (no edición): el compás en que se pulsó STOP es el último; detrás, el final (OM p. 19)
        if (! composeEdit && end < UserRhythms::trackSlots)
            tracks808[(size_t) end] = 0;
        if (! UserRhythms::writeTracks (tracks808))
        {
            if (notify) notify ("Could not save", "Could not write " + UserRhythms::tracksFile().getFullPathName() + ".");
            return;
        }
        koni.updateUserRhythms (UserRhythms::Target::tr808, true);
        if (running808()) // terminó solo: se para, como al pulsar STOP
        {
            if (const auto b = param808 ("d808Basic"); b > 0) parked808 = b;
            DkLook::setChoice (koni.apvts, "d808Basic", 0);
        }
    }
    // CLEAR en COMPOSE: borra la pista elegida (TRACK CLEAR, OM p. 19)
    void confirmClearTrack808() // sin confirmación, como el aparato
    {
        auto tr = UserRhythms::readTracks();
        for (int i = 0; i < UserRhythms::trackMeasures; ++i)
            tr[(size_t) ((track808 - 1) * UserRhythms::trackMeasures + i)] = 0;
        if (! UserRhythms::writeTracks (tr))
        {
            if (notify) notify ("Could not save", "Could not write " + UserRhythms::tracksFile().getFullPathName() + ".");
            return;
        }
        koni.updateUserRhythms (UserRhythms::Target::tr808, true);
    }
    //==========================================================================
    // TR-606 (User/Drum Machine/TR-606/HARDWARE.md, Panel y funcionamiento; OM p. 13-31). Memoria UserRhythms::Target::tr606
    // (32 patrones) y Tr606Tracks (8 pistas); suena con d606Pattern / d606Chain (PATTERN y TRACK WRITE) o d606Track (TRACK
    // PLAY). Lo demás es estado de la interfaz, como en el aparato: MODE, TRACK/INSTRUMENT (una sola perilla: instrumento en
    // PATTERN WRITE, pista en los modos TRACK), SCALE, grupo I / II, patrón o cadena elegidos, compás del cursor. Con el
    // ratón no se pueden mantener dos teclas: FUNCTION y PATTERN CLEAR (parado en PATTERN WRITE) quedan encendidas hasta la
    // tecla siguiente (FUNCTION en los modos TRACK, hasta pulsarla otra vez: la entrada de compás usa varias teclas), y una
    // cadena se elige con clic en la primera tecla y Mayúsculas + clic en la última (HARDWARE.md §3)
    int mode606 = 2;               // MODE: 0 TRACK WRITE, 1 TRACK PLAY, 2 PATTERN PLAY, 3 PATTERN WRITE (de arriba abajo)
    int inst606 = 1;               // TRACK/INSTRUMENT 0-7: AC, BD, SD, LT, HT, CY, OH, CH = pistas 1-8
    int scale606 = 0;              // SCALE 1-4 (índice 0-3) = 4, 8, 3, 6 pasos por negra (OM p. 24, 32)
    int group606 = 0;              // PATTERN GROUP: 0 I, 1 II (cambia solo parado)
    int sel606 = 1, chain606 = 1;  // patrón elegido (1-32) y largo de la cadena desde él (1-4)
    int cursor606 = 1;             // compás del cursor en la pista, contado desde su principio (1-256)
    bool function606 = false, clear606 = false;
    int pendingMark606 = 0;        // TRACK WRITE en marcha: 1 D.S. o 2 D.C. pulsados; los graba el siguiente TAP (OM p. 30)
    int entryHundreds606 = 0, entryRest606 = 0; // FUNCTION + teclas BAR: centenas y las dos últimas cifras
    bool memory606 = false;        // views[0] es un patrón de la memoria del 606
    int edit606 = 0;               // patrón cargado en views[0] (1-32)
    int lastPattern606 = -1;       // d606Pattern visto: si cambia fuera (automatización, preset), la elección lo sigue
    UserRhythms::Tr606Tracks::Data tracksView606 {}; // copia de las pistas para la lectura (se relee cada 0,5 s y al escribir)
    bool tracksLoaded606 = false;

    static constexpr int numTracks606 = UserRhythms::Tr606Tracks::numTracks;
    bool kit606Shown() const { return koni.getDrumKit() == kit606; }
    bool running606() const { return param808 ("d606Pattern") > 0 || param808 ("d606Track") > 0; }
    bool trackMode606() const { return mode606 <= 1; }
    int track606() const { return inst606 + 1; }
    static int grid606 (int scale) { static constexpr int g[] { 4, 8, 3, 6 }; return g[juce::jlimit (0, 3, scale)]; }
    static juce::String patternName606 (int n) { return n < 1 ? juce::String ("-") : juce::String (n <= 16 ? "I-" : "II-") + juce::String ((n - 1) % 16 + 1); }
    // Grupo que se ve: el del patrón que suena (en marcha no cambia) o el elegido
    int shownGroup606() const
    {
        if (const auto p = param808 ("d606Pattern"); p > 0) return (p - 1) / 16;
        if (const auto playing = koni.get606Playing(); playing > 0 && param808 ("d606Track") > 0) return (playing - 1) / 16;
        return group606;
    }
    int songLength606() const { return UserRhythms::Tr606Tracks::songLength (track606()); }
    // Compás que suena en TRACK PLAY, contado desde el principio de la pista; -1 si no suena una pista
    int playingBar606() const
    {
        const auto idx = koni.get606Bar();
        return idx < 0 || param808 ("d606Track") <= 0 ? -1 : idx - UserRhythms::Tr606Tracks::base (param808 ("d606Track")) + 1;
    }

    void setMode606 (int i)
    {
        if (i == mode606) return;
        if (running606()) // otro modo: el ritmo se para (con el aparato hay que pararlo para pasar de patrones a pistas)
        {
            DkLook::setChoice (koni.apvts, "d606Pattern", 0);
            DkLook::setChoice (koni.apvts, "d606Track", 0);
        }
        mode606 = i;
        function606 = clear606 = false;
        pendingMark606 = 0;
    }
    void setInst606 (int i)
    {
        static const DrumSlot lanes606[8] { DrumSlot::BD, DrumSlot::BD, DrumSlot::SD, DrumSlot::LT, DrumSlot::HT, DrumSlot::CY,
                                            DrumSlot::OH, DrumSlot::CH }; // [0] = AC
        inst606 = juce::jlimit (0, 7, i);
        accentLane = inst606 == 0;
        if (inst606 > 0) lane = lanes606[inst606];
        cursor606 = juce::jlimit (1, songLength606(), cursor606);
    }

    // RUN/STOP. TRACK PLAY: la pista desde el compás del cursor; al parar, el cursor queda en el compás que sonaba. Los demás
    // modos: el patrón o la cadena elegidos; TRACK WRITE arranca con el compás del cursor si ya tiene patrón (OM p. 29)
    void startStop606()
    {
        namespace T6 = UserRhythms::Tr606Tracks;
        if (mode606 == 1)
        {
            if (param808 ("d606Track") > 0)
            {
                if (const auto bar = playingBar606(); bar > 0) cursor606 = bar;
                DkLook::setChoice (koni.apvts, "d606Track", 0);
                return;
            }
            DkLook::setChoice (koni.apvts, "d606Pattern", 0);
            koni.set606TrackStart (T6::base (track606()) + cursor606 - 1);
            DkLook::setChoice (koni.apvts, "d606Track", track606());
            return;
        }
        if (param808 ("d606Track") > 0 || param808 ("d606Pattern") > 0) // sonando (una pista, en otro modo): se para
        {
            stopMemory606();
            return;
        }
        if (mode606 == 0)
            if (const auto stored = trackBar606 (T6::read(), cursor606); stored > 0)
            {
                sel606 = stored;
                chain606 = 1;
                group606 = (stored - 1) / 16;
            }
        function606 = clear606 = false;
        DkLook::setChoice (koni.apvts, "d606Chain", chain606 - 1);
        DkLook::setChoice (koni.apvts, "d606Pattern", sel606);
    }
    // Para la memoria del 606 (pista o patrón). Una pista en TRACK PLAY deja el cursor en el compás que sonaba
    void stopMemory606()
    {
        if (param808 ("d606Track") > 0)
        {
            if (const auto bar = playingBar606(); mode606 == 1 && bar > 0) cursor606 = bar;
            DkLook::setChoice (koni.apvts, "d606Track", 0);
        }
        DkLook::setChoice (koni.apvts, "d606Pattern", 0);
        pendingMark606 = 0;
    }
    int trackBar606 (const UserRhythms::Tr606Tracks::Data& d, int bar) const
    {
        const auto i = UserRhythms::Tr606Tracks::base (track606()) + bar - 1;
        return bar >= 1 && bar <= songLength606() ? (int) d.bars[(size_t) i] : 0;
    }

    // Tecla SELECTOR i (0..15)
    void key606 (int i, bool shift)
    {
        const auto run = running606();
        if (function606) { functionKey606 (i); return; }
        if (clear606) // CLEAR + tecla: borra ese patrón; Mayúsculas + clic en una tecla posterior del mismo bloque de 4 que el
        {             // elegido: la cadena entera (teclas 1 y 2 a la vez + CLEAR, OM p. 27)
            clear606 = false;
            const auto n = group606 * 16 + i + 1;
            const auto from = shift && (n - 1) / 4 == (sel606 - 1) / 4 && n > sel606 ? sel606 : n;
            for (int k = from; k <= n; ++k)
                confirmClearPattern606 (k);
            return;
        }
        if (mode606 == 1) return; // TRACK PLAY: las teclas solo muestran
        if (mode606 == 3 && run)  // PATTERN WRITE en marcha: paso sí / no del instrumento (AC: acento)
        {
            if (i < numSteps()) toggleStep (i, shift);
            else if (notify)
                notify ("Beyond the last step", "This key is past the last step of the pattern. To lengthen it: FUNCTION, then the "
                        "key of the new last step (LAST STEP row).");
            return;
        }
        // Elegir patrón o cadena: parado (PATTERN PLAY / WRITE, TRACK WRITE) o en marcha (PATTERN PLAY, TRACK WRITE: entra
        // al acabar el compás). Cadena: Mayúsculas + clic en la última tecla del mismo bloque de 4 (OM p. 13, 26)
        const auto n = shownGroup606() * 16 + i + 1;
        if (shift && (n - 1) / 4 == (sel606 - 1) / 4 && n > sel606)
            chain606 = n - sel606 + 1;
        else
        {
            sel606 = n;
            chain606 = 1;
        }
        if (run)
        {
            DkLook::setChoice (koni.apvts, "d606Chain", chain606 - 1);
            DkLook::setChoice (koni.apvts, "d606Pattern", sel606);
        }
    }

    // FUNCTION + tecla. PATTERN WRITE en marcha: último paso (fila LAST STEP). Modos TRACK parados: número de compás con la
    // fila BAR (1-9, 0, 100, 200; 115 = 100, 1, 5: OM p. 31), DEL e INS (TRACK WRITE). Teclas 13 y 14 ("/"): sin función
    // descrita en el OM (laguna 1)
    void functionKey606 (int i)
    {
        if (mode606 == 3 && running606())
        {
            function606 = false;
            setLength606 (i + 1);
            return;
        }
        if (! trackMode606() || running606())
        {
            function606 = false;
            return;
        }
        if (i <= 9)
            entryRest606 = (entryRest606 * 10 + (i == 9 ? 0 : i + 1)) % 100;
        else if (i <= 11)
        {
            entryHundreds606 = i - 9;
            entryRest606 = 0;
        }
        else if (i <= 13)
        {
            if (notify) notify ("\"/\" keys", "The owner's manual does not describe these two keys of the BAR row; they do nothing here.");
            return;
        }
        else
        {
            if (mode606 == 0) delIns606 (i == 15);
            else if (notify) notify (i == 15 ? "INS" : "DEL", "Bars are deleted and inserted in TRACK WRITE, stopped.");
            return;
        }
        cursor606 = juce::jlimit (1, songLength606(), entryHundreds606 * 100 + entryRest606);
    }

    void pressFunction606()
    {
        if (mode606 == 3 && running606()) // memoriza SCALE en el patrón que suena y espera la tecla del último paso
        {
            if (! function606) setScale606();
            function606 = ! function606;
            return;
        }
        if (trackMode606() && ! running606())
        {
            function606 = ! function606;
            entryHundreds606 = entryRest606 = 0;
            return;
        }
        function606 = false;
        if (notify)
            notify ("FUNCTION", "FUNCTION works in PATTERN WRITE while running (it stores SCALE in the pattern, shows the beats, and "
                    "with a key sets the last step) and in the TRACK modes while stopped (bar number with the BAR keys, DEL / INS, "
                    "D.S. and D.C. bar with PATTERN GROUP and CLEAR).");
    }

    // CLEAR/RESET (D.C. / BAR RESET / PATTERN CLEAR)
    void pressClear606()
    {
        const auto run = running606();
        if (mode606 == 3) // PATTERN WRITE: parado, + tecla = borrar ese patrón; en marcha, el instrumento elegido
        {
            if (run) confirmClear (false);
            else clear606 = ! clear606;
            return;
        }
        if (mode606 == 2) return; // PATTERN PLAY: sin función
        if (! run)
        {
            if (function606) // muestra el compás D.C.
            {
                const auto dc = UserRhythms::Tr606Tracks::read().dc[(size_t) (track606() - 1)];
                if (dc > 0) cursor606 = dc;
                else if (notify) notify ("D.C.", "Track " + juce::String (track606()) + " has no D.C. bar.");
                return;
            }
            cursor606 = 1; // BAR RESET
            return;
        }
        if (mode606 == 0) pendingMark606 = pendingMark606 == 2 ? 0 : 2; // D.C.: lo graba el siguiente TAP
    }

    // PATTERN GROUP (segno)
    void pressGroup606()
    {
        const auto run = running606();
        if (mode606 == 0 && run) { pendingMark606 = pendingMark606 == 1 ? 0 : 1; return; } // D.S.: lo graba el siguiente TAP
        if (run)
        {
            if (notify) notify ("PATTERN GROUP", mode606 == 1 ? "In TRACK PLAY the group comes from the track."
                                                              : "The pattern group changes only while the rhythm is stopped.");
            return;
        }
        if (function606 && trackMode606()) // muestra el compás D.S.
        {
            const auto ds = UserRhythms::Tr606Tracks::read().segno[(size_t) (track606() - 1)];
            if (ds > 0) cursor606 = ds;
            else if (notify) notify ("D.S.", "Track " + juce::String (track606()) + " has no D.S. bar.");
            return;
        }
        if (mode606 == 1)
        {
            if (notify) notify ("PATTERN GROUP", "In TRACK PLAY the group comes from the track.");
            return;
        }
        group606 = 1 - group606;
        sel606 = group606 * 16 + (sel606 - 1) % 16 + 1;
    }

    // WRITE/NEXT (D.S. / TAP / STEP RESET)
    void pressTap606()
    {
        const auto run = running606();
        if (mode606 == 3) { if (run) tapWrite(); return; } // TAP: escritura en tiempo real
        if (mode606 == 2) { if (run) koni.drum606StepReset(); return; }
        if (! run) { cursor606 = juce::jmin (songLength606(), cursor606 + 1); return; } // TRACK parado: compás siguiente
        if (mode606 == 1) { koni.drum606Segno(); return; } // salto al D.S. al acabar el compás
        writeBars606();
    }

    // TRACK WRITE en marcha: TAP escribe el patrón (o la cadena entera) que suena en el compás del cursor y avanza los
    // compases que ocupe; con D.S. / D.C. pulsados antes, marca el compás (D.S.: el primero escrito; D.C.: el último). El
    // compás siguiente suena con lo que ya tenía (OM p. 29); si está vacío, sigue lo elegido
    void writeBars606()
    {
        namespace T6 = UserRhythms::Tr606Tracks;
        auto d = T6::read();
        const auto t = track606(), base = T6::base (t), len = songLength606();
        const auto first = juce::jmax (1, param808 ("d606Pattern"));
        const auto blockEnd = (first - 1) / 4 * 4 + 4;
        const auto chain = juce::jlimit (1, blockEnd - first + 1, param808 ("d606Chain") + 1);
        for (int k = 0; k < chain && cursor606 + k <= len; ++k)
            d.bars[(size_t) (base + cursor606 - 1 + k)] = (juce::uint8) (first + k);
        if (pendingMark606 == 1) d.segno[(size_t) (t - 1)] = cursor606;
        if (pendingMark606 == 2) d.dc[(size_t) (t - 1)] = juce::jmin (len, cursor606 + chain - 1);
        pendingMark606 = 0;
        cursor606 = juce::jmin (len, cursor606 + chain);
        if (! T6::write (d))
        {
            if (notify) notify ("Could not save", "Could not write " + T6::file().getFullPathName() + ".");
            return;
        }
        tracksView606 = d;
        koni.updateUserRhythms (UserRhythms::Target::tr606, true);
        if (const auto next = trackBar606 (d, cursor606); next > 0)
        {
            sel606 = next;
            chain606 = 1;
            DkLook::setChoice (koni.apvts, "d606Chain", 0);
            DkLook::setChoice (koni.apvts, "d606Pattern", next);
        }
    }

    // DEL / INS en el compás del cursor (TRACK WRITE parado, OM p. 31). INS duplica el compás y desplaza el resto uno a la
    // derecha (el último de la canción se pierde si estaba lleno). Las marcas D.S. / D.C. detrás del cursor se desplazan con
    // sus compases [E: el OM no lo dice]
    void delIns606 (bool insert)
    {
        namespace T6 = UserRhythms::Tr606Tracks;
        auto d = T6::read();
        const auto t = track606(), base = T6::base (t), len = songLength606(), at = base + cursor606 - 1;
        if (insert)
            for (int i = base + len - 1; i > at; --i) d.bars[(size_t) i] = d.bars[(size_t) (i - 1)];
        else
        {
            for (int i = at; i < base + len - 1; ++i) d.bars[(size_t) i] = d.bars[(size_t) (i + 1)];
            d.bars[(size_t) (base + len - 1)] = 0;
        }
        for (auto* mark : { &d.segno[(size_t) (t - 1)], &d.dc[(size_t) (t - 1)] })
            if (*mark > cursor606) *mark = juce::jlimit (1, len, *mark + (insert ? 1 : -1));
        if (! T6::write (d))
        {
            if (notify) notify ("Could not save", "Could not write " + T6::file().getFullPathName() + ".");
            return;
        }
        tracksView606 = d;
        koni.updateUserRhythms (UserRhythms::Target::tr606, true);
    }

    // PATTERN CLEAR + tecla (PATTERN WRITE parado): borra los golpes del patrón; conserva SCALE y último paso (OM p. 17)
    // Sin confirmación, como el aparato
    void confirmClearPattern606 (int n)
    {
        const auto file = UserRhythms::slotFile (UserRhythms::Target::tr606, n - 1);
        UserRhythms::Sections secs;
        juce::String error;
        if (! file.existsAsFile() || ! UserRhythms::readSections (file, secs, error) || ! secs.has[(size_t) UserRhythms::secA])
            return; // sin escribir: ya está vacío
        auto& r = secs.sec[(size_t) UserRhythms::secA];
        for (auto& l : r.lanes) l.clear();
        if (! UserRhythms::writeSections (secs, "TR-606 " + patternName606 (n), file))
        {
            if (notify) notify ("Could not save", "Could not write " + file.getFullPathName() + ".");
            return;
        }
        koni.updateUserRhythms (UserRhythms::Target::tr606, true);
        if (memory606 && edit606 == n) loadMemory606 (n);
    }

    // Último paso (FUNCTION + tecla) y SCALE (FUNCTION) del patrón que suena, conservando los golpes que caben
    void setLength606 (int steps)
    {
        auto* r = writable();
        if (r == nullptr) return;
        r->resize (steps); // los pasos que quedan fuera se conservan y vuelven al alargar
        r->part1 = 0;
        save();
    }
    void setScale606()
    {
        auto* r = writable();
        if (r == nullptr) return;
        r->stepsPerBeat = grid606 (scale606);
        save();
    }

    // TAP en marcha (606 PATTERN WRITE, 808 1st / 2nd PART, TS-1 del CR-78): golpe del instrumento elegido en el paso que
    // suena (pos; -1 = el LED); con AC, el acento del paso (pista AC: también vacío). Cuantización al paso en curso [E:
    // laguna 4 del 606, el OM no la describe; en la 808 y en el CR-78 tampoco]
    void tapWrite (int pos = -1)
    {
        if (pos < 0) pos = led;
        auto* r = writable();
        if (r == nullptr || pos < 0 || pos >= r->numSteps) return;
        const auto at = (size_t) pos;
        if (accentLane)
        {
            auto& t = r->totalAccent;
            if (t.size() != (size_t) r->numSteps) t.resize ((size_t) r->numSteps, '.');
            if (t[at] == 'X') return;
            t[at] = 'X';
        }
        else
        {
            auto& l = r->lanes[(size_t) lane];
            if (l.size() != (size_t) r->numSteps) l.resize ((size_t) r->numSteps, '.');
            if (l[at] != '.') return;
            l[at] = accentAt (pos) ? 'X' : 'x';
        }
        save();
    }

    // LED de la tecla i: 0 apagado, 1 encendido, 2 parpadeando
    int keyLed606 (int i) const
    {
        const auto run = running606();
        if (trackMode606() && (! run || mode606 == 1 || function606)) // número de compás: centenas y decenas fijas, unidades
        {                                                             // parpadeando (OM p. 31)
            const auto bar = mode606 == 1 && run && playingBar606() > 0 ? playingBar606() : cursor606;
            const auto keyOf = [] (int digit) { return digit == 0 ? 9 : digit - 1; };
            const auto hundreds = bar / 100, tens = bar % 100 / 10, units = bar % 10;
            if (i == keyOf (units)) return 2; // decenas = unidades (11, 22...): parpadea [E: laguna 5]
            if (hundreds > 0 && i == 9 + hundreds) return 1;
            if ((tens > 0 || hundreds > 0) && i == keyOf (tens)) return 1;
            return 0;
        }
        if (mode606 == 3 && run)
        {
            if (function606) return i < numSteps() && i % juce::jmax (1, stepsPerBeat()) == 0 ? 1 : 0; // tiempos (OM p. 18)
            return i < numSteps() && shownCell (i) != '.' ? 1 : 0;
        }
        // Patrón o cadena: parado, el primero parpadea y los demás fijos (OM p. 13); en marcha, parpadea el que suena
        const auto first = run ? param808 ("d606Pattern") : sel606;
        const auto blockEnd = (first - 1) / 4 * 4 + 4;
        const auto chain = juce::jlimit (1, juce::jmax (1, blockEnd - first + 1), run ? param808 ("d606Chain") + 1 : chain606);
        const auto n = shownGroup606() * 16 + i + 1;
        if (n < first || n >= first + chain) return 0;
        const auto blinking = run ? koni.get606Playing() : first;
        return n == blinking ? 2 : 1;
    }
    bool stepFrame606() const { return ! (trackMode606() && (! running606() || mode606 == 1 || function606)); }

    // Lectura del estado (lateral TRACK READOUT; en el aparato se lee en los LED): modo, patrón, último paso y SCALE; pista y
    // compás; D.S., D.C., grupo y marca pendiente
    juce::StringArray readout606() const
    {
        static const char* modes[4] { "TRACK WRITE", "TRACK PLAY", "PATTERN PLAY", "PATTERN WRITE" };
        const auto run = running606();
        const auto playing = koni.get606Playing();
        const auto pattern = run && playing > 0 ? playing : sel606;
        const auto steps = views[0].present ? views[0].rhythm.numSteps : 16;
        const auto grid = views[0].present ? views[0].rhythm.stepsPerBeat : 4;
        const auto scale = grid == 8 ? 2 : grid == 3 ? 3 : grid == 6 ? 4 : 1;
        const auto chain = run ? param808 ("d606Chain") + 1 : chain606;
        auto line1 = juce::String (modes[mode606]) + (run ? " RUN" : "");
        if (! run && listRunning()) // suena la lista del lateral, no la memoria
            if (auto* p = koni.apvts.getParameter ("drumPattern"))
                line1 = "LIST RUN: " + (patternParam (0) > 0 ? p->getCurrentValueAsText() : juce::String ("+ Pattern"));
        auto right = patternName606 (pattern) + (chain > 1 ? "+" + juce::String (chain - 1) : juce::String()) + "  "
                   + juce::String (steps) + "/16 S" + juce::String (scale);
        const auto& d = tracksView606;
        const auto t = (size_t) (track606() - 1);
        const auto bar = mode606 == 1 && run && playingBar606() > 0 ? playingBar606() : cursor606;
        const auto three = [] (int v) { return v > 0 ? juce::String (v).paddedLeft ('0', 3) : juce::String ("---"); };
        auto line3 = DkLook::utf8 ("\xc2\xa7 ") + three (d.segno[t]) + "   D.C. " + three (d.dc[t]) + "   GRP " + (shownGroup606() == 0 ? "I" : "II");
        if (pendingMark606 > 0) line3 << (pendingMark606 == 1 ? "  [D.S.]" : "  [D.C.]");
        return { line1, right, "TRACK " + juce::String (track606()) + "  BAR " + three (bar)
                                   + (function606 ? "  FUNC" : clear606 ? "  CLEAR" : ""), line3 };
    }

    void loadMemory606 (int n)
    {
        memory606 = true;
        edit606 = n;
        auto& v = views[0];
        v = View();
        v.index = 2000 + n; // positivo: hay patrón elegido (no es un índice de la lista)
        v.user = true;
        v.slot = n - 1;
        views[1] = View();
        views[1].index = 0;
        ++version;
        const auto file = UserRhythms::slotFile (UserRhythms::Target::tr606, n - 1);
        v.fileTime = file.getLastModificationTime();
        UserRhythms::Sections secs;
        juce::String error;
        if (file.existsAsFile() && UserRhythms::readSections (file, secs, error) && secs.has[(size_t) UserRhythms::secA])
        {
            v.rhythm = secs.sec[(size_t) UserRhythms::secA];
            v.present = true;
        }
        v.rhythm.name = "TR-606 " + patternName606 (n);
    }

    void update606 (bool poll)
    {
        // Pattern / + Pattern elegidos en el lateral con la memoria sonando: se para la memoria y suena lo elegido
        if (const std::array<int, 2> list { patternParam (0), patternParam (1) }; list != lastList606)
        {
            if ((list[0] > 0 || list[1] > 0) && running606())
                stopMemory606();
            if (list[0] > 0 || list[1] > 0)
                last606 = false;
            lastList606 = list;
        }
        // d606Pattern cambiado fuera (automatización, preset, lateral): la elección lo sigue
        if (const auto p = param808 ("d606Pattern"); p != lastPattern606)
        {
            if (p > 0)
            {
                sel606 = p;
                chain606 = param808 ("d606Chain") + 1;
                group606 = (p - 1) / 16;
            }
            lastPattern606 = p;
        }
        if (poll || ! tracksLoaded606)
        {
            tracksView606 = UserRhythms::Tr606Tracks::read();
            tracksLoaded606 = true;
        }
        const auto playing = koni.get606Playing();
        const auto shown = running606() && playing > 0 ? playing : sel606;
        const auto file = UserRhythms::slotFile (UserRhythms::Target::tr606, shown - 1);
        if (! memory606 || shown != edit606 || (poll && file.getLastModificationTime() != views[0].fileTime))
            loadMemory606 (shown);
        led = koni.getDrumLed();
        step = koni.getRhythmStep (UserRhythms::Target::drums);
    }

    int memVariation() const { return edit808 <= 12 ? (param808 ("d808BasicVar") == 2 ? 1 : 0) : param808 ("d808IfVar"); }
    static int grid808 (int preScale) { static constexpr int g[] { 3, 6, 4, 8 }; return g[juce::jlimit (0, 3, preScale)]; }
    juce::String memoryName() const
    {
        return (edit808 <= 12 ? "Basic Rhythm " + juce::String (edit808) : "Intro/Fill In " + juce::String (edit808 - 12))
               + (memVariation() == 0 ? " A" : " B");
    }

    void loadMemory()
    {
        memory = true;
        memKey = UserRhythms::memorySlot (edit808, memVariation());
        auto& v = views[0];
        v = View();
        v.index = 1000 + memKey; // positivo: hay patrón elegido (no es un índice de la lista)
        v.user = true;
        v.slot = edit808 - 1;
        views[1] = View();
        views[1].index = 0;
        ++version;
        memSecs = {};
        const auto file = UserRhythms::slotFile (UserRhythms::Target::tr808, edit808 - 1);
        v.fileTime = file.getLastModificationTime();
        juce::String error;
        if (file.existsAsFile())
            UserRhythms::readSections (file, memSecs, error);
        const auto k = (size_t) (memVariation() == 0 ? UserRhythms::secA : UserRhythms::secB);
        v.present = memSecs.has[k];
        if (v.present) v.rhythm = memSecs.sec[k];
        v.rhythm.name = memoryName();
    }

    // Teclas en PLAY / MANUAL PLAY: 1-12 eligen el BASIC RHYTHM (la misma otra vez: nada, como en el aparato); 13-16 el
    // INTRO/FILL IN. Parado, solo se elige: suena con START/STOP (OM p. 11: el LED de la elegida parpadea)
    void pickKey808 (int key)
    {
        edit808 = key;
        if (key > 12)
        {
            DkLook::setChoice (koni.apvts, "d808IfPattern", key - 13);
            return;
        }
        if (! running808()) { parked808 = key; return; }
        DkLook::setChoice (koni.apvts, "d808Basic", key);
    }
    bool keyLit808 (int i) const
    {
        if (mode808 == 5) return i + 1 == edit808; // PATTERN CLEAR: el ritmo que borrará CLEAR, fijo (OM p. 14)
        if (mode808 < 2 || mode808 > 4) return false;
        if (mode808 == 3) return i + 1 == koni.get808Playing(); // RHYTHM TRACK PLAY: el patrón del compás que suena
        if (i < 12) // el que suena; parado, el elegido (parpadea en el aparato, OM p. 11)
            return i + 1 == (running808() ? param808 ("d808Basic") : parked808 > 0 ? parked808 : edit808 <= 12 ? edit808 : 0);
        const auto chosen = i - 12 == param808 ("d808IfPattern");
        return chosen && (! koni.drum808IntroArmed() || Knob::blinkOn()); // intro armada: parpadea (OM p. 12)
    }
    // LED de la tecla fuera de 1st / 2nd PART: en marcha, el recorrido de los pasos (y en TRACK PLAY el ritmo del compás,
    // fijo); parado, el ritmo elegido parpadea (OM p. 11-12: "the LED on the Rhythm you had selected will again begin to
    // flash"; en COMPOSE, p. 19)
    bool keyLed808 (int i, int part) const
    {
        if (mode808 == 5) return keyLit808 (i);
        if (running808())
            return runningAt (i, part) != (mode808 == 3 && keyLit808 (i));
        return keyLit808 (i) && Knob::blinkOn();
    }

    // TAP en PLAY / MANUAL PLAY con la memoria: parado, arma o desarma la intro; en marcha, pide un fill-in
    bool tapIsFill808() const { return memoryShown() && (mode808 == 2 || mode808 == 4); }
    void tap808() { koni.drum808Tap (step < 0); }

    // CLEAR en modo CLEAR: borra el patrón con la rejilla de PRE-SCALE y 16 pasos (OM p. 15-18, 23); con AB, A y B
    void confirmClear808() // sin confirmación, como el aparato
    {
        if (! memory) return;
        const auto both = edit808 <= 12 && param808 ("d808BasicVar") == 1;
        for (int k = 0; k < 2; ++k)
        {
            const auto sec = (size_t) (k == 0 ? UserRhythms::secA : UserRhythms::secB);
            if (! both && k != memVariation()) continue;
            memSecs.sec[sec] = {};
            memSecs.sec[sec].clear (16, grid808 (preScale808));
            memSecs.has[sec] = true;
        }
        const auto shown = (size_t) (memVariation() == 0 ? UserRhythms::secA : UserRhythms::secB);
        views[0].rhythm = memSecs.sec[shown];
        views[0].rhythm.name = memoryName();
        views[0].present = true;
        shareAB808 (views[0].rhythm); // la otra variación toma la rejilla y el largo (OM p. 17)
        save();
    }

    // STEP NO.: largo de la parte mostrada (1st PART: la 1.ª, 1-16; 2nd PART: la 2.ª, 1-16), conservando los golpes que caben
    // y la otra parte (OM p. 16-17)
    void setLength808 (int part, int steps)
    {
        stepNo808 = false;
        auto* r = writable();
        if (r == nullptr) return;
        const auto oldFirst = r->firstPart(), oldSecond = r->numSteps - oldFirst;
        reshape808 (*r, part == 0 ? steps : oldFirst, part == 0 ? oldSecond : steps);
        shareAB808 (*r);
        save();
    }

    // PRE-SCALE SET: CLEAR en 1st / 2nd PART fija la rejilla de la PRE-SCALE elegida en el patrón, sin borrarlo (OM p. 14-17,
    // 23: "CLEAR button (PATTERN CLEAR, TRACK CLEAR, PRE-SCALE SET, STEP NUMBER SET)")
    void preScaleSet808()
    {
        auto* r = writable();
        if (r == nullptr) return;
        r->stepsPerBeat = grid808 (preScale808);
        shareAB808 (*r);
        save();
    }

    // A y B comparten PRE-SCALE y número de pasos ("Setting a PRE SCALE and Step number in one mode will always make it the
    // same in the other", OM p. 17): la otra variación de la memoria toma la rejilla y los largos de las dos partes
    void shareAB808 (const UserRhythms::Rhythm& r)
    {
        if (! memory || memory606 || memory909) return;
        const auto other = (size_t) (memVariation() == 0 ? UserRhythms::secB : UserRhythms::secA);
        if (! memSecs.has[other]) return;
        auto& o = memSecs.sec[other];
        o.stepsPerBeat = r.stepsPerBeat;
        const auto first = r.firstPart();
        reshape808 (o, first, r.numSteps - first);
    }

    // Largos nuevos de las dos partes, conservando los golpes que caben en cada una
    static void reshape808 (UserRhythms::Rhythm& rr, int first, int second)
    {
        auto* r = &rr;
        const auto oldFirst = r->firstPart(), oldSecond = r->numSteps - oldFirst;
        first = juce::jlimit (1, 16, first);
        second = juce::jlimit (0, 16, second);
        for (auto& l : r->lanes)
        {
            if (l.empty()) continue;
            std::string n;
            for (int i = 0; i < first; ++i) n += i < oldFirst && (size_t) i < l.size() ? l[(size_t) i] : '.';
            for (int i = 0; i < second; ++i)
            {
                const auto j = (size_t) (oldFirst + i);
                n += i < oldSecond && j < l.size() ? l[j] : '.';
            }
            l = n;
        }
        r->numSteps = first + second;
        r->part1 = second > 0 ? first : 0;
    }

    int numSteps() const { return views[0].present ? views[0].rhythm.numSteps : 16; }
    int firstPart() const { return views[0].present ? views[0].rhythm.firstPart() : 16; }
    int stepsPerBeat() const { return views[0].present ? views[0].rhythm.stepsPerBeat : 4; }

    char cell (DrumSlot s, int i) const
    {
        const auto& v = views[0];
        if (! v.present || i < 0 || i >= v.rhythm.numSteps) return '.';
        const auto& l = v.rhythm.lanes[(size_t) s];
        return l.size() > (size_t) i ? l[(size_t) i] : '.';
    }
    bool accentAt (int i) const
    {
        if (const auto& v = views[0]; v.present && ! memory909 && v.rhythm.totalAccent.size() > (size_t) i
                                      && v.rhythm.totalAccent[(size_t) i] == 'X')
            return true; // pista AC (fila de acento del paso)
        for (int s = 0; s < (int) DrumSlot::Bass; ++s)
            if (cell ((DrumSlot) s, i) == 'X') return true;
        return false;
    }
    // Lo que muestra un paso: el golpe del instrumento elegido o, en la posición de acento, si el paso lleva acento
    // 909: TOTAL ACCENT es su propia fila (vivo); en escritura de flam, el flam del instrumento (vivo); si no, el flam cuenta
    // como golpe normal (tenue)
    char shownCell (int i) const
    {
        if (memory909)
        {
            const auto& v = views[0];
            if (accentLane)
                return v.present && i < v.rhythm.numSteps && v.rhythm.totalAccent.size() > (size_t) i
                           && v.rhythm.totalAccent[(size_t) i] == 'X' ? 'X' : '.';
            const auto c = cell (lane, i);
            if (flam909) return c == 'F' ? 'X' : '.';
            return c == 'F' ? 'x' : c;
        }
        return accentLane ? (accentAt (i) ? 'X' : '.') : cell (lane, i);
    }

    // Mitad de un ritmo de 32 pasos que suena (0 / 1); -1 parado, con otro largo o con dos patrones
    int playingPart() const
    {
        if (memory) return led < 0 ? -1 : (led >= firstPart() ? 1 : 0); // 808: el LED es el paso dentro del compás
        if (step < 0 || numSteps() != 32 || views[1].index > 0) return -1;
        return (int) ((step % 32) / 16);
    }
    // Mitad que muestran los pasos: la 808 en 1st / 2nd PART, la que elige el modo; si no, la que suena
    int shownPart (bool tr808) const
    {
        if (tr808 && mode808 <= 1) return mode808;
        return juce::jmax (0, playingPart());
    }
    // Paso del ritmo bajo la tecla i (0..15) en la parte mostrada; -1 si la tecla no tiene paso (ritmo de 12, parte corta)
    int stepFor (int i, int part) const
    {
        const auto n = numSteps(), f = firstPart();
        if (part == 0) return i < f ? i : -1;
        return f + i < n ? f + i : -1;
    }
    // Luz que recorre los pasos en la tecla i: la del motor, en la mitad que suena
    bool runningAt (int i, int part) const
    {
        if (memory) return led >= 0 && stepFor (i, part) == led;
        if (led < 0 || i != led) return false;
        const auto playing = playingPart();
        return numSteps() != 32 || playing < 0 || playing == part;
    }

    // Posiciones (de 16) que saltan los ritmos activos, como el motor (DrumMachine::skipMask, OR de los dos)
    unsigned skips() const
    {
        unsigned m = 0;
        for (const auto& v : views)
            if (v.present)
                m |= DrumMachine::skipMask (RhythmPattern { "", v.rhythm.numSteps, v.rhythm.stepsPerBeat, {} });
        return m;
    }
    // Posición del contador de 16 que suena: el LED cuenta solo las que no se saltan (DrumMachine::render)
    int counterPosition() const
    {
        if (led < 0) return -1;
        const auto m = skips();
        for (int c = 0, n = 0; c < 16; ++c)
            if ((m >> c & 1u) == 0)
            {
                if (n == led) return c;
                ++n;
            }
        return -1;
    }
    bool beatLit() const { return led >= 0 && led % juce::jmax (1, stepsPerBeat()) == 0; }

    bool listRunning() const { return patternParam (0) > 0 || patternParam (1) > 0; }
    // Lo que suena, para el botón Play/Stop del lateral. 606 y 808: su memoria o pista (panel) o la lista del lateral
    // (Pattern / + Pattern). CR-78: lo dice el motor (sus teclas de ritmo no son la lista, y su START/STOP para sin quitarlas)
    // Parado por PANIC (botón, CC 120 o el agente), el ritmo elegido no suena: Play enseña "Play" y lo reanuda (startStop).
    // El CR-78 ya lo dice su motor (is78Running)
    bool running() const
    {
        if (paiaPlays()) return true; // su PLAY no depende del ritmo parado por PANIC (que ya la detiene)
        if (koni.getDrumKit() != kitCR78 && koni.isDrumRhythmStopped()) return false;
        return selectionPlays();
    }
    bool selectionPlays() const
    {
        if (kit606Shown()) return running606() || listRunning();
        if (kit909Shown()) return running909() || listRunning();
        if (kit727Shown()) return running727() || listRunning();
        if (kit808Shown()) return running808() || listRunning();
        if (kitDmxShown()) return koni.getDmxConsole().hasSelection() || listRunning();
        if (koni.getDrumKit() == kitCR78) return koni.is78Running();
        if (koni.getDrumKit() == kitMiniPops7) return listRunning() || koni.isMpFixedArmed(); // también sus voces fijas solas
        return listRunning();
    }

    // RUN/STOP del panel del 606: solo su memoria, como el aparato. Al arrancarla se para la lista del lateral (se guarda
    // para Play/Stop): las dos fuentes no suenan a la vez (el motor daría prioridad a la memoria sin que se viera)
    void runStop606()
    {
        if (! running606() && listRunning())
            parkList();
        last606 = true;
        startStop606();
    }

    // PAiA 3750: PLAY y RESET de sus pads. Como en el 606, al arrancar su memoria se para la lista del lateral: si no, RESET
    // la dejaría sonar otra vez
    bool lastPaia = true; // lo último que sonó fue su memoria (si no, la lista del lateral)
    bool paiaPlays() const { return koni.getDrumKit() == kitPaia && (koni.getPaiaLeds() & 4) != 0; }
    void tapPaia (int pad)
    {
        koni.paiaTouch (pad, true);
        koni.paiaTouch (pad, false);
    }
    void parkListForPaia()
    {
        if (listRunning())
            parkList();
        lastPaia = true;
    }
    // Play/Stop del lateral: para lo que suene (memoria o lista); parada, arranca lo último que sonó (al principio, la memoria)
    void startStopPaia()
    {
        if (paiaPlays())
            tapPaia (PaiaSequencer::reset);
        else if (listRunning())
        {
            lastPaia = false;
            parkList();
        }
        else if (! lastPaia && (parked[0] > 0 || parked[1] > 0))
        {
            DkLook::setChoice (koni.apvts, "drumPattern", parked[0]);
            DkLook::setChoice (koni.apvts, "drumPattern2", parked[1]);
        }
        else // el procedimiento del manual: RESET y PLAY
        {
            lastPaia = true;
            tapPaia (PaiaSequencer::reset);
            tapPaia (PaiaSequencer::play);
        }
    }

    // DMX: su memoria (Engines/DmxConsole.h) y la lista del lateral no suenan a la vez: arrancar una para la otra
    bool lastDmx = true; // lo último que sonó fue su memoria
    std::array<int, 2> lastListDmx { -1, -1 }; // -1: aún sin mirar
    bool kitDmxShown() const { return koni.getDrumKit() == kitDmx; }
    void pressDmxKey (DmxSeq::Console::Key key)
    {
        koni.getDmxConsole().press (key);
        if (! koni.getDmxConsole().isPlaying())
            return;
        lastDmx = true;
        if (listRunning())
            parkList();
    }
    void updateDmx()
    {
        koni.getDmxConsole().poll();
        const std::array<int, 2> list { patternParam (0), patternParam (1) };
        if (list == lastListDmx)
            return;
        const auto isFirstLook = lastListDmx[0] < 0; // panel recién abierto: nadie ha elegido nada ahora
        lastListDmx = list;
        if (isFirstLook || ! listRunning())
            return;
        lastDmx = false;
        koni.getDmxConsole().halt();
    }
    // Play/Stop del lateral: para lo que suene; parada, arranca lo último que sonó
    void startStopDmx()
    {
        if (koni.getDmxConsole().isPlaying())
            pressDmxKey (DmxSeq::Console::Key::playStop);
        else if (listRunning())
        {
            lastDmx = false;
            parkList();
        }
        else if (! lastDmx && (parked[0] > 0 || parked[1] > 0))
        {
            DkLook::setChoice (koni.apvts, "drumPattern", parked[0]);
            DkLook::setChoice (koni.apvts, "drumPattern2", parked[1]);
        }
        else
            pressDmxKey (DmxSeq::Console::Key::playStop);
    }

    // START / STOP: parar = Pattern y + Pattern a Off (se guardan); arrancar = los guardados
    void startStop()
    {
        if (koni.getDrumKit() != kitCR78 && koni.isDrumRhythmStopped() && selectionPlays() && ! paiaPlays())
        {
            koni.resumeDrumRhythm(); // lo elegido, otra vez desde el principio
            return;
        }
        if (koni.getDrumKit() == kitPaia)
        {
            startStopPaia();
            return;
        }
        if (kitDmxShown())
        {
            startStopDmx();
            return;
        }
        if (kit606Shown()) // 606: para lo que suene (memoria o lista); parado, arranca lo último que sonó (al principio, la memoria)
        {
            if (running606())
            {
                last606 = true;
                startStop606();
            }
            else if (listRunning())
            {
                last606 = false;
                parkList();
            }
            else if (! last606 && (parked[0] > 0 || parked[1] > 0))
            {
                DkLook::setChoice (koni.apvts, "drumPattern", parked[0]);
                DkLook::setChoice (koni.apvts, "drumPattern2", parked[1]);
            }
            else
                startStop606();
            return;
        }
        if (kit909Shown()) // 909: como el 606 (memoria o lista; parado, lo último que sonó)
        {
            if (running909())
            {
                last909 = true;
                stop909();
            }
            else if (listRunning())
            {
                last909 = false;
                parkList();
            }
            else if (! last909 && (parked[0] > 0 || parked[1] > 0))
            {
                DkLook::setChoice (koni.apvts, "drumPattern", parked[0]);
                DkLook::setChoice (koni.apvts, "drumPattern2", parked[1]);
            }
            else
                start909 (false);
            return;
        }
        if (kit727Shown()) // 727: como el 909 (memoria o lista; parado, lo último que sonó)
        {
            if (running727())
            {
                last727 = true;
                stop727();
            }
            else if (listRunning())
            {
                last727 = false;
                parkList();
            }
            else if (! last727 && (parked[0] > 0 || parked[1] > 0))
            {
                DkLook::setChoice (koni.apvts, "drumPattern", parked[0]);
                DkLook::setChoice (koni.apvts, "drumPattern2", parked[1]);
            }
            else
                start727 (false);
            return;
        }
        if (koni.getDrumKit() == kitCR78) // CR-78: START/STOP del aparato (FADE OUT incluido), sin tocar las teclas
        {
            koni.cr78StartStop();
            return;
        }
        // 808: para lo que suene (memoria o pista, o la lista del lateral); parada, arranca lo último que sonó
        if (kit808Shown())
        {
            if (running808() || composeUi)
            {
                last808 = true;
                if (trackModes()) startStop808Track();                                  // PLAY (pista) y COMPOSE
                else if (param808 ("d808Track") > 0) DkLook::setChoice (koni.apvts, "d808Track", 0); // pista, en otro modo
                else { parked808 = param808 ("d808Basic"); DkLook::setChoice (koni.apvts, "d808Basic", 0); }
                return;
            }
            if (listRunning())
            {
                last808 = false;
                parkList();
                return;
            }
            if (trackModes())
            {
                startStop808Track();
                return;
            }
            if (last808 || (parked[0] == 0 && parked[1] == 0)) // el BASIC RHYTHM elegido (OM p. 11), aunque no haya sonado
            {
                DkLook::setChoice (koni.apvts, "d808Basic", parked808 > 0 ? parked808 : edit808 <= 12 ? edit808 : 1);
                parked808 = 0;
                return;
            }
        }
        // Mini Pops 7: Stop calla también QUIJADA, GUIRO y TAMBOURINE (holdMpFixed, después de quitar el ritmo); Play los suelta
        const auto miniPops = koni.getDrumKit() == kitMiniPops7;
        if (running())
        {
            if (listRunning())
                parkList();
            if (miniPops)
                koni.holdMpFixed (true);
        }
        else
        {
            if (miniPops)
                koni.holdMpFixed (false);
            if (parked[0] > 0 || parked[1] > 0)
            {
                DkLook::setChoice (koni.apvts, "drumPattern", parked[0]);
                DkLook::setChoice (koni.apvts, "drumPattern2", parked[1]);
            }
        }
    }

    void parkList()
    {
        parked = { patternParam (0), patternParam (1) };
        DkLook::setChoice (koni.apvts, "drumPattern", 0);
        DkLook::setChoice (koni.apvts, "drumPattern2", 0);
    }

    // Tecla de ritmo del CR-78 o de la 808 (PLAY): Pattern; con second, + Pattern (el mismo otra vez lo quita)
    void pickPattern (int index, bool second)
    {
        if (index <= 0) return;
        if (second)
            DkLook::setChoice (koni.apvts, "drumPattern2", patternParam (1) == index ? 0 : index);
        else
            DkLook::setChoice (koni.apvts, "drumPattern", index);
    }
    void cancel()
    {
        DkLook::setChoice (koni.apvts, "drumPattern", 0);
        DkLook::setChoice (koni.apvts, "drumPattern2", 0);
    }

    // Teclas de enclavamiento del Mini Pops: la primera tecla es Pattern, la segunda + Pattern (o sustituye a la segunda);
    // pulsar una tecla enclavada la suelta (si era Pattern, + Pattern pasa a Pattern)
    void latchPattern (int index)
    {
        if (index <= 0) return;
        const auto a = patternParam (0), b = patternParam (1);
        if (index == a)
        {
            DkLook::setChoice (koni.apvts, "drumPattern", b);
            DkLook::setChoice (koni.apvts, "drumPattern2", 0);
        }
        else if (index == b)
            DkLook::setChoice (koni.apvts, "drumPattern2", 0);
        else if (a == 0)
            DkLook::setChoice (koni.apvts, "drumPattern", index);
        else
            DkLook::setChoice (koni.apvts, "drumPattern2", index);
    }

    // TAP: toca el instrumento elegido por el canal 10 a nivel normal (velocidad 89 < 100: sin acento), como una tecla
    bool kit808Shown() const { return koni.getDrumKit() == kit808; }
    std::array<std::atomic<float>*, 5> switches808() const
    {
        std::array<std::atomic<float>*, 5> sel {};
        size_t i = 0;
        for (const auto* id : { "d808LtSel", "d808MtSel", "d808HtSel", "d808RsSel", "d808CpSel" })
            sel[i++] = koni.apvts.getRawParameterValue (id);
        return sel;
    }

    // Nota del instrumento elegido; -1 si es el acento, que solo no suena. TR-808: la del sonido que elige el
    // conmutador de la pista (tom o conga, RS o claves, palmada o maracas)
    int tapNote() const
    {
        if (accentLane)
            return -1;
        return UserRhythms::gmNote (kit808Shown() ? tapSlot808 (lane, Tr808Switches::from (switches808())) : lane);
    }

    // Una nota suelta a nivel normal (velocidad 89: el motor acentúa desde 100)
    static LearnButtons::Sound normalNote (int note)
    {
        if (note < 0)
            return {};
        return { LearnButtons::Sound::Kind::note, note, 89 };
    }

    // TAP de la 808: toca el instrumento, salvo si pide un fill-in o lo escribe en el paso que suena
    LearnButtons::Sound tapSound808() const
    {
        const auto isWriting = mode808 <= 1 && running808() && memoryShown();
        if (isWriting || tapIsFill808())
            return {};
        return normalNote (tapNote());
    }

    void tap (bool on)
    {
        const auto note = tapNote();
        if (note < 0) return;
        if (on) koni.keyboardState.noteOn (10, note, 0.7f);
        else koni.keyboardState.noteOff (10, note, 0.0f);
    }

    //==========================================================================
    // TR-909 (User/Drum Machine/TR-909/HARDWARE.md §3; Lemus docs/sequencer.md §3). Memoria UserRhythms::Target::tr909 (96
    // patrones) y Tr909Tracks (8 pistas); suena con d909Pattern (PATTERN PLAY) o d909Track (TRACK PLAY). Lo demás es estado
    // de la interfaz, como en el aparato: modo, banco, grupo, patrón y pista elegidos, SHIFT. Con el ratón no se pueden
    // mantener dos teclas: SHIFT queda encendida hasta la tecla siguiente (o Mayúsculas + clic), y dos teclas de patrón a la
    // vez (bloque, OM p. 14) son clic en la primera y Ctrl + clic en la última
    // 0 PATTERN PLAY, 1 TRACK PLAY, 2 PATTERN WRITE, 3 TRACK WRITE (SHIFT + TRACK, OM p. 15). Al encender, TRACK PLAY con
    // la pista 1: las teclas tocan sus instrumentos (Manual Play) y START toca la demostración (OM p. 7)
    int mode909 = 1;
    bool tap909 = false;           // PATTERN WRITE MODE: TAP (SHIFT + BACK) o STEP (SHIFT + TEMPO; LED de TEMPO, Lemus §2)
    bool guide909 = false;         // TAP WRITE: guía de Rim Shot en cada negra (CYCLE/GUIDE, OM p. 14)
    int cursor909 = 1;             // TRACK WRITE: compás que se escribe (1 ... largo + 1: el de después del último)
    int op909 = 0;                 // TRACK WRITE con SHIFT: COPY / INS / DEL (teclas 11 / 12 / 13; 0 ninguna) esperando ENTER
    int copyFrom909 = 0;           // COPY de compases: primer compás ya entrado (0: aún no)
    bool showAvail909 = false;     // AVAILABLE MEAS: el visor muestra los compases libres del banco (OM p. 17)
    juce::uint32 fullUntil909 = 0; // memoria llena: el visor muestra 0 tras ENTER (OM p. 17; con un clic, 1 s [E])
    int bank909 = 0, group909 = 0; // banco (0 I, 1 II) y grupo de patrones (0-2) elegidos
    int sel909 = 1;                // patrón elegido (1-96)
    int track909 = 1;              // pista elegida (1-8: I-1 ... II-4)
    bool shift909 = false;
    bool showTempo909 = false;     // TEMPO pulsada: el visor muestra el tempo en TRACK PLAY
    bool memory909 = false;        // views[0] es un patrón de la memoria del 909
    int edit909 = 0;               // patrón cargado en views[0] (1-96)
    int lastPattern909 = -1, lastTrack909 = -1; // parámetros vistos: si cambian fuera (automatización, preset), la elección los sigue
    int stopped909 = 0;            // STOP/CONT: lo que sonaba al parar (1 patrón, 2 pista; 0 nada: CONT arranca de nuevo)
    bool last909 = true;           // lo último que sonó fue su memoria (si no, la lista del lateral)
    std::array<int, 2> lastList909 { 0, 0 };
    UserRhythms::Tr909Tracks::Data tracksView909 {}; // copia de las pistas (se relee cada 0,5 s)
    bool tracksLoaded909 = false;

    bool kit909Shown() const { return koni.getDrumKit() == kit909; }
    // Suena la memoria: un patrón, o una pista que no ha llegado a su final
    bool running909() const { return param808 ("d909Pattern") > 0 || (param808 ("d909Track") > 0 && ! koni.get909Ended()); }
    static juce::String patternName909 (int n)
    {
        if (n < 1) return "-";
        return juce::String (n <= 48 ? "I " : "II ") + juce::String ((n - 1) % 48 / 16 + 1) + "-" + juce::String ((n - 1) % 16 + 1);
    }
    int trackLength909() const { return tracksView909.length[(size_t) (track909 - 1)]; }
    // Patrón (1-96) del compás bar (1-...) de la pista elegida; 0 si no hay
    int trackBar909 (int bar) const
    {
        if (bar < 1 || bar > trackLength909()) return 0;
        return UserRhythms::Tr909Tracks::slotOf (track909 - 1, tracksView909.bars[(size_t) (track909 - 1)][(size_t) (bar - 1)]) + 1;
    }
    // Patrón que se ve en las teclas y en la escala: el que suena o el elegido (TRACK PLAY parado: el del primer compás)
    int shown909() const
    {
        if (const auto playing = koni.get909Playing(); playing > 0 && running909()) return playing;
        if (mode909 == 1)
            if (const auto n = trackBar909 (1); n > 0) return n;
        return sel909;
    }
    // Visor MEAS/TEMPO: en TRACK PLAY, el compás (el que suena; parado, 1, o 0 si la pista está vacía: OM p. 18); en TRACK
    // WRITE, el compás que se escribe (0 un momento tras ENTER con la memoria llena) o, con AVAILABLE MEAS, los compases
    // libres del banco; si no, o con TEMPO, el tempo
    int display909() const
    {
        const auto tempo = juce::roundToInt (koni.apvts.getRawParameterValue ("drumTempo")->load());
        if (showTempo909 || (mode909 != 1 && mode909 != 3)) return tempo;
        if (mode909 == 3)
        {
            if (showAvail909) return UserRhythms::Tr909Tracks::bankMeasures - tracksView909.used ((track909 - 1) / 4);
            if (juce::Time::getMillisecondCounter() < fullUntil909) return 0;
            if (shift909 && recall909 > 0) return recall909;
            return cursor909;
        }
        if (const auto bar = koni.get909Bar(); bar >= 0 && running909()) return bar + 1;
        if (shift909 && recall909 > 0) return recall909; // número de compás que se escribe
        if (recallBar909 > 0) return recallBar909;       // compás recuperado: STOP/CONT toca desde él
        return tracksView909.length[(size_t) (track909 - 1)] > 0 ? 1 : 0;
    }

    void start909 (bool cont, int fromBar = 0)
    {
        if (listRunning())
            parkList();
        last909 = true;
        if (cont)
            koni.drum909Continue();
        if (mode909 == 1)
        {
            koni.set909TrackStart (fromBar > 0 ? fromBar - 1 : 0);
            DkLook::setChoice (koni.apvts, "d909Pattern", 0);
            if (param808 ("d909Track") == track909) // la pista ya acabó: el parámetro no cambia, el motor la rearranca
                koni.drum909Restart();
            DkLook::setChoice (koni.apvts, "d909Track", track909);
        }
        else
        {
            // PATTERN WRITE: solo el patrón que se escribe, sin su cadena. TRACK WRITE: el patrón elegido para el compás (con su
            // cadena o el bloque de dos teclas), que suena mientras se escribe (OM p. 16, A(4))
            koni.set909Block (mode909 == 2 ? sel909 : mode909 == 3 && chainEnd909 > sel909 ? chainEnd909 : 0);
            DkLook::setChoice (koni.apvts, "d909Track", 0);
            DkLook::setChoice (koni.apvts, "d909Pattern", sel909);
        }
        stopped909 = 0;
    }
    void stop909()
    {
        stopped909 = param808 ("d909Track") > 0 ? 2 : param808 ("d909Pattern") > 0 ? 1 : 0;
        DkLook::setChoice (koni.apvts, "d909Pattern", 0);
        DkLook::setChoice (koni.apvts, "d909Track", 0);
    }
    // START: desde el principio (en marcha, nada). STOP/CONT: para; parado, sigue donde se paró (OM p. 14, 18)
    void startKey909()
    {
        if (! running909())
            start909 (false);
    }
    void stopCont909()
    {
        if (running909())
            stop909();
        else if (mode909 == 1 && recallBar909 > 0) // compás recuperado con SHIFT + número + ENTER (OM p. 18)
            start909 (false, recallBar909);
        else
            start909 (stopped909 == (mode909 == 1 ? 2 : 1));
    }
    // PATTERN PLAY grupo g (0-2); con SHIFT, PATTERN WRITE de ese grupo (OM p. 9: su LED parpadea) / TRACK PLAY n (1-4).
    // Pasar de patrones a pistas, o entre tocar y escribir, para lo que suene. Durante COPY, el grupo del patrón de origen
    void group909Key (int g, bool shift = false)
    {
        g = juce::jlimit (0, 2, g);
        if (copy909)
        {
            copyGroup909 = g;
            copyKey909 = -1;
            shift909 = false;
            ++version;
            return;
        }
        // TRACK WRITE: el grupo de los patrones que se escriben en la pista (sigue en TRACK WRITE, OM p. 15 (6))
        if (mode909 == 3 && ! (shift || shift909))
        {
            group909 = g;
            ++version;
            return;
        }
        const auto mode = shift || shift909 ? 2 : 0;
        if (mode909 != mode && running909()) stop909();
        if (mode != 2) setTap909 (false);
        mode909 = mode;
        chainEnd909 = 0;
        group909 = g;
        shift909 = false;
        hold909 = 0;
        op909 = 0;
        if (mode == 0) koni.set909Block (0);
        ++version;
    }
    // TRACK n: TRACK PLAY de esa pista; con SHIFT, TRACK WRITE (OM p. 15 (3)), con el cursor en el compás 1
    void track909Key (int n, bool shift = false)
    {
        const auto mode = shift || shift909 ? 3 : 1;
        if (running909() && (mode == 3 || mode909 != 1)) stop909(); // TRACK PLAY en marcha: la pista nueva suena (más abajo)
        setTap909 (false);
        mode909 = mode;
        hold909 = 0;
        copy909 = false;
        op909 = copyFrom909 = 0;
        showAvail909 = false;
        track909 = bank909 * 4 + juce::jlimit (1, 4, n);
        stopped909 = 0;
        recallBar909 = 0;
        if (mode == 3)
        {
            shift909 = false;
            recall909 = 0;
            chainEnd909 = 0;
            setCursor909 (1);
            ++version;
            return;
        }
        if (showTempo909) // TEMPO + TRACK n: la pista con su tempo guardado (OM p. 32); el mando TEMPO lo cambia después
        {
            showTempo909 = false;
            if (const auto bpm = tracksView909.tempo[(size_t) (track909 - 1)]; bpm > 0)
                if (auto* p = koni.apvts.getParameter ("drumTempo"))
                    p->setValueNotifyingHost (p->convertTo0to1 ((float) bpm));
        }
        if (param808 ("d909Track") > 0) // sonando: la pista nueva desde su primer compás
            DkLook::setChoice (koni.apvts, "d909Track", track909);
        shift909 = false;
    }
    // SHIFT + FWD (BANK I) / AVAILABLE MEAS (BANK II). Lo elegido pasa al banco nuevo; lo que suena sigue hasta la tecla
    // siguiente. Sin SHIFT, en TRACK WRITE: FWD, el compás siguiente (hasta el de después del último, OM p. 16); AVAILABLE
    // MEAS, los compases libres del banco en el visor (en el aparato, mientras se mantiene; con el ratón, hasta otro clic)
    void bank909Key (int b, bool shift)
    {
        if (mode909 == 3 && ! (shift || shift909) && ! copy909)
        {
            if (b == 0) setCursor909 (cursor909 + 1);
            else showAvail909 = ! showAvail909;
            ++version;
            return;
        }
        if (copy909) // COPY: banco del patrón de origen (sin SHIFT, OM p. 27)
        {
            copyBank909 = juce::jlimit (0, 1, b);
            copyKey909 = -1;
            shift909 = false;
            ++version;
            return;
        }
        if (! (shift || shift909)) return;
        bank909 = juce::jlimit (0, 1, b);
        sel909 = bank909 * 48 + (sel909 - 1) % 48 + 1;
        track909 = bank909 * 4 + (track909 - 1) % 4 + 1;
        shift909 = false;
        if (mode909 == 3) setCursor909 (1); // TRACK WRITE: la pista del banco nuevo, desde su compás 1
    }
    // CYCLE/GUIDE: CYCLE en TRACK PLAY; GUIDE en TAP WRITE (la guía de Rim Shot sí / no, OM p. 14 (6)). SHIFT: LAST MEAS,
    // el último compás de la pista como número (con ENTER, el cursor va a él; con DEL, borra hasta el final; OM p. 15, 29)
    void cycle909Key (bool shift = false)
    {
        if (shift || shift909)
        {
            if (mode909 == 3)
            {
                shift909 = true; // SHIFT sigue armada hasta ENTER
                recall909 = juce::jmax (1, trackLength909());
                ++version;
            }
            return;
        }
        if (mode909 == 2 && tap909)
        {
            guide909 = ! guide909;
            koni.set909Guide (guide909);
            ++version;
            return;
        }
        if (mode909 == 1) koni.set909Cycle (! koni.get909Cycle());
    }
    // TEMPO: el tempo en el visor (TRACK PLAY / WRITE). SHIFT: PATTERN WRITE MODE STEP (en PATTERN WRITE parado)
    void tempo909Key (bool shift)
    {
        if (shift || shift909)
        {
            shift909 = false;
            if (mode909 == 2 && ! running909()) setTap909 (false);
            ++version;
            return;
        }
        showTempo909 = ! showTempo909;
        ++version;
    }
    // BACK: en TRACK WRITE, el compás anterior (OM p. 16). SHIFT: PATTERN WRITE MODE TAP (en PATTERN WRITE parado; OM p. 14 (3))
    void back909Key (bool shift)
    {
        if (shift || shift909)
        {
            shift909 = false;
            if (mode909 == 2 && ! running909()) setTap909 (true);
            ++version;
            return;
        }
        if (mode909 == 3) setCursor909 (cursor909 - 1);
        ++version;
    }
    void setTap909 (bool on)
    {
        tap909 = on;
        if (! on && guide909)
        {
            guide909 = false;
            koni.set909Guide (false);
        }
    }
    // Cursor de TRACK WRITE (1 ... largo + 1); el patrón de ese compás queda elegido y, en marcha, suena al acabar el compás
    // (en el aparato, "the indicator of the Rhythm currently selected will light up", OM p. 16, B.1)
    void setCursor909 (int bar)
    {
        cursor909 = juce::jlimit (1, trackLength909() + 1, bar);
        chainEnd909 = 0;
        if (const auto n = trackBar909 (cursor909); n > 0)
        {
            sel909 = n;
            group909 = (n - 1) % 48 / 16;
            if (running909())
            {
                koni.set909Block (0);
                DkLook::setChoice (koni.apvts, "d909Pattern", n);
            }
        }
    }

    // LED de las teclas de paso: 2 vivo, 1 tenue, 0 apagado; -1 = las teclas muestran los pasos del instrumento elegido
    // (INSTRUMENT SELECT, o PATTERN WRITE en marcha). PATTERN PLAY y PATTERN WRITE parado: el patrón elegido (vivo) y el que
    // suena (tenue). LAST STEP: la tecla del último paso; SHUFFLE/FLAM: las de sus dos valores (OM p. 26); COPY: el origen
    int keyLed909 (int i) const
    {
        if (select909) return -1;
        if (hold909 == 1) return i + 1 == numSteps() ? 2 : 0;
        if (hold909 == 2) return i == shuffle909() || i == flam909Value() + 8 ? 2 : 0;
        if (copy909) return i == copyKey909 ? 2 : 0;
        if (mode909 == 1) // TRACK PLAY: la tecla tocada a mano (Manual Play); en marcha, la del patrón que suena (vivo)
        {
            if (juce::Time::getMillisecondCounter() < manualUntil909
                && (i == manualKey909 || (manualOpen909 && (i == 12 || i == 13))))
                return 2;
            const auto playing = koni.get909Playing();
            return running909() && playing > 0 && (playing - 1) % 16 == i ? 2 : 0;
        }
        if (writing909()) return -1;
        if (mode909 == 3 && shift909 && op909 != 0) return i == op909 - 1 ? 2 : 0; // COPY / INS / DEL esperando ENTER
        const auto n = bank909 * 48 + group909 * 16 + i + 1;
        if (n == sel909 || (mode909 >= 2 && n == chainEnd909)) return 2; // con CHAIN o bloque, los dos extremos (las teclas mantenidas)
        return running909() && n == koni.get909Playing() ? 1 : 0;
    }

    void loadMemory909 (int n)
    {
        memory909 = true;
        edit909 = n;
        auto& v = views[0];
        v = View();
        v.index = 3000 + n; // positivo: hay patrón elegido (no es un índice de la lista)
        v.user = true;
        v.slot = n - 1;
        views[1] = View();
        views[1].index = 0;
        ++version;
        const auto file = UserRhythms::slotFile (UserRhythms::Target::tr909, n - 1);
        v.fileTime = file.getLastModificationTime();
        UserRhythms::Sections secs;
        juce::String error;
        if (file.existsAsFile() && UserRhythms::readSections (file, secs, error) && secs.has[(size_t) UserRhythms::secA])
        {
            v.rhythm = secs.sec[(size_t) UserRhythms::secA];
            v.present = UserRhythms::restrict (v.rhythm, UserRhythms::spec (UserRhythms::Target::tr909), error);
        }
        v.rhythm.name = "TR-909 " + patternName909 (n);
    }

    void update909 (bool poll)
    {
        // Pattern / + Pattern elegidos en el lateral con la memoria sonando: se para la memoria y suena lo elegido
        if (const std::array<int, 2> list { patternParam (0), patternParam (1) }; list != lastList909)
        {
            if ((list[0] > 0 || list[1] > 0) && running909())
                stop909();
            if (list[0] > 0 || list[1] > 0)
                last909 = false;
            lastList909 = list;
        }
        // Parámetros cambiados fuera (automatización, preset, lateral): la elección los sigue
        if (const auto p = param808 ("d909Pattern"); p != lastPattern909)
        {
            if (p > 0)
            {
                sel909 = p;
                bank909 = (p - 1) / 48;
                group909 = (p - 1) % 48 / 16;
                if (mode909 == 1) mode909 = 0; // PATTERN WRITE sigue en escritura (su START pone este parámetro)
            }
            lastPattern909 = p;
        }
        if (const auto t = param808 ("d909Track"); t != lastTrack909)
        {
            if (t > 0)
            {
                track909 = t;
                bank909 = (t - 1) / 4;
                mode909 = 1;
            }
            lastTrack909 = t;
        }
        if (poll || ! tracksLoaded909)
        {
            tracksView909 = UserRhythms::Tr909Tracks::read();
            tracksLoaded909 = true;
        }
        const auto shown = juce::jlimit (1, 96, shown909());
        const auto file = UserRhythms::slotFile (UserRhythms::Target::tr909, shown - 1);
        if (! memory909 || shown != edit909 || (poll && file.getLastModificationTime() != views[0].fileTime))
            loadMemory909 (shown);
        led = koni.getDrumLed();
        step = koni.getRhythmStep (UserRhythms::Target::drums);
    }

    // TR-909: INSTRUMENT SELECT pulsada; la siguiente tecla de paso elige el instrumento (ENTER: TOTAL ACCENT; OM p. 10, 25).
    // Las dos teclas a la vez de BD, SD o un tom (flam, OM p. 26) o del charles (13 + 14: abierto) son Mayúsculas + clic con
    // el ratón. PATTERN PLAY y PATTERN WRITE parado: una tecla elige el patrón de su grupo (en marcha entra al acabar el
    // compás; OM p. 14); Ctrl + clic, el final del bloque (solo en PATTERN PLAY). PATTERN WRITE en marcha: la tecla escribe
    // el instrumento en su paso (writeStep909). Tras LAST STEP, SHUFFLE/FLAM o CLEAR, la tecla es su valor; con SHIFT, la
    // tecla 11 es COPY
    bool select909 = false;
    bool flam909 = false;  // escritura de flam del instrumento elegido (BD, SD, toms)
    int hold909 = 0;       // botón de función a la espera de su tecla (en el aparato se mantiene pulsado): 1 LAST STEP,
                           // 2 SHUFFLE/FLAM, 3 CLEAR
    bool copy909 = false;  // COPY: se elige el origen (banco, grupo, tecla) y ENTER copia sobre el elegido (OM p. 27)
    int copyBank909 = 0, copyGroup909 = 0, copyKey909 = -1, copyDest909 = 1;

    // PATTERN WRITE en marcha (step write, OM p. 9): las teclas escriben
    bool writing909() const { return mode909 == 2 && param808 ("d909Pattern") > 0; }
    int shuffle909() const { return views[0].present ? views[0].rhythm.shuffle : 0; }
    int flam909Value() const { return views[0].present ? views[0].rhythm.flam : 4; }

    void key909 (int i, bool shift, bool blockEnd = false)
    {
        i = juce::jlimit (0, 15, i);
        using S = DrumSlot;
        if (select909) // INSTRUMENT SELECT + tecla (serigrafía de los recuadros bajo las teclas)
        {
            static constexpr S lanes[16] { S::BD, S::BD, S::SD, S::SD, S::LT, S::LT, S::MT, S::MT, S::HT, S::HT,
                                           S::RS, S::CP, S::CH, S::CH, S::CY, S::RD };
            lane = lanes[(size_t) i];
            flam909 = shift && i < 10;          // las dos teclas de BD / SD / toms: flam
            if (shift && (i == 12 || i == 13))  // 13 + 14: charles abierto
                lane = S::OH;
            accentLane = false;
            select909 = false;
            ++version;
            return;
        }
        const auto group = bank909 * 48 + group909 * 16; // patrón 1-96 de la tecla: group + i + 1
        if (hold909 != 0)
        {
            const auto what = hold909;
            hold909 = 0;
            shift909 = false;
            if (what == 1) setLastStep909 (i + 1);
            else if (what == 2) setShuffleFlam909 (i);
            else if (writing909() && tap909) eraseTap909 (i, shift); // TAP WRITE en marcha: borra ese instrumento (OM p. 14 (7))
            else clearPattern909 (group + i + 1);
            ++version;
            return;
        }
        if (copy909)
        {
            copyKey909 = i;
            shift909 = false;
            ++version;
            return;
        }
        // TRACK PLAY / WRITE con SHIFT (la tecla del panel): número de compás con las leyendas 1-9, 0 de las teclas 1-10; ENTER
        // lo recupera (TRACK PLAY: STOP/CONT toca desde él, OM p. 18; TRACK WRITE: el cursor va a él, OM p. 16). SHIFT sigue
        // encendida mientras se escribe
        if ((mode909 == 1 || mode909 == 3) && shift909 && i < 10)
        {
            recall909 = juce::jmin (999, recall909 * 10 + (i + 1) % 10);
            ++version;
            return;
        }
        // TRACK WRITE con SHIFT: 11 COPY, 12 INS, 13 DEL (OM p. 28-31), esperando el número y ENTER; 14-16, cinta (sin uso)
        if (mode909 == 3 && (shift || shift909))
        {
            if (i >= 10 && i <= 12)
            {
                shift909 = true;
                op909 = i + 1;
                recall909 = copyFrom909 = 0;
            }
            else if (i >= 13)
            {
                shift909 = false;
                op909 = 0;
                if (notify) notify (i == 13 ? "SAVE" : i == 14 ? "VERIFY" : "LOAD", "The tape interface has no use in software: "
                                    "the memory is saved in its files (rhythms/TR-909).");
            }
            else
                shift909 = true; // Mayúsculas + clic en 1-10: SHIFT queda armada y la cifra cuenta
            if (i < 10) recall909 = juce::jmin (999, recall909 * 10 + (i + 1) % 10);
            ++version;
            return;
        }
        if (shift || shift909)
        {
            shift909 = false;
            if (mode909 == 2 && i == 10) // SHIFT + COPY: el elegido recibe; el origen, con BANK, PATTERN, la tecla y ENTER
            {
                copy909 = true;
                copyBank909 = bank909;
                copyGroup909 = group909;
                copyKey909 = -1;
                copyDest909 = sel909;
                ++version;
                return;
            }
            if (mode909 == 2) { ++version; return; } // el resto de leyendas de SHIFT, en las pistas (fase 4d)
        }
        if (mode909 == 1) // TRACK PLAY, parado o en marcha: Manual Play (OM p. 7)
        {
            manualPlay909 (i, shift);
            return;
        }
        if (writing909())
        {
            if (tap909) tapWrite909 (i, shift);
            else writeStep909 (i);
            return;
        }
        const auto n = group + i + 1;
        if (mode909 == 3) // TRACK WRITE: el patrón del compás; Ctrl + clic en una tecla posterior del grupo, un bloque (OM p. 30)
        {
            if (blockEnd && n > sel909 && (n - 1) / 16 == (sel909 - 1) / 16)
                chainEnd909 = n;
            else
            {
                sel909 = n;
                chainEnd909 = 0;
            }
            if (running909()) // suena lo elegido desde el compás siguiente (OM p. 16, A(4))
            {
                koni.set909Block (chainEnd909 > sel909 ? chainEnd909 : 0);
                DkLook::setChoice (koni.apvts, "d909Pattern", sel909);
            }
            ++version;
            return;
        }
        if (mode909 == 2) // PATTERN WRITE parado: elige el patrón que se escribirá; Ctrl + clic, el final de una cadena (CHAIN)
        {
            if (blockEnd && n > sel909 && (n - 1) / 16 == (sel909 - 1) / 16)
                chainEnd909 = n;
            else
            {
                sel909 = n;
                chainEnd909 = 0;
            }
            ++version;
            return;
        }
        if (blockEnd && n > sel909 && (n - 1) / 16 == (sel909 - 1) / 16)
        {
            koni.set909Block (n);
            ++version;
            return;
        }
        koni.set909Block (0);
        sel909 = n;
        if (param808 ("d909Pattern") > 0)
            DkLook::setChoice (koni.apvts, "d909Pattern", n);
        ++version;
    }
    // Manual Play (OM p. 7, "Sound Check"): la tecla toca su instrumento. 1-10, por pares, BD, SD, LT, MT y HT; la impar con
    // acento y la par sin él (en los toms, 5, 7 y 9 con acento y 6, 8 y 10 sin él). 11 RS, 12 HC, 13 / 14 charles cerrado con
    // / sin acento; las dos a la vez (Mayúsculas + clic en la 13 o la 14), charles abierto a volumen normal. 15 crash, 16
    // ride. Va por el teclado en pantalla, canal 10, con las notas del mapa MIDI del 909 (DrumMachine.h kitKeyLane):
    // velocidad 127 = acento, 89 = normal (el motor acentúa desde 100)
    static LearnButtons::Sound manualNote909 (int i, bool both)
    {
        static constexpr int notes[16] { 36, 36, 38, 38, 41, 41, 45, 45, 48, 48, 37, 39, 42, 42, 49, 51 };
        static constexpr bool accent[16] { true, false, true, false, true, false, true, false, true, false,
                                           false, false, true, false, false, false };
        constexpr int openHat = 46;
        if (both && (i == 12 || i == 13))
            return normalNote (openHat);
        auto sound = normalNote (notes[i]);
        if (accent[i])
            sound.velocity = 127;
        return sound;
    }

    // Lo que tocaría la tecla i ahora mismo; vacío si haría otra cosa (key909)
    LearnButtons::Sound soundOfKey909 (int i) const
    {
        const auto isManualPlay = mode909 == 1 && ! select909 && hold909 == 0 && ! copy909 && ! shift909;
        return isManualPlay ? manualNote909 (i, false) : LearnButtons::Sound {};
    }

    void manualPlay909 (int i, bool both)
    {
        i = juce::jlimit (0, 15, i);
        playOnce (manualNote909 (i, both));
        lightManualKey909 (i, both && (i == 12 || i == 13));
    }

    // Voces de un golpe: la nota no se mantiene
    void playOnce (const LearnButtons::Sound& sound)
    {
        koni.playFromKeyboard (sound, true);
        koni.playFromKeyboard (sound, false);
    }

    void lightManualKey909 (int i, bool open)
    {
        // El LED de la tecla se enciende al pulsarla (en el aparato, mientras se mantiene; con un clic, 150 ms [E])
        manualKey909 = i;
        manualOpen909 = open;
        manualUntil909 = juce::Time::getMillisecondCounter() + 150;
    }
    int manualKey909 = -1;
    bool manualOpen909 = false;
    juce::uint32 manualUntil909 = 0;

    void enter909()
    {
        if (writing909() && tap909) // TAP WRITE: TOTAL ACCENT no se escribe así ("cannot be written in Tap Write mode", OM p. 25)
        {
            select909 = false;
            return;
        }
        if (mode909 == 3)
        {
            enterTrack909();
            ++version;
            return;
        }
        if (select909) // INSTRUMENT SELECT + ENTER: TOTAL ACCENT
        {
            accentLane = true;
            flam909 = false;
            select909 = false;
            ++version;
            return;
        }
        if (copy909 && copyKey909 >= 0) // COPY: el origen elegido sobre el patrón elegido
        {
            copy909 = false;
            copyPattern909 (copyBank909 * 48 + copyGroup909 * 16 + copyKey909 + 1, copyDest909);
            ++version;
            return;
        }
        if (mode909 == 1 && showTempo909) // TEMPO + ENTER: el tempo se guarda en la pista elegida (OM p. 32)
        {
            auto d = UserRhythms::Tr909Tracks::read();
            d.tempo[(size_t) (track909 - 1)] = juce::jlimit (1, 300, juce::roundToInt (koni.apvts.getRawParameterValue ("drumTempo")->load()));
            if (! UserRhythms::Tr909Tracks::write (d) && notify)
                notify ("Could not save", "Could not write " + UserRhythms::Tr909Tracks::file().getFullPathName() + ".");
            koni.updateUserRhythms (UserRhythms::Target::tr909, true);
            tracksView909 = d;
            showTempo909 = false;
            ++version;
            return;
        }
        if (mode909 == 1 && shift909) // SHIFT + número + ENTER: recupera ese compás de la pista (OM p. 18)
        {
            const auto length = tracksView909.length[(size_t) (track909 - 1)];
            recallBar909 = length > 0 && recall909 > 0 ? juce::jlimit (1, length, recall909) : 0;
            recall909 = 0;
            shift909 = false;
            ++version;
            return;
        }
        if (mode909 == 2 && ! running909()) // CHAIN: los extremos elegidos + ENTER encadenan; una tecla + ENTER la saca (OM p. 28)
        {
            if (chainEnd909 > sel909) chain909 (sel909, chainEnd909);
            else releaseChain909 (sel909);
            chainEnd909 = 0;
            ++version;
            return;
        }
        // Si no, CARTRIDGE: sin cartucho M-64C en software
    }
    // CHAIN (OM p. 28; Lemus sequencer.md §3): en PATTERN WRITE, las teclas de los dos extremos (clic y Ctrl + clic) y ENTER
    // encadenan los patrones contiguos entre ellos; una tecla sola y ENTER saca ese patrón de su cadena (los de después
    // siguen encadenados entre sí). El enlace se guarda en el patrón: "chained" = sigue con el siguiente
    void chain909 (int first, int last)
    {
        for (int n = first; n <= last; ++n)
            setChained909 (n, n < last);
        if (first > 1 && (first - 1) / 16 == (first - 1 - 1) / 16) setChained909 (first - 1, false); // la cadena empieza aquí
    }
    void releaseChain909 (int n)
    {
        setChained909 (n, false);
        if (n > 1 && (n - 1) / 16 == (n - 2) / 16) setChained909 (n - 1, false);
    }
    void setChained909 (int n, bool on)
    {
        const auto file = UserRhythms::slotFile (UserRhythms::Target::tr909, n - 1);
        UserRhythms::Sections secs;
        juce::String error;
        auto& r = secs.sec[(size_t) UserRhythms::secA];
        if (! file.existsAsFile() || ! UserRhythms::readSections (file, secs, error) || ! secs.has[(size_t) UserRhythms::secA])
        {
            if (! on) return;    // vacío y sin cadena: nada que escribir
            secs = {};           // patrón vacío (como tras CLEAR) que forma parte de la cadena
            r.clear (16, 4);
            secs.has[(size_t) UserRhythms::secA] = true;
        }
        if (r.chained == on) return;
        r.chained = on;
        if (! UserRhythms::writeSections (secs, "TR-909 " + patternName909 (n), file) && notify)
            notify ("Could not save", "Could not write " + file.getFullPathName() + ".");
        koni.updateUserRhythms (UserRhythms::Target::tr909, true);
        if (edit909 == n) loadMemory909 (n);
    }
    int chainEnd909 = 0;   // PATTERN WRITE: último patrón de la cadena elegida con Ctrl + clic (0: ninguno)

    int recall909 = 0;     // número de compás que se escribe con SHIFT (TRACK PLAY)
    int recallBar909 = 0;  // compás recuperado (1-...; 0 ninguno): STOP/CONT toca la pista desde él

    //--------------------------------------------------------------------------
    // TRACK WRITE (OM p. 15-17, 28-31; Lemus sequencer.md §4). La pista elegida en tracksView909; cada compás guarda un
    // patrón de su banco (1-48). Los 896 compases del banco se reparten entre sus cuatro pistas

    // ENTER en TRACK WRITE: con TEMPO, guarda el tempo (OM p. 32); con SHIFT, termina un número o una operación; si no,
    // escribe el patrón elegido en el compás del cursor y pasa al siguiente (OM p. 15 (7), 16 A(5))
    void enterTrack909()
    {
        if (showTempo909)
        {
            auto d = UserRhythms::Tr909Tracks::read();
            d.tempo[(size_t) (track909 - 1)] = juce::jlimit (1, 300, juce::roundToInt (koni.apvts.getRawParameterValue ("drumTempo")->load()));
            saveTracks909 (d);
            showTempo909 = false;
            return;
        }
        if (shift909)
        {
            enterShift909();
            return;
        }
        writeBar909();
    }

    // Patrones (1-96) que entran con ENTER o INS: el bloque de dos teclas (Ctrl + clic, OM p. 30: "a series of the adjoining
    // Rhythm Patterns"); un patrón de una cadena, la cadena entera desde su primero ("Chain used ... in Track Program mode just
    // by selecting the Rhythm Pattern included", OM p. 28); si no, el patrón elegido
    std::vector<int> entry909() const
    {
        auto first = sel909, last = chainEnd909 > sel909 ? chainEnd909 : sel909;
        if (chainEnd909 <= sel909)
        {
            const auto groupStart = (sel909 - 1) / 16 * 16 + 1, groupEnd = groupStart + 15;
            while (first > groupStart && isChained909 (first - 1)) --first;
            while (last < groupEnd && isChained909 (last)) ++last;
        }
        std::vector<int> v;
        for (int n = first; n <= last; ++n) v.push_back (n);
        return v;
    }
    bool isChained909 (int n) const
    {
        const auto file = UserRhythms::slotFile (UserRhythms::Target::tr909, n - 1);
        UserRhythms::Sections secs;
        juce::String error;
        return file.existsAsFile() && UserRhythms::readSections (file, secs, error) && secs.has[(size_t) UserRhythms::secA]
               && secs.sec[(size_t) UserRhythms::secA].chained;
    }
    static juce::uint8 code909 (int pattern) { return (juce::uint8) ((pattern - 1) % 48 + 1); } // 1-96 -> 1-48 del banco

    // Escribe lo elegido desde el compás del cursor: sustituye los compases que había ("without increasing the total measure
    // number", OM p. 16) y añade los que pasan del final. Sin sitio en el banco no escribe nada y el visor marca 0 (OM p. 17)
    void writeBar909()
    {
        auto d = UserRhythms::Tr909Tracks::read();
        const auto t = (size_t) (track909 - 1);
        auto& length = d.length[t];
        const auto entry = entry909();
        const auto at = juce::jlimit (1, length + 1, cursor909) - 1; // índice 0-...
        const auto added = juce::jmax (0, at + (int) entry.size() - length);
        if (added > UserRhythms::Tr909Tracks::bankMeasures - d.used ((int) t / 4))
        {
            fullUntil909 = juce::Time::getMillisecondCounter() + 1000;
            return;
        }
        for (size_t k = 0; k < entry.size(); ++k)
            d.bars[t][(size_t) at + k] = code909 (entry[k]);
        length += added;
        saveTracks909 (d);
        cursor909 = at + (int) entry.size() + 1;
        // El compás siguiente: el patrón que ya tenía queda elegido y suena; si está vacío, sigue lo elegido
        if (const auto next = trackBar909 (cursor909); next > 0)
            setCursor909 (cursor909);
    }

    // ENTER con SHIFT en TRACK WRITE (OM p. 16, 28-31; Lemus §4)
    void enterShift909()
    {
        const auto number = recall909;
        recall909 = 0;
        if (op909 == 0) // SHIFT + número (o LAST MEAS) + ENTER: el cursor va a ese compás
        {
            shift909 = false;
            if (number > 0) setCursor909 (number);
            return;
        }
        if (running909()) // la edición de compases se hace parado (OM p. 31: "Be sure that Rhythm is not running")
        {
            op909 = copyFrom909 = 0;
            shift909 = false;
            if (notify) notify ("COPY / INS / DEL", "Stop the rhythm before copying, inserting or deleting bars.");
            return;
        }
        auto d = UserRhythms::Tr909Tracks::read();
        const auto t = (size_t) (track909 - 1);
        auto& bars = d.bars[t];
        auto& length = d.length[t];
        const auto room = UserRhythms::Tr909Tracks::bankMeasures - d.used ((int) t / 4);
        if (op909 == 13) // DEL: del compás del cursor hasta el número (sin número, solo ese; LAST MEAS, hasta el final; OM p. 29)
        {
            const auto first = cursor909, last = number > 0 ? juce::jmin (length, number) : cursor909;
            if (first >= 1 && first <= length && last >= first)
            {
                const auto n = last - first + 1;
                for (int k = first - 1; k + n < length; ++k) bars[(size_t) k] = bars[(size_t) (k + n)];
                length -= n;
            }
        }
        else if (op909 == 12) // INS: lo elegido antes del compás del cursor; tras el último, se añade (OM p. 30)
        {
            const auto entry = entry909();
            const auto n = (int) entry.size();
            if (n > room) { fullUntil909 = juce::Time::getMillisecondCounter() + 1000; op909 = 0; shift909 = false; return; }
            const auto at = juce::jlimit (0, length, cursor909 - 1);
            for (int k = length - 1; k >= at; --k) bars[(size_t) (k + n)] = bars[(size_t) k];
            for (int k = 0; k < n; ++k) bars[(size_t) (at + k)] = code909 (entry[(size_t) k]);
            length += n;
        }
        else if (op909 == 11) // COPY: primer compás + ENTER, último + ENTER; se inserta una copia en el cursor (OM p. 31)
        {
            if (copyFrom909 == 0)
            {
                copyFrom909 = juce::jmax (1, number);
                return; // SHIFT sigue armada para el último
            }
            const auto first = copyFrom909;
            copyFrom909 = 0;
            // Un solo compás (sin el último) no se copia: así lo hace el firmware, aunque el manual lo describa (Lemus §4)
            if (number > 0 && first <= length)
            {
                const auto last = juce::jlimit (first, length, number);
                const auto n = last - first + 1;
                const auto at = juce::jlimit (0, length, cursor909 - 1);
                if (at > first - 1 && at < last) // destino dentro de lo copiado: imposible ("not possible to copy a series
                {                                // of Rhythms into the middle of the series", OM p. 31)
                    if (notify) notify ("COPY", "These bars cannot be copied there: the destination is inside the bars copied.");
                }
                else if (n > room) fullUntil909 = juce::Time::getMillisecondCounter() + 1000;
                else
                {
                    std::vector<juce::uint8> src (bars.begin() + (first - 1), bars.begin() + last);
                    for (int k = length - 1; k >= at; --k) bars[(size_t) (k + n)] = bars[(size_t) k];
                    for (int k = 0; k < n; ++k) bars[(size_t) (at + k)] = src[(size_t) k];
                    length += n;
                }
            }
        }
        op909 = 0;
        shift909 = false;
        saveTracks909 (d);
        setCursor909 (cursor909);
    }

    void saveTracks909 (const UserRhythms::Tr909Tracks::Data& d)
    {
        if (! UserRhythms::Tr909Tracks::write (d))
        {
            if (notify) notify ("Could not save", "Could not write " + UserRhythms::Tr909Tracks::file().getFullPathName() + ".");
            return;
        }
        tracksView909 = d;
        koni.updateUserRhythms (UserRhythms::Target::tr909, true);
    }

    //--------------------------------------------------------------------------
    // TAP WRITE (OM p. 14, 25; Lemus §2): con el patrón en marcha, la tecla suena y su instrumento se escribe en el paso más
    // cercano ("It is not possible to write shorter timing than the one set with the Scale"); la tecla izquierda de BD, SD,
    // los toms y CH con acento, la derecha sin él; RS, HC, OH, crash y ride, un solo nivel. TOTAL ACCENT no se escribe así

    // Paso más cercano al momento del clic (paso en curso + fase dentro de él, redondeado)
    int tapStep909() const
    {
        const auto n = numSteps();
        if (led < 0 || n <= 0) return -1;
        return (int) std::round ((double) led + koni.get909Phase()) % n;
    }
    static DrumSlot tapLane909 (int i, bool both)
    {
        using S = DrumSlot;
        static constexpr S lanes[16] { S::BD, S::BD, S::SD, S::SD, S::LT, S::LT, S::MT, S::MT, S::HT, S::HT,
                                       S::RS, S::CP, S::CH, S::CH, S::CY, S::RD };
        return both && (i == 12 || i == 13) ? S::OH : lanes[(size_t) juce::jlimit (0, 15, i)];
    }
    // Tecla izquierda (con acento) de un instrumento con dos teclas: 1, 3, 5, 7, 9 y 13
    static bool tapAccent909 (int i) { return (i < 10 && i % 2 == 0) || i == 12; }

    void tapWrite909 (int i, bool both)
    {
        manualPlay909 (i, both);
        const auto slot = tapLane909 (i, both);
        lane = slot;
        accentLane = false;
        flam909 = false;
        auto* r = writable();
        const auto pos = tapStep909();
        if (r == nullptr || pos < 0 || pos >= r->numSteps) return;
        using S = DrumSlot;
        const auto steps = (size_t) r->numSteps;
        auto& l = r->lanes[(size_t) slot];
        if (l.size() != steps) l.resize (steps, '.');
        const auto oneLevel = slot == S::RS || slot == S::CP || slot == S::OH || slot == S::CY || slot == S::RD;
        l[(size_t) pos] = ! oneLevel && tapAccent909 (i) ? 'X' : 'x';
        if (slot == S::CH || slot == S::OH) // el charles guarda uno por paso
            if (auto& other = r->lanes[(size_t) (slot == S::CH ? S::OH : S::CH)]; other.size() > (size_t) pos)
                other[(size_t) pos] = '.';
        save();
    }

    // CLEAR + tecla en TAP WRITE: borra ese instrumento del patrón. En el aparato se mantienen las dos mientras pasan los
    // pasos; la izquierda borra sus golpes con acento y la derecha los normales (Lemus §2, "tap write CLEAR"). Con el ratón,
    // un clic borra de una vez los de esa tecla; Mayúsculas + clic en la 13 o la 14, el charles abierto
    void eraseTap909 (int i, bool both)
    {
        auto* r = writable();
        if (r == nullptr) return;
        using S = DrumSlot;
        const auto slot = tapLane909 (i, both);
        auto& l = r->lanes[(size_t) slot];
        const auto oneLevel = slot == S::RS || slot == S::CP || slot == S::OH || slot == S::CY || slot == S::RD;
        for (auto& c : l)
            if (oneLevel ? c != '.' : (tapAccent909 (i) ? c == 'X' : c == 'x' || c == 'F'))
                c = '.';
        if (l.find_first_not_of ('.') == std::string::npos) l.clear();
        save();
    }

    // Paso i del instrumento elegido en PATTERN WRITE en marcha (OM p. 11, 25): BD, SD, toms y CH pasan de nada a normal
    // (LED tenue), a acento (vivo) y a nada; RS, HC, OH, crash y ride, sí / no. TOTAL ACCENT: sí / no en su fila. Flam: sí /
    // no; lo nuevo sustituye a lo que había (un golpe sin flam pasa a flam y al revés, OM p. 26). CH y OH comparten el campo
    // del charles en la memoria: escribir uno quita el otro del paso
    void writeStep909 (int i)
    {
        auto* r = writable();
        if (r == nullptr || i < 0 || i >= r->numSteps)
            return;
        const auto steps = (size_t) r->numSteps;
        if (accentLane)
        {
            auto& t = r->totalAccent;
            if (t.size() != steps) t.resize (steps, '.');
            t[(size_t) i] = t[(size_t) i] == 'X' ? '.' : 'X';
            if (t.find ('X') == std::string::npos) t.clear();
        }
        else
        {
            using S = DrumSlot;
            auto& l = r->lanes[(size_t) lane];
            if (l.size() != steps) l.resize (steps, '.');
            auto& c = l[(size_t) i];
            const auto onOff = lane == S::RS || lane == S::CP || lane == S::OH || lane == S::CY || lane == S::RD;
            if (flam909) c = c == 'F' ? '.' : 'F';
            else if (onOff) c = c == '.' ? 'x' : '.';
            else c = c == 'x' ? 'X' : c == 'X' ? '.' : 'x';
            if (c != '.' && (lane == S::CH || lane == S::OH))
            {
                auto& other = r->lanes[(size_t) (lane == S::CH ? S::OH : S::CH)];
                if (other.size() > (size_t) i) other[(size_t) i] = '.';
            }
        }
        save();
    }

    // LAST STEP + tecla: largo del patrón (OM p. 24). Los pasos que quedan fuera se pierden (el aparato los conserva en su
    // memoria de 16 pasos; el fichero solo guarda el largo)
    void setLastStep909 (int steps)
    {
        if (! writing909()) return;
        if (auto* r = writable())
        {
            r->resize (juce::jlimit (1, 16, steps));
            save();
        }
    }
    // SCALE (OM p. 24): semicorchea -> fusa -> tresillo de corchea -> tresillo de semicorchea, con el último paso en 16, 16,
    // 12 y 12 (LEM sequencer.md:55-58)
    void scaleKey909()
    {
        if (! writing909()) return;
        if (auto* r = writable())
        {
            const auto g = r->stepsPerBeat;
            r->stepsPerBeat = g == 4 ? 8 : g == 8 ? 3 : g == 3 ? 6 : 4;
            r->resize (r->stepsPerBeat == 3 || r->stepsPerBeat == 6 ? 12 : 16);
            save();
        }
    }
    // SHUFFLE/FLAM + tecla (OM p. 26): 1-7, shuffle (tecla - 1 ticks); 9-16, intervalo de flam (tecla - 9)
    void setShuffleFlam909 (int i)
    {
        if (! writing909() || i == 7) return;
        if (auto* r = writable())
        {
            if (i < 7) r->shuffle = i;
            else r->flam = i - 8;
            save();
        }
    }
    // Botones de función: en el aparato se mantienen pulsados con la tecla; con el ratón, a la espera de la tecla (otro clic
    // los suelta). LAST STEP y SHUFFLE/FLAM solo en PATTERN WRITE en marcha (OM p. 24, 26); SHUFFLE/FLAM muestra además sus
    // dos valores en las teclas. CLEAR + tecla, en PATTERN WRITE parado (OM p. 9)
    void holdKey909 (int what)
    {
        // CLEAR: PATTERN WRITE parado (borra un patrón) o TAP WRITE en marcha (borra un instrumento, OM p. 14 (7))
        const auto allowed = what == 3 ? mode909 == 2 && (! running909() || tap909) : writing909();
        hold909 = allowed && hold909 != what ? what : 0;
        copy909 = false;
        ++version;
    }

    // CLEAR + tecla: borra ese patrón (voces, TOTAL ACCENT; vuelve a 16 pasos de semicorchea, sin shuffle, flam 13) y lo
    // elige, sin preguntar (como el aparato)
    void clearPattern909 (int n)
    {
        sel909 = n;
        const auto file = UserRhythms::slotFile (UserRhythms::Target::tr909, n - 1);
        if (! file.existsAsFile()) return; // ya está vacío
        file.deleteFile();
        koni.updateUserRhythms (UserRhythms::Target::tr909, true);
        if (edit909 == n) loadMemory909 (n);
        ++version;
    }

    // COPY (OM p. 27): el patrón src sobre dest (también entre grupos y bancos); un origen vacío deja vacío el destino
    void copyPattern909 (int src, int dest)
    {
        if (src == dest || src < 1 || dest < 1) return;
        const auto from = UserRhythms::slotFile (UserRhythms::Target::tr909, src - 1);
        const auto to = UserRhythms::slotFile (UserRhythms::Target::tr909, dest - 1);
        const auto ok = from.existsAsFile() ? from.copyFileTo (to) : (! to.existsAsFile() || to.deleteFile());
        if (! ok && notify)
            notify ("Could not copy", "Could not write " + to.getFullPathName() + ".");
        koni.updateUserRhythms (UserRhythms::Target::tr909, true);
        if (edit909 == dest) loadMemory909 (dest);
    }

    // Paso i del instrumento elegido: golpe sí / no; accent (Mayúsculas): acento sí / no (un paso vacío pasa a golpe con
    // acento). En la posición de acento: los golpes del paso pasan todos a acento o todos a normal
    void toggleStep (int i, bool accent)
    {
        auto* r = writable();
        if (r == nullptr || i < 0 || i >= r->numSteps)
            return;
        if (accentLane) // pista AC: el acento es del paso, también vacío; acentúa lo que suene en él (OM 808 p. 5, 606 p. 13)
        {
            const auto on = accentAt (i);
            auto& t = r->totalAccent;
            if (t.size() != (size_t) r->numSteps) t.resize ((size_t) r->numSteps, '.');
            t[(size_t) i] = on ? '.' : 'X';
            if (on) // quitar: también los acentos por golpe de ficheros anteriores
                for (int s = 0; s < (int) DrumSlot::Bass; ++s)
                    if (auto& l = r->lanes[(size_t) s]; l.size() > (size_t) i && l[(size_t) i] == 'X')
                        l[(size_t) i] = 'x';
            if (t.find ('X') == std::string::npos) t.clear();
        }
        else
        {
            auto& l = r->lanes[(size_t) lane];
            if (l.size() != (size_t) r->numSteps) l.resize ((size_t) r->numSteps, '.');
            auto& c = l[(size_t) i];
            c = accent ? (c == 'X' ? 'x' : 'X') : (c == '.' ? 'x' : '.');
            // 606: el acento es del paso (pista AC), no del golpe: un golpe nuevo en un paso acentuado nace acentuado
            if (memory606 && c == 'x' && ! accent && accentAt (i)) c = 'X';
        }
        save();
    }

    // CLEAR: el instrumento elegido (los acentos, en su posición) o, con all, el ritmo entero. En una memoria del aparato o
    // un ritmo de usuario, sin preguntar (como el aparato); un ritmo de fábrica, tras confirmar (se copia a un User libre)
    void confirmClear (bool all)
    {
        if (memory || memory606 || memory909 || (views[0].index > 0 && views[0].user))
        {
            clear (all);
            return;
        }
        if (views[0].index <= 0 || ! confirm)
            return;
        const auto what = all ? juce::String ("every instrument of ") : (accentLane ? juce::String ("the accents of ") : laneName (lane) + " in ");
        confirm ("Clear", "Clear " + what + "\"" + views[0].rhythm.name + "\"?"
                 + (views[0].user || memory ? juce::String() : juce::String (" It is a factory rhythm: it is copied to a free User slot first.")),
                 "Clear", [this, all] { clear (all); });
    }

    static juce::String laneName (DrumSlot s)
    {
        static const char* names[] = { "Bass Drum", "Snare", "Rim Shot", "Hand Clap", "Closed Hat", "Open Hat", "Cymbal", "Cowbell",
                                       "Low Tom", "High Tom", "Low Conga", "Maracas", "Claves", "Tambourine", "Guiro",
                                       "Mid Tom", "Ride", "High Bongo", "Low Bongo", "Mute Hi Conga", "Open Hi Conga", "High Timbale",
                                       "Low Timbale", "High Agogo", "Low Agogo", "Cabasa", "Short Whistle", "Long Whistle", "Quijada",
                                       "Star Chime", "Bass Drum 1", "Snare 2", "Wood Block" }; // AB, ES: BD1 y SD2 del TR-707 (notas 35 y 40); WB: PAiA 3750 (76)
        static_assert (std::size (names) == (size_t) DrumSlot::Bass, "un nombre por carril de percusión");
        return (int) s < (int) DrumSlot::Bass ? juce::String (names[(int) s]) : juce::String();
    }

private:
    void clear (bool all)
    {
        auto* r = writable();
        if (r == nullptr) return;
        for (int s = 0; s < (int) DrumSlot::Bass; ++s)
        {
            auto& l = r->lanes[(size_t) s];
            if (all) l.clear();
            else if (accentLane) std::replace (l.begin(), l.end(), 'X', 'x');
            else if (s == (int) lane) l.clear();
        }
        save();
    }

    // Ritmo que se puede escribir: el de la ranura User elegida o, si es de fábrica, una copia en la primera ranura libre
public:
    // TR-727 (User/Drum Machine/TR-727/HARDWARE.md §9.1; OM p. 11-29 [L]). Memoria target727(): 64 patrones
    // (grupos A-D x 16) y 4 pistas (Tr727Tracks, 998 compases en total). Suena con d727Pattern o d727Track. Modos: 0 PATTERN
    // PLAY, 1 STEP WRITE, 2 TAP WRITE (SHIFT + PATTERN, otra vez), 3 TRACK PLAY, 4 TRACK WRITE (SHIFT + TRACK). Lo demás es
    // estado de la interfaz, no del preset. Arranca en TRACK PLAY, con la pista I elegida (TR-707 RESEARCH.md §6: "pista I por
    // defecto", OM, introducción): así las teclas tocan sus sonidos desde el principio
    int mode727 = 3;
    int group727 = 0;              // grupo A-D elegido (0-3)
    int sel727 = 1;                // patrón elegido (1-64)
    int chainEnd727 = 0;           // último patrón de la cadena elegida con Ctrl + clic (0: ninguno; las dos teclas a la vez, p. 29)
    int track727 = 1;              // pista elegida (1-4; SHIFT + PATTERN GROUP = TRACK NUMBER)
    int cursor727 = 1;             // compás de la pista (1 ... largo + 1: el de después del último, donde se añade)
    bool showMeas727 = false;      // TEMPO/MEAS: el visor muestra lo contrario de lo de su modo (tempo / compás)
    int entry727 = -1;             // número que se escribe con SHIFT + teclas 1-10 (-1: ninguno)
    int op727 = 0;                 // SHIFT + COPY / INS / DEL (teclas 11 / 12 / 13; 0: ninguna) esperando ENTER
    int copyFrom727 = 0;           // COPY de compases: primer compás del origen ya entrado (0: aún no)
    int copySrc727 = 0;            // COPY de patrón: patrón de origen elegido (0: aún no)
    bool guide727 = false;         // TAP WRITE: guía de agogó alto en cada negra (INSTRUMENT/GUIDE)
    bool memory727 = false;        // views[0] es un patrón de la memoria del 727
    int edit727 = 0;               // patrón cargado en views[0] (1-64)
    int lastPattern727 = -1, lastTrack727 = -1; // parámetros vistos: si cambian fuera (automatización, preset), la elección los sigue
    bool stopped727 = false;       // STOP/CONT: se paró (el siguiente STOP/CONT continúa)
    bool last727 = true;           // lo último que sonó fue su memoria (si no, la lista del lateral)
    std::array<int, 2> lastList727 { 0, 0 };
    UserRhythms::Tr727Tracks::Data tracksView727 {}; // copia de las pistas para la lectura (se relee cada 0,5 s y al escribir)
    bool tracksLoaded727 = false;
    // Teclas que en el aparato se mantienen pulsadas con otra: con el ratón quedan a la espera de la tecla siguiente (como
    // la 808). shift727: SHIFT; select727: INSTRUMENT; hold727: 1 PATTERN CLEAR, 2 LAST STEP, 3 SHUFFLE/FLAM. En TAP WRITE,
    // SHUFFLE/FLAM queda armada mientras se toca (flam en cada golpe, p. 20) hasta otro clic
    bool shift727 = false, select727 = false;
    int hold727 = 0;
    bool flam727 = false;          // STEP WRITE: escritura de flam del sonido elegido (INSTRUMENT + su tecla otra vez)

    // El TR-707 usa la misma interfaz: mismo firmware y panel (RESEARCH.md §1); cambian los ids de sus parámetros, su
    // memoria (Target::tr707) y los sonidos de las teclas
    bool kit727Shown() const { return isTr7x7 (koni.getDrumKit()); }
    bool is707Shown() const { return koni.getDrumKit() == kit707; }
    UserRhythms::Target target727() const { return is707Shown() ? UserRhythms::Target::tr707 : UserRhythms::Target::tr727; }
    // "d727<sufijo>" o "d707<sufijo>" según el kit (cadenas estáticas: DkLook las recibe como const char*)
    const char* id727 (const char* suffix) const
    {
        const auto is707 = is707Shown();
        if (std::strcmp (suffix, "Pattern") == 0) return is707 ? "d707Pattern" : "d727Pattern";
        if (std::strcmp (suffix, "Track") == 0) return is707 ? "d707Track" : "d727Track";
        return is707 ? "d707NoteMap" : "d727NoteMap";
    }
    bool trackMode727() const { return mode727 >= 3; }
    bool running727() const { return param808 (id727 ("Pattern")) > 0 || (param808 (id727 ("Track")) > 0 && ! koni.get727Ended()); }
    bool writing727() const { return (mode727 == 1 || mode727 == 2) && param808 (id727 ("Pattern")) > 0; }
    static juce::String patternName727 (int n)
    {
        n = juce::jlimit (1, 64, n);
        return juce::String::charToString ((juce::juce_wchar) ('A' + (n - 1) / 16)) + "-" + juce::String ((n - 1) % 16 + 1);
    }
    int trackLength727() const { return tracksView727.length[(size_t) (track727 - 1)]; }
    // Patrón del compás bar (1-...) de la pista elegida; 0 si no hay
    int trackBar727 (int bar) const
    {
        return bar >= 1 && bar <= trackLength727() ? (int) tracksView727.bars[(size_t) (track727 - 1)][(size_t) (bar - 1)] : 0;
    }
    // Compás que suena en TRACK PLAY (1-...); -1 si no suena una pista
    int playingBar727() const
    {
        const auto b = koni.get727Bar();
        return b < 0 || param808 (id727 ("Track")) <= 0 ? -1 : b + 1;
    }
    // Patrón que muestran el LCD y las teclas: el que suena o, parado, el elegido (TRACK PLAY: el del compás del cursor)
    int shown727() const
    {
        if (const auto playing = koni.get727Playing(); playing > 0 && running727()) return playing;
        if (mode727 == 3) if (const auto n = trackBar727 (cursor727); n > 0) return n;
        return sel727;
    }
    // Número del visor de 3 cifras: tempo o compás (los modos de pista, el compás; TEMPO/MEAS cambia, p. 23)
    bool showsMeasure727() const { return trackMode727() != showMeas727; }
    int measure727() const
    {
        if (const auto bar = playingBar727(); mode727 == 3 && bar > 0) return bar;
        return cursor727;
    }

    void setMode727 (int m)
    {
        // Entre patrones y pistas hay que parar ("You must stop before selecting another track", p. 23)
        if ((m >= 3) != trackMode727() && running727())
            stop727();
        mode727 = m;
        select727 = shift727 = false;
        hold727 = op727 = copyFrom727 = copySrc727 = chainEnd727 = 0;
        entry727 = -1;
        if (m != 1) flam727 = false;
        guide727 = guide727 && m == 2;
        koni.set727Guide (guide727);
        koni.set727Single (m == 1 || m == 2);
        ++version;
    }

    void start727 (bool cont, int fromBar = 0)
    {
        if (listRunning())
            parkList();
        last727 = true;
        if (cont)
            koni.drum727Continue();
        if (mode727 == 3) // TRACK PLAY: desde el compás pedido (START: el 1, p. 23)
        {
            if (fromBar > 0) cursor727 = fromBar;
            cursor727 = juce::jlimit (1, juce::jmax (1, trackLength727()), cursor727);
            koni.set727TrackStart (cursor727 - 1);
            if (param808 (id727 ("Track")) == track727) koni.drum727Restart(); // la misma pista ya acabada
            DkLook::setChoice (koni.apvts, id727 ("Pattern"), 0);
            DkLook::setChoice (koni.apvts, id727 ("Track"), track727);
        }
        else
        {
            koni.set727Single (mode727 == 1 || mode727 == 2);
            DkLook::setChoice (koni.apvts, id727 ("Track"), 0);
            DkLook::setChoice (koni.apvts, id727 ("Pattern"), sel727);
        }
        stopped727 = false;
    }
    void stop727()
    {
        stopped727 = running727();
        if (const auto bar = playingBar727(); mode727 == 3 && bar > 0) cursor727 = bar; // el cursor queda en el compás que sonaba
        DkLook::setChoice (koni.apvts, id727 ("Pattern"), 0);
        DkLook::setChoice (koni.apvts, id727 ("Track"), 0);
    }
    // START: desde el principio del patrón; TRACK PLAY, desde el compás 1 (p. 18, 23). En marcha no hace nada
    void startKey727() { if (! running727()) start727 (false, 1); }
    // STOP/CONT: para; otra vez, sigue donde se paró. Parado tras elegir un compás (SHIFT + número + ENTER), desde él (p. 24)
    void stopCont727()
    {
        if (running727()) stop727();
        else start727 (stopped727);
    }

    // PLAY: PATTERN; SHIFT + PATTERN: STEP WRITE y, otra vez, TAP WRITE (también en marcha, p. 15)
    void patternKey727()
    {
        const auto m = shift727 ? (mode727 == 1 ? 2 : 1) : 0;
        setMode727 (m);
        if (running727()) koni.set727Single (m == 1 || m == 2);
    }
    // PLAY: TRACK; SHIFT + TRACK: TRACK WRITE (p. 22)
    void trackKey727() { setMode727 (shift727 ? 4 : 3); }

    // PATTERN GROUP A-D. SHIFT: TRACK NUMBER (solo parado, p. 23). TRACK WRITE con PATTERN CLEAR armada: borra esa pista
    // ("holding the Track Clear Button and the Track Selector Button", p. 22)
    void groupKey727 (int g)
    {
        g = juce::jlimit (0, 3, g);
        if (mode727 == 4 && hold727 == 1)
        {
            hold727 = 0;
            shift727 = false;
            auto d = UserRhythms::Tr727Tracks::read (target727());
            d.length[(size_t) g] = 0;
            saveTracks727 (d);
            track727 = g + 1;
            cursor727 = 1;
            ++version;
            return;
        }
        if (shift727)
        {
            shift727 = false;
            if (running727())
            {
                if (notify) notify ("TRACK NUMBER", "Stop the rhythm before choosing another track.");
            }
            else
            {
                track727 = g + 1;
                cursor727 = 1;
            }
            ++version;
            return;
        }
        group727 = g;
        ++version;
    }
    // PATTERN CLEAR, LAST STEP (FWD en las pistas) y SHUFFLE/FLAM: un clic las arma; otro, o la tecla, las suelta
    void holdKey727 (int what)
    {
        if (trackMode727() && what == 2) // FWD: compás siguiente (TRACK WRITE: hasta el de después del último)
        {
            cursor727 = juce::jmin (trackLength727() + (mode727 == 4 ? 1 : 0), cursor727 + 1);
            cursor727 = juce::jmax (1, cursor727);
            ++version;
            return;
        }
        if (what == 3 && shift727) // SHIFT: MIDI CH
        {
            shift727 = false;
            if (notify) notify ("MIDI CH", "KoniSynth receives on the channels set in its MIDI options; the " + juce::String (is707Shown() ? "TR-707" : "TR-727") + " MIDI channel has "
                                           "no use here.");
            return;
        }
        hold727 = hold727 == what ? 0 : what;
        select727 = false;
        ++version;
    }
    // SCALE (STEP WRITE) / BACK (pistas)
    void scaleKey727()
    {
        if (trackMode727())
        {
            cursor727 = juce::jmax (1, cursor727 - 1);
            ++version;
            return;
        }
        if (mode727 != 1) return;
        if (auto* r = writable())
        {
            const auto g = r->stepsPerBeat;
            r->stepsPerBeat = g == 4 ? 8 : g == 8 ? 3 : g == 3 ? 6 : 4;
            r->resize (r->stepsPerBeat == 3 || r->stepsPerBeat == 6 ? 12 : 16);
            save();
        }
    }
    // INSTRUMENT/GUIDE (LAST MEAS en las pistas)
    void selectKey727()
    {
        if (trackMode727()) // LAST MEAS: tras el último compás (TRACK WRITE, para añadir) o el último (TRACK PLAY); con DEL,
        {                   // el último compás como final del borrado (p. 25)
            if (op727 == 13) entry727 = juce::jmax (1, trackLength727());
            else cursor727 = juce::jmax (1, trackLength727() + (mode727 == 4 ? 1 : 0));
            ++version;
            return;
        }
        if (mode727 == 2) // GUIDE: la guía de agogó sí / no (p. 15)
        {
            guide727 = ! guide727;
            koni.set727Guide (guide727);
            ++version;
            return;
        }
        select727 = ! select727;
        hold727 = 0;
        ++version;
    }
    // TEMPO/MEAS: tempo o compás en el visor. SHIFT: SYNC MODE
    void tempoMeasKey727()
    {
        if (shift727)
        {
            shift727 = false;
            if (notify) notify ("SYNC MODE", "KoniSynth follows the host tempo with Sync; the " + juce::String (is707Shown() ? "TR-707" : "TR-727") + " sync modes have no use here.");
            return;
        }
        showMeas727 = ! showMeas727;
        ++version;
    }
    void shiftKey727()
    {
        shift727 = ! shift727;
        if (! shift727) { entry727 = -1; op727 = copyFrom727 = copySrc727 = 0; }
        ++version;
    }

    // Tecla de paso i (0-15); ctrl: Ctrl + clic, la segunda de dos teclas a la vez (cadena)
    void key727 (int i, bool ctrl = false)
    {
        i = juce::jlimit (0, 15, i);
        const auto run = running727();
        if (shift727) // SHIFT: teclas 1-10 = cifras 1-9, 0; 11 COPY, 12 INS, 13 DEL; 14-16 cinta (sin uso)
        {
            if (i <= 9) entry727 = juce::jmin (999, juce::jmax (0, entry727) * 10 + (i == 9 ? 0 : i + 1));
            else if (i <= 12)
            {
                op727 = i + 1;
                entry727 = -1;
                copyFrom727 = copySrc727 = 0;
            }
            else
            {
                shift727 = false;
                if (notify) notify (i == 13 ? "SAVE" : i == 14 ? "VERIFY" : "LOAD", "The tape interface has no use in software: "
                                    "the memory is saved in its files (rhythms/" + juce::String (is707Shown() ? "TR-707" : "TR-727") + ").");
            }
            ++version;
            return;
        }
        if (select727) // INSTRUMENT + tecla: el sonido que escriben las teclas; el mismo otra vez en conga o timbal: flam (p. 13)
        {
            select727 = false;
            const auto slot = Tr727Keys::slot (i, is707Shown());
            flam727 = flamSlot727 (slot) && ! accentLane && lane == slot && ! flam727;
            lane = slot;
            accentLane = false;
            ++version;
            return;
        }
        if (hold727 == 1 && mode727 == 2 && run) // TAP WRITE: CLEAR + tecla borra ese sonido (p. 15)
        {
            hold727 = 0;
            eraseVoice727 (Tr727Keys::slot (i, is707Shown()));
            return;
        }
        if (hold727 == 3 && mode727 == 2 && run) // TAP WRITE con SHUFFLE/FLAM: golpe con flam
        {
            tap727 (i, true);
            return;
        }
        if (hold727 != 0)
        {
            const auto what = hold727;
            hold727 = 0;
            const auto n = group727 * 16 + i + 1;
            if (what == 1 && (mode727 == 1 || mode727 == 2)) clearPattern727 (n); // PATTERN CLEAR + tecla: elige y borra
            else if (what == 2) setLastStep727 (i + 1);                          // LAST STEP + tecla: largo 1-16
            else if (what == 3) setShuffleFlam727 (i);                           // SHUFFLE/FLAM + tecla
            ++version;
            return;
        }
        if (mode727 == 2 && run) { tap727 (i, false); return; }
        if (mode727 == 1 && run) { writeStep727 (i); return; }
        if (mode727 == 3) { manualPlay727 (i); return; } // TRACK PLAY: las teclas tocan sus sonidos
        const auto n = group727 * 16 + i + 1;
        if (mode727 == 1 && op727 == 11) // COPY de patrón: la tecla elige el origen; ENTER copia (p. 28)
        {
            copySrc727 = n;
            ++version;
            return;
        }
        // Elegir patrón: PATTERN PLAY (en marcha entra al acabar el compás), los modos de escritura parados y TRACK WRITE.
        // Ctrl + clic en una tecla posterior del mismo grupo: las dos a la vez, una cadena (con ENTER, p. 22, 29)
        if (ctrl && n > sel727 && (n - 1) / 16 == (sel727 - 1) / 16 && (mode727 == 1 || mode727 == 4))
            chainEnd727 = n;
        else
        {
            sel727 = n;
            chainEnd727 = 0;
            if (run) DkLook::setChoice (koni.apvts, id727 ("Pattern"), n);
        }
        ++version;
    }

    void enter727()
    {
        const auto run = running727();
        if (select727) // INSTRUMENT + ENTER: la fila ACCENT (p. 13)
        {
            select727 = false;
            accentLane = true;
            flam727 = false;
            ++version;
            return;
        }
        if (mode727 == 2 && run) // TAP WRITE: ENTER es la tecla de acento; débil y, otra vez en el mismo paso, fuerte (p. 15)
        {
            tapAccent727();
            return;
        }
        if (shift727)
        {
            enterShift727();
            ++version;
            return;
        }
        if (mode727 == 1 && ! run) // las dos teclas (Ctrl + clic) + ENTER: cadena; una tecla + ENTER la saca (p. 29)
        {
            if (chainEnd727 > sel727) chain727 (sel727, chainEnd727);
            else releaseChain727 (sel727);
            chainEnd727 = 0;
            ++version;
            return;
        }
        if (mode727 == 4) // TRACK WRITE: el patrón (o la cadena) elegido en el compás del cursor, y al siguiente (p. 22)
        {
            if (chainEnd727 > sel727) chain727 (sel727, chainEnd727);
            chainEnd727 = 0;
            writeBar727();
            ++version;
        }
    }

    // ENTER con SHIFT: termina un número o una operación (p. 24-28)
    void enterShift727()
    {
        const auto number = entry727;
        entry727 = -1;
        if (op727 == 0) // SHIFT + número + ENTER: ese compás
        {
            shift727 = false;
            if (trackMode727() && number > 0)
            {
                cursor727 = juce::jlimit (1, juce::jmax (1, trackLength727() + (mode727 == 4 ? 1 : 0)), number);
                stopped727 = false; // STOP/CONT tocará desde él
            }
            return;
        }
        if (op727 == 11 && mode727 == 1) // COPY de patrón: el origen elegido sobre el patrón elegido
        {
            if (copySrc727 > 0 && copySrc727 != sel727) copyPattern727 (copySrc727, sel727);
            op727 = copySrc727 = 0;
            shift727 = false;
            return;
        }
        if (mode727 != 4 || running727())
        {
            op727 = 0;
            shift727 = false;
            if (notify) notify ("COPY / INS / DEL", "Bars are copied, inserted and deleted in TRACK WRITE while stopped; patterns are "
                                                    "copied in STEP WRITE while stopped.");
            return;
        }
        auto d = UserRhythms::Tr727Tracks::read (target727());
        const auto t = (size_t) (track727 - 1);
        auto& bars = d.bars[t];
        auto& length = d.length[t];
        const auto room = UserRhythms::Tr727Tracks::totalMeasures - d.used();
        if (op727 == 13) // DEL: del compás del cursor hasta el entrado (sin número: solo el del cursor; LAST MEAS: hasta el final)
        {
            const auto first = cursor727, last = number > 0 ? juce::jmin (length, number) : cursor727;
            if (first >= 1 && first <= length && last >= first)
            {
                const auto n = last - first + 1;
                for (int k = first - 1; k + n < length; ++k) bars[(size_t) k] = bars[(size_t) (k + n)];
                length -= n;
            }
        }
        else if (op727 == 12) // INS: el patrón elegido tras el compás del cursor (LAST MEAS: al final, p. 25)
        {
            if (room <= 0) { memoryFull727(); op727 = 0; shift727 = false; return; }
            const auto at = juce::jlimit (0, length, cursor727);
            for (int k = length; k > at; --k) bars[(size_t) k] = bars[(size_t) (k - 1)];
            bars[(size_t) at] = (juce::uint8) sel727;
            ++length;
            cursor727 = at + 1;
        }
        else if (op727 == 11) // COPY: primero el compás inicial del origen + ENTER; después el final + ENTER (p. 28)
        {
            if (copyFrom727 == 0)
            {
                copyFrom727 = juce::jmax (1, number);
                return; // SHIFT sigue armada para el final
            }
            const auto first = juce::jlimit (1, juce::jmax (1, length), copyFrom727);
            const auto last = juce::jlimit (first, juce::jmax (first, length), number > 0 ? number : first);
            const auto n = last - first + 1;
            const auto at = juce::jlimit (0, length, cursor727 - 1); // se inserta en el compás del cursor
            copyFrom727 = 0;
            if (length == 0 || first > length || (at > first - 1 && at < last)) // destino dentro del origen: imposible (p. 28)
            {
                if (notify) notify ("COPY", "These bars cannot be copied there: the destination is inside the bars copied.");
            }
            else if (n > room) memoryFull727();
            else
            {
                std::vector<juce::uint8> src (bars.begin() + (first - 1), bars.begin() + last);
                for (int k = length - 1; k >= at; --k) bars[(size_t) (k + n)] = bars[(size_t) k];
                for (int k = 0; k < n; ++k) bars[(size_t) (at + k)] = src[(size_t) k];
                length += n;
            }
        }
        op727 = 0;
        shift727 = false;
        cursor727 = juce::jlimit (1, length + 1, cursor727);
        saveTracks727 (d);
    }

    void memoryFull727()
    {
        if (notify) notify ("Memory full", "The four " + juce::String (is707Shown() ? "TR-707" : "TR-727") + " tracks hold 998 bars in all; no more bars can be written.");
    }
    void saveTracks727 (const UserRhythms::Tr727Tracks::Data& d)
    {
        if (! UserRhythms::Tr727Tracks::write (d, target727()))
        {
            if (notify) notify ("Could not save", "Could not write " + UserRhythms::Tr727Tracks::file (target727()).getFullPathName() + ".");
            return;
        }
        tracksView727 = d;
        koni.updateUserRhythms (target727(), true);
    }
    // TRACK WRITE + ENTER: escribe el patrón elegido en el compás del cursor (o lo añade tras el último) y pasa al siguiente.
    // En marcha, el siguiente compás suena con lo que ya tenía; si está vacío, sigue lo elegido (como el 606) [E]
    void writeBar727()
    {
        auto d = UserRhythms::Tr727Tracks::read (target727());
        const auto t = (size_t) (track727 - 1);
        auto& length = d.length[t];
        const auto at = juce::jlimit (1, length + 1, cursor727);
        if (at > length)
        {
            if (d.used() >= UserRhythms::Tr727Tracks::totalMeasures) { memoryFull727(); return; }
            ++length;
        }
        d.bars[t][(size_t) (at - 1)] = (juce::uint8) sel727;
        cursor727 = at + 1;
        saveTracks727 (d);
        if (const auto next = trackBar727 (cursor727); next > 0)
        {
            sel727 = next;
            group727 = (next - 1) / 16;
            if (running727()) DkLook::setChoice (koni.apvts, id727 ("Pattern"), next);
        }
    }

    // Cadena (p. 29): los patrones contiguos entre first y last; "chained" = sigue con el siguiente
    void chain727 (int first, int last)
    {
        for (int n = first; n <= last; ++n)
            setChained727 (n, n < last);
        if (first > 1 && (first - 1) / 16 == (first - 2) / 16) setChained727 (first - 1, false); // la cadena empieza aquí
    }
    void releaseChain727 (int n)
    {
        setChained727 (n, false);
        if (n > 1 && (n - 1) / 16 == (n - 2) / 16) setChained727 (n - 1, false);
    }
    void setChained727 (int n, bool on)
    {
        const auto file = UserRhythms::slotFile (target727(), n - 1);
        UserRhythms::Sections secs;
        juce::String error;
        auto& r = secs.sec[(size_t) UserRhythms::secA];
        if (! file.existsAsFile() || ! UserRhythms::readSections (file, secs, error) || ! secs.has[(size_t) UserRhythms::secA])
        {
            if (! on) return;    // vacío y sin cadena: nada que escribir
            secs = {};
            r.clear (16, 4);
            secs.has[(size_t) UserRhythms::secA] = true;
        }
        if (r.chained == on) return;
        r.chained = on;
        if (! UserRhythms::writeSections (secs, juce::String (is707Shown() ? "TR-707 " : "TR-727 ") + patternName727 (n), file) && notify)
            notify ("Could not save", "Could not write " + file.getFullPathName() + ".");
        koni.updateUserRhythms (target727(), true);
        if (edit727 == n) loadMemory727 (n);
    }
    // COPY de patrón (p. 28): el origen queda; el destino pasa a ser una copia, fuera de cualquier cadena
    void copyPattern727 (int src, int dest)
    {
        const auto from = UserRhythms::slotFile (target727(), src - 1);
        UserRhythms::Sections secs;
        juce::String error;
        if (! from.existsAsFile() || ! UserRhythms::readSections (from, secs, error) || ! secs.has[(size_t) UserRhythms::secA])
        {
            secs = {};
            secs.sec[(size_t) UserRhythms::secA].clear (16, 4);
            secs.has[(size_t) UserRhythms::secA] = true;
        }
        secs.sec[(size_t) UserRhythms::secA].chained = false;
        const auto file = UserRhythms::slotFile (target727(), dest - 1);
        if (! UserRhythms::writeSections (secs, juce::String (is707Shown() ? "TR-707 " : "TR-727 ") + patternName727 (dest), file) && notify)
            notify ("Could not save", "Could not write " + file.getFullPathName() + ".");
        koni.updateUserRhythms (target727(), true);
        if (edit727 == dest) loadMemory727 (dest);
    }

    void setLastStep727 (int steps)
    {
        if (mode727 != 1 && mode727 != 2) return;
        if (auto* r = writable())
        {
            r->resize (juce::jlimit (1, 16, steps));
            save();
        }
    }
    // SHUFFLE/FLAM + tecla (p. 20-22): 1-5, shuffle 0-4; 9-13, intervalo de flam 0-4
    void setShuffleFlam727 (int i)
    {
        if (mode727 != 1 || (i > 4 && (i < 8 || i > 12))) return;
        if (auto* r = writable())
        {
            if (i <= 4) r->shuffle = i;
            else r->flam = i - 8;
            save();
        }
    }
    // PATTERN CLEAR + tecla (STEP / TAP WRITE): elige ese patrón y lo borra (p. 12, 14); conserva su cadena
    void clearPattern727 (int n)
    {
        sel727 = n;
        if (running727()) DkLook::setChoice (koni.apvts, id727 ("Pattern"), n);
        loadMemory727 (n);
        auto& v = views[0];
        const auto chained = v.present && v.rhythm.chained;
        v.rhythm = {};
        v.rhythm.clear (16, 4);
        v.rhythm.chained = chained;
        v.rhythm.name = juce::String (is707Shown() ? "TR-707 " : "TR-727 ") + patternName727 (n);
        v.present = true;
        save();
    }

    static bool flamSlot727 (DrumSlot s)
    {
        return s == DrumSlot::CGM || s == DrumSlot::CGO || s == DrumSlot::LC || s == DrumSlot::TBH || s == DrumSlot::TBL;
    }
    // Golpe c en el paso i del carril s; en una pareja, el otro sonido sale del paso (un canal, un sonido)
    static void putHit727 (UserRhythms::Rhythm& r, DrumSlot s, int i, char c)
    {
        const auto steps = (size_t) r.numSteps;
        auto& l = r.lanes[(size_t) s];
        if (l.size() != steps) l.resize (steps, '.');
        l[(size_t) i] = c;
        if (c != '.')
            for (const auto& [a, b] : UserRhythms::pairs727())
                if (a == s || b == s)
                    if (auto& other = r.lanes[(size_t) (a == s ? b : a)]; other.size() > (size_t) i)
                        other[(size_t) i] = '.';
    }

    // Paso i del sonido elegido (STEP WRITE en marcha; p. 13): sí / no; flam: sí / no. ACCENT: nada -> débil -> fuerte -> nada
    void writeStep727 (int i)
    {
        auto* r = writable();
        if (r == nullptr || i < 0 || i >= r->numSteps)
            return;
        if (accentLane)
        {
            auto& t = r->totalAccent;
            if (t.size() != (size_t) r->numSteps) t.resize ((size_t) r->numSteps, '.');
            auto& c = t[(size_t) i];
            c = c == '.' ? 'x' : c == 'x' ? 'X' : '.';
            if (t.find_first_not_of ('.') == std::string::npos) t.clear();
        }
        else
        {
            const auto c = cell (lane, i);
            putHit727 (*r, lane, i, flam727 ? (c == 'F' ? '.' : 'F') : (c == '.' ? 'x' : '.'));
        }
        save();
    }

    // Paso al que va un golpe de TAP WRITE: el más cercano al momento del clic ("The shortest timing value that can be
    // written into the TR-727 is 16th note", p. 15): en fusas, el par más cercano [L]; en tresillos, el paso [E]
    int tapStep727() const
    {
        const auto n = numSteps();
        if (led < 0 || n <= 0) return -1;
        const auto q = stepsPerBeat() == 8 ? 2 : 1;
        const auto at = (double) led + koni.get727Phase();
        return (int) (std::round (at / q) * q) % n;
    }
    // TAP WRITE: suena la tecla y su sonido se escribe en el paso más cercano (con flam: congas y timbales, p. 20)
    void tap727 (int i, bool flam)
    {
        manualPlay727 (i);
        const auto slot = Tr727Keys::slot (i, is707Shown());
        lane = slot;
        accentLane = false;
        auto* r = writable();
        const auto pos = tapStep727();
        if (r == nullptr || pos < 0 || pos >= r->numSteps) return;
        putHit727 (*r, slot, pos, flam && flamSlot727 (slot) ? 'F' : 'x');
        save();
    }
    // TAP WRITE + ENTER: acento débil en el paso más cercano; otra vez en el mismo, fuerte, y vuelta a débil (p. 15)
    void tapAccent727()
    {
        auto* r = writable();
        const auto pos = tapStep727();
        if (r == nullptr || pos < 0 || pos >= r->numSteps) return;
        auto& t = r->totalAccent;
        if (t.size() != (size_t) r->numSteps) t.resize ((size_t) r->numSteps, '.');
        t[(size_t) pos] = t[(size_t) pos] == 'x' ? 'X' : 'x';
        save();
    }
    // TAP WRITE, CLEAR + tecla: borra ese sonido del patrón; cabasa y maracas, y quijada y campana, juntos (p. 15). En el
    // TR-707, los que guarda igual en la memoria: palmas y pandereta, y crash y ride [E] (por analogía con la codificación)
    void eraseVoice727 (DrumSlot s)
    {
        auto* r = writable();
        if (r == nullptr) return;
        using S = DrumSlot;
        r->lanes[(size_t) s].clear();
        if (s == S::CA || s == S::MA) { r->lanes[(size_t) S::CA].clear(); r->lanes[(size_t) S::MA].clear(); }
        if (s == S::QJ || s == S::CHM) { r->lanes[(size_t) S::QJ].clear(); r->lanes[(size_t) S::CHM].clear(); }
        if (s == S::CP || s == S::TB) { r->lanes[(size_t) S::CP].clear(); r->lanes[(size_t) S::TB].clear(); }
        if (s == S::CY || s == S::RD) { r->lanes[(size_t) S::CY].clear(); r->lanes[(size_t) S::RD].clear(); }
        save();
    }
    // La tecla toca su sonido (TRACK PLAY y TAP WRITE): por el teclado en pantalla, canal 10, con la nota del mapa elegido
    // (KEYS & NOTES; DrumMachine.h kitKeyLane) a nivel normal (velocidad 89; el motor acentúa desde 100)
    LearnButtons::Sound manualNote727 (int i)
    {
        static constexpr int notesA[16] { 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 71, 72, 73, 74 };
        static constexpr int notesB[16] { 35, 36, 38, 40, 41, 45, 48, 37, 56, 39, 54, 42, 42, 46, 49, 51 };
        // TR-707: Setting A (las notas GM: las de notesB) y Setting B (36-50 en el orden de las teclas; SN p. 13)
        static constexpr int notes707B[16] { 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 47, 48, 49, 50 };
        i = juce::jlimit (0, 15, i);
        const auto mapB = param808 (id727 ("NoteMap")) == 1;
        const auto note = is707Shown() ? (mapB ? notes707B[i] : notesB[i]) : mapB ? notesB[i] : notesA[i];
        return normalNote (note);
    }

    // Lo que tocaría la tecla i ahora mismo; vacío si haría otra cosa (key727)
    LearnButtons::Sound soundOfKey727 (int i)
    {
        const auto isManualPlay = mode727 == 3 && ! shift727 && ! select727 && hold727 == 0;
        return isManualPlay ? manualNote727 (i) : LearnButtons::Sound {};
    }

    void manualPlay727 (int i)
    {
        playOnce (manualNote727 (i));
        lightManualKey727 (juce::jlimit (0, 15, i));
    }

    void lightManualKey727 (int i)
    {
        manualKey727 = i;
        manualUntil727 = juce::Time::getMillisecondCounter() + 150;
    }
    int manualKey727 = -1;
    int kit727Seen = -1; // kit de la última update727 (727 o 707)
    juce::uint32 manualUntil727 = 0;

    // LED de la tecla i: 2 encendido, 1 tenue, 0 apagado
    int keyLed727 (int i) const
    {
        if (select727) return 0;
        if (manualKey727 == i && juce::Time::getMillisecondCounter() < manualUntil727) return 2;
        if (hold727 == 2 && ! trackMode727()) return i + 1 == numSteps() ? 2 : 0;
        if (hold727 == 3 && mode727 == 1) return i == shuffle727() || i == flamValue727() + 8 ? 2 : 0;
        if (shift727 && op727 != 0) return i == op727 - 1 ? 2 : 0;
        if (writing727() && running727())
        {
            const auto c = i < numSteps() ? shownCell727 (i) : '.';
            return c == 'X' || (c != '.' && ! accentLane) ? 2 : c == 'x' ? 1 : 0;
        }
        if (mode727 == 3) return 0; // TRACK PLAY: teclas de sonido
        const auto n = group727 * 16 + i + 1;
        if (n == sel727 || (chainEnd727 > sel727 && n > sel727 && n <= chainEnd727)) return 2;
        if (mode727 == 1 && op727 == 11 && n == copySrc727) return 1;
        return running727() && n == koni.get727Playing() ? 1 : 0;
    }
    int shuffle727() const { return views[0].present ? views[0].rhythm.shuffle : 0; }
    int flamValue727() const { return views[0].present ? juce::jlimit (0, 4, views[0].rhythm.flam) : 4; }
    // Lo que muestra el paso i: el golpe del sonido elegido ('F' en escritura de flam) o, en ACCENT, 'x' débil / 'X' fuerte
    char shownCell727 (int i) const
    {
        const auto& v = views[0];
        if (! v.present || i < 0 || i >= v.rhythm.numSteps) return '.';
        if (accentLane)
            return v.rhythm.totalAccent.size() > (size_t) i ? v.rhythm.totalAccent[(size_t) i] : '.';
        const auto c = cell (lane, i);
        if (flam727) return c == 'F' ? 'X' : '.';
        return c;
    }
    // Segunda línea del modo en el LCD
    juce::String status727() const
    {
        if (shift727 && op727 != 0)
        {
            const auto name = op727 == 11 ? juce::String ("COPY") : op727 == 12 ? juce::String ("INS") : juce::String ("DEL");
            if (op727 == 11 && mode727 == 1) return "COPY FROM " + (copySrc727 > 0 ? patternName727 (copySrc727) : juce::String ("?"));
            if (op727 == 11 && copyFrom727 > 0)
                return "COPY " + juce::String (copyFrom727) + "-" + (entry727 >= 0 ? juce::String (entry727) : juce::String ("?"));
            return name + (entry727 >= 0 ? " " + juce::String (entry727) : juce::String());
        }
        if (shift727 && entry727 >= 0) return "BAR " + juce::String (entry727);
        if (trackMode727())
        {
            const auto n = trackBar727 (measure727());
            return "BAR " + juce::String (measure727()) + "/" + juce::String (trackLength727()) + " "
                   + (n > 0 ? patternName727 (n) : juce::String ("END")) + (mode727 == 4 ? " >" + patternName727 (sel727) : juce::String());
        }
        return "PATTERN " + patternName727 (edit727 > 0 ? edit727 : sel727) + (flam727 ? "  FLAM" : "")
               + (mode727 == 2 && guide727 ? "  GUIDE" : "");
    }

    void loadMemory727 (int n)
    {
        memory727 = true;
        edit727 = n;
        auto& v = views[0];
        v = View();
        v.index = 4000 + n; // positivo: hay patrón elegido (no es un índice de la lista)
        v.user = true;
        v.slot = n - 1;
        views[1] = View();
        views[1].index = 0;
        ++version;
        const auto file = UserRhythms::slotFile (target727(), n - 1);
        v.fileTime = file.getLastModificationTime();
        UserRhythms::Sections secs;
        juce::String error;
        if (file.existsAsFile() && UserRhythms::readSections (file, secs, error) && secs.has[(size_t) UserRhythms::secA])
        {
            v.rhythm = secs.sec[(size_t) UserRhythms::secA];
            v.present = UserRhythms::restrict (v.rhythm, UserRhythms::spec (target727()), error);
        }
        v.rhythm.name = juce::String (is707Shown() ? "TR-707 " : "TR-727 ") + patternName727 (n);
    }

    void update727 (bool poll)
    {
        if (const auto k = koni.getDrumKit(); k != kit727Seen) // del 727 al 707 o al revés: otra memoria y otros parámetros
        {
            kit727Seen = k;
            tracksLoaded727 = memory727 = false;
            lastPattern727 = lastTrack727 = -1;
            if (mode727 != 3) setMode727 (3);
        }
        // Pattern / + Pattern elegidos en el lateral con la memoria sonando: se para la memoria y suena lo elegido
        if (const std::array<int, 2> list { patternParam (0), patternParam (1) }; list != lastList727)
        {
            if ((list[0] > 0 || list[1] > 0) && running727())
                stop727();
            if (list[0] > 0 || list[1] > 0)
                last727 = false;
            lastList727 = list;
        }
        if (const auto p = param808 (id727 ("Pattern")); p != lastPattern727) // cambiados fuera: la elección los sigue
        {
            if (p > 0)
            {
                sel727 = p;
                group727 = (p - 1) / 16;
                if (mode727 == 3) mode727 = 0;
            }
            lastPattern727 = p;
        }
        if (const auto t = param808 (id727 ("Track")); t != lastTrack727)
        {
            if (t > 0)
            {
                track727 = t;
                if (! trackMode727()) mode727 = 3;
            }
            lastTrack727 = t;
        }
        if (poll || ! tracksLoaded727)
        {
            tracksView727 = UserRhythms::Tr727Tracks::read (target727());
            tracksLoaded727 = true;
        }
        const auto shown = juce::jlimit (1, 64, shown727());
        const auto file = UserRhythms::slotFile (target727(), shown - 1);
        if (! memory727 || shown != edit727 || (poll && file.getLastModificationTime() != views[0].fileTime))
            loadMemory727 (shown);
        led = koni.getDrumLed();
        step = koni.getRhythmStep (UserRhythms::Target::drums);
    }

private:

    UserRhythms::Rhythm* writable()
    {
        auto& v = views[0];
        if (memory606) // 606: patrón de su memoria; sin escribir, 16 pasos con SCALE 1 (como lo toca el motor)
        {
            if (! v.present)
            {
                v.rhythm = {};
                v.rhythm.clear (16, 4);
                v.rhythm.name = "TR-606 " + patternName606 (edit606);
                v.present = true;
            }
            return &v.rhythm;
        }
        if (memory727) // 727: patrón de su memoria; sin escribir, el de CLEAR (16 pasos de semicorchea)
        {
            if (! v.present)
            {
                v.rhythm = {};
                v.rhythm.clear (16, 4);
                v.rhythm.name = juce::String (is707Shown() ? "TR-707 " : "TR-727 ") + patternName727 (edit727);
                v.present = true;
            }
            return &v.rhythm;
        }
        if (memory909) // 909: patrón de su memoria; sin escribir, el de CLEAR (16 pasos de semicorchea)
        {
            if (! v.present)
            {
                v.rhythm = {};
                v.rhythm.clear (16, 4);
                v.rhythm.name = "TR-909 " + patternName909 (edit909);
                v.present = true;
            }
            return &v.rhythm;
        }
        if (memory) // 808: patrón de la memoria; sin escribir, 16 pasos a la rejilla de PRE-SCALE
        {
            if (! v.present)
            {
                v.rhythm = {};
                v.rhythm.clear (16, grid808 (preScale808));
                v.rhythm.name = memoryName();
                v.present = true;
            }
            return &v.rhythm;
        }
        if (v.index <= 0)
        {
            if (notify)
                notify ("No rhythm selected", "The step keys write the Rhythm Library rhythm that is selected. Choose one first: "
                        "a User slot to start from an empty grid, or a KoniSynth rhythm (it is copied to a free User slot).");
            return nullptr;
        }
        if (v.user)
        {
            if (! v.present) // ranura vacía: rejilla nueva de 16 pasos
            {
                v.rhythm = {};
                v.rhythm.name = "User " + juce::String (v.slot + 1);
                v.rhythm.clear (16, 4);
                v.present = true;
            }
            return &v.rhythm;
        }
        int free = -1;
        for (int i = 0; i < UserRhythms::numSlots && free < 0; ++i)
            if (! UserRhythms::slotFile (UserRhythms::Target::drums, i).existsAsFile())
                free = i;
        if (free < 0)
        {
            if (notify)
                notify ("No free User slot", "\"" + v.rhythm.name + "\" is a factory rhythm: an edit makes a copy in a free User "
                        "slot, and the 8 are in use. Select a User rhythm to edit it, or free a slot (Edit Rhythms... > Open folder).");
            return nullptr;
        }
        const auto factoryName = v.rhythm.name;
        auto copy = v.rhythm;
        copy.name = factoryName + " (copy)";
        const auto file = UserRhythms::slotFile (UserRhythms::Target::drums, free);
        if (! UserRhythms::write (copy, file))
        {
            if (notify) notify ("Could not save", "Could not write " + file.getFullPathName() + ".");
            return nullptr;
        }
        koni.updateUserRhythms (UserRhythms::Target::drums, true); // el banco ya tiene la copia cuando el parámetro la elige
        const auto index = userIndex (free);
        DkLook::setChoice (koni.apvts, "drumPattern", index);
        v.index = index;
        v.user = true;
        v.slot = free;
        v.present = true;
        v.rhythm = std::move (copy);
        v.fileTime = file.getLastModificationTime();
        ++version;
        if (notify)
            notify ("Copied to User " + juce::String (free + 1), "\"" + factoryName + "\" is a factory rhythm and stays as it is. It "
                    "was copied to User " + juce::String (free + 1) + ", which now plays, and the edit went to the copy (it is also "
                    "in Edit Rhythms...).");
        return &v.rhythm;
    }

    void save()
    {
        auto& v = views[0];
        if (memory606 || memory909 || memory727)
        {
            UserRhythms::Sections secs;
            secs.sec[(size_t) UserRhythms::secA] = v.rhythm;
            secs.has[(size_t) UserRhythms::secA] = true;
            const auto target = memory727 ? target727() : memory909 ? UserRhythms::Target::tr909 : UserRhythms::Target::tr606;
            const auto file = UserRhythms::slotFile (target, (memory727 ? edit727 : memory909 ? edit909 : edit606) - 1);
            if (! UserRhythms::writeSections (secs, v.rhythm.name, file))
            {
                if (notify) notify ("Could not save", "Could not write " + file.getFullPathName() + ".");
                return;
            }
            v.fileTime = file.getLastModificationTime();
            koni.updateUserRhythms (target, true);
            ++version;
            return;
        }
        if (memory)
        {
            const auto k = (size_t) (memVariation() == 0 ? UserRhythms::secA : UserRhythms::secB);
            memSecs.sec[k] = v.rhythm;
            memSecs.has[k] = true;
            const auto memFile = UserRhythms::slotFile (UserRhythms::Target::tr808, edit808 - 1);
            if (! UserRhythms::writeSections (memSecs, "TR-808 " + juce::String (edit808), memFile))
            {
                if (notify) notify ("Could not save", "Could not write " + memFile.getFullPathName() + ".");
                return;
            }
            v.fileTime = memFile.getLastModificationTime();
            koni.updateUserRhythms (UserRhythms::Target::tr808, true);
            ++version;
            return;
        }
        const auto file = UserRhythms::slotFile (UserRhythms::Target::drums, v.slot);
        if (! UserRhythms::write (v.rhythm, file))
        {
            if (notify) notify ("Could not save", "Could not write " + file.getFullPathName() + ".");
            return;
        }
        v.fileTime = file.getLastModificationTime();
        koni.updateUserRhythms (UserRhythms::Target::drums, true);
        if (views[1].index == v.index)
            views[1].index = -2; // el mismo ritmo en + Pattern: se relee
        ++version;
    }
};

//==============================================================================
// Pasos de cada cara: las 16 teclas de la 808 con su LED, la tira de 16 celdas del CR-78 (añadido de KoniSynth: el aparato
// escribe tocando) o el contador de 16 pilotos del Mini Pops (solo lectura). Coordenadas en px de diseño relativas a su
// esquina; la cara pone sx, sy (posiciones) y s (tamaños)
struct DkSteps : juce::Component, public juce::SettableTooltipClient
{
    enum class Style { keys808, strip78, counterMp, keys606, keys909 };

    DkSteps (DkModel& m, Style st, const juce::String& kitName) : model (m), style (st)
    {
        const juce::String label (style == Style::strip78 ? "STEP " : "KEY ");
        const auto numButtons = style == Style::counterMp ? 0 : 16; // el contador solo se mira
        learnedKeys.reserve ((size_t) numButtons);
        for (int i = 0; i < numButtons; ++i)
            learnedKeys.emplace_back (model.koni.midiLearn, kitName, label + juce::String (i + 1));
        if (style == Style::keys909)
            setTooltip ("Step keys. TRACK PLAY (Manual Play, OM p. 7): a click plays the instrument of the key: odd keys of BD, SD and "
                        "the toms with accent, even keys without; 13 / 14 closed hi-hat with / without accent, Shift-click on 13 or 14 "
                        "the open hi-hat (both keys on the original), 15 crash, 16 ride. PATTERN PLAY: a click chooses one of the 16 patterns of the group (Ctrl + click on a later "
                        "key: a block of them in turn). PATTERN WRITE stopped: a click chooses the pattern to write; Ctrl + click on a "
                        "later key, then ENTER, chains the patterns between them (CHAIN); a key, then ENTER, takes it out of "
                        "its chain. TRACK PLAY with SHIFT: keys 1-9, 0 type a measure number (ENTER recalls it). PATTERN WRITE "
                        "running: a click writes the selected instrument on its step: BD, SD, toms and closed hi-hat go from none "
                        "to normal (dim LED) to accent (bright) to none; rim shot, hand clap, open hi-hat, crash and ride on / off. "
                        "INSTRUMENT SELECT, then a key, chooses the instrument (1-2 BD, 3-4 SD, 5-6 LT, 7-8 MT, 9-10 HT, 11 RS, 12 "
                        "HC, 13-14 CH, Shift + 13 or 14 OH, 15 crash, 16 ride; Shift on the keys of BD, SD or a tom: flam); "
                        "INSTRUMENT SELECT, then ENTER: TOTAL ACCENT. TAP WRITE running: a click plays the key and writes its "
                        "instrument at the nearest step (left key with accent). TRACK WRITE: a click chooses the pattern for the "
                        "measure (Ctrl + click on a later key: a block); with SHIFT, 1-9, 0 type a measure number and 11-13 are "
                        "COPY, INS and DEL. While running, a LED runs along the keys.");
        else if (style == Style::keys808)
            setTooltip ("Step keys. MANUAL PLAY / COMPOSE: keys 1-12 choose a BASIC RHYTHM of the 808 memory (stopped, START/STOP "
                        "plays it; its LED flashes while stopped), keys 13-16 the INTRO/FILL IN. PLAY (rhythm track): the LED of "
                        "the pattern that plays is lit. 1st PART / 2nd PART: the LEDs show the hits of the selected instrument; a "
                        "click adds or removes one (Shift-click: accent) in the pattern of the last rhythm key, A or B by the "
                        "VARIATION lever. After CLEAR in 1st / 2nd PART, a key sets the length of that part (STEP NO.). CLEAR "
                        "mode: a key chooses the rhythm that CLEAR erases. While running, a LED runs along the keys. The keys "
                        "always show and write the 808 memory, also while a Rhythm Library rhythm plays.");
        else if (style == Style::keys606)
            setTooltip ("SELECTOR keys. PATTERN PLAY / WRITE stopped, PATTERN PLAY and TRACK WRITE running: a click chooses pattern 1-16 "
                        "of the group (its LED blinks); Shift-click on a later key of the same block of four makes a chain (on the "
                        "606, the first and last key held together). PATTERN WRITE running: a click adds or removes a hit of the "
                        "selected instrument (Shift-click: accent; AC: accent of the step). After FUNCTION: last step (LAST STEP "
                        "row) in PATTERN WRITE, bar number and DEL / INS (BAR row) in the TRACK modes. After PATTERN CLEAR (PATTERN "
                        "WRITE stopped): the pattern to clear (Shift-click: the chain up to that key). TRACK modes: the LEDs show the bar (hundreds and tens lit, units "
                        "blinking). While running, a LED runs along the keys.");
        else if (style == Style::strip78)
            setTooltip ("Step strip of the selected instrument (KoniSynth addition: the CR-78 writes by tapping). With the switch at "
                        "MEMORY W/D a click adds or removes a hit (Shift-click: accent). The green frame is the running step. A "
                        "factory rhythm is copied to a free User slot before the first edit.");
        else
            setTooltip ("Counter (KoniSynth addition): the 16 positions of the rhythm counter. Lit: the running position; hollow: "
                        "positions the selected rhythms skip (waltz and triplet rhythms; with two rhythms the skips add up). "
                        "Read-only: draw rhythms in Edit Rhythms...");
    }

    float s = 1.0f, sx = 1.0f, sy = 1.0f;

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        if (style == Style::keys808) paintKeys (g);
        else if (style == Style::keys606) paintKeys606 (g);
        else if (style == Style::keys909) paintKeys909 (g);
        else if (style == Style::strip78) paintStrip (g);
        else paintCounter (g);
        if (const auto i = learningKey(); i >= 0) // esperando una fuente: marco ámbar, como el resto de mandos
        {
            g.setColour (Skin::c (0xffffb000));
            g.drawRoundedRectangle (keyArea (i), 3.0f, 2.0f);
        }
    }

    void refresh()
    {
        pollLearned();
        const auto part = model.shownPart (style == Style::keys808);
        auto lit = 0;
        if (style == Style::keys808)
            for (int i = 0; i < 16; ++i) lit |= model.keyLed808 (i, part) ? 1 << i : 0;
        if (style == Style::keys606) // LED encendidos, con la fase del parpadeo
            for (int i = 0; i < 16; ++i)
                if (const auto l = model.keyLed606 (i); l == 1 || (l == 2 && Knob::blinkOn())) lit |= 1 << i;
        if (style == Style::keys909) // LED de patrón: vivo en los 16 bits bajos, tenue en los altos
            for (int i = 0; i < 16; ++i)
                if (const auto l = model.keyLed909 (i); l > 0) lit |= 1 << (i + (l == 1 ? 16 : 0));
        const std::array<int, 11> now { model.version, model.led, part, (int) model.lane,
                                        (model.accentLane ? 1 : 0) + (model.select909 ? 2 : 0) + (model.flam909 ? 4 : 0)
                                            + (model.writing909() ? 8 : 0), model.mode808,
                                        model.numSteps(), (int) model.skips(), lit, model.firstPart(), learningKey() };
        if (now != shown)
        {
            shown = now;
            repaint();
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const auto i = keyAt (e.position);
        if (i < 0 || learnedKeys.empty())
            return;
        if (e.mods.isPopupMenu())
            learnedKeys[(size_t) i].showMenu (*this);
        else
            pressKey (i, e.mods);
    }

    void mouseUp (const juce::MouseEvent&) override { releaseKey(); }

private:
    void pressKey (int i, juce::ModifierKeys mods)
    {
        pressedKey = i; // hundida hasta soltar
        repaint();
        if (style == Style::keys606)
        {
            model.key606 (i, mods.isShiftDown());
            return;
        }
        if (style == Style::keys909)
        {
            model.key909 (i, mods.isShiftDown(), mods.isCtrlDown() || mods.isCommandDown());
            return;
        }
        if (style == Style::keys808)
        {
            switch (model.mode808)
            {
                case 2: case 4: // MANUAL PLAY / COMPOSE: teclas 1-12 = BASIC RHYTHM, 13-16 = INTRO/FILL IN (OM p. 12, 19)
                    model.pickKey808 (i + 1);
                    return;
                case 3: return; // RHYTHM TRACK PLAY: las teclas muestran el patrón que suena
                case 5: // PATTERN CLEAR: la tecla elige el ritmo que borrará CLEAR (OM p. 14)
                    model.pickKey808 (i + 1);
                    return;
                default: break;
            }
        }
        else if (model.lock78 != 0)
        {
            if (model.notify)
                model.notify ("Strip in PLAY", "Set the MEMORY W/D / PLAY / ALL switch to MEMORY W/D to write steps with the strip.");
            return;
        }
        const auto part = model.shownPart (style == Style::keys808);
        if (style == Style::keys808 && model.stepNo808) // STEP NO.: la tecla fija el largo de la parte
        {
            model.setLength808 (part, i + 1);
            return;
        }
        const auto step = model.stepFor (i, part);
        if (step >= 0)
            model.toggleStep (step, mods.isShiftDown());
        else if (style == Style::keys808 && model.memory && model.notify)
            model.notify ("Beyond the pattern length", "This key is past the length of the part. To lengthen it: CLEAR, then the key "
                          "of the last step (STEP NO.). In 2nd PART this adds a second part of up to 16 steps.");
    }

    void releaseKey()
    {
        if (pressedKey < 0)
            return;
        pressedKey = -1;
        repaint();
    }

    // Lo que llega desde un pad, un pedal o el teclado numérico, como DkControl::pollLearned
    void pollLearned()
    {
        if (std::exchange (isReleasePending, false))
            releaseKey();
        for (int i = 0; i < (int) learnedKeys.size(); ++i)
        {
            auto& key = learnedKeys[(size_t) i];
            key.publish (style == Style::keys909 ? model.soundOfKey909 (i) : LearnButtons::Sound {});
            const auto events = key.takeEvents();
            for (int n = 0; n < events.presses; ++n)
                pressKey (i, juce::ModifierKeys::getCurrentModifiers().withoutMouseButtons());
            if (events.played > 0)
            {
                pressedKey = i;
                model.lightManualKey909 (i, false);
                repaint();
            }
            isReleasePending = isReleasePending || events.releases > 0;
        }
    }

    // Tecla que espera una fuente; -1 ninguna
    int learningKey() const
    {
        for (size_t i = 0; i < learnedKeys.size(); ++i)
            if (learnedKeys[i].isLearning())
                return (int) i;
        return -1;
    }

    std::vector<LearnedButton> learnedKeys; // las 16, por orden; vacío en el contador
    bool isReleasePending = false;
    int pressedKey = -1; // tecla pulsada (808, 606, 909): se dibuja hundida
    static constexpr float kp808 = 49.4f, kw808 = 40.0f, pitch78 = 10.5f, cell78 = 8.0f;
    // 606 (maqueta tr606 v2, gen_mockup.py): teclas cada 53,5 px; el componente empieza medio paso antes de la primera.
    // LED a 8 px del borde de arriba, tecla de 18 x 44 desde 20 px
    static constexpr float kp606 = 53.5f, kx606 = 26.75f;
public:
    // 909 (maqueta TR-909/Panel/gen_mockup.py): teclas cada 23 mm del panel (x 2,92 = 67,16 px), de 18,85 x 19 mm
    // (55,0 x 49,8 px); el componente empieza medio paso antes de la primera y 2 px por encima de las teclas
    static constexpr float kp909 = 23.0f * 2.92f, kw909 = 18.85f * 2.92f, kh909 = 19.0f * 2.62f;
private:

    juce::Rectangle<float> r (float x, float y, float w, float h) const { return { x * sx, y * sy, w * s, h * s }; }
    juce::Rectangle<float> key909 (int i) const
    {
        return juce::Rectangle<float> (kw909 * s, kh909 * s).withCentre ({ (kp909 * 0.5f + (float) i * kp909) * sx, (2.0f + kh909 * 0.5f) * sy });
    }

    juce::Rectangle<float> keyArea (int i) const
    {
        switch (style)
        {
            case Style::keys909: return key909 (i);
            case Style::keys808: return r ((float) i * kp808, 16.0f, kw808, 58.0f);
            case Style::keys606: return r (kx606 + (float) i * kp606 - 14.0f, 0.0f, 28.0f, 68.0f);
            default:             return r ((float) i * pitch78 - 1.0f, 0.0f, pitch78, 12.0f);
        }
    }

    int keyAt (juce::Point<float> p) const
    {
        for (int i = 0; i < 16; ++i)
            if (keyArea (i).contains (p))
                return i;
        return -1;
    }

    void paintKeys (juce::Graphics& g) const
    {
        static const juce::Colour groups[4] { juce::Colour (0xffe2432e), juce::Colour (0xfff08a2a), juce::Colour (0xfff2c93a), juce::Colour (0xfff3edc9) };
        const auto part = model.shownPart (true);
        const auto editing = model.mode808 <= 1;
        for (int i = 0; i < 16; ++i)
        {
            const auto step = model.stepFor (i, part);
            const auto op = step >= 0 ? 1.0f : 0.35f;
            const auto down = i == pressedKey;
            const auto rest = r ((float) i * kp808, 16.0f, kw808, 58.0f);
            const auto key = down ? rest.translated (0.0f, 2.0f * s) : rest; // hundida: baja y pierde la sombra
            DkLook::text (g, { rest.getCentreX(), 10.0f * sy }, juce::String (i + 1), 8.0f, juce::Colours::white, true, 0, s);
            if (! down)
                DkLook::keyShadow (g, key, s, op);
            g.setColour (groups[i / 4].withMultipliedAlpha (op));
            g.fillRoundedRectangle (key, 2.0f * s);
            g.setColour (juce::Colour (0x88000000));
            g.drawRoundedRectangle (key, 2.0f * s, 1.0f);
            if (down)
                DkLook::sunk (g, key, false, s, op, false);
            // LED de la tecla, como en el aparato. 1st / 2nd PART: los golpes del instrumento elegido (aro claro = acento), y el
            // paso en curso lo recorre ("the LED indicators on the STEP buttons flash in sequence from the left to the right",
            // OM p. 11; apagado se enciende, encendido se apaga mientras pasa [E]). PLAY, TRACK y COMPOSE: el recorrido de los
            // pasos y el LED del ritmo elegido (DkModel::keyLed808: parado parpadea, OM p. 11-12, 19)
            const auto c = editing && step >= 0 ? model.shownCell (step) : '.';
            const auto ledCentre = juce::Point<float> (key.getCentreX(), key.getY() + 10.0f * s);
            const auto on = editing ? (c != '.') != model.runningAt (i, part) : model.keyLed808 (i, part);
            if (on)
            {
                g.setColour (juce::Colour (0xffff2a14).withAlpha (0.25f));
                g.fillEllipse (juce::Rectangle<float> (14.0f * s, 14.0f * s).withCentre (ledCentre));
            }
            g.setColour (on ? juce::Colour (0xffff2a14) : juce::Colour (0xff5a1a12));
            g.fillEllipse (juce::Rectangle<float> (7.2f * s, 7.2f * s).withCentre (ledCentre));
            if (c == 'X' && on)
            {
                g.setColour (juce::Colour (0xffffd0a0));
                g.drawEllipse (juce::Rectangle<float> (12.0f * s, 12.0f * s).withCentre (ledCentre), 1.4f * s);
            }
        }
    }

    // 606: LED rojo encima de cada tecla (lo que toque: patrón elegido, pasos del instrumento, tiempos o el número de compás;
    // DkModel::keyLed606) y la tecla gris del aparato. Paso en curso: el mismo LED rojo (como en el aparato)
    void paintKeys606 (juce::Graphics& g) const
    {
        const auto frame = model.stepFrame606();
        const auto part = model.shownPart (false);
        for (int i = 0; i < 16; ++i)
        {
            const auto x = kx606 + (float) i * kp606;
            const auto l = model.keyLed606 (i);
            // Paso en curso: el mismo LED rojo recorre las teclas (excepción de los paneles fieles a la norma del verde): apagado
            // se enciende; encendido se apaga mientras pasa [E]
            const auto on = (l == 1 || (l == 2 && Knob::blinkOn())) != (frame && model.runningAt (i, part));
            const auto ledCentre = juce::Point<float> (x * sx, 8.0f * sy);
            if (on)
            {
                g.setColour (juce::Colour (0xffff2a1a).withAlpha (0.25f));
                g.fillEllipse (juce::Rectangle<float> (14.0f * s, 14.0f * s).withCentre (ledCentre));
            }
            g.setColour (on ? juce::Colour (0xffff2a1a) : juce::Colour (0xff5a2a24));
            g.fillEllipse (juce::Rectangle<float> (7.2f * s, 7.2f * s).withCentre (ledCentre));
            g.setColour (juce::Colour (0xff2a0a08));
            g.drawEllipse (juce::Rectangle<float> (7.2f * s, 7.2f * s).withCentre (ledCentre), 0.8f);
            // Acento del paso (PATTERN WRITE en marcha): aro claro
            if (model.mode606 == 3 && model.running606() && ! model.function606 && i < model.numSteps() && model.shownCell (i) == 'X')
            {
                g.setColour (juce::Colour (0xffffd0a0));
                g.drawEllipse (juce::Rectangle<float> (12.0f * s, 12.0f * s).withCentre (ledCentre), 1.4f * s);
            }
            const auto key = juce::Rectangle<float> (18.0f * s, 44.0f * s).withCentre ({ x * sx, 20.0f * sy + 22.0f * s });
            g.setColour (juce::Colour (0xff6e6a5c));
            g.fillRoundedRectangle (key, 2.0f * s);
            g.setColour (juce::Colour (0xff8a8676));
            g.fillRoundedRectangle (key.withHeight (key.getHeight() * 0.42f).reduced (2.0f * s, 2.0f * s), 1.5f * s);
            g.setColour (juce::Colour (0xff2e2c25));
            g.drawRoundedRectangle (key, 2.0f * s, 1.0f);
            if (i == pressedKey)
                DkLook::sunk (g, key, false, s, 1.0f, false);
        }
    }

    // 909: tecla gris de dos tonos en su hueco negro, con el LED rectangular arriba. PATTERN PLAY: el LED del patrón elegido
    // (vivo) y el del que suena (tenue); con INSTRUMENT SELECT, el golpe del instrumento elegido (tenue = normal, vivo =
    // acento). Teclas fuera del largo del patrón al 35 %. Paso en curso: el LED rojo de la tecla (como en el aparato)
    void paintKeys909 (juce::Graphics& g) const
    {
        const auto part = model.shownPart (false);
        for (int i = 0; i < 16; ++i)
        {
            const auto step = model.stepFor (i, part);
            const auto patternLed = model.keyLed909 (i);
            const auto op = step >= 0 || patternLed >= 0 ? 1.0f : 0.35f;
            const auto k = key909 (i);
            g.setColour (juce::Colour (0xff141414));
            g.fillRoundedRectangle (k, 2.0f * s);
            const auto side = juce::Rectangle<float> (k.getX() + 3.0f * s, k.getY() + 2.0f * s, k.getWidth() - 6.0f * s, k.getHeight() - 6.0f * s);
            g.setColour (juce::Colour (0xffa6a194).withMultipliedAlpha (op));
            g.fillRoundedRectangle (side, 2.0f * s);
            const auto top = juce::Rectangle<float> (k.getX() + 8.0f * s, k.getY() + 5.0f * s, k.getWidth() - 16.0f * s, k.getHeight() - 14.0f * s);
            g.setColour (juce::Colour (0xffdcd8cc).withMultipliedAlpha (op));
            g.fillRoundedRectangle (top, 2.0f * s);
            if (i == pressedKey)
                DkLook::sunk (g, side, false, s, op, false);
            auto c = patternLed >= 0 ? (patternLed == 2 ? 'X' : patternLed == 1 ? 'x' : '.') : step >= 0 ? model.shownCell (step) : '.';
            // Paso en curso: el mismo LED rojo de la tecla, que recorre las teclas de izquierda a derecha (OM p. 9; excepción de
            // los paneles fieles a la norma del verde): un LED apagado se enciende tenue; uno que muestra pasos se apaga
            // mientras pasa, para que se vea. El de la elección (patrón elegido o que suena) se queda como está. Qué hace el
            // aparato cuando coinciden: [E] (Lemus lo enseña con el firmware, sin medida publicada)
            if (model.runningAt (i, part) && ! (patternLed > 0))
                c = c == '.' ? 'x' : '.';
            const auto ledArea = juce::Rectangle<float> (16.0f * s, 6.0f * s).withCentre ({ k.getCentreX(), k.getY() + 11.0f * s });
            if (c == 'X')
            {
                g.setColour (juce::Colour (0xffff2a1e).withAlpha (0.2f));
                g.fillRoundedRectangle (ledArea.expanded (3.0f * s, 2.0f * s), 3.0f * s);
            }
            g.setColour ((c == 'X' ? juce::Colour (0xffff2a1e) : c != '.' ? juce::Colour (0xffa3281e) : juce::Colour (0xff3a3a3c)).withMultipliedAlpha (op));
            g.fillRoundedRectangle (ledArea, 1.0f * s);
        }
    }

    void paintStrip (juce::Graphics& g) const
    {
        const auto part = model.shownPart (false);
        for (int i = 0; i < 16; ++i)
        {
            const auto step = model.stepFor (i, part);
            const auto c = step >= 0 ? model.shownCell (step) : '.';
            const auto cellArea = r ((float) i * pitch78, 2.0f, cell78, cell78);
            g.setColour ((c != '.' ? juce::Colour (0xffff2a14) : juce::Colour (0xff3a1610)).withMultipliedAlpha (step >= 0 ? 1.0f : 0.35f));
            g.fillRoundedRectangle (cellArea, 1.5f * s);
            if (c == 'X')
            {
                g.setColour (juce::Colour (0xffffd0a0));
                g.fillEllipse (juce::Rectangle<float> (2.4f * s, 2.4f * s).withCentre (cellArea.getCentre()));
            }
            if (model.runningAt (i, part)) // paso en curso: marco verde (monitor, MonitorLed); la celda roja es el patrón
            {
                g.setColour (MonitorLed::on);
                g.drawRoundedRectangle (cellArea.expanded (1.5f * s), 2.0f * s, 1.0f);
            }
        }
    }

    void paintCounter (juce::Graphics& g) const
    {
        const auto m = model.skips();
        const auto pos = model.counterPosition();
        const auto pitch = (860.0f - 24.0f) / 15.0f;
        for (int i = 0; i < 16; ++i)
        {
            const auto c = juce::Point<float> ((12.0f + (float) i * pitch) * sx, 12.0f * sy);
            const auto lamp = juce::Rectangle<float> (8.4f * s, 8.4f * s).withCentre (c);
            if ((m >> i & 1u) != 0) // posición que se salta: piloto hueco
            {
                g.setColour (juce::Colour (0xff6b5a2a));
                g.drawEllipse (lamp, 1.2f * s);
                continue;
            }
            // Piloto de la posición que suena: monitor, verde (MonitorLed) por la norma de la interfaz
            if (i == pos)
            {
                g.setColour (MonitorLed::on.withAlpha (0.35f));
                g.fillEllipse (juce::Rectangle<float> (16.0f * s, 16.0f * s).withCentre (c));
            }
            g.setColour (i == pos ? MonitorLed::on : MonitorLed::off);
            g.fillEllipse (lamp);
            g.setColour (juce::Colour (0xff5a4a20));
            g.drawEllipse (lamp, 0.8f);
        }
    }

    DkModel& model;
    Style style;
    std::array<int, 11> shown { -9, -9, -9, -9, -9, -9, -9, -9, -9, -9, -9 };
};

//==============================================================================
// Base de las caras: coordenadas de diseño (las de la maqueta, alto 500 px). Las posiciones se escalan por separado a lo
// ancho (sx) y a lo alto (sy); el tamaño de mandos y letras, con la menor (s), para que no se deformen (como PolivoksPanel)
struct DkFace : juce::Component
{
    DkFace (DkModel& m, float width, const char* kit) : model (m), designW (width), kitName (kit) {}
    static constexpr float designH = 500.0f;

    void resized() override
    {
        sx = (float) getWidth() / designW;
        sy = (float) getHeight() / designH;
        s = juce::jmin (sx, sy);
        for (auto& [c, area] : controls)
        {
            const auto centre = d (area.getCentreX(), area.getCentreY());
            c->s = s;
            c->setBounds (juce::Rectangle<float> (area.getWidth() * s, area.getHeight() * s).withCentre (centre).toNearestInt());
            c->centre = centre - c->getPosition().toFloat();
        }
        for (auto& [st, area] : stepRows)
        {
            st->sx = sx;
            st->sy = sy;
            st->s = s;
            st->setBounds (rect (area.getX(), area.getY(), area.getWidth(), area.getHeight()).getSmallestIntegerContainer());
        }
    }

    // 30 Hz (DrumKitPanel): mandos, pasos y lo que la cara dibuja según el estado (decor)
    void tick()
    {
        for (auto& c : controls) c.first->refresh();
        for (auto& st : stepRows) st.first->refresh();
        if (const auto now = decor(); now != shownDecor)
        {
            shownDecor = now;
            repaint();
        }
    }

    DkModel& model;
    const float designW;
    const juce::String kitName; // como en LearnButtons::kitOf: va en el id de sus pulsadores

protected:
    using K = DkControl::Kind;

    // Firma de lo que la cara dibuja según el estado (LED, rótulos); si cambia, se repinta
    virtual juce::int64 decor() const { return 0; }

    juce::Point<float> d (float x, float y) const { return { x * sx, y * sy }; }
    juce::Rectangle<float> rect (float x, float y, float w, float h) const
    {
        return juce::Rectangle<float>::leftTopRightBottom (x * sx, y * sy, (x + w) * sx, (y + h) * sy);
    }
    juce::Point<float> polar (float cx, float cy, float radius, float degrees) const { return DkLook::polar (d (cx, cy), radius * s, degrees); }
    void text (juce::Graphics& g, float x, float y, const juce::String& t, float px, juce::Colour c, bool bold = true, int anchor = 0) const
    {
        DkLook::text (g, d (x, y), t, px, c, bold, anchor, s);
    }
    void line (juce::Graphics& g, float x1, float y1, float x2, float y2, juce::Colour c, float width) const
    {
        g.setColour (c);
        g.drawLine (juce::Line<float> (d (x1, y1), d (x2, y2)), width * s);
    }
    void box (juce::Graphics& g, float x, float y, float w, float h, juce::Colour c, float radius = 2.0f) const
    {
        g.setColour (c);
        g.fillRoundedRectangle (rect (x, y, w, h), radius * s);
    }
    void outline (juce::Graphics& g, float x, float y, float w, float h, juce::Colour c, float width, float radius = 2.0f) const
    {
        g.setColour (c);
        g.drawRoundedRectangle (rect (x, y, w, h), radius * s, width * s);
    }
    // c / offColour: rojo (función) por defecto; los monitores pasan MonitorLed::on / MonitorLed::off (Skin.h)
    void led (juce::Graphics& g, float x, float y, bool on, float radius = 3.0f, juce::Colour c = juce::Colour (0xffff3020),
              juce::Colour offColour = juce::Colour (0xff4a2520)) const
    {
        const auto at = d (x, y);
        if (on)
        {
            g.setColour (c.withAlpha (0.25f));
            g.fillEllipse (juce::Rectangle<float> (2.0f * (radius + 3.0f) * s, 2.0f * (radius + 3.0f) * s).withCentre (at));
        }
        g.setColour (on ? c : offColour);
        g.fillEllipse (juce::Rectangle<float> (2.0f * radius * s, 2.0f * radius * s).withCentre (at));
    }

    // Mando en el centro (x, y) con una caja de 2·halfW × 2·halfH px de diseño
    DkControl& add (std::unique_ptr<DkControl> c, float x, float y, float halfW, float halfH)
    {
        auto& ref = *c;
        addAndMakeVisible (ref);
        controls.emplace_back (std::move (c), juce::Rectangle<float> (x - halfW, y - halfH, 2.0f * halfW, 2.0f * halfH));
        return ref;
    }
    DkControl& make (K kind, const juce::String& id, const juce::String& name, const juce::String& tip, float x, float y, float halfW, float halfH)
    {
        auto control = std::make_unique<DkControl> (model.koni, id, kind, name, tip);
        control->kitName = kitName;
        return add (std::move (control), x, y, halfW, halfH);
    }
    DkControl& knob (const juce::String& id, float x, float y, float radius, const juce::String& name, const juce::String& tip = {})
    {
        auto& c = make (K::knob, id, name, tip, x, y, radius + 14.0f, radius + 10.0f);
        c.r = radius;
        return c;
    }
    DkControl& plannedKnob (float x, float y, float radius, const juce::String& tip, float value = 0.5f)
    {
        auto& c = make (K::knob, {}, {}, tip, x, y, radius + 8.0f, radius + 8.0f);
        c.r = radius;
        c.makeInert (0, value);
        return c;
    }
    // halfW: media anchura de la zona sensible (24 px; menos si los deslizadores van más juntos, como en el TR-727)
    DkControl& slider (const juce::String& id, float x, float y, float height, const juce::String& name, const juce::String& tip = {},
                       float halfW = 24.0f)
    {
        auto& c = make (K::slider, id, name, tip, x, y, halfW, height * 0.5f + 14.0f);
        c.h = height;
        return c;
    }
    DkControl& key (float x, float y, float w, float h, juce::Colour fill, const juce::String& tip)
    {
        auto& c = make (K::key, {}, {}, tip, x, y, w * 0.5f + 2.0f, h * 0.5f + 2.0f);
        c.w = w;
        c.h = h;
        c.fill = fill;
        return c;
    }
    DkControl& lever (float x, float y, float w, float h, bool horizontalLever, int positions, const juce::String& tip)
    {
        auto& c = make (K::lever, {}, {}, tip, x, y, w * 0.5f + 4.0f, h * 0.5f + 4.0f);
        c.w = w;
        c.h = h;
        c.horizontal = horizontalLever;
        c.count = positions;
        return c;
    }
    DkSteps& addSteps (DkSteps::Style st, float x, float y, float w, float h)
    {
        auto steps = std::make_unique<DkSteps> (model, st, kitName);
        auto& ref = *steps;
        addAndMakeVisible (ref);
        stepRows.emplace_back (std::move (steps), juce::Rectangle<float> (x, y, w, h));
        return ref;
    }

    float sx = 1.0f, sy = 1.0f, s = 1.0f;
    std::vector<std::pair<std::unique_ptr<DkControl>, juce::Rectangle<float>>> controls;
    std::vector<std::pair<std::unique_ptr<DkSteps>, juce::Rectangle<float>>> stepRows;
    juce::int64 shownDecor = -1;
};

//==============================================================================
// TR-808 (maqueta tr808_v1; panel de la S/N 051969, TR-808/Panel/SOURCES.md): columna de control a la izquierda, 12 columnas
// de instrumento con sus 24 perillas (LEVEL naranja, el resto blancas), banda de pasos en color abajo. Panel de 1120 px:
// más ancho que el aparato (1,70 : 1) para que ningún rótulo encoja
namespace Tr808Look
{
    inline const juce::Colour panel { 0xff4a4b4d }, print { 0xffe9e9e4 }, orange { 0xfff07c2a }, cream { 0xfff1e5b0 },
                              creamInk { 0xff2a2622 }, band { 0xff77787a }, bar { 0xffcfcfca }, yellow { 0xfff2e04a },
                              yellowEdge { 0xffb9a62a }, separator { 0xff2b2b2b };
}

struct Tr808Face : DkFace
{
    explicit Tr808Face (DkModel& m) : DkFace (m, 1120.0f, "TR-808")
    {
        using namespace Tr808Look;
        const auto dimTip = [] (const juce::String& t) { return t + ": not used in software."; };

        // POWER (sin función)
        auto& power = key (34, 19, 44, 10, juce::Colours::transparentBlack, dimTip ("POWER"));
        power.makeInert();
        power.caption = "POWER";
        power.captionPx = 8.0f;
        power.captionColour = print;
        power.frame = juce::Colours::transparentBlack;

        // Modo (PATTERN WRITE): estado de la interfaz. COMPOSE (canción) sin función
        auto& mode = make (K::rotary, {}, "Mode", "Mode (UI only). 1st PART / 2nd PART: the step keys write the 1st / 2nd part of the "
                           "pattern for the selected instrument. MANUAL PLAY / PLAY: keys 1-12 choose the BASIC RHYTHM, 13-16 the "
                           "INTRO/FILL IN, and TAP sets the intro (stopped) or triggers a fill-in (running); MANUAL PLAY plays the "
                           "chosen rhythm. PLAY: plays the rhythm track chosen with INSTRUMENT/TRACK (START). COMPOSE: START records "
                           "the rhythms you choose, measure by measure, in the chosen track until STOP (CLEAR first to start it "
                           "empty; over a recorded track, it edits from the measure where you choose another rhythm). CLEAR: the "
                           "CLEAR key clears the pattern; a step key clears the selected instrument.", 70, 96, 68, 38);
        mode.r = 15.0f;
        mode.labelR = 27.0f;
        mode.skirt = juce::Colour (0xff1d1d1d);
        mode.cap = juce::Colour (0xff1d1d1d);
        mode.pointer = orange;
        mode.labelColour = print;
        mode.positions = { { -100.0f, "1st PART", 1 }, { -45.0f, "2nd PART", 1 }, { 5.0f, "MANUAL PLAY", 0 }, { 55.0f, "PLAY", -1 },
                           { 100.0f, "COMPOSE", -1 }, { 180.0f, "CLEAR", 0 } };

        mode.bindState (6, [this] { return model.mode808; }, [this] (int i) { model.mode808 = i; });
        mode.learnable (MidiLearn::panel808Mode);

        // INSTRUMENT-SELECT: el instrumento que escriben las teclas (AC = acento). Atenuados, los que el kit no tiene
        auto& inst = make (K::rotary, {}, "Instrument", "INSTRUMENT-SELECT (UI only): the instrument the step keys write and TAP "
                           "plays. AC: the accent of each step (a click on a step with hits accents them all, or removes their "
                           "accent).", 190, 98, 48, 42);
        inst.r = 14.0f;
        inst.labelR = 30.0f;
        inst.skirt = juce::Colour (0xff1d1d1d);
        inst.cap = juce::Colour (0xff1d1d1d);
        inst.pointer = orange;
        inst.labelColour = print;
        static const char* names[12] { "AC", "BD", "SD", "LT", "MT", "HT", "RS", "CP", "CB", "CY", "OH", "CH" };
        for (int i = 0; i < 12; ++i)
            inst.positions.push_back ({ -165.0f + 30.0f * (float) i, names[i], 0 });
        inst.positionEnabled = [this] (int i) { return model.trackModes() || i == 0 || slotVoice (kit808, lanes[i]) >= 0; };
        // En PLAY y COMPOSE es el selector de pista: posiciones 1-12 (números naranja del aro, OM p. 19)
        inst.bindState (12,
                        [this] { if (model.trackModes()) return model.track808 - 1;
                                 if (model.accentLane) return 0;
                                 for (int i = 1; i < 12; ++i) if (lanes[i] == model.lane) return i;
                                 return 1; },
                        [this] (int i) { if (model.trackModes()) { model.track808 = i + 1; return; }
                                         model.accentLane = i == 0; if (i > 0) model.lane = lanes[i]; });
        inst.learnable (MidiLearn::panel808Inst);

        // CLEAR (STEP NO. / PRE-SCALE, OM p. 15-18, 23): en modo CLEAR borra el patrón con la rejilla de PRE-SCALE; en 1st /
        // 2nd PART arma STEP NO. (con el ratón no se puede mantener una tecla y pulsar otra: queda encendida hasta la tecla
        // de paso o hasta pulsarla otra vez). Actúa sobre la memoria de la 808
        auto& stepNo = key (27, 141.5f, 18, 11, juce::Colour (0xffc8322a), "CLEAR (STEP NO. / PRE-SCALE), on the 808 memory. CLEAR mode: "
                            "clears the pattern (A, B, or both at AB) to 16 steps at the PRE-SCALE grid. 1st / 2nd PART: sets the "
                            "PRE-SCALE grid on the pattern without erasing it (PRE-SCALE SET) and lights; the next step key sets the "
                            "length of that part (STEP NO.). Press again to cancel. A and B always share grid and length.");
        stepNo.lit = [this] { return model.stepNo808; };
        stepNo.named ("CLEAR");
        stepNo.onPress = [this] (juce::ModifierKeys)
        {
            if (model.mode808 == 4) { model.confirmClearTrack808(); return; } // TRACK CLEAR
            if (! model.memoryShown())
            {
                if (model.notify)
                    model.notify ("No 808 memory", "CLEAR, STEP NO. and PRE-SCALE act on the 808 rhythm memories. Choose one with "
                                  "keys 1-12 in PLAY (the rhythms of the Pattern list are edited in Edit Rhythms...).");
                return;
            }
            if (model.mode808 == 5) model.confirmClear808();
            else if (model.mode808 <= 1) // PRE-SCALE SET al pulsar; queda encendida para STEP NO. con la tecla siguiente
            {
                if (! model.stepNo808) model.preScaleSet808();
                model.stepNo808 = ! model.stepNo808;
            }
            else if (model.notify)
                model.notify ("CLEAR", "Turn the mode to CLEAR to clear the pattern, or to 1st / 2nd PART to set its length "
                              "(CLEAR, then the key of the last step).");
        };
        auto& trackClear = key (190, 144, 60, 10, juce::Colours::transparentBlack, "TRACK CLEAR: in COMPOSE, clears the rhythm track "
                                "chosen with INSTRUMENT/TRACK (the same as the CLEAR key in COMPOSE).");
        trackClear.named ("TRACK CLEAR");
        trackClear.onPress = [this] (juce::ModifierKeys)
        {
            if (model.mode808 == 4) model.confirmClearTrack808();
            else if (model.notify) model.notify ("TRACK CLEAR", "Turn the mode to COMPOSE and choose the track with INSTRUMENT/TRACK.");
        };
        trackClear.caption = "TRACK CLEAR";
        trackClear.captionPx = 6.5f;
        trackClear.captionColour = print;
        trackClear.frame = juce::Colours::transparentBlack;

        // MEASURES / AUTO FILL IN (d808Measures)
        auto& measures = knob ("d808Measures", 196, 212, 13, "Measures");
        measures.skirt = juce::Colour (0xff1d1d1d);
        measures.arc = orange;

        // TEMPO (escala 0-10 impresa; el valor en BPM, en la burbuja y el tooltip) y FINE (d808Fine, ±1 retén del TEMPO)
        auto& tempo = knob ("drumTempo", 70, 228, 26, "Tempo");
        tempo.ticks = false;
        tempo.skirt = juce::Colour (0xff1a1a1a);
        tempo.cap = juce::Colour (0xff262626);
        tempo.pointer = orange;
        tempo.arc = orange;
        auto& fine = knob ("d808Fine", 134, 260, 11, "Fine");
        fine.skirt = juce::Colour (0xff1a1a1a);
        fine.arc = orange;

        // Columnas de instrumento: ACCENT LEVEL = drumAccent, SD SNAPPY = drumSnappy; el resto, parámetros planeados (§10.2)
        for (int i = 0; i < 12; ++i)
        {
            const auto& col = columns()[(size_t) i];
            const auto cx = cx0 + (float) i * cw + cw * 0.5f;
            for (size_t k = 0; k < col.knobs.size(); ++k)
            {
                const auto [label, id] = col.knobs[k];
                const auto y = 60.0f + 50.0f * (float) k;
                const auto isLevel = juce::String (label) == "LEVEL";
                auto& c = juce::String (id).isNotEmpty()
                              ? knob (id, cx, y, 11, juce::String (col.name) + " " + label,
                                      juce::String (col.name) + " " + label + ": " + paramTooltip (model.koni.apvts, id))
                              : plannedKnob (cx, y, 11, DkLook::planned (juce::String (col.name) + " " + label));
                c.skirt = juce::Colour (0xff151515);
                c.cap = isLevel ? juce::Colour (0xfff08a3c) : juce::Colour (0xfff2f2ee);
                c.pointer = juce::Colour (0xff1a1a1a);
                c.arc = orange;
            }
            if (col.alt != nullptr) // conmutador tom/conga, RS/CL, CP/MA (d808*Sel): qué sonido toca la pista
            {
                auto& sw = make (K::lever, col.sel, juce::String (col.name) + " / " + col.alt, {}, cx, 187, 8.0f, 11.0f);
                sw.w = 8.0f;
                sw.h = 14.0f;
                sw.thumb = juce::Colour (0xffcfcfca);
                sw.slot = juce::Colour (0xff1a1a1a);
            }
        }

        // MASTER VOLUME = outputGain del preset
        auto& master = knob ("outputGain", 1090, 258, 14, "Master Volume");
        master.skirt = juce::Colour (0xff151515);
        master.arc = orange;

        // Banda de pasos
        constexpr float by = 296.0f;
        auto& basic = make (K::lever, "d808BasicVar", "Basic Variation", {}, 91, by + 32, 29.0f, 10.0f);
        basic.w = 50.0f;
        basic.h = 12.0f;
        basic.horizontal = true;
        auto& start = key (84, by + 127, 120, 62, yellow, "START / STOP: stops the rhythm (Pattern and + Pattern to Off) and starts "
                           "it again with the same rhythms. With Sync on, the host transport also starts and stops it.");
        start.caption = "START";
        start.caption2 = "STOP";
        start.captionPx = 10.0f;
        start.frame = yellowEdge;
        start.named ("START"); // en el aparato, también el pedal START/STOP (OM p. 8)
        start.onPress = [this] (juce::ModifierKeys) { model.startStop(); };
        auto& preScale = lever (192, by + 46, 12, 48, false, 4, "PRE-SCALE (UI only, as on the 808: it acts when CLEAR is pressed, in CLEAR mode or in 1st / 2nd PART): "
                                "1 = 3 steps per beat (eighth triplets), 2 = 6 (sixteenth triplets), 3 = 4 (sixteenths), 4 = 8 "
                                "(thirty-seconds). Default: 3.");
        preScale.bindState (4, [this] { return model.preScale808; }, [this] (int i) { model.preScale808 = i; });
        preScale.learnable (MidiLearn::panel808PreScale);
        addSteps (DkSteps::Style::keys808, 232, by + 76, 15.0f * 49.4f + 40.0f, 92);
        auto& ifVar = make (K::lever, "d808IfVar", "I/F Variation", {}, 1052, by + 34, 19.0f, 10.0f);
        ifVar.w = 30.0f;
        ifVar.h = 12.0f;
        ifVar.horizontal = true;
        auto& tap = key (1067, by + 123, 50, 46, yellow, "TAP. PLAY / MANUAL PLAY with an 808 memory: stopped, it sets the intro (the "
                         "INTRO/FILL IN key blinks; TAP again cancels it); running, the INTRO/FILL IN pattern plays at the end of "
                         "the measure. 1st / 2nd PART running: writes the selected instrument on the running step (tap "
                         "programming). Otherwise it plays the selected instrument.");
        tap.caption = "TAP";
        tap.frame = yellowEdge;
        tap.plays ([this] { return model.tapSound808(); });
        tap.named ("TAP");
        tap.onPress = [this] (juce::ModifierKeys)
        {
            if (model.tapIsFill808()) { model.tap808(); return; }
            model.tap (true);
            // 1st / 2nd PART en marcha: escribe el instrumento elegido en el paso que suena (OM p. 14, "Tap programming")
            if (model.mode808 <= 1 && model.running808() && model.memoryShown()) model.tapWrite();
        };
        tap.onRelease = [this] { if (! model.tapIsFill808()) model.tap (false); };

        // Teclas visibles con sombra en reposo (la pierden al hundirse); las zonas transparentes, no
        for (auto* ch : getChildren())
            if (auto* c = dynamic_cast<DkControl*> (ch); c != nullptr && c->kind == K::key && c->fill.getAlpha() > 0)
                c->shadow = true;
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        using namespace Tr808Look;
        const auto dimPrint = print.withAlpha (0.35f);
        box (g, 0, 0, designW, designH, panel, 3.0f);
        outline (g, 0, 0, designW, designH, juce::Colour (0xff202020), 2.0f, 3.0f);

        // Columna izquierda
        outline (g, 10, 30, 226, 124, juce::Colour (0xffc8c8c0), 0.8f);
        text (g, 70, 42, "PATTERN WRITE", 6.5f, print); // 6,5 (8,5 en pantalla): a 7,5 se salía del recuadro
        text (g, 190, 42, "INSTRUMENT-SELECT", 6.5f, print);
        text (g, 190, 51, "RHYTHM TRACK", 6.0f, orange);
        for (int i = 0; i < 12; ++i) // aro de pistas 1-12 del selector INSTRUMENT/TRACK
            DkLook::text (g, polar (190, 98, 39, -165.0f + 30.0f * (float) i).translated (0.0f, 2.0f * s), juce::String (i + 1),
                          5.5f, orange, false, 0, s);
        text (g, 40, 141, "STEP NO. / PRE-SCALE", 6.5f, print, true, -1);
        text (g, 196, 176, "MEASURES", 7.5f, print);
        text (g, 196, 185, "AUTO FILL IN", 7.5f, print);
        text (g, 174, 232, "MAN.", 6.5f, print, false, 1);
        text (g, 218, 232, "16", 6.5f, print, false, -1);
        text (g, 70, 172, "TEMPO", 9.0f, print);
        {
            juce::Path ring, dashed;
            ring.addEllipse (juce::Rectangle<float> (70.0f * s, 70.0f * s).withCentre (d (70, 228)));
            const float dash[] = { 1.2f * s, 3.8f * s };
            juce::PathStrokeType (4.0f * s).createDashedStroke (dashed, ring, dash, 2);
            g.setColour (juce::Colour (0xffd8d8d0).withAlpha (0.7f));
            g.fillPath (dashed);
            for (int i = 0; i <= 10; ++i)
                DkLook::text (g, polar (70, 228, 44, -135.0f + 27.0f * (float) i).translated (0.0f, 3.0f * s), juce::String (i), 7.0f, print, true, 0, s);
        }
        text (g, 134, 236, "FINE", 8.0f, print);
        text (g, 116, 284, "SLOW", 6.5f, print, false);
        text (g, 152, 284, "FAST", 6.5f, print, false);

        // Columnas de instrumento
        for (int i = 0; i < 12; ++i)
        {
            const auto& col = columns()[(size_t) i];
            const auto x = cx0 + (float) i * cw, cx = x + cw * 0.5f;
            line (g, x, 34, x, 226, separator, 1.2f);
            for (size_t k = 0; k < col.knobs.size(); ++k)
            {
                const auto planned = juce::String (col.knobs[k].second).isEmpty();
                text (g, cx, 42.0f + 50.0f * (float) k, col.knobs[k].first, 7.5f, planned ? dimPrint : print);
            }
            if (col.alt != nullptr)
            {
                box (g, x + 5, 160, cw - 10, 15, cream, 1.0f);
                text (g, cx, 171, col.alt, 7.5f, creamInk);
            }
            box (g, x + 3, 200, cw - 6, 18, cream, 1.0f);
            text (g, cx, 213, col.name, 8.0f, creamInk);
        }
        line (g, cx0 + 12.0f * cw, 34, cx0 + 12.0f * cw, 226, separator, 1.2f);
        // Serigrafía de marca y modelo, medida en la foto de la S/N 051969 (TR-808/Panel; zona de instrumentos x 462-1440 px de
        // la foto = cx0..cx0 + 12 cw, factor 0,834; y: LEVEL 697 px = 42, cajas 990 px = 218, factor 0,60):
        // "Roland" alineado a la derecha de la última columna, con una línea fina debajo de lado a lado; "Rhythm Composer"
        // (x 560-834) y "TR-808" (x 846-920) en la misma base, la línea naranja debajo (x 244-920) y "Computer Controlled"
        // alineado con el final de TR-808. Texto plano sin el logotipo; tamaños >= 14 px para que silkPx no los altere
        text (g, cx0 + 12.0f * cw - 2.0f, 26, "Roland", 20.0f, orange, true, 1);
        line (g, cx0, 32, cx0 + 12.0f * cw, 32, separator, 1.0f);
        text (g, 834, 256, "Rhythm Composer", 27.0f, orange, false, 1);
        text (g, 846, 256, "TR-808", 18.0f, orange, true, -1);
        line (g, cx0 + 2.0f, 264, 920, 264, orange, 1.2f);
        text (g, 920, 281, "Computer Controlled", 14.0f, print, false, 1);
        text (g, 1090, 226, "MASTER", 7.5f, print);
        text (g, 1090, 235, "VOLUME", 7.5f, print);
        text (g, 1074, 282, "MIN", 6.5f, print, false);
        text (g, 1106, 282, "MAX", 6.5f, print, false);

        // Banda de pasos
        constexpr float by = 296.0f, kx = 232.0f, kp = 49.4f, kw = 40.0f;
        box (g, 8, by, designW - 16, designH - by - 8, band, 3.0f);
        outline (g, 8, by, designW - 16, designH - by - 8, juce::Colour (0xff3a3a3a), 1.0f, 3.0f);
        box (g, 16, by + 8, 150, 60, bar);
        const auto ink = juce::Colour (0xff222222);
        text (g, 91, by + 20, "BASIC-VARIATION", 7.5f, ink);
        text (g, 66, by + 50, "A", 7.0f, ink);
        text (g, 91, by + 50, "AB", 7.0f, ink);
        text (g, 116, by + 50, "B", 7.0f, ink);
        // LED A / B: parado, la variación que sonará primero; en marcha, la que suena (OM p. 6, 12-13)
        const auto basicAb = basicLedAb808();
        led (g, 78, by + 60, basicAb == 0, 2.6f);
        led (g, 104, by + 60, basicAb == 1, 2.6f);
        text (g, 196, by + 16, "PRE-SCALE", 7.5f, juce::Colours::white);
        for (int i = 0; i < 4; ++i)
            text (g, 206, by + 30 + 12.0f * (float) i, juce::String (i + 1), 7.0f, juce::Colours::white, false, -1);
        // Barras de valor de nota del aparato (decorativas)
        for (int b = 0; b < 4; ++b)
        {
            box (g, kx - 4, by + 10 + 15.0f * (float) b, 15.0f * kp + kw + 8, 11, bar.withAlpha (0.45f));
            const auto n = b < 2 ? 16 : 8;
            const auto pitch = b < 2 ? kp : kp * 2.0f;
            for (int k = 0; k < n; ++k)
                text (g, kx + 6 + (float) k * pitch, by + 19 + 15.0f * (float) b, DkLook::utf8 ("\xe2\x99\xaa"), 8.5f,
                      juce::Colour (0xff222222).withAlpha (0.35f), false, -1);
        }
        // 1st / 2nd PART: mitad de un ritmo de 32 pasos que muestran las teclas
        const auto part = model.shownPart (true);
        text (g, 210, by + 92, "STEP NO.", 7.0f, juce::Colours::white, true, 1);
        led (g, 196, by + 112, part == 0, 2.6f);
        text (g, 206, by + 115, "1st", 6.5f, juce::Colours::white, false, -1);
        led (g, 196, by + 134, part == 1, 2.6f);
        text (g, 206, by + 137, "2nd", 6.5f, juce::Colours::white, false, -1);
        text (g, 196, by + 150, "PART", 6.5f, juce::Colours::white);
        // Números de BASIC RHYTHM e INTRO/FILL IN bajo las teclas
        box (g, kx - 4, by + 172, 11.0f * kp + kw + 8, 22, bar);
        box (g, kx + 12.0f * kp - 4, by + 172, 3.0f * kp + kw + 8, 22, bar);
        for (int i = 0; i < 16; ++i)
            text (g, kx + (float) i * kp + kw * 0.5f, by + 188, juce::String (i < 12 ? i + 1 : i - 11), 12.0f, juce::Colour (0xff222222), false);
        text (g, kx - 8, by + 188, "BASIC RHYTHM " + DkLook::utf8 ("\xe2\x96\xba"), 7.5f, juce::Colours::white, true, 1);
        text (g, kx + 15.0f * kp + kw + 10, by + 188, DkLook::utf8 ("\xe2\x97\x84") + " INTRO/FILL IN", 7.5f, juce::Colours::white, true, -1);
        // I/F-VARIATION y TAP
        constexpr float rx = 1030.0f;
        box (g, rx, by + 8, 74, 58, bar);
        text (g, rx + 37, by + 20, "I/F-VARIATION", 7.0f, ink);
        text (g, rx + 26, by + 52, "A", 7.0f, ink);
        text (g, rx + 48, by + 52, "B", 7.0f, ink);
        text (g, rx + 37, by + 84, "INTRO SET", 7.0f, juce::Colours::white);
        text (g, rx + 37, by + 93, "FILL IN TRIGGER", 6.5f, juce::Colours::white);
    }

private:
    // LED de BASIC VARIATION encendido: 0 A, 1 B. En marcha, la del último compás BASIC que sonó; parado, la que sonará
    // primero (A en A y AB, B en B)
    int basicLedAb808() const
    {
        const auto ab = model.koni.get808BasicAb();
        if (model.running808() && ab >= 0) return ab;
        return model.param808 ("d808BasicVar") == 2 ? 1 : 0;
    }

    struct Column { const char* name; const char* alt; std::vector<std::pair<const char*, const char*>> knobs; const char* sel = nullptr; };
    static constexpr float cx0 = 242.0f, cw = 68.0f;
    inline static const DrumSlot lanes[12] { DrumSlot::BD, DrumSlot::BD, DrumSlot::SD, DrumSlot::LT, DrumSlot::MT, DrumSlot::HT,
                                             DrumSlot::RS, DrumSlot::CP, DrumSlot::CB, DrumSlot::CY, DrumSlot::OH, DrumSlot::CH }; // [0] = AC

    // Las 12 columnas del aparato en su orden, con sus perillas: rótulo y parámetro ("" = planeado, §10.2)
    static const std::vector<Column>& columns()
    {
        static const std::vector<Column> list {
            { "ACCENT", nullptr, { { "LEVEL", "drumAccent" } } },
            { "BASS DRUM", nullptr, { { "LEVEL", "d808BdLevel" }, { "TONE", "d808BdTone" }, { "DECAY", "d808BdDecay" } } },
            { "SNARE DRUM", nullptr, { { "LEVEL", "d808SdLevel" }, { "TONE", "d808SdTone" }, { "SNAPPY", "d808SdSnappy" } } },
            { "LOW TOM", "LOW CONGA", { { "LEVEL", "d808LtLevel" }, { "TUNING", "d808LtTune" } }, "d808LtSel" },
            { "MID TOM", "MID CONGA", { { "LEVEL", "d808MtLevel" }, { "TUNING", "d808MtTune" } }, "d808MtSel" },
            { "HI TOM", "HI CONGA", { { "LEVEL", "d808HtLevel" }, { "TUNING", "d808HtTune" } }, "d808HtSel" },
            { "RIM SHOT", "CLAVES", { { "LEVEL", "d808RsLevel" } }, "d808RsSel" },
            { "HAND CLAP", "MARACAS", { { "LEVEL", "d808CpLevel" } }, "d808CpSel" },
            { "COW BELL", nullptr, { { "LEVEL", "d808CbLevel" } } },
            { "CYMBAL", nullptr, { { "LEVEL", "d808CyLevel" }, { "TONE", "d808CyTone" }, { "DECAY", "d808CyDecay" } } },
            { "OPEN HIHAT", nullptr, { { "LEVEL", "d808OhLevel" }, { "DECAY", "d808OhDecay" } } },
            { "CLS'D HIHAT", nullptr, { { "LEVEL", "d808ChLevel" } } },
        };
        return list;
    }

    juce::int64 decor() const override { return model.shownPart (true) + 4 * basicLedAb808(); }
};

//==============================================================================
// TR-606 (maqueta v2, User/Drum Machine/TR-606/Panel/gen_mockup.py; foto Panel/wikimedia-roland-tr-606.jpg estirada de 2,02 : 1
// a 2,4 : 1): panel gris plata con los rótulos de las tomas traseras arriba, los seis mandos de nivel entre "Roland" y el
// nombre del modelo, TEMPO, TRACK/INSTRUMENT, MODE y VOLUME; banda inferior oscura con CLEAR/RESET, RUN/STOP, SCALE,
// FUNCTION, las 16 teclas SELECTOR en 4 bloques con las filas de valores de nota, LAST STEP y BAR, PATTERN GROUP y
// WRITE/NEXT. Panel de 1200 px. Los rótulos de la maqueta están en px de pantalla: se pasan divididos por 1,3 (silkPx)
namespace Tr606Look
{
    inline const juce::Colour panel { 0xffcfcec7 }, strip { 0xffbdbcb4 }, ink { 0xff1c1c1c }, ink2 { 0xff4a4a46 }, band { 0xff141512 },
                              plate { 0xffbdbcb5 }, plateEdge { 0xff8d8c85 }, key { 0xff6e6a5c }, keyEdge { 0xff2e2c25 },
                              red { 0xffe0442a }, light { 0xffe8e8e0 }, boxEdge { 0xff9a9a92 }, note { 0xffecebe4 };
    // Cuerpo que pasar a DkLook::text para que en pantalla mida px (los de 14 o más no se escalan)
    inline float px (float shown) { return shown < 18.2f ? shown / 1.3f : shown; }
}

struct Tr606Face : DkFace
{
    explicit Tr606Face (DkModel& m) : DkFace (m, 1200.0f, "TR-606")
    {
        using namespace Tr606Look;
        const auto silver = [] (DkControl& c)
        {
            c.skirt = juce::Colour (0xff5b5f5d);
            c.cap = juce::Colour (0xffd9dcd8);
            c.pointer = juce::Colour (0xff202020);
            c.arc = juce::Colour (0xffd8742a);
            c.tick = ink2;
            return &c;
        };
        // Los seis mandos de nivel (los únicos mandos de sonido del 606): una perilla para los dos toms y otra para los charles
        static const std::pair<const char*, const char*> levels[6] { { "ACCENT", "d606Accent" }, { "BASS DRUM", "d606BdLevel" },
                                                                      { "SNARE DRUM", "d606SdLevel" }, { "L.H.TOM", "d606TomLevel" },
                                                                      { "CYMBAL", "d606CyLevel" }, { "O.C.HIHAT", "d606HatLevel" } };
        for (int i = 0; i < 6; ++i)
            silver (knob (levels[i].second, levelX (i), 66, 20, levels[i].first));
        silver (knob ("drumTempo", 180, 182, 32, "Tempo"));
        silver (knob ("outputGain", 1060, 182, 32, "Volume"));

        const auto rotaryLook = [] (DkControl& c)
        {
            c.r = 30.0f;
            c.skirt = juce::Colour (0xff3d3f3e);
            c.cap = juce::Colour (0xffd9dbd8);
            c.pointer = juce::Colour (0xffc42a20);
            c.labelColour = c.selColour = juce::Colours::transparentBlack; // rótulos dibujados por la cara (recuadros numerados)
        };
        // TRACK/INSTRUMENT: instrumento que escriben las teclas en PATTERN WRITE (AC = acento); pista en los modos TRACK
        auto& inst = make (K::rotary, {}, "Track/Instrument", "TRACK/INSTRUMENT (UI only). PATTERN WRITE: the instrument the step keys "
                           "and TAP write (AC: the accent of the step). TRACK WRITE / TRACK PLAY: the track, 1-8 (tracks 1-7 hold 64 "
                           "bars, track 8 holds 256).", 368, 186, 36, 36);
        rotaryLook (inst);
        static const char* instNames[8] { "AC (Track 1)", "BD (Track 2)", "SD (Track 3)", "LT (Track 4)", "HT (Track 5)",
                                          "CY (Track 6)", "OH (Track 7)", "CH (Track 8)" };
        for (int i = 0; i < 8; ++i)
            inst.positions.push_back ({ instAngle (i), instNames[i], 0 });
        inst.bindState (8, [this] { return model.inst606; }, [this] (int i) { model.setInst606 (i); });
        inst.learnable (MidiLearn::panel606Inst);

        auto& mode = make (K::rotary, {}, "Mode", "MODE (UI only). PATTERN PLAY: RUN/STOP plays the chosen pattern or chain (keys "
                           "choose it; a change waits for the end of the bar); WRITE/NEXT is STEP RESET. PATTERN WRITE: stopped, the "
                           "keys choose the pattern to write; running, they write the steps of the selected instrument, TAP writes "
                           "in real time, FUNCTION stores SCALE and, with a key, the last step. TRACK WRITE: choose a pattern while "
                           "running and press WRITE/NEXT to write it in the bar and go to the next (PATTERN GROUP / CLEAR before it "
                           "mark the D.S. / D.C. bar). TRACK PLAY: plays the track from the bar shown; WRITE/NEXT jumps to the D.S. "
                           "bar.", 548, 186, 36, 36);
        rotaryLook (mode);
        static const char* modeNames[4] { "TRACK WRITE", "TRACK PLAY", "PATTERN PLAY", "PATTERN WRITE" };
        for (int i = 0; i < 4; ++i)
            mode.positions.push_back ({ modeAngle (i), modeNames[i], 0 });
        mode.bindState (4, [this] { return model.mode606; }, [this] (int i) { model.setMode606 (i); });
        mode.learnable (MidiLearn::panel606Mode);

        const auto bandKey = [&] (float x, float y, float w, float h, const juce::String& tip) -> DkControl&
        {
            auto& k = key (x, y, w, h, Tr606Look::key, tip);
            k.frame = keyEdge;
            return k;
        };
        auto& clear = bandKey (77, by + 69, 42, 26, "CLEAR/RESET (D.C. / BAR RESET / PATTERN CLEAR). PATTERN WRITE stopped: lights; "
                               "the next SELECTOR key clears that pattern (SCALE and last step stay); Shift-click on a later key of the "
                               "same block of four clears the chain from the selected pattern. PATTERN WRITE running: clears "
                               "the selected instrument (AC: the accents). TRACK modes stopped: back to bar 1 (BAR RESET); after "
                               "FUNCTION, shows the D.C. bar. TRACK WRITE running: marks the bar that WRITE/NEXT writes next as the "
                               "D.C. bar (the track starts again after it).");
        clear.lit = [this] { return model.clear606 || model.pendingMark606 == 2; };
        clear.named ("CLEAR");
        clear.onPress = [this] (juce::ModifierKeys) { model.pressClear606(); };
        auto& run = bandKey (77, by + 158, 86, 52, "RUN/STOP: starts and stops the rhythm. PATTERN modes and TRACK WRITE: the chosen "
                             "pattern or chain (TRACK WRITE starts with the pattern of the bar shown, if it has one). TRACK PLAY: the "
                             "track from the bar shown. With Sync on, the host transport also starts and stops it.");
        run.named ("RUN");
        run.onPress = [this] (juce::ModifierKeys) { model.runStop606(); };
        auto& scale = lever (167, by + 50, 14, 80, false, 4, "SCALE (UI only, as on the 606): steps per quarter note. 1 = 4 "
                             "(sixteenths), 2 = 8 (thirty-seconds), 3 = 3 (eighth triplets), 4 = 6 (sixteenth triplets). It is "
                             "stored in the pattern when FUNCTION is pressed in PATTERN WRITE while running. Default: 1.");
        scale.bindState (4, [this] { return 3 - model.scale606; }, [this] (int i) { model.scale606 = 3 - i; });
        scale.learnable (MidiLearn::panel606Scale);
        scale.slot = juce::Colour (0xff050505);
        scale.thumb = juce::Colour (0xffc9c8c0);
        auto& function = bandKey (167, by + 152, 22, 40, "FUNCTION (lights until the next key; on the 606 it is held). PATTERN WRITE "
                                  "running: stores SCALE in the pattern and shows the beats; the next SELECTOR key sets the last step. "
                                  "TRACK modes stopped: the SELECTOR keys enter a bar number (BAR row: 1-9, 0, 100, 200; 115 = 100, "
                                  "1, 5), DEL / INS delete or insert the bar (TRACK WRITE), PATTERN GROUP / CLEAR show the D.S. / "
                                  "D.C. bar. Press again to finish.");
        function.lit = [this] { return model.function606; };
        function.named ("FUNCTION");
        function.onPress = [this] (juce::ModifierKeys) { model.pressFunction606(); };
        addSteps (DkSteps::Style::keys606, 214.25f, by + 96, 16.0f * 53.5f, 70);
        auto& group = bandKey (rx + 57, by + 76, 42, 20, "PATTERN GROUP (segno). Stopped: group I or II of the 16 SELECTOR keys. "
                               "TRACK WRITE running: marks the bar that WRITE/NEXT writes next as the D.S. bar. TRACK PLAY: the "
                               "group comes from the track. After FUNCTION in the TRACK modes: shows the D.S. bar.");
        group.lit = [this] { return model.pendingMark606 == 1; };
        group.named ("PATTERN GROUP");
        group.onPress = [this] (juce::ModifierKeys) { model.pressGroup606(); };
        auto& tap = bandKey (rx + 57, by + 152, 82, 48, "WRITE/NEXT (D.S. / TAP / STEP RESET). PATTERN WRITE running: writes the "
                             "selected instrument on the running step (TAP). PATTERN PLAY running: back to the first step of the "
                             "pattern (STEP RESET). TRACK modes stopped: next bar. TRACK WRITE running: writes the pattern or chain "
                             "that plays in the bar shown and goes on to the next. TRACK PLAY running: jumps to the D.S. bar at the "
                             "end of the bar.");
        tap.named ("WRITE/NEXT");
        tap.onPress = [this] (juce::ModifierKeys) { model.pressTap606(); };
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        using namespace Tr606Look;
        box (g, 0, 0, designW, designH, panel, 4.0f);
        outline (g, 0, 0, designW, designH, juce::Colour (0xff77766f), 2.0f, 4.0f);
        box (g, 4, 4, designW - 8, 40, strip.withAlpha (0.6f), 3.0f);

        // Rótulos de las tomas traseras, impresos arriba (no son mandos)
        const auto up = DkLook::utf8 ("\xe2\x96\xb2");
        text (g, 30, 16, up, px (8), ink2, true, -1);
        text (g, 30, 31, "RUN/STOP (DP-2)", px (8.5f), ink2, true, -1);
        text (g, 150, 31, "INPUT", px (8.5f), ink2);
        text (g, 178, 31, up, px (8), ink2);
        text (g, 208, 31, "OUTPUT", px (8.5f), ink2);
        line (g, 150, 22, 150, 18, ink2, 0.9f);
        line (g, 150, 18, 208, 18, ink2, 0.9f);
        line (g, 208, 18, 208, 22, ink2, 0.9f);
        text (g, 262, 16, up, px (8), ink2);
        text (g, 262, 31, "SYNC", px (8.5f), ink2);
        text (g, 890, 14, up + " LT", px (8), ink2);
        text (g, 930, 14, up + " HT", px (8), ink2);
        text (g, 910, 31, "TRIGGER OUT", px (8.5f), ink2);
        for (const auto& [x, t] : { std::pair<float, const char*> { 995.0f, "HEADPHONE" }, { 1068.0f, "OUTPUT" }, { 1140.0f, "DC 9V" } })
        {
            text (g, x, 15, up, px (8), ink2);
            text (g, x, 31, t, px (8.5f), ink2);
        }
        line (g, 308, 12, 308, 104, juce::Colour (0xff55544e), 1.5f);
        line (g, 862, 12, 862, 104, juce::Colour (0xff55544e), 1.5f);

        // Marca y modelo en texto plano (sin logotipos), en su sitio de la foto: "Roland" arriba a la izquierda; "TR-606" y
        // "Computer Controlled" a la derecha de MODE, con la raya entre los dos
        text (g, 150, 80, "Roland", 34.0f, ink, true);
        static const char* levelNames[6] { "ACCENT", "BASS DRUM", "SNARE DRUM", "L.H.TOM", "CYMBAL", "O.C.HIHAT" };
        for (int i = 0; i < 6; ++i)
            text (g, levelX (i), 24, levelNames[i], px (10), ink);
        line (g, 4, 108, designW - 4, 108, juce::Colour (0xffa9a8a0), 1.5f);
        text (g, 880, 190, "TR-606", 34.0f, ink, false);
        line (g, 770, 202, 990, 202, ink, 1.6f);
        text (g, 880, 224, "Computer Controlled", 20.0f, ink, false);

        // TEMPO y VOLUME (POWER SW: el interruptor del mando, sin función en software)
        text (g, 180, 128, "TEMPO", px (11), ink);
        text (g, 140, 240, "SLOW", px (8.5f), ink);
        text (g, 222, 240, "FAST", px (8.5f), ink);
        text (g, 1060, 128, "VOLUME", px (11), ink);
        text (g, 1030, 240, "POWER SW", px (8.5f), ink.withAlpha (0.45f), true, 1);
        text (g, 1044, 240, "OFF", px (8), ink.withAlpha (0.45f));
        text (g, 1104, 240, "MAX", px (8), ink);

        // TRACK/INSTRUMENT: número en recuadro negro pegado al mando y nombre por fuera, como la serigrafía. Rojo: la posición
        // elegida (el nombre en PATTERN; el número, que es la pista, en los modos TRACK)
        box (g, 286, 120, 50, 15, ink, 1.0f);
        text (g, 311, 132, "TRACK", px (10.5f), panel);
        text (g, 390, 132, "INSTRUMENT", px (10.5f), ink);
        static const char* instShort[8] { "AC", "BD", "SD", "LT", "HT", "CY", "OH", "CH" };
        const auto tracks = model.trackMode606();
        for (int i = 0; i < 8; ++i)
        {
            const auto a = juce::degreesToRadians (instAngle (i));
            const auto x = 368.0f + 52.0f * std::sin (a), y = 186.0f - 52.0f * std::cos (a);
            const auto left = i < 4, sel = i == model.inst606;
            const auto bx = left ? x - 12.0f : x + 1.0f;
            box (g, bx, y - 6, 11, 11, sel && tracks ? red : ink, 1.0f);
            text (g, bx + 5.5f, y + 3.5f, juce::String (i + 1), px (8.5f), panel);
            text (g, left ? x - 15.0f : x + 15.0f, y + 4, instShort[i], px (9.5f), sel && ! tracks ? red : ink, true, left ? 1 : -1);
        }

        // MODE: WRITE / PLAY de TRACK en recuadro negro, los de PATTERN en negro; llaves TRACK / PATTERN
        text (g, 548, 132, "MODE", px (11), ink);
        std::array<juce::Point<float>, 4> at;
        for (int i = 0; i < 4; ++i)
        {
            const auto a = juce::degreesToRadians (modeAngle (i));
            at[(size_t) i] = { 548.0f + 40.0f * std::sin (a), 186.0f - 40.0f * std::cos (a) };
            const auto [x, y] = std::pair<float, float> { at[(size_t) i].x, at[(size_t) i].y };
            const auto sel = i == model.mode606;
            g.setColour (ink);
            g.fillEllipse (juce::Rectangle<float> (4.0f * s, 4.0f * s).withCentre (d (x + 2.0f, y)));
            const auto name = i == 0 || i == 3 ? "WRITE" : "PLAY";
            if (i <= 1)
            {
                const auto w = i == 0 ? 44.0f : 36.0f;
                box (g, x + 7, y - 8, w, 13, sel ? red : ink, 1.0f);
                text (g, x + 7 + w * 0.5f, y + 2, name, px (9.5f), panel);
            }
            else
                text (g, x + 8, y + 4, name, px (9.5f), sel ? red : ink, true, -1);
        }
        {
            const auto [p1, p2, p3, p4] = at;
            const auto bx = juce::jmax (p1.x, p2.x) + 56.0f, my = (p1.y + p2.y) * 0.5f;
            line (g, p1.x + 52, p1.y, bx, p1.y, ink, 1.2f);
            line (g, bx, p1.y, bx, p2.y, ink, 1.2f);
            line (g, p2.x + 44, p2.y, bx, p2.y, ink, 1.2f);
            line (g, bx, my, bx + 8, my, ink, 1.2f);
            box (g, bx + 9, my - 7, 44, 13, ink, 1.0f);
            text (g, bx + 31, my + 3, "TRACK", px (9.5f), panel);
            const auto bx2 = juce::jmax (p3.x, p4.x) + 54.0f, my2 = (p3.y + p4.y) * 0.5f;
            line (g, p3.x + 40, p3.y, bx2, p3.y, ink, 1.2f);
            line (g, bx2, p3.y, bx2, p4.y, ink, 1.2f);
            line (g, p4.x + 50, p4.y, bx2, p4.y, ink, 1.2f);
            line (g, bx2, my2, bx2 + 8, my2, ink, 1.2f);
            text (g, bx2 + 11, my2 + 4, "PATTERN", px (9.5f), ink, true, -1);
        }

        // Banda inferior
        box (g, 10, by, designW - 20, designH - by - 10, band, 3.0f);
        outline (g, 10, by, designW - 20, designH - by - 10, juce::Colours::black, 1.5f, 3.0f);
        // D.C. / BAR RESET / PATTERN CLEAR
        outline (g, 18, by + 8, 118, 84, boxEdge, 1.0f);
        outline (g, 26, by + 16, 34, 16, light, 1.0f, 1.0f);
        text (g, 43, by + 28, "D.C.", px (10), light);
        outline (g, 64, by + 16, 64, 16, light, 1.0f, 1.0f);
        text (g, 96, by + 28, "BAR RESET", px (8.5f), light);
        text (g, 77, by + 48, "PATTERN CLEAR", px (9.5f), light);
        // RUN/STOP y el LED RUN / BATTERY (en marcha; el aviso de pilas no se emula)
        outline (g, 18, by + 98, 118, 132, boxEdge, 1.0f);
        text (g, 56, by + 118, "RUN", px (8.5f), light, true, 1);
        led (g, 68, by + 114, model.running606(), 3.6f);
        text (g, 78, by + 118, "BATTERY", px (8.5f), light, true, -1);
        text (g, 77, by + 206, "RUN/STOP", px (10), light);
        // SCALE (1 abajo) y FUNCTION
        for (int i = 0; i < 4; ++i)
            text (g, 152, by + 22 + 19.0f * (float) i, juce::String (4 - i) + DkLook::utf8 ("\xe2\x80\xa2"), px (9), light, true, 1);
        text (g, 167, by + 104, "SCALE", px (9.5f), light);
        text (g, 167, by + 124, "FUNCTION", px (9), light);

        // Filas de valores de nota (SCALE 4, 3, 2, 1 de arriba abajo): (pasos por negra, nota dibujada cada n pasos)
        const auto nx0 = kcx (0) - kp * 0.5f + 4.0f, nx1 = kcx (15) + kp * 0.5f - 4.0f;
        static constexpr int rows[4][3] { { 4, 6, 2 }, { 3, 3, 1 }, { 2, 8, 8 }, { 1, 4, 4 } };
        for (int r = 0; r < 4; ++r)
        {
            const auto [sc, per, every] = std::array<int, 3> { rows[r][0], rows[r][1], rows[r][2] };
            const auto y = by + 10.0f + 20.0f * (float) r;
            box (g, nx0, y, nx1 - nx0, 17, juce::Colour (0xff050505), 0.0f);
            outline (g, nx0, y, nx1 - nx0, 17, juce::Colour (0xff3a3a3a), 0.8f, 0.0f);
            for (int q = per; q < 16; q += per)
                line (g, kcx (q) - kp * 0.5f, y, kcx (q) - kp * 0.5f, y + 17, juce::Colour (0xffd8d8d0), 1.0f);
            const auto sym = DkLook::utf8 (sc >= 3 ? "\xe2\x99\xaa" : "\xe2\x99\xa9");
            for (int k = 0; k < 16; k += every)
                text (g, kcx (k) - 10, y + 14, sym, px (13), note, false, -1);
            if (sc >= 3) // ligadura de tresillo sobre cada negra
                for (int q = 0; q < 16; q += per)
                    line (g, kcx (q) - 2, y + 4, kcx (juce::jmin (15, sc == 3 ? q + per - 1 : q + 4)) - 2, y + 4, note, 0.8f);
        }
        // Placas de los 4 bloques de teclas (bloques de encadenado)
        for (int b = 0; b < 4; ++b)
        {
            const auto x0 = kcx (b * 4) - kp * 0.5f + 2.0f;
            box (g, x0, by + 92, kp * 4.0f - 4.0f, 74, plate, 1.0f);
            outline (g, x0, by + 92, kp * 4.0f - 4.0f, 74, plateEdge, 1.0f, 1.0f);
        }
        // LAST STEP (rojo) y BAR (1-9, 0, 100, 200, dos barras, DEL, INS)
        box (g, nx0, by + 170, nx1 - nx0, 18, juce::Colour (0xff050505), 0.0f);
        {
            juce::Path arrow;
            const auto x = kcx (0) - 74.0f;
            arrow.startNewSubPath (d (x, by + 171));
            arrow.lineTo (d (x + 58, by + 171));
            arrow.lineTo (d (x + 66, by + 179));
            arrow.lineTo (d (x + 58, by + 187));
            arrow.lineTo (d (x, by + 187));
            arrow.closeSubPath();
            g.setColour (red);
            g.strokePath (arrow, juce::PathStrokeType (1.2f * s));
            text (g, kcx (0) - 48, by + 183, "LAST STEP", px (9), red);
        }
        for (int i = 0; i < 16; ++i)
            text (g, kcx (i), by + 184, juce::String (i + 1), px (10.5f), red);
        box (g, nx0, by + 191, nx1 - nx0, 24, plate, 1.0f);
        outline (g, nx0, by + 191, nx1 - nx0, 24, plateEdge, 1.0f, 1.0f);
        {
            juce::Path arrow;
            const auto x = kcx (0) - 74.0f;
            arrow.startNewSubPath (d (x, by + 195));
            arrow.lineTo (d (x + 50, by + 195));
            arrow.lineTo (d (x + 58, by + 203));
            arrow.lineTo (d (x + 50, by + 211));
            arrow.lineTo (d (x, by + 211));
            arrow.closeSubPath();
            g.setColour (juce::Colour (0xff050505));
            g.fillPath (arrow);
            text (g, kcx (0) - 52, by + 207, "BAR", px (9), light);
        }
        static const char* bars[16] { "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "100", "200", "/", "/", "DEL", "INS" };
        for (int i = 0; i < 16; ++i)
        {
            const auto w = juce::String (bars[i]).length() <= 1 ? 22.0f : 30.0f;
            box (g, kcx (i) - w * 0.5f, by + 195, w, 16, juce::Colour (0xff050505), 2.0f);
            text (g, kcx (i), by + 207, bars[i], px (juce::String (bars[i]).length() < 3 ? 10.0f : 9.0f), juce::Colour (0xfff0f0ea));
        }

        // PATTERN GROUP (segno) con los LED I / II
        outline (g, rx, by + 8, 114, 84, boxEdge, 1.0f);
        outline (g, rx + 42, by + 14, 30, 16, light, 1.0f, 1.0f);
        segno (g, rx + 57, by + 22);
        const auto group = model.shownGroup606();
        text (g, rx + 30, by + 45, "I", px (10), light);
        led (g, rx + 42, by + 41, group == 0, 3.6f);
        led (g, rx + 74, by + 41, group == 1, 3.6f);
        text (g, rx + 86, by + 45, "II", px (10), light);
        text (g, rx + 57, by + 60, "PATTERN GROUP", px (9), light);
        // D.S. y WRITE/NEXT (TAP / STEP RESET)
        outline (g, rx, by + 98, 114, 132, boxEdge, 1.0f);
        outline (g, rx + 40, by + 106, 34, 16, light, 1.0f, 1.0f);
        text (g, rx + 57, by + 118, "D.S.", px (10), light);
        outline (g, rx + 14, by + 182, 86, 16, light, 1.0f, 1.0f);
        text (g, rx + 57, by + 194, "WRITE/NEXT", px (9), light);
        text (g, rx + 57, by + 210, "TAP", px (9.5f), light);
        text (g, rx + 57, by + 222, "STEP RESET", px (9), light);
    }

private:
    static constexpr float by = 252.0f, rx = 1066.0f, kp = 53.5f;
    static float kcx (int i) { return 241.0f + kp * (float) i; }
    static float levelX (int i) { return 348.0f + 89.3f * (float) i; }
    // Ángulos de las posiciones (grados, 0 = 12 en punto), medidos en la maqueta
    static float instAngle (int i) { static constexpr float a[8] { -125, -98, -68, -32, 32, 68, 98, 125 }; return a[juce::jlimit (0, 7, i)]; }
    static float modeAngle (int i) { static constexpr float a[4] { 38, 64, 104, 132 }; return a[juce::jlimit (0, 3, i)]; }

    // Signo de segno dibujado (la fuente de los rótulos no tiene el carácter U+1D10B): S con raya diagonal y dos puntos
    void segno (juce::Graphics& g, float x, float y) const
    {
        using namespace Tr606Look;
        text (g, x, y + 5, "S", px (12), light, false);
        line (g, x - 5, y + 5, x + 5, y - 5, light, 1.0f);
        g.setColour (light);
        for (const auto dx : { -5.0f, 5.0f })
            g.fillEllipse (juce::Rectangle<float> (2.2f * s, 2.2f * s).withCentre (d (x + dx, y + (dx < 0 ? -1.5f : 1.5f))));
    }

    juce::int64 decor() const override
    {
        return (juce::int64) model.mode606 | (juce::int64) model.inst606 << 2 | (juce::int64) model.shownGroup606() << 5
             | (juce::int64) (model.running606() ? 1 : 0) << 6;
    }
};

//==============================================================================
// TR-909 (maqueta TR-909/Panel/gen_mockup.py, aprobada): geometría en mm del panel medida por LEM (ref/web/lemus-ro-drums-
// 909/docs/panel.md), llevada a px de diseño con x = (mm - 33)·2,92 e y = 30 + (mm - 95)·2,62 (escala no uniforme, como la
// 808: la franja de logotipos, y < 95 mm, no se dibuja). Panel de 1204 px. Fila de instrumentos con sus 27 perillas
// (TOTAL ACCENT = drumAccent), fila central (START, STOP/CONT, MEAS/TEMPO, TEMPO, teclas de memoria, ENTER, VOLUME) y la
// sección de pasos (LAST STEP... SHIFT, barras de escala, 16 teclas, leyendas). Lo que depende de la memoria de patrones
// del 909 (TRACK / PATTERN PLAY, BANK, SHIFT, LAST STEP, SCALE, SHUFFLE/FLAM...) aún no existe: dibujado al 35 % y con su
// explicación. Rótulos en px de pantalla de la maqueta: se pasan divididos por 1,3 (silkPx)
namespace Tr909Look
{
    inline const juce::Colour panel { 0xffe6e3d9 }, dark { 0xff4b505b }, white { 0xfff2f0ea }, orange { 0xffee7f32 },
                              obox { 0xfff0883a }, display { 0xff4a141b }, led { 0xffff2a1e }, ledOff { 0xff4a0a10 },
                              ivory { 0xfff1e6c6 }, smallKey { 0xff77726f }, smallC { 0xff7e6a62 }, smallPlain { 0xffada292 },
                              hole { 0xff141414 }, cheek { 0xff6c6650 }, capSide { 0xffa6a194 }, capTop { 0xffdcd8cc },
                              selected { 0xffd8301e };
    inline float px (float shown) { return shown < 18.2f ? shown / 1.3f : shown; }
    inline float X (float mm) { return (mm - 33.0f) * 2.92f; }
    inline float Y (float mm) { return 30.0f + (mm - 95.0f) * 2.62f; }
}

struct Tr909Face : DkFace
{
    explicit Tr909Face (DkModel& m) : DkFace (m, 1204.0f, "TR-909")
    {
        using namespace Tr909Look;
        const auto look = [] (DkControl& c) -> DkControl&
        {
            c.skirt = juce::Colour (0xff2a2826);
            c.cap = juce::Colour (0xff46443f);
            c.pointer = orange;
            c.arc = orange;
            c.tick = dark;
            c.capRing = false;
            return c;
        };
        // Fila de instrumentos: (parámetro, x mm, y mm, nombre de la burbuja); las voces de ROM se atenúan sin ROM
        struct K { const char* id; float x, y; const char* name; bool rom; };
        static const K knobs[27] {
            { "drumAccent", 53.07f, 139.82f, "Total Accent", false },
            { "d909BdTune", 83.23f, 119.93f, "BD Tune", false },   { "d909BdLevel", 104.27f, 119.93f, "BD Level", false },
            { "d909BdAttack", 83.22f, 139.82f, "BD Attack", false }, { "d909BdDecay", 104.27f, 139.82f, "BD Decay", false },
            { "d909SdTune", 129.31f, 119.93f, "SD Tune", false },  { "d909SdLevel", 150.30f, 119.93f, "SD Level", false },
            { "d909SdTone", 129.30f, 139.82f, "SD Tone", false },  { "d909SdSnappy", 150.31f, 139.82f, "SD Snappy", false },
            { "d909LtTune", 175.34f, 119.93f, "LT Tune", false },  { "d909LtLevel", 196.35f, 119.93f, "LT Level", false },
            { "d909LtDecay", 175.36f, 139.82f, "LT Decay", false },
            { "d909MtTune", 221.31f, 119.93f, "MT Tune", false },  { "d909MtLevel", 242.32f, 119.93f, "MT Level", false },
            { "d909MtDecay", 221.33f, 139.82f, "MT Decay", false },
            { "d909HtTune", 267.28f, 119.93f, "HT Tune", false },  { "d909HtLevel", 288.28f, 119.93f, "HT Level", false },
            { "d909HtDecay", 267.26f, 139.82f, "HT Decay", false },
            { "d909RsLevel", 313.23f, 119.93f, "RS Level", false }, { "d909HcLevel", 334.25f, 119.93f, "HC Level", false },
            { "d909HhLevel", 380.24f, 119.93f, "HH Level", true }, { "d909ChDecay", 359.28f, 139.82f, "CH Decay", true },
            { "d909OhDecay", 380.25f, 139.82f, "OH Decay", true },
            { "d909CrLevel", 405.35f, 119.93f, "Crash Level", true }, { "d909RdLevel", 426.46f, 119.93f, "Ride Level", true },
            { "d909CrTune", 405.34f, 139.82f, "Crash Tune", true }, { "d909RdTune", 426.47f, 139.82f, "Ride Tune", true } };
        for (const auto& k : knobs)
        {
            auto& c = look (knob (k.id, X (k.x), Y (k.y), 13.5f, k.name));
            if (k.rom)
                c.dimmed = [this] { return romCount == 0; }; // sin ROM, esas voces callan (Help.h lo dice en el tooltip)
        }
        look (knob ("drumTempo", X (160.30f), Y (178.66f), 27.0f, "Tempo"));
        look (knob ("outputGain", X (425.46f), Y (178.66f), 27.0f, "Volume"));

        // START y STOP/CONT: teclas color marfil. Tocan la memoria del 909 (PATTERN PLAY o TRACK PLAY)
        const auto bigW = 18.85f * 2.92f - 6.0f, bigH = 19.0f * 2.62f - 6.0f;
        auto& start = key (X (50.52f), Y (178.90f), bigW, bigH, ivory, "START: plays the selected pattern (PATTERN PLAY) or track "
                           "(TRACK PLAY) from its beginning. Running, it does nothing.");
        start.frame = hole;
        start.named ("START");
        start.onPress = [this] (juce::ModifierKeys) { model.startKey909(); };
        auto& stop = key (X (75.60f), Y (178.94f), bigW, bigH, ivory, "STOP/CONT: stops; pressed again, it continues from where it "
                          "stopped.");
        stop.frame = hole;
        stop.named ("STOP/CONT");
        stop.onPress = [this] (juce::ModifierKeys) { model.stopCont909(); };

        // Teclas pequeñas: las dibuja paint (con su LED); aquí, una zona transparente con el tooltip y, si actúa, la pulsación
        const juce::String later = " Not active yet: it comes with the next steps of the 909 sequencer (pattern and track write).";
        for (int n = 1; n <= 4; ++n)
            zone (193.58f + 12.0f * (float) (n - 1), 173.61f, 24, 24, "TRACK PLAY " + juce::String (n) + ": selects track " + juce::String (n)
                  + " of the bank (I or II) at its first measure; START plays it to its end (with CYCLE, again and again). "
                    "In TRACK PLAY the step keys play their instrument (Manual Play). SHIFT + this key: TRACK WRITE of the "
                    "track (its LED blinks): PATTERN 1-3 and a step key choose a pattern (Ctrl + click on a later key: a block), "
                    "ENTER writes it in the measure on the display and goes to the next. FWD / BACK move along the measures; "
                    "SHIFT + number + ENTER goes to a measure; SHIFT + DEL / INS / COPY edit them; AVAILABLE MEAS shows the "
                    "measures left of the bank's 896. START plays the chosen pattern while you write.")
                .named ("TRACK " + juce::String (n))
                .onPress = [this, n] (juce::ModifierKeys mods) { model.track909Key (n, mods.isShiftDown()); };
        for (int gk = 0; gk < 3; ++gk)
            zone (247.41f + 12.0f * (float) gk, 173.61f, 24, 24, "PATTERN PLAY group " + juce::String (gk + 1) + ": the step keys then "
                  "choose one of its 16 patterns (click the first and Ctrl + click the last to play a block of them in turn). "
                  "SHIFT + this key: PATTERN WRITE of the group (its LED blinks). Stopped, a step key chooses the pattern to write "
                  "(CLEAR + key clears it); START plays it alone, over and over, and the step keys write the selected "
                  "instrument. During COPY, the group of the source pattern.")
                .named ("PATTERN GROUP " + juce::String (gk + 1))
                .onPress = [this, gk] (juce::ModifierKeys mods) { model.group909Key (gk, mods.isShiftDown()); };
        zone (283.41f, 173.61f, 24, 24, juce::String ("EXT INST (with SHIFT, in pattern write: external instruments over MIDI).") + later).makeInert();
        zone (301.33f, 173.61f, 24, 24, "TEMPO (click: held until the next key): in TRACK PLAY, MEAS/TEMPO shows the tempo instead of "
                                        "the measure. Tempo memory: TEMPO, then ENTER stores the tempo in the selected track; TEMPO, "
                                        "then a TRACK key selects that track at its stored tempo (the TEMPO knob changes it again). "
                                        "SHIFT + TEMPO, in PATTERN WRITE stopped: STEP write mode (its LED lights in pattern write).")
            .named ("TEMPO")
            .onPress = [this] (juce::ModifierKeys mods) { model.tempo909Key (mods.isShiftDown()); };
        zone (313.33f, 173.61f, 24, 24, "BACK: in TRACK WRITE, the previous measure. SHIFT + BACK, in PATTERN WRITE stopped: TAP write "
                                        "mode (its LED lights instead of TEMPO). Then START, and the step keys write their instrument "
                                        "in real time at the nearest step: the left key of BD, SD, a tom or the closed hi-hat with "
                                        "accent, the right one without (Shift + click on 13 or 14: open hi-hat). CYCLE/GUIDE plays a "
                                        "rim shot on every beat; CLEAR + a key erases that instrument. TOTAL ACCENT is written in "
                                        "step mode only.")
            .named ("BACK")
            .onPress = [this] (juce::ModifierKeys mods) { model.back909Key (mods.isShiftDown()); };
        zone (325.33f, 173.61f, 24, 24, "FWD: in TRACK WRITE, the next measure (up to the one after the last, where bars are added); "
                                        "the pattern of that measure is selected and its key lights. SHIFT + this key: BANK I (its "
                                        "LED lights).")
            .named ("FWD")
            .onPress = [this] (juce::ModifierKeys mods) { model.bank909Key (0, mods.isShiftDown()); };
        zone (337.33f, 173.61f, 24, 24, "AVAILABLE MEAS: in TRACK WRITE, the display shows how many of the bank's 896 measures are "
                                        "left (held on the TR-909; here until the next click). SHIFT + this key: BANK II (its LED "
                                        "lights).")
            .named ("AVAILABLE MEAS")
            .onPress = [this] (juce::ModifierKeys mods) { model.bank909Key (1, mods.isShiftDown()); };
        zone (351.24f, 173.61f, 24, 24, "CYCLE: in TRACK PLAY, the track starts again at its end (LED lit); click again to stop at "
                                        "the end. GUIDE: in TAP WRITE, a rim shot on every beat, louder on the first of the bar "
                                        "(not written). SHIFT + this key: LAST MEAS, in TRACK WRITE the last measure as the number "
                                        "(ENTER goes to it; after SHIFT + DEL, deletes up to the end).")
            .named ("CYCLE")
            .onPress = [this] (juce::ModifierKeys mods) { model.cycle909Key (mods.isShiftDown()); };
        zone (363.24f, 173.61f, 24, 24, "TAPE SYNC (SHIFT: TEMPO MODE, internal / MIDI / DIN sync). No use in software: KoniSynth "
                                        "follows the host tempo and transport with Sync.").makeInert();
        auto& enter = zone (386.15f, 178.63f, bigW + 6.0f, bigH + 6.0f, "CARTRIDGE/ENTER. INSTRUMENT SELECT, then ENTER: the step keys "
                            "write TOTAL ACCENT. In COPY, ENTER copies the chosen source pattern over the selected one. TRACK PLAY: "
                            "TEMPO, then ENTER stores the tempo in the track; SHIFT, the measure number (keys 1-9, 0), then ENTER "
                            "recalls that measure, and STOP/CONT plays the track from it. TRACK WRITE: ENTER writes the chosen "
                            "pattern (a block, or the whole chain of a chained pattern) in the measure on the display and goes on; "
                            "with SHIFT it ends a measure number or SHIFT + DEL (number or LAST MEAS), INS, COPY (first, ENTER, "
                            "last, ENTER). The display shows 0 when the bank's memory is full. The M-64C cartridge has no use in "
                            "software.");
        enter.named ("ENTER");
        enter.onPress = [this] (juce::ModifierKeys) { model.enter909(); };

        // Botones de función: en el aparato se mantienen pulsados con la tecla; con el ratón quedan a la espera de la tecla
        const juce::String held = " On the TR-909 you hold it while pressing the key; here a click arms it (lit) until the key, "
                                  "and another click cancels it.";
        zone (45.65f, 206.89f, 24, 24, "LAST STEP + step key: length of the pattern being written, 1-16 steps (PATTERN WRITE, "
                                       "running). The key of the last step lights while it waits. Steps cut off are lost (the "
                                       "original keeps them in its memory)." + held)
            .named ("LAST STEP")
            .onPress = [this] (juce::ModifierKeys) { model.holdKey909 (1); };
        zone (60.69f, 206.89f, 24, 24, "SCALE (PATTERN WRITE, running): 16th notes -> 32nd notes -> 8th triplets -> 16th triplets, "
                                       "with the last step at 16, 16, 12 and 12. The LED by the note bars shows the scale.")
            .named ("SCALE")
            .onPress = [this] (juce::ModifierKeys) { model.scaleKey909(); };
        zone (45.65f, 224.94f, 24, 24, "SHUFFLE/FLAM (PATTERN WRITE, running): the keys of its two values light (shuffle 1-7, flam "
                                       "9-16); then key 1-7 sets the shuffle (1 = none, 7 = most; 16th and 32nd scales only) and "
                                       "key 9-16 the flam interval (longer towards 16)." + held)
            .named ("SHUFFLE/FLAM")
            .onPress = [this] (juce::ModifierKeys) { model.holdKey909 (2); };
        zone (60.69f, 224.94f, 24, 24, "CLEAR + step key (PATTERN WRITE, stopped): clears that pattern (every instrument, TOTAL "
                                       "ACCENT, length, scale, shuffle and flam) at once, as on the TR-909, and selects it. In TAP "
                                       "WRITE, running: CLEAR + an instrument's key erases it (the left key its accented hits, the "
                                       "right key the normal ones)." + held)
            .named ("CLEAR")
            .onPress = [this] (juce::ModifierKeys) { model.holdKey909 (3); };
        auto& instSelect = zone (45.65f, 243.00f, 24, 24, "INSTRUMENT SELECT: its LED lights; the next step key chooses the instrument "
                             "that the keys write (the boxes under the keys), ENTER chooses TOTAL ACCENT. Shift + click on one of "
                             "the two keys of BD, SD or a tom: flam write (both keys at once on the original); on key 13 or 14: "
                             "open hi-hat. Click again to cancel.");
        instSelect.named ("INSTRUMENT SELECT");
        instSelect.onPress = [this] (juce::ModifierKeys) { model.select909 = ! model.select909; };
        zone (60.69f, 243.00f, 24, 24, "SHIFT: second functions (orange boxes, and the white legends 0-9, COPY, INS, DEL, SAVE, "
                                       "VERIFY, LOAD under the keys). With the mouse it stays on until the next key (lit); "
                                       "Shift + click on a key does the same. SHIFT + PATTERN 1-3: PATTERN WRITE; SHIFT + TRACK "
                                       "1-4: TRACK WRITE; SHIFT + TEMPO / BACK: STEP / TAP write mode; SHIFT + FWD / AVAILABLE "
                                       "MEAS: BANK I / II. In PATTERN WRITE, SHIFT + key 11 (COPY: then BANK, PATTERN and a step "
                                       "key choose the source, and ENTER copies it over the selected pattern). In the TRACK modes, "
                                       "keys 1-9, 0 type a measure number for ENTER; in TRACK WRITE, keys 11-13 COPY, INS and DEL.")
            .named ("SHIFT")
            .onPress = [this] (juce::ModifierKeys) { model.shift909 = ! model.shift909; model.recall909 = 0; };

        addSteps (DkSteps::Style::keys909, X (82.28f) - DkSteps::kp909 * 0.5f, Y (242.85f) - DkSteps::kh909 * 0.5f - 2.0f,
                  16.0f * DkSteps::kp909, DkSteps::kh909 + 4.0f);
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        using namespace Tr909Look;
        box (g, 0, 0, designW, designH, panel, 3.0f);
        box (g, 0, 0, 5, designH, cheek, 0.0f);
        box (g, designW - 5, 0, 5, designH, cheek, 0.0f);

        // Marca y modelo en texto plano (sin logotipos)
        text (g, X (36), 21, "Roland", 15.0f, juce::Colour (0xffe8812a), true, -1);
        text (g, X (36) + 62, 22, "TR-909", 25.0f, dark, true, -1);
        text (g, X (438), 21, "RHYTHM COMPOSER", 15.0f, dark, true, 1);
        if (romCount < 3) // aviso de la ROM de charles y platillos (añadido de KoniSynth: el aparato las lleva dentro)
            text (g, X (237), 19, romCount == 0 ? juce::String ("Hi-hat and cymbals: ROM not found (side panel: Locate...)")
                                                : "Hi-hat and cymbals: " + juce::String (romCount) + " of 3 ROMs found",
                  px (8), juce::Colour (0xffa0522d), true, 0);

        // Fila de instrumentos: barras de cabecera, divisorias y rótulos de las perillas
        struct H { const char* name; float a, b; };
        static const H heads[9] { { "TOTAL  ACCENT", 36.46f, 70.17f }, { "BASS DRUM", 71.16f, 116.17f }, { "SNARE DRUM", 117.27f, 162.14f },
                                  { "LOW TOM", 163.15f, 208.18f }, { "MID TOM", 209.24f, 254.21f }, { "HI TOM", 255.32f, 300.18f },
                                  { "RIM SHOT  HAND CLAP", 301.33f, 346.25f }, { "HI HAT", 347.37f, 392.08f }, { "CYMBAL", 393.33f, 439.32f } };
        for (const auto& h : heads)
        {
            box (g, X (h.a), Y (97.38f), X (h.b) - X (h.a), Y (102.90f) - Y (97.38f), dark, 0.8f);
            text (g, (X (h.a) + X (h.b)) * 0.5f, Y (100.19f) + 3.2f, h.name, px (8.2f), orange, true, 0);
        }
        for (const auto xd : { 35.26f, 70.70f, 116.78f, 162.78f, 208.78f, 254.78f, 300.78f, 346.78f, 392.78f, 440.73f })
            line (g, X (xd), Y (103.3f), X (xd), Y (152.9f), dark, 1.1f);
        struct L { const char* t; float x, y; };
        static const L labels[] { { "TUNE", 83.23f, 119.93f }, { "LEVEL", 104.27f, 119.93f }, { "ATTACK", 83.22f, 139.82f },
                                  { "DECAY", 104.27f, 139.82f }, { "TUNE", 129.31f, 119.93f }, { "LEVEL", 150.30f, 119.93f },
                                  { "TONE", 129.30f, 139.82f }, { "SNAPPY", 150.31f, 139.82f }, { "TUNE", 175.34f, 119.93f },
                                  { "LEVEL", 196.35f, 119.93f }, { "DECAY", 175.36f, 139.82f }, { "TUNE", 221.31f, 119.93f },
                                  { "LEVEL", 242.32f, 119.93f }, { "DECAY", 221.33f, 139.82f }, { "TUNE", 267.28f, 119.93f },
                                  { "LEVEL", 288.28f, 119.93f }, { "DECAY", 267.26f, 139.82f }, { "LEVEL", 313.23f, 119.93f },
                                  { "LEVEL", 334.25f, 119.93f }, { "LEVEL", 380.24f, 119.93f }, { "CH DECAY", 359.28f, 139.82f },
                                  { "OH DECAY", 380.25f, 139.82f }, { "LEVEL", 405.35f, 119.93f }, { "LEVEL", 426.46f, 119.93f },
                                  { "CRASH  TUNE", 405.34f, 139.82f }, { "RIDE  TUNE", 426.47f, 139.82f } };
        for (const auto& l : labels)
            text (g, X (l.x), Y (l.y) - 23.0f, l.t, px (7.4f), dark, true, 0);

        // Fila central: START, STOP/CONT, MEAS/TEMPO (el tempo, 3 dígitos de 7 segmentos), TEMPO
        text (g, X (50.28f), Y (163.73f) + 3, "START", px (8.5f), dark, true, 0);
        text (g, X (75.21f), Y (163.59f) + 3, "STOP/CONT", px (8.5f), dark, true, 0);
        text (g, X (115.35f), Y (163.31f) + 3, "MEAS/TEMPO", px (8.5f), dark, true, 0);
        {
            const auto x0 = X (115.69f - 19.94f), x1 = X (115.69f + 19.94f), y0 = Y (178.75f - 9.87f), y1 = Y (178.75f + 9.87f);
            box (g, x0, y0, x1 - x0, y1 - y0, display, 1.0f);
            const auto bpm = juce::jlimit (0, 999, tempoShown);
            const auto cx = (x0 + x1) * 0.5f, dw = 20.0f, gap = 10.0f, dh = 32.0f, top = (y0 + y1) * 0.5f - dh * 0.5f;
            for (int i = 0; i < 3; ++i)
            {
                const auto digit = i == 0 ? (bpm >= 100 ? bpm / 100 : -1) : i == 1 ? (bpm >= 10 ? bpm / 10 % 10 : -1) : bpm % 10;
                sevenSeg (g, cx - 1.5f * dw - gap + (float) i * (dw + gap), top, dw, dh, digit);
            }
        }
        text (g, X (160.35f), Y (160.51f) + 3, "TEMPO", px (8.5f), dark, true, 0);
        text (g, X (147.52f), Y (192.76f) + 3, "SLOW", px (7.5f), dark, true, 0);
        text (g, X (172.82f), Y (192.76f) + 3, "FAST", px (7.5f), dark, true, 0);

        // Teclas de la memoria y sus rótulos (LED: modo y pista o grupo elegidos, banco, CYCLE; las que aún no actúan, al 35 %)
        text (g, X (211.40f), Y (163.45f) + 3, "TRACK PLAY", px (7.5f), dark, true, 0);
        text (g, X (259.25f), Y (163.46f) + 3, "PATTERN PLAY", px (7.5f), dark, true, 0);
        int n = 1;
        for (const auto xm : { 193.58f, 205.58f, 217.58f, 229.58f })
        {
            const auto chosen = (model.track909 - 1) % 4 == n - 1;
            smallButton (g, xm, 173.61f, chosen && (model.mode909 == 1 || (model.mode909 == 3 && Knob::blinkOn())) ? 1 : 0, 1.0f);
            text (g, X (xm), Y (181.5f) + 3, juce::String (n++), px (7), dark, true, 0);
        }
        n = 1;
        for (const auto xm : { 247.41f, 259.41f, 271.41f })
        {
            // PATTERN PLAY: LED fijo; PATTERN WRITE: parpadea (OM p. 9); COPY: el grupo del origen, parpadeando
            const auto group = model.copy909 ? model.copyGroup909 : model.group909;
            const auto on = model.mode909 != 1 && group == n - 1
                            && (((model.mode909 == 0 || model.mode909 == 3) && ! model.copy909) || Knob::blinkOn());
            smallButton (g, xm, 173.61f, on ? 1 : 0, 1.0f);
            text (g, X (xm), Y (181.5f) + 3, juce::String (n++), px (7), dark, true, 0);
        }
        smallButton (g, 283.41f, 173.61f, 0, 0.35f);
        struct M { float x; const char* top; const char* top2; const char* bottom; };
        static const M memKeys[6] { { 301.33f, "TEMPO", nullptr, "STEP" }, { 313.33f, "BACK", nullptr, "TAP" }, { 325.33f, "FWD", nullptr, "I" },
                                    { 337.33f, "AVAILABLE", "MEAS", "II" }, { 351.24f, "CYCLE", "/ GUIDE", nullptr },
                                    { 363.24f, "TAPE", "SYNC", nullptr } };
        for (const auto& k : memKeys)
        {
            const auto bank = model.copy909 ? model.copyBank909 : model.bank909; // COPY: el banco del origen
            // TEMPO: el tempo en el visor, o STEP en PATTERN WRITE; BACK: TAP en PATTERN WRITE (Lemus sequencer.md §2);
            // CYCLE/GUIDE: la guía en TAP WRITE, si no CYCLE
            const auto patternWrite = model.mode909 == 2, tapMode = patternWrite && model.tap909;
            const auto lit = (k.x == 301.33f && ((model.showTempo909 && (model.mode909 == 1 || model.mode909 == 3)) || (patternWrite && ! model.tap909)))
                          || (k.x == 313.33f && tapMode) || (k.x == 325.33f && bank == 0) || (k.x == 337.33f && bank == 1)
                          || (k.x == 351.24f && (tapMode ? model.guide909 : model.koni.get909Cycle()));
            const auto active = k.x != 363.24f;
            smallButton (g, k.x, 173.61f, lit ? 1 : 0, active ? 1.0f : 0.35f);
            if (k.top2 != nullptr)
            {
                text (g, X (k.x), Y (161.0f) + 3, k.top, px (6.2f), dark, true, 0);
                text (g, X (k.x), Y (163.6f) + 3, k.top2, px (6.2f), dark, true, 0);
            }
            else
                text (g, X (k.x), Y (163.45f) + 3, k.top, px (7), dark, true, 0);
            if (k.bottom != nullptr)
                text (g, X (k.x), Y (181.5f) + 3, k.bottom, px (juce::String (k.bottom).startsWith ("I") ? 8.0f : 7.0f), dark, true, 0);
        }
        struct O { const char* a; const char* b; float x0, x1; };
        static const O oboxes[7] { { "TRACK  WRITE", nullptr, 188.59f, 234.37f }, { "PATTERN WRITE", nullptr, 242.46f, 276.30f },
                                   { "EXT", "INST", 278.29f, 288.37f }, { "PATTERN WRITE", "MODE", 296.36f, 318.23f },
                                   { "BANK", nullptr, 320.30f, 342.24f }, { "LAST", "MEAS", 346.27f, 356.26f },
                                   { "TEMPO", "MODE", 358.21f, 368.29f } };
        for (const auto& o : oboxes)
        {
            box (g, X (o.x0), Y (184.60f), X (o.x1) - X (o.x0), Y (191.07f) - Y (184.60f), obox, 0.5f);
            const auto cx = (X (o.x0) + X (o.x1)) * 0.5f;
            if (o.b == nullptr)
                text (g, cx, Y (187.85f) + 2.6f, o.a, px (6.8f), dark, true, 0);
            else
            {
                text (g, cx, Y (186.6f) + 2.4f, o.a, px (5.6f), dark, true, 0);
                text (g, cx, Y (189.2f) + 2.4f, o.b, px (5.6f), dark, true, 0);
            }
        }
        // CARTRIDGE/ENTER (tecla gris con su LED, apagado: sin cartucho) y VOLUME
        text (g, X (386.4f), Y (161.0f) + 3, "CARTRIDGE", px (7.5f), dark, true, 0);
        text (g, X (386.4f), Y (163.6f) + 3, "/ENTER", px (7.5f), dark, true, 0);
        bigKey (g, 386.15f, 178.63f, false);
        text (g, X (386.4f), Y (192.3f) + 3, "TOTAL ACCENT", px (6.8f), model.accentLane ? selected : dark, true, 0);
        text (g, X (425.5f), Y (160.5f) + 3, "VOLUME", px (8.5f), dark, true, 0);
        text (g, X (412.5f), Y (192.76f) + 3, "MIN", px (7.5f), dark, true, 0);
        text (g, X (438.5f), Y (192.76f) + 3, "MAX", px (7.5f), dark, true, 0);

        // Caja de las seis teclas (LAST STEP ... SHIFT)
        {
            juce::Path p;
            p.startNewSubPath (d (X (67.59f), Y (195.71f)));
            p.lineTo (d (X (35.49f), Y (195.71f)));
            p.lineTo (d (X (35.49f), Y (268.48f)));
            p.lineTo (d (X (68.57f), Y (268.48f)));
            p.lineTo (d (X (68.57f), Y (225.40f)));
            g.setColour (dark);
            g.strokePath (p, juce::PathStrokeType (1.1f * s));
        }
        // Sin LED en el aparato: encendidas mientras esperan su tecla (con el ratón, en lugar de mantenerlas pulsadas)
        const auto writing = model.writing909();
        smallButton (g, 45.65f, 206.89f, model.hold909 == 1 ? 1 : -1, writing ? 1.0f : 0.35f);  // LAST STEP
        smallButton (g, 60.69f, 206.89f, -1, writing ? 1.0f : 0.35f);                          // SCALE
        smallButton (g, 45.65f, 224.94f, model.hold909 == 2 ? 1 : -1, writing ? 1.0f : 0.35f);  // SHUFFLE/FLAM
        smallButton (g, 60.69f, 224.94f, model.hold909 == 3 ? 1 : -1,                           // CLEAR
                     model.mode909 == 2 && (! model.running909() || model.tap909) ? 1.0f : 0.35f);
        smallButton (g, 45.65f, 243.00f, model.select909 ? 1 : 0, 1.0f); // INSTRUMENT SELECT: LED mientras espera la tecla
        smallButton (g, 60.69f, 243.00f, model.shift909 ? 1 : -1, 1.0f); // SHIFT (sin LED; encendida mientras queda pulsada con el ratón)
        const auto legend = [&] (float xm, float ym, const char* a, const char* b)
        {
            text (g, X (xm), Y (ym + 7.6f) + 2.5f, a, px (6.2f), dark, true, 0);
            if (b != nullptr) text (g, X (xm), Y (ym + 10.1f) + 2.5f, b, px (6.2f), dark, true, 0);
        };
        legend (45.65f, 206.89f, "LAST STEP", nullptr);
        legend (60.69f, 206.89f, "SCALE", nullptr);
        legend (45.65f, 224.94f, "SHUFFLE", "/FLAM");
        legend (60.69f, 224.94f, "CLEAR", nullptr);
        legend (45.65f, 243.00f, "INSTRUMENT", "SELECT");
        box (g, X (55.84f), Y (249.01f), X (65.27f) - X (55.84f), Y (253.42f) - Y (249.01f), obox, 0.4f);
        text (g, X (60.69f), Y (251.2f) + 2.5f, "SHIFT", px (6.5f), dark, true, 0);

        // Barras de escala (de arriba abajo: fusas, tresillos de semicorchea, tresillos de corchea, semicorcheas) con su
        // LED: el de la escala del ritmo Pattern (pasos por negra 8, 6, 3 o 4)
        static const std::vector<std::pair<float, float>> bars[4] {
            { { 68.22f, 208.26f }, { 209.22f, 346.29f }, { 347.48f, 439.16f } },
            { { 68.23f, 139.31f }, { 140.30f, 208.33f }, { 209.22f, 277.14f }, { 278.24f, 346.23f }, { 347.58f, 439.17f } },
            { { 68.22f, 254.24f }, { 255.38f, 439.25f } },
            { { 68.32f, 162.28f }, { 163.23f, 254.26f }, { 255.35f, 346.07f }, { 347.29f, 439.23f } } };
        static constexpr float rowsY[4][2] { { 195.31f, 201.80f }, { 202.86f, 209.38f }, { 210.39f, 216.92f }, { 217.88f, 224.42f } };
        static const std::vector<int> beats[4] { { 1, 7, 13 }, { 1, 4, 7, 10, 13, 16 }, { 1, 9 }, { 1, 5, 9, 13 } };
        const auto spb = model.stepsPerBeat();
        const auto litRow = spb == 8 ? 0 : spb == 6 ? 1 : spb == 3 ? 2 : 3;
        for (int r = 0; r < 4; ++r)
        {
            const auto y0 = rowsY[r][0], y1 = rowsY[r][1];
            for (const auto& [s0, s1] : bars[r])
                box (g, X (s0), Y (y0), X (s1) - X (s0), Y (y1) - Y (y0), dark, 0.3f);
            const auto note = DkLook::utf8 (r < 2 ? "\xe2\x99\xaa" : "\xe2\x99\xa9");
            for (const auto st : beats[r])
                text (g, X (82.28f + 23.0f * (float) (st - 1)) - 6.0f, Y ((y0 + y1) * 0.5f) + 3.5f, note, px (9), white, false, 0);
            led (g, X (73.1f), Y ((y0 + y1) * 0.5f), r == litRow, 3.4f, led909(), ledOff);
        }

        // Teclas de paso: rayas, números, leyendas de SHIFT y recuadros de instrumento (el elegido, en rojo)
        line (g, X (80.25f), Y (226.51f), X (222.25f), Y (226.51f), dark, 1.0f);
        line (g, X (264.25f), Y (226.51f), X (429.25f), Y (226.51f), dark, 1.0f);
        for (const auto xd : { 116.78f, 162.78f, 208.78f, 254.78f, 300.78f, 346.78f, 392.78f })
            line (g, X (xd), Y (227.63f), X (xd), Y (255.12f), dark, 1.1f);
        line (g, X (440.73f), Y (195.23f), X (440.73f), Y (268.97f), dark, 1.1f);
        static const char* shiftLegend[16] { "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "COPY", "INS", "DEL", "SAVE", "VERIFY", "LOAD" };
        box (g, X (72.59f), Y (255.87f), X (437.11f) - X (72.59f), Y (261.42f) - Y (255.87f), dark, 0.3f);
        for (int k = 0; k < 16; ++k)
        {
            const auto xm = 82.28f + 23.0f * (float) k;
            text (g, X (xm), Y (229.6f) + 3, juce::String (k + 1), px (9), dark, true, 0);
            text (g, X (xm), Y (258.65f) + 3, shiftLegend[k], px (8), white, true, 0);
        }
        struct B { const char* name; float x0, x1; bool tab; };
        static const B boxes[8] { { "BASS DRUM", 72.85f, 114.72f, true }, { "SNARE DRUM", 118.79f, 160.66f, true },
                                  { "LOW TOM", 164.74f, 206.68f, true }, { "MID TOM", 210.79f, 252.71f, true },
                                  { "HI TOM", 256.83f, 298.75f, true }, { nullptr, 302.86f, 344.69f, false },
                                  { nullptr, 348.78f, 390.66f, true }, { nullptr, 394.84f, 436.92f, false } };
        for (const auto& b : boxes)
        {
            juce::Path p;
            p.startNewSubPath (d (X (b.x0), Y (262.73f)));
            if (b.tab)
            {
                p.lineTo (d (X (b.x0 + 19.9f), Y (262.73f)));
                p.lineTo (d (X (b.x0 + 21.9f), Y (263.68f)));
                p.lineTo (d (X (b.x1), Y (263.68f)));
            }
            else
                p.lineTo (d (X (b.x1), Y (262.73f)));
            p.lineTo (d (X (b.x1), Y (268.5f)));
            p.lineTo (d (X (b.x0), Y (268.5f)));
            p.closeSubPath();
            g.setColour (dark);
            g.strokePath (p, juce::PathStrokeType (1.0f * s));
        }
        const auto cy = Y (265.9f) + 3.0f;
        const auto ink = [this] (DrumSlot slot) { return ! model.accentLane && model.lane == slot ? selected : dark; };
        using S = DrumSlot;
        text (g, (X (72.85f) + X (114.72f)) * 0.5f, cy, "BASS DRUM", px (8), ink (S::BD), true, 0);
        text (g, (X (118.79f) + X (160.66f)) * 0.5f, cy, "SNARE DRUM", px (8), ink (S::SD), true, 0);
        text (g, (X (164.74f) + X (206.68f)) * 0.5f, cy, "LOW TOM", px (8), ink (S::LT), true, 0);
        text (g, (X (210.79f) + X (252.71f)) * 0.5f, cy, "MID TOM", px (8), ink (S::MT), true, 0);
        text (g, (X (256.83f) + X (298.75f)) * 0.5f, cy, "HI TOM", px (8), ink (S::HT), true, 0);
        text (g, X (312.28f), cy, "RIM SHOT", px (6.8f), ink (S::RS), true, 0);
        text (g, X (335.28f), cy, "HAND CLAP", px (6.8f), ink (S::CP), true, 0);
        text (g, X (358.28f) - 2, cy, "CLOSED", px (6.4f), ink (S::CH), true, 0);
        text (g, X (369.78f), cy, "OPEN", px (6.4f), ink (S::OH), true, 0);
        text (g, X (381.28f) + 2, cy, "CLOSED", px (6.4f), ink (S::OH), true, 0);
        text (g, X (404.28f), cy, "CRASH", px (6.8f), ink (S::CY), true, 0);
        text (g, X (427.28f), cy, "RIDE", px (6.8f), ink (S::RD), true, 0);
    }

private:
    static float X (float mm) { return Tr909Look::X (mm); }
    static float Y (float mm) { return Tr909Look::Y (mm); }
    static juce::Colour led909() { return Tr909Look::led; }

    // Zona sensible transparente sobre una tecla que dibuja paint (centro en mm del panel, tamaño en px de diseño)
    DkControl& zone (float xmm, float ymm, float w, float h, const juce::String& tip)
    {
        auto& c = key (X (xmm), Y (ymm), w, h, juce::Colours::transparentBlack, tip);
        c.frame = juce::Colours::transparentBlack;
        return c;
    }

    // Tecla pequeña cuadrada: state -1 sin LED, 0 LED apagado, 1 encendido; alpha 0,35 = sin función todavía
    void smallButton (juce::Graphics& g, float xmm, float ymm, int state, float alpha) const
    {
        using namespace Tr909Look;
        const auto cx = X (xmm), cy = Y (ymm);
        box (g, cx - 12, cy - 12, 24, 24, smallKey.withMultipliedAlpha (alpha), 2.5f);
        box (g, cx - 7, cy - 7, 14, 14, juce::Colour (0xff9b9390).withMultipliedAlpha (alpha), 1.5f);
        // Tr909Look::led cualificado: dentro de la clase, led a secas es DkFace::led
        const auto c = state < 0 ? smallPlain : state > 0 ? Tr909Look::led : smallC;
        if (state > 0)
            box (g, cx - 9, cy - 9, 18, 18, Tr909Look::led.withAlpha (0.18f), 4.0f);
        box (g, cx - 4.3f, cy - 4.3f, 8.6f, 8.6f, c.withMultipliedAlpha (alpha), 1.0f);
    }

    // Tecla grande gris (CARTRIDGE/ENTER) con su LED rectangular
    void bigKey (juce::Graphics& g, float xmm, float ymm, bool ledOn) const
    {
        using namespace Tr909Look;
        const auto cx = X (xmm), cy = Y (ymm), w = 18.85f * 2.92f, h = 19.0f * 2.62f;
        box (g, cx - w / 2, cy - h / 2, w, h, hole, 2.0f);
        box (g, cx - w / 2 + 3, cy - h / 2 + 2, w - 6, h - 6, capSide, 2.0f);
        box (g, cx - w / 2 + 8, cy - h / 2 + 5, w - 16, h - 14, capTop, 2.0f);
        box (g, cx - 8, cy - h / 2 + 8, 16, 6, ledOn ? Tr909Look::led : juce::Colour (0xff3a3a3c), 1.0f);
    }

    // Dígito de 7 segmentos (digit -1: apagado); segmentos apagados en un rojo muy oscuro, como el visor real
    void sevenSeg (juce::Graphics& g, float x, float y, float w, float h, int digit) const
    {
        static constexpr int masks[10] { 0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f };
        const auto m = digit < 0 ? 0 : masks[juce::jlimit (0, 9, digit)];
        const auto t = w * 0.2f, half = h * 0.5f, v = half - t * 1.5f;
        const std::array<juce::Rectangle<float>, 7> seg { juce::Rectangle<float> { x + t, y, w - 2 * t, t },
                                                          { x + w - t, y + t, t, v }, { x + w - t, y + half + t * 0.5f, t, v },
                                                          { x + t, y + h - t, w - 2 * t, t }, { x, y + half + t * 0.5f, t, v },
                                                          { x, y + t, t, v }, { x + t, y + half - t * 0.5f, w - 2 * t, t } };
        for (int i = 0; i < 7; ++i)
            box (g, seg[(size_t) i].getX(), seg[(size_t) i].getY(), seg[(size_t) i].getWidth(), seg[(size_t) i].getHeight(),
                 (m >> i & 1) != 0 ? Tr909Look::led : juce::Colour (0xff5a1a22), 1.0f);
    }

    juce::int64 decor() const override
    {
        romCount = model.koni.tr909RomCount();
        tempoShown = model.display909(); // MEAS/TEMPO: el compás en TRACK PLAY, si no el tempo
        const auto blink = (model.mode909 == 2 || model.mode909 == 3 || model.copy909) && Knob::blinkOn();
        const auto state = (model.mode909 == 1 ? 1 : 0) | model.bank909 << 1 | model.group909 << 2 | (model.track909 - 1) << 4
                         | (model.koni.get909Cycle() ? 1 : 0) << 7 | (model.shift909 ? 1 : 0) << 8 | (model.showTempo909 ? 1 : 0) << 9
                         | (model.mode909 == 2 ? 1 : 0) << 10 | (blink ? 1 : 0) << 11 | model.hold909 << 12
                         | (model.copy909 ? 1 : 0) << 14 | model.copyGroup909 << 15 | model.copyBank909 << 17
                         | (model.writing909() ? 1 : 0) << 18 | (model.running909() ? 1 : 0) << 19
                         | (model.mode909 == 3 ? 1 : 0) << 20 | (model.tap909 ? 1 : 0) << 21 | (model.guide909 ? 1 : 0) << 22
                         | model.op909 << 23;
        return (juce::int64) romCount | (juce::int64) (model.select909 ? 1 : 0) << 2 | (juce::int64) (model.accentLane ? 1 : 0) << 3
             | (juce::int64) model.lane << 4 | (juce::int64) model.stepsPerBeat() << 10 | (juce::int64) tempoShown << 16
             | (juce::int64) state << 32;
    }

    mutable int romCount = 3, tempoShown = 120;
};

//==============================================================================
// TR-727 (maqueta TR-727/Panel/gen_mockup.py, aprobada el 2026-12-12; foto ortogonal de TR-727/Panel/SOURCES.md): caja del
// cartucho con el estado de las ROM, LCD con la rejilla de 16 pasos, 11 deslizadores + VOLUME; fila central de teclas
// (PATTERN, TRACK, PLAY / WRITE, PATTERN GROUP, ENTER) y TEMPO; barras de escala, 16 LED y teclas abajo. Panel de 1204 px (faceWidth)
namespace Tr727Look
{
    inline const juce::Colour panel { 0xffdcdedb }, boxFill { 0xffd3d6d4 }, boxEdge { 0xffaeb2b1 }, slot { 0xff52595d },
                              print { 0xff5b5f64 }, blue { 0xff1e86bd }, blueBox { 0xff2f80ae }, cap { 0xff5e636b },
                              capLine { 0xffe8e8e8 }, keyBody { 0xff333635 }, keyTop { 0xff3c3f3e }, keyHole { 0xff1d1f1f },
                              bar { 0xff373a3d }, ledOn { 0xffff3b2e }, ledOff { 0xff4a4847 }, lcd { 0xffa9b0a2 },
                              lcdInk { 0xff2a2f2b }, lcdDim { 0xff8e9588 }, lcdFrame { 0xffc9ccc9 }, knobCap { 0xff2f3331 },
                              cheek { 0xff9da2a1 }, bed { 0xffe3e5e2 }, bedEdge { 0xffb9bdbb }, amber { 0xffd9a066 };
    // Tamaño de la maqueta (silkPx lo agranda). Los rótulos de menos de 14 px se agrandan x 1,45 por legibilidad: la maqueta
    // los copiaba de la foto a escala y quedaban de 5-7 px; caben porque X() reparte el ancho que la maqueta dejaba libre
    inline constexpr float textScale = 1.45f;
    inline float px (float shown) { if (shown < 14.0f) shown *= textScale; return shown < 18.2f ? shown / 1.3f : shown; }
    // Coordenadas en px de la foto reducida a 1900 x 1239. x lineal: lo que dibuja la cara ocupa la foto de 125 a 1790, y
    // 120 ... 1795 pasa a 8 ... 1196 de los 1204 px (la maqueta llevaba 40 ... 1865 a 6 ... 1198 y dejaba ~55 px vacíos a cada
    // lado): los grupos se separan un 8,6 % y las teclas y mandos conservan su tamaño. y lineal a tramos, porque el rack es
    // 2,4 : 1 y la foto 1,9 : 1 (tabla YK de gen_mockup.py, sin la franja del logotipo)
    inline constexpr float faceWidth = 1204.0f, xScale = (1196.0f - 8.0f) / (1795.0f - 120.0f);
    inline float X (float photo) { return 8.0f + (photo - 120.0f) * xScale; }
    inline float Y (float photo)
    {
        static constexpr float k[10][2] { { 150, 18 }, { 182, 32 }, { 490, 186 }, { 560, 204 }, { 737, 302 },
                                          { 745, 306 }, { 868, 364 }, { 893, 374 }, { 1035, 441 }, { 1140, 496 } };
        for (int i = 1; i < 10; ++i)
            if (photo <= k[i][0])
                return k[i - 1][1] + (photo - k[i - 1][0]) * (k[i][1] - k[i - 1][1]) / (k[i][0] - k[i - 1][0]);
        return 496.0f;
    }
    // Teclas de paso: x de la tecla k (0-15) en la foto
    inline float keyX (int k) { return 375.0f + 86.67f * (float) k; }
    // Teclas de PATTERN GROUP A-D y sus LED: x en la foto
    inline float groupKeyX (int k) { static constexpr float x[4] { 1055, 1113, 1170, 1228 }; return x[juce::jlimit (0, 3, k)]; }
    inline juce::String trackName (int k) { static const char* n[4] { "I", "II", "III", "IV" }; return n[juce::jlimit (0, 3, k)]; }
    // Filas del LCD, de arriba abajo, con sus dos sonidos (el segundo, punto intermitente; SN p. 5); ACCENT aparte
    struct Row { const char* name; DrumSlot a, b; };
    inline const std::array<Row, 9>& rows()
    {
        using S = DrumSlot;
        static const std::array<Row, 9> r { { { "QUIJADA/CHIME", S::QJ, S::CHM }, { "WHISTLE", S::WHS, S::WHL },
                                              { "CABASA/MARACAS", S::CA, S::MA }, { "AGOGO", S::AGH, S::AGL },
                                              { "LOW TIMBALE", S::TBL, S::TBL }, { "HI TIMBALE", S::TBH, S::TBH },
                                              { "LOW CONGA", S::LC, S::LC }, { "HI CONGA", S::CGM, S::CGO },
                                              { "BONGO", S::BGH, S::BGL } } };
        return r;
    }
    // TR-707 (User/Drum Machine/TR-707/RESEARCH.md §5, MAME .lay:105-141): CRASH fijo y RIDE intermitente en CYMBAL, etc.
    inline const std::array<Row, 9>& rows707()
    {
        using S = DrumSlot;
        static const std::array<Row, 9> r { { { "CYMBAL", S::CY, S::RD }, { "HIHAT", S::CH, S::OH },
                                              { "HCP/TAMB", S::CP, S::TB }, { "RIM/COWBELL", S::RS, S::CB },
                                              { "HI TOM", S::HT, S::HT }, { "MID TOM", S::MT, S::MT },
                                              { "LOW TOM", S::LT, S::LT }, { "SNARE DRUM", S::SD, S::ES },
                                              { "BASS DRUM", S::AB, S::BD } } };
        return r;
    }
    // Color de acento del TR-707: naranja (tira SHIFT, recuadros de segunda función, rótulo), donde el 727 usa azul.
    // Muestreado en la foto (#D67D39, #AF5B35; Panel/SOURCES.md) y corregido a ojo por su tono cálido [E]
    inline const juce::Colour orange { 0xffd8783c }, orangeBox { 0xffc8692f };
}

struct Tr727Face : DkFace
{
    std::function<void (juce::Component&)> onRomMenu; // lo conecta DrumKitPanel: el menú de la carpeta de ROM del 727

    // is707: la misma cara con los rótulos del TR-707 (mismo chasis y disposición; RESEARCH.md §5)
    const bool is707;

    struct F { const char* id; float x; const char* name; };
    static const std::array<F, 11>& faderList (bool is707)
    {
        static const std::array<F, 11> f727 { { { "drumAccent", 1007, "AC" }, { "d727BgLevel", 1065, "BG" }, { "d727HcLevel", 1123, "HC" },
                                                { "d727LcLevel", 1181, "LC" }, { "d727HtbLevel", 1238, "HTB" }, { "d727LtbLevel", 1296, "LTB" },
                                                { "d727AgLevel", 1353, "AG" }, { "d727CsMcLevel", 1411, "CS/MC" }, { "d727WhisLevel", 1469, "WHIS" },
                                                { "d727QuijadaLevel", 1527, "QUIJADA" }, { "d727ChimeLevel", 1584, "CHIME" } } };
        static const std::array<F, 11> f707 { { { "drumAccent", 1007, "AC" }, { "d707BdLevel", 1065, "BD" }, { "d707SdLevel", 1123, "SD" },
                                                { "d707LtLevel", 1181, "LT" }, { "d707MtLevel", 1238, "MT" }, { "d707HtLevel", 1296, "HT" },
                                                { "d707RimCowLevel", 1353, "RIM/COW" }, { "d707HcpTambLevel", 1411, "HCP/TAMB" }, { "d707HhLevel", 1469, "HH" },
                                                { "d707CrashLevel", 1527, "CRASH" }, { "d707RideLevel", 1584, "RIDE" } } };
        return is707 ? f707 : f727;
    }
    juce::Colour accentInk() const { return is707 ? Tr727Look::orange : Tr727Look::blue; }
    juce::Colour accentBox() const { return is707 ? Tr727Look::orangeBox : Tr727Look::blueBox; }
    const char* modelName() const { return is707 ? "TR-707" : "TR-727"; }

    explicit Tr727Face (DkModel& m, bool model707 = false)
        : DkFace (m, Tr727Look::faceWidth, model707 ? "TR-707" : "TR-727"), is707 (model707)
    {
        using namespace Tr727Look;
        // Deslizadores: AC y los diez canales (ley lineal, DrumMachine.h Tr727; arriba = máximo), VOLUME aparte
        const juce::String unit (modelName()), legendColour (is707 ? "orange" : "blue");
        for (const auto& f : faderList (is707))
        {
            auto& c = slider (f.id, X (f.x), (Y (218) + Y (440)) * 0.5f, Y (440) - Y (218), f.name, {}, 18.0f);
            c.track = juce::Colour (0xff2b2e30);
            c.capFill = cap;
            c.capLine = capLine;
            c.capW = 15.0f;
            c.capH = 22.0f;
            c.tick = print;
            if (std::strcmp (f.id, "drumAccent") != 0)
                c.dimmed = [this] { return romCount == 0; }; // sin ROM no suena nada (Help.h lo dice)
        }
        {
            auto& v = slider ("outputGain", X (1670), (Y (245) + Y (428)) * 0.5f, Y (428) - Y (245), "Volume", {}, 22.0f);
            v.track = juce::Colour (0xff1e2022);
            v.capFill = cap;
            v.capLine = juce::Colour (0xffe8804a);
            v.capW = 17.0f;
            v.capH = 25.0f;
            v.ticks = false; // las marcas del VOLUME, a los dos lados, las dibuja paint
        }
        auto& tempo = knob ("drumTempo", X (1660), Y (650), 26.0f, "Tempo");
        tempo.skirt = juce::Colour (0xff1f2221);
        tempo.cap = knobCap;
        tempo.pointer = juce::Colour (0xffe8804a);
        tempo.arc = juce::Colour (0xffe8804a);
        tempo.tick = print;
        tempo.capRing = false;

        // Ranura del cartucho = estado de las ROM de sonido (añadido de KoniSynth: el M-64C no tiene uso en software)
        auto& slotZone = key (slotX0 + slotW * 0.5f, slotY0 + slotH * 0.5f, slotW, slotH, juce::Colours::transparentBlack,
                               "Cartridge slot: here, the state of the four sound ROMs (IC34, IC35, IC19, IC22): NO ROM while "
                               "they are not found, then how many. Click: choose their folder, open it or rescan it. The M-64C "
                               "memory cartridge itself has no use in software.");
        slotZone.frame = juce::Colours::transparentBlack;
        // sin asignar: abre un menú, no es un pulsador del aparato
        slotZone.onPress = [this, &slotZone] (juce::ModifierKeys)
        {
            if (onRomMenu)
                onRomMenu (slotZone);
        };

        // START y STOP/CONT: el patrón elegido o la pista de la memoria (OM p. 13, 18, 23)
        const auto bigW = 70.0f * 0.6532f, bigH = 54.0f;
        zone (232, 806, bigW, bigH, "START: plays the selected pattern of the " + unit + " memory from its first step, or in TRACK PLAY "
                                    "the selected track from bar 1. Running, it does nothing.")
            .named ("START")
            .onPress = [this] (juce::ModifierKeys) { model.startKey727(); };
        zone (232, 661, bigW, bigH, "STOP/CONT: stops; pressed again, it continues from where it stopped. In TRACK PLAY, after "
                                    "SHIFT + bar number + ENTER, it plays from that bar. A track stops at its end.")
            .named ("STOP/CONT")
            .onPress = [this] (juce::ModifierKeys) { model.stopCont727(); };

        // Teclas que en el aparato se mantienen pulsadas con otra: un clic las arma (encendidas) hasta la tecla siguiente
        const juce::String held = " On the " + unit + " you hold it while pressing the other key; here a click arms it (lit) until "
                                  "that key, and another click cancels it.";
        zone (232, 984, bigW, bigH, "SHIFT: second functions (the " + legendColour + " legends): SHIFT + PATTERN, STEP WRITE / TAP WRITE; SHIFT + "
                                    "TRACK, TRACK WRITE; SHIFT + PATTERN GROUP, TRACK NUMBER I-IV. With SHIFT armed, keys 1-10 "
                                    "type a bar number (1-9, 0) and ENTER goes to that bar; keys 11-13 are COPY, INS and DEL "
                                    "(ENTER finishes them). MIDI CH, SYNC MODE, SAVE / VERIFY / LOAD (tape) and CARTRIDGE have no "
                                    "use in software. SHIFT stays armed until ENTER or another click.")
            .named ("SHIFT")
            .onPress = [this] (juce::ModifierKeys) { model.shiftKey727(); };
        zone (424, 647, 30.0f, 26.0f, "PATTERN CLEAR (STEP / TAP WRITE): then a step key selects that pattern of the group and "
                                      "erases it. TAP WRITE running: then a step key erases that sound ("
                                      + juce::String (is707 ? "Hand Clap with Tambourine, Crash with Ride" : "Cabasa with Maracas, Quijada with Star Chime")
                                      + "). TRACK WRITE: CLEAR, then the PATTERN GROUP key of a track "
                                      "(TRACK NUMBER), clears that track." + held)
            .named ("PATTERN CLEAR")
            .onPress = [this] (juce::ModifierKeys) { model.holdKey727 (1); };
        zone (481, 647, 30.0f, 26.0f, "SCALE (STEP WRITE): the scale LED moves one line up and wraps to the bottom: 16th notes "
                                      "-> 32nd notes -> 8th-note triplets -> 16th-note triplets (triplets: last step 12). TRACK "
                                      "modes: BACK, the previous bar.")
            .named ("SCALE")
            .onPress = [this] (juce::ModifierKeys) { model.scaleKey727(); };
        zone (539, 647, 30.0f, 26.0f, "LAST STEP (STEP / TAP WRITE): then a step key sets the pattern length, 1-16 (its LED lights "
                                      "while it waits). TRACK modes: FWD, the next bar." + held)
            .named ("LAST STEP")
            .onPress = [this] (juce::ModifierKeys) { model.holdKey727 (2); };
        zone (596, 647, 30.0f, 26.0f, "INSTRUMENT/GUIDE. STEP WRITE: then a step key chooses the sound the step keys write (the "
                                      "boxes under the keys); the same " + juce::String (is707 ? "snare or tom" : "conga or timbale")
                                      + " key again: flam write of that sound; then ENTER: the ACCENT row (none -> weak -> strong). "
                                      "TAP WRITE: the guide (" + juce::String (is707 ? "Rim Shot" : "Hi Agogo") + " on every quarter note, not recorded) on / off. TRACK modes: LAST MEAS, the bar after the "
                                      "last one (to add bars); with DEL, the last bar." + held)
            .named ("INSTRUMENT")
            .onPress = [this] (juce::ModifierKeys) { model.selectKey727(); };
        zone (690, 647, 30.0f, 26.0f, "SHUFFLE/FLAM (STEP WRITE): its keys light; then key 1-5 sets the shuffle (1 = none, 5 = "
                                      "most) and key 9-13 the flam interval (longer towards 13). TAP WRITE: while it is armed, "
                                      "the " + juce::String (is707 ? "snare and tom" : "conga and timbale") + " taps are written with flam (click again to release it)." + held)
            .named ("SHUFFLE/FLAM")
            .onPress = [this] (juce::ModifierKeys) { model.holdKey727 (3); };
        zone (787, 647, 30.0f, 26.0f, "TEMPO/MEAS: the display shows the tempo or the bar number (the TRACK modes start with the "
                                      "bar).")
            .named ("TEMPO/MEAS")
            .onPress = [this] (juce::ModifierKeys) { model.tempoMeasKey727(); };
        zone (891, 647, 30.0f, 26.0f, "PLAY TRACK: TRACK PLAY (START plays the selected track from bar 1; the step keys play their "
                                      "sounds). SHIFT + TRACK: TRACK WRITE (choose a pattern with the group and a step key, then "
                                      "ENTER writes it to the bar shown and moves to the next; it works stopped or running). "
                                      "Switching between patterns and tracks stops the rhythm.")
            .named ("PLAY TRACK")
            .onPress = [this] (juce::ModifierKeys) { model.trackKey727(); };
        zone (949, 647, 30.0f, 26.0f, "PLAY PATTERN: PATTERN PLAY (the step keys choose a pattern of the group; a new one starts at "
                                      "the end of the bar; a pattern in a chain plays the whole chain). SHIFT + PATTERN: STEP "
                                      "WRITE; again: TAP WRITE (also while running). Stopped, a step key chooses the pattern to "
                                      "write; Ctrl-click a later key of the group, then ENTER: chain them (one key + ENTER takes "
                                      "it out of its chain). SHIFT + COPY (key 11), a source key, ENTER: copies it onto the "
                                      "selected pattern.")
            .named ("PLAY PATTERN")
            .onPress = [this] (juce::ModifierKeys) { model.patternKey727(); };
        for (int k = 0; k < 4; ++k)
        {
            const auto name = juce::String::charToString ((juce::juce_wchar) ('A' + k));
            zone (Tr727Look::groupKeyX (k), 648, 30.0f, 26.0f, "PATTERN GROUP " + name + ": the step keys choose patterns " + name
                                                                + "1-" + name + "16 (its LED lights). SHIFT: TRACK NUMBER "
                                                                + Tr727Look::trackName (k) + " (stopped).")
                .named ("PATTERN GROUP " + name)
                .onPress = [this, k] (juce::ModifierKeys) { model.groupKey727 (k); };
        }
        zone (1402, 661, bigW, bigH, "ENTER. INSTRUMENT, then ENTER: the ACCENT row. TAP WRITE running: writes an accent where "
                                     "you tap (weak; again on the same step, strong). TRACK WRITE: writes the selected pattern "
                                     "to the bar shown and moves on. After SHIFT + number / COPY / INS / DEL: finishes them. "
                                     "STEP WRITE stopped: chains the keys chosen (Ctrl-click). SHIFT: CARTRIDGE (save / load on "
                                     "the M-64C), no use in software.")
            .named ("ENTER")
            .onPress = [this] (juce::ModifierKeys) { model.enter727(); };
        for (int k = 0; k < 16; ++k)
            zone (keyX (k), 984, 68.0f * 0.6532f, 46.0f, "Key " + juce::String (k + 1) + ". PATTERN PLAY and the write modes "
                                                       "stopped: chooses pattern " + juce::String (k + 1) + " of the group (running, "
                                                       "it starts at the end of the bar; Ctrl-click: the last key of a chain). STEP "
                                                       "WRITE running: writes the selected sound on step " + juce::String (k + 1)
                                                       + ". TAP WRITE running and TRACK PLAY: plays the sound of its box (TAP WRITE "
                                                       "writes it on the nearest 16th). After INSTRUMENT, LAST STEP, PATTERN CLEAR "
                                                       "or SHUFFLE/FLAM: their value. With SHIFT: the digit or COPY / INS / DEL of "
                                                       "its " + legendColour + " legend.")
                .plays ([this, k] { return model.soundOfKey727 (k); }, [this, k] { model.lightManualKey727 (k); })
                .named ("KEY " + juce::String (k + 1))
                .onPress = [this, k] (juce::ModifierKeys mods)
            {
                model.key727 (k, mods.isCtrlDown() || mods.isCommandDown());
            };
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        using namespace Tr727Look;
        box (g, 0, 0, designW, designH, panel, 3.0f);
        box (g, 0, 0, 5, designH, cheek, 0.0f);
        box (g, designW - 5, 0, 5, designH, cheek, 0.0f);

        // Marca y modelo en texto plano (sin logotipos). Roland va a la izquierda del LCD, dentro de su caja (ver abajo)
        text (g, X (1775), 22, modelName(), 19.0f, juce::Colour (0xff4a4e53), true, 1);
        text (g, X (1775) - 88, 21, "RHYTHM COMPOSER", 13.0f, accentInk(), true, 1);
        if (romCount < 4) // aviso de las ROM (añadido de KoniSynth: el aparato las lleva dentro)
            text (g, 772.0f, 19, romCount == 0 ? "Sound ROMs not found: the " + juce::String (modelName()) + " is silent (side panel: Locate...)"
                                                : "Sound ROMs: " + juce::String (romCount) + " of 4 found",
                  px (8), juce::Colour (0xffa0522d), true, 0);

        // Caja del cartucho y del LCD. Licencia sobre el original: la caja sube hasta arriba (la marca, que en el aparato va
        // encima, pasa a su izquierda) y el LCD se agranda a todo su alto conservando la proporción, por legibilidad; el
        // cartucho, que aquí solo indica el estado de las ROM, se reduce a una ranura horizontal
        box (g, X (130), lcdBoxTop, X (922) - X (130), Y (488) - lcdBoxTop, boxFill, 2.0f);
        outline (g, X (130), lcdBoxTop, X (922) - X (130), Y (488) - lcdBoxTop, boxEdge, 0.8f, 2.0f);
        line (g, lcdDivider, lcdBoxTop + 4.0f, lcdDivider, Y (488) - 4.0f, boxEdge, 0.8f);
        text (g, slotX0, 40, "Roland", 34.0f, juce::Colour (0xff4a4e53), true, -1);
        text (g, slotX0, slotY0 - 9.0f, "CARTRIDGE  M-64C", px (6), juce::Colour (0xff8c9192), true, -1);
        box (g, slotX0, slotY0, slotW, slotH, slot, 2.0f);
        {
            const auto status = romCount == 0 ? juce::String ("NO ROM") : romCount < 4 ? "ROM " + juce::String (romCount) + "/4" : juce::String ("ROM OK");
            const auto c = romCount == 4 ? juce::Colour (0xff9fc08a) : amber;
            text (g, slotX0 + slotW * 0.5f, slotY0 + slotH * 0.5f, status, px (9), c, true, 0);
        }
        {
            // El LCD se dibuja en las coordenadas de la foto y se escala entero (rótulos, puntos y trazos) k veces
            const juce::Graphics::ScopedSaveState save (g);
            const auto x0 = X (468), y0 = Y (203), h0 = Y (468) - y0;
            const auto k = (Y (488) - lcdBoxTop - 8.0f) / h0;
            const auto left = X (922) - 6.0f - (X (816) - x0) * k;
            g.addTransform (juce::AffineTransform::translation (-x0 * sx, -y0 * sy).scaled (k).translated (left * sx, (lcdBoxTop + 4.0f) * sy));
            paintLcd (g);
        }

        // Caja de los deslizadores: escalas y rótulos
        pbox (g, 932, 184, 1778, 488, boxFill, 2.0f);
        poutline (g, 932, 184, 1778, 488, boxEdge, 0.8f, 2.0f);
        text (g, X (958), Y (278), "MAX", px (6.2f), print, true, 0);
        text (g, X (958), Y (393), "MIN", px (6.2f), print, true, 0);
        for (const auto& [id, fx, name] : faderList (is707))
        {
            pbox (g, fx - 14, 207, fx + 14, 452, bed, 1.0f);
            poutline (g, fx - 14, 207, fx + 14, 452, bedEdge, 0.6f, 1.0f);
            // RIM/COW y HCP/TAMB del 707 son más anchos que su paso de 58 px: letra menor para que no se toquen
            text (g, X (fx), Y (470) + 2.5f, name, px (is707 && std::strlen (name) > 6 ? 5.2f : 6.6f), print, true, 0);
        }
        pbox (g, 1640, 210, 1700, 452, bed, 1.0f);
        poutline (g, 1640, 210, 1700, 452, bedEdge, 0.6f, 1.0f);
        for (int t = 0; t < 9; ++t)
        {
            const auto ty = 262.0f + 18.5f * (float) t;
            line (g, X (1622), Y (ty), X (1640), Y (ty), print, 0.6f);
            line (g, X (1700), Y (ty), X (1718), Y (ty), print, 0.6f);
        }
        text (g, X (1745), Y (266), "MAX", px (6.2f), print, true, 0);
        text (g, X (1745), Y (410), "MIN", px (6.2f), print, true, 0);
        text (g, X (1670), Y (470) + 3, "VOLUME", px (8.2f), print, true, 0);

        // Fila central: START, STOP/CONT, SHIFT
        text (g, X (232), Y (590) + 3, "STOP/CONT", px (7.6f), print, true, 0);
        bigKey (g, 232, 661);
        bigKey (g, 232, 806);
        text (g, X (232), Y (872) + 6, "START", px (7.6f), print, true, 0);
        keyShape (g, 232, 984, 70.0f * 0.6532f, 54.0f, 1.0f, model.shift727); // SHIFT (encendida mientras espera su tecla)
        legendBox (g, 178, 290, 1048, 1071, "SHIFT", 7.2f);

        // PATTERN / TRACK
        header (g, 380, 640, 566, "PATTERN");
        struct K { float x; const char* top; const char* top2; const char* bottom; };
        static const K patKeys[4] { { 424, "CLEAR", nullptr, "CLEAR" }, { 481, "SCALE", nullptr, "BACK" },
                                    { 539, "LAST", "STEP", "FWD" }, { 596, "INSTRUMENT", "/GUIDE", nullptr } };
        for (const auto& k : patKeys)
        {
            if (k.top2 != nullptr)
            {
                text (g, X (k.x), Y (593) + 2.4f, k.top, px (6.4f), print, true, 0);
                text (g, X (k.x), Y (607) + 2.4f, k.top2, px (6.4f), print, true, 0);
            }
            else
                text (g, X (k.x), Y (600) + 2.4f, k.top, px (6.8f), print, true, 0);
            const auto lit = (k.x == 424 && model.hold727 == 1) || (k.x == 539 && model.hold727 == 2)
                             || (k.x == 596 && (model.select727 || (model.mode727 == 2 && model.guide727)));
            smallKey (g, k.x, 647, 1.0f, lit);
            if (k.bottom != nullptr)
                text (g, X (k.x), Y (686) + 2.4f, k.bottom, px (6.6f), print, true, 0);
        }
        text (g, X (596), Y (684) + 2.4f, "LAST", px (6.4f), print, true, 0);
        text (g, X (596), Y (697) + 2.4f, "MEAS", px (6.4f), print, true, 0);
        header (g, 380, 640, 720, "TRACK");
        text (g, X (690), Y (590) + 2.4f, "SHUFFLE", px (6.6f), print, true, 0);
        text (g, X (690), Y (603) + 2.4f, "/FLAM", px (6.6f), print, true, 0);
        smallKey (g, 690, 647, 1.0f, model.hold727 == 3);
        legendBox (g, 652, 738, 682, 703, "MIDI CH", 6.6f);
        text (g, X (787), Y (590) + 2.4f, "TEMPO", px (6.6f), print, true, 0);
        text (g, X (787), Y (603) + 2.4f, "/MEAS", px (6.6f), print, true, 0);
        smallKey (g, 787, 647, 1.0f, false);
        legendBox (g, 748, 833, 682, 703, "SYNC MODE", 6.6f);
        header (g, 850, 997, 567, "PLAY");
        text (g, X (891), Y (603) + 2.4f, "TRACK", px (6.6f), print, true, 0);
        smallKey (g, 891, 647, 1.0f, false);
        text (g, X (949), Y (603) + 2.4f, "PATTERN", px (6.6f), print, true, 0);
        smallKey (g, 949, 647, 1.0f, false);
        pbox (g, 853, 682, 997, 703, accentBox(), 0.5f);
        text (g, X (891), (Y (682) + Y (703)) * 0.5f + 2.5f, "TRACK", px (6.4f), juce::Colours::white, true, 0);
        text (g, X (949), (Y (682) + Y (703)) * 0.5f + 2.5f, "STEP/TAP", px (6.4f), juce::Colours::white, true, 0);
        header (g, 850, 997, 721, "WRITE");
        header (g, 1025, 1262, 568, "PATTERN GROUP");
        static constexpr float groupLed[4] { 1047, 1105, 1163, 1220 }, groupKey[4] { 1055, 1113, 1170, 1228 };
        static const char* groupName[4] { "A", "B", "C", "D" };
        static const char* trackName[4] { "I", "II", "III", "IV" };
        pbox (g, 1025, 682, 1265, 703, accentBox(), 0.5f);
        for (int k = 0; k < 4; ++k)
        {
            rectLed (g, groupLed[k], 599, model.trackMode727() && model.mode727 == 3 ? model.track727 == k + 1 : model.group727 == k);
            text (g, X (groupLed[k] + 20), Y (599) + 2.6f, groupName[k], px (7.4f), print, true, 0);
            smallKey (g, groupKey[k], 648, 1.0f, false);
            text (g, X (groupKey[k]), (Y (682) + Y (703)) * 0.5f + 2.7f, trackName[k], px (7.6f), juce::Colours::white, true, 0);
        }
        header (g, 1025, 1262, 722, "TRACK NUMBER");
        rectLed (g, 1330, 598, false);
        text (g, X (1403), Y (570) + 2.6f, "ENTER", px (7.6f), print, true, 0);
        legendBox (g, 1357, 1450, 587, 606, "CARTRIDGE", 6.4f);
        bigKey (g, 1402, 661);
        text (g, X (1402), Y (726) + 2.6f, "ACCENT", px (7.0f), model.accentLane ? ledOn : print, true, 0);
        // TEMPO: escala de 41 marcas alrededor del mando
        text (g, X (1672), Y (536) + 3, "TEMPO", px (8.0f), print, true, 0);
        {
            const auto cx = X (1660), cy = Y (650);
            for (int i = 0; i <= 40; ++i)
            {
                const auto a = -140.0f + 280.0f * (float) i / 40.0f;
                const auto r1 = 37.0f + (i % 5 == 0 ? 4.0f : 0.0f);
                g.setColour (print);
                g.drawLine (juce::Line<float> (polar (cx, cy, 33.0f, a), polar (cx, cy, r1, a)), 0.7f * s);
            }
        }
        text (g, X (1597), Y (736) + 3, "SLOW", px (6.8f), print, true, 0);
        text (g, X (1745), Y (736) + 3, "FAST", px (6.8f), print, true, 0);

        // Zona de pasos: marco, barras de escala con su LED (la del ritmo que muestra el LCD), LED de paso y teclas
        line (g, X (125), Y (745), X (1790), Y (745), juce::Colour (0xffb4b8b7), 0.8f);
        line (g, X (125), Y (745), X (125), Y (1135), juce::Colour (0xffb4b8b7), 0.8f);
        struct B { float y; std::vector<std::pair<int, int>> segs; bool eighth; std::vector<int> steps; };
        static const B bars[4] {
            { 762, { { 300, 848 }, { 850, 1365 }, { 1368, 1745 } }, true, { 1, 3, 5, 7, 9, 11, 13, 15 } },
            { 791, { { 300, 590 }, { 592, 848 }, { 850, 1105 }, { 1108, 1365 }, { 1368, 1625 }, { 1627, 1745 } }, true,
              { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 } },
            { 820, { { 300, 1020 }, { 1022, 1745 } }, false, { 1, 9 } },
            { 849, { { 300, 675 }, { 678, 1020 }, { 1022, 1365 }, { 1368, 1745 } }, false, { 1, 5, 9, 13 } } };
        // Filas de arriba abajo: tresillos de semicorchea (6 pasos por negra), de corchea (3), fusas (8), semicorcheas (4)
        const auto spb = model.stepsPerBeat();
        const auto litRow = spb == 6 ? 0 : spb == 3 ? 1 : spb == 8 ? 2 : 3;
        for (int r = 0; r < 4; ++r)
        {
            const auto& b = bars[r];
            for (const auto& [s0, s1] : b.segs)
                pbox (g, (float) s0, b.y - 11, (float) s1, b.y + 11, bar, 0.3f);
            const auto note = DkLook::utf8 (b.eighth ? "\xe2\x99\xaa" : "\xe2\x99\xa9");
            for (const auto st : b.steps)
                text (g, X (keyX (st - 1)) - 3, Y (b.y) + 3.6f, note, px (8.5f), juce::Colour (0xfff2f2f2), false, 0);
            pbox (g, 318, b.y - 6, 340, b.y + 6, r == litRow ? ledOn : juce::Colour (0xffe9ebea), 0.6f);
            poutline (g, 318, b.y - 6, 340, b.y + 6, juce::Colour (0xff555555), 0.5f, 0.6f);
        }
        const auto part = model.shownPart (false);
        for (int k = 0; k < 16; ++k)
        {
            const auto x = keyX (k);
            // LED: lo que dice keyLed727; escribiendo en marcha, el paso en curso lo recorre (apagado se enciende, encendido se
            // apaga mientras pasa [E]); tenue = acento débil
            const auto l = model.keyLed727 (k);
            const auto running = model.writing727() && model.runningAt (k, part);
            rectLed (g, x - 20, 906, (l > 0) != running, l == 1 && ! running);
            text (g, X (x + 6), Y (906) + 3, juce::String (k + 1), px (7.8f), print, true, -1);
            stepKey (g, x, 984);
        }
        pbox (g, 302, 1049, 1747, 1071, accentBox(), 0.4f);
        static const char* shiftLegend[16] { "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "COPY", "INS", "DEL", "SAVE", "VERIFY", "LOAD" };
        for (int k = 0; k < 16; ++k)
            text (g, X (keyX (k)), Y (1060) + 3, shiftLegend[k], px (7.4f), juce::Colours::white, true, 0);
        // Recuadros de instrumento (el elegido, en rojo)
        const auto ink = [this] (DrumSlot a) { return ! model.accentLane && model.lane == a ? Tr727Look::ledOn : Tr727Look::print; };
        using S = DrumSlot;
        struct I { float x0, x1; const char* bottom; };
        static const I boxes[9] { { 335, 498, "BONGO" }, { 505, 672, "HI CONGA" }, { 678, 757, "CONGA" }, { 764, 842, "TIMBALE" },
                                  { 850, 928, "TIMBALE" }, { 935, 1102, "AGOGO" }, { 1108, 1272, nullptr }, { 1280, 1532, "WHISTLE" },
                                  { 1540, 1705, nullptr } };
        // TR-707: las mismas cajas (Panel/SOURCES.md: 1 2 BASS DRUM, 1 2 SNARE DRUM, LOW / MID / HI TOM, RIMSHOT COWBELL,
        // HANDCLAP TAMBOURINE, CLOSED HI HAT OPEN, CRASH RIDE CYMBAL)
        static const I boxes707[9] { { 335, 498, "BASS DRUM" }, { 505, 672, "SNARE DRUM" }, { 678, 757, "TOM" }, { 764, 842, "TOM" },
                                     { 850, 928, "TOM" }, { 935, 1102, nullptr }, { 1108, 1272, nullptr }, { 1280, 1532, "HI HAT" },
                                     { 1540, 1705, "CYMBAL" } };
        for (const auto& b : is707 ? boxes707 : boxes)
        {
            poutline (g, b.x0, 1087, b.x1, 1129, print, 0.7f, 0.3f);
            if (b.bottom != nullptr)
                text (g, (X (b.x0) + X (b.x1)) * 0.5f, Y (1119) + 2.6f, b.bottom, px (6.6f), print, true, 0);
        }
        const auto top = [&] (float x, const char* t, S slotId) { text (g, X (x), Y (1101) + 2.4f, t, px (6.2f), ink (slotId), true, 0); };
        if (is707)
        {
            top (372, "1", S::AB);
            top (462, "2", S::BD);
            top (545, "1", S::SD);
            top (632, "2", S::ES);
            top (717, "LOW", S::LT);
            top (803, "MID", S::MT);
            top (889, "HI", S::HT);
            text (g, X (978), Y (1114) + 2.4f, "RIMSHOT", px (6.4f), ink (S::RS), true, 0);
            text (g, X (1062), Y (1114) + 2.4f, "COWBELL", px (6.4f), ink (S::CB), true, 0);
            text (g, X (1149), Y (1114) + 2.4f, "HANDCLAP", px (6.0f), ink (S::CP), true, 0);
            text (g, X (1232), Y (1114) + 2.4f, "TAMBOURINE", px (5.6f), ink (S::TB), true, 0);
            top (1363, "CLOSED", S::CH);
            top (1483, "OPEN", S::OH);
            top (keyX (14), "CRASH", S::CY);
            top (keyX (15), "RIDE", S::RD);
            return;
        }
        top (372, "HI", S::BGH);
        top (462, "LOW", S::BGL);
        top (545, "MUTE", S::CGM);
        top (632, "OPEN", S::CGO);
        top (717, "LOW", S::LC);
        top (803, "HI", S::TBH);
        top (889, "LOW", S::TBL);
        top (978, "HI", S::AGH);
        top (1062, "LOW", S::AGL);
        top (1363, "SHORT", S::WHS);
        top (1483, "LONG", S::WHL);
        top (1667, "STAR", S::CHM);
        text (g, X (1149), Y (1114) + 2.4f, "CABASA", px (6.4f), ink (S::CA), true, 0);
        text (g, X (1232), Y (1114) + 2.4f, "MARACAS", px (6.4f), ink (S::MA), true, 0);
        text (g, X (1580), Y (1116) + 2.4f, "QUIJADA", px (6.4f), ink (S::QJ), true, 0);
        text (g, X (1667), Y (1119) + 2.6f, "CHIME", px (6.4f), ink (S::CHM), true, 0);
    }

private:
    static float X (float photo) { return Tr727Look::X (photo); }
    static float Y (float photo) { return Tr727Look::Y (photo); }

    // Caja del cartucho y del LCD (px de diseño): arriba del todo, Roland y la ranura de las ROM a la izquierda del separador
    static constexpr float lcdBoxTop = 4.0f, lcdDivider = 238.0f, slotX0 = 30.0f, slotY0 = 134.0f, slotW = 176.0f, slotH = 30.0f;

    // Rectángulos en coordenadas de la foto
    void pbox (juce::Graphics& g, float x0, float y0, float x1, float y1, juce::Colour c, float radius) const
    {
        box (g, X (x0), Y (y0), X (x1) - X (x0), Y (y1) - Y (y0), c, radius);
    }
    void poutline (juce::Graphics& g, float x0, float y0, float x1, float y1, juce::Colour c, float width, float radius) const
    {
        outline (g, X (x0), Y (y0), X (x1) - X (x0), Y (y1) - Y (y0), c, width, radius);
    }

    // Zona sensible transparente sobre una tecla que dibuja paint (centro en px de la foto, tamaño en px de diseño)
    DkControl& zone (float xp, float yp, float w, float h, const juce::String& tip)
    {
        auto& c = key (X (xp), Y (yp), w, h, juce::Colours::transparentBlack, tip);
        c.frame = juce::Colours::transparentBlack;
        return c;
    }

    // Rótulo entre dos rayas (PATTERN, TRACK, PLAY, WRITE...)
    void header (juce::Graphics& g, float x0, float x1, float yp, const char* t) const
    {
        const auto cx = (X (x0) + X (x1)) * 0.5f, tw = (float) std::strlen (t) * 7.6f * Tr727Look::textScale * 0.62f;
        line (g, X (x0), Y (yp), cx - tw * 0.5f - 3.0f, Y (yp), Tr727Look::print, 0.9f);
        line (g, cx + tw * 0.5f + 3.0f, Y (yp), X (x1), Y (yp), Tr727Look::print, 0.9f);
        text (g, cx, Y (yp) + 2.7f * Tr727Look::textScale, t, Tr727Look::px (7.6f), Tr727Look::print, true, 0);
    }
    void legendBox (juce::Graphics& g, float x0, float x1, float y0, float y1, const char* t, float size) const
    {
        pbox (g, x0, y0, x1, y1, accentBox(), 0.5f);
        text (g, (X (x0) + X (x1)) * 0.5f, (Y (y0) + Y (y1)) * 0.5f + size * Tr727Look::textScale * 0.36f, t, Tr727Look::px (size), juce::Colours::white, true, 0);
    }
    // LED rectangular del 707 / 727 (centro en px de la foto)
    void rectLed (juce::Graphics& g, float xp, float yp, bool on, bool dim = false) const
    {
        if (on && ! dim)
            pbox (g, xp - 15, yp - 8, xp + 15, yp + 8, Tr727Look::ledOn.withAlpha (0.2f), 2.0f);
        pbox (g, xp - 11, yp - 5, xp + 11, yp + 5, on ? (dim ? juce::Colour (0xffa3281e) : Tr727Look::ledOn) : Tr727Look::ledOff, 0.8f);
    }
    // Teclas cuadradas gris oscuro (sin LED propio). alpha 0,35 = sin función todavía; lit = a la espera de su tecla
    void keyShape (juce::Graphics& g, float xp, float yp, float w, float h, float alpha, bool lit) const
    {
        using namespace Tr727Look;
        const auto cx = X (xp), cy = Y (yp);
        box (g, cx - w / 2, cy - h / 2, w, h, keyHole.withMultipliedAlpha (alpha), 2.0f);
        box (g, cx - w / 2 + 2, cy - h / 2 + 2, w - 4, h - 5, keyBody.withMultipliedAlpha (alpha), 2.0f);
        box (g, cx - w / 2 + 5, cy - h / 2 + 4, w - 10, h - 12, (lit ? juce::Colour (0xff6a3a36) : keyTop).withMultipliedAlpha (alpha), 2.0f);
    }
    void bigKey (juce::Graphics& g, float xp, float yp, float alpha = 1.0f, bool inertKey = false) const
    {
        keyShape (g, xp, yp, 70.0f * 0.6532f, 54.0f, inertKey ? 0.35f : juce::jmax (0.35f, alpha), false);
    }
    void smallKey (juce::Graphics& g, float xp, float yp, float alpha, bool lit) const { keyShape (g, xp, yp, 28.7f, 24.4f, alpha, lit); }
    void stepKey (juce::Graphics& g, float xp, float yp) const { keyShape (g, xp, yp, 68.0f * 0.6532f, 46.0f, 1.0f, false); }

    // LCD: rejilla de 16 pasos del ritmo que muestran los pasos (DkModel::views[0]), 9 filas de canal + ACCENT; punto fijo =
    // primer sonido del par (o acento), intermitente = segundo (SN p. 5); marca del instrumento elegido; TEMPO, TRACK, MODE
    void paintLcd (juce::Graphics& g) const
    {
        using namespace Tr727Look;
        pbox (g, 468, 203, 816, 468, lcdFrame, 1.5f);
        poutline (g, 468, 203, 816, 468, boxEdge, 0.8f, 1.5f);
        pbox (g, 480, 211, 806, 461, lcd, 1.0f);
        constexpr float gx0 = 594, gx1 = 800, gy0 = 236, rp = 13.1f;
        const auto pitch = (gx1 - gx0) / 15.0f;
        text (g, X (505), Y (222) + 2.4f, "STEP", px (4.8f), lcdInk, true, -1);
        for (int k = 0; k < 16; ++k)
            text (g, X (gx0 + (float) k * pitch), Y (222) + 2.4f, juce::String (k + 1), px (4.2f), lcdInk, true, 0);
        const auto& rws = is707 ? rows707() : rows();
        for (int r = 0; r < 10; ++r)
        {
            const auto yy = gy0 + (float) r * rp;
            text (g, X (501), Y (yy) + 1.8f, r < 9 ? rws[(size_t) r].name : "ACCENT", px (4.3f), lcdInk, true, -1);
            line (g, X (gx0), Y (yy), X (gx1), Y (yy), lcdDim, 0.5f);
        }
        for (int k = 0; k < 16; ++k)
            line (g, X (gx0 + (float) k * pitch), Y (gy0 - 6), X (gx0 + (float) k * pitch), Y (gy0 + 9 * rp + 4), lcdDim, 0.5f);
        line (g, X (497), Y (gy0 - 7), X (gx1 + 4), Y (gy0 - 7), lcdInk, 0.6f);
        line (g, X (590), Y (gy0 - 7), X (590), Y (gy0 + 9 * rp + 6), lcdInk, 0.6f);
        // Puntos: los 16 pasos de la mitad que se muestra
        const auto part = model.shownPart (false);
        const auto blink = Knob::blinkOn();
        for (int k = 0; k < 16; ++k)
        {
            const auto st = model.stepFor (k, part);
            if (st < 0) continue;
            for (int r = 0; r < 10; ++r)
            {
                auto first = false, second = false;
                if (r == 9) // ACCENT: fuerte fijo, débil intermitente (OM p. 13)
                {
                    const auto& acc = model.views[0].rhythm.totalAccent;
                    const auto c = model.views[0].present && acc.size() > (size_t) st ? acc[(size_t) st] : '.';
                    first = c == 'X';
                    second = c == 'x';
                }
                else
                {
                    const auto& row = rws[(size_t) r];
                    first = model.cell (row.a, st) != '.';
                    second = row.b != row.a && model.cell (row.b, st) != '.';
                }
                if (! first && ! (second && blink)) continue;
                const auto c = juce::Point<float> (X (gx0 + (float) k * pitch) * sx, Y (gy0 + (float) r * rp) * sy);
                g.setColour (lcdInk);
                g.fillEllipse (juce::Rectangle<float> (4.4f * s, 4.4f * s).withCentre (c));
            }
        }
        // Marca del instrumento elegido (intermitente mientras INSTRUMENT espera la tecla)
        if (! model.select727 || blink)
        {
            auto markRow = 9;
            if (! model.accentLane)
                for (int r = 0; r < 9; ++r)
                    if (rws[(size_t) r].a == model.lane || rws[(size_t) r].b == model.lane) markRow = r;
            const auto ty = Y (gy0 + (float) markRow * rp);
            juce::Path tri;
            tri.addTriangle (d (X (486), ty - 2.4f), d (X (486), ty + 2.4f), d (X (494), ty));
            g.setColour (lcdInk);
            g.fillPath (tri);
        }
        // Campos de abajo: TEMPO (3 dígitos), TRACK, MODE
        poutline (g, 492, 376, 614, 453, lcdInk, 0.6f, 1.0f);
        text (g, X (500), Y (390) + 1.8f, model.showsMeasure727() ? "MEASURE" : "TEMPO", px (4.6f), lcdInk, true, -1);
        {
            const auto bpm = juce::jlimit (0, 999, model.showsMeasure727() ? model.measure727() : tempoShown);
            const auto dw = 9.0f, dh = 17.0f, gap = 3.5f, cx = X (556), top = Y (428) - dh * 0.5f;
            for (int i = 0; i < 3; ++i)
            {
                const auto digit = i == 0 ? (bpm >= 100 ? bpm / 100 : -1) : i == 1 ? (bpm >= 10 ? bpm / 10 % 10 : -1) : bpm % 10;
                lcdDigit (g, cx - 1.5f * dw - gap + (float) i * (dw + gap), top, dw, dh, digit);
            }
        }
        poutline (g, 620, 376, 800, 400, lcdInk, 0.6f, 1.0f);
        text (g, X (628), Y (392) + 1.8f, "TRACK", px (6.0f), lcdInk, true, -1);
        line (g, X (712), Y (378), X (712), Y (398), lcdInk, 0.6f);
        text (g, X (756), Y (394), model.trackMode727() ? Tr727Look::trackName (model.track727 - 1) : juce::String ("-"), px (8.0f), lcdInk, true, 0);
        poutline (g, 620, 404, 800, 453, lcdInk, 0.6f, 1.0f);
        text (g, X (628), Y (418) + 1.8f, "MODE", px (4.6f), lcdInk, true, -1);
        static const char* modes[5] { "PATTERN PLAY", "STEP WRITE", "TAP WRITE", "TRACK PLAY", "TRACK WRITE" };
        text (g, X (793), Y (420) + 1.8f, modes[juce::jlimit (0, 4, model.mode727)], px (5.0f), lcdInk, true, 1);
        text (g, X (793), Y (440) + 1.8f, model.status727(), px (4.4f), lcdInk, true, 1);
    }

    // Dígito de 7 segmentos del LCD (digit -1: apagado); segmentos apagados en gris claro, como un LCD
    void lcdDigit (juce::Graphics& g, float x, float y, float w, float h, int digit) const
    {
        static constexpr int masks[10] { 0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f };
        const auto m = digit < 0 ? 0 : masks[juce::jlimit (0, 9, digit)];
        const auto t = w * 0.2f, half = h * 0.5f, v = half - t * 1.5f;
        const std::array<juce::Rectangle<float>, 7> seg { juce::Rectangle<float> { x + t, y, w - 2 * t, t },
                                                          { x + w - t, y + t, t, v }, { x + w - t, y + half + t * 0.5f, t, v },
                                                          { x + t, y + h - t, w - 2 * t, t }, { x, y + half + t * 0.5f, t, v },
                                                          { x, y + t, t, v }, { x + t, y + half - t * 0.5f, w - 2 * t, t } };
        for (int i = 0; i < 7; ++i)
            box (g, seg[(size_t) i].getX(), seg[(size_t) i].getY(), seg[(size_t) i].getWidth(), seg[(size_t) i].getHeight(),
                 (m >> i & 1) != 0 ? Tr727Look::lcdInk : Tr727Look::lcdDim.withAlpha (0.35f), 0.6f);
    }

    juce::int64 decor() const override
    {
        romCount = model.koni.tr7RomCount (is707);
        tempoShown = juce::roundToInt (model.koni.apvts.getRawParameterValue ("drumTempo")->load());
        const auto blink = Knob::blinkOn() ? 1 : 0;
        // Estado de la memoria que se ve (modo, elección, pista, compás, teclas armadas, LED de las teclas)
        juce::String sig;
        sig << model.mode727 << model.status727() << model.group727 << model.track727 << model.hold727 << (int) model.shift727
          << (int) model.guide727 << (int) model.flam727 << (int) model.writing727() << model.koni.get727Playing();
        for (int k = 0; k < 16; ++k) sig << model.keyLed727 (k);
        const auto state = (juce::int64) sig.hashCode64() & 0x3fffffff;
        return (juce::int64) romCount ^ (juce::int64) state << 34 | (juce::int64) (model.select727 ? 1 : 0) << 3 | (juce::int64) (model.accentLane ? 1 : 0) << 4
             | (juce::int64) model.lane << 5 | (juce::int64) model.stepsPerBeat() << 11 | (juce::int64) tempoShown << 16
             | (juce::int64) blink << 27 | (juce::int64) (model.running() ? 1 : 0) << 28 | (juce::int64) (model.led + 1) << 29
             | (juce::int64) (model.version & 0xffff) << 40 | (juce::int64) model.shownPart (false) << 58;
    }

    mutable int romCount = 4, tempoShown = 120;
};

//==============================================================================
// CR-78 (maqueta cr78_v1; panel de la S/N 935492, CR-78/Panel/SOURCES.md): marco de nogal, panel negro, cuatro columnas
// (VARIATION / MEASURE; deslizadores, PROGRAMMER y PROGRAM RHYTHM; ACCENT, TEMPO y CANCEL VOICE; POWER, FADE y START/STOP)
// y las dos filas de teclas de ritmo en color. Panel de 1130 px (el aparato, 1,50 : 1)
namespace Cr78Look
{
    inline const juce::Colour wood { 0xff6b3b1f }, wood2 { 0xff874c28 }, panel { 0xff151515 }, print { 0xffe6e6e2 }, orange { 0xfff08a2a },
                              rule { 0xff9a9a95 }, cream { 0xffefe8d4 }, creamEdge { 0xff8b8776 }, blue { 0xff2f7fd8 },
                              yellow { 0xfff2c230 }, red { 0xffe2402c }, green { 0xff21a05a }, white { 0xfff1f1ec }, grey { 0xffb9b9b4 },
                              pointer { 0xffff3a2a };
}

struct Cr78Face : DkFace
{
    explicit Cr78Face (DkModel& m) : DkFace (m, 1130.0f, "CR-78")
    {
        using namespace Cr78Look;
        const auto styleRotary = [] (DkControl& c)
        {
            c.skirt = juce::Colour (0xff1c1c1c);
            c.cap = juce::Colour (0xff262626);
            c.pointer = pointer;
            c.labelColour = print;
            c.selColour = orange;
        };

        // VARIATION (cr78Variation; posiciones en el orden del parámetro, en sentido horario desde abajo), MEASURE, AUTO/MANUAL
        auto& variation = make (K::rotary, "cr78Variation", "Variation", {}, 114, 114, 92, 62);
        variation.r = 22.0f;
        variation.labelR = 50.0f;
        styleRotary (variation);
        variation.positions = { { 180.0f, "OFF" }, { -145.0f, "RHYTHM A" + DkLook::utf8 ("\xe2\x87\x84") + "B", 1 }, { -115.0f, "BREAK", 1 },
                                { -80.0f, "1" }, { -55.0f, "2" }, { -30.0f, "3" }, { 0.0f, "4" }, { 30.0f, "5" }, { 55.0f, "6" },
                                { 80.0f, "7" }, { 100.0f, "HB", -1 }, { 125.0f, "SD", -1 } };
        auto& measure = make (K::rotary, "cr78Measure", "Measure", {}, 114, 250, 44, 36);
        measure.r = 18.0f;
        measure.labelR = 30.0f;
        styleRotary (measure);
        measure.positions = { { -80.0f, "2" }, { -40.0f, "4" }, { 0.0f, "8" }, { 40.0f, "12" }, { 80.0f, "16" } };
        auto& fillMode = make (K::lever, "cr78FillMode", "Auto / Manual", {}, 114, 321, 16.0f, 21.0f);
        fillMode.w = 24.0f;
        fillMode.h = 34.0f;
        fillMode.horizontal = false;
        auto& manualKey = key (114, 401, 60, 50, cream, "MANUAL: with the AUTO / MANUAL switch at MANUAL, the variation (VARIATION) "
                               "plays in the next measure, from its first beat.");
        manualKey.named ("MANUAL");
        manualKey.onPress = [this] (juce::ModifierKeys) { model.koni.cr78Manual(); };
        manualKey.frame = creamEdge;

        // Deslizadores: VOLUME = outputGain; BALANCE (drumBalance) y ADD VOICE (cr78Metallic, drumTambourine, drumGuiro)
        const auto styleSlider = [] (DkControl& c)
        {
            c.capFill = white;
            c.capLine = juce::Colour (0xff888888);
            c.tick = juce::Colour (0xffbdbdb6);
        };
        styleSlider (slider ("outputGain", 258, 99, 82, "Volume"));
        styleSlider (slider ("drumBalance", 312, 99, 82, "Balance"));
        styleSlider (slider ("cr78Metallic", 410, 99, 82, "Metallic Beat"));
        styleSlider (slider ("drumTambourine", 470, 99, 82, "Tambourine"));
        styleSlider (slider ("drumGuiro", 530, 99, 82, "Guiro"));

        // PROGRAMMER: selector de instrumento (estado), interruptor de escritura (estado), CLEAR y la tira de pasos
        auto& inst = make (K::rotary, {}, "Instrument", "INSTRUMENTS SELECTOR (UI only): the instrument the step strip writes. ACCENT: "
                           "the accent of each step (a click on a step with hits accents them all, or removes their accent).",
                           300, 258, 62, 44);
        inst.r = 17.0f;
        inst.labelR = 30.0f;
        styleRotary (inst);
        inst.positions = { { -160.0f, "BD" }, { -125.0f, "SD", 1 }, { -95.0f, "RS", 1 }, { -62.0f, "HH", 1 }, { -30.0f, "CY" },
                           { 0.0f, "M" }, { 30.0f, "C" }, { 62.0f, "HB", -1 }, { 95.0f, "LB", -1 }, { 125.0f, "LC", -1 },
                           { 165.0f, "ACCENT", -1 } };
        inst.bindState (11,
                        [this] { if (model.accentLane) return 10;
                                 for (int i = 0; i < 10; ++i) if (lanes[i] == model.lane) return i;
                                 return 0; },
                        [this] (int i) { model.accentLane = i == 10; if (i < 10) model.lane = lanes[i]; });
        inst.learnable (MidiLearn::panel78Inst);
        auto& lock = lever (417, 246, 14, 40, false, 3, "MEMORY W/D / PLAY / ALL (UI only): with MEMORY W/D the step strip writes and "
                            "CLEAR clears the selected instrument; with ALL, CLEAR clears the whole rhythm; with PLAY the strip only "
                            "shows. The labels of this switch are partly illegible in the photo of the panel.");
        lock.slot = juce::Colour (0xff2a2a2a);
        lock.thumb = juce::Colour (0xffcfcfc9);
        lock.bindState (3, [this] { return model.lock78; }, [this] (int i) { model.lock78 = i; });
        lock.learnable (MidiLearn::panel78Lock);
        auto& clearKey = key (516, 240, 28, 28, cream, "CLEAR: clears the selected instrument (MEMORY W/D) or the whole rhythm (ALL) "
                              "of the rhythm that plays, at once (a factory rhythm asks first: it is copied to a free User slot).");
        clearKey.round = true;
        clearKey.frame = creamEdge;
        clearKey.named ("CLEAR");
        clearKey.onPress = [this] (juce::ModifierKeys)
        {
            if (model.lock78 == 1)
            {
                if (model.notify) model.notify ("CLEAR in PLAY", "Set the MEMORY W/D / PLAY / ALL switch to MEMORY W/D (one instrument) or ALL (the whole rhythm) to clear.");
                return;
            }
            model.confirmClear (model.lock78 == 2);
        };
        addSteps (DkSteps::Style::strip78, 378, 279, 16.0f * 10.5f, 12);
        // WRITE (TS-1 en el jack WRITE de atrás, OM p. 3 F y p. 5): en PLAY, o parado, toca el instrumento elegido; en MEMORY
        // W/D en marcha, lo escribe en el paso que suena (o el acento del paso, con ACCENT), y se va sumando en cada vuelta
        auto& write = key (180, 401, 30, 30, cream, "WRITE (the TS-1 pedal of the WRITE jack, OM p. 5): with PLAY, or stopped, it "
                           "plays the selected instrument; with MEMORY W/D and the rhythm running, it writes it on the step that "
                           "plays (ACCENT: the accent of that step), and the beats add up at every repeat. Pedal: MIDI Learn.");
        write.round = true;
        write.frame = creamEdge;
        write.plays ([this] { return soundOfTs1(); });
        write.named ("WRITE");
        write.onPress = [this] (juce::ModifierKeys) { tapTs1(); };

        // PROGRAM RHYTHM I-IV = User 1-4 (las cuatro memorias del CR-78)
        for (int i = 0; i < 4; ++i)
        {
            auto& k = key (276 + 76.0f * (float) i, 368, 72, 36, yellow, "PROGRAM RHYTHM " + juce::String (juce::StringArray { "I", "II", "III", "IV" }[i])
                           + ": plays User " + juce::String (i + 1) + " (the CR-78 has 4 rhythm memories; User 5-8 are in the pattern list).");
            k.frame = juce::Colour (0xff8a6d12);
            k.lit = [this, i] { return model.patternParam (0) == model.userIndex (i); };
            k.named ("PROGRAM " + juce::String (i + 1));
            k.onPress = [this, i] (juce::ModifierKeys)
            {
                holdIfStopped();
                model.pickPattern (model.userIndex (i), false);
            };
        }

        // ACCENT = drumAccent (0 % = un acento suena como un paso normal: el OFF del CR-78); TEMPO = drumTempo
        auto& accent = knob ("drumAccent", 670, 160, 22, "Accent");
        accent.skirt = juce::Colour (0xff1c1c1c);
        accent.cap = juce::Colour (0xff262626);
        accent.pointer = pointer;
        accent.arc = orange;
        auto& tempo = knob ("drumTempo", 830, 162, 26, "Tempo");
        tempo.skirt = juce::Colour (0xff1c1c1c);
        tempo.cap = juce::Colour (0xff262626);
        tempo.pointer = pointer;
        tempo.arc = orange;

        // CANCEL VOICE (cr78Cancel*): teclas de enclavamiento; hundida = grupo callado en los ritmos preset
        static const char* cancelIds[4] { "cr78CancelCyHh", "cr78CancelBd", "cr78CancelSd", "cr78CancelCbCl" };
        for (int i = 0; i < 4; ++i)
        {
            const juce::String id (cancelIds[i]);
            auto& k = make (K::key, id, {}, {}, 652 + 90.0f * (float) i, 292, 18.0f, 18.0f);
            k.w = k.h = 32.0f;
            k.fill = cream;
            k.round = true;
            k.frame = creamEdge;
            // Enclavada: más honda, más oscura y con aro rojo (antes 3 px y un 12 % más oscura: había que escuchar el ritmo
            // para saber qué voces estaban calladas)
            k.downShift = 5.0f;
            k.downDarken = 0.45f;
            k.downRing = juce::Colour (0xffe8281e);
            k.down = [this, id] { return DkLook::choice (model.koni.apvts, id.toRawUTF8()) > 0; };
            // sin asignar: es un parámetro, y ParamMenu ya pone su menú
            k.onPress = [this, id] (juce::ModifierKeys)
            {
                if (auto* prm = model.koni.apvts.getParameter (id))
                    prm->setValueNotifyingHost (prm->getValue() > 0.5f ? 0.0f : 1.0f);
            };
        }

        // POWER (sin función), FADE IN / OUT (cr78FadeIn / Out: LONG arriba, OFF abajo), START/STOP
        auto& power = key (1048, 62, 22, 22, juce::Colour (0xff1c1c1c), "POWER: not used in software.");
        power.round = true;
        power.frame = juce::Colour (0xff444444);
        power.makeInert();
        for (const auto* id : { "cr78FadeIn", "cr78FadeOut" })
        {
            auto& f = make (K::lever, id, juce::String (id) == "cr78FadeIn" ? "Fade In" : "Fade Out", {},
                            juce::String (id) == "cr78FadeIn" ? 1018.0f : 1078.0f, 155, 11.0f, 27.0f);
            f.w = 14.0f;
            f.h = 46.0f;
            f.horizontal = false;
        }
        auto& start = key (1048, 264, 72, 56, cream, "START/STOP: starts and stops the rhythm; the rhythm keys stay selected. With "
                           "FADE IN / OUT, it fades in or fades out and then stops. With Sync on, the host transport also starts "
                           "and stops it.");
        start.frame = creamEdge;
        start.named ("START"); // en el aparato, también el pedal START/STOP
        start.onPress = [this] (juce::ModifierKeys) { model.startStop(); };

        // Teclas de ritmo (cr78Row1 / cr78Row2, una por fila, como el aparato: OM p. 2); CANCEL = Off de su fila
        for (size_t i = 0; i < row1().size(); ++i)
            addRhythmKey (576 + 66.0f * (float) i + 30.0f, 365, 60, 34, row1()[i], "cr78Row1", (int) i);
        for (size_t i = 0; i < row2().size(); ++i)
            addRhythmKey (240 + 66.0f * (float) i + 30.0f, 452, 60, 36, row2()[i], "cr78Row2", (int) i);
        auto& ab = make (K::lever, "cr78Ab", "Rhythm A / B", {}, 1066, 438, 22.0f, 10.0f);
        ab.w = 36.0f;
        ab.h = 12.0f;
        ab.horizontal = true;
        ab.slot = juce::Colour (0xff2a2a2a);
        ab.thumb = juce::Colour (0xffcfcfc9);
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        using namespace Cr78Look;
        const auto dimPrint = print.withAlpha (0.35f);
        // Marco de nogal y panel negro
        box (g, 0, 0, designW, designH, wood, 5.0f);
        for (int i = 0; i < 9; ++i)
            line (g, 4, 8 + 60.0f * (float) i, designW - 4, 14 + 58.0f * (float) i, wood2.withAlpha (0.35f), 1.0f);
        box (g, 14, 14, designW - 28, designH - 28, panel);
        line (g, 214, 22, 214, 478, rule, 1.2f);
        line (g, 980, 22, 980, 330, rule, 1.2f);

        // VARIATION / MEASURE
        text (g, 114, 34, "VARIATION", 10.0f, print);
        text (g, 114, 50, "FILL IN", 7.5f, print);
        {
            juce::Path arcPath, dashed;
            const auto c = d (114, 112);
            arcPath.addCentredArc (c.x, c.y, 40.0f * s, 40.0f * s, 0.0f, juce::degreesToRadians (-90.0f), juce::degreesToRadians (90.0f), true);
            const float dash[] = { 9.0f * s, 3.0f * s };
            juce::PathStrokeType (7.0f * s).createDashedStroke (dashed, arcPath, dash, 2);
            g.setColour (juce::Colour (0xffd8d8d0).withAlpha (0.8f));
            g.fillPath (dashed);
        }
        text (g, 176, 160, "ROLLING", 7.0f, print, true, 1);
        text (g, 114, 206, "MEASURE", 10.0f, print);
        line (g, 114, 274, 114, 300, rule, 1.2f);
        text (g, 134, 315, "AUTO", 7.0f, print, true, -1);
        text (g, 134, 334, "MANUAL", 7.0f, print, true, -1);
        line (g, 114, 340, 114, 372, rule, 1.2f);

        // Deslizadores
        text (g, 258, 40, "VOLUME", 9.5f, print);
        text (g, 312, 40, "BALANCE", 9.5f, print);
        // ADD VOICE abarca solo TAMBOURINE y GUIRO (foto de la S/N 935492): corchete con los extremos hacia abajo, sin pisar
        // el rótulo CY HH / METALLIC BEAT de la columna de la izquierda
        text (g, 500, 26, "ADD VOICE", 9.5f, print);
        line (g, 446, 30, 554, 30, print, 0.8f);
        line (g, 446, 30, 446, 34, print, 0.8f);
        line (g, 554, 30, 554, 34, print, 0.8f);
        text (g, 410, 30, "CY HH", 7.5f, orange);
        text (g, 410, 39, "METALLIC", 7.5f, orange);
        text (g, 410, 48, "BEAT", 7.5f, orange);
        text (g, 470, 46, "TAMBOURINE", 8.0f, print);
        text (g, 530, 46, "GUIRO", 8.0f, print);

        // PROGRAMMER
        outline (g, 226, 166, 330, 152, grey, 3.0f, 6.0f);
        box (g, 240, 172, 302, 14, panel, 0.0f);
        line (g, 246, 179, 316, 179, orange, 1.4f);
        line (g, 470, 179, 536, 179, orange, 1.4f);
        text (g, 393, 184, "PROGRAMMER", 12.0f, orange);
        text (g, 326, 196, "TRACK", 7.5f, print);
        const auto tracks = tracksLit();
        for (int i = 0; i < 4; ++i) // TRACK 1-4: parpadean con cada golpe de su pista (OM p. 3, elemento 20; p. 5)
        {
            led (g, 286 + 28.0f * (float) i, 206, (tracks >> i & 1) != 0, 3.2f, juce::Colour (0xffff2a14));
            text (g, 286 + 28.0f * (float) i, 222, juce::String (i + 1), 7.0f, print, false);
        }
        text (g, 300, 304, "INSTRUMENTS SELECTOR", 7.0f, print);
        text (g, 430, 232, "MEMORY W/D", 6.5f, print, true, -1);
        text (g, 430, 250, "PLAY", 6.5f, print, true, -1);
        text (g, 430, 268, "ALL", 6.5f, print, true, -1);
        text (g, 516, 218, "CLEAR", 8.0f, print);
        text (g, 180, 378, "WRITE", 7.0f, print); // pedal TS-1 (jack de atrás), junto a MANUAL
        text (g, 372, 288, model.accentLane ? juce::String ("AC") : laneLabel(), 7.0f, orange, true, 1);
        text (g, 462, 302, DkLook::utf8 ("1 \xc2\xb7 \xc2\xb7 \xc2\xb7 5 \xc2\xb7 \xc2\xb7 \xc2\xb7 9 \xc2\xb7 \xc2\xb7 \xc2\xb7 13 \xc2\xb7 \xc2\xb7 16"),
              6.0f, juce::Colour (0xff9a9a95), false);

        // PROGRAM RHYTHM
        outline (g, 226, 326, 330, 68, grey, 3.0f, 6.0f);
        box (g, 320, 320, 140, 12, panel, 0.0f);
        text (g, 390, 330, "PROGRAM RHYTHM", 8.5f, print);
        static const char* roman[4] { "I", "II", "III", "IV" };
        for (int i = 0; i < 4; ++i)
            text (g, 276 + 76.0f * (float) i, 346, roman[i], 9.0f, orange);

        // Serigrafía de marca y modelo, medida en la foto de la S/N 935492 (CR-78/Panel; cara x 205-1410 px de la foto =
        // 0-1130, factor 0,938; y: borde 180 px = 0, ACCENT 350 px = 114, factor 0,67): "Roland" (centro y 30), "CompuRhythm"
        // (y 51) y "CR-78" (y 82) en una columna centrada en x 875; la línea naranja sale de la izquierda a media altura de
        // "CR-78" (x 610-843) y una línea fina gris cierra el bloque sobre ACCENT y TEMPO. Texto plano, sin el logotipo
        text (g, 875, 30, "Roland", 14.0f, print);
        text (g, 875, 59, "CompuRhythm", 24.0f, orange, false);
        text (g, 875, 89, "CR-78", 21.0f, orange, false);
        line (g, 610, 82, 843, 82, orange, 1.4f);
        line (g, 600, 99, 970, 99, print.withAlpha (0.6f), 1.0f);
        text (g, 670, 114, "ACCENT", 10.0f, print);
        text (g, 830, 114, "TEMPO", 10.0f, print);
        text (g, 640, 196, "OFF", 7.0f, print, false);
        for (int i = 0; i <= 10; ++i)
            DkLook::text (g, polar (830, 162, 40, -135.0f + 27.0f * (float) i).translated (0.0f, 3.0f * s), juce::String (i), 7.0f, print, false, 0, s);
        // Piloto TEMPO, rojo como el original (en los paneles de cajas de ritmos se respetan los LED del aparato): en marcha,
        // se enciende en el primer tiempo del compás (OM p. 2); parado, fijo, porque también es el piloto de encendido (OM p. 8,
        // SN p. 29)
        led (g, 900, 122, ! model.koni.is78Running() || model.koni.get78Beat() == 0, 4.0f);
        line (g, 604, 222, 970, 222, rule, 1.0f);

        // CANCEL VOICE
        text (g, 787, 240, "CANCEL VOICE", 9.5f, print);
        line (g, 640, 236, 730, 236, print, 0.8f);
        line (g, 844, 236, 934, 236, print, 0.8f);
        static const char* cv[4][2] { { "CYMBAL", "HIGH HAT" }, { "BASS DRUM", "" }, { "SNARE DRUM", "" }, { "COW BELL", "CLAVES" } };
        for (int i = 0; i < 4; ++i)
        {
            text (g, 652 + 90.0f * (float) i, 258, cv[i][0], 8.0f, print);
            text (g, 652 + 90.0f * (float) i, 268, cv[i][1], 8.0f, print);
        }

        // POWER, FADE, START/STOP
        text (g, 1048, 40, "POWER", 9.0f, dimPrint);
        line (g, 990, 90, 1110, 90, rule, 1.0f);
        text (g, 1048, 108, "FADE", 9.0f, print);
        text (g, 1018, 124, "IN", 7.5f, print);
        text (g, 1078, 124, "OUT", 7.5f, print);
        text (g, 1048, 142, "LONG", 6.5f, print, false);
        text (g, 1048, 156, "SHORT", 6.5f, print, false);
        text (g, 1048, 172, "OFF", 6.5f, print, false);
        text (g, 1048, 226, "START/STOP", 9.0f, print);

        // Teclas de ritmo: rótulos (los que no tienen patrón, atenuados)
        outline (g, 560, 326, 544, 70, grey, 1.5f, 6.0f);
        for (size_t i = 0; i < row1().size(); ++i)
        {
            const auto& k = row1()[i];
            text (g, 576 + 66.0f * (float) i + 30.0f, 342, k.a, 8.0f, available (k) ? print : dimPrint);
        }
        outline (g, 226, 402, 878, 76, grey, 1.5f, 6.0f);
        for (size_t i = 0; i < row2().size(); ++i)
        {
            const auto& k = row2()[i];
            const auto x = 240 + 66.0f * (float) i + 30.0f;
            const auto c = available (k) ? print : dimPrint;
            if (k.b != nullptr)
            {
                text (g, x, 418, k.a, 7.5f, c);
                text (g, x, 428, k.b, 7.5f, c);
            }
            else
                text (g, x, 428, k.a, 7.5f, c);
        }
        text (g, 1066, 424, "RHYTHM", 8.5f, print);
        text (g, 1054, 458, "A", 7.5f, print);
        text (g, 1080, 458, "B", 7.5f, print);
    }

private:
    // Tecla de ritmo: rótulo A (y B en las dobles), patrón de cada nombre (nullptr = Off; "" = sin patrón) y color
    struct RhythmKey { const char* a; const char* b; const char* patternA; const char* patternB; juce::uint32 colour; };

    inline static const DrumSlot lanes[10] { DrumSlot::BD, DrumSlot::SD, DrumSlot::RS, DrumSlot::CH, DrumSlot::CY,
                                             DrumSlot::MA, DrumSlot::CL, DrumSlot::HT, DrumSlot::LT, DrumSlot::LC };
    juce::String laneLabel() const
    {
        static const char* labels[10] { "BD", "SD", "RS", "HH", "CY", "M", "C", "HB", "LB", "LC" };
        for (int i = 0; i < 10; ++i)
            if (lanes[i] == model.lane) return labels[i];
        return "BD";
    }

    static const std::vector<RhythmKey>& row1()
    {
        static const std::vector<RhythmKey> list {
            { "ROCK-1", nullptr, "Rock 1", nullptr, 0xff2f7fd8 }, { "ROCK-2", nullptr, "Rock 2", nullptr, 0xff2f7fd8 },
            { "ROCK-3", nullptr, "", nullptr, 0xff2f7fd8 },       { "ROCK-4", nullptr, "Rock 4", nullptr, 0xff2f7fd8 },
            { "DISCO-1", nullptr, "Disco", nullptr, 0xfff2c230 }, { "DISCO-2", nullptr, "", nullptr, 0xfff2c230 },
            { "CANCEL", nullptr, nullptr, nullptr, 0xffe2402c },
        };
        return list;
    }
    static const std::vector<RhythmKey>& row2()
    {
        static const std::vector<RhythmKey> list {
            { "WALTZ", nullptr, "Waltz", nullptr, 0xffb9b9b4 },        { "SHUFFLE", nullptr, "Shuffle", nullptr, 0xfff1f1ec },
            { "SLOW", "ROCK", "Slow Rock", nullptr, 0xfff1f1ec },      { "SWING", nullptr, "Swing", nullptr, 0xfff1f1ec },
            { "A-FOX TROT", "B-TANGO", "Foxtrot", "Tango", 0xfff1f1ec }, { "BOOGIE", nullptr, "Boogie", nullptr, 0xfff1f1ec },
            { "ENKA", nullptr, "", nullptr, 0xfff1f1ec },              { "BOSSA", "NOVA", "Bossa Nova", nullptr, 0xff21a05a },
            { "SAMBA", nullptr, "Samba", nullptr, 0xff21a05a },        { "A-MAMBO", "B-CHACHA", "Mambo", "Cha-Cha", 0xff21a05a },
            { "A-BEGUINE", "B-RHUMBA", "Beguine", "Rumba", 0xff21a05a }, { "CANCEL", nullptr, nullptr, nullptr, 0xffe2402c },
        };
        return list;
    }
    static bool available (const RhythmKey&) { return true; } // las 17 teclas suenan (Cr78Rhythms)
    static bool dual (const RhythmKey& k) { return k.patternB != nullptr; }
    // Rótulo de una tecla doble: "SLOW ROCK" es una sola tecla con el nombre en dos líneas, no una doble
    static juce::String keyName (const RhythmKey& k) { return k.b != nullptr && ! dual (k) ? juce::String (k.a) + " " + k.b : juce::String (k.a); }

    // Tecla de ritmo del CR-78: index-ésima de su fila (valor index + 1 del parámetro; CANCEL = 0, el ritmo de la fila para al
    // final del compás). Una tecla por fila; las de las dos filas suenan juntas (OM p. 2)
    // Con el CR-78 parado, una tecla de ritmo solo elige: suena con START (OM p. 4)
    void holdIfStopped() { if (! model.koni.is78Running()) model.koni.cr78SelectStopped(); }

    // TS-1 (OM p. 5, pasos 4-5): PLAY o parado = escucha del instrumento elegido; MEMORY W/D en marcha = escritura en tiempo
    // real en el paso que suena (el LED es el paso del compás: en los ritmos de 32 pasos, + 16 en el 2.º compás)
    bool isTs1Writing() const { return model.lock78 == 0 && model.koni.is78Running() && model.led >= 0; }
    LearnButtons::Sound soundOfTs1() const
    {
        return isTs1Writing() ? LearnButtons::Sound {} : DkModel::normalNote (model.tapNote());
    }
    void tapTs1()
    {
        if (isTs1Writing())
        {
            const auto& v = model.views[0];
            const auto second = v.present && v.rhythm.numSteps == 32 && model.playingPart() == 1;
            model.tapWrite (model.led + (second ? 16 : 0));
            return;
        }
        model.playOnce (soundOfTs1());
    }

    void addRhythmKey (float x, float y, float w, float h, const RhythmKey& k, const char* id, int index)
    {
        juce::String tip;
        if (k.patternA == nullptr)
            tip = "CANCEL: the rhythm of this row stops at the end of the measure.";
        else if (dual (k))
            tip = keyName (k) + " / " + k.b + ": RHYTHM A plays the first, RHYTHM B the second. A key of the other row plays together with it.";
        else
            tip = keyName (k) + ": its A or B version (RHYTHM A / B). A key of the other row plays together with it.";
        // Origen (Cr78Rhythms.h): teclas 0-13 transcritas de las partituras del manual; SAMBA, MAMBO / CHA CHA y BEGUINE /
        // RHUMBA (14-16), aún no: suenan con el ritmo de la Rhythm Library del mismo nombre
        if (k.patternA != nullptr)
            tip << "\n" << ((juce::String (id) == "cr78Row1" ? index : 6 + index) < 14
                                ? "CR-78 factory rhythm, transcribed from the scores in its Owner's Manual (p. 6-7)."
                                : "Not transcribed yet (the scan of its score is not readable): it plays the KoniSynth rhythm of "
                                  "the same name from the Rhythm Library.");
        auto& c = key (x, y, w, h, juce::Colour (k.colour), tip);
        c.frame = juce::Colour (0x88000000);
        const auto value = k.patternA == nullptr ? 0 : index + 1;
        if (value > 0)
            c.lit = [this, id, value] { return DkLook::choice (model.koni.apvts, id) == value; };
        c.named (value == 0 ? "CANCEL " + juce::String (id).getLastCharacters (1) : keyName (k));
        c.onPress = [this, id, value] (juce::ModifierKeys)
        {
            holdIfStopped();
            DkLook::setChoice (model.koni.apvts, id, value);
        };
    }

    juce::int64 decor() const override
    {
        // LED de tiempo, TRACK 1-4 (memoria que suena) y rótulo del instrumento de la tira
        return (model.koni.get78Beat() == 0 ? 1 : 0) + 2 * (juce::int64) model.patternParam (0) + 4096 * ((juce::int64) model.lane + (model.accentLane ? 100 : 0))
             + (model.koni.is78Running() ? (juce::int64) 1 << 40 : 0) + ((juce::int64) tracksLit() << 41);
    }

    // Pistas del PROGRAM RHYTHM que suena: las cuatro primeras voces con golpes, en el orden de los carriles (en el aparato,
    // en el orden en que se grabaron, OM p. 5; aquí ese orden no se guarda [E]). Bit k: la pista k + 1 golpea en el paso
    // en curso
    int tracksLit() const
    {
        const auto& v = model.views[0];
        if (! v.present || ! v.user || model.led < 0 || ! model.koni.is78Running()) return 0;
        const auto step = model.led + (v.rhythm.numSteps == 32 && model.playingPart() == 1 ? 16 : 0); // LED: 0-15 del compás
        auto mask = 0, k = 0;
        for (size_t l = 0; l < v.rhythm.lanes.size() && k < 4; ++l)
        {
            const auto& lane = v.rhythm.lanes[l];
            if (lane.find_first_not_of ('.') == std::string::npos) continue;
            if ((size_t) step < lane.size() && lane[(size_t) step] != '.') mask |= 1 << k;
            ++k;
        }
        return mask;
    }
};

//==============================================================================
// Mini Pops 7 (maqueta minipops7_v1; placa de la S/N 61376, Mini Pops 7/Panel/SOURCES.md): mejillas de nogal, placa de
// aluminio champán, insignia, cinco deslizadores, TEMPO, POWER y dos filas de nombres sobre diez teclas blancas. Panel de
// 1200 px (el aparato, 2,7 : 1). La placa de características (KEIO ELECTRONIC LAB.) va debajo del aparato, no en el panel
namespace MpLook
{
    inline const juce::Colour wood { 0xff4a2a18 }, wood2 { 0xff5e3622 }, print { 0xff1e1e1e }, red { 0xffc8322a }, blue { 0xff3d6fae },
                              yellow { 0xffe7c63c }, chrome { 0xffd9dadb }, keyColour { 0xfff3efe2 }, keyDown { 0xffddd8c8 },
                              edge { 0xff8d866c };
}

struct MiniPopsFace : DkFace
{
    explicit MiniPopsFace (DkModel& m) : DkFace (m, 1200.0f, "Mini Pops 7")
    {
        using namespace MpLook;
        // Deslizadores con escala 0-5-10: VOLUME = outputGain; QUIJADA, GUIRO, TAMBOURINE (mp*: nivel de las voces fijas) y BALANCE
        const auto mpSlider = [] (DkControl& c, juce::Colour insert)
        {
            c.chromeCap = true;
            c.capFill = insert;
            c.capW = 44.0f;
            c.capH = 22.0f;
            c.h = 140.0f;
        };
        mpSlider (slider ("outputGain", 604, 144, 140, "Volume"), yellow);
        mpSlider (slider ("drumQuijada", 282, 144, 140, "Quijada"), blue);
        mpSlider (slider ("drumGuiro", 382, 144, 140, "Guiro"), blue);
        mpSlider (slider ("drumTambourine", 482, 144, 140, "Tambourine"), blue);
        mpSlider (slider ("drumBalance", 706, 144, 140, "Balance"), yellow);

        // TEMPO = drumTempo (sin cifras en el aparato: SLOW / FAST y 11 puntos; los BPM, en la burbuja y el tooltip)
        auto& tempo = knob ("drumTempo", 883, 132, 26, "Tempo");
        tempo.ticks = false;
        tempo.arcShown = false;
        tempo.skirt = juce::Colour (0xff151515);
        tempo.cap = juce::Colour (0xff222222);
        tempo.pointer = juce::Colour (0xffdddddd);

        // POWER (sin función)
        auto& power = lever (1042, 119, 40, 62, false, 2, "POWER: not used in software.");
        power.makeInert();
        power.slot = juce::Colour (0xff232323);
        power.thumb = chrome;

        // Conmutador de fila (estado de la interfaz) y teclas de ritmo
        auto& row = lever (1068, 323, 40, 66, false, 2, "Row switch (UI only): the keys play the rhythms of the black row (green lamp) or "
                           "of the red row (red lamp). This reading of the panel is not verified on a unit. The lamps light for the "
                           "rows of the rhythms that play.");
        row.slot = juce::Colour (0xff232323);
        row.thumb = chrome;
        row.bindState (2, [this] { return model.rowMp; }, [this] (int i) { model.rowMp = i; });
        row.learnable (MidiLearn::panelMpRow);

        for (int i = 0; i < 10; ++i)
        {
            const auto blackIndex = DkLook::patternByName (blackRow()[i].pattern), redIndex = DkLook::patternByName (redRow()[i].pattern);
            juce::String tip = juce::String ("Rhythm key: ") + blackRow()[i].name + " (black row) / " + redRow()[i].name + " (red row); the "
                               "row switch at the right chooses. A click latches the rhythm (Pattern); a second latched key plays with "
                               "it (+ Pattern), the Mini Pops trick of holding two keys; a click on a latched key releases it.\n"
                               "They are the original rhythms, read from the diode matrix of the factory circuit diagram.";
            if (blackIndex == 0) tip << "\n" << blackRow()[i].name << ": " << DkLook::noPattern;
            if (redIndex == 0) tip << "\n" << redRow()[i].name << ": " << DkLook::noPattern;
            auto& k = key (kx + (float) i * kp + kw * 0.5f, 454, kw, 68, keyColour, tip);
            k.frame = edge;
            k.downShift = 8.0f;
            k.down = [this, blackIndex, redIndex]
            {
                const auto a = model.patternParam (0), b = model.patternParam (1);
                return (blackIndex > 0 && (a == blackIndex || b == blackIndex)) || (redIndex > 0 && (a == redIndex || b == redIndex));
            };
            k.dimmed = [this, blackIndex, redIndex] { return (model.rowMp == 0 ? blackIndex : redIndex) == 0; };
            k.named ("RHYTHM " + juce::String (i + 1));
            k.onPress = [this, blackIndex, redIndex] (juce::ModifierKeys)
            {
                const auto index = model.rowMp == 0 ? blackIndex : redIndex;
                if (index > 0)
                    model.latchPattern (index);
            };
        }
        auto& start = key (984, 446, 60, 52, juce::Colour (0xff7f8f99), "START (the legend is read from the photo, uncertain): stops the "
                           "rhythm (both latched keys released) and starts it again with the same rhythms.");
        start.frame = juce::Colour (0xff4a5560);
        start.named ("START");
        start.onPress = [this] (juce::ModifierKeys) { model.startStop(); };

        addSteps (DkSteps::Style::counterMp, kx, 374, 10.0f * kp, 24);
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        using namespace MpLook;
        const auto dimPrint = print.withAlpha (0.35f);
        box (g, 0, 0, designW, designH, wood, 6.0f);
        for (int i = 0; i < 10; ++i)
            line (g, 4, 6 + 52.0f * (float) i, designW - 4, 10 + 50.0f * (float) i, wood2.withAlpha (0.4f), 1.0f);
        const auto plate = rect (20, 8, designW - 40, 408);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8d0b3), 0.0f, plate.getY(), juce::Colour (0xffb8af90), 0.0f, plate.getBottom(), false));
        g.fillRoundedRectangle (plate, 3.0f * s);
        g.setColour (edge);
        g.drawRoundedRectangle (plate, 3.0f * s, 1.0f);
        for (int i = 0; i < 60; ++i) // aluminio cepillado
            line (g, 22, 14 + 6.7f * (float) i, designW - 22, 14 + 6.7f * (float) i, juce::Colours::white.withAlpha (0.12f), 0.4f);

        // Insignia
        box (g, 50, 72, 150, 50, juce::Colour (0xfff4f3ee), 3.0f);
        outline (g, 50, 72, 150, 50, edge, 1.5f, 3.0f);
        text (g, 125, 104, "MINI POPS", 20.0f, juce::Colour (0xff222222), false);
        // Marca y modelo: en el aparato están en la placa de la base ("MODEL Mini Pops 7 / KEIO ELECTRONIC LAB.", foto 3 de la
        // S/N 61376), no en el panel; se citan bajo la insignia en letra pequeña
        text (g, 125, 140, "Mini Pops 7", 9.0f, juce::Colour (0xff3a3a3a), true);
        text (g, 125, 154, "KEIO ELECTRONIC LAB.", 6.5f, juce::Colour (0xff3a3a3a), false);

        // Escalas de los deslizadores: los cinco funcionan, todos con la serigrafía entera (antes QUIJADA, GUIRO, TAMBOURINE y
        // BALANCE seguían atenuados como en la maqueta, cuando aún no tenían parámetro; el gris quiere decir "sin función")
        static const float xs[5] { 282, 382, 482, 604, 706 };
        static const char* names[5] { "QUIJADA", "GUIRO", "TAMBOURINE", "VOLUME", "BALANCE" };
        for (int k = 0; k < 5; ++k)
        {
            const auto x = xs[k];
            const auto c = print;
            for (int i = 0; i <= 10; ++i)
                line (g, x - 30, 74 + 14.0f * (float) i, x + 30, 74 + 14.0f * (float) i, juce::Colour (0xff3a3a3a).withAlpha (0.7f), 0.7f);
            text (g, x + 36, 78, "10", 7.0f, c, false, -1);
            text (g, x + 36, 147, "5", 7.0f, c, false, -1);
            text (g, x + 36, 217, "0", 7.0f, c, false, -1);
            text (g, x, 244, names[k], 10.0f, c);
        }

        // TEMPO: 11 puntos y disco cromado
        for (int i = 0; i <= 10; ++i)
        {
            g.setColour (juce::Colour (0xff222222));
            g.fillEllipse (juce::Rectangle<float> (4.0f * s, 4.0f * s).withCentre (polar (883, 140, 56, -135.0f + 27.0f * (float) i)));
        }
        g.setColour (chrome);
        g.fillEllipse (juce::Rectangle<float> (80.0f * s, 80.0f * s).withCentre (d (883, 140)));
        g.setColour (juce::Colour (0xff888888));
        g.drawEllipse (juce::Rectangle<float> (80.0f * s, 80.0f * s).withCentre (d (883, 140)), 1.0f);
        text (g, 842, 212, "SLOW", 8.0f, print);
        text (g, 926, 212, "FAST", 8.0f, print);
        text (g, 883, 236, "TEMPO", 10.0f, print);
        text (g, 1042, 78, "ON", 8.0f, dimPrint);
        text (g, 1042, 170, "POWER", 9.5f, dimPrint);

        // Nombres de ritmo: fila negra y fila roja (los que no tienen patrón, atenuados)
        for (int i = 0; i < 10; ++i)
        {
            const auto cx = kx + (float) i * kp + kw * 0.5f;
            text (g, cx, 306, blackRow()[i].name, 10.0f, DkLook::patternByName (blackRow()[i].pattern) > 0 ? print : dimPrint);
            text (g, cx, 348, redRow()[i].name, 10.0f, DkLook::patternByName (redRow()[i].pattern) > 0 ? red : red.withAlpha (0.35f));
        }
        // Rayos y pilotos: verde = suena un ritmo de la fila negra; rojo = de la fila roja
        lightning (g, 962, 304, print);
        lightning (g, 962, 346, red);
        const auto [blackOn, redOn] = rowsPlaying();
        lamp (g, 1002, 303, blackOn, juce::Colour (0xff2bd36a), juce::Colour (0xff0e2a1a));
        lamp (g, 1002, 345, redOn, juce::Colour (0xffff3a2a), juce::Colour (0xff3a0e0a));
        // Contador (añadido de KoniSynth) y marcas sobre las teclas
        outline (g, kx - 2, 372, 10.0f * kp + 60, 28, juce::Colour (0xff6b5a2a).withAlpha (0.6f), 1.0f, 3.0f);
        text (g, kx + 10.0f * kp + 6, 384, "COUNTER", 7.0f, print, true, -1);
        text (g, kx + 10.0f * kp + 6, 394, "KoniSynth", 7.0f, print, false, -1);
        for (int i = 0; i < 10; ++i)
        {
            const auto cx = kx + (float) i * kp + kw * 0.5f;
            juce::Path tri;
            tri.addTriangle (d (cx - 4, 410), d (cx + 4, 410), d (cx, 404));
            g.setColour (juce::Colour (0xff555555));
            g.fillPath (tri);
        }
        text (g, 984, 412, "START", 7.0f, juce::Colour (0xffdddddd));
    }

private:
    struct Name { const char* name; const char* pattern; };
    static constexpr float kx = 60.0f, kp = 86.0f, kw = 82.0f;

    // Nombres impresos en el aparato ("MERINGUE" incluido) y su ritmo de fábrica en la biblioteca (miniPopsRhythms)
    static const std::array<Name, 10>& blackRow()
    {
        static const std::array<Name, 10> list { {
            { "WALTZ", "Mini Pops Waltz" },
            { "SAMBA", "Mini Pops Samba" },
            { "MAMBO", "Mini Pops Mambo" },
            { "RUMBA", "Mini Pops Rumba" },
            { "TANGO", "Mini Pops Tango" },
            { "BOSSANOVA", "Mini Pops Bossa Nova" },
            { "ROCK 1", "Mini Pops Rock 1" },
            { "ROCK 3", "Mini Pops Rock 3" },
            { "MARCH 2/4", "Mini Pops March 2/4" },
            { "SWING", "Mini Pops Swing" },
        } };
        return list;
    }
    static const std::array<Name, 10>& redRow()
    {
        static const std::array<Name, 10> list { {
            { "JAZZ WALTZ", "Mini Pops Jazz Waltz" },
            { "MERINGUE", "Mini Pops Meringue" },
            { "CHA CHA", "Mini Pops Cha Cha" },
            { "BEGUINE", "Mini Pops Beguine" },
            { "HABANERA", "Mini Pops Habanera" },
            { "SLOW ROCK", "Mini Pops Slow Rock" },
            { "ROCK 2", "Mini Pops Rock 2" },
            { "ROCK 4", "Mini Pops Rock 4" },
            { "MARCH 6/8", "Mini Pops March 6/8" },
            { "LATIN SWING", "Mini Pops Latin Swing" },
        } };
        return list;
    }

    // ¿Suena algún ritmo de la fila negra / de la roja? (con dos ritmos de filas distintas, los dos pilotos)
    std::pair<bool, bool> rowsPlaying() const
    {
        auto blackOn = false, redOn = false;
        for (int k = 0; k < 2; ++k)
        {
            const auto p = model.patternParam (k);
            if (p <= 0) continue;
            for (int i = 0; i < 10; ++i)
            {
                blackOn = blackOn || DkLook::patternByName (blackRow()[(size_t) i].pattern) == p;
                redOn = redOn || DkLook::patternByName (redRow()[(size_t) i].pattern) == p;
            }
        }
        return { blackOn, redOn };
    }

    void lamp (juce::Graphics& g, float x, float y, bool on, juce::Colour lit, juce::Colour off) const
    {
        const auto c = d (x, y);
        if (on)
        {
            g.setColour (lit.withAlpha (0.25f));
            g.fillEllipse (juce::Rectangle<float> (40.0f * s, 40.0f * s).withCentre (c));
        }
        g.setColour (on ? lit : off);
        g.fillEllipse (juce::Rectangle<float> (26.0f * s, 26.0f * s).withCentre (c));
        g.setColour (juce::Colour (0xff555555));
        g.drawEllipse (juce::Rectangle<float> (26.0f * s, 26.0f * s).withCentre (c), 1.0f);
    }

    // Rayo serigrafiado junto a los pilotos
    void lightning (juce::Graphics& g, float x, float y, juce::Colour c) const
    {
        juce::Path p;
        p.startNewSubPath (d (x + 3, y - 9));
        p.lineTo (d (x - 3, y));
        p.lineTo (d (x + 2, y));
        p.lineTo (d (x - 3, y + 9));
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (1.6f * s));
    }

    juce::int64 decor() const override
    {
        const auto [blackOn, redOn] = rowsPlaying();
        return (blackOn ? 1 : 0) + (redOn ? 2 : 0);
    }
};

//==============================================================================
// PAiA 3750 Programmable Drum Set (foto de la portada del manual 3750A y vídeo de una unidad, User/Drum Machine/PAiA-3750/
// MANUAL-NOTES.md §2.1): tapa negra con el rótulo PROGRAMMABLE DRUM SET, laterales de madera y, delante, la tira crema con los
// 12 pads táctiles en 2 filas (DRUMS: 4 columnas; CONTROL: 2), PROGRAM (pulsador rojo y su LED), SCORE 1/2, SAVE y TEMPO.
// Los 6 trimmers internos de ajuste (R7 ... R48) van en la tapa, rotulados como añadido de KoniSynth (en el aparato están
// dentro de la caja). Los pads mandan su toque al secuenciador del motor (PaiaSequencer)
namespace PaiaLook
{
    inline const juce::Colour lid { 0xff17181a }, ink { 0xffe8e6df }, strip { 0xffd9cfb0 }, pad { 0xfff1ead4 },
                              padInk { 0xff1b1b1b }, wood { 0xffa8743e }, wood2 { 0xff7d5228 }, red { 0xffd9281c };
}

struct PaiaFace : DkFace
{
    explicit PaiaFace (DkModel& m) : DkFace (m, 1000.0f, "PAiA")
    {
        using namespace PaiaLook;
        // Pads: { columna, fila, rótulo (1 o 2 líneas), índice PaiaSequencer::Pad }
        struct Pad { int col, row; const char* a; const char* b; int index; const char* tip; };
        static const Pad pads[] {
            { 0, 0, "ACCENT", "BASS", 6, "ACCENT BASS: the BASS with a pulse 3.4 times larger (+10.6 dB, and the drum saturates a little)." },
            { 1, 0, "TOM", nullptr, 2, "TOM." },
            { 2, 0, "CONGA", nullptr, 3, "CONGA." },
            { 3, 0, "CLAVE", nullptr, 1, "CLAVE." },
            { 4, 0, "REPEAT", nullptr, PaiaSequencer::repeat, "REPEAT. In PROGRAM: marks the end of the pattern (its length, 1-64 "
              "events) and goes back to the first event. Playing: back to the beginning at once; with BRIDGE held, to the beginning of "
              "the bridge." },
            { 5, 0, "PLAY", nullptr, PaiaSequencer::play, "PLAY: plays the pattern chosen with SCORE, one event per sixteenth of the "
              "BPM (the TEMPO knob). It latches: RESET stops it." },
            { 0, 1, "BASS", nullptr, 4, "BASS." },
            { 1, 1, "SNARE", nullptr, 5, "SNARE: noise through its gate and band-pass, over the TOM (a diode fires the TOM too, as on "
              "the original)." },
            { 2, 1, "WOOD", "BLOCK", 0, "WOOD BLOCK." },
            { 3, 1, "REST", nullptr, PaiaSequencer::rest, "REST. In PROGRAM: writes an empty event. Otherwise: steps one event by "
              "hand and plays it; held, it plays at the TEMPO rate (a PLAY that does not latch)." },
            { 4, 1, "RESET", nullptr, PaiaSequencer::reset, "RESET: event counter to 0, leaves PROGRAM, BRIDGE and PLAY. Always "
              "RESET first. Hold BRIDGE and touch RESET to enter the bridge (its LED lights)." },
            { 5, 1, "BRIDGE", nullptr, PaiaSequencer::bridge, "BRIDGE (hold it): held when the pattern repeats, the bridge "
              "plays; it goes back to the main pattern at the end of the bridge unless BRIDGE is still held. Held while touching "
              "RESET: bridge mode, to program it (or play it first, as an intro). With the mouse: Shift + click keeps it held "
              "until you click it again." },
        };
        for (const auto& pd : pads)
        {
            const auto x = padX + (float) pd.col * padPitch + (pd.col >= 4 ? groupGap : 0.0f);
            const auto y = pd.row == 0 ? rowTop : rowBottom;
            juce::String tip (pd.tip);
            tip << (pd.index < Paia3750::numSounds
                        ? " In PROGRAM (after RESET): writes this sound as the next event; held, it writes again at the TEMPO rate. "
                          "Otherwise it just plays."
                        : "");
            auto& k = key (x, y, padW, padH, pad, tip);
            k.frame = padInk;
            k.downShift = 1.0f;
            k.caption = pd.b != nullptr ? juce::String (pd.a) + " " + pd.b : juce::String (pd.a); // dos palabras: una línea, más pequeña
            k.captionPx = pd.b != nullptr ? 6.5f : 8.5f;
            k.captionColour = padInk;
            const auto index = pd.index;
            k.plays ([index] { return LearnButtons::Sound { LearnButtons::Sound::Kind::paiaPad, index }; });
            k.named (k.caption);
            k.onPress = [this, index] (juce::ModifierKeys) { model.koni.paiaTouch (index, true); };
            k.onRelease = [this, index] { model.koni.paiaTouch (index, false); };
            if (index == PaiaSequencer::bridge)
                holdWithShift (k);
            if (index == PaiaSequencer::play)
            {
                k.plays ({}); // antes hay que apartar la lista de ritmos: lo hace el panel
                k.named (k.caption);
                k.onPress = [this] (juce::ModifierKeys)
                {
                    model.parkListForPaia();
                    model.koni.paiaTouch (PaiaSequencer::play, true);
                };
                k.lit = [this] { return (model.koni.getPaiaLeds() & 4) != 0; };
            }
        }
        // PROGRAM: pulsador mecánico S2 (rojo)
        auto& program = key (programX, rowTop + 2, 26, 26, red, "PROGRAM: programming mode (its LED lights). Touch RESET first, then "
                             "PROGRAM, then enter the events one by one with the pads, REST included, and REPEAT at the end. "
                             "Without RESET, it edits from the event reached with REST.");
        program.round = true;
        program.frame = juce::Colour (0xff5a0d08);
        program.named ("PROGRAM");
        program.onPress = [this] (juce::ModifierKeys) { model.koni.paiaTouch (PaiaSequencer::program, true); };
        program.onRelease = [this] { model.koni.paiaTouch (PaiaSequencer::program, false); };

        // SCORE 1/2 y SAVE (interruptores deslizantes)
        auto& score = lever (scoreX, 400, 22, 50, false, 2, "SCORE 1 / 2: which of the two patterns (each with its own bridge) plays "
                             "and is programmed. It can change while playing.");
        score.bindState (2, [this] { return model.koni.getPaiaScore(); }, [this] (int i) { model.koni.setPaiaScore (i); });
        score.named ("SCORE");
        auto& save = lever (saveX, 400, 22, 50, false, 2, "SAVE: on (up), the memory is kept with the project, as its battery keeps "
                            "it on the original; off, it is lost when the project is closed, as when the unit is switched off.");
        save.bindState (2, [this] { return model.koni.getPaiaSave() ? 0 : 1; }, [this] (int i) { model.koni.setPaiaSave (i == 0); });
        save.named ("SAVE");

        // TEMPO = drumTempo (en el aparato "off" ... "max", hasta ~11 eventos/s; aquí un evento = una semicorchea del BPM)
        auto& tempo = knob ("drumTempo", tempoX, 398, 22, "Tempo", "TEMPO: the event rate, one event per sixteenth of the BPM (the "
                            "original goes from slow to about 11 events per second, 165 BPM here). Also the repeat rate of a pad "
                            "held in PROGRAM.");
        tempo.ticks = false;
        tempo.arcShown = false;
        tempo.skirt = juce::Colour (0xff0d0d0d);
        tempo.cap = juce::Colour (0xff1e1e1e);

        // Trimmers internos (KoniSynth: en el aparato, dentro de la caja)
        static const std::array<std::pair<const char*, const char*>, 6> trims { { { "paiaWbSustain", "R7 WB" }, { "paiaClaveSustain", "R15 CLAVE" },
                                                                                  { "paiaTomSustain", "R23 TOM" }, { "paiaCongaSustain", "R31 CONGA" },
                                                                                  { "paiaBassSustain", "R39 BASS" }, { "paiaSnareNoise", "R48 SNARE" } } };
        for (size_t i = 0; i < trims.size(); ++i)
        {
            auto& t = knob (trims[i].first, trimX + (float) (i % 3) * 70.0f, 66.0f + (float) (i / 3) * 78.0f, 13, trims[i].second);
            t.skirt = juce::Colour (0xff3a3a3a);
            t.cap = juce::Colour (0xffd8d0b8);
            t.pointer = juce::Colour (0xff222222);
        }
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope;
        using namespace PaiaLook;
        // Laterales de madera y tapa negra
        box (g, 0, 0, designW, designH, wood2, 4.0f);
        box (g, 0, 0, 36, designH, wood, 3.0f);
        box (g, designW - 36, 0, 36, designH, wood, 3.0f);
        for (int i = 0; i < 14; ++i)
        {
            line (g, 6 + 2.0f * (float) i, 4, 4 + 2.2f * (float) i, designH - 4, wood2.withAlpha (0.35f), 0.6f);
            line (g, designW - 30 + 2.0f * (float) i, 4, designW - 32 + 2.2f * (float) i, designH - 4, wood2.withAlpha (0.35f), 0.6f);
        }
        box (g, 36, 0, designW - 72, 318, lid, 2.0f);
        // Marca (texto) y rótulo en su marco redondeado
        text (g, 92, 40, "PAiA", 22.0f, ink);
        g.setColour (ink);
        g.drawRoundedRectangle (rect (250, 96, 330, 104), 30.0f * s, 4.0f * s);
        box (g, 236, 136, 30, 26, lid, 0.0f);
        box (g, 564, 136, 30, 26, lid, 0.0f);
        text (g, 415, 140, "PROGRAMMABLE", 24.0f, ink, false);
        text (g, 415, 178, "DRUM SET", 24.0f, ink, false);
        // Trimmers internos
        outline (g, trimX - 40, 28, 210, 164, ink.withAlpha (0.25f), 1.0f, 4.0f);
        text (g, trimX + 70, 22, "INTERNAL TRIMMERS (KoniSynth)", 7.0f, ink.withAlpha (0.6f));
        text (g, trimX + 70, 186, "SUSTAIN: turn up for a longer ring", 6.5f, ink.withAlpha (0.5f), false);
        static const char* trimNames[6] { "R7 WOOD BLOCK", "R15 CLAVE", "R23 TOM", "R31 CONGA", "R39 BASS", "R48 SNARE" };
        for (int i = 0; i < 6; ++i)
            text (g, trimX + (float) (i % 3) * 70.0f, 98.0f + (float) (i / 3) * 78.0f, trimNames[i], 6.5f, ink.withAlpha (0.8f));
        // Corchetes DRUMS / CONTROL y rótulos de la derecha
        const auto bracket = [&] (float x1, float x2, const char* name)
        {
            line (g, x1, 300, x2, 300, ink, 2.0f);
            line (g, x1, 300, x1, 312, ink, 2.0f);
            line (g, x2, 300, x2, 312, ink, 2.0f);
            box (g, (x1 + x2) * 0.5f - 34, 294, 68, 12, lid, 0.0f);
            text (g, (x1 + x2) * 0.5f, 303, name, 7.5f, ink);
        };
        bracket (padX - padW * 0.5f, padX + 3.0f * padPitch + padW * 0.5f, "DRUMS");
        bracket (padX + 4.0f * padPitch + groupGap - padW * 0.5f, padX + 5.0f * padPitch + groupGap + padW * 0.5f, "CONTROL");
        text (g, programX, 303, "PROGRAM", 7.5f, ink);
        text (g, scoreX, 303, "SCORE", 7.5f, ink);
        text (g, saveX, 303, "SAVE", 7.5f, ink);
        text (g, tempoX, 303, "TEMPO", 7.5f, ink);
        // Tira de los pads
        box (g, 36, 318, designW - 72, 182, strip, 0.0f);
        outline (g, 36, 318, designW - 72, 182, juce::Colour (0xff8c8268), 1.0f, 0.0f);
        // LED PROGRAM y BRIDGE
        const auto leds = model.koni.getPaiaLeds();
        led (g, programX, rowBottom, (leds & 1) != 0, 4.0f);
        line (g, programX + 22, rowTop - 22, programX + 22, rowBottom + 22, padInk, 1.2f);
        led (g, padX + 5.0f * padPitch + groupGap + padW * 0.5f - 12, rowBottom, (leds & 2) != 0, 3.5f);
        // SCORE y SAVE: rótulos de las posiciones
        text (g, scoreX - 20, 378, "1", 7.5f, padInk, true, 1);
        text (g, scoreX - 20, 426, "2", 7.5f, padInk, true, 1);
        text (g, saveX - 20, 378, "on", 7.5f, padInk, true, 1);
        text (g, saveX - 20, 426, "off", 7.5f, padInk, true, 1);
        text (g, tempoX - 30, 440, "off", 7.0f, padInk, false);
        text (g, tempoX + 30, 440, "max", 7.0f, padInk, false);
        // Contador de eventos (KoniSynth: el aparato no lo muestra)
        text (g, 92, 488, "EVENT " + juce::String (model.koni.getPaiaCounter() + 1).paddedLeft ('0', 2) + " / 64  (KoniSynth)", 7.0f,
              padInk.withAlpha (0.6f), false, -1);
    }

private:
    static constexpr float padX = 96.0f, padPitch = 98.0f, padW = 82.0f, padH = 44.0f, groupGap = 14.0f, rowTop = 368.0f,
                           rowBottom = 432.0f, programX = 712.0f, scoreX = 790.0f, saveX = 846.0f, tempoX = 912.0f, trimX = 770.0f;

    // BRIDGE se toca a la vez que RESET o REPEAT, y con el ratón no se pueden mantener dos pads: Mayúsculas + clic lo deja
    // pulsado hasta el clic siguiente
    void holdWithShift (DkControl& bridge)
    {
        // sin asignar aquí: ya lleva su nombre
        bridge.onPress = [this] (juce::ModifierKeys mods)
        {
            bridgeStaysHeld = mods.isShiftDown() && ! model.koni.isPaiaHeld (PaiaSequencer::bridge);
            model.koni.paiaTouch (PaiaSequencer::bridge, true);
        };
        bridge.onRelease = [this]
        {
            if (! bridgeStaysHeld)
                model.koni.paiaTouch (PaiaSequencer::bridge, false);
        };
        bridge.lit = [this] { return model.koni.isPaiaHeld (PaiaSequencer::bridge); };
    }

    bool bridgeStaysHeld = false;

    juce::int64 decor() const override
    {
        const auto held = model.koni.isPaiaHeld (PaiaSequencer::bridge) ? 1 : 0;
        return model.koni.getPaiaLeds() + 8 * held + 16 * model.koni.getPaiaCounter();
    }
};

#include "DmxFace.h" // Oberheim DMX: usa DkFace y DkModel
#include "SdsvFace.h" // Simmons SDS-V, igual

//==============================================================================
// Lateral auxiliar a la izquierda de cada cara (común a todos los kits; no es del aparato): comodidades junto al panel fiel.
// Ancho fijo de diseño (auxW, 240 de 500 de alto; antes 340-420 según el kit). Arriba, el selector de kit (drumModel),
// Velocity <-> Accent y GM channel 10 (antes en la cabecera de la sección). Pattern y + Pattern (desplegables con todos
// los ritmos y User 1-8), Play/Stop y Sync, Edit Rhythms..., y una rejilla de 2 columnas con Swing y EXTRAS (Tune, Decay y
// Tone; Snappy en CR-78 y Mini Pops 7; Accent en el Mini Pops 7, que no lo tiene en el panel), atenuados en su valor
// neutro. El mapa de teclas y las notas del kit, en el tooltip de KEYS
struct DkSoftware : juce::Component
{
    static constexpr float auxW = 240.0f;
    static constexpr int numExtraKnobs = 6;
    static constexpr int tempoExtra = 5; // solo en el SDS-V: su rack no tiene mando de tempo

    explicit DkSoftware (DkModel& m)
        : model (m), apvts (m.koni.apvts),
          sync (apvts, "rhythmSync", "Sync"), freeRun (apvts, "rhythmFree", "Free run"),
          velocity (apvts, "drumVelocity", "Velocity <-> Accent"),
          ch10 (apvts, "drumCh10", "GM channel 10")
    {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("drumModel")))
            kitBox.addItemList (choice->choices, 1); // los items deben existir antes del attachment
        kitBox.setTooltip (paramTooltip (apvts, "drumModel"));
        addAndMakeVisible (kitBox);
        menus.push_back (std::make_unique<ParamMenu> (apvts, "drumModel", kitBox));
        kitAttachment = std::make_unique<APVTS::ComboBoxAttachment> (apvts, "drumModel", kitBox);
        addAndMakeVisible (velocity);
        addAndMakeVisible (ch10);
        // Casillas sobre el fondo oscuro del lateral: texto claro fijo (los colores del skin claro no se leerían)
        for (juce::ToggleButton* t : { &sync, &freeRun, &velocity, &ch10 })
            styleToggle (*t);
        playStop.setTooltip ("Play / Stop: stops what plays (a Rhythm Library rhythm, or the memory of the drum machine) and starts "
                             "it again, like START/STOP on the panel. The Rhythm Library is KoniSynth's: choosing one of its rhythms "
                             "writes nothing in the drum machine, and the panel keys never change it.");
        playStop.onClick = [this] { model.startStop(); };
        addAndMakeVisible (playStop);
        editRhythms.setTooltip ("Open the rhythm editor: draw your own rhythms (User 1-8) on a grid of instrument lanes and "
                                "steps. Each one is a MIDI file you can also edit elsewhere.");
        editRhythms.onClick = [this] { if (onEditRhythms) onEditRhythms(); };
        addAndMakeVisible (editRhythms);
        // TR-909: ROM de charles y platillos (las aporta el usuario). Locate... abre el menú de la carpeta del editor
        romLocate.setTooltip (romTip);
        romLocate.onClick = [this] { if (onRomMenu) onRomMenu (romLocate); };
        romRescan.setTooltip ("Read the ROM folder of the kit again (after copying the files into it).");
        romRescan.onClick = [this] { rescanRoms(); };
        // TR-727 / TR-707: PLAYBACK (DAC Hold / Smooth) y KEYS & NOTES (mapa de teclas), desplegables de sus parámetros
        for (auto [box, id] : { std::pair<juce::ComboBox*, const char*> { &interp727, "d727Interp" }, { &noteMap727, "d727NoteMap" },
                                { &interp707, "d707Interp" }, { &noteMap707, "d707NoteMap" },
                                { &interpDmx, "dmxInterp" }, { &noteMapDmx, "dmxNoteMap" }, { &mixDmx, "dmxMix" },
                                { &outputSdsv, SdsvParams::outputId } })
        {
            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (id)))
                box->addItemList (choice->choices, 1); // los items deben existir antes del attachment
            box->setTooltip (paramTooltip (apvts, id));
            addChildComponent (*box);
            menus.push_back (std::make_unique<ParamMenu> (apvts, id, *box));
        }
        interp727Attachment = std::make_unique<APVTS::ComboBoxAttachment> (apvts, "d727Interp", interp727);
        noteMap727Attachment = std::make_unique<APVTS::ComboBoxAttachment> (apvts, "d727NoteMap", noteMap727);
        interp707Attachment = std::make_unique<APVTS::ComboBoxAttachment> (apvts, "d707Interp", interp707);
        noteMap707Attachment = std::make_unique<APVTS::ComboBoxAttachment> (apvts, "d707NoteMap", noteMap707);
        interpDmxAttachment = std::make_unique<APVTS::ComboBoxAttachment> (apvts, "dmxInterp", interpDmx);
        noteMapDmxAttachment = std::make_unique<APVTS::ComboBoxAttachment> (apvts, "dmxNoteMap", noteMapDmx);
        mixDmxAttachment = std::make_unique<APVTS::ComboBoxAttachment> (apvts, "dmxMix", mixDmx);
        outputSdsvAttachment = std::make_unique<APVTS::ComboBoxAttachment> (apvts, SdsvParams::outputId, outputSdsv);
        // DMX: sus trimmers de afinación, que en el aparato están dentro de la caja
        tuneVoices.setTooltip ("Show or hide the tuning trimmers of the eight voice cards of the DMX. On the original they "
                               "are inside the case.");
        tuneVoices.onClick = [this]
        {
            if (onTuneVoices)
                onTuneVoices();
        };
        addChildComponent (tuneVoices);
        // Y dos interruptores de su panel trasero
        protectDmx.setTooltip ("MEMORY PROTECT switch, on the rear panel of the DMX. On: nothing in its memory can be "
                               "recorded, erased, copied or changed.\n"
                               "Saved with the project. Default: off.");
        protectDmx.onClick = [this] { model.koni.getDmxConsole().isProtected = protectDmx.getToggleState(); };
        cassetteDmx.setTooltip ("CASSETTE ENABLE switch, on the rear panel of the DMX. On: SONG, EDIT and STEP become "
                                "CHECK, PLAY and RECORD, which test, load and save its whole memory. The cassette is a "
                                "file here.\n"
                                "Default: off.");
        cassetteDmx.onClick = [this] { model.koni.getDmxConsole().isCassetteEnabled = cassetteDmx.getToggleState(); };
        for (auto* toggle : { &protectDmx, &cassetteDmx })
        {
            styleToggle (*toggle);
            addChildComponent (*toggle);
        }
        separateOuts.onClick = [this] { model.koni.setDrumSeparate (separateOuts.getToggleState()); };
        styleToggle (separateOuts);
        if (model.koni.wrapperType == juce::AudioProcessor::wrapperType_Standalone)
            separateOuts.setAlpha (0.35f); // sin DAW no hay más pistas
        addAndMakeVisible (separateOuts);
        // TR-808: la memoria vuelve a los ritmos de fábrica (UserRhythms::Tr808Factory), tras confirmar
        reload808.setTooltip ("Reload the factory rhythms of the TR-808 into its 16 memories (A and B): Rock, Bossa Nova, "
                              "Mambo and Samba on BASIC RHYTHM 3-6, the rhythms of the factory tracks on 7-11, the sound check "
                              "on 12 and three fill-ins; 1, 2 and INTRO/FILL IN 4 empty. What you wrote in the memories is "
                              "replaced; the rhythm tracks are kept.");
        reload808.onClick = [this] { reload808Factory(); };
        addChildComponent (reload808);
        addChildComponent (romLocate);
        addChildComponent (romRescan);
        keys.setText ("KEYS & NOTES", juce::dontSendNotification);
        keys.setJustificationType (juce::Justification::centredLeft);
        keys.setColour (juce::Label::textColourId, juce::Colour (0xffaaaaaa));
        addAndMakeVisible (keys);
        for (auto [box, id] : { std::pair<SortableComboBox*, const char*> { &pattern, "drumPattern" }, { &pattern2, "drumPattern2" } })
        {
            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (id)))
                box->addItemList (choice->choices, 1); // los items deben existir antes del attachment
            box->alphabetical = true;
            // Origen de cada ritmo de la Rhythm Library (RhythmPatterns.h rhythmLibrary: propios, clásicos del 909, latinos y
            // los de fábrica de la Mini Pops 7; detrás, User 1-8). Los de fábrica de los demás aparatos van en su panel
            box->itemGroup = [] (int item)
            {
                if (item <= 0)
                    return -1;
                const std::array<size_t, 4> groupSizes { drumPatterns().size(), tr909Classics().size(),
                                                         latinPercussion().size(), miniPopsRhythms().size() };
                auto lastOfGroup = 0;
                for (size_t group = 0; group < groupSizes.size(); ++group)
                {
                    lastOfGroup += (int) groupSizes[group];
                    if (item <= lastOfGroup)
                        return (int) group;
                }
                return (int) groupSizes.size(); // User 1-8
            };
            box->groupNames = { "KoniSynth rhythms (own patterns, not from a drum machine)",
                                "TR-909 dance classics (transcribed from recordings)", "Latin percussion (KoniSynth, for the TR-727 set)",
                                "Korg Mini Pops 7 factory rhythms (read from its diode matrix)", "User rhythms" };
            box->setTooltip (paramTooltip (apvts, id));
            addAndMakeVisible (*box);
            menus.push_back (std::make_unique<ParamMenu> (apvts, id, *box));
        }
        patternAttachment = std::make_unique<APVTS::ComboBoxAttachment> (apvts, "drumPattern", pattern);
        pattern2Attachment = std::make_unique<APVTS::ComboBoxAttachment> (apvts, "drumPattern2", pattern2);
        addAndMakeVisible (sync);
        addAndMakeVisible (freeRun);

        swing = std::make_unique<DkControl> (model.koni, "drumSwing", DkControl::Kind::knob, "Swing", juce::String());
        addAndMakeVisible (*swing);
        static const char* ids[numExtraKnobs] { "drumTune", "drumDecay", "drumTone", "drumSnappy", "drumAccent",
                                                "drumTempo" };
        static const char* names[numExtraKnobs] { "Tune", "Decay", "Tone", "Snappy", "Accent", "Tempo" };
        for (int i = 0; i < numExtraKnobs; ++i)
        {
            extras[(size_t) i] = std::make_unique<DkControl> (model.koni, ids[i], DkControl::Kind::knob, names[i], juce::String());
            extras[(size_t) i]->dimAtDefault = i != tempoExtra; // el tempo no tiene valor neutro
            addChildComponent (*extras[(size_t) i]);
        }
        for (auto* c : allKnobs())
        {
            c->skirt = juce::Colour (0xff262626);
            c->cap = juce::Colour (0xff3d3d3d);
            c->arc = juce::Colour (0xffd8742a);
            c->tick = juce::Colour (0xff555555);
        }
    }

    std::function<void()> onEditRhythms; // lo conecta el editor (abre el editor de ritmos)
    std::function<void (juce::Component&)> onRomMenu; // ídem: menú de la carpeta de ROM del kit, junto al botón
    std::function<void()> onTuneVoices; // DMX: enseña u oculta los trimmers de su cara (lo conecta DrumKitPanel)
    // Texto de una opción del selector de kit (índice de drumModel): los kits pendientes, marcados desde el editor
    void setKitItemText (int index, const juce::String& text) { kitBox.changeItemText (index + 1, text); }

    // Kits cuyos sonidos son todos de ROM: su estado, PLAYBACK y mapa de teclas ocupan el mismo sitio
    bool isAllRom() const { return isTr7x7 (kit) || kit == kitDmx; }
    bool usesRoms() const { return isAllRom() || kit == kit909 || kit == kitSdsv; }
    int romsNeeded() const
    {
        switch (kit)
        {
            case kitDmx:  return Dmx::Roms::numChips;
            case kitSdsv: return 2; // charles y platillo
            case kit727:
            case kit707:  return 4;
            default:      return 3;
        }
    }
    int romsFound() const
    {
        if (kit == kitDmx)
            return model.koni.dmxRomCount();
        if (kit == kitSdsv)
            return model.koni.sdsvRomCount();
        return isTr7x7 (kit) ? model.koni.tr7RomCount (kit == kit707) : model.koni.tr909RomCount();
    }
    juce::String romReport() const
    {
        if (kit == kitDmx)
            return model.koni.getDmxRomStatus();
        if (kit == kitSdsv)
            return model.koni.getSdsvRomStatus();
        return isTr7x7 (kit) ? model.koni.getTr7RomStatus (kit == kit707) : model.koni.getTr909RomStatus();
    }
    void rescanRoms()
    {
        if (kit == kitDmx)
            model.koni.rebuildDmxRoms();
        else if (kit == kitSdsv)
            model.koni.rebuildSdsvRoms();
        else if (isTr7x7 (kit))
            model.koni.rebuildTr7Roms (kit == kit707);
        else
            model.koni.rebuildTr909Roms();
    }
    const juce::String& romHelp() const
    {
        switch (kit)
        {
            case kit727: return romTip727;
            case kit707: return romTip707;
            case kitDmx: return romTipDmx;
            case kitSdsv: return romTipSdsv;
            default:     return romTip;
        }
    }

    void setKit (int modelIndex)
    {
        kit = kitFromModel ((float) modelIndex);
        const auto& kitInfo = info();
        juce::StringArray tip { kitInfo.keysNote1 + juce::String (" ") + kitInfo.keysNote2,
                                kitInfo.swingNote1 + juce::String (" ") + kitInfo.swingNote2,
                                juce::String ("EXTRAS: ") + kitInfo.extrasNote };
        for (const auto* k : kitInfo.keys)
            tip.add (k);
        keys.setTooltip (tip.joinIntoString ("\n"));
        // EXTRAS que actúan en el kit (User/Drum Machine/review-2026-12-09/matrix.txt): TR-808 Tune, Decay, Tone (BD, SD y
        // CY); CR-78 además Snappy (SD; Tone solo en BD); Mini Pops 7 sin Tone (no actúa en ninguna voz) y con Accent; TR-606
        // ninguno (sus voces no tienen esos mandos, DrumMachine.h; su acento es ACCENT del panel); TR-909 tampoco (todos sus
        // mandos están en el panel; Accent es TOTAL ACCENT)
        static constexpr std::array<int, 5> order808 { 0, 1, 2, -1, -1 };
        static constexpr std::array<int, 5> orderCR78 { 0, 1, 2, 3, -1 };
        static constexpr std::array<int, 5> orderMp7 { 0, 1, 3, 4, -1 };
        static constexpr std::array<int, 5> orderSdsv { tempoExtra, -1, -1, -1, -1 };
        // Los kits con todos sus mandos en la cara (606, 909, 707, 727, PAiA y DMX) no llevan ninguno
        order = kit == kit808 ? order808 : kit == kitCR78 ? orderCR78 : orderMp7;
        numExtras = kit == kit808 ? 3 : kit == kitCR78 || kit == kitMiniPops7 ? 4 : 0;
        if (kit == kitSdsv)
        {
            order = orderSdsv;
            numExtras = 1;
        }
        for (int i = 0; i < numExtraKnobs; ++i)
            extras[(size_t) i]->setVisible (std::find (order.begin(), order.begin() + numExtras, i) != order.begin() + numExtras);
        romLocate.setVisible (usesRoms());
        romRescan.setVisible (usesRoms());
        interp727.setVisible (kit == kit727);
        noteMap727.setVisible (kit == kit727);
        interp707.setVisible (kit == kit707);
        noteMap707.setVisible (kit == kit707);
        separateOuts.setTooltip (separateOutsTip (kit));
        for (auto* control : std::initializer_list<juce::Component*> { &interpDmx, &noteMapDmx, &mixDmx, &tuneVoices,
                                                                       &protectDmx, &cassetteDmx })
            control->setVisible (kit == kitDmx);
        outputSdsv.setVisible (kit == kitSdsv);
        shownRoms = -1; // el estado de las ROM del kit nuevo se lee en tick
        reload808.setVisible (kit == kit808);
        resized();
        repaint();
    }

    // Celda k de la rejilla de perillas (0 = Swing, después los EXTRAS del kit): 2 columnas, filas de 64
    static juce::Point<float> cell (int k) { return { k % 2 == 0 ? 66.0f : 174.0f, 268.0f + 64.0f * (float) (k / 2) }; }

    void resized() override
    {
        sx = (float) getWidth() / designW;
        sy = (float) getHeight() / 500.0f;
        s = juce::jmin (sx, sy);
        kitBox.setBounds (rect (44, 9, 184, 22).toNearestInt());
        velocity.setBounds (rect (12, 36, 216, 20).toNearestInt());
        ch10.setBounds (rect (12, 57, 110, 20).toNearestInt());
        separateOuts.setBounds (rect (124, 57, 104, 20).toNearestInt());
        pattern.setBounds (rect (12, 101, 216, 22).toNearestInt());
        pattern2.setBounds (rect (30, 128, 198, 20).toNearestInt());
        playStop.setBounds (rect (12, 155, 104, 24).toNearestInt());
        sync.setBounds (rect (124, 152, 104, 15).toNearestInt());
        freeRun.setBounds (rect (124, 168, 104, 15).toNearestInt());
        editRhythms.setBounds (rect (12, 186, 216, 22).toNearestInt());
        romLocate.setBounds (rect (12, 394, 104, 22).toNearestInt());
        romRescan.setBounds (rect (124, 394, 104, 22).toNearestInt());
        reload808.setBounds (rect (12, 422, 216, 22).toNearestInt());
        place (*swing, cell (0).x, cell (0).y, 16);
        for (int i = 0; i < numExtras; ++i)
            place (*extras[(size_t) order[(size_t) i]], cell (i + 1).x, cell (i + 1).y, 16);
        for (auto* box : { &interp727, &interp707, &interpDmx, &outputSdsv })
            box->setBounds (rect (78, 426, 150, 20).toNearestInt());
        for (auto* box : { &noteMap727, &noteMap707, &noteMapDmx })
            box->setBounds (rect (110, 462, 118, 20).toNearestInt());
        tuneVoices.setBounds (rect (124, 247, 104, 22).toNearestInt());
        mixDmx.setBounds (rect (124, 275, 104, 20).toNearestInt());
        protectDmx.setBounds (rect (124, 302, 104, 18).toNearestInt());
        cassetteDmx.setBounds (rect (124, 322, 104, 18).toNearestInt());
        keys.setFont (juce::FontOptions (10.0f * s, juce::Font::bold));
        keys.setBounds (isAllRom() ? rect (12, 463, 96, 18).toNearestInt() : rect (12, 474, 216, 18).toNearestInt());
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        const auto text = [&] (float x, float y, const juce::String& t, float px, juce::Colour c, bool bold, int anchor)
        {
            DkLook::text (g, { x * sx, y * sy }, t, px, c, bold, anchor, s);
        };
        const auto rule = [&] (float y) { g.setColour (juce::Colour (0xff444444)); g.drawLine (12.0f * sx, y * sy, (designW - 12.0f) * sx, y * sy, 1.0f); };
        g.setColour (juce::Colour (0xff2a2a2a));
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 3.0f * s);
        g.setColour (juce::Colour (0xff111111));
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 3.0f * s, 1.0f);
        const auto grey = juce::Colour (0xffaaaaaa);
        text (16, 24, "KIT", 9.5f, juce::Colour (0xffdddddd), true, -1);
        rule (82);
        // Es la lista de KoniSynth, no la memoria del aparato
        text (16, 95, "RHYTHM LIBRARY", 9.5f, juce::Colour (0xffdddddd), true, -1);
        text (21, 142, "+", 11.0f, grey, true, 0);
        rule (217);
        text (16, 232, kit == kitSdsv ? "SWING & TEMPO" : "SWING & EXTRAS", 9.5f, juce::Colour (0xffdddddd), true, -1);
        const auto label = [&] (int k, const char* name, float alpha)
        {
            const auto c = cell (k);
            DkLook::text (g, { c.x * sx, c.y * sy + 28.0f * s }, name, 8.5f, juce::Colour (0xffdddddd).withAlpha (alpha), true, 0, s);
        };
        label (0, "SWING", 1.0f);
        static const char* names[numExtraKnobs] { "TUNE", "DECAY", "TONE", "SNAPPY", "ACCENT", "TEMPO" };
        for (int i = 0; i < numExtras; ++i)
            label (i + 1, names[order[(size_t) i]], extras[(size_t) order[(size_t) i]]->opacity());
        if (kit == kit606) // TR-606: lectura del estado (en el aparato se lee en los 16 LED). Tipografía de pantalla, verde de fósforo
        {
            const auto lines = model.readout606();
            text (16, 362, "TRACK READOUT", 9.5f, juce::Colour (0xffdddddd), true, -1);
            const auto screen = rect (12, 370, 216, 74);
            g.setColour (juce::Colour (0xff101410));
            g.fillRoundedRectangle (screen, 3.0f * s);
            g.setColour (juce::Colour (0xff3a4a3a));
            g.drawRoundedRectangle (screen, 3.0f * s, 1.0f);
            g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 10.0f * s, juce::Font::bold));
            const auto row = [&] (float y, const juce::String& t, juce::Colour c, juce::Justification j)
            {
                g.setColour (c);
                g.drawText (t, rect (20, y - 11, 200, 14), j, false);
            };
            const auto bright = juce::Colour (0xff9fe08a), dim = juce::Colour (0xff6f9a62);
            row (388, lines[0], bright, juce::Justification::centredLeft);
            row (404, lines[1], bright, juce::Justification::centredRight);
            row (420, lines[2], dim, juce::Justification::centredLeft);
            row (436, lines[3], dim, juce::Justification::centredLeft);
        }
        if (kit == kit808) // TR-808: su memoria de fábrica
        {
            text (16, 414, "808 MEMORY", 9.5f, juce::Colour (0xffdddddd), true, -1); // bajo la 2.ª fila de EXTRAS (y 364)
        }
        if (kit == kit909 && shownRoms >= 0) // TR-909: estado de las ROM de charles y platillos (ámbar si falta alguna: esas voces callan)
        {
            text (16, 362, "SAMPLE ROMS (HH, CRASH, RIDE)", 9.5f, juce::Colour (0xffdddddd), true, -1);
            const auto status = shownRoms == 3 ? juce::String ("Found: HH, crash and ride")
                              : shownRoms == 0 ? juce::String ("Not found: HH / CR / RD silent")
                                               : juce::String (shownRoms) + " of 3 found; the rest are silent";
            const auto c = shownRoms == 3 ? juce::Colour (0xff9fc08a) : juce::Colour (0xffd9a066);
            g.setColour (c.withAlpha (0.6f));
            g.fillEllipse (juce::Rectangle<float> (8.0f * s, 8.0f * s).withCentre ({ 20.0f * sx, 381.0f * sy }));
            text (30, 385, status, 9.0f, c, false, -1);
        }
        if (isAllRom() && shownRoms >= 0) // DMX, TR-727 y TR-707: sus ROM de sonido (sin ellas, el kit calla)
        {
            const auto* title = kit == kitDmx ? "SOUND ROMS (ALL 24 SOUNDS)" : "SOUND ROMS (ALL 15 SOUNDS)";
            text (16, 362, title, 9.5f, juce::Colour (0xffdddddd), true, -1);
            const auto total = juce::String (romsNeeded());
            const auto status = shownRoms == romsNeeded() ? "Found: all " + total + " ROMs"
                              : shownRoms == 0 ? juce::String ("Not found: kit silent")
                                               : juce::String (shownRoms) + " of " + total + " found; some sounds silent";
            const auto c = shownRoms == romsNeeded() ? juce::Colour (0xff9fc08a) : juce::Colour (0xffd9a066);
            g.setColour (c.withAlpha (0.6f));
            g.fillEllipse (juce::Rectangle<float> (8.0f * s, 8.0f * s).withCentre ({ 20.0f * sx, 381.0f * sy }));
            text (30, 385, status, 9.0f, c, false, -1);
            text (16, 440, "PLAYBACK", 9.5f, juce::Colour (0xffdddddd), true, -1);
        }
        if (kit == kitSdsv)
            paintSdsv (g);
        rule (isAllRom() ? 456.0f : 466.0f);
    }

    // SDS-V: luces de los 16 pasos (su rack no tiene secuenciador que los enseñe), sus dos EPROM y la salida que se oye
    void paintSdsv (juce::Graphics& g) const
    {
        const auto heading = juce::Colour (0xffdddddd);
        const auto write = [&] (float x, float y, const juce::String& t, float px, juce::Colour colour, bool isBold)
        {
            DkLook::text (g, { x * sx, y * sy }, t, px, colour, isBold, -1, s);
        };
        paintStepLights (g);
        write (16, 362, "SOUND ROMS (HI-HAT, CYMBAL)", 9.5f, heading, true);
        write (16, 440, "OUTPUT", 9.5f, heading, true);
        if (shownRoms < 0)
            return; // aún sin leer
        const auto isComplete = shownRoms == romsNeeded();
        juce::String status ("1 of 2 found; the other is silent");
        if (shownRoms == 0)
            status = "Not found: both are silent";
        if (isComplete)
            status = "Found: hi-hat and cymbal";
        const auto colour = juce::Colour (isComplete ? 0xff9fc08a : 0xffd9a066);
        g.setColour (colour.withAlpha (0.6f));
        g.fillEllipse (juce::Rectangle<float> (8.0f * s, 8.0f * s).withCentre ({ 20.0f * sx, 381.0f * sy }));
        write (30, 385, status, 9.0f, colour, false);
    }

    void paintStepLights (juce::Graphics& g) const
    {
        constexpr int numSteps = 16;
        constexpr float firstX = 12.0f, pitch = 12.75f, beatGap = 4.0f, top = 326.0f;
        for (int step = 0; step < numSteps; ++step)
        {
            const auto beat = step / 4;
            const auto x = firstX + pitch * (float) step + beatGap * (float) beat;
            g.setColour (step == shownStep ? MonitorLed::on : MonitorLed::off);
            g.fillRoundedRectangle (rect (x, top, 10.0f, 5.0f), 1.0f * s);
        }
    }

    void tick()
    {
        const auto on = model.running();
        if (on != shownRunning || playStop.getButtonText().isEmpty())
        {
            shownRunning = on;
            playStop.setButtonText (on ? "Stop" : "Play");
        }
        swing->refresh();
        separateOuts.setToggleState (model.koni.getDrumSeparate(), juce::dontSendNotification);
        if (kit == kitDmx) // los puede cambiar un proyecto al cargarse
        {
            protectDmx.setToggleState (model.koni.getDmxConsole().isProtected, juce::dontSendNotification);
            cassetteDmx.setToggleState (model.koni.getDmxConsole().isCassetteEnabled, juce::dontSendNotification);
        }
        if (kit != fitKit) // Rhythm Library: los ritmos que el kit no puede tocar, atenuados y no seleccionables (rhythmFitsKit)
        {
            fitKit = kit;
            const auto& lib = rhythmLibrary();
            for (auto* box : { &pattern, &pattern2 })
                for (size_t i = 0; i < lib.size(); ++i)
                    box->setItemEnabled ((int) i + 2, rhythmFitsKit (lib[i], kit)); // id = índice del parámetro + 1; 0 = Off
        }
        auto changed = false;
        for (int i = 0; i < numExtras; ++i)
        {
            extras[(size_t) order[(size_t) i]]->refresh();
            const auto o = extras[(size_t) order[(size_t) i]]->opacity();
            changed = changed || o != shownOpacity[(size_t) i];
            shownOpacity[(size_t) i] = o;
        }
        if (kit == kitSdsv)
        {
            const auto wasShown = std::exchange (shownStep, model.koni.getDrumLed());
            changed = changed || shownStep != wasShown;
        }
        if (kit == kit606) // TR-606: la lectura del estado
            if (const auto now = model.readout606().joinIntoString ("|"); now != shownReadout)
            {
                shownReadout = now;
                changed = true;
            }
        if (usesRoms()) // cuántas ROM hay (cambian al elegir carpeta o con Rescan)
            if (const auto n = romsFound(); n != shownRoms)
            {
                shownRoms = n;
                const auto status = romReport();
                romLocate.setTooltip (romHelp() + (status.isEmpty() ? juce::String() : "\n" + status));
                changed = true;
            }
        if (changed) repaint(); // rótulos de EXTRAS con la misma atenuación que su perilla
    }

private:
    struct KitInfo { const char* keysNote1; const char* keysNote2; const char* swingNote1; const char* swingNote2; const char* extrasNote; const char* keys[4]; };

    void reload808Factory()
    {
        if (! model.confirm) return;
        model.confirm ("Factory rhythms", "The 16 memories of the TR-808 (A and B) go back to the rhythms it held when new. What "
                       "you wrote in them is replaced; the rhythm tracks are kept.", "Reload", [this]
        {
            if (! model.koni.load808Factory() && model.notify)
                model.notify ("Could not save", "Could not write the TR-808 memory files in " + UserRhythms::folder (UserRhythms::Target::tr808).getFullPathName() + ".");
        });
    }

    // Mapas de teclas (DrumMachine.h gmVoice; C4 = 60) y notas de cada kit
    const KitInfo& info() const
    {
        static const KitInfo kits[numDrumKits] { // en el orden de DrumKitId
            { "The step keys choose and write the 32 patterns of the", "808 memory; the Rhythm Library is apart.",
              "Swing delays every second", "sixteenth.", "not on the TR-808, neutral = original",
              { "Keys: C2 BD, D2/E2 SD, D#2 CP, F2 LT, B2 MT, D3 HT", "F#2 CH, A#2 OH, C#3 CY, G#3 CB, C#2 RS, D#5 CL",
                "D4/D#4/E4 congas, A#4 MA (GM drum map)", "Accent: velocity >= 100 (Velocity off) or the AC lane" } },
            { "The rhythm keys play the rhythms with their name; the", "rest, and User 5-8, are in these lists.",
              "The CR-78 has no swing control;", "its shuffle rhythms are written in.", "not on the CR-78, neutral = original",
              { "Keys: C2 BD, D2 SD, C#2 RS, F#2 HH, A#2/C#3 CY", "G#3 CB, F#3 TB, C4/B2-D3 HB, C#4/F2-A2 LB, D4-E4 LC",
                "A#4 M, D#5 C, C#5/D5 guiro, A5 metal beat", "Accent: velocity >= 100 (Velocity off) or ACCENT" } },
            { "The rhythm keys latch up to two rhythms (Pattern and", "+ Pattern), as holding two keys on the Mini Pops.",
              "Triplet rhythms ignore swing.", "", "not on the Mini Pops 7, neutral = original",
              { "Keys: C2 BD, D2 Sn1, D#2/E2 Sn2, F#2 HH, A#2 Cy1", "C#3 Cy2, F#3 TB, G#3 CB, A#3/A#4 quijada, C4-C#4/F2-D3 bongos",
                "D4-E4 conga, C#5/D5 guiro, D#5 claves, C#2 rim", "No accent on the Mini Pops 7: Accent is in EXTRAS" } },
            { "The SELECTOR keys choose and write the 32 patterns", "of the 606 memory (I-1 ... II-16); the Rhythm Library is apart.",
              "Swing delays every second sixteenth", "(SCALE 1 patterns only).", "not on the TR-606",
              { "Keys: C2 BD, D2 SD, F2/A2 LT, C3/D3 HT", "F#2 CH, A#2 OH, C#3 CY (GM drum map; no MIDI on the 606)",
                "Accent: velocity >= 100 (Velocity off) or the AC track", "OH written over CH plays the CH accented (as on the 606)" } },
            { "The step keys choose and write the 96 patterns of the", "909 memory; the Rhythm Library is apart.",
              "Swing delays every second", "sixteenth.", "not on the TR-909 (every knob is on its panel)",
              { "Keys: B1/C2 BD, D2/E2 SD, C#2 RS, D#2 HC (909 MIDI map)", "F2/G2 LT, A2/B2 MT, C3/D3 HT",
                "F#2/G#2 CH, A#2 OH, C#3 crash, D#3 ride (ROM voices)", "Accent: velocity >= 100 (Velocity off) or TOTAL ACCENT" } },
            { "The step keys choose and write the 64 patterns and 4", "tracks of the 727 memory; the Rhythm Library is apart.",
              "Swing delays every second", "sixteenth.", "not on the TR-727 (its sliders are on the panel)",
              { "Keys 727: C4-D5 = the 15 sounds in pad order (Hi Bongo C4", "... Star Chime D5); Setting B: the TR-707 notes",
                "(B1 Hi Bongo, C2 Low Bongo, D2 Mute Hi Conga...)", "Accent: velocity >= 100 (Velocity off); AC slider" } },
            { "The step keys choose and write the 64 patterns and 4", "tracks of the 707 memory; the Rhythm Library is apart.",
              "Swing delays every second", "sixteenth.", "not on the TR-707 (its sliders are on the panel)",
              { "Keys Setting A (GM): B1 BD1, C2 BD2, D2 SD1, E2 SD2, C#2 rim", "D#2 clap, F2/A2/C3 toms, F#2 CH, A#2 OH, C#3 crash, D#3 ride",
                "F#3 tambourine, G#3 cowbell; Setting B: C2-D3 in key order", "Accent: velocity >= 100 (Velocity off); AC slider" } },
            { "Its memory is programmed on the panel: RESET, PROGRAM,", "the events with the pads, REPEAT; then RESET, PLAY.",
              "No swing: each event is", "a sixteenth of the BPM.", "not on the PAiA 3750 (the trimmers are on its lid)",
              { "Keys: B1 ACCENT BASS, C2 BASS, D2/E2 SNARE", "F2-D3 TOM (one drum), D4-E4 CONGA", "D#5 CLAVE, E5/F5 WOOD BLOCK",
                "No velocity on the PAiA: ACCENT BASS is its only accent" } },
            { "The panel keys play and record the 100 sequences and 50",
              "songs of the DMX memory; the Rhythm Library is apart.",
              "Swing delays every second", "sixteenth.", "not on the DMX (its sliders are on the panel)",
              { "Keys GM: C2 bass, D2 snare, C#2 rimshot, D#2 claps", "F#2 closed hat, A#2 open hat, F2-D3 toms 6-1",
                "C#3 crash, D#3 ride, F#3 tambourine, A#4 shaker", "24 keys: C2-B3 = the keys of the panel, by columns" } },
            { "The SDS-V has no pattern memory: play its pads, the keys", "or the rhythms of the Rhythm Library.",
              "Swing delays every second", "sixteenth.", "not on the SDS-V (every knob is on its panel)",
              { "Keys GM: C2 bass, D2 snare, C#2 rim shot", "F2 low tom, B2 medium tom, D3 high tom",
                "F#2 closed hat, A#2 open hat, G#2 pedal, C#3 cymbal, F3 bell",
                "Accent: velocity >= 100. Velocity on: as dynamic as its pads" } },
        };
        return kits[juce::jlimit (0, numDrumKits - 1, kit)];
    }

    // Qué instrumento sale por cada pista, en el orden de DrumOutputs.h
    static juce::StringArray separateNames (int kit)
    {
        switch (kit)
        {
            case kit808:
                return { "Bass Drum", "Snare Drum", "Low Tom / Conga", "Mid Tom / Conga", "Hi Tom / Conga",
                         "Rim Shot / Claves", "Hand Clap / Maracas", "Cow Bell", "Cymbal", "Open Hi-Hat",
                         "Closed Hi-Hat" };
            case kitCR78:
                return { "Bass Drum", "Snare Drum", "Rim Shot", "Hi-Hat", "Cymbal and Metallic Beat", "Maracas",
                         "Claves", "High Bongo", "Low Bongo", "Low Conga", "Cow Bell", "Tambourine and Guiro" };
            case kitMiniPops7:
                return { "Bass Drum", "Snares", "Hi-Hat", "Cymbals", "Tambourine", "Cowbell", "Conga", "Bongos",
                         "Claves", "Rim Shot", "Guiro", "Quijada" };
            case kit606:
                return { "Bass Drum", "Snare Drum", "Low Tom", "Hi Tom", "Cymbal", "Open Hi-Hat", "Closed Hi-Hat" };
            case kit909:
                return { "Bass Drum", "Snare Drum", "Low Tom", "Mid Tom", "Hi Tom", "Rim Shot", "Hand Clap", "Hi-Hats",
                         "Crash", "Ride" };
            case kit727:
                return { "Bongos", "Hi Congas", "Low Conga", "Hi Timbale", "Low Timbale", "Agogos", "Cabasa / Maracas",
                         "Whistle", "Quijada", "Star Chime" };
            case kit707:
                return { "Bass Drums", "Snare Drums", "Low Tom", "Mid Tom", "Hi Tom", "Rim Shot / Cowbell",
                         "Hand Clap / Tambourine", "Hi-Hats", "Crash", "Ride" };
            case kitPaia:
                return { "Bass", "Snare noise", "Tom (also sounds with the snare)", "Conga", "Clave", "Wood Block" };
            case kitDmx:
                return { "Bass", "Snare", "Hi-Hat", "Toms 1-3", "Toms 4-6", "Cymbal", "Perc 1", "Perc 2", "Metronome" };
            case kitSdsv:
                return { "Bass", "Snare", "High Tom", "Medium Tom", "Low Tom", "Hi-Hat", "Cymbal" };
            default:
                return {};
        }
    }

    static juce::String separateOutsTip (int kit)
    {
        juce::String tip ("Separate outputs: each instrument also has an output of its own, Drum 1 to Drum 12, for a "
                          "track of its own in the DAW. Open those outputs in the DAW first. An instrument sent to its "
                          "track leaves the main mix, and does not go through the effects. If its output is closed, it "
                          "stays in the mix.\nOnly in a DAW. Saved with the project. Default: off.\n");
        const auto names = separateNames (kit);
        for (int i = 0; i < names.size(); ++i)
            tip << "\nDrum " << (i + 1) << ": " << names[i];
        return tip;
    }

    // Casilla sobre el fondo oscuro del lateral
    static void styleToggle (juce::ToggleButton& toggle)
    {
        toggle.setColour (juce::ToggleButton::textColourId, juce::Colour (0xffdddddd));
        toggle.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffff3020));
        toggle.setColour (juce::ToggleButton::tickDisabledColourId, juce::Colour (0xff777777));
    }

    std::vector<DkControl*> allKnobs()
    {
        std::vector<DkControl*> v { swing.get() };
        for (auto& e : extras) v.push_back (e.get());
        return v;
    }

    juce::Rectangle<float> rect (float x, float y, float w, float h) const { return { x * sx, y * sy, w * s, h * s }; }
    void place (DkControl& c, float x, float y, float radius)
    {
        const auto centre = juce::Point<float> (x * sx, y * sy);
        c.r = radius;
        c.s = s;
        c.setBounds (juce::Rectangle<float> ((2.0f * radius + 24.0f) * s, (2.0f * radius + 20.0f) * s).withCentre (centre).toNearestInt());
        c.centre = centre - c.getPosition().toFloat();
    }

    DkModel& model;
    APVTS& apvts;
    SortableComboBox pattern, pattern2;
    juce::ComboBox kitBox; // drumModel, en su orden (por año)
    std::unique_ptr<APVTS::ComboBoxAttachment> patternAttachment, pattern2Attachment, kitAttachment;
    std::vector<std::unique_ptr<ParamMenu>> menus;
    ParamToggle sync, freeRun, velocity, ch10;
    std::unique_ptr<DkControl> swing;
    std::array<std::unique_ptr<DkControl>, numExtraKnobs> extras;
    std::array<float, 5> shownOpacity { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f };
    juce::TextButton playStop, editRhythms { "Edit Rhythms..." }, romLocate { "Locate..." }, romRescan { "Rescan" }, reload808 { "Reload factory rhythms..." };
    const juce::String romTip { "TR-909 hi-hat, crash and ride ROMs (HN61256P PC43, PC42 and PC44, 32 KiB each; recognised by "
                                "CRC32): choose their folder or open it. They are not included; without them those voices are silent." };
    const juce::String romTip727 { "TR-727 sound ROMs (HN61256P IC34 15179694, IC35 15179695, IC19 15179696, IC22 15179697; 32 KiB "
                                   "each): choose their folder or open it. They are not included; without them the kit is silent." };
    const juce::String romTip707 { "TR-707 sound ROMs (HN61256P IC34 15179661, IC35 15179662, IC19 15179663, IC22 15179664; 32 KiB "
                                   "each; the 727 ones are refused): choose their folder or open it. They are not included; without them "
                                   "the kit is silent. The program ROM (IC13), if it is there too, gives the factory patterns." };
    const juce::String romTipDmx { "DMX sound ROMs (15 EPROMs of 4 KiB: 21kick, snare6, hat1a, stom5, sfltom2, stik, shake6, "
                                   "crash1-4 and ride2a1-4; recognised by CRC32, or by name for your own images): choose their "
                                   "folder or open it. They are not included; without them the kit is silent." };
    const juce::String romTipSdsv { "SDS-V sound EPROMs of the hi-hat and cymbal modules (hihat.bin and cymbal.bin, 4096 "
                                    "bytes each, recognised by name): choose their folder or open it. They are not "
                                    "included; without them those two modules are silent. The other five are analog and "
                                    "need no files." };
    juce::ComboBox interpDmx, noteMapDmx, mixDmx; // DMX: PLAYBACK, KEYS & NOTES y salida de mezcla
    std::unique_ptr<APVTS::ComboBoxAttachment> interpDmxAttachment, noteMapDmxAttachment, mixDmxAttachment;
    juce::ComboBox outputSdsv; // SDS-V: mezcla o estéreo
    std::unique_ptr<APVTS::ComboBoxAttachment> outputSdsvAttachment;
    int shownStep = -1; // SDS-V: luz de paso encendida
    juce::TextButton tuneVoices { "Tune voices" };
    juce::ToggleButton protectDmx { "Protect" }, cassetteDmx { "Cassette" };
    juce::ToggleButton separateOuts { "Separate outs" };
    juce::ComboBox interp727, noteMap727; // TR-727: d727Interp (PLAYBACK) y d727NoteMap (KEYS & NOTES)
    juce::ComboBox interp707, noteMap707; // TR-707: d707Interp y d707NoteMap
    std::unique_ptr<APVTS::ComboBoxAttachment> interp727Attachment, noteMap727Attachment, interp707Attachment, noteMap707Attachment;
    juce::Label keys;
    bool shownRunning = false;
    int shownRoms = -1; // ROM del kit encontradas (-1: aún sin leer)
    MissingFrame romsMissing { romLocate, [this] { return shownRoms >= 0 && shownRoms < romsNeeded(); } };
    int fitKit = -1; // kit con el que se habilitaron los ritmos de la Rhythm Library
    juce::String shownReadout;
    int kit = kit808, numExtras = 3; // kit: DrumKitId
    std::array<int, 5> order { 0, 1, 2, -1, -1 }; // índices de extras visibles, en orden (setKit)
    float designW = auxW, sx = 1.0f, sy = 1.0f, s = 1.0f;
};

//==============================================================================
// Panel de la Drum Machine con cara propia por kit (cuerpo de la sección Drum Machine del editor). Diseño de 1456 x 500 px:
// el lateral de software a la izquierda (auxW, escalado con el alto) y, 8 px después, la cara del kit en todo el ancho que
// queda (el editor estira la sección hasta el borde visible: la cara crece con la ventana). Al cambiar
// drumModel (selector, automatización, preset) se muestra la cara que toca en el siguiente fotograma (30 Hz); el estado de
// la interfaz (instrumento, modo...) se conserva entre caras
class DrumKitPanel : public juce::Component, private juce::Timer
{
public:
    // Ancho de diseño preferido: la cara más ancha (Mini Pops 7, 1200; la del 909, 1204, se estrecha un 0,3 %) + 16 + el lateral (DkSoftware::auxW). Cada kit escala
    // con su propio total (cara + 16 + lateral), así el lateral mide lo mismo en todos
    static constexpr float designW = 1200.0f + 8.0f + DkSoftware::auxW, designH = 500.0f;
    void setKitItemText (int index, const juce::String& text) { software.setKitItemText (index, text); }
    std::function<void()>& onEditRhythms() { return software.onEditRhythms; }
    std::function<void (juce::Component&)>& onRomMenu() { return software.onRomMenu; }
    // TR-909: como TRACK 1 + PATTERN 1 al encender (SN p. 7), tras confirmar: el banco I vuelve a la memoria de fábrica del
    // ROM de programa v1.0 (se borran sus 48 patrones y sus 4 pistas)
    void reload909Factory()
    {
        if (! model.confirm) return;
        model.confirm ("Factory patterns", "Bank I goes back to the factory memory of the v1.0 program ROM: patterns 1-8 of "
                       "group 1 and track 1 (65 bars, stored tempo 110 BPM). Its 48 patterns and 4 tracks are erased first, as on "
                       "the original (TRACK 1 + PATTERN 1 at power-on). Bank II is kept; empty keys of its group 1 get back the "
                       "16 classic dance patterns.", "Reload", [this]
        {
            if (! model.koni.load909Factory() && model.notify)
                model.notify ("ROM not found", "The TR-909 ROM folder has no v1.0 program ROM (tr909_v1.ic609, 8 KB). Only the "
                              "v1.0 firmware holds the factory patterns; v4.0 dropped them.");
        });
    }

    // TR-727: como encender con las dos teclas (firmware 0xC0B6), tras confirmar: la memoria vuelve a la de fábrica del ROM de
    // programa OS v1.0 (se borran sus 64 patrones y sus 4 pistas)
    void reload727Factory()
    {
        if (! model.confirm) return;
        model.confirm ("Factory patterns", "The pattern memory goes back to the factory demo of the OS v1.0 program ROM: all 64 "
                       "patterns and track I (75 bars). Its 64 patterns and 4 tracks are erased first, as "
                       "on the original (two keys held at power-on).", "Reload", [this]
        {
            if (! model.koni.load727Factory() && model.notify)
                model.notify ("ROM not found", "The TR-727 ROM folder has no OS v1.0 program ROM (IC13, 16 KB). The factory "
                              "patterns live in that ROM; the sound ROMs don't hold them.");
        });
    }
    // TR-707: lo mismo desde su ROM de programa (IC13; la imagen de fábrica se busca en él, UserRhythms::Tr727Factory)
    void reload707Factory()
    {
        if (! model.confirm) return;
        model.confirm ("Factory patterns", "The pattern memory goes back to the factory demo of the TR-707 program ROM. Its 64 "
                       "patterns and 4 tracks are erased first, as on the original (two keys held at power-on).", "Reload", [this]
        {
            if (! model.koni.load707Factory() && model.notify)
                model.notify ("ROM not found", "The TR-707 ROM folder has no program ROM (IC13, 16 KB) with a factory memory. "
                              "The factory patterns live in that ROM; the sound ROMs don't hold them.");
        });
    }

    // Valores de drumModel con cara propia: todos
    static bool hasPanel (int drumModel) { return juce::isPositiveAndBelow (drumModel, (int) numDrumKits); }

    explicit DrumKitPanel (KoniSynthProcessor& p)
        : koni (p), model (p), tr808 (model), cr78 (model), miniPops (model), paia (model), dmx (model),
          tr606 (model), sdsv (model), tr909 (model),
          tr707 (model, true), tr727 (model), software (model)
    {
        tr727.onRomMenu = [this] (juce::Component& c) { if (software.onRomMenu) software.onRomMenu (c); };
        tr707.onRomMenu = tr727.onRomMenu;
        software.onTuneVoices = [this] { dmx.showTuning (! dmx.isTuningShown()); };
        model.notify = [this] (const juce::String& title, const juce::String& message)
        {
            overlay = Overlay::create (*this, title, message, std::nullopt, "OK", {}, [this] (bool, const juce::String&, int) { overlay.reset(); });
        };
        model.confirm = [this] (const juce::String& title, const juce::String& message, const juce::String& okText, std::function<void()> action)
        {
            overlay = Overlay::create (*this, title, message, std::nullopt, okText, "Cancel",
                                       [this, action] (bool ok, const juce::String&, int)
                                       {
                                           const auto run = ok ? action : std::function<void()>();
                                           overlay.reset(); // destruye este callback: solo se usan copias locales después
                                           if (run) run();
                                       });
        };
        for (auto* f : faces())
            addChildComponent (*f);
        addAndMakeVisible (software);
        syncKit();
        startTimerHz (30);
    }

    void resized() override
    {
        // Lateral: ancho fijo en px de diseño escalado con el alto (no crece en anchura); la cara, el resto
        constexpr float faceGap = 8.0f;
        auto area = PanelProportions::fit (getLocalBounds(), PanelProportions::maximized);
        const auto s = (float) area.getHeight() / designH;
        software.setBounds (area.removeFromLeft (juce::jmin (getWidth() / 3, juce::roundToInt (DkSoftware::auxW * s))));
        area.removeFromLeft (juce::roundToInt (faceGap * s));
        face().setBounds (area);
    }

private:
    // En el orden de drumModel
    std::array<DkFace*, numDrumKits> faces()
    {
        return { &miniPops, &paia, &cr78, &tr808, &dmx, &tr606, &sdsv, &tr909, &tr707, &tr727 };
    }
    DkFace& face() { return *faces()[(size_t) juce::jlimit (0, numDrumKits - 1, shownKit)]; }

    void syncKit()
    {
        const auto kit = DkLook::choice (koni.apvts, "drumModel");
        if (kit == shownKit || ! hasPanel (kit))
            return;
        shownKit = kit;
        for (auto* f : faces())
            f->setVisible (f == &face());
        software.setKit (kit);
        resized();
    }

    void timerCallback() override
    {
        syncKit();
        if (! isShowing())
            return;
        model.update();
        face().tick();
        software.tick();
    }

    KoniSynthProcessor& koni;
    DkModel model;
    Tr808Face tr808;
    Cr78Face cr78;
    MiniPopsFace miniPops;
    PaiaFace paia;
    DmxFace dmx;
    Tr606Face tr606;
    SdsvFace sdsv;
    Tr909Face tr909;
    Tr727Face tr707; // la misma cara con los rótulos, deslizadores y LCD del TR-707
    Tr727Face tr727;
    DkSoftware software;
    std::unique_ptr<Overlay> overlay;
    int shownKit = -1;
};
