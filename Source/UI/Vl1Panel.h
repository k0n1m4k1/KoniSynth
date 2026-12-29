// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, tras UI/OmnichordPanel.h y antes de UI/Editor.h, dentro de la misma unidad de compilación;
// usa las declaraciones previas (JUCE, Params, Skin, WheelGate, Widgets: ParamMenu, MidiActionButton, RackSurface; Displays:
// Vl1Display; ModViews: StageEnvView). No es una cabecera independiente.
#pragma once

//==============================================================================
// Panel del Casio VL-1 (1979) con la disposición del aparato (fotos: User/VL-1/ref/VL1-emulator/resources/images/
// casio_vl1_big.png y la del paquete Decent Sampler; maqueta aprobada: User/VL-1/Panel/mockup-rack.html). Diseño de
// 1600 x 470 px, escalado al módulo (posiciones con sx y sy por separado; tamaños con la menor, s), como el del Polivoks.
//  - Arriba, como el aparato: la pantalla (Vl1Display, solo el LCD con su bisel "CASIO VL-TONE" y sus 9 posiciones; ocupa
//    también el sitio de la rejilla del altavoz, que se omite), los deslizadores y conmutadores (VOLUME = Output de la cadena, BALANCE, OCTAVE, SOUND como desplegable
//    con la serigrafía del conmutador encima y su posición ADSR al lado, MODE PLAY/REC/CAL) y la botonera con sus
//    colores (RESET rojo, MUSIC naranja, AUTO PLAY y ONE KEY PLAY verde azulado) y las dos serigrafías de cada tecla:
//    la de PLAY encima, la de CAL debajo; se enciende la del modo actual.
//  - Abajo, la banda del teclado del aparato: las teclas 0-9 con el nombre del ritmo serigrafiado debajo (MARCH ... BEGUINE),
//    más OFF y USER 1-8 (añadidos), como selector del ritmo; y el bloque ADSR (añadido: en el aparato el sonido ADSR es un
//    código de 8 cifras que se teclea en CAL) con la vista de la envolvente, A, D, SL, ST, R, Vibrato y Tremolo.
//  - Recuadros discontinuos: lo que no está en el aparato (Poly / Voices; Play/Stop, Sync, Edit Rhythms y Tempo del ritmo;
//    el bloque ADSR). Sus tooltips lo dicen.
// Colores fijos (los del aparato): no siguen el skin.

namespace VlLook
{
    inline const juce::Colour caseTop { 0xffe6dcc7 }, caseBottom { 0xffd3c6ad }, caseEdge { 0xff9c8e74 };
    inline const juce::Colour ink { 0xff3a3127 }, inkSoft { 0xff6b5d4a }, addition { 0xff8a6d3b };
    inline const juce::Colour slot { 0xff102226 }, capTop { 0xff5d5a4b }, capBottom { 0xff3d3a2f };
    inline const juce::Colour reset { 0xffcc1337 }, music { 0xffe96527 }, teal { 0xff14454b }, tealBig { 0xff20535a };
    inline const juce::Colour lcdBlock { 0xff16252d }, keyTop { 0xfffbf1e0 }, keyBottom { 0xffe9dcc4 }, keyEdge { 0xffb7a684 };
    inline const juce::Colour blackKey { 0xff14262e }, lit { 0xffffb000 };

    // Serigrafía un 20 % mayor que en la maqueta, por legibilidad; los rótulos estrechos se ajustan con drawFittedText
    inline constexpr float textScale = 1.2f;

    inline juce::Font font (float px, bool bold = true)
    {
        return juce::Font (juce::FontOptions (juce::String ("Arial"), px * textScale, bold ? juce::Font::bold : juce::Font::plain));
    }

    inline void fillCap (juce::Graphics& g, juce::Rectangle<float> r, float radius)
    {
        g.setGradientFill (juce::ColourGradient (capTop, 0.0f, r.getY(), capBottom, 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, radius);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawRoundedRectangle (r, radius, 1.0f);
    }

    // Índice / valor 0..1 de un parámetro con su gesto (un paso de deshacer)
    inline void setGesture (juce::RangedAudioParameter& p, float v01)
    {
        p.beginChangeGesture();
        p.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v01));
        p.endChangeGesture();
    }
}

//==============================================================================
// Mando del panel ligado a un parámetro: deslizador horizontal o vertical (ranura oscura y tapa), perilla, conmutador de
// tres posiciones o LED de casilla. Arrastre (relativo: la tapa no salta al pulsar); rueda tras 300 ms quieto (WheelGate);
// doble clic = teclear el valor; clic derecho = menú del parámetro (Reset, Set value, MIDI Learn). Los parámetros enteros
// van a pasos. El valor se escribe junto al mando si valueText lo pide
struct VlControl : juce::Component, public juce::SettableTooltipClient
{
    enum class Kind { hslide, vslide, knob, switch3, led };

    VlControl (KoniSynthProcessor& p, const juce::String& paramId, Kind k, const juce::String& tip = {})
        : koni (p), kind (k), param (p.apvts.getParameter (paramId))
    {
        jassert (param != nullptr);
        menu = std::make_unique<ParamMenu> (koni.apvts, paramId, *this);
        if (kind != Kind::led)
            WheelGate::enable (*this);
        setTooltip (tip.isNotEmpty() ? tip : paramTooltip (koni.apvts, paramId));
    }

