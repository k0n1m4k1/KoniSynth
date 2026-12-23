// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, tras UI/Mt32Panel.h y antes de UI/Editor.h, dentro de la misma unidad de compilación;
// usa las declaraciones previas (JUCE, Params, ChipPanel: ChipLook, RackSurface, WheelGate, ParamMenu, VlLook, PvLook,
// Widgets: SortableComboBox). No es una cabecera independiente.
#pragma once

//==============================================================================
// Panel del motor OPL con aspecto de placa de tarjeta de sonido (maqueta aprobada: User/OPL/Panel/mockup-rack-v3.html, de
// gen_mockup_v3.py sobre la disposición de gen_mockup_v2.py; de ahí salen todas las coordenadas). Diseño de 1600 x 470 px.
// Una sola disposición para los 5 modelos, como el 8-Bit: cada mando en el mismo sitio en todos; el modelo solo cambia el
// chip de la placa de nombre, el color del PCB (y la carcasa en los cartuchos) y qué se atenúa, con el motivo escrito encima.
// Columnas: tarjeta (MODEL, OPERATORS...) y añadidos del driver | OP1-OP4 | algoritmo y ritmo | instrumento de ROM (OPLL /
// VRC7), LFO, paneo y AdLib Gold. Piezas: trimmers azules (perillas), filas de puentes con caperuza amarilla (elecciones),
// interruptores DIP rojos (on / off), pulsadores con LED SMD (bits de operador, GOLD) y ventanas de fósforo (menús, ondas,
// envolvente, algoritmo). Recuadro discontinuo ámbar: no está en el original. Los diálogos Operators... (OplPanel) y
// AdLib Gold se conservan. Colores fijos: no siguen el skin.

namespace OplLook
{
    using C = juce::Colour;
    // Máscara medida en fotos (mediana de los píxeles verdes con brillo > 110): AdLib MCA (YM3812, 1990) #6c8a23; Sound
    // Blaster Pro 2 CT1600 (YMF262, 1991) #479e7f; Sound Blaster 16 CT2230 (1994) #3e896a. Cartuchos (FM-PAC, Lagrange
    // Point): sin foto de su placa; supuesto, el de la CT2230 dentro de la carcasa
    inline C pcb (int model) { return model <= 1 ? C (0xff6c8a23) : model == 2 ? C (0xff479e7f) : C (0xff3e896a); }
    inline const C silk { 0xfff3f3ea }, silk2 { 0xffc9dccf }, cap { 0xfff2c230 }, capInk { 0xff2a2208 }, pad { 0xffd9b25a },
                   ink { 0xff123c25 }, outline { 0xff0a2416 }, phos { 0xff7fe39a }, glass { 0xff0b1510 }, led { 0xffff3b2f },
                   ledOff { 0xff4a1a16 };

    inline juce::Font font (float px) { return ChipLook::font (px); }
    inline juce::Font mono (float px) { return ChipLook::mono (px); }

    // Texto de serigrafía: blanco (o el color dado) con contorno oscuro de 1 px para que se lea sobre la máscara
    inline void silkText (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Justification j, const juce::Font& f,
                          C colour = silk)
    {
        g.setFont (f);
        g.setColour (outline);
        for (auto d : { juce::Point<float> (-1, 0), { 1, 0 }, { 0, -1 }, { 0, 1 }, { -1, -1 }, { 1, 1 }, { -1, 1 }, { 1, -1 } })
            g.drawText (t, r.translated (d.x, d.y), j, false);
        g.setColour (colour);
        g.drawText (t, r, j, false);
    }

    // Icono de forma de onda del OPL (E0h): 0 seno, 1 medio seno, 2 seno rectificado, 3 cuarto de seno, 4 alterno, 5 camello,
    // 6 cuadrada, 7 sierra logarítmica
    inline void wave (juce::Graphics& g, juce::Point<float> c, int wf, float w, float h, C colour, float th)
    {
        juce::Path p;
        for (int k = 0; k <= 40; ++k)
        {
            const auto t = (float) k / 40.0f;
            const auto sn = std::sin (juce::MathConstants<float>::twoPi * t);
            float v = sn;
            switch (wf)
            {
                case 1: v = juce::jmax (sn, 0.0f); break;
                case 2: v = std::abs (sn); break;
                case 3: v = std::fmod (t, 0.5f) < 0.25f ? std::abs (sn) : 0.0f; break;
                case 4: v = t < 0.5f ? std::sin (2.0f * juce::MathConstants<float>::twoPi * t) : 0.0f; break;
                case 5: v = t < 0.5f ? std::abs (std::sin (2.0f * juce::MathConstants<float>::twoPi * t)) : 0.0f; break;
                case 6: v = t < 0.5f ? 1.0f : -1.0f; break;
                case 7: v = t < 0.5f ? std::exp (-5.0f * t) : -std::exp (-5.0f * (t - 0.5f)); break;
                default: break;
            }
            const juce::Point<float> q (c.x - 0.5f * w + w * t, c.y - v * h);
            if (k == 0) p.startNewSubPath (q); else p.lineTo (q);
        }
        g.setColour (colour);
        g.strokePath (p, juce::PathStrokeType (th));
    }

    inline juce::ColourGradient vertical (C top, C bottom, juce::Rectangle<float> r)
    {
        return juce::ColourGradient (top, 0.0f, r.getY(), bottom, 0.0f, r.getBottom(), false);
    }
    // Caperuza de puente (opción elegida): amarilla
    inline void capFill (juce::Graphics& g, juce::Rectangle<float> r, float radius)
    {
        g.setGradientFill (vertical (C (0xffffd84a), C (0xffe0a812), r));
        g.fillRoundedRectangle (r, radius);
        g.setColour (C (0xff8a6a10));
        g.drawRoundedRectangle (r, radius, 1.0f);
    }
    // Pulsador táctil negro
    inline void tactFill (juce::Graphics& g, juce::Rectangle<float> r, float radius)
    {
        g.setGradientFill (vertical (C (0xff3a3a3a), C (0xff151515), r));
        g.fillRoundedRectangle (r, radius);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (r, radius, 1.0f);
    }
}

//==============================================================================
// Pieza de la placa ligada a un parámetro. Las de tamaño fijo (trimmer, DIP) dibujan en unidades de diseño por s; las filas
// (puentes, ondas, teselas, rejilla de ROM, pulsadores) se estiran con su rectángulo
struct OplPart : juce::Component, juce::SettableTooltipClient
{
    enum class Kind { trimmer, jumpers, dip, tact, waves, tile, romGrid };

