// Se incluye desde KoniSynth.cpp, tras UI/Mt32Panel.h y antes de UI/Editor.h, dentro de la misma unidad de compilación;
// usa las declaraciones previas (JUCE, Params, ChipPanel: ChipLook, RackSurface, WheelGate, ParamMenu, VlLook, PvLook,
// Widgets: SortableComboBox). No es una cabecera independiente.
#pragma once

//==============================================================================
// Panel del motor OPL dibujado como el hardware que llevaba el chip (maqueta aprobada: User/OPL/Panel/mockup-rack.html y su
// generador gen_mockup.py, de donde salen todas las coordenadas). Diseño de 1600 x 470 px por modelo:
//  - OPL / OPL2: tarjeta ISA de 8 bits (YM3526 o YM3812 + DAC YM3014).
//  - OPL3: tarjeta ISA de 16 bits (YMF262) con la etapa de la AdLib Gold como placa hija.
//  - OPLL: cartucho MSX (YM2413). VRC7: cartucho Famicom (Konami VRC7).
// Los registros del chip son piezas de la placa, y cada pieza es un mando: trimmers azules para niveles (TL 0-63, dB),
// conmutadores hexadecimales para los campos de 4 bits (MULT, AR, DR, SL, RR, VOL), DIP para los bits, puentes (jumpers)
// para las elecciones. Junto a cada uno, el registro que escribe. Recuadro discontinuo ámbar: no está en el original. El
// diálogo Operators... (cabecera de la sección) se conserva: los mismos parámetros en una ventana aparte.
// Colores fijos: no siguen el skin.

namespace OplLook
{
    using C = juce::Colour;
    inline const C silk { 0xfff4f1e4 }, silkS { 0xffdfe9df }, val { 0xffffe9a8 }, add { 0xffffc844 }, pcb1 { 0xff1f6442 },
                   pcb2 { 0xff174f33 }, trace { 0xff2f8457 }, carrier { 0xff2b7aa3 }, modulator { 0xff0f3b26 };

    enum Style { sSilk, sSilkH, sSilkS, sTiny, sVal, sChipT, sChipS, sXtal, sBrk, sBrkS, sAddT };

    inline juce::Font font (Style st, float s, float big = 0.0f)
    {
        switch (st)
        {
            case sSilkH: return ChipLook::font (14.0f * s);
            case sSilkS: return ChipLook::font (12.0f * s);
            case sTiny:  return ChipLook::font (11.0f * s);
            case sVal:   return ChipLook::mono (13.0f * s);
            case sChipT: return ChipLook::font ((big > 0.0f ? big : 17.0f) * s);
            case sChipS: return ChipLook::font (12.0f * s);
            case sXtal:  return ChipLook::font (12.0f * s);
            case sBrk:   return ChipLook::font (12.0f * s);
            case sBrkS:  return ChipLook::font (11.0f * s);
            case sAddT:  return ChipLook::font (11.0f * s);
            case sSilk:  default: return ChipLook::font (13.0f * s);
        }
    }
    inline C colour (Style st)
    {
        switch (st)
        {
            case sSilkS: return silkS;
            case sVal:   return val;
            case sChipT: return C (0xffd6d6d6);
            case sChipS: return C (0xffa8a8a8);
            case sXtal:  return C (0xff222222);
            case sBrk:   return C (0xff222222);
            case sBrkS:  return C (0xff333333);
            case sAddT:  return add;
            default:     return silk;
        }
    }
    // Texto con la línea base en 'baseline' (px); just: izquierda, centro o derecha respecto de x
    inline void text (juce::Graphics& g, const juce::String& t, float x, float baseline, Style st, float s, juce::Justification just,
                      float big = 0.0f)
    {
        const auto f = font (st, s, big);
        g.setFont (f);
        g.setColour (colour (st));
        const auto w = juce::GlyphArrangement::getStringWidth (f, t) + 4.0f;
        const auto left = just == juce::Justification::centred ? x - 0.5f * w : just == juce::Justification::right ? x - w : x;
        const auto top = baseline - f.getAscent();
        g.drawText (t, juce::Rectangle<float> (left, top, w, f.getHeight()), just == juce::Justification::right ? juce::Justification::centredRight
                                                                               : just == juce::Justification::centred ? juce::Justification::centred
                                                                                                                       : juce::Justification::centredLeft, false);
    }
    // Icono de forma de onda del OPL (E0h): 0 seno, 1 medio seno, 2 seno rectificado, 3 cuarto de seno, 4 alterno, 5 camello,
    // 6 cuadrada, 7 sierra logarítmica (en el chip, exponencial)
    inline void wave (juce::Graphics& g, float cx, float cy, int wf, float w, float s)
    {
        w = juce::jmin (w, 30.0f * s);
        const auto h = 7.0f * s;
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
            const juce::Point<float> q (cx - 0.5f * w + w * t, cy - v * h);
            if (k == 0) p.startNewSubPath (q); else p.lineTo (q);
        }
        g.setColour (C (0xff7fb795));
        g.drawLine (cx - 0.5f * w, cy, cx + 0.5f * w, cy, 0.6f * s);
        g.setColour (silk);
        g.strokePath (p, juce::PathStrokeType (1.6f * s));
    }
    // Par de pines de un puente; con caperuza si es la opción elegida
    inline void pins (juce::Graphics& g, float cx, float y, bool on, bool horizontal, float s)
    {
        if (horizontal)
        {
            g.setColour (C (0xff1a1a1a));
            g.fillRect (cx - 12.0f * s, y - 6.0f * s, 24.0f * s, 12.0f * s);
            g.setColour (C (0xffd9ac4a));
            for (auto dx : { -6.0f, 6.0f })
                g.fillRect (cx + (dx - 3.0f) * s, y - 3.0f * s, 6.0f * s, 6.0f * s);
            if (on)
            {
                const auto cap = juce::Rectangle<float> (cx - 12.0f * s, y - 7.0f * s, 24.0f * s, 14.0f * s);
                g.setColour (C (0xff0b0b0b));
                g.fillRoundedRectangle (cap, 2.0f * s);
                g.setColour (add);
                g.drawRoundedRectangle (cap, 2.0f * s, 1.5f * s);
            }
            return;
        }
        g.setColour (C (0xff1a1a1a));
        g.fillRect (cx - 6.0f * s, y, 12.0f * s, 24.0f * s);
        g.setColour (C (0xffd9ac4a));
        for (auto dy : { 6.0f, 18.0f })
            g.fillRect (cx - 3.0f * s, y + (dy - 3.0f) * s, 6.0f * s, 6.0f * s);
        if (on)
        {
            const auto cap = juce::Rectangle<float> (cx - 7.0f * s, y - 1.0f * s, 14.0f * s, 26.0f * s);
            g.setColour (C (0xff0b0b0b));
            g.fillRoundedRectangle (cap, 2.0f * s);
            g.setColour (add);
            g.drawRoundedRectangle (cap, 2.0f * s, 1.5f * s);
        }
    }
}

//==============================================================================
// Pieza de la placa ligada a un parámetro. Se dibuja en píxeles: los tamaños con la escala s; las filas (puentes) reparten
// sus opciones a lo ancho del componente
struct OplPart : juce::Component, juce::SettableTooltipClient
{
    enum class Kind { trimmer, hex, dip, jumpers, jumperList, tile, slide, inst };

