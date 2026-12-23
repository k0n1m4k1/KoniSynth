// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, tras UI/Vl1Panel.h y antes de UI/Editor.h, dentro de la misma unidad de compilación;
// usa las declaraciones previas (JUCE, Params, ChipEngine, WheelGate, Widgets: ParamMenu, SortableComboBox,
// PickComboAttachment, RackSurface; PolivoksPanel: PvLook; Vl1Panel: VlLook). No es una cabecera independiente.
#pragma once

//==============================================================================
// Panel del motor 8-Bit/DPCM con el aspecto de cada familia de consolas (maqueta aprobada: User/8-Bit/Panel/mockup-rack.html).
// Diseño de 1600 x 470 px, escalado al módulo (posiciones con sx y sy por separado; tamaños con la menor, s), como el VL-1.
// MODEL elige el aspecto: Famicom (crema y granate), NES NTSC / PAL / PAL Unadapted (gris), Game Boy (gris claro con el LCD
// verde) y Game Boy Color (carcasa morada). Las columnas siguen los canales del chip:
//  - consola (modelo, datos del reloj, del driver y de la salida; filtro y Voice, añadidos);
//  - pulsos 1-2 (duty con el dibujo del pulso, sweep por hardware);
//  - triángulo (NES: 32 pasos 15 -> 0 -> 15, ChipEngine.h:11) o canal de onda (Game Boy: la wave RAM elegida en el LCD);
//  - ruido; DMC (NES) o la matriz estéreo NR51 (Game Boy).
// Abajo: volumen y envolvente comunes, el driver del juego (añadido) y el cartucho VRC6 (NES; solo suena en la Famicom,
// ChipEngine.h:1165: en las NES se atenúa al 35 % con el aviso) o la salida altavoz / auriculares (Game Boy).
// Lo que no actúa en una familia se oculta (NES y Famicom son mono y no tienen wave RAM; la Game Boy no tiene DMC ni
// cartucho con sonido). Los LED de canal son monitores verdes: se encienden mientras el canal suena (ChipEngine::emitMix).
// Recuadros discontinuos: lo que no está en el aparato; sus tooltips lo dicen. Colores fijos (los de cada consola): no siguen
// el skin. Sin logotipos: la marca (NINTENDO, KONAMI) y los nombres, en texto plano.

struct ChipTheme
{
    juce::Colour body, body2, edge, block, blockEdge, trim, accent, silk, silk2, cap1, cap2, btn, btnSel, btnText, screen,
                 screenText, led, vent, ventDark, lcd, lcdInk, addition;
};

namespace ChipLook
{
    enum Family { famicom, nes, dmg, cgb };

    // Índice de chipModel -> familia: 0 NES NTSC, 1 NES PAL, 2 Famicom, 3 Game Boy, 4 GB Color, 5 PAL Unadapted
    inline int familyOf (int model) { return model == 2 ? famicom : model == 3 ? dmg : model == 4 ? cgb : nes; }

    inline const ChipTheme& theme (int family)
    {
        using C = juce::Colour;
        static const ChipTheme themes[4] = {
            // Famicom: crema y granate, con el filete dorado
            { C (0xffece5d3), C (0xffe0d7c1), C (0xffa89a7c), C (0xfff3eee0), C (0xffc9b993), C (0xff7b1d24), C (0xffb8913a),
              C (0xff5a1418), C (0xff7a5a3a), C (0xff8a2a30), C (0xff5a1418), C (0xff3a2a2a), C (0xffb8202a), C (0xfff3eadb),
              C (0xff2a1a1c), C (0xfff2e4c0), C (0xffe8241c), C (0xffd2c7ae), C (0xffa99a7a), C (0xff000000), C (0xff000000),
              C (0xff8a6d3b) },
            // NES: gris claro y gris oscuro, el rojo de su rótulo
            { C (0xffcfcfcb), C (0xffbdbdb8), C (0xff8e8e8a), C (0xffdcdcd8), C (0xff9d9d98), C (0xff3b3b3d), C (0xffb3222a),
              C (0xff262626), C (0xff5a5a5a), C (0xff505052), C (0xff262628), C (0xff2b2b2d), C (0xffb3222a), C (0xffececea),
              C (0xff1e1e20), C (0xffe8e8e4), C (0xffe8241c), C (0xffbdbdb8), C (0xff2e2e30), C (0xff000000), C (0xff000000),
              C (0xff8a6d3b) },
            // Game Boy (DMG): gris blanquecino, serigrafía azul, botones magenta, LCD verde
            { C (0xffcdc9c0), C (0xffc1bcb1), C (0xff9b968b), C (0xffd8d4cb), C (0xffa6a196), C (0xff5d5f70), C (0xff9a2257),
              C (0xff2a2c6a), C (0xff4a4c7a), C (0xff6a6c78), C (0xff3e4048), C (0xff5b5d66), C (0xff9a2257), C (0xfff0eee8),
              C (0xff22242c), C (0xffe8e6f0), C (0xffe8241c), C (0xffb9b4a9), C (0xff8a857a), C (0xff8fa357), C (0xff2f4a1e),
              C (0xff8a6d3b) },
            // Game Boy Color: carcasa morada (uno de sus colores; no cambia el sonido)
            { C (0xff6c4f9e), C (0xff5e4390), C (0xff3f2a68), C (0xff7a5eab), C (0xff4a3478), C (0xff1d1c24), C (0xffd8c14a),
              C (0xfff4f0ff), C (0xffd9cff0), C (0xff4a4a55), C (0xff1e1e24), C (0xff2a2a32), C (0xffd8452a), C (0xfff4f0ff),
              C (0xff1d1c24), C (0xffece8f8), C (0xffff5a2a), C (0xff5e4390), C (0xff3a2763), C (0xffc8d2b0), C (0xff2a2a40),
              C (0xfff0d070) } };
        return themes[juce::jlimit (0, 3, family)];
    }

    // Serigrafía un 10 % mayor que en la maqueta, por legibilidad; los rótulos se ajustan a su sitio con drawFittedText
    inline constexpr float textScale = 1.1f;

    inline juce::Font font (float px)
    {
        return juce::Font (juce::FontOptions (juce::String ("Arial"), px * textScale, juce::Font::bold));
    }

    inline juce::Font mono (float px)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), px * textScale, juce::Font::bold));
    }

    // Dos periodos de un pulso con ese ciclo de trabajo, dentro de r (icono de los botones DUTY)
    inline juce::Path pulse (juce::Rectangle<float> r, float duty)
    {
        juce::Path p;
        const auto per = r.getWidth() * 0.5f;
        p.startNewSubPath (r.getX(), r.getBottom());
        for (int k = 0; k < 2; ++k)
        {
            const auto x0 = r.getX() + per * (float) k, hi = per * duty;
            p.lineTo (x0, r.getY());
            p.lineTo (x0 + hi, r.getY());
            p.lineTo (x0 + hi, r.getBottom());
            p.lineTo (x0 + per, r.getBottom());
        }
        return p;
    }
}

//==============================================================================
// Mando del panel ligado a un parámetro: perilla (con su rótulo encima, marcas y valor debajo), botonera de opciones
// horizontal o vertical (cada botón una opción; DUTY con el dibujo del pulso) o interruptor deslizante (on/off). Arrastre
// relativo en la perilla (Mayúsculas: 5 veces más fino); rueda tras 300 ms quieto (WheelGate); doble clic en la perilla =
// teclear el valor; clic derecho = menú del parámetro (Reset, Set value, MIDI Learn)
// Más tipos para los paneles de las consolas de 16 bits (Mega Drive): celda numérica con barra (registros del chip),
// LED que se enciende y apaga con un clic (bits de un registro) y fader vertical
struct ChipControl : juce::Component, public juce::SettableTooltipClient
{
    // hslide: interruptor deslizante de n posiciones (como POWER / RESET de la N64), una por opción, con su rótulo debajo
    enum class Kind { knob, segH, segV, toggle, cell, led, vslider, hslide };

    ChipControl (KoniSynthProcessor& p, const juce::String& paramId, Kind k, const juce::String& tip)
        : kind (k), param (p.apvts.getParameter (paramId))
    {
        jassert (param != nullptr);
        menu = std::make_unique<ParamMenu> (p.apvts, paramId, *this);
        WheelGate::enable (*this);
        setTooltip (tip);
    }

    const ChipTheme* theme = &ChipLook::theme (ChipLook::nes);
    float s = 1.0f;
    juce::String title;        // perilla: rótulo encima
    juce::StringArray labels;  // botonera: texto de cada botón
    std::vector<float> duties; // botonera DUTY: ciclo de trabajo del icono de cada botón
    int columns = 0;           // botonera en rejilla: botones por fila (0: segH en una fila, segV en una columna)
    bool ledButtons = false;   // botonera con botones oscuros y un LED a la izquierda del texto (Mega Drive)
    std::function<void (juce::Graphics&, juce::Rectangle<float>, int, bool)> drawItem; // dibujo propio de cada botón
    std::function<juce::String()> format;                                              // celda y perilla: texto del valor
    bool barInverted = false, showBar = true; // celda: barra del valor (invertida: TL es atenuación, la barra es el nivel)
    juce::Colour pointer;                     // perilla: color de la raya (transparente: el del texto de los botones)
    juce::StringArray itemTips;               // botonera: tooltip propio de cada botón (vacío: el del parámetro)
    juce::Colour selectedText;                // botonera: texto del botón elegido (transparente: btnText)
    bool valueArc = false;                    // perilla: arco del valor en el acento, alrededor del cuerpo (N64)

