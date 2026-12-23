// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (JUCE, Params, Widgets, Displays y
// AlgorithmDiagram ya incluidos). No es una cabecera independiente.
#pragma once

// Panel del motor FM 6-Op con la disposición del DX7 de 1983 (User/DX7/PANEL.md: medidas, rótulos y colores de 4 unidades,
// el firmware v1.8 y los manuales). Del aparato se conservan el orden, los grupos, los rótulos y los colores; el tipo de
// control es el más usable en pantalla: cada una de las 32 teclas es una celda que se edita en el sitio (arrastre, rueda,
// doble clic para teclear, menú contextual con Reset / Set value / MIDI Learn) en lugar de "pulsar y mover DATA ENTRY".
// Los diagramas serigrafiados (algoritmos, EG, level scaling) se dibujan con la voz actual.
// Colores del aparato (PANEL.md sección 7, valores propuestos: estimación dentro del rango medido); no siguen el skin
namespace Dx7Look
{
    inline const juce::Colour teal { 0xff3fc2b4 }, salmon { 0xffe08078 }, lilac { 0xff9a9ec8 }, tan { 0xffc09a78 },
                              panel { 0xff3a302a }, strip { 0xff3a2c25 }, print { 0xffe6e2d2 }, editPrint { 0xffa9a4d0 },
                              funcPrint { 0xffc08a58 }, playBar { 0xffdde0d4 }, cornerInk { 0xff123c35 };

    // +1 px sobre el cuerpo pedido en todo el panel (serigrafía, rótulos de las teclas, celdas): con el bloque hasta el borde
    // derecho de lo visible hay ancho para ello
    inline juce::FontOptions font (float px, bool bold = false) { return juce::FontOptions (px + 1.0f, bold ? juce::Font::bold : juce::Font::plain); }

    // Pasos de un parámetro discreto e índice actual (entero, elección o interruptor)
    inline int steps (const juce::RangedAudioParameter& p) { return juce::jmax (2, p.getNumSteps()); }
    inline int index (const juce::RangedAudioParameter& p) { return juce::roundToInt (p.getValue() * (float) (steps (p) - 1)); }
    inline void setIndex (juce::RangedAudioParameter& p, int i)
    {
        p.setValueNotifyingHost ((float) juce::jlimit (0, steps (p) - 1, i) / (float) (steps (p) - 1));
    }
    inline int value (const juce::RangedAudioParameter& p) { return juce::roundToInt (p.convertFrom0to1 (p.getValue())); }
}

// Tecla de membrana sin parámetro (STORE, OPERATOR SELECT, EDIT, FUNCTION, NO / YES...): color del aparato, su carácter de
// esquina y, si 'lit', un borde claro (la capa elegida). inert: sin función en software (35 %, como updateInert)
struct Dx7Key : juce::Button
{
    Dx7Key (juce::Colour c, const juce::String& text, const juce::String& tip) : juce::Button (text), colour (c)
    {
        setTooltip (tip);
    }

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setOpacity (1.0f);
        auto c = colour;
        if (down) c = c.darker (0.25f);
        else if (over && ! inert) c = c.brighter (0.12f);
        if (inert) c = c.withMultipliedAlpha (0.35f);
        g.setColour (c);
        g.fillRect (r);
        g.setColour (lit ? Dx7Look::print : juce::Colours::black.withAlpha (0.45f));
        g.drawRect (r, lit ? 2.0f : 1.0f);
        g.setColour (Dx7Look::cornerInk.withMultipliedAlpha (inert ? 0.4f : 1.0f));
        g.setFont (Dx7Look::font (juce::jlimit (8.0f, 12.0f, r.getHeight() * 0.42f), true));
        g.drawFittedText (getButtonText(), r.reduced (3.0f, 1.0f).toNearestInt(), juce::Justification::centred, 1, 0.6f);
    }

    juce::Colour colour;
    bool lit = false, inert = false;
};

// Una de las 32 teclas como celda de valor. Cada campo es un parámetro (el ID puede depender del operador elegido); varios
// campos se reparten el ancho (EG RATE = R1-R4). Arrastre vertical = un paso cada pxPerStep; rueda (con WheelGate) = un
// paso; clic en interruptor = cambia; clic en elección = lista; doble clic = teclear el valor. Celdas de acción (1-6 en
// EDIT, VOICE INIT, LOAD) llaman a onClick; las que no tienen función en software van atenuadas e inertes
struct Dx7Cell : juce::Component, public juce::SettableTooltipClient
{
    Dx7Cell (KoniSynthProcessor& p, int keyNumber, juce::String corner) : koni (p), number (keyNumber), cornerChar (std::move (corner))
    {
        WheelGate::enable (*this);
    }

    // Campos de parámetro: el primero da el menú contextual y el tooltip
    void setFields (std::vector<std::function<juce::String()>> ids, const juce::String& dx7Name)
    {
        fields = std::move (ids);
        if (fields.empty())
            return;
        menu = std::make_unique<ParamMenu> (koni.apvts, fields[0](), *this);
        menu->paramSource = [this] { return param (juce::jlimit (0, (int) fields.size() - 1, hoverField)); };
        setTooltip (dx7Name + ": " + paramTooltip (koni.apvts, fields[0]()));
    }