    OplPart (KoniSynthProcessor& p, const juce::String& id, Kind k, const juce::String& extraTip = {})
        : kind (k), param (p.apvts.getParameter (id))
    {
        jassert (param != nullptr);
        menu = std::make_unique<ParamMenu> (p.apvts, id, *this);
        if (kind == Kind::trimmer || kind == Kind::hex)
            WheelGate::enable (*this);
        setTooltip (paramTooltip (p.apvts, id) + extraTip);
        if (kind != Kind::trimmer && kind != Kind::hex && kind != Kind::slide)
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    Kind kind;
    juce::RangedAudioParameter* param;
    std::unique_ptr<ParamMenu> menu;
    float s = 1.0f;
    // trimmer / hex: radio (diseño), posiciones - 1, rótulo y valor (inline: rótulo a la izquierda y valor a la derecha;
    // valueRight: valor a la derecha del mando)
    float r = 18.0f;
    int maxv = 15;
    juce::String label;
    std::function<juce::String()> valueText;
    bool inlineText = false, valueRight = false;
    // dip: rótulo y subrótulo debajo (sin rótulo: el panel escribe el texto al lado)
    juce::String sub;
    // jumpers / jumperList: opciones, icono de onda por opción (o ninguno), las que se atenúan (OPL: solo el seno), la que va
    // en recuadro discontinuo (añadida), letra pequeña, alto de fila de la lista
    juce::StringArray items;
    bool waveIcons = false, smallText = false;
    int dimFrom = 99, dashedItem = -1;
    float rowH = 18.0f;
    // tile / inst: valor que representa; tile de 4 operadores
    int value = 0;
    bool four = false;
    bool locked = false; // slide: fija (OPL2 / OPLL son mono)

    int index() const { return PvLook::index (*param); }
    float frac() const { return param->getValue(); }

    void setIndex (int i)
    {
        const auto n = juce::jmax (2, param->getNumSteps());
        VlLook::setGesture (*param, (float) juce::jlimit (0, n - 1, i) / (float) (n - 1));
    }

    void paint (juce::Graphics& g) override
    {
        using namespace OplLook;
        const auto b = getLocalBounds().toFloat();
        const auto armed = WheelGate::armed (*this);
        switch (kind)
        {
            case Kind::trimmer:
            case Kind::hex:
            {
                const auto cx = valueRight ? (r + 8.0f) * s : inlineText ? (r + 10.0f) * s : b.getCentreX();
                const auto cy = (r + 6.0f) * s;
                const auto c = juce::Point<float> (cx, cy);
                if (kind == Kind::trimmer)
                {
                    const auto sq = juce::Rectangle<float> (2.0f * (r + 4.0f) * s, 2.0f * (r + 4.0f) * s).withCentre (c);
                    g.setColour (C (0xff2d62b8));
                    g.fillRoundedRectangle (sq, 3.0f * s);
                    g.setColour (armed ? add : C (0xff163a75));
                    g.drawRoundedRectangle (sq, 3.0f * s, armed ? 2.0f * s : 1.0f);
                    const auto dial = juce::Rectangle<float> (2.0f * r * s, 2.0f * r * s).withCentre (c);
                    g.setColour (C (0xffe9eef5));
                    g.fillEllipse (dial);
                    g.setColour (C (0xff9aa6b6));
                    g.drawEllipse (dial, 1.0f);
                    const auto a = juce::degreesToRadians (-225.0f + 270.0f * frac());
                    const juce::Point<float> d (std::cos (a) * (r - 4.0f) * s, std::sin (a) * (r - 4.0f) * s);
                    g.setColour (C (0xff333333));
                    g.drawLine (juce::Line<float> (c - d, c + d), 3.0f * s);
                    g.setColour (C (0xffdd3333));
                    g.fillEllipse (juce::Rectangle<float> (5.0f * s, 5.0f * s).withCentre (c + d));
                }
                else
                {
                    const auto sq = juce::Rectangle<float> (2.0f * (r + 5.0f) * s, 2.0f * (r + 5.0f) * s).withCentre (c);
                    g.setColour (C (0xff1b1b1b));
                    g.fillRoundedRectangle (sq, 2.0f * s);
                    g.setColour (armed ? add : juce::Colours::black);
                    g.drawRoundedRectangle (sq, 2.0f * s, armed ? 2.0f * s : 1.0f);
                    const auto dial = juce::Rectangle<float> (2.0f * r * s, 2.0f * r * s).withCentre (c);
                    g.setColour (C (0xff3b3b3b));
                    g.fillEllipse (dial);
                    g.setColour (C (0xff5a5a5a));
                    g.drawEllipse (dial, 1.0f);
                    g.setColour (C (0xff888888));
                    for (int k = 0; k <= maxv; ++k)
                    {
                        const auto a = juce::degreesToRadians (-240.0f + 300.0f * (float) k / (float) maxv);
                        const juce::Point<float> u (std::cos (a), std::sin (a));
                        g.drawLine (juce::Line<float> (c + u * (r - 1.0f) * s, c + u * (r + 3.0f) * s), 1.0f);
                    }
                    const auto v = index();
                    const auto a = juce::degreesToRadians (-240.0f + 300.0f * (float) v / (float) maxv);
                    g.setColour (juce::Colours::white);
                    g.drawLine (juce::Line<float> (c, c + juce::Point<float> (std::cos (a), std::sin (a)) * (r - 3.0f) * s), 3.5f * s);
                    g.fillEllipse (juce::Rectangle<float> (6.0f * s, 6.0f * s).withCentre (c));
                }
                const auto vt = valueText ? valueText() : kind == Kind::hex ? hexText (index()) : param->getCurrentValueAsText();
                if (inlineText)
                {
                    text (g, label, cx - (r + 6.0f) * s, cy + (r + 20.0f) * s, sSilk, s, juce::Justification::left);
                    text (g, vt, cx + (r + 30.0f) * s, cy + (r + 20.0f) * s, sVal, s, juce::Justification::left);
                }
                else
                {
                    if (label.isNotEmpty())
                        text (g, label, cx, cy + (r + 20.0f) * s, sSilk, s, juce::Justification::centred);
                    if (valueRight)
                        text (g, vt, cx + (r + 8.0f) * s, cy + 5.0f * s, sVal, s, juce::Justification::left);
                    else if (vt.isNotEmpty())
                        text (g, vt, cx, cy + (r + 36.0f) * s, sVal, s, juce::Justification::centred);
                }
                break;
            }
            case Kind::dip:
            {
                // La ranura y la tecla; el bloque rojo lo pinta el panel
                const auto cx = b.getCentreX();
                const auto on = frac() > 0.5f;
                g.setColour (C (0xff6d1512));
                g.fillRoundedRectangle (cx - 9.0f * s, 5.0f * s, 18.0f * s, 28.0f * s, 1.0f * s);
                g.setColour (C (0xfff3f3f3));
                g.fillRoundedRectangle (cx - 8.0f * s, (on ? 6.0f : 19.0f) * s, 16.0f * s, 13.0f * s, 1.0f * s);
                if (label.isNotEmpty())
                    text (g, label, cx, 55.0f * s, sSilk, s, juce::Justification::centred);
                if (sub.isNotEmpty())
                    text (g, sub, cx, 70.0f * s, sSilkS, s, juce::Justification::centred);
                break;
            }
            case Kind::jumpers:
            {
                const auto n = items.size();
                const auto pitch = b.getWidth() / (float) juce::jmax (1, n);
                const auto sel = index();
                for (int i = 0; i < n; ++i)
                {
                    const auto cx = pitch * ((float) i + 0.5f);
                    juce::Graphics::ScopedSaveState state (g);
                    if (i >= dimFrom)
                        g.setOpacity (0.35f);
                    auto py = 2.0f * s;
                    if (waveIcons)
                    {
                        wave (g, cx, 10.0f * s, i, pitch * 0.75f, s); // hueco entre iconos vecinos (OPL3: 8 en 196 px)
                        py = 22.0f * s;
                    }
                    pins (g, cx, py, i == sel, false, s);
                    text (g, items[i], cx, py + 40.0f * s, smallText ? sSilkS : sSilk, s, juce::Justification::centred);
                }
                break;
            }
            case Kind::jumperList:
            {
                const auto sel = index();
                for (int i = 0; i < items.size(); ++i)
                {
                    const auto yy = 9.0f * s + rowH * s * (float) i;
                    pins (g, 14.0f * s, yy, i == sel, true, s);
                    text (g, items[i], 32.0f * s, yy + 5.0f * s, sSilk, s, juce::Justification::left);
                    if (i == dashedItem)
                    {
                        juce::Path p, d;
                        p.addRoundedRectangle (0.5f, yy - 9.0f * s, b.getWidth() - 1.0f, 18.0f * s, 2.0f * s);
                        const float dash[] = { 6.0f * s, 3.0f * s };
                        juce::PathStrokeType (1.4f * s).createDashedStroke (d, p, dash, 2);
                        g.setColour (add);
                        g.fillPath (d);
                    }
                }
                break;
            }
            case Kind::tile:
            {
                // Tesela de conexión (2 operadores: 0 FM, 1 AM) o algoritmo (4 operadores: 0-3): los operadores en serie
                // por fila y las filas sumadas a la derecha
                const auto sel = index() == value;
                const auto t = b.reduced (0.5f);
                g.setColour (sel ? C (0xff245f40) : C (0xff174a31));
                g.fillRoundedRectangle (t, 3.0f * s);
                g.setColour (sel ? add : C (0xff4f8c69));
                g.drawRoundedRectangle (t, 3.0f * s, 1.0f);
                pins (g, 12.0f * s, 5.0f * s, sel, false, s);
                if (four)
                    text (g, juce::String (value), 12.0f * s, 48.0f * s, sSilk, s, juce::Justification::centred);
                else
                    text (g, value == 0 ? "0 FM" : "1 AM", 6.0f * s, b.getHeight() - 8.0f * s, sSilk, s, juce::Justification::left);
                static const std::vector<std::vector<int>> four0 { { 1, 2, 3, 4 } }, four1 { { 1, 2 }, { 3, 4 } }, four2 { { 1 }, { 2, 3, 4 } },
                                                           four3 { { 1 }, { 2, 3 }, { 4 } }, two0 { { 1, 2 } }, two1 { { 1 }, { 2 } };
                const auto& chains = four ? (value == 0 ? four0 : value == 1 ? four1 : value == 2 ? four2 : four3) : (value == 0 ? two0 : two1);
                const auto bw = 14.0f * s, gap = 3.0f * s, ox = 24.0f * s, h = b.getHeight();
                const auto rowh = (h - 6.0f * s) / (float) chains.size();
                const auto right = b.getWidth() - 7.0f * s;
                g.setFont (font (sTiny, s));
                for (size_t row = 0; row < chains.size(); ++row)
                {
                    const auto yy = 3.0f * s + rowh * (float) row + (rowh - 15.0f * s) * 0.5f;
                    const auto& ch = chains[row];
                    for (size_t i = 0; i < ch.size(); ++i)
                    {
                        const auto bx = ox + (float) i * (bw + gap);
                        g.setColour (C (0xff0d2a1b));
                        g.fillRect (bx, yy, bw, 15.0f * s);
                        g.setColour (silk);
                        g.drawRect (bx, yy, bw, 15.0f * s, 1.0f);
                        g.drawText (juce::String (ch[i]), juce::Rectangle<float> (bx, yy, bw, 15.0f * s), juce::Justification::centred, false);
                        if (i > 0)
                            g.drawLine (bx - gap, yy + 7.5f * s, bx, yy + 7.5f * s, 1.2f * s);
                    }
                    const auto ex = ox + (float) ch.size() * (bw + gap) - gap;
                    g.setColour (silk);
                    g.drawLine (ex, yy + 7.5f * s, right, yy + 7.5f * s, 1.2f * s);
                }
                g.drawLine (right, 8.0f * s, right, h - 6.0f * s, 1.2f * s);
                break;
            }
            case Kind::slide:
            {
                const auto right = ! locked && index() == 1; // fija: a la izquierda (OPL2 / OPLL, mono)
                g.setColour (C (0xff111111));
                g.fillRoundedRectangle (b, 3.0f * s);
                g.setColour (juce::Colours::black);
                g.drawRoundedRectangle (b, 3.0f * s, 1.0f);
                const auto half = 0.5f * b.getWidth();
                g.setColour (locked ? C (0xff777777) : C (0xffe8e8e8));
                g.fillRoundedRectangle ((right ? half : 2.0f * s), 2.0f * s, half - 2.0f * s, b.getHeight() - 4.0f * s, 2.0f * s);
                break;
            }
            case Kind::inst:
            {
                const auto sel = index() == value;
                const auto t = b.reduced (0.5f);
                g.setColour (sel ? C (0xff2a6a48) : C (0xff164a30));
                g.fillRoundedRectangle (t, 3.0f * s);
                g.setColour (sel ? add : C (0xff3f7d5a));
                g.drawRoundedRectangle (t, 3.0f * s, 1.0f);
                // LED de función: rojo = el instrumento elegido
                const auto led = juce::Rectangle<float> (12.0f * s, 12.0f * s).withCentre ({ 16.0f * s, b.getCentreY() });
                g.setColour (sel ? C (0xffff4a3a) : C (0xff4a1612));
                g.fillEllipse (led);
                g.setColour (juce::Colours::black);
                g.drawEllipse (led, 1.0f);
                text (g, label, 30.0f * s, b.getCentreY() + 5.0f * s, sel ? sSilkH : sSilk, s, juce::Justification::left);
                break;
            }
        }
    }

    static juce::String hexText (int v) { return v > 9 ? juce::String::toHexString (v).toUpperCase() + " (" + juce::String (v) + ")" : juce::String (v); }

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
        switch (kind)
        {
            case Kind::dip:   VlLook::setGesture (*param, frac() > 0.5f ? 0.0f : 1.0f); return;
            case Kind::tile:
            case Kind::inst:  setIndex (value); return;
            case Kind::slide: if (! locked) setIndex (1 - index()); return;
            case Kind::jumpers:
            {
                const auto n = juce::jmax (1, items.size());
                const auto i = juce::jlimit (0, n - 1, (int) (e.position.x / ((float) getWidth() / (float) n)));
                if (i < dimFrom)
                    setIndex (i);
                return;
            }
            case Kind::jumperList:
                setIndex (juce::jlimit (0, items.size() - 1, (int) ((e.position.y) / (rowH * s))));
                return;
            case Kind::trimmer:
            case Kind::hex:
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
        if (kind == Kind::trimmer || kind == Kind::hex)
            menu->askValue (*param, *this);
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if ((kind != Kind::trimmer && kind != Kind::hex) || ! WheelGate::armed (*this) || w.deltaY == 0.0f)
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
class OplBoardPanel : public juce::Component, public RackSurface, private juce::Timer
{
public:
    static constexpr float designW = 1600.0f, designH = 470.0f;
    enum Board { isa8, isa16, msx, famicom };

    explicit OplBoardPanel (KoniSynthProcessor& p) : koni (p)
    {
        for (int b = 0; b < 4; ++b)
        {
            current = b;
            switch (b)
            {
                case isa8:    buildOpl2(); break;
                case isa16:   buildOpl3(); break;
                case msx:     buildOpll (false); break;
                case famicom: buildOpll (true); break;
                default: break;
            }
        }
        // MODEL: desplegable por año del chip (como antes en la cabecera); el índice del parámetro no cambia. Nombres cortos
        // (el número de pieza va serigrafiado en el chip) para dejar sitio a OPERATORS... en el mismo recuadro
        modelBox.addItemList ({ "OPL 1984", "OPL2 1985", "OPL3 1990", "OPLL 1986", "VRC7 1991" }, 1);
        modelBox.displayOrder = { 0, 1, 3, 2, 4 };
        modelBox.setTooltip (paramTooltip (koni.apvts, "oplModel") + " Not on the original.");
        modelAttachment = std::make_unique<APVTS::ComboBoxAttachment> (koni.apvts, "oplModel", modelBox);
        modelMenu = std::make_unique<ParamMenu> (koni.apvts, "oplModel", modelBox);
        modelBox.getProperties().set ("phosphor", true);
        addAndMakeVisible (modelBox);
        // El diálogo Operators... (OplPanel) se conserva: los mismos parámetros en una ventana aparte
        operatorsButton.text = juce::String::fromUTF8 ("OPERATORS\xe2\x80\xa6");
        operatorsButton.setTooltip ("Open the OPL editor: the operators with the chip's own registers, in a window of their own. Not on the original.");
        operatorsButton.onClick = [this] { if (onOperators) onOperators(); };
        addAndMakeVisible (operatorsButton);
        current = -1;
        timerCallback();
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        using namespace OplLook;
        const auto board = current;
        paintBoard (g, board);
        for (const auto& d : decos)
        {
            if (d.board != board)
                continue;
            juce::Graphics::ScopedSaveState state (g);
            const auto alpha = groupAlpha (d.group);
            if (alpha < 1.0f)
                g.setOpacity (alpha);
            const auto r = box (d.x, d.y, d.w, d.h);
            switch (d.kind)
            {
                case Deco::text:
                    OplLook::text (g, d.str, d.x * sx, d.y * sy, d.style, s, d.just, d.big);
                    break;
                case Deco::rect:
                    g.setColour (d.fill);
                    g.fillRoundedRectangle (r, d.radius * s);
                    if (! d.stroke.isTransparent())
                    {
                        g.setColour (d.stroke);
                        g.drawRoundedRectangle (r, d.radius * s, d.strokeW * s);
                    }
                    break;
                case Deco::dashed:
                {
                    juce::Path p, dp;
                    p.addRoundedRectangle (r, 4.0f * s);
                    const float dash[] = { 6.0f * s, 3.0f * s };
                    juce::PathStrokeType (1.4f * s).createDashedStroke (dp, p, dash, 2);
                    g.setColour (add);
                    g.fillPath (dp);
                    break;
                }
                case Deco::chip:
                    paintChip (g, r, d);
                    break;
                case Deco::crystal:
                    g.setGradientFill (juce::ColourGradient (C (0xffe6e8ea), 0.0f, r.getY(), C (0xffa7abb0), 0.0f, r.getBottom(), false));
                    g.fillRoundedRectangle (r, 0.5f * r.getHeight());
                    g.setColour (C (0xff777777));
                    g.drawRoundedRectangle (r, 0.5f * r.getHeight(), 1.0f);
                    OplLook::text (g, d.str, r.getCentreX(), r.getCentreY() + 4.5f * s, sXtal, s, juce::Justification::centred);
                    break;
                case Deco::line:
                    g.setColour (d.stroke);
                    g.drawLine (d.x * sx, d.y * sy, d.w * sx, d.h * sy, d.strokeW * s);
                    break;
            }
        }
    }

    void resized() override
    {
        sx = (float) getWidth() / designW;
        sy = (float) getHeight() / designH;
        s = juce::jmin (sx, sy);
        for (size_t i = 0; i < parts.size(); ++i)
        {
            const auto& pl = places[i];
            parts[i]->s = s;
            // Filas (puentes, teselas, botones): se estiran con el panel; mandos redondos: tamaño con s, centrados en su sitio
            parts[i]->setBounds (pl.stretch ? box (pl.x, pl.y, pl.w, pl.h).toNearestInt() : scaled (pl.x, pl.y, pl.w, pl.h));
        }
        const auto& mb = modelAt[(size_t) juce::jmax (0, current)];
        const auto bw = 96.0f; // OPERATORS... a la derecha del modelo
        modelBox.setBounds (box (mb.getX() + 8.0f, mb.getY() + 22.0f, mb.getWidth() - 22.0f - bw, 28.0f).toNearestInt());
        operatorsButton.s = s;
        operatorsButton.setBounds (box (mb.getRight() - 8.0f - bw, mb.getY() + 23.0f, bw, 26.0f).toNearestInt());
    }

    std::function<void()> onOperators; // lo pone el editor: Operators...

    // Fondo sin función (arrastrar desplaza el rack): todo lo que no es un mando
    bool inertAt (juce::Point<int>) const override { return true; }

private:
    struct Place { float x, y, w, h; bool stretch; };
    struct Deco
    {
        enum Kind { text, rect, dashed, chip, crystal, line } kind;
        int board, group;
        float x, y, w, h;
        juce::String str, sub; // texto (y subtítulo del chip)
        OplLook::Style style = OplLook::sSilk;
        juce::Justification just = juce::Justification::left;
        juce::Colour fill, stroke;
        float radius = 3.0f, strokeW = 1.0f, big = 0.0f;
        int pins = 0;
    };

    // Grupos que se atenúan juntos (piezas y serigrafía): operadores 1-4, instrumento de usuario, ritmo, efectos del OPL3
    enum Group { none, op1, op2, op3, op4, rhythmTl, opl3Shared };

    juce::Rectangle<float> box (float x, float y, float w, float h) const { return { x * sx, y * sy, w * sx, h * sy }; }
    juce::Rectangle<int> scaled (float x, float y, float w, float h) const
    {
        const auto c = juce::Point<float> ((x + 0.5f * w) * sx, (y + 0.5f * h) * sy);
        return juce::Rectangle<float> (w * s, h * s).withCentre (c).toNearestInt();
    }

    //==========================================================================
    // Construcción (coordenadas de gen_mockup.py)
    OplPart& part (const juce::String& id, OplPart::Kind k, float x, float y, float w, float h, bool stretch, int group = none,
                   const juce::String& extraTip = {})
    {
        auto& p = *parts.emplace_back (std::make_unique<OplPart> (koni, id, k, extraTip));
        places.push_back ({ x, y, w, h, stretch });
        boards.push_back (current);
        groups.push_back (group);
        addChildComponent (p);
        return p;
    }
    void deco (Deco d) { d.board = current; decos.push_back (std::move (d)); }
    void txt (float x, float y, const juce::String& t, OplLook::Style st = OplLook::sSilk, juce::Justification j = juce::Justification::left,
              int group = none, float big = 0.0f)
    {
        Deco d { Deco::text, 0, group, x, y, 0, 0, t };
        d.style = st;
        d.just = j;
        d.big = big;
        deco (std::move (d));
    }
    void rect (float x, float y, float w, float h, juce::Colour fill, juce::Colour stroke = {}, float radius = 3.0f, int group = none, float strokeW = 1.0f)
    {
        Deco d { Deco::rect, 0, group, x, y, w, h };
        d.fill = fill;
        d.stroke = stroke;
        d.radius = radius;
        d.strokeW = strokeW;
        deco (std::move (d));
    }
    void line (float x1, float y1, float x2, float y2, juce::Colour c, float w = 1.2f, int group = none)
    {
        Deco d { Deco::line, 0, group, x1, y1, x2, y2 };
        d.stroke = c;
        d.strokeW = w;
        deco (std::move (d));
    }
    void frame (float x, float y, float w, float h, const juce::String& title = {}, int group = none)
    {
        rect (x, y, w, h, juce::Colours::transparentBlack, OplLook::silk.withAlpha (0.55f), 3.0f, group, 1.2f);
        if (title.isNotEmpty())
            txt (x + 8, y + 18, title, OplLook::sSilkH, juce::Justification::left, group);
    }
    void addBox (float x, float y, float w, float h, const juce::StringArray& tag = { "NOT ON THE ORIGINAL" })
    {
        deco ({ Deco::dashed, 0, none, x, y, w, h });
        for (int k = 0; k < tag.size(); ++k)
            txt (x + 6, y + 14 + 13.0f * (float) k, tag[k], OplLook::sAddT);
    }
    void chip (float x, float y, float w, float h, int npins, const juce::String& name, const juce::String& sub = {}, float big = 17.0f)
    {
        Deco d { Deco::chip, 0, none, x, y, w, h, name, sub };
        d.pins = npins;
        d.big = big;
        deco (std::move (d));
    }
    void crystal (float x, float y, float w, float h, const juce::String& t) { deco ({ Deco::crystal, 0, none, x, y, w, h, t }); }
    void modelBox_ (float x, float y, float w)
    {
        addBox (x, y, w, 58, { juce::String::fromUTF8 ("NOT ON THE ORIGINAL \xc2\xb7 MODEL \xc2\xb7 EDITOR") });
        modelAt[(size_t) current] = { x, y, w, 58 };
    }

    // Trimmer (TL 0-63 o dB): rectángulo del componente según el rótulo y el valor
    OplPart& trimmer (const juce::String& id, float cx, float cy, const juce::String& label, float r, int group = none, bool valueRight = false,
                      std::function<juce::String()> value = {})
    {
        const auto w = valueRight ? 2.0f * r + 70.0f : juce::jmax (2.0f * r + 12.0f, 130.0f);
        const auto x = valueRight ? cx - r - 8.0f : cx - 0.5f * w;
        auto& p = part (id, OplPart::Kind::trimmer, x, cy - r - 6.0f, w, 2.0f * r + 46.0f, false, group);
        p.r = r;
        p.label = label;
        p.valueRight = valueRight;
        p.valueText = std::move (value);
        return p;
    }
    OplPart& hex (const juce::String& id, float cx, float cy, const juce::String& label, int maxv, float r, int group = none, bool inlineText = false)
    {
        const auto w = inlineText ? 2.0f * r + 110.0f : juce::jmax (2.0f * r + 14.0f, 70.0f);
        const auto x = inlineText ? cx - r - 10.0f : cx - 0.5f * w;
        auto& p = part (id, OplPart::Kind::hex, x, cy - r - 6.0f, w, 2.0f * r + 46.0f, false, group);
        p.r = r;
        p.maxv = maxv;
        p.label = label;
        p.inlineText = inlineText;
        return p;
    }
    // DIP: el bloque rojo (serigrafía) y una ranura por parámetro; side: textos a la derecha (sin rótulo bajo la ranura)
    void dip (float x, float y, const juce::StringArray& ids, const juce::StringArray& labels, float colw, int group = none,
              const juce::StringArray& subs = {}, const juce::StringArray& side = {}, std::vector<OplPart*>* out = nullptr,
              const juce::String& extraTip = {})
    {
        const auto n = ids.size();
        const auto w = (float) n * colw + 12.0f;
        rect (x, y, w, 38, juce::Colour (0xffc4302b), juce::Colour (0xff7d1712), 2.0f, group);
        for (int i = 0; i < n; ++i)
        {
            const auto cx = x + 6.0f + colw * (float) i + 0.5f * colw;
            auto& p = part (ids[i], OplPart::Kind::dip, cx - 0.5f * juce::jmax (colw, 40.0f), y, juce::jmax (colw, 40.0f), side.isEmpty() ? 76.0f : 38.0f,
                            false, group, extraTip);
            if (side.isEmpty())
            {
                p.label = labels[i];
                p.sub = subs[i];
            }
            if (out != nullptr)
                out->push_back (&p);
        }
        if (! side.isEmpty())
        {
            txt (x + w + 10, y + 15, labels[0], OplLook::sSilk, juce::Justification::left, group);
            for (int k = 0; k < side.size(); ++k)
                txt (x + w + 10, y + 31 + 15.0f * (float) k, side[k], OplLook::sSilkS, juce::Justification::left, group);
        }
    }
    OplPart& jumpers (const juce::String& id, float x, float y, const juce::StringArray& labels, float pitch, bool icons, int group = none,
                      bool small = false)
    {
        auto& p = part (id, OplPart::Kind::jumpers, x, y - 2.0f, pitch * (float) labels.size(), icons ? 70.0f : 50.0f, true, group);
        p.items = labels;
        p.waveIcons = icons;
        p.smallText = small;
        return p;
    }
    OplPart& jumperList (const juce::String& id, float x, float y, const juce::StringArray& labels, float rowh, int dashed = -1, int group = none)
    {
        int longest = 0;
        for (auto& l : labels)
            longest = juce::jmax (longest, l.length());
        auto& p = part (id, OplPart::Kind::jumperList, x - 2.0f, y - 9.0f, 34.0f + 9.0f * (float) longest, rowh * (float) labels.size() + 2.0f, false, group);
        p.items = labels;
        p.rowH = rowh;
        p.dashedItem = dashed;
        return p;
    }
    OplPart& tile (float x, float y, float w, float h, int n, bool four, int group = none)
    {
        auto& p = part ("oplAlgorithm", OplPart::Kind::tile, x, y, w, h, false, group);
        p.value = n;
        p.four = four;
        return p;
    }
    // Interruptor deslizante (OUT): los rótulos los escribe la serigrafía
    OplPart& slide (float x, float y, float w, bool locked, const juce::String& left, const juce::String& right, const juce::String& tip = {})
    {
        auto& p = part ("oplOutput", OplPart::Kind::slide, x, y, w, 18, false, none, tip);
        p.locked = locked;
        if (left.isNotEmpty()) txt (x - 6, y + 14, left, OplLook::sSilk, juce::Justification::right);
        if (right.isNotEmpty()) txt (x + w + 6, y + 14, right, OplLook::sSilk, juce::Justification::left);
        return p;
    }

    // Bloque de un operador (op_block de la maqueta): ancho (OPL2, OPLL) o estrecho (OPL3)
    void opBlock (float x, float y, float w, float h, int n, bool carrier, int nwaves, bool tl, bool wide, const juce::String& regs,
                  const juce::String& title, int group, bool opll)
    {
        using namespace OplLook;
        const auto id = [n] (const char* name) { return "opl" + juce::String (n) + name; };
        frame (x, y, w, h, {}, group);
        rect (x, y, w, 28, carrier ? OplLook::carrier : OplLook::modulator, {}, 3.0f, group);
        txt (x + 10, y + 19, title, sSilkH, juce::Justification::left, group);
        txt (x + w - 8, y + 19, regs, sSilkS, juce::Justification::right, group);
        const juce::StringArray ksl { "0", "1.5", "3", "6" };
        const auto tlText = [this, n]
        {
            const auto v = juce::roundToInt (koni.apvts.getRawParameterValue ("opl" + juce::String (n) + "Tl")->load());
            return juce::String (v) + juce::String::fromUTF8 ("  (\xe2\x88\x92") + juce::String (v * 0.75, 2).trimCharactersAtEnd ("0").trimCharactersAtEnd (".") + " dB)";
        };
        if (wide)
        {
            const auto c = h < 420.0f; // compacto (cartucho: cabecera del instrumento de usuario encima)
            const float r1 = c ? 70.0f : 76.0f, kslT = c ? 46.0f : 52.0f, kslJ = c ? 56.0f : 62.0f, wt = c ? 158.0f : 158.0f,
                        wr = c ? 140.0f : 140.0f, et = c ? 216.0f : 226.0f, r3 = c ? 248.0f : 262.0f, d = c ? 308.0f : 354.0f;
            if (tl)
                trimmer (id ("Tl"), x + 56, y + r1, juce::String::fromUTF8 ("TL \xc2\xb7 ") + (opll ? "02h" : "40h"), 20, group, false, tlText);
            else
            {
                txt (x + 56, y + r1 - 6, "LEVEL:", sSilkS, juce::Justification::centred, group);
                txt (x + 56, y + r1 + 12, "VOLUME", sSilkS, juce::Justification::centred, group);
            }
            hex (id ("Mult"), x + 166, y + r1, "MULT", 15, 18, group);
            txt (x + 236, y + kslT, juce::String::fromUTF8 ("KSL \xc2\xb7 dB/oct"), sSilk, juce::Justification::left, group);
            jumpers (id ("Ksl"), x + 226, y + kslJ, ksl, (w - 236) / 4, false, group);
            txt (x + 14, y + wt, juce::String::fromUTF8 ("WAVE \xc2\xb7 ") + (opll ? "03h" : "E0h"), sSilk, juce::Justification::left, group);
            const auto waves = nwaves == 2 ? juce::StringArray { "0 SINE", "1 HALF SINE" } : juce::StringArray { "0 SINE", "1 HALF", "2 ABS", "3 QUARTER" };
            auto& wv = jumpers (id ("Wave"), x + 110, y + wr, waves, (w - 120) / (float) waves.size(), true, group);
            if (! opll)
                opl2Waves.push_back (&wv);
            txt (x + 14, y + et, opll ? juce::String::fromUTF8 ("ENVELOPE \xc2\xb7 04h\xe2\x80\x93" "07h") : juce::String::fromUTF8 ("ENVELOPE \xc2\xb7 60h 80h"),
                 sSilk, juce::Justification::left, group);
            const char* env[] = { "Ar", "Dr", "Sl", "Rr" };
            const char* envLabel[] = { "AR", "DR", "SL", "RR" };
            for (int i = 0; i < 4; ++i)
                hex (id (env[i]), x + 60 + (float) i * (w - 80) / 4 + 10, y + r3, envLabel[i], 15, 17, group);
            txt (x + 14, y + d + 24, opll ? "00h/01h" : "20h", sSilk, juce::Justification::left, group);
            dip (x + 76, y + d, { id ("Am"), id ("Vib"), id ("Egt"), id ("Ksr") }, { "AM", "VIB", "EGT", "KSR" }, 50, group, { "", "", "", "" });
            if (w >= 440)
            {
                txt (x + 310, y + d + 12, "AM: tremolo 3.7 Hz", sSilkS, juce::Justification::left, group);
                txt (x + 310, y + d + 28, "VIB: vibrato 6.1 Hz", sSilkS, juce::Justification::left, group);
                txt (x + 310, y + d + 44, "EGT on: holds at SL", sSilkS, juce::Justification::left, group);
            }
            return;
        }
        // Estrecho (OPL3, 4 operadores)
        trimmer (id ("Tl"), x + 52, y + 66, "TL", 17, group, false,
                 [this, n] { return juce::String (juce::roundToInt (koni.apvts.getRawParameterValue ("opl" + juce::String (n) + "Tl")->load())); });
        hex (id ("Mult"), x + 150, y + 66, "MULT", 15, 16, group);
        txt (x + 10, y + 138, juce::String::fromUTF8 ("KSL \xc2\xb7 dB/oct"), sSilk, juce::Justification::left, group);
        jumpers (id ("Ksl"), x + 4, y + 144, ksl, (w - 8) / 4, false, group, true);
        txt (x + 10, y + 206, juce::String::fromUTF8 ("WAVE \xc2\xb7 E0h"), sSilk, juce::Justification::left, group);
        jumpers (id ("Wave"), x + 4, y + 210, { "0", "1", "2", "3", "4", "5", "6", "7" }, (w - 8) / 8, true, group, true);
        const char* env[] = { "Ar", "Dr", "Sl", "Rr" };
        const char* envLabel[] = { "AR", "DR", "SL", "RR" };
        for (int i = 0; i < 4; ++i)
            hex (id (env[i]), x + 28 + (float) i * (w - 56) / 3, y + 306, envLabel[i], 15, 14, group);
        dip (x + 8, y + 376, { id ("Am"), id ("Vib"), id ("Egt"), id ("Ksr") }, { "AM", "VIB", "EGT", "KSR" }, (w - 28) / 4, group, { "", "", "", "" });
    }

    // ---- OPL / OPL2: tarjeta ISA de 8 bits
    void buildOpl2()
    {
        using namespace OplLook;
        const auto u8 = [] (const char* t) { return juce::String::fromUTF8 (t); };
        modelBox_ (72, 6, 230);
        chip (82, 82, 210, 46, 12, "YM3812", "OPL: YM3526");
        chip (82, 150, 76, 28, 4, "YM3014", {}, 12);
        crystal (172, 151, 120, 26, "3.58 MHz");
        txt (82, 200, "DAC", sSilkS);
        txt (292, 200, u8 ("fs = 49 716 Hz"), sSilkS, juce::Justification::right);
        frame (72, 210, 230, 124, u8 ("CONNECTION \xc2\xb7 C0h bit 0"));
        tile (80, 232, 104, 94, 0, false);
        tile (190, 232, 104, 94, 1, false);
        frame (72, 340, 230, 100, u8 ("FEEDBACK \xc2\xb7 C0h"));
        hex ("oplFeedback", 120, 386, "OP1", 7, 18, none, true);
        txt (192, 380, "0 = off", sSilkS);
        txt (192, 396, "7 = most (noisy)", sSilkS);
        opBlock (310, 6, 480, 434, 1, false, 4, true, true, "20h 40h 60h 80h E0h", u8 ("OP1 \xc2\xb7 MODULATOR"), op1, false);
        opBlock (798, 6, 480, 434, 2, true, 4, true, true, "20h 40h 60h 80h E0h", u8 ("OP2 \xc2\xb7 CARRIER"), op2, false);
        frame (1286, 6, 306, 196, u8 ("RHYTHM \xc2\xb7 BDh"));
        dip (1296, 30, { "oplRhythm" }, { "RHY" }, 46, none, {}, { "BD SD TOM CY HH on", "MIDI ch 10 (GM notes)", "6 melodic voices left" });
        rhythmTrimmers (1316, 128, 61, 15, false);
        frame (1286, 208, 306, 110, u8 ("LFO DEPTH \xc2\xb7 BDh"));
        dip (1296, 232, { "oplDeepTremolo", "oplDeepVibrato" }, { "DAM", "DVB" }, 56, none, { "", "" });
        txt (1430, 244, "DAM on: AM 4.8 dB", sSilkS);
        txt (1430, 260, "     off: AM 1 dB", sSilkS);
        txt (1430, 280, "DVB on: VIB 14 ct", sSilkS);
        txt (1430, 296, "     off: VIB 7 ct", sSilkS);
        addBox (1286, 324, 306, 116);
        dip (1296, 344, { "oplVelocity" }, { "VELOCITY" }, 46, none, {}, { "velocity lowers the", "carriers' TL (driver)" }, nullptr, " Not on the original.");
        slide (1338, 408, 60, true, "OUT", "MONO (chip is mono)", " OPL and OPL2 are mono: locked.");
    }

    void rhythmTrimmers (float x0, float y, float pitch, float r, bool valueRight)
    {
        const char* ids[] = { "oplBdTl", "oplSdTl", "oplTomTl", "oplCyTl", "oplHhTl" };
        const char* names[] = { "BD", "SD", "TOM", "CY", "HH" };
        for (int i = 0; i < 5; ++i)
            trimmer (ids[i], x0 + pitch * (float) i, y, names[i], r, rhythmTl, valueRight,
                     [this, id = juce::String (ids[i])] { return juce::String (juce::roundToInt (koni.apvts.getRawParameterValue (id)->load())); });
    }

    // ---- OPL3: tarjeta ISA de 16 bits con la etapa de la AdLib Gold
    void buildOpl3()
    {
        using namespace OplLook;
        const auto u8 = [] (const char* t) { return juce::String::fromUTF8 (t); };
        modelBox_ (70, 6, 206);
        chip (80, 76, 186, 34, 12, "YMF262");
        crystal (80, 120, 120, 22, "14.318 MHz");
        txt (266, 136, "fs 49 716 Hz", sSilkS, juce::Justification::right);
        frame (70, 150, 206, 66, u8 ("4-OP \xc2\xb7 104h"));
        dip (80, 172, { "oplFourOp" }, { "4-OP" }, 40, opl3Shared, {}, { "6 voices of 4 ops" });
        frame (70, 222, 206, 140, u8 ("ALGORITHM \xc2\xb7 C0h"));
        for (int n = 0; n < 4; ++n)
            algTiles[(size_t) n] = &tile (76.0f + (float) (n % 2) * 100.0f, 244.0f + (float) (n / 2) * 60.0f, 96, 56, n, true, opl3Shared);
        frame (70, 368, 206, 72, u8 ("FEEDBACK \xc2\xb7 C0h \xc2\xb7 OP1"));
        hex ("oplFeedback", 104, 412, {}, 7, 14, opl3Shared).valueText = [] { return juce::String(); };
        txt (140, 408, u8 ("0 off \xe2\x80\x93 7 most"), sSilkS);
        feedbackValue3 = decos.size();
        txt (140, 426, "0", sVal);
        const bool carriers[] = { false, true, false, true };
        const int opGroups[] = { op1, op2, op3, op4 };
        for (int i = 0; i < 4; ++i)
            opBlock (284.0f + (float) i * 210.0f, 6, 204, 434, i + 1, carriers[i], 8, true, false, u8 ("20h\xe2\x80\x93" "E0h"),
                     "OP" + juce::String (i + 1) + u8 (" \xc2\xb7 ") + (carriers[i] ? "CAR" : "MOD"), opGroups[i], false);
        const float X = 1130;
        frame (X, 6, 462, 150, u8 ("RHYTHM \xc2\xb7 BDh"));
        dip (X + 10, 32, { "oplRhythm" }, { "RHY" }, 40, opl3Shared, {}, { "MIDI ch 10", "GM drum notes" });
        addBox (X + 286, 12, 170, 82);
        dip (X + 294, 34, { "oplGm" }, { "MULTI" }, 40, none, {}, { "DMX driver", "DMXOPL3 bank" }, nullptr, " Not on the original.");
        rhythmTrimmers (X + 40, 114, 92, 13, true);
        frame (X, 162, 462, 104, u8 ("LFO \xc2\xb7 BDh"));
        dip (X + 10, 186, { "oplDeepTremolo", "oplDeepVibrato" }, { "DAM", "DVB" }, 52, none, { "4.8 dB", "14 ct" });
        txt (X + 150, 180, u8 ("PAN \xc2\xb7 C0h"), sSilk);
        jumperList ("oplPan", X + 150, 196, { "CENTER", "LEFT", "RIGHT", "ALT L/R" }, 18, 3, opl3Shared);
        addBox (X + 286, 168, 170, 94);
        dip (X + 294, 184, { "oplVelocity" }, { "VELOCITY" }, 40, none, {}, { "(driver)" }, nullptr, " Not on the original.");
        txt (X + 294, 252, "STEREO", sSilkS);
        slide (X + 350, 239, 44, false, {}, {});
        txt (X + 400, 252, "MONO", sSilkS);
        const float G = 272;
        rect (X, G, 462, 168, juce::Colour (0xff1f3d5c), juce::Colour (0xff9ec0de).withAlpha (0.6f), 4.0f);
        txt (X + 8, G + 17, u8 ("AD LIB GOLD 1000 STAGE \xc2\xb7 TDA8425 \xc2\xb7 SP2 (YM7128B)"), sSilkH);
        addBox (X + 6, G + 26, 134, 136);
        dip (X + 14, G + 50, { "oplGold" }, { "GOLD" }, 40, none, {}, { "stage on" }, nullptr, " Not on the original.");
        txt (X + 14, G + 112, "off = bare chip", sSilkS);
        const auto dbText = [this] (const char* id) { return [this, id] { return koni.apvts.getParameter (id)->getCurrentValueAsText(); }; };
        goldParts.push_back (&trimmer ("oplGoldBass", X + 176, G + 54, "BASS", 13, none, false, dbText ("oplGoldBass")));
        goldParts.push_back (&trimmer ("oplGoldTreble", X + 236, G + 54, "TREBLE", 13, none, false, dbText ("oplGoldTreble")));
        goldParts.push_back (&trimmer ("oplGoldLevel", X + 176, G + 128, {}, 12, none, true, dbText ("oplGoldLevel")));
        txt (X + 160, G + 162, "LEVEL", sSilkS);
        txt (X + 268, G + 40, "STEREO", sSilk);
        goldParts.push_back (&jumperList ("oplGoldStereo", X + 264, G + 58, { "MONO", "LINEAR", "PSEUDO", "SPATIAL" }, 19));
        addBox (X + 358, G + 26, 100, 138, { "NOT ON THE", "ORIGINAL" });
        txt (X + 366, G + 72, "SURROUND", sSilk);
        goldParts.push_back (&jumperList ("oplGoldSurround", X + 362, G + 88, { "OFF", "NARROW", "WIDE", "ROOM", "HALL" }, 15));
    }

    // ---- OPLL (cartucho MSX) y VRC7 (cartucho Famicom)
    void buildOpll (bool vrc7)
    {
        using namespace OplLook;
        const auto u8 = [] (const char* t) { return juce::String::fromUTF8 (t); };
        frame (22, 18, 384, 412, u8 ("INSTRUMENT ROM \xc2\xb7 30h\xe2\x80\x93" "38h"));
        static const char* ym2413[] = { "User", "Violin", "Guitar", "Piano", "Flute", "Clarinet", "Oboe", "Trumpet", "Organ", "Horn",
                                        "Synthesizer", "Harpsichord", "Vibraphone", "Synth Bass", "Acoustic Bass", "Electric Guitar" };
        for (int i = 0; i < 16; ++i)
        {
            auto& p = part ("opllInstrument", OplPart::Kind::inst, 34.0f + (float) (i / 8) * 186.0f, 44.0f + (float) (i % 8) * 46.0f, 178, 38, true);
            p.value = i;
            // La VRC7 tiene su propio juego de ROM, sin nombres oficiales
            p.label = i == 0 ? juce::String ("0 User") : juce::String (i) + " " + (vrc7 ? juce::String ("ROM patch") : juce::String (ym2413[i]));
        }
        if (vrc7)
            txt (34, 422, "VRC7 ROM: own set, no official names", sSilkS);
        modelBox_ (414, 18, 228);
        float y0;
        if (vrc7)
        {
            chip (424, 96, 208, 50, 12, "VRC7", "OPLL core DS1001");
            txt (424, 172, u8 ("6 FM channels \xc2\xb7 no rhythm"), sSilkS);
            txt (424, 188, u8 ("fs 49 716 Hz"), sSilkS);
            y0 = 210;
        }
        else
        {
            chip (434, 92, 190, 34, 9, "YM2413");
            crystal (434, 140, 140, 24, "3.579545 MHz");
            txt (434, 186, u8 ("fs = 49 716 Hz \xc2\xb7 9 ch"), sSilkS);
            y0 = 196;
            frame (414, y0, 228, 68, u8 ("RHYTHM \xc2\xb7 0Eh"));
            dip (424, y0 + 24, { "opllRhythm" }, { "RHY" }, 40, none, {}, { "5 drums, ch 10" });
            y0 += 74;
        }
        frame (414, y0, 228, 68, u8 ("SUS \xc2\xb7 20h\xe2\x80\x93" "28h"));
        dip (424, y0 + 24, { "opllSustain" }, { "SUS" }, 40, none, {}, { "slow fixed release" });
        y0 += 74;
        frame (414, y0, 228, 430 - y0, u8 ("VOLUME \xc2\xb7 30h\xe2\x80\x93" "38h"));
        hex ("opllVolume", 452, y0 + 44, "VOL", 15, 15, none, true);
        txt (500, y0 + 40, "attenuation", sSilkS);
        txt (500, y0 + 56, "3 dB per step", sSilkS);
        // Instrumento de usuario: OP1 y OP2 (registros 00h-07h); solo suena con el instrumento 0
        frame (650, 18, 930, 412);
        rect (650, 18, 930, 26, OplLook::modulator);
        txt (660, 36, u8 ("USER INSTRUMENT (0 User) \xc2\xb7 REGISTERS 00h\xe2\x80\x93" "07h"), sSilkH);
        txt (1572, 36, "always FM: OP1 modulates OP2", sSilkS, juce::Justification::right);
        opBlock (656, 50, 400, 374, 1, false, 2, true, true, "00h 02h 03h 04h 06h", u8 ("OP1 \xc2\xb7 MODULATOR"), op1, true);
        opBlock (1062, 50, 364, 374, 2, true, 2, false, true, "01h 03h 05h 07h", u8 ("OP2 \xc2\xb7 CARRIER"), op2, true);
        hex ("oplFeedback", 1500, 98, "FEEDBACK", 7, 18, op1);
        txt (1500, 166, u8 ("03h \xc2\xb7 OP1"), sSilkS, juce::Justification::centred, op1);
        rect (1458, 180, 84, 50, juce::Colour (0xff174a31), juce::Colour (0xff4f8c69), 3.0f, op1);
        for (int i = 0; i < 2; ++i)
        {
            const auto bx = 1470.0f + (float) i * 30.0f;
            rect (bx, 196, 18, 18, juce::Colour (0xff0d2a1b), OplLook::silk, 0.0f, op1);
            txt (bx + 9, 210, juce::String (i + 1), sTiny, juce::Justification::centred, op1);
        }
        line (1488, 205, 1500, 205, OplLook::silk, 1.2f, op1);
        line (1518, 205, 1534, 205, OplLook::silk, 1.2f, op1);
        txt (1500, 248, "FM, fixed", sSilkS, juce::Justification::centred, op1);
        addBox (1432, 262, 142, 162);
        dip (1440, 292, { "oplVelocity" }, { "VELOCITY" }, 40, none, {}, { "adds to VOL", "(driver)" }, nullptr, " Not on the original.");
    }

    //==========================================================================
    void paintBoard (juce::Graphics& g, int board) const
    {
        using C = juce::Colour;
        const auto pcb = [&] (juce::Rectangle<float> r, float radius)
        {
            g.setGradientFill (juce::ColourGradient (OplLook::pcb1, 0.0f, r.getY(), OplLook::pcb2, 0.0f, r.getBottom(), false));
            g.fillRoundedRectangle (r, radius * s);
            // Pistas: el patrón de la maqueta (120 x 80) repetido
            juce::Graphics::ScopedSaveState state (g);
            g.reduceClipRegion (r.toNearestInt());
            g.setOpacity (0.5f);
            for (float ty = 0.0f; ty < designH; ty += 80.0f)
                for (float tx = 0.0f; tx < designW; tx += 120.0f)
                {
                    juce::Path p;
                    p.startNewSubPath ((tx) * sx, (ty + 20) * sy);
                    p.lineTo ((tx + 50) * sx, (ty + 20) * sy);
                    p.lineTo ((tx + 70) * sx, (ty + 40) * sy);
                    p.lineTo ((tx + 120) * sx, (ty + 40) * sy);
                    p.startNewSubPath (tx * sx, (ty + 62) * sy);
                    p.lineTo ((tx + 30) * sx, (ty + 62) * sy);
                    p.lineTo ((tx + 44) * sx, (ty + 76) * sy);
                    p.lineTo ((tx + 120) * sx, (ty + 76) * sy);
                    p.startNewSubPath ((tx + 90) * sx, ty * sy);
                    p.lineTo ((tx + 90) * sx, (ty + 18) * sy);
                    g.setColour (OplLook::trace);
                    g.strokePath (p, juce::PathStrokeType (1.4f * s));
                    g.setColour (C (0xffc9a24a));
                    g.fillEllipse (juce::Rectangle<float> (5.0f * s, 5.0f * s).withCentre ({ (tx + 50) * sx, (ty + 20) * sy }));
                    g.fillEllipse (juce::Rectangle<float> (5.0f * s, 5.0f * s).withCentre ({ (tx + 90) * sx, (ty + 18) * sy }));
                }
        };
        const auto edge = [&] (float a, float b, float y, float h, int n, C base)
        {
            g.setColour (base);
            g.fillRect (box (a, y, b - a, h));
            const auto p = (b - a) / (float) n;
            for (int i = 0; i < n; ++i)
            {
                const auto r = box (a + p * (float) i + 2.0f, y + 3.0f, p - 5.0f, h - 3.0f);
                g.setGradientFill (juce::ColourGradient (C (0xfff0cf78), 0.0f, r.getY(), C (0xffb88a2c), 0.0f, r.getBottom(), false));
                g.fillRoundedRectangle (r, 1.0f);
            }
        };
        if (board == isa8 || board == isa16)
        {
            const auto sixteen = board == isa16;
            g.setColour (C (0xff141714));
            g.fillRect (getLocalBounds());
            // Soporte ISA: chapa, conectores de salida y la rueda VOL (decoración, sin parámetro)
            const auto bracket = box (0, 0, 60, 470);
            g.setGradientFill (juce::ColourGradient (C (0xff8e9399), bracket.getX(), 0.0f, C (0xff9ba0a5), bracket.getRight(), 0.0f, false));
            g.fillRect (bracket);
            g.setColour (C (0xff6c7176));
            g.drawRect (bracket, 1.0f);
            g.setColour (C (0xff9aa0a6));
            g.fillRoundedRectangle (box (6, 6, 48, 16), 3.0f * s);
            g.setColour (C (0xff444444));
            g.fillEllipse (juce::Rectangle<float> (8.0f * s, 8.0f * s).withCentre ({ 30.0f * sx, 14.0f * sy }));
            for (auto jy : sixteen ? std::vector<float> { 110.0f, 170.0f } : std::vector<float> { 130.0f })
            {
                const auto c = juce::Point<float> (30.0f * sx, jy * sy);
                g.setColour (C (0xff222222));
                g.fillEllipse (juce::Rectangle<float> (26.0f * s, 26.0f * s).withCentre (c));
                g.setColour (C (0xff555555));
                g.drawEllipse (juce::Rectangle<float> (26.0f * s, 26.0f * s).withCentre (c), 1.0f);
                g.setColour (juce::Colours::black);
                g.fillEllipse (juce::Rectangle<float> (10.0f * s, 10.0f * s).withCentre (c));
                OplLook::text (g, "OUT", c.x, (jy - 18.0f) * sy, OplLook::sBrk, s, juce::Justification::centred);
            }
            const auto wy = sixteen ? 230.0f : 200.0f;
            {
                juce::Graphics::ScopedSaveState state (g);
                g.setOpacity (0.35f);
                g.setColour (C (0xff2a2a2a));
                g.fillRoundedRectangle (box (16, wy, 28, 70), 5.0f * s);
                g.setColour (C (0xff666666));
                for (int k = 0; k < 10; ++k)
                    g.drawLine (18.0f * sx, (wy + 6.0f + (float) k * 6.4f) * sy, 42.0f * sx, (wy + 6.0f + (float) k * 6.4f) * sy, 1.0f);
            }
            OplLook::text (g, "VOL", 30.0f * sx, (wy + 88.0f) * sy, OplLook::sBrk, s, juce::Justification::centred);
            OplLook::text (g, "decor", 30.0f * sx, (wy + 103.0f) * sy, OplLook::sBrkS, s, juce::Justification::centred);
            if (sixteen) // conector de joystick / MIDI de la tarjeta de 16 bits
            {
                g.setColour (C (0xff3a3d40));
                g.fillRoundedRectangle (box (12, 356, 36, 84), 8.0f * s);
                g.setColour (C (0xffbbbbbb));
                for (int row = 0; row < 8; ++row)
                {
                    g.fillEllipse (juce::Rectangle<float> (4.0f * s, 4.0f * s).withCentre ({ 24.0f * sx, (366.0f + (float) row * 9.0f) * sy }));
                    if (row < 7)
                        g.fillEllipse (juce::Rectangle<float> (4.0f * s, 4.0f * s).withCentre ({ 36.0f * sx, (370.0f + (float) row * 9.0f) * sy }));
                }
            }
            pcb (box (62, 0, 1538, 446), 4.0f);
            edge (330, 900, 446, 22, 31, C (0xff1d5c3c));
            if (sixteen)
                edge (924, 1230, 446, 22, 18, C (0xff1d5c3c));
            OplLook::text (g, sixteen ? "16-BIT ISA SOUND CARD" : "8-BIT ISA SOUND CARD", 1590.0f * sx, 462.0f * sy, OplLook::sSilkS, s,
                           juce::Justification::right);
            return;
        }
        const auto msxCart = board == msx;
        g.setColour (msxCart ? C (0xff38383c) : C (0xff4a4038));
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 14.0f * s);
        pcb (box (12, 10, 1576, 428), 6.0f);
        if (msxCart) edge (520, 1080, 438, 30, 25, C (0xff1d5c3c));
        else         edge (480, 1120, 438, 30, 30, C (0xff1d5c3c));
        OplLook::text (g, msxCart ? "MSX CARTRIDGE" : "FAMICOM CARTRIDGE", 1580.0f * sx, 460.0f * sy, OplLook::sSilkS, s, juce::Justification::right);
    }

    void paintChip (juce::Graphics& g, juce::Rectangle<float> r, const Deco& d) const
    {
        g.setColour (juce::Colour (0xff151515));
        g.fillRoundedRectangle (r, 2.0f * s);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (r, 2.0f * s, 1.0f);
        const auto pitch = r.getWidth() / (float) d.pins;
        g.setColour (juce::Colour (0xffbfc3c7));
        for (int i = 0; i < d.pins; ++i)
        {
            const auto px = r.getX() + pitch * ((float) i + 0.5f) - 2.5f * s;
            g.fillRect (px, r.getY() - 5.0f * s, 5.0f * s, 5.0f * s);
            g.fillRect (px, r.getBottom(), 5.0f * s, 5.0f * s);
        }
        g.setColour (juce::Colour (0xff2a2a2a));
        juce::Path notch;
        notch.addCentredArc (r.getX(), r.getCentreY(), 6.0f * s, 6.0f * s, 0.0f, 0.0f, juce::MathConstants<float>::pi, true);
        g.fillPath (notch);
        g.fillEllipse (juce::Rectangle<float> (6.0f * s, 6.0f * s).withCentre ({ r.getX() + 12.0f * s, r.getBottom() - 9.0f * s }));
        if (d.sub.isEmpty())
            OplLook::text (g, d.str, r.getCentreX(), r.getCentreY() + d.big * 0.35f * s, OplLook::sChipT, s, juce::Justification::centred, d.big);
        else
        {
            OplLook::text (g, d.str, r.getCentreX(), r.getCentreY() - 2.0f * s, OplLook::sChipT, s, juce::Justification::centred, d.big);
            OplLook::text (g, d.sub, r.getCentreX(), r.getCentreY() + 15.0f * s, OplLook::sChipS, s, juce::Justification::centred);
        }
    }

    //==========================================================================
    float raw (const char* id) const { return koni.apvts.getRawParameterValue (id)->load(); }

    float groupAlpha (int group) const
    {
        const auto i = (size_t) group;
        return i < alphas.size() ? alphas[i] : 1.0f;
    }

    void timerCallback() override
    {
        // oplModel: 0 OPL (YM3526), 1 OPL2, 2 OPL3, 3 OPLL, 4 VRC7
        const auto model = juce::roundToInt (raw ("oplModel"));
        const auto board = model <= 1 ? isa8 : model == 2 ? isa16 : model == 3 ? msx : famicom;
        const auto gm = model == 2 && raw ("oplGm") > 0.5f;
        const auto four = model == 2 && raw ("oplFourOp") > 0.5f && ! gm;
        const auto rhythm = ! gm && raw ("oplRhythm") > 0.5f;
        const auto user = juce::roundToInt (raw ("opllInstrument")) == 0;
        const auto gold = raw ("oplGold") > 0.5f;
        // Atenuados (35 %), como updateInert: con MULTI (GM) el banco pone los operadores, el algoritmo, el feedback y el
        // paneo; OP3/OP4 y los algoritmos 2-3 solo con 4-OP; los TL del ritmo solo con RHY; el instrumento de usuario del
        // OPLL / VRC7 solo con el 0; la etapa Gold solo encendida
        const auto dimmed = [] (bool d) { return d ? 0.35f : 1.0f; };
        std::array<float, 7> a {};
        a.fill (1.0f);
        if (board == isa16)
        {
            a[op1] = a[op2] = dimmed (gm);
            a[op3] = a[op4] = dimmed (! four);
            a[opl3Shared] = dimmed (gm);
        }
        else if (board == msx || board == famicom)
            a[op1] = a[op2] = dimmed (! user);
        a[rhythmTl] = dimmed (! rhythm);
        const auto state = board | (model << 3) | ((int) gm << 6) | ((int) four << 7) | ((int) rhythm << 8) | ((int) user << 9) | ((int) gold << 10);
        if (board != current || state != shownState)
        {
            const auto boardChanged = board != current;
            current = board;
            shownState = state;
            alphas = a;
            for (size_t i = 0; i < parts.size(); ++i)
            {
                parts[i]->setVisible (boards[i] == board);
                parts[i]->setAlpha (groupAlpha (groups[i]));
            }
            if (board == isa16)
            {
                for (int n = 2; n < 4; ++n)
                    if (algTiles[(size_t) n] != nullptr)
                        algTiles[(size_t) n]->setAlpha (four ? a[opl3Shared] : 0.35f);
                for (auto* p : goldParts)
                    p->setAlpha (gold ? 1.0f : 0.35f);
            }
            for (auto* w : opl2Waves) // OPL (YM3526): solo el seno
            {
                w->dimFrom = model == 0 ? 1 : 99;
                w->repaint();
            }
            if (boardChanged)
                resized();
            repaint();
        }
        for (auto& p : parts)
            if (p->isVisible())
                p->refresh();
        // Feedback del OPL3: su valor va en la serigrafía, al lado
        if (board == isa16 && feedbackValue3 < decos.size())
        {
            const auto fb = juce::String (juce::roundToInt (raw ("oplFeedback")));
            if (decos[feedbackValue3].str != fb)
            {
                decos[feedbackValue3].str = fb;
                repaint (box (130, 410, 60, 24).toNearestInt());
            }
        }
    }

    KoniSynthProcessor& koni;
    std::vector<std::unique_ptr<OplPart>> parts;
    std::vector<Place> places;
    std::vector<int> boards, groups;
    std::vector<Deco> decos;
    std::array<juce::Rectangle<float>, 4> modelAt {};
    std::array<OplPart*, 4> algTiles {};
    std::vector<OplPart*> goldParts, opl2Waves;
    std::array<float, 7> alphas {};
    size_t feedbackValue3 = ~(size_t) 0;
    SortableComboBox modelBox;
    std::unique_ptr<APVTS::ComboBoxAttachment> modelAttachment; // tras modelBox: muere antes
    std::unique_ptr<ParamMenu> modelMenu;
    ChipButton operatorsButton;
    int current = -1, shownState = -1;
    float sx = 1.0f, sy = 1.0f, s = 1.0f;
};