    float s = 1.0f;
    bool showValue = false;      // valor escrito: a la derecha (hslide) o debajo (vslide, perilla)
    juce::StringArray positions; // switch3: rótulos de las posiciones

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        const auto v = value();
        auto r = getLocalBounds().toFloat();
        const auto armed = WheelGate::armed (*this);
        switch (kind)
        {
            case Kind::hslide:
            case Kind::switch3:
            {
                auto area = r;
                if (kind == Kind::switch3)
                    area.removeFromTop (11.0f * s); // rótulos de las posiciones, encima
                juce::Rectangle<float> valueArea;
                if (showValue)
                    valueArea = area.removeFromRight (30.0f * s);
                const auto track = slotArea (area);
                g.setColour (VlLook::slot);
                g.fillRoundedRectangle (track, 3.0f * s);
                const auto cap = capArea (track, v);
                if (armed)
                {
                    g.setColour (VlLook::lit.withAlpha (0.35f));
                    g.fillRoundedRectangle (cap.expanded (3.0f * s), 3.0f * s);
                }
                VlLook::fillCap (g, cap, 2.0f * s);
                g.setColour (juce::Colours::white.withAlpha (0.18f));
                g.fillRect (cap.withSizeKeepingCentre (1.5f * s, cap.getHeight() - 6.0f * s)); // estría de la tapa
                if (kind == Kind::switch3)
                {
                    g.setColour (VlLook::ink);
                    g.setFont (VlLook::font (7.5f * s));
                    const auto n = positions.size();
                    for (int i = 0; i < n; ++i)
                    {
                        const auto x = track.getX() + track.getWidth() * ((float) i + 0.5f) / (float) n;
                        g.drawFittedText (positions[i], juce::Rectangle<float> (track.getWidth() / (float) n + 10.0f * s, 12.0f * s)
                                                            .withCentre ({ x, r.getY() + 5.5f * s }).toNearestInt(),
                                          juce::Justification::centred, 1, 0.75f);
                    }
                }
                if (showValue)
                    drawValue (g, valueArea);
                break;
            }
            case Kind::vslide:
            {
                auto area = r;
                const auto valueArea = showValue ? area.removeFromBottom (16.0f * s) : juce::Rectangle<float>();
                const auto track = juce::Rectangle<float> (8.0f * s, area.getHeight() - 14.0f * s).withCentre (area.getCentre());
                g.setColour (VlLook::slot);
                g.fillRoundedRectangle (track, 4.0f * s);
                const auto travel = track.getHeight();
                const auto cap = juce::Rectangle<float> (28.0f * s, 14.0f * s)
                                     .withCentre ({ track.getCentreX(), track.getBottom() - v * travel });
                if (armed)
                {
                    g.setColour (VlLook::lit.withAlpha (0.35f));
                    g.fillRoundedRectangle (cap.expanded (3.0f * s), 3.0f * s);
                }
                VlLook::fillCap (g, cap, 2.0f * s);
                g.setColour (juce::Colours::white.withAlpha (0.25f));
                g.fillRect (cap.withSizeKeepingCentre (cap.getWidth() - 8.0f * s, 1.5f * s));
                if (showValue)
                    drawValue (g, valueArea);
                break;
            }
            case Kind::knob:
            {
                auto area = r;
                const auto valueArea = showValue ? area.removeFromBottom (14.0f * s) : juce::Rectangle<float>();
                const auto radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 2.0f * s;
                const auto c = area.getCentre();
                if (armed)
                {
                    g.setColour (VlLook::lit.withAlpha (0.35f));
                    g.fillEllipse (juce::Rectangle<float> (2.0f * radius + 6.0f * s, 2.0f * radius + 6.0f * s).withCentre (c));
                }
                g.setGradientFill (juce::ColourGradient (VlLook::capTop, c.x, c.y - radius, VlLook::capBottom, c.x, c.y + radius, false));
                g.fillEllipse (juce::Rectangle<float> (2.0f * radius, 2.0f * radius).withCentre (c));
                g.setColour (juce::Colours::black.withAlpha (0.5f));
                g.drawEllipse (juce::Rectangle<float> (2.0f * radius, 2.0f * radius).withCentre (c), 1.0f);
                const auto a = juce::degreesToRadians (-135.0f + 270.0f * v);
                g.setColour (VlLook::caseTop);
                g.drawLine (juce::Line<float> (c, c + juce::Point<float> (std::sin (a), -std::cos (a)) * (radius * 0.8f)), 2.2f * s);
                if (showValue)
                    drawValue (g, valueArea);
                break;
            }
            case Kind::led:
            {
                const auto d = juce::jmin (r.getHeight(), 16.0f * s);
                const auto led = juce::Rectangle<float> (d, d).withCentre ({ r.getX() + d * 0.5f + 1.0f, r.getCentreY() });
                const auto on = v > 0.5f;
                if (on)
                {
                    g.setColour (juce::Colour (0xffff2a1a).withAlpha (0.3f));
                    g.fillEllipse (led.expanded (2.5f * s));
                }
                g.setColour (on ? juce::Colour (0xffff2a1a) : juce::Colour (0xff3a0d0a));
                g.fillEllipse (led);
                g.setColour (juce::Colours::black.withAlpha (0.6f));
                g.drawEllipse (led, 1.0f);
                g.setColour (VlLook::ink);
                g.setFont (VlLook::font (9.0f * s));
                g.drawText (ledText, r.withTrimmedLeft (d + 6.0f * s), juce::Justification::centredLeft, false);
                break;
            }
        }
    }

    juce::String ledText; // LED: su rótulo, a la derecha

    // Repinta si cambió el valor o el estado de la rueda (el panel lo llama a 30 Hz)
    void refresh()
    {
        const auto v = param->getValue();
        const auto armed = WheelGate::armed (*this);
        if (std::abs (v - shown) > 1.0e-5f || armed != shownArmed)
        {
            shown = v;
            shownArmed = armed;
            repaint();
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
            return; // el menú contextual lo abre ParamMenu
        if (kind == Kind::led)
        {
            VlLook::setGesture (*param, value() > 0.5f ? 0.0f : 1.0f);
            return;
        }
        if (kind == Kind::switch3) // pulsar una posición la elige
        {
            auto area = getLocalBounds().toFloat();
            area.removeFromTop (11.0f * s);
            const auto track = slotArea (area);
            const auto n = juce::jmax (2, steps());
            const auto i = juce::jlimit (0, n - 1, (int) ((e.position.x - track.getX()) / track.getWidth() * (float) n));
            VlLook::setGesture (*param, (float) i / (float) (n - 1));
            return;
        }
        param->beginChangeGesture();
        gesture = true;
        dragStart = value();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! gesture)
            return;
        // Recorrido: la ranura (deslizadores) o 250 px (perilla); con Mayúsculas, 5 veces más fino
        auto travel = 250.0f;
        float d = (float) -e.getDistanceFromDragStartY();
        if (kind == Kind::hslide)
        {
            auto area = getLocalBounds().toFloat();
            if (showValue) area.removeFromRight (30.0f * s);
            travel = juce::jmax (20.0f, slotArea (area).getWidth() - capWidth());
            d = (float) e.getDistanceFromDragStartX();
        }
        else if (kind == Kind::vslide)
            travel = juce::jmax (20.0f, (float) getHeight() - (showValue ? 16.0f : 0.0f) * s - 14.0f * s);
        if (e.mods.isShiftDown())
            travel *= 5.0f;
        param->setValueNotifyingHost (snap (dragStart + d / travel));
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (gesture)
            param->endChangeGesture();
        gesture = false;
    }

    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        if (kind != Kind::led && kind != Kind::switch3 && menu != nullptr)
            menu->askValue (*param, *this);
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (! WheelGate::armed (*this) || w.deltaY == 0.0f || kind == Kind::led)
        {
            juce::Component::mouseWheelMove (e, w); // sin armar: la rueda desplaza el rack
            return;
        }
        const auto n = steps();
        const auto step = n > 1 && n <= 128 ? 1.0f / (float) (n - 1) : 0.01f;
        VlLook::setGesture (*param, snap (value() + (w.deltaY > 0.0f ? step : -step)));
    }