    juce::String getTooltip() override
    {
        if (! itemTips.isEmpty() && (kind == Kind::segH || kind == Kind::segV))
        {
            const auto n = juce::jmax (1, items());
            const auto p = getMouseXYRelative().toFloat();
            for (int i = 0; i < n; ++i)
                if (button (i, n).contains (p) && itemTips[i].isNotEmpty())
                    return itemTips[i];
        }
        return SettableTooltipClient::getTooltip();
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        const auto& t = *theme;
        auto r = getLocalBounds().toFloat();
        const auto armed = WheelGate::armed (*this);
        switch (kind)
        {
            case Kind::cell:
            {
                auto b = r.reduced (1.0f);
                g.setColour (t.screen);
                g.fillRoundedRectangle (b, 2.0f * s);
                g.setColour (armed ? t.accent : t.blockEdge);
                g.drawRoundedRectangle (b, 2.0f * s, armed ? 1.6f : 1.0f);
                if (showBar)
                {
                    const auto track = juce::Rectangle<float> (b.getX() + 4.0f * s, b.getBottom() - 7.0f * s, b.getWidth() - 8.0f * s, 3.0f * s);
                    g.setColour (t.ventDark);
                    g.fillRoundedRectangle (track, 1.5f * s);
                    const auto f = barInverted ? 1.0f - value() : value();
                    g.setColour (t.accent);
                    g.fillRoundedRectangle (track.withWidth (track.getWidth() * f), 1.5f * s);
                    b.removeFromBottom (5.0f * s);
                }
                g.setColour (t.screenText);
                g.setFont (ChipLook::mono (12.5f * s));
                g.drawFittedText (format ? format() : param->getCurrentValueAsText(), b.toNearestInt(), juce::Justification::centred, 1, 0.6f);
                break;
            }
            case Kind::led:
            {
                const auto on = value() > 0.5f;
                const auto c = r.getCentre();
                const auto rad = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f - 3.0f * s;
                if (armed)
                {
                    g.setColour (t.accent.withAlpha (0.45f));
                    g.fillEllipse (juce::Rectangle<float> (2.0f * rad + 6.0f * s, 2.0f * rad + 6.0f * s).withCentre (c));
                }
                if (on)
                {
                    g.setColour (t.led.withAlpha (0.25f));
                    g.fillEllipse (juce::Rectangle<float> (2.6f * rad, 2.6f * rad).withCentre (c));
                }
                g.setColour (on ? t.led : t.led.withMultipliedBrightness (0.25f));
                g.fillEllipse (juce::Rectangle<float> (2.0f * rad, 2.0f * rad).withCentre (c));
                g.setColour (juce::Colours::black);
                g.drawEllipse (juce::Rectangle<float> (2.0f * rad, 2.0f * rad).withCentre (c), 1.0f);
                break;
            }
            case Kind::vslider:
            {
                g.setColour (t.silk);
                g.setFont (ChipLook::font (12.5f * s));
                g.drawFittedText (title, r.removeFromTop (17.0f * s).toNearestInt(), juce::Justification::centred, 1, 0.7f);
                const auto valueArea = r.removeFromBottom (18.0f * s);
                const auto tr = track();
                g.setColour (t.silk2);
                for (int i = 0; i < 16; ++i)
                {
                    const auto y = tr.getBottom() - tr.getHeight() * (float) i / 15.0f;
                    g.drawLine (tr.getX() - 9.0f * s, y, tr.getX() - 4.0f * s, y, 1.0f);
                }
                g.setColour (t.screen);
                g.fillRoundedRectangle (tr, 3.0f * s);
                g.setColour (t.blockEdge);
                g.drawRoundedRectangle (tr, 3.0f * s, 1.0f);
                const auto y = tr.getBottom() - tr.getHeight() * value();
                const auto cap = juce::Rectangle<float> (24.0f * s, 14.0f * s).withCentre ({ tr.getCentreX(), y });
                if (armed)
                {
                    g.setColour (t.accent.withAlpha (0.45f));
                    g.fillRoundedRectangle (cap.expanded (3.0f * s), 3.0f * s);
                }
                g.setGradientFill (juce::ColourGradient (t.cap1, cap.getX(), cap.getY(), t.cap2, cap.getX(), cap.getBottom(), false));
                g.fillRoundedRectangle (cap, 2.0f * s);
                g.setColour (t.accent);
                g.drawLine (cap.getX() + 3.0f * s, y, cap.getRight() - 3.0f * s, y, 2.0f * s);
                g.setColour (t.screenText);
                g.setFont (ChipLook::mono (12.0f * s));
                g.drawFittedText (param->getCurrentValueAsText(), valueArea.toNearestInt(), juce::Justification::centred, 1, 0.7f);
                break;
            }
            case Kind::knob:
            {
                g.setColour (t.silk);
                g.setFont (ChipLook::font (12.5f * s));
                g.drawFittedText (title, r.removeFromTop (17.0f * s).toNearestInt(), juce::Justification::centred, 1, 0.7f);
                const auto valueArea = r.removeFromBottom (17.0f * s);
                const auto c = r.getCentre();
                const auto radius = juce::jmax (4.0f, juce::jmin (r.getWidth(), r.getHeight()) * 0.5f - 8.0f * s);
                const auto n = steps();
                const auto ticks = n >= 2 && n <= 16 ? n : 11;
                for (int i = 0; i < ticks; ++i)
                {
                    const auto a = juce::degreesToRadians (-135.0f + 270.0f * (float) i / (float) (ticks - 1));
                    const juce::Point<float> u (std::sin (a), -std::cos (a));
                    g.drawLine (juce::Line<float> (c + u * (radius + 3.0f * s), c + u * (radius + 7.0f * s)), 1.4f * s);
                }
                const auto dial = juce::Rectangle<float> (2.0f * radius, 2.0f * radius).withCentre (c);
                if (armed)
                {
                    g.setColour (t.accent.withAlpha (0.45f));
                    g.fillEllipse (dial.expanded (4.0f * s));
                }
                g.setGradientFill (juce::ColourGradient (t.cap1, dial.getX() + 0.35f * dial.getWidth(), dial.getY() + 0.3f * dial.getHeight(),
                                                         t.cap2, dial.getRight(), dial.getBottom(), true));
                g.fillEllipse (dial);
                g.setColour (t.trim);
                g.drawEllipse (dial, 1.5f * s);
                if (valueArc)
                {
                    const auto ring = radius + 5.0f * s;
                    juce::Path track, lit;
                    track.addCentredArc (c.x, c.y, ring, ring, 0.0f, juce::degreesToRadians (-135.0f), juce::degreesToRadians (135.0f), true);
                    g.setColour (t.ventDark);
                    g.strokePath (track, juce::PathStrokeType (3.5f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    if (value() > 0.002f)
                    {
                        lit.addCentredArc (c.x, c.y, ring, ring, 0.0f, juce::degreesToRadians (-135.0f),
                                           juce::degreesToRadians (-135.0f + 270.0f * value()), true);
                        g.setColour (t.accent);
                        g.strokePath (lit, juce::PathStrokeType (3.5f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    }
                }
                const auto a = juce::degreesToRadians (-135.0f + 270.0f * value());
                g.setColour (pointer.isTransparent() ? t.btnText : pointer);
                g.drawLine (juce::Line<float> (c, c + juce::Point<float> (std::sin (a), -std::cos (a)) * (radius - 4.0f * s)), 3.0f * s);
                g.setColour (t.silk);
                g.setFont (ChipLook::mono (12.0f * s));
                g.drawFittedText (format ? format() : param->getCurrentValueAsText(), valueArea.toNearestInt(), juce::Justification::centred, 1, 0.7f);
                break;
            }
            case Kind::segH:
            case Kind::segV:
            {
                const auto n = juce::jmax (1, items()), sel = index();
                if (armed)
                {
                    g.setColour (t.accent.withAlpha (0.45f));
                    g.fillRoundedRectangle (r, 6.0f * s);
                }
                for (int i = 0; i < n; ++i)
                {
                    auto b = button (i, n);
                    if (drawItem)
                    {
                        drawItem (g, b, i, i == sel);
                        continue;
                    }
                    if (ledButtons)
                    {
                        // Botón oscuro con su LED (encendido = la opción elegida) y el texto a la derecha
                        g.setGradientFill (juce::ColourGradient (t.btn.brighter (0.25f), b.getX(), b.getY(), t.btn.darker (0.3f), b.getX(), b.getBottom(), false));
                        g.fillRoundedRectangle (b, 3.0f * s);
                        g.setColour (juce::Colours::black);
                        g.drawRoundedRectangle (b, 3.0f * s, 1.0f);
                        const auto c = juce::Point<float> (b.getX() + 11.0f * s, b.getCentreY());
                        const auto lit = single() ? value() > 0.5f : i == sel; // un solo botón: interruptor on/off
                        if (lit)
                        {
                            g.setColour (t.led.withAlpha (0.25f));
                            g.fillEllipse (juce::Rectangle<float> (14.0f * s, 14.0f * s).withCentre (c));
                        }
                        g.setColour (lit ? t.led : t.led.withMultipliedBrightness (0.25f));
                        g.fillEllipse (juce::Rectangle<float> (9.0f * s, 9.0f * s).withCentre (c));
                        g.setColour (lit ? t.btnText : t.silk);
                        g.setFont (ChipLook::font (10.5f * s));
                        g.drawFittedText (labels[i], b.withTrimmedLeft (21.0f * s).withTrimmedRight (3.0f * s).toNearestInt(),
                                          juce::Justification::centredLeft, 1, 0.6f);
                        continue;
                    }
                    const auto radius = juce::jmin (b.getHeight(), 22.0f * s) * 0.5f;
                    g.setColour (i == sel ? t.btnSel : t.btn);
                    g.fillRoundedRectangle (b, radius);
                    g.setColour (t.trim);
                    g.drawRoundedRectangle (b, radius, 1.0f);
                    g.setColour (i == sel && ! selectedText.isTransparent() ? selectedText : t.btnText);
                    g.setFont (ChipLook::font (11.0f * s));
                    if (i < (int) duties.size())
                    {
                        const auto text = b.removeFromBottom (19.0f * s);
                        const auto icon = b.reduced (10.0f * s, 7.0f * s);
                        g.strokePath (ChipLook::pulse (icon, duties[(size_t) i]), juce::PathStrokeType (2.0f * s));
                        g.drawFittedText (labels[i], text.toNearestInt(), juce::Justification::centredTop, 1, 0.7f);
                    }
                    else
                        g.drawFittedText (labels[i], b.reduced (4.0f * s, 0.0f).toNearestInt(), juce::Justification::centred, 1, 0.6f);
                }
                break;
            }
            case Kind::hslide:
            {
                // Guía de 16 px arriba; marcas y rótulos debajo; el capuchón estriado en la posición elegida
                const auto n = juce::jmax (2, labels.size()), sel = juce::jlimit (0, n - 1, index());
                const auto tr = slideTrack();
                if (armed)
                {
                    g.setColour (t.accent.withAlpha (0.45f));
                    g.fillRoundedRectangle (tr.expanded (4.0f * s), 10.0f * s);
                }
                g.setColour (t.screen);
                g.fillRoundedRectangle (tr, tr.getHeight() * 0.5f);
                g.setColour (t.blockEdge);
                g.drawRoundedRectangle (tr, tr.getHeight() * 0.5f, 1.0f);
                g.setFont (ChipLook::font (11.0f * s));
                for (int i = 0; i < n; ++i)
                {
                    const auto x = slideX (i, n);
                    g.setColour (t.silk2);
                    g.drawLine (x, tr.getBottom() + 4.0f * s, x, tr.getBottom() + 9.0f * s, 1.5f * s);
                    g.setColour (i == sel ? t.accent : t.silk2);
                    // Rótulo centrado en su marca, sin salirse del mando (los de los extremos se apoyan en el borde)
                    const auto lw = 64.0f * s;
                    const auto lx = juce::jlimit (r.getX(), juce::jmax (r.getX(), r.getRight() - lw), x - 0.5f * lw);
                    const auto just = lx <= r.getX() + 0.5f ? juce::Justification::centredLeft
                                    : lx >= r.getRight() - lw - 0.5f ? juce::Justification::centredRight : juce::Justification::centred;
                    g.drawFittedText (labels[i], juce::Rectangle<float> (lx, tr.getBottom() + 11.0f * s, lw, 16.0f * s).toNearestInt(), just, 1, 0.8f);
                }
                const auto cap = juce::Rectangle<float> (30.0f * s, 28.0f * s).withCentre ({ slideX (sel, n), tr.getCentreY() });
                g.setGradientFill (juce::ColourGradient (t.cap1, cap.getX(), cap.getY(), t.cap2, cap.getX(), cap.getBottom(), false));
                g.fillRoundedRectangle (cap, 4.0f * s);
                g.setColour (juce::Colours::black);
                g.drawRoundedRectangle (cap, 4.0f * s, 1.0f);
                g.setColour (t.trim);
                for (int k = -1; k <= 1; ++k)
                    g.drawLine (cap.getCentreX() + 8.0f * s * (float) k, cap.getY() + 6.0f * s, cap.getCentreX() + 8.0f * s * (float) k,
                                cap.getBottom() - 6.0f * s, 2.0f * s);
                break;
            }
            case Kind::toggle:
            {
                const auto on = value() > 0.5f;
                const auto track = juce::Rectangle<float> (r.getX() + 1.0f, r.getCentreY() - 11.0f * s, 56.0f * s, 22.0f * s);
                if (armed)
                {
                    g.setColour (t.accent.withAlpha (0.45f));
                    g.fillRoundedRectangle (track.expanded (3.0f * s), 5.0f * s);
                }
                g.setColour (t.screen);
                g.fillRoundedRectangle (track, 4.0f * s);
                const auto half = track.getWidth() * 0.5f;
                const auto thumb = juce::Rectangle<float> (track.getX() + (on ? half : 0.0f) + 3.0f * s, track.getY() + 2.0f * s,
                                                           half - 6.0f * s, track.getHeight() - 4.0f * s);
                g.setColour (t.accent);
                g.fillRoundedRectangle (thumb, 3.0f * s);
                g.setColour (t.trim);
                g.drawRoundedRectangle (thumb, 3.0f * s, 1.0f);
                g.setColour (t.silk);
                g.setFont (ChipLook::font (12.5f * s));
                g.drawText (on ? "ON" : "OFF", r.withLeft (track.getRight() + 8.0f * s), juce::Justification::centredLeft, false);
                break;
            }
        }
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
            return; // el menú contextual lo abre ParamMenu
        if (kind == Kind::toggle || kind == Kind::led || single())
        {
            VlLook::setGesture (*param, value() > 0.5f ? 0.0f : 1.0f);
            return;
        }
        if (kind == Kind::hslide) // pulsar o arrastrar lleva el capuchón a la posición más cercana
        {
            slideTo (e.position.x);
            return;
        }
        if (kind == Kind::segH || kind == Kind::segV) // pulsar un botón elige su opción
        {
            const auto n = juce::jmax (1, items());
            for (int i = 0; i < n; ++i)
                if (button (i, n).contains (e.position))
                    VlLook::setGesture (*param, (float) i / (float) juce::jmax (1, steps() - 1));
            return;
        }
        param->beginChangeGesture();
        gesture = true;
        dragStart = value();
        if (kind == Kind::vslider && ! track().expanded (14.0f * s, 8.0f * s).contains (e.position))
            return;
        if (kind == Kind::vslider) // fader: pulsar en la guía lleva el capuchón ahí
            param->setValueNotifyingHost (dragStart = snap (sliderValueAt (e.position.y)));
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (kind == Kind::hslide && ! e.mods.isPopupMenu())
        {
            slideTo (e.position.x);
            return;
        }
        if (! gesture)
            return;
        // Perilla y celda: 250 px de recorrido (fader: el alto de su guía); Mayúsculas, 5 veces más fino
        const auto travel = (e.mods.isShiftDown() ? 5.0f : 1.0f) * (kind == Kind::vslider ? track().getHeight() : 250.0f);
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
        if ((kind == Kind::knob || kind == Kind::cell || kind == Kind::vslider) && menu != nullptr)
            menu->askValue (*param, *this);
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (! WheelGate::armed (*this) || w.deltaY == 0.0f)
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
    int index() const { return PvLook::index (*param); }
    float value() const { return param->getValue(); }
    float snap (float v) const
    {
        v = juce::jlimit (0.0f, 1.0f, v);
        const auto n = steps();
        return n > 1 && n <= 128 ? std::round (v * (float) (n - 1)) / (float) (n - 1) : v;
    }
    // Botones: uno por rótulo; con dibujo propio y sin rótulos, uno por opción del parámetro
    int items() const { return labels.isEmpty() && drawItem ? steps() : labels.size(); }
    // Botonera de un solo botón con LED sobre un parámetro on/off: el botón lo conmuta y el LED dice si está encendido
    bool single() const { return ledButtons && labels.size() == 1 && steps() == 2; }
    // Botón i de n: en fila (segH), en columna (segV) o en rejilla de 'columns' por fila, con 6 px de diseño entre botones
    juce::Rectangle<float> button (int i, int n) const
    {
        const auto r = getLocalBounds().toFloat().reduced (1.0f);
        const auto gap = 6.0f * s;
        const auto cols = columns > 0 ? columns : kind == Kind::segV ? 1 : n;
        const auto rows = (n + cols - 1) / cols;
        const auto w = (r.getWidth() - gap * (float) (cols - 1)) / (float) cols;
        const auto h = (r.getHeight() - gap * (float) (rows - 1)) / (float) rows;
        return { r.getX() + (w + gap) * (float) (i % cols), r.getY() + (h + gap) * (float) (i / cols), w, h };
    }
    // Guía del fader: centrada, entre el rótulo de arriba y el valor de abajo
    juce::Rectangle<float> track() const
    {
        auto r = getLocalBounds().toFloat();
        r.removeFromTop (25.0f * s);
        r.removeFromBottom (26.0f * s);
        return juce::Rectangle<float> (6.0f * s, r.getHeight()).withCentre (r.getCentre());
    }
    // Interruptor deslizante: guía a lo ancho, 16 px de alto, 6 px bajo el borde de arriba; posición i de n a lo largo
    juce::Rectangle<float> slideTrack() const
    {
        const auto r = getLocalBounds().toFloat();
        return { r.getX() + 2.0f, r.getY() + 7.0f * s, r.getWidth() - 4.0f, 16.0f * s };
    }
    float slideX (int i, int n) const
    {
        const auto tr = slideTrack();
        return tr.getX() + 16.0f * s + (tr.getWidth() - 32.0f * s) * (float) i / (float) juce::jmax (1, n - 1);
    }
    void slideTo (float x)
    {
        const auto n = juce::jmax (2, labels.size());
        int best = 0;
        for (int i = 1; i < n; ++i)
            if (std::abs (slideX (i, n) - x) < std::abs (slideX (best, n) - x))
                best = i;
        if (best != index())
            VlLook::setGesture (*param, (float) best / (float) juce::jmax (1, steps() - 1));
    }
    float sliderValueAt (float y) const
    {
        const auto tr = track();
        return (tr.getBottom() - y) / juce::jmax (1.0f, tr.getHeight());
    }

    Kind kind;
    juce::RangedAudioParameter* param;
    std::unique_ptr<ParamMenu> menu;
    bool gesture = false, shownArmed = false;
    float dragStart = 0.0f, shown = -1.0f;
};

//==============================================================================
// Botón del panel (RESET, Sample..., Frame Macros...): píldora oscura con el texto de la consola. Con 'learn' y 'action',
// clic derecho = MIDI Learn de esa acción (RESET = PANIC)
struct ChipButton : MidiActionButton<juce::Button>
{
    ChipButton() : MidiActionButton<juce::Button> (juce::String()) {}

    const ChipTheme* theme = &ChipLook::theme (ChipLook::nes);
    juce::String text;
    float s = 1.0f;

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        const auto& t = *theme;
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        if (down) r.translate (0.0f, 1.0f);
        g.setColour (down ? t.btn.darker (0.3f) : over ? t.btn.brighter (0.25f) : t.btn);
        g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (t.trim);
        g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
        g.setColour (t.btnText);
        g.setFont (ChipLook::font (11.5f * s));
        g.drawFittedText (text, r.reduced (8.0f * s, 0.0f).toNearestInt(), juce::Justification::centred, 1, 0.7f);
    }
};

//==============================================================================
class ChipPanel : public juce::Component, public RackSurface, public juce::TooltipClient, private juce::Timer
{
public:
    static constexpr float designW = 1600.0f, designH = 470.0f;

    std::function<void (int)> onModelPicked; // lo pone el editor: carga el preset representativo del modelo elegido
    std::function<void()> onSample, onMacros; // ídem: diálogos Sample... (DPCM de usuario) y Frame Macros...

    explicit ChipPanel (KoniSynthProcessor& p) : koni (p)
    {
        using K = ChipControl::Kind;
        const auto add = [this] (const char* id, K k, float x, float y, float w, float h, const juce::String& tip = {}) -> ChipControl&
        {
            auto& c = *controls.emplace_back (std::make_unique<ChipControl> (koni, id, k, tip.isNotEmpty() ? tip : paramTooltip (koni.apvts, id)));
            addAndMakeVisible (c);
            places.push_back ({ x, y, w, h });
            return c;
        };
        const auto addition = [this] (const char* id) { return paramTooltip (koni.apvts, id) + " Not on the original."; };

        // Consola (rectángulos en px de diseño: x, y, ancho, alto)
        add ("chipFilter", K::toggle, 34, 270, 120, 22,
             paramTooltip (koni.apvts, "chipFilter") + " The filter is the console's own; switching it off is not on the original.");
        // Pulsos
        auto& duty = add ("chipDuty", K::segH, 324, 70, 432, 58);
        duty.labels = { "12.5 %", "25 %", "50 %", "75 %" };
        duty.duties = { 0.125f, 0.25f, 0.5f, 0.75f };
        add ("chipSweep", K::knob, 556, 134, 88, 90).title = "SWEEP";
        add ("chipSweepRate", K::knob, 656, 134, 88, 90).title = "S.RATE";
        // Ruido
        add ("chipNoiseMode", K::segV, 1054, 68, 152, 96).labels = { "LONG", "SHORT" };
        // Volumen y envolvente (NES: $4000 / $4004 / $400C; Game Boy: NRx2)
        add ("chipVolume", K::knob, 322, 306, 100, 104).title = "VOLUME";
        envelope = &add ("chipEnvelope", K::segV, 438, 320, 216, 80);
        add ("chipEnvRate", K::knob, 658, 306, 100, 104).title = "RATE";
        // Driver del juego (añadido)
        add ("chipArp", K::segH, 794, 312, 176, 30, addition ("chipArp")).labels = { "OFF", "UP", "DOWN" };
        add ("chipArpSpeed", K::knob, 978, 286, 76, 80, addition ("chipArpSpeed")).title = "ARP SPD";
        add ("chipVelocity", K::toggle, 1130, 402, 90, 22, addition ("chipVelocity"));
        add ("chipVibDepth", K::knob, 788, 360, 76, 82, addition ("chipVibDepth")).title = "VIB";
        add ("chipVibRate", K::knob, 870, 360, 76, 82, addition ("chipVibRate")).title = "VIB RATE";
        add ("chipVibDelay", K::knob, 960, 360, 76, 82, addition ("chipVibDelay")).title = "VIB DELAY";
        add ("chipRelease", K::knob, 1048, 360, 76, 82, addition ("chipRelease")).title = "RELEASE";

        // Solo NES y Famicom: DMC y cartucho VRC6
        nesOnly.push_back (&add ("chipDpcmLoop", K::toggle, 1454, 80, 110, 22));
        auto& expansion = add ("chipExpansion", K::segH, 1254, 322, 150, 30);
        expansion.labels = { "NONE", "VRC6" };
        auto& vrc6Duty = add ("chipVrc6Duty", K::knob, 1484, 290, 92, 82);
        vrc6Duty.title = "PULSE DUTY";
        auto& overdrive = add ("chipVrc6Overdrive", K::toggle, 1470, 402, 90, 22, addition ("chipVrc6Overdrive"));
        for (auto* c : { &expansion, &vrc6Duty, &overdrive })
        {
            nesOnly.push_back (c);
            cartridge.push_back (c);
        }
        // Solo Game Boy: nivel del canal de onda (NR32), matriz NR51 y salida
        gbOnly.push_back (&add ("chipWaveLevel", K::segH, 922, 174, 94, 32));
        gbOnly.back()->labels = { "100", "50", "25" };
        static const char* pans[] = { "chipPan1", "chipPan2", "chipPan3", "chipPan4" };
        for (int r = 0; r < 4; ++r)
        {
            gbOnly.push_back (&add (pans[r], K::segH, 1348, 54.0f + 42.0f * (float) r, 224, 28));
            gbOnly.back()->labels = { "CENTER", "LEFT", "RIGHT", "OFF" };
        }
        gbOnly.push_back (&add ("chipOutput", K::segV, 1244, 308, 160, 84));
        gbOnly.back()->labels = { "HEADPHONES", "SPEAKER" };

        // Desplegables: MODEL (por año, con el texto de cada consola), KEYS PLAY (añadido), muestra de la DMC, onda del CH3
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (koni.apvts.getParameter ("chipModel")))
            modelBox.addItemList (choice->choices, 1);
        // Desplegable por año (Layout.h): Famicom 1983, NES NTSC 1985, NES PAL 1986, PAL Unadapted 1986 (junto a la NES PAL),
        // Game Boy 1989, GB Color 1998. El índice del parámetro (presets, automatización) no cambia.
        // Datos de cada chip: NESdev (CPU, 2A03, APU Mixer), Pan Docs (Specifications, Audio details), AtariAge (ports PAL)
        modelBox.displayOrder = { 2, 0, 1, 5, 3, 4 };
        modelBox.itemTooltips = {
            "Ricoh RP2A03, US NES. CPU 1.789773 MHz. 2 pulse channels (12.5/25/50/75 % duty), triangle, noise (long "
            "32767-step or metallic 93-step mode) and 1-bit DPCM. Output filters: high-pass 90 Hz + 440 Hz, low-pass 14 kHz "
            "(thinner bass than the Famicom). Sound driver at 60.10 Hz.",
            "Ricoh RP2A07, European NES. CPU 1.662607 MHz, with its own noise, DPCM and frame-counter tables. Same "
            "channels and filters as the NTSC NES. Sound driver at 50.01 Hz: vibrato, arpeggios and envelopes run 17 % "
            "slower. Notes are retuned to the PAL clock (unadapted Japanese ports played ~17 % slower and lower).",
            "Ricoh RP2A03, Japanese Famicom: same chip as the NTSC NES. Only a 37 Hz high-pass filter, so the bass is "
            "fuller. Expansion sound: VRC6 here (Expansion = VRC6); VRC7 in the OPL engine; N163 and FDS are not emulated.",
            "DMG-CPU (Sharp, SM83 core), original Game Boy. Clock 4.194304 MHz. Pulse 1 with hardware sweep, pulse 2 "
            "(12.5/25/50/75 %), 32-sample 4-bit wave channel (the crunchy bass) and noise. Output capacitor: soft high-pass "
            "(charge factor 0.999958 per cycle).",
            "CPU CGB (Sharp, SM83 core), Game Boy Color. Same 4 sound channels and output capacitor (0.999958 per cycle) "
            "as the DMG; the stronger CGB value from an early draft has no measurements and is not used.",
            "Ricoh RP2A07 playing a Japanese/US game that was not adapted for Europe: the game writes pitch values made "
            "for the 1.789773 MHz NTSC clock, so on the 1.662607 MHz PAL chip everything sounds 127.6 cents (~1.3 "
            "semitones) lower, and its 50.01 Hz driver makes vibrato and arpeggios ~17 % slower. The classic sound of "
            "many early PAL releases." };
        modelAttachment = std::make_unique<PickComboAttachment> (*koni.apvts.getParameter ("chipModel"), modelBox,
                                                                 [this] (int model) { if (onModelPicked) onModelPicked (model); });
        modelBox.setTooltip ("MODEL: " + paramTooltip (koni.apvts, "chipModel"));
        modelMenu = std::make_unique<ParamMenu> (koni.apvts, "chipModel", modelBox);
        addAndMakeVisible (modelBox);
        attachCombo (voiceBox, "chipVoice", addition ("chipVoice"));
        // KEYS PLAY ofrece solo los canales del chip elegido: DPCM en NES / Famicom (ChipEngine.h:181); VRC6 en Famicom, con o
        // sin la expansión puesta: elegir una voz VRC6 la pone (sin ella no suena: ChipEngine::vrc6Active). Índices de
        // chipVoice: 0 Pulse, 1 Triangle / Wave, 2 Noise, 3 Poly, 4 MIDI Channels, 5 DPCM, 6 VRC6 Pulse, 7 VRC6 Saw, 8 Poly + VRC6
        voiceBox.itemVisible = [this] (int i)
        {
            const auto family = ChipLook::familyOf (modelIndex());
            const auto gb = family == ChipLook::dmg || family == ChipLook::cgb;
            if (i == 5) return ! gb;
            if (i >= 6) return family == ChipLook::famicom;
            return true;
        };
        voiceBox.itemText = [this] (int i)
        {
            const auto family = ChipLook::familyOf (modelIndex());
            const auto gb = family == ChipLook::dmg || family == ChipLook::cgb;
            if (i == 1) return juce::String (gb ? "Wave" : "Triangle");
            return voiceBox.getItemText (i);
        };
        voiceBox.onPick = [this] (int i) { if (i >= 6) enableVrc6(); };
        attachCombo (dpcmBox, "chipDpcm", paramTooltip (koni.apvts, "chipDpcm"));
        attachCombo (waveBox, "chipWave", paramTooltip (koni.apvts, "chipWave"));

        sampleButton.text = "SAMPLE...";
        sampleButton.setTooltip ("This engine's own user sample for SAMPLE = User Sample: load a sound (WAV, AIFF, FLAC, OGG, .sf2) to "
                                 "convert to 1-bit DPCM, or a .dmc file to play as it is. Not on the original.");
        sampleButton.onClick = [this] { if (onSample) onSample(); };
        addAndMakeVisible (sampleButton);
        macrosButton.text = "FRAME MACROS...";
        macrosButton.setTooltip ("Per-frame macros (volume, arpeggio, pitch, duty), as in FamiTracker and Furnace: sound effects and "
                                 "instruments that change every video frame. Not on the original (the game's sound driver).");
        macrosButton.onClick = [this] { if (onMacros) onMacros(); };
        addAndMakeVisible (macrosButton);
        // RESET de la consola (NES y Famicom lo tienen junto a POWER; la Game Boy solo tiene el interruptor POWER): reinicia el
        // juego y con él calla el chip. Aquí, el PANIC del editor (mismas acción y MIDI Learn)
        resetButton.text = "RESET";
        resetButton.setTooltip ("RESET: on the NES and the Famicom it restarts the game, which silences the chip (the Game Boy has "
                                "only its POWER switch). Here it is PANIC: silences everything at once (all notes off and effect "
                                "tails cleared). Right-click: MIDI Learn.");
        resetButton.learn = &koni.midiLearn;
        resetButton.action = MidiLearn::actionPanic;
        resetButton.onClick = [this] { koni.requestPanic(); };
        addAndMakeVisible (resetButton);

        applyModel (modelIndex());
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        const auto& t = *theme;
        const auto family = ChipLook::familyOf (shownModel);
        const auto gb = family == ChipLook::dmg || family == ChipLook::cgb;
        const auto box = [this] (float x, float y, float w, float h) { return juce::Rectangle<float> (x * sx, y * sy, w * sx, h * sy); };
        // Texto: y es el centro de la línea; x el borde izquierdo (o el centro / el borde derecho según j)
        const auto text = [&] (const juce::String& str, float x, float y, float px, juce::Colour c, float width,
                               juce::Justification j = juce::Justification::centredLeft)
        {
            g.setColour (c);
            g.setFont (ChipLook::font (px * s));
            const auto w = width * sx, h = px * s * 1.5f;
            const auto left = j == juce::Justification::centred ? x * sx - 0.5f * w : j == juce::Justification::centredRight ? x * sx - w : x * sx;
            g.drawFittedText (str, juce::Rectangle<float> (left, y * sy - 0.5f * h, w, h).toNearestInt(), j, 1, 0.7f);
        };
        const auto block = [&] (float x, float y, float w, float h, const juce::String& title, const juce::String& sub = {})
        {
            const auto r = box (x, y, w, h);
            g.setColour (t.block);
            g.fillRoundedRectangle (r, 6.0f * s);
            g.setColour (t.blockEdge);
            g.drawRoundedRectangle (r, 6.0f * s, 1.0f);
            text (title, x + 12, y + 17, 14, t.silk, w * 0.62f);
            if (sub.isNotEmpty())
                text (sub, x + w - 12, y + 17, 11.5f, t.silk2, w * 0.4f, juce::Justification::centredRight);
        };
        // Recuadro discontinuo de lo añadido, con su rótulo sobre el borde de arriba, a la derecha
        const auto dashed = [&] (float x, float y, float w, float h, const juce::String& caption = "NOT ON THE ORIGINAL")
        {
            juce::Path p;
            p.addRoundedRectangle (box (x, y, w, h), 5.0f * s);
            juce::Path d;
            const float dash[] = { 6.0f * s, 3.0f * s };
            juce::PathStrokeType (1.6f * s).createDashedStroke (d, p, dash, 2);
            g.setColour (t.addition);
            g.fillPath (d);
            g.setFont (ChipLook::font (10.5f * s));
            const auto cw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), caption) + 12.0f * s;
            const auto tag = juce::Rectangle<float> (cw, 15.0f * s).withPosition ((x + w - 8.0f) * sx - cw, y * sy - 7.5f * s);
            g.setColour (t.body);
            g.fillRoundedRectangle (tag, 3.0f * s);
            g.setColour (t.addition);
            g.drawText (caption, tag, juce::Justification::centred, false);
        };
        // monitor: LED verde que se enciende mientras el canal suena; si no, el rojo de la consola (POWER)
        const auto led = [&] (float x, float y, bool on, const juce::String& label, juce::Colour ink, bool monitor = true)
        {
            const auto c = juce::Point<float> (x * sx, y * sy);
            const auto r = 6.0f * s;
            g.setColour (t.trim);
            g.fillEllipse (juce::Rectangle<float> (2.0f * r + 4.0f * s, 2.0f * r + 4.0f * s).withCentre (c));
            g.setColour (monitor ? (on ? MonitorLed::on : MonitorLed::off) : (on ? t.led : juce::Colour (0xff4a1612)));
            g.fillEllipse (juce::Rectangle<float> (2.0f * r, 2.0f * r).withCentre (c));
            if (on)
            {
                g.setColour (juce::Colour (0xffffd0c0).withAlpha (0.8f));
                g.fillEllipse (juce::Rectangle<float> (r * 0.66f, r * 0.66f).withCentre (c - juce::Point<float> (2.0f * s, 2.0f * s)));
            }
            if (label.isNotEmpty())
                text (label, x + 13, y, 12, ink, 70);
        };

        // Caja y su filete inferior (Famicom: granate con línea dorada; NES: franja gris oscura)
        const auto all = getLocalBounds().toFloat();
        g.setColour (t.body);
        g.fillRoundedRectangle (all, 12.0f * s);
        const auto strip = family == ChipLook::famicom ? 10.0f : family == ChipLook::nes ? 12.0f : 0.0f;
        if (strip > 0.0f)
        {
            g.setColour (t.trim);
            g.fillRect (box (0, designH - strip, designW, strip));
            if (family == ChipLook::famicom)
            {
                g.setColour (t.accent);
                g.fillRect (box (0, designH - 12, designW, 2));
            }
        }
        g.setColour (t.edge);
        g.drawRoundedRectangle (all.reduced (0.75f), 12.0f * s, 1.5f);

        // ---- Columna de la consola
        const auto colH = designH - 28 - (strip > 0.0f ? 10.0f : 0.0f);
        g.setColour (t.body2);
        g.fillRoundedRectangle (box (14, 14, 286, colH), 6.0f * s);
        g.setColour (t.blockEdge);
        g.drawRoundedRectangle (box (14, 14, 286, colH), 6.0f * s, 1.0f);
        const auto& info = modelInfo (shownModel);
        // Los rótulos llevan UTF-8 (·, ≈, −): juce::String desde const char* solo admite ASCII
        // Marca en texto plano (sin logotipo), encima del nombre de la consola
        text ("NINTENDO", 28, 24, 11, t.silk2, 258);
        text (juce::String::fromUTF8 (info.name), 28, 42, 24, family == ChipLook::cgb ? t.accent : t.trim, 258);
        text (juce::String::fromUTF8 (info.chip), 28, 63, 13, t.silk2, 258);
        text ("MODEL", 28, 80, 13, t.silk, 120);
        for (int i = 0; i < 3; ++i)
            text (juce::String::fromUTF8 (info.lines[i]), 28, 146.0f + 18.0f * (float) i, 12, t.silk2, 258);
        led (38, 210, true, "POWER", t.silk, false);
        dashed (22, 236, 270, 156);
        text (gb ? "OUTPUT CAPACITOR" : "CONSOLE FILTER", 34, 258, 13, t.silk, 240);
        text ("KEYS PLAY (VOICE)", 34, 322, 13, t.silk, 240);
        // Rejilla de ventilación
        {
            const auto grille = box (26, 404, 262, colH - 400);
            g.saveState();
            g.reduceClipRegion (grille.toNearestInt());
            g.setColour (t.vent);
            g.fillRoundedRectangle (grille, 4.0f * s);
            g.setColour (t.ventDark);
            for (auto y = grille.getY() + 4.0f * s; y < grille.getBottom(); y += 10.0f * s)
                g.fillRoundedRectangle (grille.getX(), y, grille.getWidth(), 3.0f * s, 1.5f * s);
            g.restoreState();
        }

        // ---- Pulsos
        block (310, 14, 460, 212, juce::String::fromUTF8 (gb ? "CH1 PULSE \xc2\xb7 CH2 PULSE" : "PULSE 1 \xc2\xb7 PULSE 2"));
        led (gb ? 560.0f : 520.0f, 31, sounding (0), gb ? "CH1" : "P1", t.silk);
        led (gb ? 620.0f : 580.0f, 31, sounding (1), gb ? "CH2" : "P2", t.silk);
        text ("DUTY", 324, 58, 13, t.silk, 100);
        text ("HARDWARE SWEEP", 324, 166, 13, t.silk, 220);
        text (gb ? "CH1 ONLY" : "BOTH PULSES", 324, 184, 12, t.silk2, 220);
        text (juce::CharPointer_UTF8 ("\xe2\x88\x92 = UPWARDS, 0 = OFF"), 324, 202, 12, t.silk2, 220);

        // ---- Triángulo (NES) o canal de onda (Game Boy, en el marco oscuro de la pantalla con el LCD)
        if (gb)
        {
            const auto light = juce::Colour (0xffe8e6f0);
            g.setColour (t.trim);
            g.fillRoundedRectangle (box (780, 14, 250, 212), 6.0f * s);
            text (juce::CharPointer_UTF8 ("CH3 WAVE \xc2\xb7 32 \xc3\x97 4-BIT"), 792, 31, 14, light, 190);
            led (1006, 31, sounding (2), {}, light);
            const auto lcd = box (794, 48, 222, 96);
            g.setColour (t.lcd);
            g.fillRoundedRectangle (lcd, 3.0f * s);
            // La wave RAM que carga el canal 3: 32 muestras de 4 bits (0-15), en píxeles
            const auto wave = ChipEngine::waveRamFor (shownWave, family == ChipLook::cgb);
            const auto area = lcd.reduced (8.0f * sx, 8.0f * sy);
            const auto cw = area.getWidth() / 32.0f, ch = area.getHeight() / 16.0f;
            g.setColour (t.lcdInk);
            for (int i = 0; i < 32; ++i)
                for (int v = 0; v <= wave[(size_t) i]; ++v)
                    g.fillRect (juce::Rectangle<float> (area.getX() + cw * (float) i, area.getBottom() - ch * (float) (v + 1), cw, ch).reduced (0.6f));
            text ("WAVE", 794, 160, 13, light, 110);
            text ("LEVEL %", 922, 160, 13, light, 100);
        }
        else
        {
            block (780, 14, 250, 212, "TRIANGLE");
            led (1006, 31, sounding (2), {}, t.silk);
            const auto screen = box (794, 50, 222, 104);
            g.setColour (t.screen);
            g.fillRoundedRectangle (screen, 4.0f * s);
            // 32 pasos 15 -> 0 -> 15 (nesdev APU_Triangle; ChipEngine.h:11)
            const auto area = box (806, 64, 198, 76);
            juce::Path stairs;
            for (int i = 0; i < 32; ++i)
            {
                const auto v = i < 16 ? 15 - i : i - 16;
                const auto y = area.getY() + area.getHeight() * (float) v / 15.0f;
                const auto x0 = area.getX() + area.getWidth() * (float) i / 32.0f, x1 = area.getX() + area.getWidth() * (float) (i + 1) / 32.0f;
                if (i == 0) stairs.startNewSubPath (x0, y); else stairs.lineTo (x0, y);
                stairs.lineTo (x1, y);
            }
            g.setColour (t.screenText);
            g.strokePath (stairs, juce::PathStrokeType (2.0f * s));
            text (juce::CharPointer_UTF8 ("32 STEPS 15 \xe2\x86\x92 0 \xe2\x86\x92 15"), 794, 172, 12, t.silk2, 222);
            text ("NO VOLUME CONTROL", 794, 190, 12, t.silk2, 222);
            text ("FREEZES IN PLACE WHEN STOPPED", 794, 208, 12, t.silk2, 222);
        }

        // ---- Ruido
        block (1040, 14, 180, 212, gb ? "CH4 NOISE" : "NOISE");
        led (1196, 31, sounding (3), {}, t.silk);
        text ("MODE", 1054, 58, 13, t.silk, 100);
        text (gb ? "15/7-BIT LFSR" : "15-BIT LFSR", 1054, 184, 12, t.silk2, 156);
        text ("KEYS PICK THE PERIOD", 1054, 202, 12, t.silk2, 156);

        // ---- DMC (NES) o NR51 (Game Boy)
        if (gb)
        {
            block (1230, 14, 356, 212, juce::CharPointer_UTF8 ("STEREO \xc2\xb7 NR51"));
            static const char* names[] = { "CH1 PULSE", "CH2 PULSE", "CH3 WAVE", "CH4 NOISE" };
            for (int r = 0; r < 4; ++r)
                text (names[r], 1244, 68.0f + 42.0f * (float) r, 13, t.silk, 100);
        }
        else
        {
            block (1230, 14, 356, 212, juce::CharPointer_UTF8 ("DMC \xc2\xb7 1-BIT DPCM"), juce::CharPointer_UTF8 ("16 RATES \xc2\xb7 7-BIT LEVEL"));
            text ("SAMPLE", 1244, 66, 13, t.silk, 120);
            text ("LOOP", 1454, 70, 13, t.silk, 100);
            text (juce::CharPointer_UTF8 ("KIT: ONE DRUM PER KEY \xc2\xb7 OTHERS: KEY = RATE"), 1244, 130, 12, t.silk2, 330);
            text ("FACTORY SAMPLES SYNTHESIZED BY KONISYNTH", 1244, 148, 12, t.silk2, 330);
            dashed (1238, 168, 340, 50);
            text (juce::CharPointer_UTF8 ("user sample \xe2\x86\x92 DPCM, or a .dmc"), 1382, 195, 12, t.silk2, 190);
        }

        // ---- Volumen y envolvente
        const auto y2 = 236.0f, h2 = designH - 14.0f - y2 - (strip > 0.0f ? 10.0f : 0.0f);
        block (310, y2, 460, h2, juce::CharPointer_UTF8 ("VOLUME \xc2\xb7 ENVELOPE"),
               gb ? juce::String ("NRx2") : juce::String (juce::CharPointer_UTF8 ("$4000 \xc2\xb7 $4004 \xc2\xb7 $400C")));
        text (gb ? "CH1, CH2 AND CH4 (CH3: LEVEL)" : "PULSES AND NOISE (TRIANGLE: NONE)", 322, 274, 12, t.silk2, 440);
        text ("ENVELOPE", 438, 312, 13, t.silk, 216);
        text (gb ? juce::String (juce::CharPointer_UTF8 ("1-7 \xc2\xb7 64 Hz / RATE")) : juce::String (juce::CharPointer_UTF8 ("\xe2\x89\x88" "240 Hz / (RATE+1)")),
              708, 428, 12, t.silk2, 130, juce::Justification::centred);

        // ---- Driver del juego (añadido)
        block (780, y2, 440, h2, juce::CharPointer_UTF8 ("SOUND DRIVER \xc2\xb7 PER FRAME"));
        dashed (784, y2 + 4, 432, h2 - 8);
        text ("GAME SOFTWARE, " + juce::String (info.driverHz), 792, 274, 12, t.silk2, 280);
        text ("ARP", 794, 304, 13, t.silk, 100);
        text ("VELOCITY", 1130, 392, 13, t.silk, 90);

        // ---- Cartucho VRC6 (NES; suena solo en la Famicom) o salida de la Game Boy
        if (gb)
        {
            block (1230, y2, 356, h2, juce::CharPointer_UTF8 ("SPEAKER \xc2\xb7 PHONES"));
            text ("OUTPUT", 1244, 300, 13, t.silk, 120);
            text ("PHONES: STEREO (NR51)", 1244, 420, 12, t.silk2, 170);
            text ("SPEAKER: MONO L+R", 1244, 438, 12, t.silk2, 170);
            // Ranuras del altavoz, en diagonal
            const auto grille = box (1416, y2 + 34, 156, h2 - 48);
            g.saveState();
            g.reduceClipRegion (grille.toNearestInt());
            g.setColour (t.body2);
            g.fillRect (grille);
            g.setColour (t.ventDark);
            const auto step = 22.0f * s;
            for (auto k = -grille.getHeight(); k < grille.getWidth() + grille.getHeight(); k += step)
            {
                juce::Path slot;
                slot.addRoundedRectangle (-60.0f * s, -3.0f * s, grille.getWidth() + grille.getHeight() + 120.0f * s, 6.0f * s, 3.0f * s);
                slot.applyTransform (juce::AffineTransform::rotation (juce::degreesToRadians (-30.0f))
                                         .translated (grille.getX() + k - grille.getHeight(), grille.getBottom()));
                g.fillPath (slot);
            }
            g.restoreState();
        }
        else
        {
            const auto famicomCart = family == ChipLook::famicom;
            if (! famicomCart)
                g.beginTransparencyLayer (0.35f);
            g.setColour (juce::Colour (0xff2a2a2c));
            g.fillRoundedRectangle (box (1230, y2, 356, h2), 14.0f * s);
            g.setColour (t.block);
            g.fillRoundedRectangle (box (1242, y2 + 8, 332, h2 - 20), 4.0f * s);
            text (juce::CharPointer_UTF8 ("CARTRIDGE \xc2\xb7 KONAMI VRC6"), 1254, y2 + 24, 14, t.silk, 310);
            led (1264, y2 + 50, sounding (5), "VRC6 P1", t.silk);
            led (1348, y2 + 50, sounding (6), "VRC6 P2", t.silk);
            led (1432, y2 + 50, sounding (7), "SAW", t.silk);
            text ("EXPANSION", 1254, y2 + 78, 13, t.silk, 150);
            if (famicomCart)
                text ("2 PULSES (12-BIT, DUTY n/16) + 8-BIT SAW", 1254, y2 + 148, 12, t.silk2, 310);
            dashed (1248, y2 + 160, 320, 34);
            text ("SAW OVERDRIVE (A > 42)", 1260, y2 + 177, 13, t.silk, 200);
            if (! famicomCart)
            {
                g.endTransparencyLayer();
                // Aviso: en la NES no hay audio de expansión (sin modificar la consola)
                const auto note = box (1248, y2 + 136, 320, 24);
                g.setColour (t.trim);
                g.fillRoundedRectangle (note, 4.0f * s);
                text (juce::CharPointer_UTF8 ("FAMICOM ONLY \xc2\xb7 NO EXPANSION AUDIO ON THE NES"), 1408, y2 + 148, 11.5f,
                      juce::Colour (0xfff0f0ec), 310, juce::Justification::centred);
            }
        }

        // Bloques que tocan las teclas (KEYS PLAY): borde claro. Poly: los 2 pulsos y el triángulo / onda; MIDI Channels: todos
        // los canales de la consola (y el cartucho con VRC6); Poly + VRC6: también el cartucho. Un canal que el chip elegido no
        // tiene (DPCM en Game Boy, VRC6 sin la expansión) no se marca
        {
            const auto v = juce::jlimit (0, 8, (int) raw ("chipVoice"));
            const auto vrc6 = family == ChipLook::famicom && raw ("chipExpansion") > 0.5f;
            const auto pulse = box (310, 14, 460, 212), tri = box (780, 14, 250, 212), noise = box (1040, 14, 180, 212),
                       dmc = box (1230, 14, 356, 212), cart = box (1230, y2, 356, h2);
            std::vector<juce::Rectangle<float>> marked;
            switch (v)
            {
                case 0: marked = { pulse }; break;
                case 1: marked = { tri }; break;
                case 2: marked = { noise }; break;
                case 3: marked = { pulse, tri }; break;
                case 4: marked = { pulse, tri, noise }; if (! gb) marked.push_back (dmc); if (vrc6) marked.push_back (cart); break;
                case 5: if (! gb) marked = { dmc }; break;
                case 6: case 7: if (vrc6) marked = { cart }; break;
                default: marked = { pulse, tri }; if (vrc6) marked.push_back (cart); break;
            }
            g.setColour (t.silk.withAlpha (0.7f));
            for (const auto& r : marked)
                g.drawRoundedRectangle (r.expanded (2.5f * s), 8.0f * s, 2.0f * s);
        }
        // Skin claro (Modern): la carcasa crema de la Famicom casi se confunde con el crema del fondo (#e4ddcf); un velo negro
        // del 7 % la oscurece (y el resto del dibujo en proporción), como el panel SNES. Las perillas y mandos (hijos) no cambian
        if (Skin::lightSkin() && family == ChipLook::famicom)
        {
            g.setColour (juce::Colours::black.withAlpha (0.07f));
            g.fillRect (getLocalBounds());
        }
    }

    // Cabecera de un canal (o su LED en el cartucho): un clic hace que las teclas toquen ese canal (KEYS PLAY = chipVoice)
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (const auto v = voiceAt (e.position); v >= 0 && ! e.mods.isPopupMenu())
            if (auto* p = koni.apvts.getParameter ("chipVoice"))
            {
                if (v >= 6)
                    enableVrc6();
                VlLook::setGesture (*p, p->convertTo0to1 ((float) v));
            }
    }