    OplPart (KoniSynthProcessor& p, const juce::String& id, Kind k, const juce::String& extraTip = {})
        : kind (k), param (p.apvts.getParameter (id))
    {
        jassert (param != nullptr);
        menu = std::make_unique<ParamMenu> (p.apvts, id, *this);
        if (kind == Kind::trimmer)
            WheelGate::enable (*this);
        setTooltip (paramTooltip (p.apvts, id) + extraTip);
        if (kind != Kind::trimmer)
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    Kind kind;
    juce::RangedAudioParameter* param;
    std::unique_ptr<ParamMenu> menu;
    float s = 1.0f;
    juce::String label, sub;                       // rótulo (trimmer, DIP, pulsador) y subrótulo (DIP)
    float r = 20.0f;                               // trimmer: radio de diseño
    bool labelBelow = false;                       // trimmer: rótulo bajo el valor (VOL)
    std::function<juce::String()> valueText, note; // trimmer: valor y nota (dB) bajo él
    juce::StringArray items;                       // puentes
    juce::uint32 dims = 0;                         // puentes / ondas: opciones que el modelo no tiene (bit i)
    int forced = -1;                               // puentes: opción mostrada fija (OUTPUT en chips mono)
    int value = 0;                                 // tesela: algoritmo que representa
    bool four = false;                             // tesela: diagrama de 4 operadores
    juce::String tileName;                         // tesela: rótulo (FM, AM, 0-3)

    int index() const { return PvLook::index (*param); }
    float frac() const { return param->getValue(); }
    void setIndex (int i)
    {
        const auto n = juce::jmax (2, param->getNumSteps());
        VlLook::setGesture (*param, (float) juce::jlimit (0, n - 1, i) / (float) (n - 1));
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        using namespace OplLook;
        const auto b = getLocalBounds().toFloat();
        switch (kind)
        {
            case Kind::trimmer: paintTrimmer (g, b); break;
            case Kind::dip:
            {
                // Interruptor DIP rojo de una posición: corredera blanca arriba = ON
                const auto body = juce::Rectangle<float> (0.0f, 4.0f * s, 30.0f * s, 30.0f * s);
                g.setGradientFill (vertical (C (0xffe0443a), C (0xffa82420), body));
                g.fillRoundedRectangle (body, 2.0f * s);
                g.setColour (C (0xff6d1512));
                g.drawRoundedRectangle (body, 2.0f * s, 1.0f);
                g.setColour (silk);
                g.setFont (font (7.5f * s));
                g.drawText ("ON", body.withHeight (10.0f * s).translated (0.0f, 1.0f * s), juce::Justification::centred, false);
                const auto slot = juce::Rectangle<float> (8.0f * s, 12.0f * s, 14.0f * s, 20.0f * s);
                g.setColour (C (0xff5a0f0c));
                g.fillRoundedRectangle (slot, 1.0f * s);
                const auto on = frac() > 0.5f;
                g.setColour (C (0xfff6f6f6));
                g.fillRoundedRectangle (slot.reduced (1.0f * s).withHeight (9.0f * s).translated (0.0f, on ? 0.0f : 9.0f * s), 1.0f * s);
                silkText (g, label, { 40.0f * s, 6.0f * s, b.getWidth() - 40.0f * s, 16.0f * s }, juce::Justification::centredLeft, font (12.5f * s));
                if (sub.isNotEmpty())
                    silkText (g, sub, { 40.0f * s, 22.0f * s, b.getWidth() - 40.0f * s, 14.0f * s }, juce::Justification::centredLeft,
                              font (10.5f * s), silk2);
                break;
            }
            case Kind::tact:
            {
                // Pulsador con LED SMD: rojo = función encendida
                const auto on = frac() > 0.5f;
                tactFill (g, b.reduced (0.5f), 3.0f * s);
                const auto ledR = juce::Rectangle<float> (9.0f * s, 7.0f * s).withPosition (5.0f * s, b.getCentreY() - 3.5f * s);
                if (on)
                {
                    g.setColour (led.withAlpha (0.28f));
                    g.fillRoundedRectangle (ledR.expanded (3.0f * s), 3.0f * s);
                }
                g.setColour (on ? led : ledOff);
                g.fillRoundedRectangle (ledR, 1.0f * s);
                g.setColour (silk);
                g.setFont (font (12.0f * s));
                g.drawText (label, b.withTrimmedLeft (18.0f * s), juce::Justification::centred, false);
                break;
            }
            case Kind::jumpers:
            {
                // Fila de puentes: cabezal negro con dos pines; la opción elegida lleva la caperuza amarilla
                const auto n = juce::jmax (1, items.size());
                const auto gap = 4.0f * s;
                const auto bw = (b.getWidth() - gap * (float) (n - 1)) / (float) n;
                const auto sel = forced >= 0 ? forced : index();
                for (int i = 0; i < items.size(); ++i)
                {
                    const auto off = ((dims >> i) & 1u) != 0;
                    if (off)
                        g.beginTransparencyLayer (0.3f);
                    const auto cell = juce::Rectangle<float> ((bw + gap) * (float) i, 0.0f, bw, b.getHeight()).reduced (0.5f);
                    if (i == sel)
                    {
                        capFill (g, cell, 3.0f * s);
                        g.setColour (capInk);
                        g.setFont (font (11.5f * s));
                        g.drawText (items[i], cell, juce::Justification::centred, false);
                    }
                    else
                    {
                        g.setColour (C (0xff141414));
                        g.fillRoundedRectangle (cell, 2.0f * s);
                        g.setColour (pad);
                        for (int k = 0; k < 2; ++k)
                            g.fillRect (cell.getX() + (5.0f + 7.0f * (float) k) * s, cell.getCentreY() - 2.5f * s, 5.0f * s, 5.0f * s);
                        g.setColour (C (0xffe8e8e0));
                        g.setFont (font (11.0f * s));
                        g.drawText (items[i], cell.withTrimmedLeft (14.0f * s), juce::Justification::centred, false);
                    }
                    if (off)
                        g.endTransparencyLayer();
                }
                break;
            }
            case Kind::waves:
            {
                const auto gap = 4.0f * s;
                const auto cw = (b.getWidth() - 3.0f * gap) / 4.0f, ch = (b.getHeight() - gap) / 2.0f;
                const auto sel = index();
                for (int i = 0; i < 8; ++i)
                {
                    const auto off = ((dims >> i) & 1u) != 0;
                    if (off)
                        g.beginTransparencyLayer (0.28f);
                    const auto cell = juce::Rectangle<float> ((cw + gap) * (float) (i % 4), (ch + gap) * (float) (i / 4), cw, ch).reduced (0.5f);
                    const auto on = i == sel;
                    if (on)
                        capFill (g, cell, 3.0f * s);
                    else
                    {
                        g.setColour (glass);
                        g.fillRoundedRectangle (cell, 3.0f * s);
                        g.setColour (juce::Colours::black);
                        g.drawRoundedRectangle (cell, 3.0f * s, 1.0f);
                    }
                    wave (g, { cell.getCentreX() + 5.0f * s, cell.getCentreY() }, i, cell.getWidth() - 22.0f * s, 7.0f * s, on ? capInk : phos, 1.6f * s);
                    g.setColour (on ? capInk : C (0xff5fae74));
                    g.setFont (font (9.0f * s));
                    g.drawText (juce::String (i), juce::Rectangle<float> (cell.getX() + 4.0f * s, cell.getY() + 2.0f * s, 10.0f * s, 10.0f * s),
                                juce::Justification::centredLeft, false);
                    if (off)
                        g.endTransparencyLayer();
                }
                break;
            }
            case Kind::tile:
            {
                // Tesela de conexión (2 operadores: FM, AM) o algoritmo (4 operadores: 0-3): los operadores en serie por fila y
                // las filas sumadas a la derecha
                const auto on = index() == value;
                const auto t = b.reduced (0.5f);
                if (on)
                    capFill (g, t, 3.0f * s);
                else
                {
                    g.setColour (glass);
                    g.fillRoundedRectangle (t, 3.0f * s);
                    g.setColour (juce::Colours::black);
                    g.drawRoundedRectangle (t, 3.0f * s, 1.0f);
                }
                static const std::vector<std::vector<int>> f0 { { 1, 2, 3, 4 } }, f1 { { 1, 2 }, { 3, 4 } }, f2 { { 1 }, { 2, 3, 4 } },
                                                           f3 { { 1 }, { 2, 3 }, { 4 } }, t0 { { 1, 2 } }, t1 { { 1 }, { 2 } };
                const auto& chains = four ? (value == 0 ? f0 : value == 1 ? f1 : value == 2 ? f2 : f3) : (value == 0 ? t0 : t1);
                const auto bw = 13.0f * s, gp = 4.0f * s, ox = 34.0f * s, h = b.getHeight();
                const auto rowh = (h - 8.0f * s) / (float) chains.size();
                const auto right = b.getWidth() - 8.0f * s;
                g.setColour (on ? capInk : phos);
                g.setFont (font (10.0f * s));
                for (size_t row = 0; row < chains.size(); ++row)
                {
                    const auto yy = 4.0f * s + rowh * (float) row + (rowh - 13.0f * s) * 0.5f;
                    const auto& chain = chains[row];
                    for (size_t i = 0; i < chain.size(); ++i)
                    {
                        const auto bx = ox + (float) i * (bw + gp);
                        g.drawRect (bx, yy, bw, 13.0f * s, 1.2f * s);
                        g.drawText (juce::String (chain[i]), juce::Rectangle<float> (bx, yy, bw, 13.0f * s), juce::Justification::centred, false);
                        if (i > 0)
                            g.drawLine (bx - gp, yy + 6.5f * s, bx, yy + 6.5f * s, 1.4f * s);
                    }
                    const auto ex = ox + (float) chain.size() * (bw + gp) - gp;
                    g.drawLine (ex, yy + 6.5f * s, right, yy + 6.5f * s, 1.4f * s);
                }
                g.drawLine (right, 7.0f * s, right, h - 7.0f * s, 1.4f * s);
                g.setFont (font (12.0f * s));
                g.drawText (tileName, juce::Rectangle<float> (6.0f * s, 0.0f, 26.0f * s, h), juce::Justification::centredLeft, false);
                break;
            }
            case Kind::romGrid:
            {
                // 16 teclas del instrumento de la ROM (0 = User), en hexadecimal como el registro 30h-38h
                const auto gap = 4.0f * s;
                const auto cw = (b.getWidth() - 3.0f * gap) / 4.0f, ch = (b.getHeight() - 3.0f * gap) / 4.0f;
                const auto sel = index();
                for (int i = 0; i < 16; ++i)
                {
                    const auto cell = juce::Rectangle<float> ((cw + gap) * (float) (i % 4), (ch + gap) * (float) (i / 4), cw, ch).reduced (0.5f);
                    if (i == sel) capFill (g, cell, 3.0f * s);
                    else          tactFill (g, cell, 3.0f * s);
                    g.setColour (i == sel ? capInk : C (0xffe8e8e0));
                    g.setFont (font (11.0f * s));
                    g.drawText (juce::String::toHexString (i).toUpperCase(), cell, juce::Justification::centred, false);
                }
                break;
            }
        }
    }

    void paintTrimmer (juce::Graphics& g, juce::Rectangle<float> b)
    {
        using namespace OplLook;
        // Trimmer azul de placa: cuerpo cuadrado, rotor blanco con ranura; arco de valor en el amarillo de las caperuzas
        const auto cx = b.getCentreX();
        const auto top = labelBelow ? 6.0f * s : 22.0f * s;
        const auto cy = top + (r + 5.0f) * s;
        const auto c = juce::Point<float> (cx, cy);
        if (! labelBelow)
            silkText (g, label, { 0.0f, 0.0f, b.getWidth(), 16.0f * s }, juce::Justification::centred, font (12.5f * s));
        const auto armed = WheelGate::armed (*this);
        const auto arcR = (r + 5.0f) * s;
        const auto a0 = juce::degreesToRadians (-135.0f), a1 = juce::degreesToRadians (-135.0f + 270.0f * frac());
        juce::Path track;
        track.addCentredArc (cx, cy, arcR, arcR, 0.0f, a0, juce::degreesToRadians (135.0f), true);
        g.setColour (armed ? cap.withAlpha (0.45f) : C (0xff0c2a19));
        g.strokePath (track, juce::PathStrokeType (3.5f * s));
        if (frac() > 0.001f)
        {
            juce::Path arc;
            arc.addCentredArc (cx, cy, arcR, arcR, 0.0f, a0, a1, true);
            g.setColour (cap);
            g.strokePath (arc, juce::PathStrokeType (3.5f * s));
        }
        const auto body = juce::Rectangle<float> (2.0f * (r + 1.0f) * s, 2.0f * (r + 1.0f) * s).withCentre (c);
        g.setGradientFill (juce::ColourGradient (C (0xff3f77d0), body.getX(), body.getY(), C (0xff1f4c9a), body.getRight(), body.getBottom(), false));
        g.fillRoundedRectangle (body, 3.0f * s);
        g.setColour (C (0xff0f2d63));
        g.drawRoundedRectangle (body, 3.0f * s, 1.0f);
        const auto rotor = juce::Rectangle<float> (2.0f * (r - 3.0f) * s, 2.0f * (r - 3.0f) * s).withCentre (c);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white, rotor.getX() + 0.3f * rotor.getWidth(), rotor.getY() + 0.25f * rotor.getHeight(),
                                                 C (0xffc6ccd5), rotor.getRight(), rotor.getBottom(), true));
        g.fillEllipse (rotor);
        g.setColour (C (0xff8d96a3));
        g.drawEllipse (rotor, 1.0f);
        const juce::Point<float> u (std::sin (a1), -std::cos (a1));
        const auto len = (r - 5.0f) * s;
        g.setColour (C (0xff3a3f46));
        g.drawLine (juce::Line<float> (c - u * len, c + u * len), 3.0f * s);
        g.setColour (C (0xffdd3333));
        g.fillEllipse (juce::Rectangle<float> (4.0f * s, 4.0f * s).withCentre (c + u * len));
        const auto vy = cy + (r + 9.0f) * s;
        silkText (g, valueText ? valueText() : param->getCurrentValueAsText(), { 0.0f, vy, b.getWidth(), 15.0f * s }, juce::Justification::centred,
                  mono (12.5f * s), cap);
        if (labelBelow)
            silkText (g, label, { 0.0f, vy + 15.0f * s, b.getWidth(), 15.0f * s }, juce::Justification::centred, font (12.5f * s));
        else if (note)
            silkText (g, note(), { 0.0f, vy + 15.0f * s, b.getWidth(), 13.0f * s }, juce::Justification::centred, font (10.5f * s), silk2);
    }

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
            return; // menú contextual: ParamMenu
        const auto b = getLocalBounds().toFloat();
        switch (kind)
        {
            case Kind::dip:
            case Kind::tact: VlLook::setGesture (*param, frac() > 0.5f ? 0.0f : 1.0f); return;
            case Kind::tile: setIndex (value); return;
            case Kind::jumpers:
            {
                if (forced >= 0)
                    return; // fija (chip mono)
                const auto n = juce::jmax (1, items.size());
                const auto i = juce::jlimit (0, n - 1, (int) (e.position.x / (b.getWidth() / (float) n)));
                if (((dims >> i) & 1u) == 0)
                    setIndex (i);
                return;
            }
            case Kind::waves:
            case Kind::romGrid:
            {
                const auto rows = kind == Kind::waves ? 2 : 4;
                const auto col = juce::jlimit (0, 3, (int) (e.position.x / (b.getWidth() / 4.0f)));
                const auto row = juce::jlimit (0, rows - 1, (int) (e.position.y / (b.getHeight() / (float) rows)));
                const auto i = row * 4 + col;
                if (((dims >> i) & 1u) == 0)
                    setIndex (i);
                return;
            }
            case Kind::trimmer:
                param->beginChangeGesture();
                gesture = true;
                dragStart = frac();
                return;
        }
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! gesture)
            return;
        // 200 px de recorrido; Mayúsculas, 5 veces más fino
        const auto travel = (e.mods.isShiftDown() ? 5.0f : 1.0f) * 200.0f;
        param->setValueNotifyingHost (snap (dragStart - (float) e.getDistanceFromDragStartY() / travel));
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (gesture)
            param->endChangeGesture();
        gesture = false;
    }

    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        if (kind == Kind::trimmer)
            menu->askValue (*param, *this);
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (kind != Kind::trimmer || ! WheelGate::armed (*this) || w.deltaY == 0.0f)
        {
            juce::Component::mouseWheelMove (e, w); // sin armar: la rueda desplaza el rack
            return;
        }
        const auto n = param->getNumSteps();
        const auto step = n > 1 && n <= 256 ? 1.0f / (float) (n - 1) : 0.01f;
        VlLook::setGesture (*param, snap (frac() + (w.deltaY > 0.0f ? step : -step)));
    }