private:
    int steps() const { return param->getNumSteps(); }
    float value() const { return param->getValue(); }
    // Parámetros con pocos valores (enteros, conmutadores): al paso más cercano
    float snap (float v) const
    {
        v = juce::jlimit (0.0f, 1.0f, v);
        const auto n = steps();
        return n > 1 && n <= 128 ? std::round (v * (float) (n - 1)) / (float) (n - 1) : v;
    }
    float capWidth() const { return 24.0f * s; }
    juce::Rectangle<float> slotArea (juce::Rectangle<float> area) const
    {
        return area.withSizeKeepingCentre (area.getWidth() - 4.0f * s, 14.0f * s);
    }
    juce::Rectangle<float> capArea (juce::Rectangle<float> track, float v) const
    {
        const auto travel = track.getWidth() - capWidth();
        return juce::Rectangle<float> (capWidth(), 24.0f * s).withCentre ({ track.getX() + capWidth() * 0.5f + v * travel, track.getCentreY() });
    }
    void drawValue (juce::Graphics& g, juce::Rectangle<float> area) const
    {
        g.setColour (VlLook::ink);
        g.setFont (VlLook::font (9.5f * s));
        g.drawText (param->getCurrentValueAsText(), area, juce::Justification::centred, false);
    }

    KoniSynthProcessor& koni;
    Kind kind;
    juce::RangedAudioParameter* param;
    std::unique_ptr<ParamMenu> menu;
    bool gesture = false, shownArmed = false;
    float dragStart = 0.0f, shown = -1.0f;
};

//==============================================================================
// Conmutador MODE (PLAY / REC / CAL) con el aspecto de los del panel: ranura, tapa y rótulos en tinta encima. No es un
// parámetro: el modo es de la instancia y arranca en PLAY. Falta la posición OFF del aparato, que aquí no hace nada
struct VlModeSwitch : juce::Component, public juce::SettableTooltipClient
{
    explicit VlModeSwitch (KoniSynthProcessor& p) : koni (p)
    {
        setTooltip ("MODE. PLAY: the keyboard plays notes. REC: the keyboard plays and stores up to 100 notes in the "
                    "melody memory, for ONE KEY PLAY and AUTO PLAY. CAL: the keyboard (white keys G3-B5) and the "
                    "buttons work as the VL-1 calculator and nothing sounds. Switching stops the rhythm. "
                    "Default: PLAY.");
    }

    float s = 1.0f;

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        auto r = getLocalBounds().toFloat();
        const auto labels = r.removeFromTop (11.0f * s);
        const auto track = r.withSizeKeepingCentre (r.getWidth() - 4.0f * s, 14.0f * s);
        g.setColour (VlLook::slot);
        g.fillRoundedRectangle (track, 3.0f * s);

        const auto positionWidth = track.getWidth() / (float) numPositions;
        const auto capCentre = track.getX() + positionWidth * ((float) shown + 0.5f);
        const auto cap = juce::Rectangle<float> (24.0f * s, 24.0f * s).withCentre ({ capCentre, track.getCentreY() });
        VlLook::fillCap (g, cap, 2.0f * s);
        g.setColour (juce::Colours::white.withAlpha (0.18f));
        g.fillRect (cap.withSizeKeepingCentre (1.5f * s, cap.getHeight() - 6.0f * s));

        static constexpr const char* names[numPositions] { "PLAY", "REC", "CAL" }; // en el orden de VL1::Mode
        g.setFont (VlLook::font (8.0f * s));
        for (int i = 0; i < numPositions; ++i)
        {
            const auto label = labels.withX (track.getX() + positionWidth * (float) i).withWidth (positionWidth);
            g.setColour (i == shown ? VlLook::ink : VlLook::inkSoft);
            g.drawText (names[i], label, juce::Justification::centred, false);
        }
    }

    // La posición en la que se pulsa
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
            return;
        const auto clicked = juce::jlimit (0, numPositions - 1, e.x * numPositions / juce::jmax (1, getWidth()));
        koni.setVl1Mode ((VL1::Mode) clicked);
        refresh();
    }

    void refresh()
    {
        const auto current = (int) koni.getVl1Mode();
        if (current == shown)
            return;
        shown = current;
        repaint();
    }

private:
    static constexpr int numPositions = 3;
    KoniSynthProcessor& koni;
    int shown = 0;
};