    juce::RangedAudioParameter* param (int f) const
    {
        return f >= 0 && f < (int) fields.size() ? koni.apvts.getParameter (fields[(size_t) f]()) : nullptr;
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        const auto dim = inert || (dimmed && dimmed());
        auto c = Dx7Look::teal;
        if (hovered && ! dim) c = c.brighter (0.12f);
        if (dim) c = c.withMultipliedAlpha (0.35f);
        g.setColour (c);
        g.fillRect (r);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawRect (r, 1.0f);

        // Número grande arriba a la izquierda y carácter de esquina (o el operador, si depende de él) abajo a la derecha
        const auto small = juce::jlimit (7.0f, 11.0f, r.getHeight() * 0.22f);
        g.setColour (Dx7Look::cornerInk.withMultipliedAlpha (dim ? 0.45f : 1.0f));
        g.setFont (Dx7Look::font (small, true));
        g.drawText (juce::String (number), r.reduced (3.0f, 1.0f).withHeight (small + 2.0f).toNearestInt(), juce::Justification::topLeft);
        g.setFont (Dx7Look::font (small * 0.9f));
        g.drawText (cornerText(), r.reduced (3.0f, 1.0f).removeFromBottom (small + 1.0f).toNearestInt(), juce::Justification::bottomRight);

        // Valores: uno por campo, monoespaciados y centrados
        const auto values = texts();
        if (values.isEmpty())
            return;
        auto area = r.reduced (2.0f, small * 0.9f);
        const auto w = area.getWidth() / (float) values.size();
        const auto maxLen = (float) juce::jmax (2, [&] { int m = 0; for (auto& v : values) m = juce::jmax (m, v.length()); return m; }());
        const auto px = juce::jlimit (8.0f, 17.0f, juce::jmin (area.getHeight() * 0.62f, w / ((maxLen + 0.8f) * 0.62f)));
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), px, juce::Font::bold));
        for (int i = 0; i < values.size(); ++i)
        {
            const auto cell = juce::Rectangle<float> (area.getX() + w * (float) i, area.getY(), w, area.getHeight());
            if (values.size() > 1 && i == hoverField && hovered)
            {
                g.setColour (juce::Colours::white.withAlpha (0.18f));
                g.fillRect (cell.reduced (1.0f, 2.0f));
            }
            if (i > 0) // filete entre campos (R1 | R2 | R3 | R4)
            {
                g.setColour (juce::Colour (0xff0b2622).withAlpha (0.35f));
                g.drawVerticalLine (juce::roundToInt (cell.getX()), cell.getY() + 4.0f, cell.getBottom() - 4.0f);
            }
            g.setColour (juce::Colour (0xff0b2622).withMultipliedAlpha (dim ? 0.45f : 1.0f));
            g.drawFittedText (values[i], cell.toNearestInt(), juce::Justification::centred, 1, 0.7f);
        }
        // Algún valor distinto del preset cargado: punto del acento arriba a la derecha, parpadeando (como Knob)
        if (dotShown)
        {
            const auto dot = juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ r.getRight() - 7.0f, r.getY() + 7.0f });
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.fillEllipse (dot.expanded (1.0f));
            g.setColour (Skin::accent());
            g.fillEllipse (dot);
        }
    }

    // ¿Algún campo con un valor distinto del preset cargado? (tolerancia de isDirty, en escala 0..1)
    bool differsFromPreset() const
    {
        for (int f = 0; f < (int) fields.size(); ++f)
            if (auto* p = param (f))
                if (const auto ref = koni.presetManager.presetValue (p->getParameterID()); ref.has_value() && std::abs (p->getValue() - *ref) > 1.0e-4f)
                    return true;
        return false;
    }

    // Repinta solo si cambió lo que se ve (el panel lo llama a 15 Hz)
    void refresh()
    {
        dotShown = ! text && differsFromPreset() && Knob::blinkOn();
        const auto now = texts().joinIntoString ("|") + cornerText() + (dimmed && dimmed() ? "d" : "") + (dotShown ? "*" : "");
        if (now != shown)
        {
            shown = now;
            repaint();
        }
    }

    void mouseEnter (const juce::MouseEvent& e) override { hovered = true; mouseMove (e); if (onHover) onHover (this); }
    void mouseExit (const juce::MouseEvent&) override { hovered = false; repaint(); }
    void mouseMove (const juce::MouseEvent& e) override
    {
        const auto f = fieldAt (e.x);
        if (f != hoverField) { hoverField = f; repaint(); }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu() || inert)
            return; // el menú contextual lo abre ParamMenu
        hoverField = fieldAt (e.x);
        if (onClick)
        {
            onClick();
            refresh();
            return;
        }
        auto* p = param (hoverField);
        if (p == nullptr)
            return;
        if (onTouch) onTouch (p);
        if (dynamic_cast<juce::AudioParameterBool*> (p) != nullptr)
        {
            p->beginChangeGesture();
            Dx7Look::setIndex (*p, 1 - Dx7Look::index (*p));
            p->endChangeGesture();
            return;
        }
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (p))
        {
            // Lista con las opciones (como el selector de onda del VL-1: más claro que recorrerlas a pulsaciones)
            juce::PopupMenu m;
            const auto now = Dx7Look::index (*p);
            for (int i = 0; i < choice->choices.size(); ++i)
                m.addItem (i + 1, choiceText (p->getParameterID(), i), true, i == now);
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                             [safe = juce::Component::SafePointer<Dx7Cell> (this), p] (int result)
                             {
                                 if (safe == nullptr || result <= 0) return;
                                 p->beginChangeGesture();
                                 Dx7Look::setIndex (*p, result - 1);
                                 p->endChangeGesture();
                             });
            return;
        }
        drag = p;
        dragStart = Dx7Look::index (*p);
        p->beginChangeGesture();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (drag == nullptr)
            return;
        // Rangos cortos (0-7, -7..+7) más despacio, para acertar el valor; 0-99 recorrido entero en ~300 px
        const auto pxPerStep = Dx7Look::steps (*drag) <= 16 ? 10.0f : 3.0f;
        Dx7Look::setIndex (*drag, dragStart + (int) std::floor ((float) -e.getDistanceFromDragStartY() / pxPerStep));
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (drag != nullptr)
            drag->endChangeGesture();
        drag = nullptr;
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        auto* p = param (fieldAt (e.x));
        if (p != nullptr && menu != nullptr && dynamic_cast<juce::AudioParameterBool*> (p) == nullptr
            && dynamic_cast<juce::AudioParameterChoice*> (p) == nullptr)
            menu->askValue (*p, *this);
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        auto* p = param (fieldAt (e.x));
        if (! WheelGate::armed (*this) || p == nullptr || inert || w.deltaY == 0.0f)
        {
            juce::Component::mouseWheelMove (e, w); // sin armar: la rueda desplaza el rack
            return;
        }
        if (onTouch) onTouch (p);
        p->beginChangeGesture();
        Dx7Look::setIndex (*p, Dx7Look::index (*p) + (w.deltaY > 0.0f ? 1 : -1));
        p->endChangeGesture();
    }

    // Texto corto de una opción o de un valor, en el estilo del LCD del DX7
    juce::String choiceText (const juce::String& id, int i) const
    {
        if (id == "fmLfoWave")
        {
            static const char* waves[6] = { "TRI", "SAW DN", "SAW UP", "SQUARE", "SINE", "S/H" };
            return waves[juce::jlimit (0, 5, i)];
        }
        if (id.endsWith ("Curve"))
        {
            static const char* curves[4] = { "-LIN", "-EXP", "+EXP", "+LIN" };
            return curves[juce::jlimit (0, 3, i)];
        }
        if (id == "fmPortaMode") // la misma variable: en poly Retain / Follow, en mono Fingered / Full Time (Layout.h)
            return koni.apvts.getRawParameterValue ("fmMono")->load() > 0.5f ? (i != 0 ? "FULL" : "FINGER") : (i != 0 ? "FOLLOW" : "RETAIN");
        return {};
    }

    juce::String valueText (const juce::RangedAudioParameter& p) const
    {
        const auto& id = p.getParameterID();
        const auto v = Dx7Look::value (p);
        if (dynamic_cast<const juce::AudioParameterChoice*> (&p) != nullptr) return choiceText (id, Dx7Look::index (p));
        if (id.endsWith ("Fixed")) return v != 0 ? "FIXED" : "RATIO";
        if (id == "fmMono")        return v != 0 ? "MONO" : "POLY";
        if (dynamic_cast<const juce::AudioParameterBool*> (&p) != nullptr) return v != 0 ? "ON" : "OFF";
        if (id.endsWith ("Break"))     return Dx7Display::yamahaNote (v).removeCharacters (" ");
        if (id == "fmTranspose")       return Dx7Display::yamahaNote (60 + v).removeCharacters (" ");
        if (id.endsWith ("Detune"))    return v > 0 ? "+" + juce::String (v) : juce::String (v);
        return juce::String (v);
    }

    juce::StringArray texts() const
    {
        juce::StringArray t;
        if (text)
            t.add (text());
        else
            for (int f = 0; f < (int) fields.size(); ++f)
                if (auto* p = param (f)) t.add (valueText (*p));
        return t;
    }

    juce::String cornerText() const { return opNumber ? "OP" + juce::String (opNumber()) : cornerChar; }

    int fieldAt (int x) const
    {
        const auto n = juce::jmax (1, text ? 1 : (int) fields.size());
        return juce::jlimit (0, n - 1, x * n / juce::jmax (1, getWidth()));
    }

    KoniSynthProcessor& koni;
    int number;
    juce::String cornerChar;
    std::vector<std::function<juce::String()>> fields;
    std::function<juce::String()> text;       // celdas de acción: lo que muestran
    std::function<void()> onClick;            // celdas de acción
    std::function<bool()> dimmed;             // atenuada según el estado (operador apagado)
    std::function<int()> opNumber;            // celdas que dependen del operador: "OPn" en la esquina
    std::function<void (juce::RangedAudioParameter*)> onTouch; // DATA ENTRY sigue al último tocado
    std::function<void (Dx7Cell*)> onHover;   // el LCD muestra el parámetro señalado
    bool inert = false;
    std::unique_ptr<ParamMenu> menu;