private:
    float snap (float v) const
    {
        v = juce::jlimit (0.0f, 1.0f, v);
        const auto n = param->getNumSteps();
        return n > 1 && n <= 256 ? std::round (v * (float) (n - 1)) / (float) (n - 1) : v;
    }

    bool gesture = false, shownArmed = false;
    float dragStart = 0.0f, shown = -1.0f;
};

//==============================================================================
// Pulsador sin parámetro (OPERATORS..., GOLD...): tecla táctil negra con marco plateado
struct OplButton : juce::Button
{
    OplButton() : juce::Button ({}) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    juce::String text;
    float s = 1.0f;
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff9aa0a6));
        g.fillRoundedRectangle (r, 4.0f * s);
        r = r.reduced (3.0f * s);
        if (down) r.translate (0.0f, 1.0f);
        OplLook::tactFill (g, r, 3.0f * s);
        if (over)
        {
            g.setColour (juce::Colours::white.withAlpha (0.08f));
            g.fillRoundedRectangle (r, 3.0f * s);
        }
        g.setColour (OplLook::silk);
        g.setFont (OplLook::font (12.0f * s));
        g.drawText (text, r, juce::Justification::centred, false);
    }
};

// Envolvente del operador en su ventana de fósforo (forma esquemática de AR, DR, SL, RR y EGT; sin interacción)
struct OplEnvView : juce::Component
{
    OplEnvView (KoniSynthProcessor& p, int op) : koni (p), n (op) { setInterceptsMouseClicks (false, false); }
    KoniSynthProcessor& koni;
    int n;
    float s = 1.0f;
    int value (const char* name) const
    {
        return juce::roundToInt (koni.apvts.getRawParameterValue ("opl" + juce::String (n) + name)->load());
    }
    int key() const { return value ("Ar") | (value ("Dr") << 4) | (value ("Sl") << 8) | (value ("Rr") << 12) | (value ("Egt") << 16); }
    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        using namespace OplLook;
        const auto b = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (glass);
        g.fillRoundedRectangle (b, 3.0f * s);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (b, 3.0f * s, 1.0f);
        g.setColour (C (0xff163322));
        for (int k = 1; k < 4; ++k)
            g.drawHorizontalLine (juce::roundToInt (b.getY() + b.getHeight() * (float) k / 4.0f), b.getX() + 1.0f, b.getRight() - 1.0f);
        // Tramos proporcionales a (15 - tasa): ataque, caída hasta SL, sostenido (EGT) o caída lenta, liberación
        const auto unit = (b.getWidth() - 12.0f * s) / 80.0f;
        const auto ar = value ("Ar"), dr = value ("Dr"), sl = value ("Sl"), rr = value ("Rr");
        const auto bottom = b.getBottom() - 4.0f * s, topY = b.getY() + 4.0f * s;
        const auto slY = topY + (bottom - topY) * (float) sl / 15.0f;
        const auto x0 = b.getX() + 6.0f * s;
        const auto xa = x0 + unit * (float) (15 - ar);
        const auto xd = xa + unit * ((float) (15 - dr) + 1.0f);
        const auto xr = b.getRight() - 6.0f * s - unit * ((float) (15 - rr) + 1.0f);
        juce::Path p;
        p.startNewSubPath (x0, bottom);
        p.lineTo (xa, topY);
        p.lineTo (xd, slY);
        p.lineTo (xr, value ("Egt") != 0 ? slY : juce::jmin (bottom, slY + (bottom - slY) * 0.5f));
        p.lineTo (b.getRight() - 6.0f * s, bottom);
        g.setColour (phos);
        g.strokePath (p, juce::PathStrokeType (1.8f * s));
    }
};

