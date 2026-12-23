// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (JUCE, Params, Widgets ya incluidos). No es una
// cabecera independiente.
#pragma once

#include "PolivoksType.h"

// Panel del motor Polivoks con la disposición del aparato de 1982 (User/Polivoks/PANEL.md: rótulos de la serigrafía rusa,
// escalas impresas, posiciones medidas sobre la foto de 1565 x 882 px y colores). Cada mando está en su centro medido; el
// rótulo principal va en inglés y el original ruso, pequeño, debajo. Del aparato se conservan el orden, los bloques, las
// escalas y los colores; el tipo de control es el más usable en pantalla: los conmutadores giratorios (DIAPAZON, FORMA,
// REZHIM del modulador) abren un menú con sus glifos, como el selector de onda del VL-1; las perillas muestran el valor en su
// unidad mientras se mueven. El diagrama ФНЧ / ПФ serigrafiado se dibuja con el corte y la resonancia actuales y el LED del
// modulador sigue al LFO. Lo que es serigrafía del aparato (rótulos rusos, cifras de las escalas) va con su letra (PvType,
// PolivoksType.h) y el logo es un SVG trazado sobre una foto (Resources/polivoks/logo.svg); los rótulos en inglés, que no son
// del aparato, con Bahnschrift. A la derecha del instrumento, el pedal ПЕДАЛЬ (pvPedal), que se asigna por MIDI Learn.
// Colores (PANEL.md sección 4, valores propuestos: estimación a partir de fotos); no siguen el skin
namespace PvLook
{
    inline const juce::Colour panel { 0xff1f2722 }, panelDark { 0xff1b221e }, logoBox { 0xff18201b }, silk { 0xffdcdbce },
                              logoInk { 0xffe0e0d6 }, divider { 0xff939991 }, cheek { 0xff1a1a1a }, cap { 0xffddd5b8 },
                              capDown { 0xffb8ae92 }, power { 0xffb03038 }, led { 0xffff3020 }, trace { 0xfff2e6a0 };

    // Tipografía de los rótulos en inglés (no son del aparato): Bahnschrift en Windows; en otro sistema, la que JUCE
    // sustituya. Los de la serigrafía original (ruso, cifras de las escalas) van con PvType
    inline juce::FontOptions font (float px, bool bold = false)
    {
        return juce::FontOptions ("Bahnschrift", px, bold ? juce::Font::bold : juce::Font::plain);
    }
    // Altura de letra de PvType para un texto que antes medía px con Bahnschrift (su altura de mayúscula ≈ 0,66 del tamaño)
    inline float capFor (float px) { return 0.66f * px; }

    // Texto centrado en 'at': con la letra de la serigrafía si la tiene entera; si no, con la fuente del sistema
    inline void silkText (juce::Graphics& g, const juce::String& t, juce::Point<float> at, float px, bool bold, float maxWidth)
    {
        if (PvType::supports (t))
            PvType::draw (g, t, at, capFor (px), maxWidth);
        else
        {
            g.setFont (font (px, bold));
            g.drawText (t, juce::Rectangle<float> (maxWidth, px * 1.4f).withCentre (at), juce::Justification::centred, false);
        }
    }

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

    // Glifos de forma de onda en una caja de 16 x 10 unidades (PANEL.md: ФОРМА y РЕЖИМ del modulador)
    enum class Glyph { none, triangle, saw, square, pulse, narrowPulse, noise, steps };
    inline juce::Path glyphPath (Glyph g)
    {
        juce::Path p;
        const auto line = [&p] (std::initializer_list<float> xy)
        {
            auto it = xy.begin();
            p.startNewSubPath (it[0], it[1]);
            for (it += 2; it != xy.end(); it += 2)
                p.lineTo (it[0], it[1]);
        };
        switch (g)
        {
            case Glyph::triangle:    line ({ 0, 10, 8, 0, 16, 10 }); break;
            case Glyph::saw:         line ({ 0, 10, 12, 0, 12, 10, 16, 6 }); break;
            case Glyph::square:      line ({ 0, 10, 0, 1, 8, 1, 8, 10, 16, 10 }); break;
            case Glyph::pulse:       line ({ 0, 10, 0, 1, 5, 1, 5, 10, 16, 10 }); break;
            case Glyph::narrowPulse: line ({ 0, 10, 0, 1, 2.5f, 1, 2.5f, 10, 16, 10 }); break;
            case Glyph::noise:       line ({ 0, 6, 2, 1, 4, 8, 6, 3, 8, 10, 10, 2, 12, 7, 14, 0, 16, 6 }); break;
            case Glyph::steps:       line ({ 0, 10, 0, 7, 4, 7, 4, 2, 8, 2, 8, 8, 12, 8, 12, 4, 16, 4 }); break;
            case Glyph::none:        break;
        }
        return p;
    }
    inline void drawGlyph (juce::Graphics& g, Glyph glyph, juce::Rectangle<float> area, float stroke)
    {
        auto p = glyphPath (glyph);
        p.applyTransform (p.getTransformToScaleToFit (area, true));
        g.strokePath (p, juce::PathStrokeType (stroke));
    }
}

// Un mando del panel: perilla (con su escala impresa), conmutador giratorio (con glifos o rótulos alrededor) o tecla de
// enclavamiento (tapa marfil). Dibuja también sus rótulos. Arrastre vertical; rueda tras 300 ms quieto (WheelGate); doble
// clic en una perilla = teclear el valor; clic derecho = menú del parámetro (Reset, Set value, MIDI Learn). Sin parámetro
// (PHONES, OUTPUT): solo se dibuja, atenuado, con su tooltip
struct PvControl : juce::Component, public juce::SettableTooltipClient
{
    enum class Kind { pot, rotary, key, pedal };
    enum class Scale { zeroToSix, minMax, bipolar };   // S06, SMM, SBI de PANEL.md sección 2
    struct Position { float angle; juce::String text; PvLook::Glyph glyph = PvLook::Glyph::none; };

    PvControl (KoniSynthProcessor& p, const juce::String& paramId, Kind k, juce::String english, juce::String russian, juce::String tip)
        : koni (p), kind (k), en (std::move (english)), ru (std::move (russian))
    {
        param = paramId.isEmpty() ? nullptr : koni.apvts.getParameter (paramId);
        if (param != nullptr)
        {
            menu = std::make_unique<ParamMenu> (koni.apvts, paramId, *this);
            menu->atMouse = true; // el control incluye su serigrafía: bajo sus límites, el menú quedaba lejos del mando
            WheelGate::enable (*this);
            setTooltip (tip.isEmpty() ? en + " (" + ru + "): " + paramTooltip (koni.apvts, paramId) : tip);
        }
        else
        {
            inert = true;
            setTooltip (tip);
        }
    }

    // Escala de diseño (px de diseño -> px del componente) y centro del dial en coordenadas locales; los pone el panel
    float s = 1.0f;
    juce::Point<float> centre;
    static constexpr float potR = 17.0f, rotaryR = 26.0f, capW = 22.0f, capH = 30.0f;

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        const auto op = inert ? 0.35f : 1.0f;
        if (kind == Kind::pot) paintPot (g, op);
        else if (kind == Kind::rotary) paintRotary (g);
        else if (kind == Kind::pedal) paintPedal (g);
        else paintKey (g, op);