private:
    bool hovered = false, dotShown = false;
    int hoverField = 0, dragStart = 0;
    juce::RangedAudioParameter* drag = nullptr;
    juce::String shown;
};

// EG del operador elegido (o la PITCH EG, si se tocó una de sus celdas) sobre la retícula serigrafiada "EG/PITCH EG":
// L4 -> L1 -> L2 -> L3 (KEY ON, sostenido) -> L4 (KEY OFF). Esquema: el ancho de cada tramo crece al bajar la velocidad
// (rate) y con el salto de nivel; no es la ley de tiempos del DX7
struct Dx7EgView : juce::Component, public juce::SettableTooltipClient
{
    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (Dx7Look::print.withAlpha (0.55f));
        g.drawRect (r, 1.0f);
        g.setFont (Dx7Look::font (9.0f, true));
        g.setColour (Dx7Look::print);
        g.drawText (pitch ? "PITCH EG" : "EG  OP" + juce::String (op), r.reduced (4.0f, 2.0f).toNearestInt(), juce::Justification::topLeft);
        auto plot = r.reduced (6.0f, 14.0f).withTrimmedBottom (-4.0f);
        g.setColour (Dx7Look::print.withAlpha (0.18f));
        for (int k = 1; k < 4; ++k)
            g.drawHorizontalLine (juce::roundToInt (plot.getY() + plot.getHeight() * (float) k / 4.0f), plot.getX(), plot.getRight());
        if (pitch) // nivel 50 = sin desviación
        {
            g.setColour (Dx7Look::print.withAlpha (0.4f));
            g.drawHorizontalLine (juce::roundToInt (plot.getCentreY()), plot.getX(), plot.getRight());
        }
        const auto y = [&] (int level) { return plot.getBottom() - plot.getHeight() * (float) level / 99.0f; };
        const auto dur = [&] (int k, int from, int to) { return (0.15f + (float) (99 - rates[(size_t) k]) / 99.0f) * (0.35f + (float) std::abs (to - from) / 99.0f); };
        const auto sustain = 0.6f;
        const float d[4] = { dur (0, levels[3], levels[0]), dur (1, levels[0], levels[1]), dur (2, levels[1], levels[2]), dur (3, levels[2], levels[3]) };
        const auto total = d[0] + d[1] + d[2] + sustain + d[3];
        const auto xs = plot.getWidth() / total;
        juce::Path p;
        auto x = plot.getX();
        p.startNewSubPath (x, y (levels[3]));
        for (int k = 0; k < 3; ++k) { x += d[k] * xs; p.lineTo (x, y (levels[(size_t) k])); }
        const auto keyOff = x + sustain * xs;
        p.lineTo (keyOff, y (levels[2]));
        p.lineTo (keyOff + d[3] * xs, y (levels[3]));
        g.setColour (Dx7Look::teal);
        g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (Dx7Look::print.withAlpha (0.6f));
        g.drawVerticalLine (juce::roundToInt (plot.getX()), plot.getY(), plot.getBottom());
        g.drawVerticalLine (juce::roundToInt (keyOff), plot.getY(), plot.getBottom());
        g.setFont (Dx7Look::font (8.0f));
        g.drawText ("KEY ON", juce::Rectangle<float> (plot.getX() + 2.0f, r.getBottom() - 11.0f, 50.0f, 10.0f).toNearestInt(), juce::Justification::left);
        g.drawText ("KEY OFF", juce::Rectangle<float> (keyOff + 2.0f, r.getBottom() - 11.0f, 50.0f, 10.0f).toNearestInt(), juce::Justification::left);
    }

    bool set (int opNow, bool pitchEg, std::array<int, 4> r, std::array<int, 4> l)
    {
        if (opNow == op && pitchEg == pitch && r == rates && l == levels)
            return false;
        op = opNow; pitch = pitchEg; rates = r; levels = l;
        repaint();
        return true;
    }

    int op = 1;
    bool pitch = false;
    std::array<int, 4> rates { 99, 99, 99, 99 }, levels { 99, 99, 99, 0 };
};

// KEYBOARD LEVEL SCALING del operador elegido sobre su diagrama serigrafiado: curva izquierda y derecha desde el break point
// con su profundidad (-LIN/-EXP bajan, +EXP/+LIN suben; EXP en forma de parábola). Esquema, no la tabla del firmware
struct Dx7KlsView : juce::Component, public juce::SettableTooltipClient
{
    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (Dx7Look::print.withAlpha (0.55f));
        g.drawRect (r, 1.0f);
        g.setColour (Dx7Look::print);
        g.setFont (Dx7Look::font (9.0f, true));
        g.drawText ("KEYBOARD LEVEL SCALING", r.reduced (4.0f, 2.0f).toNearestInt(), juce::Justification::centredTop);
        auto plot = r.reduced (8.0f, 14.0f);
        const auto cx = plot.getCentreX(), cy = plot.getCentreY();
        g.setColour (Dx7Look::print.withAlpha (0.3f));
        g.drawHorizontalLine (juce::roundToInt (cy), plot.getX(), plot.getRight());
        g.drawVerticalLine (juce::roundToInt (cx), plot.getY(), plot.getBottom());
        const auto curvePath = [&] (int curve, int depth, float side)
        {
            juce::Path p;
            const auto sign = curve >= 2 ? -1.0f : 1.0f; // + sube (y hacia arriba es negativa)
            const auto expo = curve == 1 || curve == 2;
            for (int i = 0; i <= 24; ++i)
            {
                const auto u = (float) i / 24.0f;
                const auto amount = (expo ? u * u : u) * (float) depth / 99.0f;
                const juce::Point<float> pt (cx + side * u * plot.getWidth() * 0.5f, cy + sign * amount * plot.getHeight() * 0.5f);
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            return p;
        };
        g.setColour (Dx7Look::teal);
        g.strokePath (curvePath (lCurve, lDepth, -1.0f), juce::PathStrokeType (2.0f));
        g.strokePath (curvePath (rCurve, rDepth, 1.0f), juce::PathStrokeType (2.0f));
        g.setColour (Dx7Look::print.withAlpha (0.8f));
        g.setFont (Dx7Look::font (8.0f));
        g.drawText ("BREAK POINT " + Dx7Display::yamahaNote (breakPoint).removeCharacters (" "),
                    r.removeFromBottom (12.0f).toNearestInt(), juce::Justification::centred);
    }

    bool set (int bp, int lc, int rc, int ld, int rd)
    {
        if (bp == breakPoint && lc == lCurve && rc == rCurve && ld == lDepth && rd == rDepth)
            return false;
        breakPoint = bp; lCurve = lc; rCurve = rc; lDepth = ld; rDepth = rd;
        repaint();
        return true;
    }

    int breakPoint = 60, lCurve = 0, rCurve = 0, lDepth = 0, rDepth = 0;
};