// Velo y etiqueta de serigrafía sobre un bloque que el modelo no usa (no recibe clics: el mando de debajo sigue accesible)
struct OplOverlay : juce::Component
{
    OplOverlay() { setInterceptsMouseClicks (false, false); }
    juce::String line1, line2;
    float s = 1.0f;
    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        using namespace OplLook;
        const auto b = getLocalBounds().toFloat();
        g.setColour (C (0xff06120b).withAlpha (0.45f));
        g.fillRoundedRectangle (b, 3.0f * s);
        const auto f1 = font (13.0f * s), f2 = font (11.0f * s);
        const auto w = juce::jmax (juce::GlyphArrangement::getStringWidth (f1, line1), juce::GlyphArrangement::getStringWidth (f2, line2)) + 28.0f * s;
        const auto h = (line2.isEmpty() ? 30.0f : 46.0f) * s;
        const auto tag = juce::Rectangle<float> (juce::jmin (w, b.getWidth() - 8.0f), h).withCentre (b.getCentre());
        g.setColour (silk);
        g.fillRoundedRectangle (tag, 2.0f * s);
        g.setColour (ink);
        g.setFont (f1);
        if (line2.isEmpty())
            g.drawText (line1, tag, juce::Justification::centred, false);
        else
        {
            g.drawText (line1, tag.withHeight (h * 0.55f).translated (0.0f, 3.0f * s), juce::Justification::centred, false);
            g.setColour (C (0xff3d5a47));
            g.setFont (f2);
            g.drawText (line2, tag.withTrimmedTop (h * 0.5f).withTrimmedBottom (4.0f * s), juce::Justification::centred, false);
        }
    }
};

//==============================================================================
class OplBoardPanel : public juce::Component, public RackSurface, private juce::Timer
{
public:
    static constexpr float designW = 1600.0f, designH = 470.0f;

    std::function<void()> onOperators, onGold; // los pone el editor: Operators... y el diálogo AdLib Gold

    explicit OplBoardPanel (KoniSynthProcessor& p) : koni (p)
    {
        build();
        current = -1;
        timerCallback();
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        paintBoard (g);
        for (const auto& b : blocks)
            paintBlock (g, b);
        for (const auto& t : texts)
        {
            const auto a = alpha (t.group);
            if (a < 1.0f)
                g.beginTransparencyLayer (a);
            paintText (g, t);
            if (a < 1.0f)
                g.endTransparencyLayer();
        }
        paintNameplate (g);
    }

    void resized() override
    {
        sx = (float) getWidth() / designW;
        sy = (float) getHeight() / designH;
        s = juce::jmin (sx, sy);
        for (auto& pl : placed)
        {
            pl.comp->setBounds (pl.stretch ? box (pl.r).toNearestInt() : scaled (pl.r));
            if (auto* part = dynamic_cast<OplPart*> (pl.comp)) part->s = s;
            if (auto* env = dynamic_cast<OplEnvView*> (pl.comp)) env->s = s;
            if (auto* ov = dynamic_cast<OplOverlay*> (pl.comp)) ov->s = s;
            if (auto* bt = dynamic_cast<OplButton*> (pl.comp)) bt->s = s;
        }
    }

    // Fondo sin función (arrastrar desplaza el rack): todo lo que no es un mando
    bool inertAt (juce::Point<int>) const override { return true; }

private:
    // Disposición (diseño 1600 x 470): columnas A (tarjeta), OP1-OP4, C (algoritmo, ritmo) y D (ROM, LFO); filas de 218 y 212
    static constexpr float colA = 10.0f, colAW = 252.0f, opsX = 270.0f, opW = 204.0f, opGap = 8.0f, colC = 1118.0f, colCW = 234.0f,
                           colD = 1360.0f, colDW = 230.0f, topY = 8.0f, topH = 218.0f, botY = 234.0f, botH = 212.0f;

    struct Placed { juce::Component* comp; juce::Rectangle<float> r; bool stretch; };
    struct Block { juce::Rectangle<float> r; juce::String title, reg; bool add = false, op = false, carrier = false; };
    enum TextStyle { tLabel, tNote };
    struct Text { juce::Rectangle<float> r; juce::String text; int style = tLabel; int group = -1; };

    juce::Rectangle<float> box (juce::Rectangle<float> r) const { return { r.getX() * sx, r.getY() * sy, r.getWidth() * sx, r.getHeight() * sy }; }
    juce::Rectangle<int> scaled (juce::Rectangle<float> r) const
    {
        const auto c = juce::Point<float> (r.getCentreX() * sx, r.getCentreY() * sy);
        return juce::Rectangle<float> (r.getWidth() * s, r.getHeight() * s).withCentre (c).toNearestInt();
    }

    template <typename T> T& place (std::unique_ptr<T> c, juce::Rectangle<float> r, bool stretch)
    {
        auto& ref = *c;
        addAndMakeVisible (ref);
        placed.push_back ({ &ref, r, stretch });
        owned.push_back (std::move (c));
        return ref;
    }
    // Serigrafía: y es la línea base aproximada (como en la maqueta)
    size_t text (float x, float y, float w, const juce::String& t, int style = tLabel, int group = -1)
    {
        texts.push_back ({ { x, y - 12.0f, w, 16.0f }, t, style, group });
        return texts.size() - 1;
    }