    // Elegir una voz VRC6 pone el cartucho (chipExpansion = VRC6) si no estaba: sin él, esas voces no suenan
    void enableVrc6()
    {
        if (raw ("chipExpansion") < 0.5f)
            if (auto* p = koni.apvts.getParameter ("chipExpansion"))
                VlLook::setGesture (*p, 1.0f);
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        setMouseCursor (voiceAt (e.position) >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    }

    juce::String getTooltip() override
    {
        const auto mouse = getMouseXYRelative().toFloat();
        if (p2LedArea().contains (mouse))
            return "Green LED: lights while pulse 2 sounds. The keys play it with KEYS PLAY = Poly (2 pulses + triangle/wave) or MIDI "
                   "Channels (MIDI channel 2); Pulse alone plays pulse 1.";
        const auto v = voiceAt (mouse);
        if (v < 0)
            return {};
        static const char* names[] = { "Pulse", "Triangle / Wave", "Noise", "", "", "DPCM (NES)", "VRC6 Pulse", "VRC6 Saw" };
        return juce::String ("Click: the keys play this channel (KEYS PLAY = ") + names[v] + "). The green LEDs light while each "
               "channel sounds; Poly and MIDI Channels are in the KEYS PLAY menu.";
    }

    bool inertAt (juce::Point<int> p) const override { return voiceAt (p.toFloat()) < 0; }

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
        modelBox.setBounds (box (28, 94, 258, 32));
        voiceBox.setBounds (box (34, 334, 246, 32));
        dpcmBox.setBounds (box (1244, 76, 190, 32));
        waveBox.setBounds (box (794, 174, 118, 32));
        sampleButton.s = macrosButton.s = resetButton.s = s;
        resetButton.setBounds (box (186, 198, 100, 26));
        sampleButton.setBounds (box (1250, 178, 120, 30));
        macrosButton.setBounds (box (1070, 302, 140, 30));
    }

private:
    struct Place { float x, y, w, h; };
    struct ModelInfo { const char* name; const char* chip; const char* lines[3]; const char* driverHz; };