// Pestaña de operador sobre la rejilla: clic = elegirlo (sustituye a recorrerlos con OPERATOR SELECT); su lámpara = ON / OFF
// (como las teclas 1-6 en EDIT; clic en la lámpara lo cambia)
struct Dx7OpTab : juce::Component, public juce::SettableTooltipClient
{
    Dx7OpTab (KoniSynthProcessor& p, int opNumber) : koni (p), op (opNumber)
    {
        setTooltip ("Operator " + juce::String (op) + ": click to edit it in the cells that depend on the operator (16-28). "
                    "The lamp is its ON / OFF, as keys 1-6 in EDIT: click the lamp to switch it. An operator switched off is "
                    "silent from the next note; loading a voice or preset switches all six on (as on the DX7).");
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (selected ? Dx7Look::lilac : Dx7Look::panel.brighter (0.25f));
        g.fillRect (r);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawRect (r, 1.0f);
        const auto led = lamp().toFloat();
        const auto on = koni.isFmOperatorOn (op);
        g.setColour (on ? juce::Colour (0xffff2a1a) : juce::Colour (0xff3a0d0a));
        g.fillEllipse (led);
        if (on) { g.setColour (juce::Colour (0x55ff2a1a)); g.drawEllipse (led.expanded (1.5f), 1.5f); }
        g.setColour (selected ? juce::Colour (0xff1c1a2a) : Dx7Look::print);
        g.setFont (Dx7Look::font (juce::jlimit (9.0f, 13.0f, r.getHeight() * 0.55f), true));
        g.drawText ("OP" + juce::String (op), r.withTrimmedLeft (led.getRight() - r.getX()).toNearestInt(), juce::Justification::centred);
    }

    juce::Rectangle<int> lamp() const
    {
        const auto d = juce::jlimit (6, 10, getHeight() / 3);
        return { 6, (getHeight() - d) / 2, d, d };
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (lamp().expanded (5).contains (e.getPosition())) { if (onToggle) onToggle (op); }
        else if (onSelect) onSelect (op);
    }

    KoniSynthProcessor& koni;
    int op;
    bool selected = false;
    std::function<void (int)> onSelect, onToggle;
};

class Dx7Panel : public juce::Component, public RackSurface, private juce::Timer
{
public:
    explicit Dx7Panel (KoniSynthProcessor& p)
        : koni (p),
          volume (p.apvts, "outputGain", "VOLUME", Knob::Style::vertical)
    {
        addAndMakeVisible (display);
        addAndMakeVisible (volume);
        addAndMakeVisible (egView);
        addAndMakeVisible (klsView);
        egView.setTooltip ("EG / PITCH EG of the screen print, drawn with the current voice: the envelope of the selected operator "
                           "(or the pitch EG after touching cells 29-30). Schematic widths, not the DX7 time law.");
        klsView.setTooltip ("KEYBOARD LEVEL SCALING of the screen print, drawn with the selected operator: left and right curve and "
                            "depth from the break point (cells 23-25).");

        // Tabla de algoritmos (serigrafía): 1-16 arriba y 17-32 abajo; clic = elegir
        for (int a = 0; a < 32; ++a)
        {
            auto& d = algorithms[(size_t) a];
            d.silkscreen = true;
            d.setGraph (AlgorithmGraph::dx7 (a));
            d.setInterceptsMouseClicks (false, false);
            addAndMakeVisible (d);
        }

        // DATA ENTRY: mueve el último parámetro tocado (para la costumbre del aparato); NO / YES = -1 / +1
        dataEntry.setSliderStyle (juce::Slider::LinearVertical);
        dataEntry.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        dataEntry.setRange (0.0, 1.0);
        dataEntry.setTooltip ("DATA ENTRY: moves the last value you touched, as on the DX7 (every cell can also be dragged directly).");
        dataEntry.onDragStart = [this] { if (last != nullptr) last->beginChangeGesture(); };
        dataEntry.onDragEnd = [this] { if (last != nullptr) last->endChangeGesture(); };
        dataEntry.onValueChange = [this]
        {
            if (last != nullptr && ! syncing)
                Dx7Look::setIndex (*last, juce::roundToInt (dataEntry.getValue() * (Dx7Look::steps (*last) - 1)));
        };
        addAndMakeVisible (dataEntry);
        for (auto* k : { &no, &yes })
        {
            k->onClick = [this, k]
            {
                if (last == nullptr) return;
                last->beginChangeGesture();
                Dx7Look::setIndex (*last, Dx7Look::index (*last) + (k == &yes ? 1 : -1));
                last->endChangeGesture();
            };
            addAndMakeVisible (*k);
        }

        // Teclas de control (PANEL.md sección 3)
        store.onClick = [this] { if (onStore) onStore(); };
        opSelect.onClick = [this] { selectOperator (nextEnabledOperator()); };
        editKey.onClick = [this] { setFunctionMode (false); };
        functionKey.onClick = [this] { setFunctionMode (true); };
        internalKey.onClick = [this] { if (onInternal) onInternal(); };
        cartridgeKey.onClick = [this] { if (onCartridge) onCartridge(); };
        modeEdit.onClick = [this] { setFunctionMode (false); };
        modeFunction.onClick = [this] { setFunctionMode (true); };
        protectInt.inert = protectCrt.inert = true;
        for (auto* k : { &store, &protectInt, &protectCrt, &opSelect, &editKey, &internalKey, &cartridgeKey, &functionKey, &modeEdit, &modeFunction })
            addAndMakeVisible (*k);

        for (int o = 1; o <= 6; ++o)
        {
            auto& t = tabs[(size_t) o - 1];
            t = std::make_unique<Dx7OpTab> (koni, o);
            t->onSelect = [this] (int o) { selectOperator (o); };
            t->onToggle = [this] (int o) { koni.toggleFmOperator (o); };
            addAndMakeVisible (*t);
        }

        buildEditLayer();
        buildFunctionLayer();
        setFunctionMode (false);
        selectOperator (1);
        startTimerHz (15);
    }

    std::function<void()> onStore, onInternal, onCartridge, onLoad;

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        // Panel marrón oscuro; banda superior (serigrafía) separada por dos filetes, como los grabados del aparato
        g.fillAll (Dx7Look::panel);
        g.setColour (Dx7Look::strip);
        g.fillRect (band);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawHorizontalLine (band.getBottom(), 0.0f, (float) getWidth());
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.drawHorizontalLine (band.getBottom() + 1, 0.0f, (float) getWidth());

        // Logo y leyenda (PANEL.md sección 5)
        g.setColour (Dx7Look::print);
        g.setFont (Dx7Look::font (logo.getHeight() * 0.42f, true));
        g.drawText ("YAMAHA", logo.withHeight (logo.getHeight() / 2), juce::Justification::bottomLeft);
        g.setFont (Dx7Look::font (logo.getHeight() * 0.5f, true));
        g.drawText ("DX7", logo.withTrimmedTop (logo.getHeight() / 2).withHeight (logo.getHeight() / 2), juce::Justification::topLeft);
        g.setFont (Dx7Look::font (7.5f));
        g.drawFittedText ("DIGITAL PROGRAMMABLE\nALGORITHM SYNTHESIZER", logo.withTrimmedLeft (logo.getHeight()).withTrimmedTop (logo.getHeight() / 2),
                          juce::Justification::topLeft, 2, 0.8f);
        g.setFont (Dx7Look::font (9.0f, true));
        g.drawText ("ALGORITHM", chartTitle, juce::Justification::left);
        g.setColour (Dx7Look::print.withAlpha (0.45f));
        g.drawRect (chartFrame.toFloat(), 1.0f);

        // Rótulos de las teclas de control y de los mandos de la izquierda
        g.setColour (Dx7Look::print);
        for (const auto& [text, area] : controlLabels)
        {
            g.setFont (Dx7Look::font (8.5f, true));
            g.drawFittedText (text, area, juce::Justification::centredBottom, 2, 0.75f);
        }
        g.setColour (Dx7Look::playBar);
        g.fillRect (playBar);
        g.setColour (Dx7Look::panel);
        g.setFont (Dx7Look::font (7.5f, true));
        g.drawText ("PLAY", playBar, juce::Justification::centred);