    OplPart& part (const juce::String& id, OplPart::Kind k, juce::Rectangle<float> r, bool stretch, const juce::String& extraTip = {})
    {
        return place (std::make_unique<OplPart> (koni, id, k, extraTip), r, stretch);
    }
    // Trimmer centrado en (cx, cy) de radio r: rótulo encima y valor (y nota) debajo
    OplPart& trimmer (const juce::String& id, float cx, float cy, float r, const juce::String& label, bool labelBelow = false)
    {
        const auto w = juce::jmax (2.0f * r + 30.0f, 8.0f * (float) label.length() + 14.0f, 64.0f);
        const auto top = labelBelow ? cy - r - 11.0f : cy - r - 27.0f;
        auto& p = part (id, OplPart::Kind::trimmer, { cx - 0.5f * w, top, w, (cy - top) + r + 44.0f }, false);
        p.r = r;
        p.label = label;
        p.labelBelow = labelBelow;
        return p;
    }
    OplPart& dip (const juce::String& id, float x, float y, float w, const juce::String& label, const juce::String& sub = {}, const juce::String& extraTip = {})
    {
        // Se estira con su sitio y dibuja con s desde la izquierda: alineado con la serigrafía del bloque
        auto& p = part (id, OplPart::Kind::dip, { x, y - 6.0f, w, 40.0f }, true, extraTip);
        p.label = label;
        p.sub = sub;
        return p;
    }
    OplPart& jumpers (const juce::String& id, juce::Rectangle<float> r, const juce::StringArray& items, const juce::String& extraTip = {})
    {
        auto& p = part (id, OplPart::Kind::jumpers, r, true, extraTip);
        p.items = items;
        return p;
    }

    //==========================================================================
    void build()
    {
        const auto u8 = [] (const char* t) { return juce::String::fromUTF8 (t); };
        // ---- A arriba: placa de nombre (el chip, dibujado), MODEL y OPERATORS...
        blocks.push_back ({ { colA, topY, colAW, topH } });
        text (colA + 12, topY + 80, 120, "MODEL");
        modelBox.addItemList ({ "OPL (YM3526, 1984)", "OPL2 (YM3812, 1985)", "OPL3 (YMF262, 1990)", "OPLL (YM2413, 1986)", "VRC7 (Konami, 1991)" }, 1);
        modelBox.displayOrder = { 0, 1, 3, 2, 4 }; // por año del chip; el índice del parámetro no cambia
        modelBox.setTooltip (paramTooltip (koni.apvts, "oplModel"));
        modelAttachment = std::make_unique<APVTS::ComboBoxAttachment> (koni.apvts, "oplModel", modelBox);
        modelMenu = std::make_unique<ParamMenu> (koni.apvts, "oplModel", modelBox);
        addAndMakeVisible (modelBox);
        placed.push_back ({ &modelBox, { colA + 12, topY + 86, colAW - 24, 30 }, true });
        infoText = text (colA + 12, topY + 136, colAW - 24, {}, tNote);
        text (colA + 12, topY + 151, colAW - 24, {}, tNote);
        auto& ops = place (std::make_unique<OplButton>(), { colA + 12, topY + 172, colAW - 24, 32 }, true);
        ops.text = u8 ("OPERATORS\xe2\x80\xa6");
        ops.setTooltip ("Open the OPL editor: the operators with the chip's own registers, in a window of their own. Not on the original.");
        ops.onClick = [this] { if (onOperators) onOperators(); };
        // ---- A abajo: añadidos del driver
        blocks.push_back ({ { colA, botY, colAW, botH }, "DRIVER", {}, true });
        dip ("oplVelocity", colA + 14, botY + 36, colAW - 28, "VELOCITY", "lowers the carriers' TL", " Not on the original.");
        multiDip = &dip ("oplGm", colA + 14, botY + 86, colAW - 28, "MULTI (GENERAL MIDI)", "OPL3: DMX driver + DMXOPL3", " Not on the original.");
        text (colA + 14, botY + 150, 100, "OUTPUT");
        outputJumpers = &jumpers ("oplOutput", { colA + 14, botY + 158, colAW - 28, 26 }, { "STEREO", "MONO" });
        monoNote = text (colA + 14, botY + 200, colAW - 28, {}, tNote);

        // ---- Operadores: 4 tiras siempre en su sitio
        for (int i = 0; i < 4; ++i)
        {
            const auto x = opsX + (float) i * (opW + opGap), y = topY, h = botY + botH - topY;
            const auto n = juce::String (i + 1);
            const auto carrier = i == 1 || i == 3;
            blocks.push_back ({ { x, y, opW, h }, "OP" + n + u8 (" \xc2\xb7 ") + (carrier ? "CARRIER" : "MODULATOR"), {}, false, true, carrier });
            auto& op = opParts[(size_t) i];
            op.tl = &trimmer ("opl" + n + "Tl", x + 52, y + 78, 20, "TL");
            op.tl->valueText = [this, n] { return juce::String (juce::roundToInt (raw ("opl" + n + "Tl"))); };
            op.tl->note = [this, n, i]
            {
                if (i == 1 && model() >= 3)
                    return juce::String ("= VOLUME"); // OPLL / VRC7: la portadora no tiene TL, su nivel es VOL
                const auto v = juce::roundToInt (raw ("opl" + n + "Tl"));
                if (v == 0)
                    return juce::String ("0 dB");
                return juce::String::fromUTF8 ("\xe2\x88\x92") + juce::String (v * 0.75, 2).trimCharactersAtEnd ("0").trimCharactersAtEnd (".") + " dB";
            };
            op.mult = &trimmer ("opl" + n + "Mult", x + 150, y + 78, 20, "MULT");
            text (x + 10, y + 154, 120, u8 ("KSL \xc2\xb7 dB/oct"), tLabel, i);
            op.ksl = &jumpers ("opl" + n + "Ksl", { x + 10, y + 160, opW - 20, 24 }, { "0", "1.5", "3", "6" });
            text (x + 10, y + 204, 120, "WAVE", tLabel, i);
            op.wave = &part ("opl" + n + "Wave", OplPart::Kind::waves, { x + 10, y + 210, opW - 20, 64 }, true);
            text (x + 10, y + 296, 120, "ENVELOPE", tLabel, i);
            op.env = &place (std::make_unique<OplEnvView> (koni, i + 1), { x + 10, y + 302, opW - 20, 34 }, true);
            const char* env[] = { "Ar", "Dr", "Sl", "Rr" };
            const char* envLabel[] = { "AR", "DR", "SL", "RR" };
            for (int k = 0; k < 4; ++k)
                op.envKnobs[(size_t) k] = &trimmer ("opl" + n + env[k], x + 30 + (float) k * 48, y + 368, 14, envLabel[k]);
            const char* flag[] = { "Am", "Vib", "Egt", "Ksr" };
            const char* flagLabel[] = { "AM", "VIB", "EGT", "KSR" };
            for (int k = 0; k < 4; ++k)
            {
                auto& t = part ("opl" + n + flag[k], OplPart::Kind::tact, { x + 10 + (float) k * 47, y + 404, 43, 26 }, true);
                t.label = flagLabel[k];
                op.flags[(size_t) k] = &t;
            }
            op.overlay = &place (std::make_unique<OplOverlay>(), { x, y + 30, opW, h - 30 }, true);
        }

        // ---- C arriba: algoritmo y feedback
        blocks.push_back ({ { colC, topY, colCW, topH }, "ALGORITHM", "C0h" });
        const auto tw = (colCW - 26.0f) / 2.0f, th = 46.0f;
        for (int n = 0; n < 4; ++n)
        {
            auto& t = part ("oplAlgorithm", OplPart::Kind::tile,
                            { colC + 10 + (float) (n % 2) * (tw + 6), topY + 32 + (float) (n / 2) * (th + 6), tw, th }, true);
            t.value = n;
            tiles[(size_t) n] = &t;
        }
        fourDip = &dip ("oplFourOp", colC + 12, topY + 150, 130, "4-OP", "OPL3 only");
        feedback = &trimmer ("oplFeedback", colC + 190, topY + 180, 15, "FEEDBACK");

        // ---- C abajo: ritmo (OPL usa oplRhythm y el nivel de cada tambor; el OPLL, opllRhythm con niveles fijos)
        blocks.push_back ({ { colC, botY, colCW, botH }, "RHYTHM", "BDh" });
        rhythmBlock = blocks.size() - 1;
        rhyOpl = &dip ("oplRhythm", colC + 12, botY + 32, colCW - 24, "RHY", "5 drums on MIDI ch 10");
        rhyOpll = &dip ("opllRhythm", colC + 12, botY + 32, colCW - 24, "RHY", "5 drums on MIDI ch 10");
        const char* drumIds[] = { "oplBdTl", "oplSdTl", "oplTomTl", "oplCyTl", "oplHhTl" };
        const char* drumNames[] = { "BD", "SD", "TOM", "CY", "HH" };
        for (int k = 0; k < 5; ++k)
        {
            drums[(size_t) k] = &trimmer (drumIds[k], colC + 26 + (float) k * 45, botY + 132, 14, drumNames[k]);
            drums[(size_t) k]->valueText = [this, id = juce::String (drumIds[k])] { return juce::String (juce::roundToInt (raw (id))); };
        }
        drumNote = text (colC + 12, botY + 196, colCW - 24, {}, tNote);
        rhythmOverlay = &place (std::make_unique<OplOverlay>(), { colC, botY + 30, colCW, botH - 30 }, true);
        rhythmOverlay->line1 = "NO RHYTHM ON THE VRC7";

        // ---- D arriba: instrumento de la ROM (OPLL / VRC7)
        blocks.push_back ({ { colD, topY, colDW, topH }, "ROM INSTRUMENT", u8 ("30h\xe2\x80\x93" "38h") });
        for (int i = 0; i < 16; ++i)
            romBox.addItem (juce::String (i), i + 1); // los textos los pone applyState según el modelo
        romBox.setTooltip (paramTooltip (koni.apvts, "opllInstrument"));
        romAttachment = std::make_unique<APVTS::ComboBoxAttachment> (koni.apvts, "opllInstrument", romBox);
        romMenu = std::make_unique<ParamMenu> (koni.apvts, "opllInstrument", romBox);
        addAndMakeVisible (romBox);
        placed.push_back ({ &romBox, { colD + 10, topY + 32, colDW - 20, 26 }, true });
        part ("opllInstrument", OplPart::Kind::romGrid, { colD + 10, topY + 64, colDW - 20, 100 }, true);
        volume = &trimmer ("opllVolume", colD + 40, topY + 174, 12, "VOL", true);
        sustain = &dip ("opllSustain", colD + 100, topY + 172, 120, "SUS", "slow release");
        romOverlay = &place (std::make_unique<OplOverlay>(), { colD, topY + 30, colDW, topH - 30 }, true);
        romOverlay->line1 = "OPLL / VRC7 ONLY";
        romOverlay->line2 = "ROM sounds of the YM2413";

        // ---- D abajo: LFO, paneo y AdLib Gold
        blocks.push_back ({ { colD, botY, colDW, botH }, u8 ("LFO \xc2\xb7 PAN \xc2\xb7 ADLIB GOLD") });
        deepAm = &dip ("oplDeepTremolo", colD + 12, botY + 32, colDW - 24, "DEEP AM", "4.8 dB (off: 1 dB)");
        deepVib = &dip ("oplDeepVibrato", colD + 12, botY + 74, colDW - 24, "DEEP VIB", "14 ct (off: 7 ct)");
        panLabel = text (colD + 12, botY + 132, 120, u8 ("PAN \xc2\xb7 C0h"));
        pan = &jumpers ("oplPan", { colD + 12, botY + 138, colDW - 24, 24 }, { "CENTER", "LEFT", "RIGHT", "ALT" });
        gold = &part ("oplGold", OplPart::Kind::tact, { colD + 12, botY + 174, 96, 28 }, true);
        gold->label = "GOLD";
        goldButton = &place (std::make_unique<OplButton>(), { colD + 116, botY + 174, colDW - 128, 28 }, true);
        goldButton->text = u8 ("GOLD\xe2\x80\xa6");
        goldButton->setTooltip ("AdLib Gold 1000 (OPL3 only): the card's TDA8425 output stage (bass, treble, stereo mode) and the SP2 "
                                "surround module (YM7128B), in a window of their own.");
        goldButton->onClick = [this] { if (onGold) onGold(); };

        // Los velos, por encima de los mandos de su bloque
        for (auto& op : opParts)
            op.overlay->toFront (false);
        rhythmOverlay->toFront (false);
        romOverlay->toFront (false);
    }