    // Rótulo de cada modelo (índice de chipModel). Relojes, frecuencias del driver y filtros: ChipEngine.h:9-27 (nesdev, Pan
    // Docs, SameBoy). 28 Hz del condensador de la Game Boy = (1 - 0,999958) × 4 194 304 / 2π. −127,6 ct = 1200 · log2
    // (1,789773 / 1,662607)
    static const ModelInfo& modelInfo (int model)
    {
        static const ModelInfo infos[6] = {
            { "NES", "RICOH RP2A03 \xc2\xb7 1985", { "CPU 1.789773 MHz", "DRIVER 60.10 Hz \xc2\xb7 MONO", "OUTPUT: HP 90 + 440 Hz, LP 14 kHz" }, "60.10 Hz" },
            { "NES", "RICOH RP2A07 \xc2\xb7 1986 \xc2\xb7 PAL", { "CPU 1.662607 MHz", "DRIVER 50.01 Hz \xc2\xb7 MONO", "OUTPUT: HP 90 + 440 Hz, LP 14 kHz" }, "50.01 Hz" },
            { "FAMICOM", "RICOH RP2A03 \xc2\xb7 1983", { "CPU 1.789773 MHz", "DRIVER 60.10 Hz \xc2\xb7 MONO", "OUTPUT: HIGH-PASS 37 Hz" }, "60.10 Hz" },
            { "GAME BOY", "DMG-CPU \xc2\xb7 SM83 \xc2\xb7 1989", { "CLOCK 4.194304 MHz", "DRIVER 59.73 Hz \xc2\xb7 STEREO", "OUTPUT CAPACITOR \xe2\x89\x88 28 Hz" }, "59.73 Hz" },
            { "GAME BOY COLOR", "CPU CGB \xc2\xb7 SM83 \xc2\xb7 1998", { "CLOCK 4.194304 MHz", "DRIVER 59.73 Hz \xc2\xb7 STEREO", "OUTPUT CAPACITOR \xe2\x89\x88 28 Hz" }, "59.73 Hz" },
            { "NES", "RICOH RP2A07 \xc2\xb7 1986 \xc2\xb7 PAL", { "CPU 1.662607 MHz", "NTSC GAME UNADAPTED: \xe2\x88\x92" "127.6 ct", "DRIVER 50.01 Hz \xc2\xb7 MONO" }, "50.01 Hz" } };
        return infos[juce::jlimit (0, 5, model)];
    }