        // Valor distinto del preset cargado: punto del acento a la izquierda del nombre, parpadeando (como Knob)
        if (dotShown)
        {
            juce::Point<float> at;
            if (en.isNotEmpty())
            {
                const auto tw = juce::GlyphArrangement::getStringWidth (juce::Font (PvLook::font (13.0f * s, true)), en);
                at = { centre.x - tw * 0.5f - 7.0f * s, legendY };
            }
            else
                at = centre.translated (-(capW * 0.5f + 8.0f) * s, 0.0f);
            const auto r = juce::Rectangle<float> (5.0f * s, 5.0f * s).withCentre (at);
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.fillEllipse (r.expanded (1.0f));
            g.setColour (Skin::accent());
            g.fillEllipse (r);
        }
    }

    // Repinta solo si cambió el valor, el estado de la rueda o la fase del punto de preset (el panel lo llama a 30 Hz)
    void refresh()
    {
        const auto v = param != nullptr ? param->getValue() : 0.0f;
        const auto knob = knobFromParam (v); // cambia también con el modo de rango, sin que cambie el valor
        const auto armed = WheelGate::armed (*this);
        auto modified = false;
        if (param != nullptr)
            if (const auto ref = koni.presetManager.presetValue (param->getParameterID()); ref.has_value())
                modified = std::abs (v - *ref) > 1.0e-4f; // tolerancia de isDirty, en escala 0..1
        const auto dot = modified && Knob::blinkOn();
        if (std::abs (v - shownValue) > 1.0e-5f || std::abs (knob - shownKnob) > 1.0e-5f || armed != shownArmed || dot != dotShown)
        {
            shownValue = v;
            shownKnob = knob;
            shownArmed = armed;
            dotShown = dot;
            repaint();
            if (bubble.isShowing())
                showBubble (true);
        }
    }

    void mouseEnter (const juce::MouseEvent&) override { hovered = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hovered = false; repaint(); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu() || inert || param == nullptr)
            return; // el menú contextual lo abre ParamMenu
        dragged = false;
        dragStartValue = knobFromParam (param->getValue());
        dragStartIndex = PvLook::index (*param);
        if (kind == Kind::key)
        {
            PvLook::setIndex (*param, 1 - PvLook::index (*param));
            return;
        }
        param->beginChangeGesture();
        gesture = true;
        if (kind == Kind::pot || kind == Kind::pedal)
            showBubble (true);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! gesture || param == nullptr)
            return;
        const auto dy = (float) -e.getDistanceFromDragStartY();
        if (std::abs (dy) > 3.0f)
            dragged = true;
        if (kind == Kind::rotary) // 28 px por posición, como los conmutadores del resto de la interfaz
        {
            const auto i = juce::jlimit (0, PvLook::steps (*param) - 1, dragStartIndex + (int) std::floor (dy / 28.0f + 0.5f));
            param->setValueNotifyingHost ((float) i / (float) (PvLook::steps (*param) - 1));
        }
        else // recorrido entero en 250 px; con Mayúsculas, 5 veces más fino
        {
            const auto span = e.mods.isShiftDown() ? 1250.0f : 250.0f;
            param->setValueNotifyingHost (paramFromKnob (dragStartValue + dy / span));
            showBubble (true);
        }
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
            return; // clic derecho: solo el menú contextual (ParamMenu), no la lista de opciones
        if (gesture && param != nullptr)
            param->endChangeGesture();
        gesture = false;
        showBubble (false);
        if (kind == Kind::rotary && ! dragged && param != nullptr)
            showChoiceMenu (e.getScreenPosition()); // clic sin arrastrar: lista con los glifos y los nombres, donde se hizo clic
    }

    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        if ((kind == Kind::pot || kind == Kind::pedal) && param != nullptr && menu != nullptr && ! inert)
            menu->askValue (*param, *this);
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (! WheelGate::armed (*this) || param == nullptr || inert || w.deltaY == 0.0f || kind == Kind::key)
        {
            juce::Component::mouseWheelMove (e, w); // sin armar: la rueda desplaza el rack
            return;
        }
        if (kind == Kind::rotary)
            PvLook::setIndex (*param, PvLook::index (*param) + (w.deltaY > 0.0f ? 1 : -1));
        else
            PvLook::setNormalised (*param, paramFromKnob (knobFromParam (param->getValue()) + (w.deltaY > 0.0f ? 0.01f : -0.01f)));
    }

    KoniSynthProcessor& koni;
    juce::RangedAudioParameter* param = nullptr;
    Kind kind;
    Scale scale = Scale::zeroToSix;
    juce::String en, ru;
    std::vector<Position> positions;            // conmutador giratorio: ángulo (grados, 0 = 12 en punto) y rótulo o glifo
    juce::String topText, bottomText;           // tecla: rótulos encima y debajo de la tapa
    int pressedIndex = 1;                        // tecla: índice del parámetro con la tapa hundida
    bool inert = false;
    // Recorrido de la perilla en la escala 0..1 del parámetro: valor al principio, a las 12 en punto y al final (lineal a
    // tramos). Vacío = el parámetro entero. Lo usan DETUNE y ENV AMOUNT para el rango Original / Extended
    std::function<std::array<float, 3>()> travel;

    float knobFromParam (float v) const
    {
        if (! travel) return v;
        const auto t = travel();
        const auto u = v <= t[1] ? (t[1] > t[0] ? 0.5f * (v - t[0]) / (t[1] - t[0]) : 0.0f)
                                 : (t[2] > t[1] ? 0.5f + 0.5f * (v - t[1]) / (t[2] - t[1]) : 1.0f);
        return juce::jlimit (0.0f, 1.0f, u);
    }
    float paramFromKnob (float u) const
    {
        u = juce::jlimit (0.0f, 1.0f, u);
        if (! travel) return u;
        const auto t = travel();
        return u <= 0.5f ? t[0] + (t[1] - t[0]) * 2.0f * u : t[1] + (t[2] - t[1]) * (2.0f * u - 1.0f);
    }