        // Rótulos de la rejilla: EDIT encima (violeta pálido) y FUNCTION debajo (marrón claro); la capa elegida a pleno
        // y la otra al 35 %
        for (int row = 0; row < 2; ++row)
        {
            paintGroups (g, editGroups[row], groupRects[row][0], Dx7Look::editPrint.withMultipliedAlpha (functionMode ? 0.35f : 1.0f), true);
            paintGroups (g, functionGroups[row], groupRects[row][1], Dx7Look::funcPrint.withMultipliedAlpha (functionMode ? 1.0f : 0.35f), false);
            for (int c = 0; c < 16; ++c)
            {
                const auto i = row * 16 + c;
                g.setColour (Dx7Look::editPrint.withMultipliedAlpha (functionMode ? 0.35f : 1.0f));
                drawKeyLegend (g, editNames[(size_t) i], nameRects[(size_t) i][0], juce::Justification::centredBottom);
                g.setColour (Dx7Look::funcPrint.withMultipliedAlpha (functionMode ? 1.0f : 0.35f));
                drawKeyLegend (g, functionNames[(size_t) i], nameRects[(size_t) i][1], juce::Justification::centredTop);
            }
        }
    }

    void resized() override
    {
        // Proporciones del aparato (PANEL.md sección 1, x/W): VOLUME + DATA ENTRY + NO/YES hasta 0,21; teclas de control y
        // ventana hasta 0,46; rejilla de 32 desde 0,48. Aquí la rejilla toma lo que sobra (no hay ranura de cartucho)
        auto r = getLocalBounds().reduced (6, 4);
        const auto w = (float) r.getWidth();
        const auto leftW = juce::roundToInt (w * 0.115f), centreW = juce::roundToInt (w * 0.215f);
        // Teclas apaisadas como las del aparato (19,3 x 8,2 mm, PANEL.md sección 1): alto de la celda ~0,62 de su ancho. La
        // rejilla pide ese alto y la banda serigrafiada se queda el resto (hasta el 42 % del panel); si aún sobra, crecen las celdas
        const auto cwEst = (float) (r.getWidth() - leftW - 8 - centreW - 10) / 16.0f;
        const auto keyNeed = juce::jlimit (30, 64, juce::roundToInt (cwEst * 0.62f));
        const auto gridNeed = tabH + gap * 2 + 2 * (2 * groupH + 2 * nameH + keyNeed + 4);
        const auto bandH = juce::jlimit (juce::roundToInt ((float) getHeight() * 0.2f), juce::roundToInt ((float) getHeight() * 0.42f),
                                         getHeight() - 8 - 6 - gridNeed);
        band = getLocalBounds().removeFromTop (bandH);
        auto bandArea = band.reduced (6, 4);
        r.removeFromTop (band.getHeight());
        r.removeFromTop (6);

        auto left = r.removeFromLeft (leftW);
        r.removeFromLeft (8);
        auto centre = r.removeFromLeft (centreW);
        r.removeFromLeft (10);
        auto grid = r;

        // Banda: logo sobre la izquierda, EG y KLS sobre el centro, tabla de algoritmos sobre la rejilla (como en el aparato)
        auto bandLeft = bandArea.removeFromLeft (leftW + 8 + centreW + 10);
        logo = bandLeft.removeFromLeft (leftW).reduced (0, juce::jmax (0, (bandLeft.getHeight() - 44) / 2));
        bandLeft.removeFromLeft (8);
        egView.setBounds (bandLeft.removeFromLeft (bandLeft.getWidth() * 55 / 100).reduced (2, 0));
        klsView.setBounds (bandLeft.withTrimmedRight (10).reduced (2, 0));
        chartFrame = bandArea;
        chartTitle = bandArea.removeFromTop (12).reduced (4, 0);
        const auto aw = (float) bandArea.getWidth() / 16.0f, ah = (float) bandArea.getHeight() / 2.0f;
        for (int a = 0; a < 32; ++a)
            algorithms[(size_t) a].setBounds (juce::Rectangle<float> (bandArea.getX() + aw * (float) (a % 16), bandArea.getY() + ah * (float) (a / 16), aw, ah)
                                                  .reduced (1.0f).toNearestInt());

        // Izquierda: VOLUME y DATA ENTRY uno al lado del otro; NO / YES debajo
        controlLabels.clear();
        auto keys = left.removeFromBottom (26);
        no.setBounds (keys.removeFromLeft (keys.getWidth() / 2).reduced (2, 2));
        yes.setBounds (keys.reduced (2, 2));
        left.removeFromBottom (4);
        auto deArea = left.removeFromRight (left.getWidth() / 2);
        volume.setBounds (left);
        controlLabels.push_back ({ "DATA ENTRY", deArea.removeFromTop (18) });
        dataEntry.setBounds (deArea.reduced (2, 2));

        // Centro: arriba, justo bajo las gráficas EG y KLS, la ventana LED + LCD (alto de una fila de la rejilla); debajo, las
        // 2 filas de 4 teclas de control con sus rótulos. En el aparato la ventana está a la derecha de estas teclas, alineada
        // con la fila inferior (PANEL.md sección 1); aquí se apila para leer de arriba abajo: gráfica, valor, tecla
        const auto rowH = rowHeight (grid.getHeight());
        auto tabsRow = grid.removeFromTop (tabH);
        grid.removeFromTop (gap);
        display.setBounds (centre.removeFromTop (rowH).reduced (0, 4));
        centre.removeFromTop (gap);
        auto controls = centre.withHeight (tabH + gap + rowH);
        const auto keyH = juce::jlimit (20, 34, (controls.getHeight() - 2 * labelH - 18) / 2);
        controls = controls.withSizeKeepingCentre (controls.getWidth(), 2 * (labelH + keyH) + 18);
        const auto kw = controls.getWidth() / 4;
        juce::Rectangle<int> slot[4];
        const auto keyRow = [&] (juce::Rectangle<int> area)
        {
            for (int k = 0; k < 4; ++k)
                slot[k] = area.withX (area.getX() + k * kw).withWidth (kw).reduced (4, 1);
        };
        auto label1 = controls.removeFromTop (labelH);
        keyRow (controls.removeFromTop (keyH));
        store.setBounds (slot[0]);
        protectInt.setBounds (slot[1]);
        protectCrt.setBounds (slot[2]);
        opSelect.setBounds (slot[3]);
        controlLabels.push_back ({ "STORE", label1.withX (slot[0].getX()).withWidth (slot[0].getWidth()) });
        controlLabels.push_back ({ "MEMORY PROTECT\nINTERNAL  CARTRIDGE", label1.withX (slot[1].getX()).withRight (slot[2].getRight()) });
        controlLabels.push_back ({ "OPERATOR\nSELECT", label1.withX (slot[3].getX()).withWidth (slot[3].getWidth()) });
        controls.removeFromTop (4);
        auto label2 = controls.removeFromTop (labelH);
        keyRow (controls.removeFromTop (keyH));
        editKey.setBounds (slot[0]);
        internalKey.setBounds (slot[1]);
        cartridgeKey.setBounds (slot[2]);
        functionKey.setBounds (slot[3]);
        controlLabels.push_back ({ "EDIT\nCOMPARE", label2.withX (slot[0].getX()).withWidth (slot[0].getWidth()) });
        controlLabels.push_back ({ "MEMORY SELECT\nINTERNAL  CARTRIDGE", label2.withX (slot[1].getX()).withRight (slot[2].getRight()) });
        controlLabels.push_back ({ "FUNCTION", label2.withX (slot[3].getX()).withWidth (slot[3].getWidth()) });
        playBar = juce::Rectangle<int> (slot[1].getX(), slot[1].getBottom() + 3, slot[2].getRight() - slot[1].getX(), 9); // barra PLAY

        // Rejilla: pestañas de operador y, a la derecha, EDIT / FUNCTION; después las dos filas de 16
        const auto tabW = juce::jmin (90, tabsRow.getWidth() / 9);
        for (auto& t : tabs)
            t->setBounds (tabsRow.removeFromLeft (tabW).reduced (2, 1));
        modeFunction.setBounds (tabsRow.removeFromRight (90).reduced (2, 1));
        modeEdit.setBounds (tabsRow.removeFromRight (70).reduced (2, 1));
        const auto cw = (float) grid.getWidth() / 16.0f;
        for (int row = 0; row < 2; ++row)
        {
            auto rr = grid.removeFromTop (rowH);
            if (row == 0) grid.removeFromTop (gap);
            const auto groupTop = rr.removeFromTop (groupH);
            const auto names = rr.removeFromTop (nameH);
            const auto groupBottom = rr.removeFromBottom (groupH);
            const auto fnames = rr.removeFromBottom (nameH);
            groupRects[row][0] = groupTop;
            groupRects[row][1] = groupBottom;
            for (int c = 0; c < 16; ++c)
            {
                const auto i = row * 16 + c;
                const auto x0 = grid.getX() + juce::roundToInt (cw * (float) c), x1 = grid.getX() + juce::roundToInt (cw * (float) (c + 1));
                const auto colRect = [&] (juce::Rectangle<int> a) { return a.withX (x0).withRight (x1); };
                nameRects[(size_t) i][0] = colRect (names).reduced (2, 0);
                nameRects[(size_t) i][1] = colRect (fnames).reduced (2, 0);
                const auto cellRect = colRect (rr).reduced (3, 2);
                editCells[(size_t) i]->setBounds (cellRect);
                functionCells[(size_t) i]->setBounds (cellRect);
            }
        }
        cellWidth = cw;
        gridX = grid.getX();
    }