    // Índice de chipVoice del canal cuya cabecera está bajo p (-1: ninguno). Cabeceras de 34 px de diseño de los bloques
    // PULSE, TRIANGLE / WAVE, NOISE y DMC (no en Game Boy); en el cartucho, la fila de los LED: VRC6 P1/P2 o SAW (solo Famicom)
    int voiceAt (juce::Point<float> p) const
    {
        const auto family = ChipLook::familyOf (shownModel);
        const auto gb = family == ChipLook::dmg || family == ChipLook::cgb;
        // El LED de P2 / CH2 no elige nada (ninguna opción toca solo el pulso 2): fuera de la zona de la cabecera PULSE
        if (p2LedArea().contains (p))
            return -1;
        struct Hit { float x, y, w, h; int voice; bool active; };
        const Hit hits[] = { { 310, 14, 460, 34, 0, true }, { 780, 14, 250, 34, 1, true }, { 1040, 14, 180, 34, 2, true },
                             { 1230, 14, 356, 34, 5, ! gb }, { 1254, 274, 166, 24, 6, family == ChipLook::famicom },
                             { 1424, 274, 90, 24, 7, family == ChipLook::famicom } };
        for (const auto& h : hits)
            if (h.active && juce::Rectangle<float> (h.x * sx, h.y * sy, h.w * sx, h.h * sy).contains (p))
                return h.voice;
        return -1;
    }