//==============================================================================
// Tecla de la botonera (tapa de color; la serigrafía la dibuja el panel). lit: en marcha (MUSIC con la demo, RHYTHM
// esperando tecla, ADSR encendido); el texto, si lo hay, va en la tapa ajustado a su ancho (ADSR, Play/Stop, Edit Rhythms...)
struct VlKey : MidiActionButton<juce::Button>
{
    VlKey() : MidiActionButton<juce::Button> (juce::String()) {}

    juce::Colour cap = VlLook::capTop;
    bool lit = false, ring = false; // ring: ONE KEY PLAY (aro impreso en la tapa)
    juce::String text;
    float s = 1.0f;
    std::function<void (bool)> onHold; // TEMPO y ONE KEY PLAY: pulsada / soltada

    void buttonStateChanged() override
    {
        if (onHold) onHold (isDown());
    }

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        if (down) r.translate (0.0f, 1.0f);
        const auto base = down ? cap.darker (0.35f) : over ? cap.brighter (0.15f) : cap;
        g.setGradientFill (juce::ColourGradient (base.brighter (0.12f), 0.0f, r.getY(), base.darker (0.25f), 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 3.0f * s);
        g.setColour (lit ? VlLook::lit : juce::Colours::black.withAlpha (0.5f));
        g.drawRoundedRectangle (r, 3.0f * s, lit ? 2.5f : 1.0f);
        if (ring)
        {
            g.setColour (juce::Colour (0xffcceeee));
            g.drawEllipse (juce::Rectangle<float> (26.0f * s, 26.0f * s).withCentre (r.getCentre()), 2.0f * s);
        }
        if (text.isNotEmpty())
        {
            g.setColour (VlLook::caseTop);
            g.setFont (VlLook::font (juce::jmin (11.0f * s, r.getHeight() * 0.5f)));
            g.drawFittedText (text, r.reduced (3.0f * s, 1.0f).toNearestInt(), juce::Justification::centred, 1, 0.6f);
        }
    }
};

//==============================================================================
// Banda del teclado: las teclas blancas OFF, 0-9 (con el ritmo serigrafiado debajo, como en el aparato) y USER 1-8, que
// eligen vl1Rhythm; la del ritmo elegido, con el aro encendido. Pulsar la tecla encendida lo apaga (Off). USER abre la
// lista de los ritmos de usuario. Las teclas negras son decoración (el teclado del aparato). Clic derecho: menú del
// parámetro (MIDI Learn de vl1Rhythm)
struct VlRhythmKeys : juce::Component, public juce::SettableTooltipClient
{
    explicit VlRhythmKeys (KoniSynthProcessor& p) : koni (p), param (p.apvts.getParameter ("vl1Rhythm")), menu (p.apvts, "vl1Rhythm", *this)
    {
        setTooltip ("VL-1 rhythms, printed under the keys 0-9 of the VL-1 keyboard: click one to play it, click it again to stop "
                    "(Off). USER: your own rhythms (Edit Rhythms...). On the VL-1 you press RHYTHM and then a key 0-9; that also "
                    "works here. Right-click: MIDI Learn.");
    }

    static constexpr int numKeys = 12; // OFF, 0-9, USER
    float s = 1.0f;

    int current() const { return PvLook::index (*param); }
    int shownIndex = -1;

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xffefe3cc));
        g.fillRoundedRectangle (r, 6.0f * s);
        g.setColour (juce::Colour (0xffc9b993));
        g.drawRoundedRectangle (r.reduced (0.5f), 6.0f * s, 1.0f);

        static const char* names[numKeys] = { "OFF", "MARCH", "WALTZ", "4-BEAT", "SWING", "ROCK-1", "ROCK-2", "BOSSANOVA", "SAMBA",
                                               "RHUMBA", "BEGUINE", "USER" };
        const auto now = current();
        for (int i = 0; i < numKeys; ++i)
        {
            const auto k = key (i);
            const auto on = i < numKeys - 1 ? now == i : now >= numKeys - 1;
            g.setGradientFill (juce::ColourGradient (VlLook::keyTop, 0.0f, k.getY(), VlLook::keyBottom, 0.0f, k.getBottom(), false));
            g.fillRoundedRectangle (k, 4.0f * s);
            g.setColour (on ? VlLook::lit : VlLook::keyEdge);
            g.drawRoundedRectangle (k, 4.0f * s, on ? 2.5f * s : 1.0f);
            const auto label = juce::Rectangle<float> (k.getWidth() + 8.0f * s, 12.0f * s).withCentre ({ k.getCentreX(), k.getBottom() + 12.0f * s });
            g.setColour (i == numKeys - 1 || i == 0 ? VlLook::addition : VlLook::ink);
            g.setFont (VlLook::font (9.0f * s));
            juce::String text (names[i]);
            if (i == numKeys - 1)
                text = now >= numKeys - 1 ? param->getCurrentValueAsText().toUpperCase() : juce::String ("USER 1-8");
            g.drawFittedText (text, label.toNearestInt(), juce::Justification::centred, 1, 0.7f);
            if (i >= 1 && i <= 10) // la cifra de la calculadora
            {
                g.setColour (VlLook::ink);
                g.setFont (VlLook::font (8.5f * s));
                g.drawText (juce::String (i - 1), label.translated (0.0f, 14.0f * s), juce::Justification::centred, false);
            }
        }

        // Negras decorativas, encima de la parte alta de las blancas, con el hueco de Mi-Fa y Si-Do (patrón de 7; la primera
        // blanca hace de Fa). Pulsar sobre una negra elige la blanca de debajo
        static constexpr bool blackAfter[7] = { true, true, false, true, true, true, false };
        for (int i = 0; i < numKeys - 1; ++i)
            if (blackAfter[(size_t) ((i + 3) % 7)])
            {
                const auto k = key (i), next = key (i + 1);
                const auto b = juce::Rectangle<float> (0.6f * k.getWidth(), 0.58f * k.getHeight())
                                   .withCentre ({ 0.5f * (k.getRight() + next.getX()), k.getY() + 0.29f * k.getHeight() });
                g.setGradientFill (juce::ColourGradient (VlLook::blackKey.brighter (0.25f), 0.0f, b.getY(), VlLook::blackKey, 0.0f, b.getBottom(), false));
                g.fillRoundedRectangle (b, 2.5f * s);
                g.setColour (juce::Colours::black.withAlpha (0.6f));
                g.drawRoundedRectangle (b, 2.5f * s, 1.0f);
            }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
            return;
        for (int i = 0; i < numKeys; ++i)
            if (key (i).contains (e.position))
            {
                if (i == numKeys - 1)
                    return showUserMenu();
                set (current() == i ? 0 : i);
                return;
            }
    }