    //==========================================================================
    void paintBoard (juce::Graphics& g) const
    {
        using C = juce::Colour;
        const auto m = juce::jmax (0, current);
        const auto board = box ({ 0, 0, designW, designH - 20 });
        if (m >= 3)
        {
            // Carcasa del cartucho alrededor de la placa (MSX gris oscuro, Famicom marrón: color ilustrativo)
            g.setColour (m == 3 ? C (0xff3b3b40) : C (0xff5a4b3a));
            g.fillRoundedRectangle (getLocalBounds().toFloat(), 12.0f * s);
            g.setColour (OplLook::pcb (m));
            g.fillRoundedRectangle (box ({ 5, 3, designW - 10, designH - 24 }), 8.0f * s);
        }
        else
        {
            g.setColour (C (0xff121512));
            g.fillRect (getLocalBounds());
            g.setColour (OplLook::pcb (m));
            g.fillRoundedRectangle (board, 4.0f * s);
        }
        // Pistas con vías (patrón de 160 x 96 de la maqueta, blanco al 22 %)
        {
            juce::Graphics::ScopedSaveState state (g);
            g.reduceClipRegion (board.toNearestInt());
            for (float ty = 0.0f; ty < designH; ty += 96.0f)
                for (float tx = 0.0f; tx < designW; tx += 160.0f)
                {
                    const auto pt = [&] (float x, float y) { return juce::Point<float> ((tx + x) * sx, (ty + y) * sy); };
                    juce::Path p;
                    p.startNewSubPath (pt (0, 22)); p.lineTo (pt (62, 22)); p.lineTo (pt (84, 44)); p.lineTo (pt (160, 44));
                    p.startNewSubPath (pt (0, 70)); p.lineTo (pt (36, 70)); p.lineTo (pt (52, 86)); p.lineTo (pt (160, 86));
                    p.startNewSubPath (pt (104, 0)); p.lineTo (pt (104, 20));
                    p.startNewSubPath (pt (130, 44)); p.lineTo (pt (130, 96));
                    g.setColour (juce::Colours::white.withAlpha (0.22f));
                    g.strokePath (p, juce::PathStrokeType (1.6f * s));
                    for (auto v : { pt (62, 22), pt (104, 20), pt (130, 44), pt (36, 70) })
                    {
                        const auto via = juce::Rectangle<float> (6.0f * s, 6.0f * s).withCentre (v);
                        g.setColour (C (0xff0d2a1a));
                        g.fillEllipse (via);
                        g.setColour (OplLook::pad);
                        g.drawEllipse (via, 1.5f * s);
                    }
                }
        }
        // Conector de borde dorado y rótulos de la placa
        for (int i = 0; i < 36; ++i)
        {
            const auto r = box ({ 420.0f + (float) i * 21.0f, designH - 18.0f, 16.0f, 16.0f });
            g.setGradientFill (OplLook::vertical (C (0xfff6d98a), C (0xffb8862a), r));
            g.fillRoundedRectangle (r, 1.0f);
        }
        static const char* cards[] = { "8-BIT ISA SOUND CARD", "8-BIT ISA SOUND CARD", "16-BIT ISA SOUND CARD", "MSX FM CARTRIDGE", "FAMICOM CARTRIDGE" };
        static const char* names[] = { "OPL", "OPL2", "OPL3", "OPLL", "VRC7" };
        g.setFont (OplLook::font (11.0f * s));
        g.setColour (OplLook::silk2);
        g.drawText (cards[m], box ({ designW - 400, designH - 18, 390, 16 }), juce::Justification::centredRight, false);
        g.drawText (juce::String::fromUTF8 ("REV A  \xc2\xb7  KONISYNTH FM BOARD  \xc2\xb7  ") + names[m], box ({ 14, designH - 18, 390, 16 }),
                    juce::Justification::centredLeft, false);
    }