    // LED de P2 (NES) / CH2 (Game Boy) con su rótulo, en la cabecera PULSE (mismas posiciones que paint)
    juce::Rectangle<float> p2LedArea() const
    {
        const auto family = ChipLook::familyOf (shownModel);
        const auto x = family == ChipLook::dmg || family == ChipLook::cgb ? 620.0f : 580.0f;
        return { (x - 10.0f) * sx, 14.0f * sy, 70.0f * sx, 34.0f * sy };
    }

    int modelIndex() const { return PvLook::index (*koni.apvts.getParameter ("chipModel")); }
    float raw (const char* id) const { return koni.apvts.getRawParameterValue (id)->load(); }

    // Monitor de un canal (0 P1, 1 P2, 2 Tri / Wave, 3 Noise, 4 DMC, 5 VRC6 P1, 6 VRC6 P2, 7 Saw): encendido mientras su salida
    // se mueve (ChipEngine::emitMix), con 4 lecturas de retención (133 ms a 30 Hz) para que una nota corta se vea. En Game Boy,
    // un canal con NR51 = Off no llega a la salida: apagado
    bool sounding (int ch) const
    {
        if (((monitorMask >> ch) & 1) == 0)
            return false;
        const auto family = ChipLook::familyOf (shownModel);
        if ((family == ChipLook::dmg || family == ChipLook::cgb) && ch <= 3)
        {
            static const char* pans[] = { "chipPan1", "chipPan2", "chipPan3", "chipPan4" };
            return (int) raw (pans[ch]) != 3;
        }
        return true;
    }