private:
    static juce::Point<float> polar (juce::Point<float> c, float r, float degrees)
    {
        const auto a = juce::degreesToRadians (degrees);
        return { c.x + r * std::sin (a), c.y - r * std::cos (a) };
    }

    void text (juce::Graphics& g, juce::Point<float> at, const juce::String& t, float px, bool bold, float alpha) const
    {
        g.setColour (PvLook::silk.withMultipliedAlpha (alpha));
        PvLook::silkText (g, t, at, px * s, bold, 140.0f * s);
    }

    // Rótulos: el principal en inglés y debajo el original en ruso, más pequeño y atenuado
    void legends (juce::Graphics& g, float y, float alpha) const
    {
        legendY = y;
        text (g, { centre.x, y }, en, 13.0f, true, alpha);
        text (g, { centre.x, y + 13.5f * s }, ru, 9.5f, false, alpha * 0.7f);
    }

    // Cuerpo de perilla negro con faldón estriado, tapa y punto blanco en el ángulo dado
    void drawKnobBody (juce::Graphics& g, float r, float angleDeg, bool pointer, float alpha) const
    {
        const auto c = centre;
        const auto rr = r * s;
        if (! inert && (hovered || WheelGate::armed (*this))) // hover / rueda armada: halo claro alrededor del faldón
        {
            g.setColour (PvLook::silk.withAlpha (WheelGate::armed (*this) ? 0.28f : 0.14f));
            g.fillEllipse (juce::Rectangle<float> (2.0f * rr + 6.0f * s, 2.0f * rr + 6.0f * s).withCentre (c));
        }
        g.setColour (juce::Colour (0xff050705).withMultipliedAlpha (alpha));
        g.fillEllipse (juce::Rectangle<float> (2.0f * rr, 2.0f * rr).withCentre (c));
        g.setColour (juce::Colour (0xff2c322c).withMultipliedAlpha (alpha));
        g.drawEllipse (juce::Rectangle<float> (2.0f * rr, 2.0f * rr).withCentre (c), 1.0f);
        g.setColour (juce::Colour (0xff262b26).withMultipliedAlpha (alpha));
        const auto ribs = r > 20.0f ? 30 : 24;
        for (int i = 0; i < ribs; ++i)
        {
            const auto a = (float) i * 360.0f / (float) ribs + angleDeg;
            g.drawLine (juce::Line<float> (polar (c, rr - 1.0f * s, a), polar (c, rr - 4.5f * s, a)), 1.0f);
        }
        const auto capR = rr - 5.0f * s;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a403a).withMultipliedAlpha (alpha), c.x - capR * 0.4f, c.y - capR * 0.5f,
                                                 juce::Colour (0xff0e110e).withMultipliedAlpha (alpha), c.x + capR, c.y + capR, true));
        g.fillEllipse (juce::Rectangle<float> (2.0f * capR, 2.0f * capR).withCentre (c));
        // Punto blanco que señala la posición (perillas y conmutadores; en los conmutadores, algo mayor y más al borde)
        const auto dot = pointer ? 3.6f : 5.0f;
        g.setColour (juce::Colour (0xfff0f0e8).withMultipliedAlpha (alpha));
        g.fillEllipse (juce::Rectangle<float> (dot * s, dot * s).withCentre (polar (c, rr - (pointer ? 7.0f : 8.5f) * s, angleDeg)));
    }

    void paintPot (juce::Graphics& g, float op) const
    {
        // Escala impresa: 7 trazos de -135 a +135 grados con sus cifras; МИН. / МАКС. al final de las diagonales
        static const char* labels[3][7] = { { "0", "1", "2", "3", "4", "5", "6" },
                                            { "", "1", "2", "3", "4", "5", "" },
                                            { "-", "2", "1", "0", "1", "2", "+" } };
        const auto row = scale == Scale::zeroToSix ? 0 : scale == Scale::minMax ? 1 : 2;
        g.setColour (PvLook::silk.withMultipliedAlpha (op));
        for (int i = 0; i < 7; ++i)
        {
            const auto a = -135.0f + 45.0f * (float) i;
            g.drawLine (juce::Line<float> (polar (centre, (potR + 4.0f) * s, a), polar (centre, (potR + 9.0f) * s, a)), 1.0f);
            if (*labels[row][i] != 0)
                text (g, polar (centre, (potR + 16.5f) * s, a).translated (0.0f, 0.5f * s), labels[row][i], 10.0f, false, op);
        }
        if (scale == Scale::minMax)
        {
            g.setColour (PvLook::silk.withMultipliedAlpha (op));
            const auto l = polar (centre, (potR + 9.0f) * s, -135.0f), r = polar (centre, (potR + 9.0f) * s, 135.0f);
            g.drawLine (juce::Line<float> (l, l.translated (-6.0f * s, 9.0f * s)), 1.0f);
            g.drawLine (juce::Line<float> (r, r.translated (6.0f * s, 9.0f * s)), 1.0f);
            text (g, l.translated (-8.0f * s, 15.0f * s), juce::CharPointer_UTF8 ("\xd0\x9c\xd0\x98\xd0\x9d."), 7.5f, false, op * 0.85f);
            text (g, r.translated (8.0f * s, 15.0f * s), juce::CharPointer_UTF8 ("\xd0\x9c\xd0\x90\xd0\x9a\xd0\xa1."), 7.5f, false, op * 0.85f);
        }
        const auto v = param != nullptr ? knobFromParam (param->getValue()) : 0.0f;
        drawKnobBody (g, potR, -135.0f + 270.0f * v, true, op);
        legends (g, centre.y + (potR + (scale == Scale::minMax ? 34.0f : 26.0f)) * s, op);
    }

    void paintRotary (juce::Graphics& g) const
    {
        const auto sel = param != nullptr ? juce::jlimit (0, (int) positions.size() - 1, PvLook::index (*param)) : 0;
        for (int i = 0; i < (int) positions.size(); ++i)
        {
            const auto& p = positions[(size_t) i];
            const auto alpha = i == sel ? 1.0f : 0.8f;
            g.setColour (PvLook::silk.withMultipliedAlpha (alpha));
            g.drawLine (juce::Line<float> (polar (centre, (rotaryR + 3.0f) * s, p.angle), polar (centre, (rotaryR + 7.0f) * s, p.angle)), 1.0f);
            const auto at = polar (centre, (rotaryR + 15.0f) * s, p.angle);
            if (p.glyph != PvLook::Glyph::none)
                PvLook::drawGlyph (g, p.glyph, juce::Rectangle<float> (16.0f * s, 10.0f * s).withCentre (at), juce::jmax (1.0f, 1.2f * s));
            else
                text (g, at.translated (0.0f, 0.5f * s), p.text, 11.5f, true, alpha);
        }
        drawKnobBody (g, rotaryR, positions.empty() ? 0.0f : positions[(size_t) sel].angle, false, 1.0f);
        legends (g, centre.y + (rotaryR + 27.0f) * s, 1.0f);
    }

    void paintKey (juce::Graphics& g, float op) const
    {
        const auto down = param != nullptr && PvLook::index (*param) == pressedIndex;
        const auto w = capW * s, h = capH * s, sink = down ? 3.0f * s : 0.0f;
        const auto well = juce::Rectangle<float> (w + 4.0f * s, h + 4.0f * s).withCentre (centre);
        // Rótulos de las dos posiciones: el activo, entero; el otro, atenuado (arriba = tapa suelta, abajo = hundida)
        if (topText.isNotEmpty())
            text (g, { centre.x, well.getY() - 6.0f * s }, topText, 10.5f, true, op * (down ? 0.45f : 1.0f));
        if (bottomText.isNotEmpty())
            text (g, { centre.x, well.getBottom() + 8.0f * s }, bottomText, 10.5f, true, op * (down ? 1.0f : 0.45f));
        g.setColour (juce::Colour (0xff0a0d0a).withMultipliedAlpha (op));
        g.fillRoundedRectangle (well, 2.0f * s);
        auto capArea = juce::Rectangle<float> (w, h).withCentre (centre).withTrimmedTop (sink);
        g.setColour ((down ? PvLook::capDown : PvLook::cap).withMultipliedAlpha (op).brighter (hovered && ! inert ? 0.08f : 0.0f));
        g.fillRoundedRectangle (capArea, 2.0f * s);
        g.setColour (juce::Colour (0xff7c745e).withMultipliedAlpha (op));
        g.drawRoundedRectangle (capArea, 2.0f * s, 1.0f);
        g.setColour (juce::Colours::white.withAlpha ((down ? 0.08f : 0.35f) * op));
        g.fillRoundedRectangle (capArea.reduced (2.0f * s).withHeight (5.0f * s), 1.0f);
        if (en.isNotEmpty())
            legends (g, well.getBottom() + (bottomText.isNotEmpty() ? 22.0f : 13.0f) * s, op);
    }

    // Pedal ПЕДАЛЬ de lado: base de 273 x 52 mm (manual p. 6; aquí 124 x 24 px de diseño) y plataforma con bisagra en el
    // talón. Suelta (0) la puntera sube 14° (estimación: el ángulo no está documentado); pisada a fondo (1) queda plana
    void paintPedal (juce::Graphics& g) const
    {
        const auto v = param != nullptr ? param->getValue() : 0.0f;
        const auto c = centre;
        const auto len = 124.0f * s;
        const auto heel = c.translated (-0.5f * len + 6.0f * s, 6.0f * s);
        // Halo de hover / rueda armada, como las perillas
        const auto body = juce::Rectangle<float> (len, 46.0f * s).withCentre (c.translated (0.0f, -4.0f * s));
        if (hovered || WheelGate::armed (*this))
        {
            g.setColour (PvLook::silk.withAlpha (WheelGate::armed (*this) ? 0.16f : 0.08f));
            g.fillRoundedRectangle (body.expanded (6.0f * s), 6.0f * s);
        }
        // Base: caja de chapa con el frente algo más claro
        const auto base = juce::Rectangle<float> (len, 14.0f * s).withPosition (c.x - 0.5f * len, heel.y);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3f3a), base.getX(), base.getY(), juce::Colour (0xff181b18), base.getX(), base.getBottom(), false));
        g.fillRoundedRectangle (base, 2.0f * s);
        g.setColour (PvLook::divider.withAlpha (0.5f));
        g.drawRoundedRectangle (base, 2.0f * s, 1.0f);
        // Plataforma: goma negra con estrías, girada alrededor del talón
        const auto angle = juce::degreesToRadians (-14.0f * (1.0f - v));
        juce::Path plate;
        plate.addRoundedRectangle (heel.x, heel.y - 9.0f * s, len - 10.0f * s, 9.0f * s, 2.0f * s);
        const auto rot = juce::AffineTransform::rotation (angle, heel.x, heel.y);
        g.setColour (juce::Colour (0xff0b0d0b));
        g.fillPath (plate, rot);
        g.setColour (juce::Colour (0xff2e332e));
        for (int i = 1; i < 12; ++i)
        {
            const auto x = heel.x + (len - 10.0f * s) * (float) i / 12.0f;
            g.drawLine (juce::Line<float> (juce::Point<float> (x, heel.y - 8.0f * s).transformedBy (rot),
                                           juce::Point<float> (x, heel.y - 2.0f * s).transformedBy (rot)), 1.0f);
        }
        // Bisagra
        g.setColour (PvLook::divider);
        g.fillEllipse (juce::Rectangle<float> (5.0f * s, 5.0f * s).withCentre (heel));
        legends (g, base.getBottom() + 16.0f * s, 1.0f);
    }

    void showChoiceMenu (juce::Point<int> at)
    {
        auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param);
        if (choice == nullptr)
            return;
        juce::PopupMenu m;
        const auto now = PvLook::index (*param);
        for (int i = 0; i < choice->choices.size(); ++i)
        {
            juce::PopupMenu::Item item (choice->choices[i]);
            item.setID (i + 1).setTicked (i == now);
            if (i < (int) positions.size() && positions[(size_t) i].glyph != PvLook::Glyph::none)
            {
                auto d = std::make_unique<juce::DrawablePath>();
                d->setPath (PvLook::glyphPath (positions[(size_t) i].glyph));
                d->setFill (juce::Colours::transparentBlack);
                d->setStrokeFill (juce::Colours::white.withAlpha (0.85f));
                d->setStrokeType (juce::PathStrokeType (1.3f));
                item.setImage (std::move (d));
            }
            m.addItem (std::move (item));
        }
        m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (juce::Rectangle<int> (at.x, at.y, 1, 1)),
                         [safe = juce::Component::SafePointer<PvControl> (this)] (int result)
                         {
                             if (safe != nullptr && result > 0 && safe->param != nullptr)
                                 PvLook::setIndex (*safe->param, result - 1);
                         });
    }

    // Burbuja "Nombre: valor" sobre la perilla mientras se mueve (la de Knob, en la ventana de nivel superior)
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
        bubble.text = en + ":  " + param->getCurrentValueAsText();
        const auto w = juce::roundToInt (juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)), bubble.text)) + 24;
        const auto area = top->getLocalArea (this, juce::Rectangle<float> (2.0f * potR * s, 2.0f * potR * s).withCentre (centre).toNearestInt());
        bubble.setBounds (juce::Rectangle<int> (w, 28).withCentre ({ area.getCentreX(), area.getY() - 22 }).constrainedWithin (top->getLocalBounds()));
        bubble.setVisible (true);
        bubble.toFront (false);
        bubble.repaint();
    }

    std::unique_ptr<ParamMenu> menu;
    Knob::Bubble bubble;
    bool hovered = false, gesture = false, dragged = false, shownArmed = false, dotShown = false;
    mutable float legendY = 0.0f; // altura del rótulo inglés, para el punto de preset
    float dragStartValue = 0.0f, shownValue = -1.0f, shownKnob = -1.0f; // dragStartValue: posición de la perilla (0..1)
    int dragStartIndex = 0;
};