    void paintBlock (juce::Graphics& g, const Block& b) const
    {
        using namespace OplLook;
        const auto r = box (b.r);
        const auto rad = 3.0f * s;
        // Zona serigrafiada: máscara más oscura sobre un relleno de cobre rayado, contorno y esquinas en blanco
        g.setColour (juce::Colours::black.withAlpha (0.42f));
        g.fillRoundedRectangle (r, rad);
        {
            juce::Graphics::ScopedSaveState state (g);
            g.reduceClipRegion (r.toNearestInt());
            g.setColour (C (0xffc88a3a).withAlpha (0.12f));
            const auto step = 8.0f * s;
            for (float d = -r.getHeight(); d < r.getWidth(); d += step)
                g.drawLine (r.getX() + d, r.getBottom(), r.getX() + d + r.getHeight(), r.getY(), 1.0f);
        }
        g.setColour (silk.withAlpha (0.55f));
        g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
        g.setColour (silk);
        const auto l = 10.0f * s;
        const std::pair<juce::Point<float>, juce::Point<float>> corners[] = { { r.getTopLeft(), { 1, 1 } }, { r.getTopRight(), { -1, 1 } },
                                                                              { r.getBottomLeft(), { 1, -1 } }, { r.getBottomRight(), { -1, -1 } } };
        for (const auto& c : corners)
        {
            juce::Path p;
            p.startNewSubPath (c.first.x, c.first.y + c.second.y * l);
            p.lineTo (c.first);
            p.lineTo (c.first.x + c.second.x * l, c.first.y);
            g.strokePath (p, juce::PathStrokeType (2.0f * s));
        }
        if (b.add)
        {
            juce::Path p, d;
            p.addRoundedRectangle (r.reduced (3.0f * s), rad);
            const float dash[] = { 6.0f * s, 3.0f * s };
            juce::PathStrokeType (1.6f * s).createDashedStroke (d, p, dash, 2);
            g.setColour (cap);
            g.fillPath (d);
            silkText (g, "NOT ON THE ORIGINAL", { r.getX(), r.getY() + 7.0f * s, r.getWidth() - 10.0f * s, 12.0f * s }, juce::Justification::centredRight,
                      font (10.0f * s), cap);
        }
        if (b.op)
        {
            // Cabecera del operador: etiqueta blanca (modulador) o de cobre dorado (portadora), con sus registros
            const auto head = juce::Rectangle<float> (r.getX() + 4.0f * s, r.getY() + 4.0f * s, r.getWidth() - 8.0f * s, 22.0f * s);
            if (b.carrier)
                g.setGradientFill (vertical (C (0xfff0cf78), C (0xffc89a3a), head));
            else
                g.setColour (silk);
            g.fillRoundedRectangle (head, 2.0f * s);
            g.setColour (ink);
            g.setFont (font (13.0f * s));
            g.drawText (b.title, head.withTrimmedLeft (6.0f * s), juce::Justification::centredLeft, false);
            g.setFont (mono (10.5f * s));
            g.drawText (current >= 3 ? juce::String::fromUTF8 ("02h\xe2\x80\x93" "07h") : juce::String::fromUTF8 ("20h\xe2\x80\x93" "E0h"),
                        head.withTrimmedRight (6.0f * s), juce::Justification::centredRight, false);
            return;
        }
        if (b.title.isNotEmpty())
        {
            const auto f = font (13.0f * s);
            const auto tw = juce::GlyphArrangement::getStringWidth (f, b.title) + 14.0f * s;
            const auto tag = juce::Rectangle<float> (r.getX() + 6.0f * s, r.getY() + 6.0f * s, tw, 20.0f * s);
            g.setColour (silk);
            g.fillRoundedRectangle (tag, 2.0f * s);
            g.setColour (ink);
            g.setFont (f);
            g.drawText (b.title, tag, juce::Justification::centred, false);
        }
        auto reg = b.reg;
        if (&b == &blocks[rhythmBlock] && current >= 3)
            reg = "0Eh"; // el ritmo del YM2413 está en el registro 0Eh
        if (reg.isNotEmpty())
            silkText (g, reg, { r.getX(), r.getY() + 8.0f * s, r.getWidth() - 10.0f * s, 16.0f * s }, juce::Justification::centredRight, mono (11.0f * s), silk2);
    }

    void paintText (juce::Graphics& g, const Text& t) const
    {
        if (t.text.isEmpty())
            return;
        const auto r = box (t.r).withHeight (16.0f * s);
        if (t.style == tNote)
            OplLook::silkText (g, t.text, r, juce::Justification::centredLeft, OplLook::font (10.5f * s), OplLook::silk2);
        else
            OplLook::silkText (g, t.text, r, juce::Justification::centredLeft, OplLook::font (12.5f * s));
    }

    // Chip DIP de 28 patas con el nombre del modelo y su número de pieza: la "placa de nombre" de la tarjeta
    void paintNameplate (juce::Graphics& g) const
    {
        using C = juce::Colour;
        static const char* names[] = { "OPL", "OPL2", "OPL3", "OPLL", "VRC7" };
        static const char* parts[] = { "YAMAHA YM3526", "YAMAHA YM3812", "YAMAHA YMF262", "YAMAHA YM2413", "KONAMI VRC7" };
        static const char* years[] = { "1984", "1985", "1990", "1986", "1991" };
        const auto m = juce::jmax (0, current);
        const auto chip = box ({ colA + 12, topY + 12, colAW - 24, 40 });
        g.setColour (C (0xffc9ccd0));
        for (int k = 0; k < 14; ++k)
        {
            const auto px = chip.getX() + 8.0f * s + (float) k * (chip.getWidth() - 16.0f * s) / 13.0f;
            g.fillRect (px - 2.5f * s, chip.getY() - 4.0f * s, 5.0f * s, 5.0f * s);
            g.fillRect (px - 2.5f * s, chip.getBottom() - 1.0f * s, 5.0f * s, 5.0f * s);
        }
        g.setGradientFill (OplLook::vertical (C (0xff2a2a2a), C (0xff121212), chip));
        g.fillRoundedRectangle (chip, 2.0f * s);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (chip, 2.0f * s, 1.0f);
        juce::Path notch;
        notch.addCentredArc (chip.getX(), chip.getCentreY(), 6.0f * s, 6.0f * s, 0.0f, 0.0f, juce::MathConstants<float>::pi, true);
        g.setColour (C (0xff3a3a3a));
        g.fillPath (notch);
        g.setColour (C (0xffe6e6e6));
        g.setFont (OplLook::font (20.0f * s));
        g.drawText (names[m], chip.withTrimmedLeft (16.0f * s), juce::Justification::centredLeft, false);
        g.setColour (C (0xffa9a9a9));
        g.setFont (OplLook::font (10.0f * s));
        const auto half = chip.getHeight() * 0.5f;
        g.drawText (parts[m], chip.withTrimmedRight (10.0f * s).withHeight (half).translated (0.0f, 3.0f * s), juce::Justification::centredRight, false);
        g.drawText (years[m], chip.withTrimmedRight (10.0f * s).withTrimmedTop (half).translated (0.0f, -3.0f * s), juce::Justification::centredRight, false);
        g.setColour (OplLook::silk2);
        g.setFont (OplLook::mono (10.0f * s));
        g.drawText ("U1", box ({ colA + colAW - 60, topY + 62, 46, 12 }), juce::Justification::centredRight, false);
    }

    //==========================================================================
    float raw (const juce::String& id) const { return koni.apvts.getRawParameterValue (id)->load(); }
    int model() const { return juce::roundToInt (raw ("oplModel")); }
    float alpha (int group) const { return group >= 0 && group < 4 ? groupAlpha[(size_t) group] : 1.0f; }