    // Lo que cambia el dibujo del panel (no los mandos, que se repintan solos): LED, onda del LCD
    int paintState() const
    {
        int m = 0;
        for (int ch = 0; ch < 8; ++ch)
            if (sounding (ch)) m |= 1 << ch;
        return m | ((int) raw ("chipWave") << 8) | ((int) raw ("chipVoice") << 12) | ((raw ("chipExpansion") > 0.5f ? 1 : 0) << 16);
    }

    void attachCombo (SortableComboBox& box, const char* id, const juce::String& tip)
    {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (koni.apvts.getParameter (id)))
            box.addItemList (choice->choices, 1); // los items deben existir antes del attachment
        comboAttachments.push_back (std::make_unique<APVTS::ComboBoxAttachment> (koni.apvts, id, box));
        comboMenus.push_back (std::make_unique<ParamMenu> (koni.apvts, id, box));
        box.setTooltip (tip);
        addAndMakeVisible (box);
    }

    // Aspecto y mandos de la familia del modelo: tema, rótulos de la envolvente, lo que se oculta y el cartucho atenuado
    void applyModel (int model)
    {
        shownModel = model;
        const auto family = ChipLook::familyOf (model);
        const auto gb = family == ChipLook::dmg || family == ChipLook::cgb;
        theme = &ChipLook::theme (family);
        for (auto& c : controls)
        {
            c->theme = theme;
            c->repaint();
        }
        sampleButton.theme = macrosButton.theme = resetButton.theme = theme;
        envelope->labels = { "CONSTANT", "DECAY", gb ? "RISE" : "LOOP" };
        for (auto* c : nesOnly) c->setVisible (! gb);
        for (auto* c : gbOnly) c->setVisible (gb);
        dpcmBox.setVisible (! gb);
        sampleButton.setVisible (! gb);
        waveBox.setVisible (gb);
        for (auto* c : cartridge)
            c->setAlpha (family == ChipLook::famicom ? 1.0f : 0.35f);
        sampleButton.repaint();
        macrosButton.repaint();
        resetButton.repaint();
        repaint();
    }

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        for (auto& c : controls)
            c->refresh();
        const auto act = koni.takeChipActivity();
        monitorMask = 0;
        for (int k = 0; k < 8; ++k)
        {
            hold[(size_t) k] = ((act >> k) & 1) ? 4 : juce::jmax (0, hold[(size_t) k] - 1);
            if (hold[(size_t) k] > 0) monitorMask |= 1 << k;
        }
        if (const auto model = modelIndex(); model != shownModel)
            applyModel (model);
        if (const auto state = paintState(); state != shownState)
        {
            shownState = state;
            shownWave = (int) raw ("chipWave");
            repaint();
        }
    }

    KoniSynthProcessor& koni;
    const ChipTheme* theme = &ChipLook::theme (ChipLook::nes);
    std::vector<std::unique_ptr<ChipControl>> controls;
    std::vector<Place> places;
    std::vector<ChipControl*> nesOnly, gbOnly, cartridge;
    ChipControl* envelope = nullptr;
    SortableComboBox modelBox, voiceBox, dpcmBox, waveBox;
    std::unique_ptr<PickComboAttachment> modelAttachment; // tras los desplegables: muere antes
    std::unique_ptr<ParamMenu> modelMenu;
    std::vector<std::unique_ptr<APVTS::ComboBoxAttachment>> comboAttachments;
    std::vector<std::unique_ptr<ParamMenu>> comboMenus;
    ChipButton sampleButton, macrosButton, resetButton;
    float sx = 1.0f, sy = 1.0f, s = 1.0f;
    int shownModel = -1, shownState = -1, shownWave = 0, monitorMask = 0;
    std::array<int, 8> hold {}; // lecturas que le quedan encendido a cada monitor
};