class PolivoksPanel : public juce::Component, public RackSurface, private juce::Timer
{
public:
    explicit PolivoksPanel (KoniSynthProcessor& p) : koni (p)
    {
        using K = PvControl::Kind;
        using S = PvControl::Scale;
        using G = PvLook::Glyph;
        const auto u = [] (const char* t) { return juce::String (juce::CharPointer_UTF8 (t)); };
        const std::vector<PvControl::Position> band { { -120.0f, "32'" }, { -60.0f, "16'" }, { 0.0f, "8'" }, { 60.0f, "4'" }, { 110.0f, "2'" } };
        const std::vector<PvControl::Position> wave { { -120.0f, {}, G::triangle }, { -55.0f, {}, G::saw }, { 0.0f, {}, G::square },
                                                      { 55.0f, {}, G::pulse }, { 120.0f, {}, G::narrowPulse } };
        const std::vector<PvControl::Position> lfo { { -120.0f, {}, G::triangle }, { -45.0f, {}, G::square }, { 45.0f, {}, G::noise },
                                                     { 120.0f, {}, G::steps } };

        // Centros medidos en la foto de 1565 x 882 px (PANEL.md sección 1, "Control positions"), en px de esa foto
        const auto pot = [&] (const char* id, float x, float y, S sc, const char* e, const char* r, const juce::String& tip = {})
        {
            auto& c = add (std::make_unique<PvControl> (koni, id, K::pot, e, u (r), tip), x, y);
            c.scale = sc;
            return &c;
        };
        const auto rotary = [&] (const char* id, float x, float y, const std::vector<PvControl::Position>& pos, const char* e, const char* r)
        {
            add (std::make_unique<PvControl> (koni, id, K::rotary, e, u (r), juce::String()), x, y).positions = pos;
        };
        const auto key = [&] (const char* id, float x, float y, int pressed, const juce::String& top, const juce::String& bottom,
                              const char* e, const char* r, const juce::String& tip = {})
        {
            auto& c = add (std::make_unique<PvControl> (koni, id, K::key, e, u (r), tip), x, y);
            c.pressedIndex = pressed;
            c.topText = top;
            c.bottomText = bottom;
        };

        // Rango Original (pvRangeMode 0): DETUNE recorre -4,98..+3,86 st con el 0 a las 12 (escala SBI del aparato), ENV
        // AMOUNT 0..+10000 Hz, y SPEED, GLIDE y los tiempos de las envolventes los recorridos del esquema (PolivoksRange, lineal
        // en la escala 0..1 del parámetro entre sus extremos); Extended: el parámetro entero. Los valores fuera del rango se
        // conservan y el motor los limita
        const auto extended = [this] { return koni.apvts.getRawParameterValue ("pvRangeMode")->load() > 0.5f; };
        const auto norm = [this] (const char* id, float v) { return koni.apvts.getParameter (id)->convertTo0to1 (v); };
        const auto originalTravel = [extended, norm] (const char* id, float lo, float hi)
        {
            return [extended, norm, id, lo, hi]
            {
                const auto a = norm (id, lo), b = norm (id, hi);
                return extended() ? std::array<float, 3> { 0.0f, 0.5f, 1.0f } : std::array<float, 3> { a, 0.5f * (a + b), b };
            };
        };
        namespace R = PolivoksRange;

        // МОДУЛЯТОР
        auto* speed = pot ("pvLfoRate", 150, 112, S::minMax, "SPEED", "\xd0\xa7\xd0\x90\xd0\xa1\xd0\xa2\xd0\x9e\xd0\xa2\xd0\x90");
        speed->travel = originalTravel ("pvLfoRate", R::lfoRateMin, R::lfoRateMax);
        rotary ("pvLfoWave", 272, 108, lfo, "MODE", "\xd0\xa0\xd0\x95\xd0\x96\xd0\x98\xd0\x9c");
        // Bloque maestro (sin título)
        pot ("", 160, 228, S::zeroToSix, "PHONES", "\xd0\xa2\xd0\x9b\xd0\xa4.",
             u ("PHONES (\xd0\xa2\xd0\x9b\xd0\xa4.): headphone level of the original. Not used in software: set the level in your "
                "audio device or host."));
        pot ("pvTune", 292, 228, S::bipolar, "TUNE", "\xd0\x9d\xd0\x90\xd0\xa1\xd0\xa2\xd0\xa0\xd0\x9e\xd0\x99\xd0\x9a\xd0\x90");
        pot ("pvGlide", 160, 350, S::minMax, "GLIDE", "\xd0\x93\xd0\x9b\xd0\x98\xd0\xa1\xd0\xa1\xd0\x90\xd0\x9d\xd0\x94\xd0\x9e")->travel =
            originalTravel ("pvGlide", 0.0f, R::glideMax);
        key ("pvVoice", 292, 345, 1, "1 VOICE", "2 VOICES", "VOICE", "1-\xd0\x93\xd0\x9e\xd0\x9b. / 2-\xd0\x93\xd0\x9e\xd0\x9b.");
        voiceKey = controls.back().first.get();
        pot ("outputGain", 160, 450, S::zeroToSix, "VOLUME", "\xd0\x93\xd0\xa0\xd0\x9e\xd0\x9c\xd0\x9a\xd0\x9e\xd0\xa1\xd0\xa2\xd0\xac",
             u ("VOLUME (\xd0\x93\xd0\xa0\xd0\x9e\xd0\x9c\xd0\x9a\xd0\x9e\xd0\xa1\xd0\xa2\xd0\xac): ") + paramTooltip (koni.apvts, "outputGain"));
        key ("", 292, 444, 1, {}, {}, "OUTPUT", "\xd0\x92\xd0\xab\xd0\xa5\xd0\x9e\xd0\x94",
             u ("OUTPUT (\xd0\x92\xd0\xab\xd0\xa5\xd0\x9e\xd0\x94): output mute of the original. Not used in software: mute the "
                "track in your host, or use PANIC."));
        // ГЕНЕРАТОР I y II
        rotary ("pvRange1", 410, 206, band, "BAND", "\xd0\x94\xd0\x98\xd0\x90\xd0\x9f\xd0\x90\xd0\x97\xd0\x9e\xd0\x9d");
        rotary ("pvWave1", 545, 206, wave, "WAVEFORM", "\xd0\xa4\xd0\x9e\xd0\xa0\xd0\x9c\xd0\x90");
        pot ("pvLfoVco1", 410, 312, S::zeroToSix, "LFO MOD", "\xd0\x9c\xd0\x9e\xd0\x94\xd0\xa3\xd0\x9b\xd0\xaf\xd0\xa6\xd0\x98\xd0\xaf");
        pot ("pvFm", 545, 312, S::zeroToSix, "FM FROM II", "\xd0\x93\xd0\x95\xd0\x9d\xd0\x95\xd0\xa0\xd0\x90\xd0\xa2\xd0\x9e\xd0\xa0 II");
        rotary ("pvRange2", 668, 206, band, "BAND", "\xd0\x94\xd0\x98\xd0\x90\xd0\x9f\xd0\x90\xd0\x97\xd0\x9e\xd0\x9d");
        rotary ("pvWave2", 800, 206, wave, "WAVEFORM", "\xd0\xa4\xd0\x9e\xd0\xa0\xd0\x9c\xd0\x90");
        pot ("pvLfoVco2", 668, 312, S::zeroToSix, "LFO MOD", "\xd0\x9c\xd0\x9e\xd0\x94\xd0\xa3\xd0\x9b\xd0\xaf\xd0\xa6\xd0\x98\xd0\xaf");
        pot ("pvDetune", 800, 312, S::bipolar, "DETUNE", "\xd0\xa0\xd0\x90\xd0\xa1\xd0\xa1\xd0\xa2\xd0\xa0\xd0\x9e\xd0\x99\xd0\x9a\xd0\x90")->travel =
            [extended, norm]
            {
                return extended() ? std::array<float, 3> { 0.0f, 0.5f, 1.0f }
                                  : std::array<float, 3> { norm ("pvDetune", PolivoksRange::detuneMin), norm ("pvDetune", 0.0f),
                                                           norm ("pvDetune", PolivoksRange::detuneMax) };
            };
        // МИКШЕР
        pot ("pvMix1", 415, 450, S::zeroToSix, "GEN I", "\xd0\x93\xd0\x95\xd0\x9d\xd0\x95\xd0\xa0\xd0\x90\xd0\xa2\xd0\x9e\xd0\xa0 I");
        pot ("pvMix2", 545, 450, S::zeroToSix, "GEN II", "\xd0\x93\xd0\x95\xd0\x9d\xd0\x95\xd0\xa0\xd0\x90\xd0\xa2\xd0\x9e\xd0\xa0 II");
        pot ("pvNoise", 670, 450, S::zeroToSix, "NOISE", "\xd0\xa8\xd0\xa3\xd0\x9c");
        pot ("pvExt", 800, 450, S::zeroToSix, "AUX IN", "\xd0\x92\xd0\x9d\xd0\x95\xd0\xa8.");
        // ФИЛЬТР
        pot ("pvFAttack", 920, 105, S::minMax, "ATTACK", "\xd0\x90\xd0\xa2\xd0\x90\xd0\x9a\xd0\x90")->travel =
            originalTravel ("pvFAttack", R::attackMin, R::timeMax);
        key ("pvFLoop", 1132, 100, 1, juce::CharPointer_UTF8 ("\xce\x9b"), juce::CharPointer_UTF8 ("\xce\x9b\xce\x9b"), "", "");
        pot ("pvFDecay", 915, 225, S::minMax, "DECAY", "\xd0\x97\xd0\x90\xd0\xa2\xd0\xa3\xd0\xa5\xd0\x90\xd0\x9d\xd0\x98\xd0\x95")->travel =
            originalTravel ("pvFDecay", R::filterDecayMin, R::filterDecayMax);
        pot ("pvFSustain", 1020, 225, S::zeroToSix, "SUSTAIN", "\xd0\x9f\xd0\xac\xd0\x95\xd0\x94\xd0\x95\xd0\xa1\xd0\xa2\xd0\x90\xd0\x9b");
        pot ("pvFRelease", 1135, 225, S::minMax, "RELEASE", "\xd0\x9f\xd0\x9e\xd0\xa1\xd0\x9b\xd0\x95\xd0\x97\xd0\x92\xd0\xa3\xd0\xa7.")->travel =
            originalTravel ("pvFRelease", R::releaseMin, R::timeMax);
        pot ("pvCutoff", 915, 342, S::minMax, "CUTOFF", "\xd0\xa7\xd0\x90\xd0\xa1\xd0\xa2\xd0\x9e\xd0\xa2\xd0\x90 \xd0\xa1\xd0\xa0\xd0\x95\xd0\x97\xd0\x90");
        pot ("pvReso", 1020, 342, S::minMax, "RES", "\xd0\xa0\xd0\x95\xd0\x97\xd0\x9e\xd0\x9d\xd0\x90\xd0\x9d\xd0\xa1");
        // ПФ / ФНЧ: suelta = ПФ (manual p. 13); pvFilterMode 0 = LP, así que la tapa está hundida en el índice 0
        key ("pvFilterMode", 1132, 335, 0, "BPF", "LPF", "", "");
        pot ("pvLfoVcf", 915, 450, S::zeroToSix, "LFO MOD", "\xd0\x9c\xd0\x9e\xd0\x94\xd0\xa3\xd0\x9b\xd0\xaf\xd0\xa6\xd0\x98\xd0\xaf");
        pot ("pvEnvAmount", 1020, 450, S::zeroToSix, "ENV AMOUNT", "\xd0\x9e\xd0\x93\xd0\x98\xd0\x91\xd0\x90\xd0\xae\xd0\xa9\xd0\x90\xd0\xaf")->travel =
            [extended, norm]
            {
                const auto zero = norm ("pvEnvAmount", 0.0f);
                return extended() ? std::array<float, 3> { 0.0f, 0.5f, 1.0f } : std::array<float, 3> { zero, 0.5f * (zero + 1.0f), 1.0f };
            };
        // УСИЛИТЕЛЬ
        pot ("pvAAttack", 1240, 105, S::minMax, "ATTACK", "\xd0\x90\xd0\xa2\xd0\x90\xd0\x9a\xd0\x90")->travel =
            originalTravel ("pvAAttack", R::attackMin, R::timeMax);
        pot ("pvADecay", 1345, 105, S::minMax, "DECAY", "\xd0\x97\xd0\x90\xd0\xa2\xd0\xa3\xd0\xa5\xd0\x90\xd0\x9d\xd0\x98\xd0\x95")->travel =
            originalTravel ("pvADecay", R::ampDecayMin, R::timeMax);
        pot ("pvASustain", 1240, 225, S::zeroToSix, "SUSTAIN", "\xd0\x9f\xd0\xac\xd0\x95\xd0\x94\xd0\x95\xd0\xa1\xd0\xa2\xd0\x90\xd0\x9b");
        pot ("pvARelease", 1345, 225, S::minMax, "RELEASE", "\xd0\x9f\xd0\x9e\xd0\xa1\xd0\x9b\xd0\x95\xd0\x97\xd0\x92\xd0\xa3\xd0\xa7.")->travel =
            originalTravel ("pvARelease", R::releaseMin, R::timeMax);
        key ("pvALoop", 1330, 335, 1, juce::CharPointer_UTF8 ("\xce\x9b"), juce::CharPointer_UTF8 ("\xce\x9b\xce\x9b"), "", "");
        pot ("pvLfoVca", 1225, 450, S::zeroToSix, "LFO MOD", "\xd0\x9c\xd0\x9e\xd0\x94\xd0\xa3\xd0\x9b\xd0\xaf\xd0\xa6\xd0\x98\xd0\xaf");
        key ("pvKeyOn", 1330, 440, 1, {}, {}, "KEY ON", "\xd0\x92\xd0\x9a\xd0\x9b.");
        // Columna de СЕТЬ, ensanchada (x 1388-stripRight): arriba, en fila, la tecla RANGE (pvRangeMode: suelta = Original,
        // hundida = Extended) y DRIFT (la deriva de los generadores, hasta la especificación de fábrica). Ninguno de los dos
        // es un mando del aparato: sin rótulo ruso
        key ("pvRangeMode", 1436, 100, 1, "ORIGINAL", "EXTENDED", "RANGE", "",
             "RANGE: " + paramTooltip (koni.apvts, "pvRangeMode") + " Not a control of the original panel.");
        pot ("pvDrift", 1540, 105, S::zeroToSix, "DRIFT", "",
             "DRIFT: " + paramTooltip (koni.apvts, "pvDrift") + " Not a control of the original panel.");
        // Segunda fila, la polifonía opcional (1.2.1): tecla POLY bajo RANGE (suelta = como el aparato, hundida = Poly) y el
        // conmutador VOICES (2..8) bajo DRIFT, atenuado sin Poly. Tampoco son mandos del aparato: sin rótulo ruso
        key ("pvPoly", 1436, 215, 1, "OFF", "POLY", "POLY", "",
             "POLY: " + paramTooltip (koni.apvts, "pvPoly") + " Not a control of the original panel.");
        rotary ("pvVoices", 1540, 220, { { -120.0f, "2" }, { -80.0f, "3" }, { -40.0f, "4" }, { 0.0f, "5" }, { 40.0f, "6" }, { 80.0f, "7" },
                                         { 120.0f, "8" } }, "VOICES", "");
        voicesCtl = controls.back().first.get();
        voicesCtl->setTooltip ("VOICES: " + paramTooltip (koni.apvts, "pvVoices") + " Not a control of the original panel.");
        // Debajo de las dos filas, ПЕДАЛЬ: accesorio que se enchufa detrás (manual p. 13), como mando para asignarle la rueda (por defecto) o
        // cualquier controlador
        add (std::make_unique<PvControl> (koni, "pvPedal", K::pedal, "PEDAL", u ("\xd0\x9f\xd0\x95\xd0\x94\xd0\x90\xd0\x9b\xd0\xac"), juce::String()),
             1494, 350);

        // Logo ПОЛИВОКС y emblema de Formanta: SVG trazado sobre la foto (tools/make_polivoks_logo.py)
        logo = juce::Drawable::createFromImageData (BinaryData::logo_svg, BinaryData::logo_svgSize);

        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        const auto panelArea = juce::Rectangle<float>::leftTopRightBottom (photo (105, 24).x, photo (105, 24).y, photo (stripRight, 512).x, photo (stripRight, 512).y);
        const auto panelFill = juce::ColourGradient (PvLook::panel, 0.0f, panelArea.getY(), PvLook::panelDark, 0.0f, panelArea.getBottom(), false);
        // Repintado solo del LED del modulador (30 veces por segundo mientras el LFO se mueve): bajo él solo hay el degradado
        // del panel (ni títulos, ni líneas, ni logo; su potenciómetro es un hijo y se pinta solo). Antes se dibujaba el panel
        // entero, recortado, en cada cambio del LED
        if (lfoLedArea().contains (g.getClipBounds()))
        {
            g.setGradientFill (panelFill);
            g.fillRect (panelArea);
            paintLfoLed (g);
            return;
        }
        // Caja: mejillas de plástico estriado a los lados, panel con marco y divisores metálicos (PANEL.md sección 1)
        g.setColour (PvLook::cheek);
        g.fillRoundedRectangle (juce::Rectangle<float>::leftTopRightBottom (d (0, 0).x, d (0, 0).y, d (instrumentW, designH).x, d (instrumentW, designH).y),
                                5.0f * s);
        g.setColour (juce::Colour (0xff2a2a2a));
        for (int i = 0; i < 22; ++i)
        {
            const auto y = d (0.0f, 6.0f + 23.0f * (float) i).y;
            g.drawLine (juce::Line<float> (d (2.0f, 0.0f).x, y, d (11.0f, 0.0f).x, y), 3.0f * s);
            g.drawLine (juce::Line<float> (d (instrumentW - 11.0f, 0.0f).x, y, d (instrumentW - 2.0f, 0.0f).x, y), 3.0f * s);
        }
        g.setGradientFill (panelFill);
        g.fillRect (panelArea);
        g.setColour (PvLook::divider);
        g.drawRect (panelArea, 3.0f * s);
        const auto vline = [&] (float x, float y1, float y2) { g.drawLine (juce::Line<float> (photo (x, y1), photo (x, y2)), 3.0f * s); };
        const auto hline = [&] (float x1, float x2, float y) { g.drawLine (juce::Line<float> (photo (x1, y), photo (x2, y)), 3.0f * s); };
        vline (355, 24, 512); vline (862, 24, 512); vline (1182, 24, 512); vline (1388, 24, 512); vline (609, 112, 375);
        hline (105, 355, 182); hline (355, 862, 112); hline (355, 862, 375);

        // Logo ПОЛИВОКС con el emblema de Formanta en su caja: SVG trazado sobre la foto (Resources/polivoks/logo.svg), centrado
        // con su proporción y un margen del 9 % del alto de la caja
        const auto logoArea = juce::Rectangle<float>::leftTopRightBottom (photo (358, 27).x, photo (358, 27).y, photo (859, 109).x, photo (859, 109).y);
        g.setColour (PvLook::logoBox);
        g.fillRect (logoArea);
        if (logo != nullptr)
            logo->drawWithin (g, logoArea.reduced (logoArea.getHeight() * 0.09f), juce::RectanglePlacement::centred, 1.0f);

        // Títulos de bloque: inglés y, debajo, el original con la letra de la serigrafía
        const auto title = [&] (float x, float y, const char* en, const char* ru)
        {
            const auto at = photo (x, y);
            g.setColour (PvLook::silk);
            g.setFont (PvLook::font (14.0f * s, true).withKerningFactor (0.12f));
            g.drawText (en, juce::Rectangle<float> (220.0f * s, 16.0f * s).withCentre (at), juce::Justification::centred, false);
            g.setColour (PvLook::silk.withAlpha (0.7f));
            PvLook::silkText (g, juce::String (juce::CharPointer_UTF8 (ru)), at.translated (0.0f, 13.0f * s), 9.5f * s, false, 220.0f * s);
        };
        title (230, 40, "MODULATOR", "\xd0\x9c\xd0\x9e\xd0\x94\xd0\xa3\xd0\x9b\xd0\xaf\xd0\xa2\xd0\x9e\xd0\xa0");
        title (482, 130, "GENERATOR I", "\xd0\x93\xd0\x95\xd0\x9d\xd0\x95\xd0\xa0\xd0\x90\xd0\xa2\xd0\x9e\xd0\xa0 I");
        title (735, 130, "GENERATOR II", "\xd0\x93\xd0\x95\xd0\x9d\xd0\x95\xd0\xa0\xd0\x90\xd0\xa2\xd0\x9e\xd0\xa0 II");
        title (608, 390, "MIXER", "\xd0\x9c\xd0\x98\xd0\x9a\xd0\xa8\xd0\x95\xd0\xa0");
        title (1022, 40, "FILTER", "\xd0\xa4\xd0\x98\xd0\x9b\xd0\xac\xd0\xa2\xd0\xa0");
        title (1285, 40, "AMPLIFIER", "\xd0\xa3\xd0\xa1\xd0\x98\xd0\x9b\xd0\x98\xd0\xa2\xd0\x95\xd0\x9b\xd0\xac");
        // Rótulo de las dos teclas РЕЖИМ ГЕНЕРАТОРА ОГИБАЮЩЕЙ (Λ suelta = una vez, ΛΛ hundida = repetición): en el aparato, sin
        // abreviar y en tres líneas (foto de Commons, bloque ФИЛЬТР)
        const auto modeLabel = [&] (float x, float y)
        {
            const auto at = photo (x, y);
            g.setColour (PvLook::silk);
            g.setFont (PvLook::font (11.5f * s, true));
            g.drawText ("ENV MODE", juce::Rectangle<float> (130.0f * s, 14.0f * s).withCentre (at), juce::Justification::centred, false);
            g.setColour (PvLook::silk.withAlpha (0.7f));
            const char* lines[] = { "\xd0\xa0\xd0\x95\xd0\x96\xd0\x98\xd0\x9c",                                              // РЕЖИМ
                                    "\xd0\x93\xd0\x95\xd0\x9d\xd0\x95\xd0\xa0\xd0\x90\xd0\xa2\xd0\x9e\xd0\xa0\xd0\x90",      // ГЕНЕРАТОРА
                                    "\xd0\x9e\xd0\x93\xd0\x98\xd0\x91\xd0\x90\xd0\xae\xd0\xa9\xd0\x95\xd0\x99" };            // ОГИБАЮЩЕЙ
            for (int i = 0; i < 3; ++i)
                PvLook::silkText (g, juce::String (juce::CharPointer_UTF8 (lines[i])), at.translated (0.0f, (11.5f + 9.5f * (float) i) * s), 9.0f * s,
                                  false, 130.0f * s);
        };
        modeLabel (1040, 96);
        modeLabel (1250, 331);

        paintResponse (g);

        paintLfoLed (g);
        paintPriceSticker (g);

        // СЕТЬ: piloto encendido (el motor está en marcha) y botón rojo, solo dibujado; abajo a la derecha de la columna
        {
            const auto c = photo (1550, 405);
            g.setColour (PvLook::led.withAlpha (0.35f));
            g.fillEllipse (juce::Rectangle<float> (14.0f * s, 14.0f * s).withCentre (c));
            g.setColour (PvLook::led);
            g.fillEllipse (juce::Rectangle<float> (8.0f * s, 8.0f * s).withCentre (c));
            g.setColour (PvLook::power.withAlpha (0.6f));
            g.fillRoundedRectangle (juce::Rectangle<float> (24.0f * s, 30.0f * s).withCentre (photo (1550, 455)), 2.0f * s);
            g.setColour (PvLook::silk.withAlpha (0.35f));
            g.setFont (PvLook::font (10.0f * s, true));
            g.drawText ("POWER", juce::Rectangle<float> (60.0f * s, 12.0f * s).withCentre (photo (1550, 495)), juce::Justification::centred, false);
        }
    }