private:
    static constexpr int tabH = 24, gap = 8, groupH = 12, nameH = 22, labelH = 22;
    int rowHeight (int gridH) const { return (gridH - tabH - gap * 2) / 2; }

    // Rótulo de una tecla en 2 líneas como mucho: si una línea no cabe a 8 px, la letra baja de 0,5 en 0,5 hasta 6,5 px. Con
    // saltos de línea, drawFittedText partía por palabras la línea que no cabía en vez de comprimirla (visto en la captura
    // del 2026-12-06): "KEY VELOCITY" (tecla 28) y "RATE SCALING" (26) salían en 3 líneas, la tercera sobre el grupo
    static void drawKeyLegend (juce::Graphics& g, const juce::String& text, juce::Rectangle<int> area, juce::Justification just)
    {
        juce::StringArray lines;
        lines.addLines (text);
        auto px = 8.0f;
        const auto widest = [&] (float size)
        {
            float w = 0.0f;
            for (const auto& l : lines)
                w = juce::jmax (w, juce::GlyphArrangement::getStringWidth (juce::Font (Dx7Look::font (size, true)), l));
            return w;
        };
        while (px > 6.5f && widest (px) > (float) area.getWidth())
            px -= 0.5f;
        g.setFont (Dx7Look::font (px, true));
        g.drawFittedText (text, area, just, 2, 0.7f);
    }

    // Grupo serigrafiado: texto sobre un filete que abarca sus teclas (edit: filete debajo del texto; function: encima)
    struct Group { int first, count; const char* text; };
    void paintGroups (juce::Graphics& g, const std::vector<Group>& groups, juce::Rectangle<int> area, juce::Colour c, bool above) const
    {
        g.setColour (c);
        g.setFont (Dx7Look::font (8.0f, true));
        for (const auto& gr : groups)
        {
            const auto x0 = (float) gridX + cellWidth * (float) gr.first + 3.0f;
            const auto x1 = (float) gridX + cellWidth * (float) (gr.first + gr.count) - 3.0f;
            const auto lineY = above ? (float) area.getBottom() - 1.0f : (float) area.getY() + 1.0f;
            g.drawHorizontalLine (juce::roundToInt (lineY), x0, x1);
            g.drawText (gr.text, juce::Rectangle<float> (x0, (float) area.getY() - (above ? 1.0f : -2.0f), x1 - x0, (float) area.getHeight()).toNearestInt(),
                        above ? juce::Justification::topLeft : juce::Justification::bottomLeft);
        }
    }

    // Caracteres de esquina: 1-9, 0 en la 10 y A-V de la 11 a la 32 (TABLE_ASCII_CHARS, FW:6245)
    static juce::String corner (int i) { return i < 9 ? juce::String (i + 1) : i == 9 ? juce::String ("0") : juce::String::charToString ((juce::juce_wchar) ('A' + i - 10)); }

    std::unique_ptr<Dx7Cell> makeCell (int i)
    {
        auto c = std::make_unique<Dx7Cell> (koni, i + 1, corner (i));
        c->onTouch = [this] (juce::RangedAudioParameter* p) { touch (p); };
        c->onHover = [this] (Dx7Cell* cell)
        {
            if (auto* p = cell->param (0)) { display.showParam (p->getParameterID()); followEg (p->getParameterID()); }
        };
        addChildComponent (*c);
        return c;
    }

    void buildEditLayer()
    {
        const auto fixed = [] (const char* id) { return std::function<juce::String()> ([s = juce::String (id)] { return s; }); };
        const auto perOp = [this] (const char* suffix) { return std::function<juce::String()> ([this, s = juce::String (suffix)] { return "fm" + juce::String (op) + s; }); };
        for (int i = 0; i < 32; ++i)
            editCells[(size_t) i] = makeCell (i);
        // 1-6 OPERATOR ON-OFF: interruptores del estado de operadores (no son parámetros de voz)
        for (int k = 0; k < 6; ++k)
        {
            auto& c = *editCells[(size_t) k];
            const auto opN = k + 1;
            c.text = [this, opN] { return juce::String (koni.isFmOperatorOn (opN) ? "ON" : "OFF"); };
            c.dimmed = [this, opN] { return ! koni.isFmOperatorOn (opN); };
            c.onClick = [this, opN] { koni.toggleFmOperator (opN); };
            c.setTooltip ("OPERATOR ON-OFF " + juce::String (opN) + ": switch operator " + juce::String (opN)
                          + " on or off (from the next note). Not part of the voice: loading a voice or preset switches all six on.");
        }
        const auto set = [this] (int key, std::vector<std::function<juce::String()>> ids, const char* name, bool operatorCell = false)
        {
            auto& c = *editCells[(size_t) key - 1];
            c.setFields (std::move (ids), name);
            if (operatorCell) c.opNumber = [this] { return op; };
        };
        set (7, { fixed ("fmAlgorithm") }, "ALGORITHM");
        set (8, { fixed ("fmFeedback") }, "FEEDBACK");
        set (9, { fixed ("fmLfoWave") }, "LFO WAVE");
        set (10, { fixed ("fmLfoSpeed") }, "LFO SPEED");
        set (11, { fixed ("fmLfoDelay") }, "LFO DELAY");
        set (12, { fixed ("fmLfoPmd") }, "LFO PMD");
        set (13, { fixed ("fmLfoAmd") }, "LFO AMD");
        set (14, { fixed ("fmLfoSync") }, "LFO SYNC");
        set (15, { fixed ("fmLfoPms") }, "MOD SENSITIVITY PITCH");
        set (16, { perOp ("Ams") }, "MOD SENSITIVITY AMPLITUDE", true);
        // 17 MODE/SYNC: en el aparato, 1.ª pulsación = modo del oscilador (del operador), 2.ª = OSC KEY SYNC (de la voz). Aquí
        // los dos a la vista
        set (17, { perOp ("Fixed"), fixed ("fmOscSync") }, "OSCILLATOR MODE / SYNC", true);
        set (18, { perOp ("Coarse") }, "FREQUENCY COARSE", true);
        set (19, { perOp ("Fine") }, "FREQUENCY FINE", true);
        set (20, { perOp ("Detune") }, "DETUNE", true);
        set (21, { perOp ("R1"), perOp ("R2"), perOp ("R3"), perOp ("R4") }, "EG RATE 1-4", true);
        set (22, { perOp ("L1"), perOp ("L2"), perOp ("L3"), perOp ("L4") }, "EG LEVEL 1-4", true);
        set (23, { perOp ("Break") }, "BREAK POINT", true);
        set (24, { perOp ("LCurve"), perOp ("RCurve") }, "CURVE (left, right)", true);
        set (25, { perOp ("LDepth"), perOp ("RDepth") }, "DEPTH (left, right)", true);
        set (26, { perOp ("RateScale") }, "KEYBOARD RATE SCALING", true);
        set (27, { perOp ("Level") }, "OUTPUT LEVEL", true);
        set (28, { perOp ("Vel") }, "KEY VELOCITY SENSITIVITY", true);
        set (29, { fixed ("fmPR1"), fixed ("fmPR2"), fixed ("fmPR3"), fixed ("fmPR4") }, "PITCH EG RATE 1-4");
        set (30, { fixed ("fmPL1"), fixed ("fmPL2"), fixed ("fmPL3"), fixed ("fmPL4") }, "PITCH EG LEVEL 1-4");
        set (31, { fixed ("fmTranspose") }, "KEY TRANSPOSE");
        // 32 VOICE NAME: el nombre de la voz o del preset (se cambia al guardar con STORE)
        auto& name = *editCells[31];
        name.text = [this]
        {
            const auto voice = koni.apvts.state.getProperty ("dx7Voice").toString();
            return (voice.isNotEmpty() ? voice.fromFirstOccurrenceOf ("|", false, false) : koni.apvts.state.getProperty ("presetName").toString())
                       .substring (0, 10).toUpperCase();
        };
        name.inert = false;
        name.setTooltip ("VOICE NAME: the name of the loaded voice or preset (10 characters, as on the DX7). Save under a new name with STORE.");

        editGroups[0] = { { 0, 6, "OPERATOR ON-OFF / EG COPY" }, { 8, 6, "LFO" }, { 14, 2, "MOD SENSITIVITY" } };
        editGroups[1] = { { 0, 4, "OSCILLATOR" }, { 4, 2, "EG" }, { 6, 3, "KEYBOARD LEVEL SCALING" }, { 10, 2, "OPERATOR" }, { 12, 2, "PITCH EG" } };
        editNames = { "1", "2", "3", "4", "5", "6", "ALGORITHM", "FEEDBACK", "WAVE", "SPEED", "DELAY", "PMD", "AMD", "SYNC", "PITCH", "AMPLITUDE",
                      "MODE/\nSYNC", "FREQUENCY\nCOARSE", "FREQUENCY\nFINE", "DETUNE", "RATE", "LEVEL", "BREAK\nPOINT", "CURVE", "DEPTH",
                      "KEYBOARD\nRATE SCALING", "OUTPUT\nLEVEL", "KEY VELOCITY\nSENSITIVITY", "RATE", "LEVEL", "KEY\nTRANSPOSE", "VOICE\nNAME" };
    }

    void buildFunctionLayer()
    {
        for (int i = 0; i < 32; ++i)
            functionCells[(size_t) i] = makeCell (i);
        const auto set = [this] (int key, const char* id, const char* name)
        {
            functionCells[(size_t) key - 1]->setFields ({ std::function<juce::String()> ([s = juce::String (id)] { return s; }) }, name);
        };
        const auto inert = [this] (int key, const char* tip, const char* text = "")
        {
            auto& c = *functionCells[(size_t) key - 1];
            c.inert = true;
            c.text = [t = juce::String (text)] { return t; };
            c.setTooltip (tip);
        };
        inert (1, "MASTER TUNE ADJ: on the DX7 it tunes the whole instrument with DATA ENTRY (+-75 cents). Here: Options > Tuning.");
        set (2, "fmMono", "POLY/MONO");
        set (3, "fmPbRange", "PITCH BEND RANGE");
        set (4, "fmPbStep", "PITCH BEND STEP");
        set (5, "fmPortaMode", "PORTAMENTO MODE");
        set (6, "fmGlissando", "GLISSANDO");
        set (7, "fmPortaTime", "PORTAMENTO TIME");
        inert (8, "Key 8 in FUNCTION (no legend printed): MIDI channel and SysEx on the DX7. Here: Options > MIDI.");
        inert (9, "EDIT RECALL: brings back the edit buffer on the DX7. Here: Undo (every change is an undo step).");
        auto& init = *functionCells[9];
        init.text = [] { return juce::String ("INIT"); };
        init.onClick = [this] { voiceInit(); };
        init.setTooltip ("VOICE INIT: set every voice parameter to the DX7 initial voice (algorithm 1, OP1 alone at level 99). "
                         "One undo step.");
        inert (11, "Key 11 in FUNCTION (no legend printed): formats a RAM cartridge on the DX7. No function here.");
        inert (12, "Key 12: no function in FUNCTION mode.");
        inert (13, "Key 13: no function in FUNCTION mode.");
        inert (14, "BATTERY CHECK: shows the memory battery voltage on the DX7. No battery here.", "3.0V");
        inert (15, "CARTRIDGE SAVE: writes the 32 voices to a RAM cartridge on the DX7. Here: STORE saves the preset.");
        auto& load = *functionCells[15];
        load.text = [] { return juce::String ("LOAD"); };
        load.onClick = [this] { if (onLoad) onLoad(); };
        load.setTooltip ("CARTRIDGE LOAD: load a DX7 voice or 32-voice bank (SysEx .syx file); choose its voices with MEMORY SELECT CARTRIDGE.");
        static const char* sources[4] = { "fmWheel", "fmFoot", "fmBreath", "fmAt" };
        static const char* sourceNames[4] = { "MODULATION WHEEL", "FOOT CONTROL", "BREATH CONTROL", "AFTER TOUCH" };
        static const char* suffixes[4] = { "Range", "Pitch", "Amp", "Eg" };
        static const char* suffixNames[4] = { "RANGE", "PITCH", "AMPLITUDE", "EG BIAS" };
        for (int s = 0; s < 4; ++s)
            for (int k = 0; k < 4; ++k)
            {
                const auto id = juce::String (sources[s]) + suffixes[k];
                functionCells[(size_t) (16 + s * 4 + k)]->setFields ({ std::function<juce::String()> ([id] { return id; }) },
                                                                        juce::String (sourceNames[s]) + " " + suffixNames[k]);
            }
        functionGroups[0] = { { 2, 2, "PITCH BEND" }, { 4, 3, "PORTAMENTO" }, { 14, 2, "CARTRIDGE" } };
        functionGroups[1] = { { 0, 4, "MODULATION WHEEL" }, { 4, 4, "FOOT CONTROL" }, { 8, 4, "BREATH CONTROL" }, { 12, 4, "AFTER TOUCH" } };
        functionNames = { "MASTER\nTUNE ADJ", "POLY/MONO", "RANGE", "STEP", "MODE", "GLISSANDO", "TIME", "", "EDIT\nRECALL", "VOICE\nINIT",
                          "", "", "", "BATTERY\nCHECK", "SAVE", "LOAD" };
        for (int s = 0; s < 4; ++s)
            for (int k = 0; k < 4; ++k)
                functionNames[(size_t) (16 + s * 4 + k)] = suffixNames[k];
    }

    // VOICE INIT: todos los parámetros de voz a su valor por defecto, que en Layout.h es el INIT VOICE del DX7. Un paso de deshacer
    void voiceInit()
    {
        koni.undoHistory.beginGroup();
        for (auto* prm : koni.getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm); rp != nullptr && Dx7Display::isDx7Param (rp->getParameterID()))
            {
                rp->beginChangeGesture();
                rp->setValueNotifyingHost (rp->getDefaultValue());
                rp->endChangeGesture();
            }
        koni.undoHistory.endGroup();
        koni.setFmOperatorStatus (0x3F);
    }

    void touch (juce::RangedAudioParameter* p)
    {
        last = p;
        display.showParam (p->getParameterID());
        followEg (p->getParameterID());
    }

    // El diagrama EG muestra la PITCH EG tras señalar o tocar las celdas 29-30, y la del operador con el resto
    void followEg (const juce::String& id)
    {
        if (id.startsWith ("fmPR") || id.startsWith ("fmPL")) showPitchEg = true;
        else if (id.startsWith ("fm") && id.length() > 3 && id[2] >= '1' && id[2] <= '6') showPitchEg = false;
    }

    void setFunctionMode (bool on)
    {
        functionMode = on;
        for (int i = 0; i < 32; ++i)
        {
            editCells[(size_t) i]->setVisible (! on);
            functionCells[(size_t) i]->setVisible (on);
        }
        editKey.lit = modeEdit.lit = ! on;
        functionKey.lit = modeFunction.lit = on;
        for (auto* k : { &editKey, &functionKey, &modeEdit, &modeFunction }) k->repaint();
        repaint();
    }

    void selectOperator (int o)
    {
        op = juce::jlimit (1, 6, o);
        for (auto& t : tabs) { t->selected = t->op == op; t->repaint(); }
        showPitchEg = false;
        for (auto& c : editCells) c->refresh();
    }

    // OPERATOR SELECT: el siguiente operador encendido (FW:4354, 16451); si no hay ninguno, el siguiente
    int nextEnabledOperator() const
    {
        for (int k = 1; k <= 6; ++k)
            if (const auto o = (op - 1 + k) % 6 + 1; koni.isFmOperatorOn (o)) return o;
        return op % 6 + 1;
    }

    int raw (const juce::String& id) const { return juce::roundToInt (koni.apvts.getRawParameterValue (id)->load()); }

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        for (auto& c : functionMode ? functionCells : editCells) c->refresh();
        for (auto& t : tabs) t->repaint();
        // Tabla de algoritmos: el elegido en verde
        const auto alg = juce::jlimit (1, 32, raw ("fmAlgorithm"));
        if (alg != shownAlgorithm)
        {
            if (shownAlgorithm > 0) { algorithms[(size_t) shownAlgorithm - 1].lit = false; algorithms[(size_t) shownAlgorithm - 1].repaint(); }
            algorithms[(size_t) alg - 1].lit = true;
            algorithms[(size_t) alg - 1].repaint();
            shownAlgorithm = alg;
        }
        const auto pre = "fm" + juce::String (op);
        if (showPitchEg)
            egView.set (op, true, { raw ("fmPR1"), raw ("fmPR2"), raw ("fmPR3"), raw ("fmPR4") }, { raw ("fmPL1"), raw ("fmPL2"), raw ("fmPL3"), raw ("fmPL4") });
        else
            egView.set (op, false, { raw (pre + "R1"), raw (pre + "R2"), raw (pre + "R3"), raw (pre + "R4") },
                        { raw (pre + "L1"), raw (pre + "L2"), raw (pre + "L3"), raw (pre + "L4") });
        klsView.set (raw (pre + "Break"), raw (pre + "LCurve"), raw (pre + "RCurve"), raw (pre + "LDepth"), raw (pre + "RDepth"));
        // DATA ENTRY sigue al último parámetro tocado
        if (last != nullptr && ! dataEntry.isMouseButtonDown())
        {
            const juce::ScopedValueSetter<bool> s (syncing, true);
            dataEntry.setValue ((double) Dx7Look::index (*last) / (double) (Dx7Look::steps (*last) - 1), juce::dontSendNotification);
        }
    }

    // Arrastrar el fondo desplaza el rack (RackSurface), salvo sobre la tabla de algoritmos, que se elige con un clic
    bool inertAt (juce::Point<int> p) const override
    {
        for (const auto& a : algorithms)
            if (a.getBounds().contains (p))
                return false;
        return true;
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        // Clic en la tabla de algoritmos: elegir ese algoritmo
        for (int a = 0; a < 32; ++a)
            if (algorithms[(size_t) a].getBounds().contains (e.getPosition()))
                if (auto* p = koni.apvts.getParameter ("fmAlgorithm"))
                {
                    p->beginChangeGesture();
                    p->setValueNotifyingHost (p->convertTo0to1 ((float) (a + 1)));
                    p->endChangeGesture();
                    touch (p);
                    return;
                }
    }

    KoniSynthProcessor& koni;
    Dx7Display display { koni }; // tras koni (orden de inicialización): LED + LCD del panel
    Knob volume;
    Dx7EgView egView;
    Dx7KlsView klsView;
    std::array<AlgorithmDiagram, 32> algorithms;
    juce::Slider dataEntry;
    Dx7Key no { Dx7Look::teal, "NO  -1", "NO / -1: lowers the last value you touched by one step." },
           yes { Dx7Look::teal, "YES  +1", "YES / +1: raises the last value you touched by one step." },
           store { Dx7Look::salmon, "W", "STORE: save the current sound as a preset (the voice memory of KoniSynth)." },
           protectInt { Dx7Look::teal, "X", "MEMORY PROTECT INTERNAL: protects the DX7 voice memory. No function in software." },
           protectCrt { Dx7Look::teal, "Y", "MEMORY PROTECT CARTRIDGE: protects the RAM cartridge. No function in software." },
           opSelect { Dx7Look::lilac, "Z", "OPERATOR SELECT: next operator that is on (as on the DX7); or click an OP tab above the cells." },
           editKey { Dx7Look::lilac, "EDIT", "EDIT: the cells edit the voice (labels above the keys)." },
           internalKey { Dx7Look::teal, "INT  -", "MEMORY SELECT INTERNAL: open the preset browser (the internal memory of KoniSynth)." },
           cartridgeKey { Dx7Look::teal, "CRT  .", "MEMORY SELECT CARTRIDGE: choose a voice of the loaded .syx bank (or load one)." },
           functionKey { Dx7Look::tan, "FUNCTION", "FUNCTION: the cells edit the controllers, portamento and pitch bend (labels below the keys)." },
           modeEdit { Dx7Look::lilac, "EDIT", "Cells edit the voice (EDIT layer)." },
           modeFunction { Dx7Look::tan, "FUNCTION", "Cells edit the FUNCTION layer: controllers, portamento, pitch bend." };
    std::array<std::unique_ptr<Dx7OpTab>, 6> tabs;
    std::array<std::unique_ptr<Dx7Cell>, 32> editCells, functionCells;
    std::vector<Group> editGroups[2], functionGroups[2];
    std::array<juce::String, 32> editNames, functionNames;
    std::array<std::array<juce::Rectangle<int>, 2>, 32> nameRects;
    juce::Rectangle<int> groupRects[2][2];
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> controlLabels;
    juce::Rectangle<int> band, logo, chartFrame, chartTitle, playBar;
    float cellWidth = 0.0f;
    int gridX = 0;
    juce::RangedAudioParameter* last = nullptr;
    bool syncing = false, functionMode = false, showPitchEg = false;
    int op = 1, shownAlgorithm = -1;
};