private:
    juce::Rectangle<float> key (int i) const
    {
        const auto w = ((float) getWidth() - 20.0f * s) / (float) numKeys;
        // Blancas de 140 px de diseño (la banda mide 212: debajo, el nombre del ritmo y la cifra)
        const auto h = (float) getHeight() - 74.0f * s;
        return { 10.0f * s + w * (float) i + 2.0f * s, 12.0f * s, w - 4.0f * s, h };
    }

    void set (int index)
    {
        VlLook::setGesture (*param, param->convertTo0to1 ((float) index));
    }

    void showUserMenu()
    {
        juce::PopupMenu m;
        const auto now = current();
        for (int u = 0; u < UserRhythms::numSlots; ++u)
            m.addItem (numKeys - 1 + u + 1, "User " + juce::String (u + 1), true, now == numKeys - 1 + u);
        // Anclado a la tecla USER (no a todo el teclado: saldría en la otra punta)
        const auto area = localAreaToGlobal (key (numKeys - 1).toNearestInt());
        m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (area),
                         [safe = juce::Component::SafePointer<VlRhythmKeys> (this)] (int result)
                         {
                             if (safe != nullptr && result > 0)
                                 safe->set (result - 1);
                         });
    }

    KoniSynthProcessor& koni;
    juce::RangedAudioParameter* param;
    ParamMenu menu;
};

//==============================================================================
class Vl1Panel : public juce::Component, public RackSurface, private juce::Timer
{
public:
    static constexpr float designW = 1600.0f, designH = 470.0f;

    std::function<void()> onEditRhythms; // lo pone el editor: abre el editor de ritmos (VL-1)