    void resized() override
    {
        // El panel ocupa todo el módulo: las posiciones se escalan por separado a lo ancho (sx) y a lo alto (sy); el tamaño
        // de perillas y letras, con la menor de las dos (s), para que no se deformen
        sx = (float) getWidth() / designW;
        sy = (float) getHeight() / designH;
        s = juce::jmin (sx, sy);
        origin = {};
        box = getLocalBounds();
        for (auto& [c, at] : controls)
        {
            const auto pot = c->kind == PvControl::Kind::pot, rot = c->kind == PvControl::Kind::rotary, ped = c->kind == PvControl::Kind::pedal;
            const auto w = (ped ? 150.0f : rot ? 132.0f : pot ? 116.0f : 92.0f) * s;
            const auto above = (ped ? 60.0f : rot ? 56.0f : pot ? 44.0f : 40.0f) * s;
            const auto below = (ped ? 70.0f : rot ? 80.0f : pot ? 88.0f : 70.0f) * s;
            const auto centre = photo (at.x, at.y);
            c->s = s;
            c->setBounds (juce::Rectangle<float> (centre.x - w * 0.5f, centre.y - above, w, above + below).toNearestInt());
            c->centre = centre - c->getPosition().toFloat();
        }
        responseArea = juce::Rectangle<float>::leftTopRightBottom (photo (1078, 418).x, photo (1078, 418).y, photo (1172, 495).x, photo (1172, 495).y);
    }