    static void dim (juce::Component* c, bool d) { if (c != nullptr) c->setAlpha (d ? 0.35f : 1.0f); }

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        // oplModel: 0 OPL (YM3526), 1 OPL2, 2 OPL3, 3 OPLL, 4 VRC7
        const auto m = juce::jlimit (0, 4, model());
        const auto opl3 = m == 2, opll = m >= 3;
        const auto gm = opl3 && raw ("oplGm") > 0.5f;
        const auto four = opl3 && raw ("oplFourOp") > 0.5f && ! gm;
        const auto user = juce::roundToInt (raw ("opllInstrument")) == 0;
        const auto rhythm = opll ? raw ("opllRhythm") > 0.5f : raw ("oplRhythm") > 0.5f && ! gm;
        const auto state = m | ((int) gm << 3) | ((int) four << 4) | ((int) user << 5) | ((int) rhythm << 6);
        if (state != shownState || m != current)
        {
            current = m;
            shownState = state;
            applyState (m, gm, four, user, rhythm);
            repaint();
        }
        for (auto& pl : placed)
            if (auto* p = dynamic_cast<OplPart*> (pl.comp))
                p->refresh();
        for (auto& op : opParts) // envolvente: se repinta si cambian sus tasas
            if (const auto k = op.env->key(); k != op.envKey)
            {
                op.envKey = k;
                op.env->repaint();
            }
    }

    void applyState (int m, bool gm, bool four, bool user, bool rhythm)
    {
        const auto opl3 = m == 2, opll = m >= 3, vrc7 = m == 4;
        // Atenuados (35 %), como updateInert, y velos con el motivo:
        //  - OP1/OP2: con MULTI (GM) el banco pone los operadores; en el OPLL / VRC7, solo con el instrumento 0 (User)
        //  - OP3/OP4: solo OPL3 con 4-OP. OP2 del OPLL no tiene TL (su nivel es VOL)
        //  - ondas: OPL solo el seno, OPL2 las 4 primeras, OPLL / VRC7 las 2 primeras, OPL3 las 8
        const juce::uint32 waveDims = m == 0 ? 0xfeu : m == 1 ? 0xf0u : opll ? 0xfcu : 0u;
        for (int i = 0; i < 4; ++i)
        {
            auto& op = opParts[(size_t) i];
            juce::String why1, why2;
            if (gm)
            {
                why1 = "SET BY THE GM BANK";
                why2 = "MULTI is on";
            }
            else if (i >= 2 && ! four)
            {
                why1 = "OPL3 4-OP ONLY";
                why2 = "6 four-operator voices";
            }
            else if (opll && ! user)
            {
                why1 = "USER INSTRUMENT ONLY";
                why2 = "choose 0 User";
            }
            const auto off = why1.isNotEmpty();
            op.overlay->line1 = why1;
            op.overlay->line2 = why2;
            op.overlay->setVisible (off);
            op.overlay->repaint();
            groupAlpha[(size_t) i] = off ? 0.35f : 1.0f;
            for (auto* c : std::initializer_list<juce::Component*> { op.tl, op.mult, op.ksl, op.wave, op.env, op.envKnobs[0], op.envKnobs[1],
                                                                     op.envKnobs[2], op.envKnobs[3], op.flags[0], op.flags[1], op.flags[2], op.flags[3] })
                dim (c, off);
            if (! off && i == 1 && opll)
                dim (op.tl, true);
            op.wave->dims = waveDims;
            op.wave->repaint();
            op.tl->repaint(); // la nota (dB o = VOLUME) depende del modelo
        }
        // Algoritmo: 4 teselas con 4-OP; si no, FM / AM (el OPLL, siempre FM) y las de 4 operadores atenuadas
        for (int n = 0; n < 4; ++n)
        {
            auto* t = tiles[(size_t) n];
            t->four = four || n >= 2;
            t->tileName = four ? juce::String (n) : n == 0 ? juce::String ("FM") : n == 1 ? juce::String ("AM") : juce::String (n);
            dim (t, gm || (n >= 2 && ! four) || (opll && n == 1));
            t->repaint();
        }
        dim (fourDip, ! opl3 || gm);
        dim (feedback, gm);
        // Ritmo: el DIP del modelo; nivel de cada tambor solo en OPL / OPL2 / OPL3 con RHY; la VRC7 no tiene ritmo
        rhyOpl->setVisible (! opll);
        rhyOpll->setVisible (opll);
        dim (rhyOpl, gm);
        for (auto* d : drums)
            dim (d, opll || ! rhythm);
        texts[drumNote].text = opll ? "OPLL drums: fixed levels" : "drum levels: with RHY on";
        rhythmOverlay->setVisible (vrc7);
        // ROM: solo OPLL / VRC7; los sonidos de la VRC7 no tienen nombres oficiales (Engines/Opll.h)
        static const char* ym2413[] = { "User", "Violin", "Guitar", "Piano", "Flute", "Clarinet", "Oboe", "Trumpet", "Organ", "Horn",
                                        "Synthesizer", "Harpsichord", "Vibraphone", "Synth Bass", "Acoustic Bass", "Electric Guitar" };
        for (int i = 0; i < 16; ++i)
            romBox.changeItemText (i + 1, juce::String (i) + " " + (i == 0 || ! vrc7 ? juce::String (ym2413[i]) : "ROM patch " + juce::String (i)));
        romBox.setSelectedId (juce::roundToInt (raw ("opllInstrument")) + 1, juce::dontSendNotification); // refresca el texto visible
        romOverlay->setVisible (! opll);
        dim (volume, ! opll);
        dim (sustain, ! opll);
        // Driver: MULTI solo OPL3; salida fija en MONO en los chips mono
        dim (multiDip, ! opl3);
        outputJumpers->forced = opl3 ? -1 : 1;
        outputJumpers->dims = opl3 ? 0u : 1u;
        outputJumpers->repaint();
        texts[monoNote].text = opl3 ? juce::String() : juce::String ("mono chip: locked on MONO");
        static const char* info2[] = { "9 VOICES / MONO / SINE ONLY", "9 VOICES / MONO / 4 WAVES", "18 VOICES (6 x 4-OP) / STEREO",
                                       "9 VOICES / MONO / 15 ROM SOUNDS", "6 VOICES / MONO / 15 ROM SOUNDS" };
        texts[infoText].text = juce::String::fromUTF8 (opl3 ? "CLOCK 14.318 MHz \xc2\xb7 FS 49 716 Hz" : "CLOCK 3.58 MHz \xc2\xb7 FS 49 716 Hz");
        texts[infoText + 1].text = info2[m];
        // LFO: profundidades fijas en el OPLL; paneo solo OPL3 sin GM; AdLib Gold solo OPL3
        dim (deepAm, opll);
        dim (deepVib, opll);
        dim (pan, ! opl3 || gm);
        texts[panLabel].group = -1;
        dim (gold, ! opl3);
        dim (goldButton, ! opl3);
    }

    struct OpParts
    {
        OplPart* tl = nullptr; OplPart* mult = nullptr; OplPart* ksl = nullptr; OplPart* wave = nullptr;
        OplEnvView* env = nullptr; int envKey = -1;
        std::array<OplPart*, 4> envKnobs {}, flags {};
        OplOverlay* overlay = nullptr;
    };

    KoniSynthProcessor& koni;
    std::vector<std::unique_ptr<juce::Component>> owned;
    std::vector<Placed> placed;
    std::vector<Block> blocks;
    std::vector<Text> texts;
    std::array<OpParts, 4> opParts {};
    std::array<OplPart*, 4> tiles {};
    std::array<OplPart*, 5> drums {};
    std::array<float, 4> groupAlpha { 1.0f, 1.0f, 1.0f, 1.0f };
    OplPart* multiDip = nullptr; OplPart* outputJumpers = nullptr; OplPart* fourDip = nullptr; OplPart* feedback = nullptr;
    OplPart* rhyOpl = nullptr; OplPart* rhyOpll = nullptr; OplPart* volume = nullptr; OplPart* sustain = nullptr;
    OplPart* deepAm = nullptr; OplPart* deepVib = nullptr; OplPart* pan = nullptr; OplPart* gold = nullptr;
    OplButton* goldButton = nullptr;
    OplOverlay* rhythmOverlay = nullptr; OplOverlay* romOverlay = nullptr;
    size_t infoText = 0, monoNote = 0, drumNote = 0, panLabel = 0, rhythmBlock = 0;
    SortableComboBox modelBox, romBox;
    std::unique_ptr<APVTS::ComboBoxAttachment> modelAttachment, romAttachment; // tras los combos: mueren antes
    std::unique_ptr<ParamMenu> modelMenu, romMenu;
    int current = -1, shownState = -1;
    float sx = 1.0f, sy = 1.0f, s = 1.0f;
};