    explicit Vl1Panel (KoniSynthProcessor& p) : koni (p)
    {
        using K = VlControl::Kind;
        const auto add = [this] (const char* id, K k, float x, float y, float w, float h, const juce::String& tip = {}) -> VlControl&
        {
            auto& c = *controls.emplace_back (std::make_unique<VlControl> (koni, id, k, tip));
            addAndMakeVisible (c);
            places.push_back ({ x, y, w, h });
            return c;
        };
        const auto addition = [this] (const char* id) { return paramTooltip (koni.apvts, id) + " Not on the original."; };

        // Fila de arriba (rectángulos en px de diseño: x, y, ancho, alto)
        add ("outputGain", K::hslide, 510, 33, 146, 26,
             "VOLUME: on the VL-1, its volume slider; here the Output gain at the end of the chain (the same control as OUTPUT "
             "in the SIGNAL strip). " + paramTooltip (koni.apvts, "outputGain"));
        add ("vl1Balance", K::hslide, 690, 33, 156, 26);
        add ("vl1Octave", K::switch3, 886, 24, 90, 35).positions = { "LOW", "MIDDLE", "HIGH" };
        add ("vl1Poly", K::led, 1350, 38, 60, 18, addition ("vl1Poly")).ledText = "POLY";
        voices = &add ("vl1Voices", K::hslide, 1458, 34, 120, 26, addition ("vl1Voices"));
        voices->showValue = true;
        // Ritmo (añadidos)
        add ("rhythmSync", K::led, 1430, 100, 58, 15, addition ("rhythmSync")).ledText = "SYNC";
        add ("rhythmFree", K::led, 1430, 116, 58, 15, addition ("rhythmFree")).ledText = "FREE";
        tempo = &add ("vl1Tempo", K::hslide, 1396, 145, 160, 26, addition ("vl1Tempo"));
        tempo->showValue = true;
        // Bloque ADSR: A D SL ST R en vertical, Vibrato y Tremolo en perilla
        const char* adsr[] = { "vl1Attack", "vl1Decay", "vl1SustainLevel", "vl1SustainTime", "vl1Release" };
        for (int i = 0; i < 5; ++i)
            add (adsr[i], K::vslide, 1150.0f + 66.0f * (float) i, 290, 40, 150, addition (adsr[i])).showValue = true;
        add ("vl1Vibrato", K::knob, 1505, 296, 50, 62, addition ("vl1Vibrato")).showValue = true;
        add ("vl1Tremolo", K::knob, 1505, 376, 50, 62, addition ("vl1Tremolo")).showValue = true;

        // Pantalla (solo el LCD) y el selector de modo, en su sitio del panel
        addAndMakeVisible (display);
        addAndMakeVisible (mode);

        // SOUND: desplegable (más cómodo que el conmutador deslizante del aparato) con la cifra del código ADSR
        sound.addItemList ({ "0 - Piano", "1 - Fantasy", "2 - Violin", "3 - Flute", "4 - Guitar 1", "5 - Guitar 2",
                             "6 - English Horn", "7 - Electro 1", "8 - Electro 2", "9 - Electro 3" }, 1);
        soundAttachment = std::make_unique<APVTS::ComboBoxAttachment> (koni.apvts, "vl1Sound", sound);
        soundMenu = std::make_unique<ParamMenu> (koni.apvts, "vl1Sound", sound);
        sound.setTooltip ("SOUND: " + paramTooltip (koni.apvts, "vl1Sound"));
        addAndMakeVisible (sound);

        // Botonera: tecla k = VL1Calculator::keyReset + k; 9 = ADSR, el selector de sonido
        const std::array<juce::String, 10> tips {
            "RESET (PLAY, REC): stops the rhythm, the notes, AUTO PLAY and the demo, and goes back to the start of the "
            "melody. AC (CAL): clears everything except the memory.",
            "DEL (REC): deletes the last note stored, or the one ONE KEY PLAY has just played; the next key takes its "
            "place. DEL (PLAY): then AUTO PLAY plays the melody 4 times. C (CAL): clears the number being "
            "entered or the error.",
            "TEMPO up (PLAY): tempo +1, up to +9. Holding it makes the vibrato a notch faster, like the VL-1. Square root (CAL).",
            "TEMPO down (PLAY): tempo -1, down to -9. Holding it makes the vibrato a notch faster, like the VL-1. Percent (CAL).",
            "RHYTHM (PLAY): then press a key 0-9 to start a rhythm (0 = March ... 9 = Beguine); that key does not sound. RESET "
            "stops it, as on the VL-1.",
            "ML-C (REC): clears the melody and sets the tempo to 0. MC (CAL): clears the memory.",
            "MUSIC (PLAY): plays the VL-1 demo (German Folk Song, 4 times, tempo set to 4); press again or RESET to stop it. "
            "MR (CAL): recalls the memory.",
            "AUTO PLAY: plays the melody stored in REC, with its rhythm; press again to pause and to go on, RESET to "
            "stop. TEMPO, SOUND and OCTAVE work while it plays. DEL first: 4 times. M- (CAL): subtracts the result "
            "from the memory.",
            "ONE KEY PLAY: each press plays the next note of the melody stored in REC, for as long as you hold it. In "
            "REC it also stores your timing, and keys pressed after it insert notes there. M+ (CAL): adds the result "
            "to the memory.",
            "ADSR (the ADSR position of the VL-1 sound selector): when lit, the sound is the 8-digit code stored in the calculator "
            "memory (waveform, A, D, SL, ST, R, V, T), loaded on switching back to PLAY or on turning ADSR on. To program it: CAL, "
            "MC, type the 8 digits, M+, PLAY. The ADSR block below sets the same values with controls. Default: off." };
        for (int k = 0; k < 10; ++k)
        {
            auto& b = keys[(size_t) k];
            b.setTooltip (tips[(size_t) k] + " Right-click: MIDI Learn.");
            b.learn = &koni.midiLearn;
            b.action = MidiLearn::actionVl1Reset + k;
            b.setTriggeredOnMouseDown (true); // los botones del VL-1 actúan al pulsar
            b.setWantsKeyboardFocus (false);
            if (k == 9)
                b.onClick = [this] { koni.setVl1Adsr (! koni.isVl1Adsr()); };
            else
                b.onClick = [this, k] { koni.vl1Key (VL1Calculator::keyReset + k); };
            if (k == 2 || k == 3)
                b.onHold = [this] (bool held) { koni.setVl1TempoHeld (held && ! koni.isVl1CalMode()); };
            if (k == 8)
                b.onHold = [this] (bool held) { koni.setVl1OneKeyHeld (held); };
            addAndMakeVisible (b);
        }
        keys[0].cap = VlLook::reset;
        keys[6].cap = VlLook::music;
        keys[7].cap = VlLook::teal;
        keys[8].cap = VlLook::tealBig;
        keys[8].ring = true;
        keys[9].text = "ADSR";
        // La segunda tecla ONE KEY PLAY del aparato: la misma acción
        oneKeyTwin.cap = VlLook::tealBig;
        oneKeyTwin.ring = true;
        oneKeyTwin.setTooltip (tips[8] + " Right-click: MIDI Learn.");
        oneKeyTwin.learn = &koni.midiLearn;
        oneKeyTwin.action = MidiLearn::actionVl1OneKey;
        oneKeyTwin.setTriggeredOnMouseDown (true);
        oneKeyTwin.setWantsKeyboardFocus (false);
        oneKeyTwin.onHold = [this] (bool held) { koni.setVl1OneKeyHeld (held); };
        oneKeyTwin.onClick = [this] { koni.vl1Key (VL1Calculator::keyOneKey); };
        addAndMakeVisible (oneKeyTwin);

        // Play/Stop del ritmo y Edit Rhythms... (añadidos)
        run.text = "Play";
        run.setTooltip ("Play/Stop the rhythm (not on the original: there only RESET stops it). Stop sets the rhythm to Off; Play "
                        "resumes the last one that played (March if none). With Sync on and the host stopped, the rhythm waits for "
                        "the host to play. Right-click: MIDI Learn.");
        run.learn = &koni.midiLearn;
        run.action = MidiLearn::actionVl1RhythmRun;
        run.onClick = [this] { koni.toggleVl1Rhythm(); };
        addAndMakeVisible (run);
        edit.text = "Edit Rhythms...";
        edit.setTooltip ("Open the rhythm editor: draw your own rhythms (User 1-8) with the three VL-1 sounds (Pock, Peek, Noise; "
                         "one per step as on the VL-1; with Poly on, several at once). Each one is a MIDI file you can also edit elsewhere (channel 10: notes 36, 37, 42). Not on "
                         "the original.");
        edit.onClick = [this] { if (onEditRhythms) onEditRhythms(); };
        addAndMakeVisible (edit);

        addAndMakeVisible (rhythmKeys);
        envView.setTooltip ("The ADSR envelope of the current sound (A, D, SL, ST, R); not on the original.");
        addAndMakeVisible (envView);

        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        const auto box = [this] (float x, float y, float w, float h) { return juce::Rectangle<float> (x * sx, y * sy, w * sx, h * sy); };
        const auto at = [this] (float x, float y) { return juce::Point<float> (x * sx, y * sy); };
        const auto text = [&] (const juce::String& t, float x, float y, float px, juce::Colour c, float width = 200.0f,
                               juce::Justification j = juce::Justification::centred)
        {
            g.setColour (c);
            g.setFont (VlLook::font (px * s));
            const auto w = width * s;
            const auto p = at (x, y);
            const auto r = j == juce::Justification::centred ? juce::Rectangle<float> (w, px * s * 1.4f).withCentre (p)
                                                             : juce::Rectangle<float> (p.x, p.y - px * s * 0.7f, w, px * s * 1.4f);
            g.drawFittedText (t, r.toNearestInt(), j, 1, 0.7f);
        };
        const auto dashed = [&] (juce::Rectangle<float> r, const juce::String& caption)
        {
            juce::Path p;
            p.addRoundedRectangle (r, 4.0f * s);
            juce::Path d;
            const float dash[] = { 5.0f * s, 3.0f * s };
            juce::PathStrokeType (1.2f).createDashedStroke (d, p, dash, 2);
            g.setColour (VlLook::addition);
            g.fillPath (d);
            g.setFont (VlLook::font (8.0f * s));
            g.drawText (caption, r.reduced (8.0f * s, 3.0f * s).withHeight (12.0f * s), juce::Justification::centredLeft, false);
        };

        // Caja crema
        const auto all = getLocalBounds().toFloat();
        g.setGradientFill (juce::ColourGradient (VlLook::caseTop, 0.0f, 0.0f, VlLook::caseBottom, 0.0f, all.getBottom(), false));
        g.fillRoundedRectangle (all, 10.0f * s);
        g.setColour (VlLook::caseEdge);
        g.drawRoundedRectangle (all.reduced (0.5f), 10.0f * s, 1.0f);

        // Bloque oscuro de la pantalla (sin la rejilla del altavoz: su sitio es para que las 9 cifras salgan grandes)
        g.setColour (VlLook::lcdBlock);
        g.fillRoundedRectangle (box (14, 14, 462, 200), 6.0f * s);

        // Serigrafía de los deslizadores y conmutadores
        text (juce::CharPointer_UTF8 ("MIN  \xc2\xb7  VOLUME  \xc2\xb7  MAX"), 583, 26, 9, VlLook::ink);
        text (juce::CharPointer_UTF8 ("RHYTHM  \xc2\xb7  BALANCE  \xc2\xb7  MELODY"), 768, 26, 9, VlLook::ink);
        text ("OCTAVE", 931, 16, 9, VlLook::ink);
        text ("SOUND", 1078, 16, 9, VlLook::ink);
        text (juce::CharPointer_UTF8 ("PIANO \xc2\xb7 FANTASY \xc2\xb7 VIOLIN \xc2\xb7 FLUTE \xc2\xb7 GUITAR \xc2\xb7 ..."), 1078, 28, 7.5f, VlLook::ink, 190);
        text ("MODE", 1271, 16, 9, VlLook::ink);

        // Botonera: serigrafía de PLAY encima y de CAL debajo; la del modo actual, más oscura
        const auto cal = koni.isVl1CalMode();
        const auto playInk = cal ? VlLook::ink.withAlpha (0.35f) : VlLook::ink, calInk = cal ? VlLook::ink : VlLook::ink.withAlpha (0.35f);
        const juce::String up = juce::CharPointer_UTF8 ("\xe2\x96\xb2"), down = juce::CharPointer_UTF8 ("\xe2\x96\xbc");
        text ("RESET", 530, 97, 9, playInk);
        text ("DEL", 596, 97, 9, playInk);
        text ("TEMPO", 695, 90, 9, playInk);
        text (up, 662, 101, 8, playInk);
        text (down, 728, 101, 8, playInk);
        text ("RHYTHM", 794, 97, 9, playInk);
        text ("ML-C", 860, 97, 9, playInk);
        text ("MUSIC", 926, 97, 9, playInk);
        text ("AUTO PLAY", 992, 97, 9, playInk);
        text ("ONE KEY PLAY", 1105, 90, 9, playInk);
        text ("AC", 530, 175, 9, calInk);
        text ("C", 596, 175, 9, calInk);
        text (juce::CharPointer_UTF8 ("\xe2\x88\x9a"), 662, 175, 9, calInk);
        text ("%", 728, 175, 9, calInk);
        text ("MC", 860, 175, 9, calInk);
        text ("MR", 926, 175, 9, calInk);
        text (juce::CharPointer_UTF8 ("M\xe2\x88\x92"), 992, 175, 9, calInk);
        text ("M+", 1105, 175, 9, calInk);

        // Lo añadido: recuadros discontinuos
        dashed (box (1340, 16, 246, 50), "NOT ON THE ORIGINAL");
        text ("VOICES", 1418, 47, 9, voices->getAlpha() < 1.0f ? VlLook::ink.withAlpha (0.35f) : VlLook::ink, 60,
              juce::Justification::centredLeft);
        dashed (box (1340, 80, 246, 96), "RHYTHM  (NOT ON THE ORIGINAL)");
        text ("TEMPO", 1352, 158, 9, VlLook::ink, 44, juce::Justification::centredLeft);

        // Banda del teclado
        g.setColour (juce::Colour (0xffb9aa8d));
        g.fillRect (box (0, 226, 1600, 6));
        dashed (box (928, 244, 658, 212), "ADSR SOUND  (ON THE ORIGINAL: AN 8-DIGIT CODE TYPED IN CAL)");
        const char* adsrNames[] = { "ATTACK", "DECAY", "SUS LEVEL", "SUS TIME", "RELEASE" };
        for (int i = 0; i < 5; ++i)
            text (adsrNames[i], 1170.0f + 66.0f * (float) i, 280, 9, VlLook::ink, 64);
        text ("VIBRATO", 1530, 287, 9, VlLook::ink, 70);
        text ("TREMOLO", 1530, 368, 9, VlLook::ink, 70);
    }