    // Diseño: panel de la foto escalada (x 105-1456 px de la foto -> 1400 px) con la columna de СЕТЬ ensanchada hasta
    // stripRight (1600 px de la foto) para RANGE, DRIFT, POLY, VOICES y ПЕДАЛЬ, más mejillas de 14 px: 28 + 1495 · 1400/1351 =
    // 1577,2 x 512 px
    static constexpr float stripRight = 1600.0f;
    static constexpr float instrumentW = 28.0f + (stripRight - 105.0f) * 1400.0f / 1351.0f, designW = instrumentW, designH = 512.0f;

private:
    // Punto de diseño (0..1456, 0..520) a coordenadas del componente
    juce::Point<float> d (float x, float y) const { return origin + juce::Point<float> (x * sx, y * sy); }
    // Punto de la foto de 1565 x 882 px (PANEL.md) a coordenadas del componente: panel x 105-1456, y 24-512
    juce::Point<float> photo (float x, float y) const
    {
        static constexpr float k = 1400.0f / 1351.0f;
        return d (14.0f + (x - 105.0f) * k, 3.0f + (y - 24.0f) * k);
    }
    juce::Point<float> lfoLedCentre() const { return photo (150, 112).translated (0.0f, -40.0f * s); }
    juce::Rectangle<int> lfoLedArea() const { return juce::Rectangle<float> (16.0f * s, 16.0f * s).withCentre (lfoLedCentre()).toNearestInt(); }