    void resized() override
    {
        sx = (float) getWidth() / designW;
        sy = (float) getHeight() / designH;
        s = juce::jmin (sx, sy);
        const auto box = [this] (float x, float y, float w, float h)
        {
            // Posición con sx / sy; tamaño con s, centrado en el rectángulo de diseño (los mandos no se deforman)
            const auto c = juce::Point<float> ((x + 0.5f * w) * sx, (y + 0.5f * h) * sy);
            return juce::Rectangle<float> (w * s, h * s).withCentre (c).toNearestInt();
        };
        for (size_t i = 0; i < controls.size(); ++i)
        {
            const auto& pl = places[i];
            controls[i]->s = s;
            controls[i]->setBounds (box (pl.x, pl.y, pl.w, pl.h));
        }
        // Vl1Display dibuja sus 9 posiciones del mayor tamaño que cabe (cifra h = min ((alto - 16) / 2,35, (ancho - 16) / 7,8)):
        // con 454 x 192 de diseño, h = 56 px (antes, con la rejilla, 39)
        display.setBounds (juce::Rectangle<float> (18.0f * sx, 18.0f * sy, 454.0f * sx, 192.0f * sy).toNearestInt());
        mode.s = s;
        mode.setBounds (box (1226, 24, 90, 35));
        sound.setBounds (box (1012, 36, 132, 24));
        // Botonera: x de la tapa, ancho y alto en px de diseño
        const std::array<std::array<float, 3>, 9> k { { { 512, 36, 58 }, { 578, 36, 58 }, { 644, 36, 52 }, { 710, 36, 52 },
                                                         { 776, 36, 58 }, { 842, 36, 58 }, { 908, 36, 58 }, { 974, 36, 58 },
                                                         { 1046, 56, 64 } } };
        for (int i = 0; i < 9; ++i)
        {
            keys[(size_t) i].s = s;
            const auto h = k[(size_t) i][2];
            keys[(size_t) i].setBounds (box (k[(size_t) i][0], 162.0f - h, k[(size_t) i][1], h));
        }
        oneKeyTwin.s = s;
        oneKeyTwin.setBounds (box (1108, 98, 56, 64));
        keys[9].s = s;
        keys[9].setBounds (box (1152, 36, 50, 24));
        run.s = edit.s = s;
        run.setBounds (box (1350, 100, 74, 30));
        edit.setBounds (box (1490, 100, 90, 30));
        rhythmKeys.s = s;
        rhythmKeys.setBounds (juce::Rectangle<float> (14.0f * sx, 244.0f * sy, 900.0f * sx, 212.0f * sy).toNearestInt());
        envView.setBounds (juce::Rectangle<float> (940.0f * sx, 266.0f * sy, 190.0f * sx, 176.0f * sy).toNearestInt());
    }

private:
    struct Place { float x, y, w, h; };

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        for (auto& c : controls)
            c->refresh();
        mode.refresh();
        if (rhythmKeys.current() != rhythmKeys.shownIndex)
        {
            rhythmKeys.shownIndex = rhythmKeys.current();
            rhythmKeys.repaint();
        }
        // Botonera: encendida (en marcha) e inerte (sin función en el modo actual, 35 %)
        const auto cal = koni.isVl1CalMode();
        const auto demo = koni.isVl1DemoPlaying();
        for (int k = 0; k < 10; ++k)
        {
            auto& b = keys[(size_t) k];
            const auto lit = isKeyLit (k);
            const auto alpha = isKeyInert (k) ? 0.35f : 1.0f;
            // El alfa se guarda en 8 bits (0,35 -> 89/255 = 0,349): compararlo exacto repintaba las teclas inertes en cada tic
            if (b.lit != lit || std::abs (b.getAlpha() - alpha) > 0.01f)
            {
                b.lit = lit;
                b.setAlpha (alpha);
                b.repaint();
            }
        }
        oneKeyTwin.setAlpha (keys[8].getAlpha());
        // Play/Stop: el texto dice lo que hará; inerte en CAL y con la demo (no hace nada). Voices: solo con Poly
        const juce::String runText = koni.isVl1RhythmRunning() ? "Stop" : "Play";
        if (run.text != runText)
        {
            run.text = runText;
            run.repaint();
        }
        run.setAlpha (cal || demo ? 0.35f : 1.0f);
        voices->setAlpha (koni.apvts.getRawParameterValue ("vl1Poly")->load() > 0.5f ? 1.0f : 0.35f);
        if (cal != shownCal) // serigrafía de la botonera: la del modo actual
        {
            shownCal = cal;
            repaint();
        }
    }

    // Teclas de la botonera, en el orden de keys
    enum PanelKey
    {
        resetKey, delKey, tempoUpKey, tempoDownKey, rhythmKey,
        mlcKey, musicKey, autoPlayKey, oneKeyPlayKey, adsrKey
    };

    bool isKeyLit (int key) const
    {
        if (key == adsrKey)
            return koni.isVl1Adsr();
        if (koni.isVl1CalMode())
            return false;
        switch (key)
        {
            case delKey:      return koni.isVl1RepeatArmed();
            case rhythmKey:   return koni.isVl1RhythmArmed();
            case musicKey:    return koni.isVl1DemoPlaying();
            case autoPlayKey: return koni.isVl1AutoPlayOn();
            default:          return false;
        }
    }

    // Sin función ahora mismo: las de la melodía, mientras no haya ninguna grabada
    bool isKeyInert (int key) const
    {
        const auto currentMode = koni.getVl1Mode();
        if (currentMode == VL1::Mode::cal)
            return key == rhythmKey;
        switch (key)
        {
            case rhythmKey:     return koni.isVl1DemoPlaying();
            case mlcKey:        return currentMode != VL1::Mode::rec || ! koni.hasVl1Melody();
            case delKey:
            case autoPlayKey:
            case oneKeyPlayKey: return ! koni.hasVl1Melody();
            default:            return false;
        }
    }

    KoniSynthProcessor& koni;
    std::vector<std::unique_ptr<VlControl>> controls;
    std::vector<Place> places;
    VlControl* voices = nullptr;
    VlControl* tempo = nullptr;
    Vl1Display display { koni };
    VlModeSwitch mode { koni };
    juce::ComboBox sound;
    std::unique_ptr<APVTS::ComboBoxAttachment> soundAttachment;
    std::unique_ptr<ParamMenu> soundMenu;
    std::array<VlKey, 10> keys;
    VlKey oneKeyTwin, run, edit;
    VlRhythmKeys rhythmKeys { koni };
    StageEnvView envView { koni.apvts, EngineEnv::vl1() };
    float sx = 1.0f, sy = 1.0f, s = 1.0f;
    bool shownCal = false;
};