    // LED del modulador sobre la cifra 3 de ЧАСТОТА (PANEL.md: en la foto de 2009 y en el dibujo de la traducción). A
    // -27 px tocaba la cifra desde que potR pasó a 17: ahora va por encima de la escala. Es un monitor (sigue al LFO):
    // verde (MonitorLed, Skin.h) por la norma de la interfaz, aunque en el aparato es rojo; el rojo queda para СЕТЬ
    void paintLfoLed (juce::Graphics& g) const
    {
        const auto c = lfoLedCentre();
        const auto glow = juce::jlimit (0.0f, 1.0f, 0.5f + 0.5f * lfoShown);
        g.setColour (MonitorLed::on.withAlpha (0.35f * glow));
        g.fillEllipse (juce::Rectangle<float> (12.0f * s, 12.0f * s).withCentre (c));
        g.setColour (MonitorLed::off.interpolatedWith (MonitorLed::on, glow));
        g.fillEllipse (juce::Rectangle<float> (6.4f * s, 6.4f * s).withCentre (c));
    }

    PvControl& add (std::unique_ptr<PvControl> c, float x, float y)
    {
        auto& ref = *c;
        addAndMakeVisible (ref);
        controls.emplace_back (std::move (c), juce::Point<float> (x, y));
        return ref;
    }

    // Pegatina de precio de tienda, un poco torcida, con el sello morado de control de calidad (ОТК) encima. Los datos son
    // los de la placa trasera de la unidad de las fotos de 2009 (User/Polivoks/Panel/matrixsynth_2009_russian_5.jpg:
    // "АРТИКУЛ Н-111Р", "ЦЕНА 920 Р."). Decoración: en la franja de СЕТЬ, entre DRIFT y el piloto
    void paintPriceSticker (juce::Graphics& g) const
    {
        const auto u = [] (const char* t) { return juce::String (juce::CharPointer_UTF8 (t)); };
        // Abajo a la izquierda de la columna, a 1,45 veces el tamaño que tenía en la franja estrecha (58 x 44 px)
        const auto c = photo (1448, 440);
        const juce::Graphics::ScopedSaveState state (g);
        g.addTransform (juce::AffineTransform::rotation (juce::degreesToRadians (-7.0f), c.x, c.y));
        g.addTransform (juce::AffineTransform::scale (1.45f, 1.45f, c.x, c.y));
        const auto paper = juce::Rectangle<float> (58.0f * s, 44.0f * s).withCentre (c);
        g.setColour (juce::Colours::black.withAlpha (0.35f)); // sombra
        g.fillRect (paper.translated (1.5f * s, 2.0f * s));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffeadfb4), paper.getX(), paper.getY(),
                                                 juce::Colour (0xffd3c48f), paper.getRight(), paper.getBottom(), false));
        g.fillRect (paper);
        g.setColour (juce::Colour (0xff8a7a4a));
        g.drawRect (paper, 0.8f);
        const auto ink = juce::Colour (0xff2a2a2a);
        g.setColour (ink);
        g.setFont (PvLook::font (6.5f * s));
        g.drawText (u ("\xd0\x90\xd0\xa0\xd0\xa2. \xd0\x9d-111\xd0\xa0"), paper.withHeight (12.0f * s).translated (0.0f, 2.0f * s), juce::Justification::centred, false);
        g.setFont (PvLook::font (7.5f * s, true));
        g.drawText (u ("\xd0\xa6\xd0\x95\xd0\x9d\xd0\x90"), paper.withTrimmedTop (12.0f * s).withHeight (10.0f * s), juce::Justification::centred, false);
        g.setFont (PvLook::font (12.0f * s, true));
        g.drawText (u ("920 \xd1\x80."), paper.withTrimmedTop (21.0f * s).withHeight (18.0f * s), juce::Justification::centred, false);
        // Sello ОТК: aro con el número del inspector, en tinta morada a medio secar
        const auto st = c.translated (16.0f * s, 14.0f * s);
        const auto r = 11.0f * s;
        const auto stamp = juce::Colour (0xff5a3c9a).withAlpha (0.62f);
        g.setColour (stamp);
        g.drawEllipse (juce::Rectangle<float> (2.0f * r, 2.0f * r).withCentre (st), 1.4f * s);
        g.drawEllipse (juce::Rectangle<float> (2.0f * r - 5.0f * s, 2.0f * r - 5.0f * s).withCentre (st), 0.7f * s);
        g.setFont (PvLook::font (7.5f * s, true));
        g.drawText (u ("\xd0\x9e\xd0\xa2\xd0\x9a"), juce::Rectangle<float> (2.0f * r, 9.0f * s).withCentre (st.translated (0.0f, -2.5f * s)), juce::Justification::centred, false);
        g.setFont (PvLook::font (6.5f * s, true));
        g.drawText ("3", juce::Rectangle<float> (2.0f * r, 8.0f * s).withCentre (st.translated (0.0f, 4.5f * s)), juce::Justification::centred, false);
    }

    // Diagrama serigrafiado ФНЧ / ПФ con la respuesta actual: SVF de 2 polos (Engines/Polivoks.h: k = 2 - 2,05 · resonancia),
    // eje de frecuencia logarítmico de 50 Hz a 20 kHz; el modo elegido en trazo claro, el otro punteado
    void paintResponse (juce::Graphics& g) const
    {
        const auto& a = responseArea;
        g.setColour (PvLook::silk);
        g.drawLine (juce::Line<float> (a.getBottomLeft(), a.getTopLeft()), 1.0f);
        g.drawLine (juce::Line<float> (a.getBottomLeft(), a.getBottomRight()), 1.0f);
        const auto cutoff = juce::jlimit (20.0f, 18000.0f, koni.apvts.getRawParameterValue ("pvCutoff")->load());
        const auto k = juce::jmax (0.08f, 2.0f - 2.05f * koni.apvts.getRawParameterValue ("pvReso")->load());
        const auto bp = koni.apvts.getRawParameterValue ("pvFilterMode")->load() > 0.5f;
        const auto curve = [&] (bool band)
        {
            juce::Path p;
            for (int i = 0; i <= 80; ++i)
            {
                const auto f = 50.0f * std::pow (400.0f, (float) i / 80.0f); // 50 Hz .. 20 kHz
                const auto w = f / cutoff;
                const auto den = std::sqrt ((1.0f - w * w) * (1.0f - w * w) + (k * w) * (k * w));
                const auto mag = band ? k * w / den : 1.0f / den;
                const auto y = a.getBottom() - 3.0f * s - juce::jmin (1.8f, mag) * a.getHeight() * 0.5f;
                const auto x = a.getX() + a.getWidth() * (float) i / 80.0f;
                if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            return p;
        };
        const auto other = curve (! bp);
        juce::Path dashed;
        const float dash[] = { 2.0f * s, 2.0f * s };
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, other, dash, 2);
        g.setColour (PvLook::silk.withAlpha (0.3f));
        g.fillPath (dashed);
        g.setColour (PvLook::trace);
        g.strokePath (curve (bp), juce::PathStrokeType (1.6f * s));
        // Rótulos ФНЧ (arriba a la izquierda) y ПФ (a la derecha), con la letra de la serigrafía
        const auto lp = juce::String (juce::CharPointer_UTF8 ("\xd0\xa4\xd0\x9d\xd0\xa7")), bpText = juce::String (juce::CharPointer_UTF8 ("\xd0\x9f\xd0\xa4"));
        const auto cap = PvLook::capFor (8.0f * s);
        g.setColour (bp ? PvLook::silk.withAlpha (0.4f) : PvLook::trace);
        PvType::draw (g, lp, { a.getX() + 6.0f * s + 0.5f * PvType::width (lp, cap), a.getY() + 4.5f * s }, cap);
        g.setColour (bp ? PvLook::trace : PvLook::silk.withAlpha (0.4f));
        PvType::draw (g, bpText, { a.getRight() - 0.5f * PvType::width (bpText, cap), a.getY() + a.getHeight() * 0.45f + 4.5f * s }, cap);
    }

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        for (auto& c : controls)
            c.first->refresh();
        // Mandos sin efecto (35 %, como updateInert): VOICES sin Poly; la tecla VOICE (Mono / Duo) con Poly
        const auto poly = koni.apvts.getRawParameterValue ("pvPoly")->load() > 0.5f;
        voicesCtl->setAlpha (poly ? 1.0f : 0.35f);
        voiceKey->setAlpha (poly ? 0.35f : 1.0f);
        // LED del modulador (sigue al LFO) y diagrama (corte, resonancia y modo)
        // Brillo en 8 niveles y como mucho 10 cambios por segundo: cada cambio del LED repinta la zona del mando SPEED y cuesta
        // a Direct2D ~0,8 % de un núcleo por cambio y segundo (medido: 30 cambios/s = 20-25 %). Con el LFO a más de 5 Hz el LED
        // ya no se seguía a 30 Hz; a 10 Hz se ve el pulso de los LFO lentos, que es para lo que sirve
        const auto lfo = koni.getPolivoksLfo();
        const auto level = std::round (juce::jlimit (0.0f, 1.0f, 0.5f + 0.5f * lfo) * 7.0f) / 7.0f;
        if (++ledTicks >= 3 && std::abs (level - (0.5f + 0.5f * lfoShown)) > 0.01f)
        {
            ledTicks = 0;
            lfoShown = 2.0f * level - 1.0f;
            repaint (lfoLedArea());
        }
        const auto key = koni.apvts.getRawParameterValue ("pvCutoff")->load() * 7.0f + koni.apvts.getRawParameterValue ("pvReso")->load()
                       + koni.apvts.getRawParameterValue ("pvFilterMode")->load() * 3.0f;
        if (key != responseShown)
        {
            responseShown = key;
            repaint (responseArea.expanded (4.0f * s).toNearestInt());
        }
    }

    KoniSynthProcessor& koni;
    std::vector<std::pair<std::unique_ptr<PvControl>, juce::Point<float>>> controls;
    PvControl* voiceKey = nullptr;  // VOICE (Mono / Duo): sin efecto con Poly
    PvControl* voicesCtl = nullptr; // VOICES: sin efecto sin Poly
    float s = 1.0f, sx = 1.0f, sy = 1.0f, lfoShown = 0.0f, responseShown = -1.0f;
    int ledTicks = 0;
    juce::Point<float> origin;
    juce::Rectangle<int> box;
    juce::Rectangle<float> responseArea;
    std::unique_ptr<juce::Drawable> logo;
};
