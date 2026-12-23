// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

//==============================================================================
// Placa del ANS en pantalla de fósforo: la partitura (720 tonos × 512 mm) con el trazo del skin, líneas de octava con nota y
// Hz, regla de tiempo en mm y segundos a la velocidad actual, y el cursor de lectura. Se dibuja con las herramientas de
// 'brush' (Scratch, Erase, Line, Band; botón derecho = borrar con la herramienta elegida) y se da una lectura de lo que hay
// bajo el ratón (onHover). Cada trazo es un paso de deshacer (propiedad "ansUser")
class AnsPlateView : public juce::Component, private juce::Timer
{
public:
    enum class Tool { scratch, erase, line, band };
    struct Brush
    {
        Tool tool = Tool::scratch;
        int size = 5;        // diámetro en tonos (filas): 1-36
        float depth = 1.0f;  // lo que añade cada pasada en el centro, 0,1-1 de 255
        bool soft = true;    // borde suave (cae linealmente hasta el radio) o duro
        int snap = 0;        // 0 = libre; 6 = semitono del ANS (6 tonos); 3 = cuarto de tono
    };
    // Márgenes: rótulos de octava a la izquierda (nota y Hz en 12 px negrita: "A#9 10798 Hz", ~90 px) y regla de tiempo
    // abajo (mm y segundos en dos líneas). La franja de registros usa los mismos arriba y abajo para quedar a la altura de sus
    // tonos
    struct Gutters { int left, right, top, bottom; };
    static constexpr Gutters gutters() { return { 104, 6, 8, 36 }; }

    // Pincel común a todas las instancias (rack y ventana flotante del bloque); dura la sesión
    static Brush& sharedBrush() { static Brush b; return b; }

    std::function<void (const juce::String&)> onHover; // lectura bajo el ratón (vacía al salir)
    Brush& brush = sharedBrush();

    explicit AnsPlateView (KoniSynthProcessor& p) : koni (p)
    {
        setMouseCursor (juce::MouseCursor::CrosshairCursor);
        rebuildImage();
        // 30 Hz para el cursor: a 12 mm/s en una placa de ~1500 px recorre ~35 px/s (~1 px por cuadro); al dibujar se
        // repinta en cada arrastre
        startTimerHz (30);
    }

    // Placa vacía (Clear plate): un paso de deshacer
    void clearPlate()
    {
        koni.setAnsUserScore (std::make_unique<AnsScore>());
        rebuildImage();
    }

    // Área de la partitura dentro del componente
    juce::Rectangle<float> plot() const
    {
        const auto gut = gutters();
        return getLocalBounds().toFloat().withTrimmedLeft ((float) gut.left).withTrimmedRight ((float) gut.right)
                .withTrimmedTop ((float) gut.top).withTrimmedBottom ((float) gut.bottom);
    }

    void paint (juce::Graphics& g) override
    {
        const auto screen = getLocalBounds().toFloat();
        const Skin::ScreenScope screenScope; // pantalla: colores oscuros también en el skin claro
        Skin::screen (g, screen, 8.0f);
        const auto r = plot();
        const auto trace = Skin::trace();
        // drawImage pinta con la opacidad del color actual: Skin::screen termina con las líneas de barrido en negro al 10 %
        // (Vintage) o al 18 % (fósforo), y la partitura salía a esa opacidad, casi invisible
        g.setOpacity (1.0f);
        g.drawImage (displayImage (r), r);

        // Rejilla: octavas cada 72 tonos (el tono 0 son 21,09 Hz) y una línea cada 32 mm de placa; los rótulos, al final
        for (int o = 0; o <= 10; ++o)
        {
            g.setColour (trace.withAlpha (0.16f));
            g.drawHorizontalLine (juce::roundToInt (octaveY (r, o)), r.getX(), r.getRight());
        }
        for (int mm = 0; mm <= AnsScore::kColumns; mm += 32)
        {
            g.setColour (trace.withAlpha (mm % 64 == 0 ? 0.12f : 0.06f));
            g.drawVerticalLine (juce::roundToInt (r.getX() + (float) mm / AnsScore::kColumns * r.getWidth()), r.getY(), r.getBottom());
        }

        // Cursor de lectura con halo
        const auto x = cursorX (r);
        paintedCursorX = x;
        g.setColour (Skin::c (0xffe04040).withAlpha (0.3f));
        g.fillRect (x - 2.5f, r.getY(), 5.0f, r.getHeight());
        g.setColour (Skin::c (0xffe04040));
        g.fillRect (x - 0.75f, r.getY(), 1.5f, r.getHeight());

        if (hovering)
            paintBrushPreview (g, r);
        Skin::glass (g, screen, 8.0f);
        paintLabels (g, r, trace);
    }

    // Rótulos de los ejes, encima del cristal (la viñeta los apagaba): 12 px en negrita, el trazo del skin aclarado un 35 %.
    // Izquierda: nota temperada más cercana y Hz de cada octava. Abajo: mm y, debajo, segundos a la velocidad de la placa,
    // cada 64 mm o cada 128 si no caben 80 px entre rótulos
    void paintLabels (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour trace) const
    {
        const auto label = trace.brighter (0.35f);
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::bold));
        const auto left = (float) gutters().left;
        for (int o = 0; o < 10; ++o)
        {
            const auto hz = AnsScore::toneHz (o * 72);
            g.setColour (label);
            g.drawText (noteName (hz) + " " + juce::String (hz, hz < 100.0 ? 2 : 0) + " Hz",
                        juce::Rectangle<float> (4.0f, octaveY (r, o) - 15.0f, left - 10.0f, 14.0f), juce::Justification::centredRight);
        }
        const auto speed = koni.apvts.getRawParameterValue ("ansSpeed")->load();
        const auto step = r.getWidth() * 64.0f / AnsScore::kColumns >= 80.0f ? 64 : 128;
        for (int mm = 0; mm < AnsScore::kColumns; mm += step)
        {
            const auto x = r.getX() + (float) mm / AnsScore::kColumns * r.getWidth();
            g.setColour (label);
            g.drawText (juce::String (mm) + " mm", juce::Rectangle<float> (x + 3.0f, r.getBottom() + 4.0f, 100.0f, 14.0f), juce::Justification::centredLeft);
            g.setColour (label.withAlpha (0.85f));
            g.drawText (speed > 0.0f ? juce::String (mm / speed, 1) + " s" : juce::String ("-"),
                        juce::Rectangle<float> (x + 3.0f, r.getBottom() + 18.0f, 100.0f, 14.0f), juce::Justification::centredLeft);
        }
    }

    // Altura de la línea de la octava o (cada 72 tonos)
    static float octaveY (juce::Rectangle<float> r, int o) { return r.getBottom() - (float) o * 72.0f / AnsScore::kRows * r.getHeight(); }

    void mouseMove (const juce::MouseEvent& e) override
    {
        hovering = plot().contains (e.position);
        mousePos = e.position;
        report (e.position);
        repaint();
    }
    void mouseExit (const juce::MouseEvent&) override
    {
        hovering = false;
        if (onHover) onHover ({});
        repaint();
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! plot().contains (e.position))
            return;
        edit = std::make_unique<AnsScore> (koni.copyAnsScore());
        erasing = e.mods.isRightButtonDown() || brush.tool == Tool::erase;
        anchor = last = cellAt (e.position);
        mousePos = e.position;
        hovering = true;
        if (brush.tool == Tool::scratch || brush.tool == Tool::erase)
            dab (anchor, false);
        repaint();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (edit == nullptr) return;
        mousePos = e.position;
        report (e.position);
        const auto now = cellAt (e.position);
        if (brush.tool == Tool::scratch || brush.tool == Tool::erase)
        {
            // Pasadas a lo largo del segmento, cada medio radio: un arrastre rápido no deja huecos
            const auto [rx, ry] = radii();
            const auto steps = juce::jmax (1, (int) std::ceil (std::max (std::abs (now.x - last.x) / (rx * 0.5f), std::abs (now.y - last.y) / (ry * 0.5f))));
            for (int k = 1; k <= steps; ++k)
                dab (last + (now - last) * ((float) k / (float) steps), false);
        }
        last = now;
        repaint();
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (edit == nullptr) return;
        if (brush.tool == Tool::line)
        {
            // Línea de A a B con la forma del pincel; cada celda queda con el máximo (no se acumula donde se solapan)
            const auto [rx, ry] = radii();
            const auto steps = juce::jmax (1, (int) std::ceil (std::max (std::abs (last.x - anchor.x) / (rx * 0.25f), std::abs (last.y - anchor.y) / (ry * 0.25f))));
            for (int k = 0; k <= steps; ++k)
                dab (anchor + (last - anchor) * ((float) k / (float) steps), true);
        }
        else if (brush.tool == Tool::band)
        {
            // Rectángulo de A a B (cluster o banda de ruido): todo al nivel de Depth, o restado al borrar
            const auto v = (int) std::lround (brush.depth * 255.0f);
            const auto c0 = juce::jlimit (0, AnsScore::kColumns - 1, (int) std::floor (std::min (anchor.x, last.x)));
            const auto c1 = juce::jlimit (0, AnsScore::kColumns - 1, (int) std::floor (std::max (anchor.x, last.x)));
            const auto r0 = juce::jlimit (0, AnsScore::kRows - 1, (int) std::lround (std::min (anchor.y, last.y)));
            const auto r1 = juce::jlimit (0, AnsScore::kRows - 1, (int) std::lround (std::max (anchor.y, last.y)));
            for (int row = r0; row <= r1; ++row)
                for (int col = c0; col <= c1; ++col)
                    put (row, col, v, true);
        }
        koni.setAnsUserScore (std::move (edit));
        rebuildImage();
    }

    // Lectura de un punto de la placa: tono, Hz, nota, mm, segundos, banda de registro y su nivel
    juce::String readout (juce::Point<float> p) const
    {
        const auto c = cellAt (p);
        const auto tone = juce::jlimit (0, AnsScore::kRows - 1, (int) std::lround (c.y));
        const auto mm = juce::jlimit (0, AnsScore::kColumns - 1, (int) std::floor (c.x));
        const auto hz = AnsScore::toneHz (tone);
        const auto speed = koni.apvts.getRawParameterValue ("ansSpeed")->load();
        const auto band = tone / 36;
        const auto level = koni.apvts.getRawParameterValue ("ansReg" + juce::String (band + 1))->load();
        return "TONE " + juce::String (tone).paddedLeft (' ', 3) + "   " + juce::String (hz, 1) + " Hz   " + noteName (hz, true)
               + "   |   " + juce::String (mm) + " mm   " + (speed > 0.0f ? juce::String (mm / speed, 1) + " s" : juce::String ("-"))
               + "   |   BAND " + juce::String (band + 1) + " (" + noteName (AnsScore::toneHz (band * 36)) + "-"
               + noteName (AnsScore::toneHz (band * 36 + 35)) + ")  " + juce::String (juce::roundToInt (level * 100.0f)) + " %";
    }

    // Nota temperada más cercana (La4 = 440 Hz), con los cents si se piden
    static juce::String noteName (double hz, bool withCents = false)
    {
        static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        const auto midi = 69.0 + 12.0 * std::log2 (hz / 440.0);
        const auto n = (int) std::lround (midi);
        auto text = juce::String (names[((n % 12) + 12) % 12]) + juce::String (n / 12 - 1);
        if (withCents)
        {
            const auto cents = (int) std::lround ((midi - n) * 100.0);
            text << (cents >= 0 ? " +" : " ") << cents << " ct";
        }
        return text;
    }

private:
    // Posición en celdas (columna, fila desde abajo; con decimales), con el ajuste de 'snap' en la fila
    juce::Point<float> cellAt (juce::Point<float> p) const
    {
        const auto r = plot();
        auto col = (p.x - r.getX()) / r.getWidth() * AnsScore::kColumns;
        auto row = (r.getBottom() - p.y) / r.getHeight() * AnsScore::kRows;
        if (brush.snap > 0)
            row = (float) brush.snap * std::round (row / (float) brush.snap);
        return { juce::jlimit (0.0f, (float) AnsScore::kColumns - 0.001f, col), juce::jlimit (0.0f, (float) AnsScore::kRows - 1.0f, row) };
    }

    // Radios del pincel en celdas: el vertical es la mitad del tamaño en tonos; el horizontal, el mismo en píxeles (círculo
    // en pantalla), así que depende de la escala de la placa
    std::pair<float, float> radii() const
    {
        const auto r = plot();
        const auto ry = juce::jmax (0.5f, (float) brush.size * 0.5f);
        const auto rowPx = r.getHeight() / AnsScore::kRows, colPx = r.getWidth() / AnsScore::kColumns;
        return { juce::jmax (0.5f, ry * rowPx / colPx), ry };
    }

    // Una pasada del pincel en el centro c. useMax: la celda queda con el mayor valor (Line); si no, suma (Scratch) o resta
    void dab (juce::Point<float> c, bool useMax)
    {
        const auto [rx, ry] = radii();
        const auto peak = brush.depth * 255.0f;
        for (int row = (int) std::floor (c.y - ry); row <= (int) std::ceil (c.y + ry); ++row)
            for (int col = (int) std::floor (c.x - rx); col <= (int) std::ceil (c.x + rx); ++col)
            {
                if (row < 0 || row >= AnsScore::kRows || col < 0 || col >= AnsScore::kColumns) continue;
                const auto d = std::hypot (((float) col + 0.5f - c.x) / rx, ((float) row - c.y) / ry);
                const auto v = brush.soft ? peak * std::max (0.0f, 1.0f - d) : (d <= 1.0f ? peak : 0.0f);
                if (v > 0.0f)
                    put (row, col, (int) std::lround (v), useMax);
            }
    }

    void put (int row, int col, int v, bool useMax)
    {
        auto& cell = edit->at (row, col);
        cell = (std::uint8_t) (erasing ? std::max (0, (int) cell - v)
                                       : useMax ? std::max ((int) cell, v) : std::min (255, (int) cell + v));
        image.setPixelAt (col, AnsScore::kRows - 1 - row, shade (cell));
        pooledDirty = true;
    }

    // Gamma 0,7: un trazo a media intensidad (128) sale al 62 % de la tinta en vez del 50 %
    juce::Colour shade (std::uint8_t v) const { return lcd.interpolatedWith (ink, std::pow ((float) v / 255.0f, 0.7f)); }

    // La partitura (512 × 720) a la resolución de la pantalla. Reducida, cada píxel toma el más brillante de las celdas que
    // cubre (máximo, no promedio): un trazo de un tono (1 fila) sigue viéndose entero; promediado quedaba en ~1/1,8 de su
    // brillo con 400 px de alto. Ampliada, la imagen tal cual. Se rehace solo si cambió la partitura o el tamaño
    const juce::Image& displayImage (juce::Rectangle<float> r)
    {
        const auto w = juce::jmax (1, juce::roundToInt (r.getWidth())), h = juce::jmax (1, juce::roundToInt (r.getHeight()));
        if (w >= image.getWidth() && h >= image.getHeight())
            return image;
        const auto pw = juce::jmin (w, image.getWidth()), ph = juce::jmin (h, image.getHeight());
        if (! pooledDirty && pooled.getWidth() == pw && pooled.getHeight() == ph)
            return pooled;
        pooled = juce::Image (juce::Image::RGB, pw, ph, false);
        const juce::Image::BitmapData src (image, juce::Image::BitmapData::readOnly);
        const juce::Image::BitmapData dst (pooled, juce::Image::BitmapData::writeOnly);
        const auto sw = image.getWidth(), sh = image.getHeight();
        for (int y = 0; y < ph; ++y)
        {
            const auto y0 = y * sh / ph, y1 = juce::jmax (y0 + 1, (y + 1) * sh / ph);
            for (int x = 0; x < pw; ++x)
            {
                const auto x0 = x * sw / pw, x1 = juce::jmax (x0 + 1, (x + 1) * sw / pw);
                juce::Colour best = src.getPixelColour (x0, y0);
                int bestSum = best.getRed() + best.getGreen() + best.getBlue();
                for (int sy = y0; sy < y1; ++sy)
                    for (int sx = x0; sx < x1; ++sx)
                    {
                        const auto c = src.getPixelColour (sx, sy);
                        if (const auto sum = c.getRed() + c.getGreen() + c.getBlue(); sum > bestSum)
                        {
                            best = c;
                            bestSum = sum;
                        }
                    }
                dst.setPixelColour (x, y, best);
            }
        }
        pooledDirty = false;
        return pooled;
    }

    // Contorno del pincel bajo el ratón, o la línea / el rectángulo que se está trazando
    void paintBrushPreview (juce::Graphics& g, juce::Rectangle<float> r)
    {
        const auto toScreen = [&r] (juce::Point<float> c)
        {
            return juce::Point<float> (r.getX() + c.x / AnsScore::kColumns * r.getWidth(), r.getBottom() - c.y / AnsScore::kRows * r.getHeight());
        };
        const auto [rx, ry] = radii();
        const auto pxX = rx * r.getWidth() / AnsScore::kColumns, pxY = ry * r.getHeight() / AnsScore::kRows;
        g.setColour ((erasing && edit != nullptr ? Skin::c (0xffe04040) : Skin::trace()).withAlpha (0.9f));
        const float dash[] = { 4.0f, 3.0f };
        juce::Path p;
        if (edit != nullptr && brush.tool == Tool::line)
        {
            const auto a = toScreen (anchor), b = toScreen (last);
            juce::Path centre;
            centre.startNewSubPath (a);
            centre.lineTo (b);
            juce::PathStrokeType (juce::jmax (1.5f, 2.0f * pxY)).createStrokedPath (p, centre);
        }
        else if (edit != nullptr && brush.tool == Tool::band)
        {
            p.addRectangle (juce::Rectangle<float> (toScreen (anchor), toScreen (last)));
        }
        else
        {
            const auto c = toScreen (cellAt (mousePos));
            p.addEllipse (c.x - pxX, c.y - pxY, 2.0f * pxX, 2.0f * pxY);
        }
        juce::Path dashed;
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, p, dash, 2);
        g.fillPath (dashed);
    }

    void report (juce::Point<float> p)
    {
        if (onHover)
            onHover (plot().contains (p) ? readout (p) : juce::String());
    }

    void rebuildImage()
    {
        const auto s = koni.copyAnsScore();
        lcd = Skin::mono() ? Skin::ramp().bg : juce::Colour (0xff03080c);
        ink = Skin::trace();
        image = juce::Image (juce::Image::RGB, AnsScore::kColumns, AnsScore::kRows, false);
        juce::Colour lut[256];
        for (int v = 0; v < 256; ++v) lut[v] = shade ((std::uint8_t) v);
        for (int r = 0; r < AnsScore::kRows; ++r)
            for (int c = 0; c < AnsScore::kColumns; ++c)
                image.setPixelAt (c, AnsScore::kRows - 1 - r, lut[s.at (r, c)]);
        pooledDirty = true;
        shownVersion = koni.getAnsVersion();
    }

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        // Partitura cambiada fuera (preset, deshacer, otra ventana) o skin nuevo: se redibuja la imagen
        if (edit == nullptr && (koni.getAnsVersion() != shownVersion || Skin::trace() != ink))
        {
            rebuildImage();
            repaint();
        }
        // Solo se mueve el cursor: se repintan sus dos franjas (la pintada y la nueva), no la placa entera (antes, 30 veces
        // por segundo aunque estuviera parado). rebuildImage, el ratón y el dibujo repintan la placa por su cuenta
        const auto r = plot();
        if (const auto x = cursorX (r); std::abs (x - paintedCursorX) >= 0.5f)
            for (const auto cx : { paintedCursorX, x })
                repaint (juce::Rectangle<float> (cx - 4.0f, r.getY(), 8.0f, r.getHeight()).getSmallestIntegerContainer());
    }
    float cursorX (juce::Rectangle<float> r) const { return r.getX() + (float) koni.getAnsColumn() / AnsScore::kColumns * r.getWidth(); }
    float paintedCursorX = -100.0f;

    KoniSynthProcessor& koni;
    juce::Image image, pooled; // la partitura (una celda por píxel) y reducida a la pantalla (displayImage)
    bool pooledDirty = true;
    juce::Colour lcd, ink;
    std::unique_ptr<AnsScore> edit;
    juce::Point<float> anchor, last, mousePos;
    bool erasing = false, hovering = false;
    int shownVersion = -1;
};

//==============================================================================
// Los 20 registros del ANS junto a la placa: una barra por banda de media octava (36 tonos), a la altura de los tonos que
// filtra (mismos márgenes que la AnsPlateView). A la izquierda de cada barra, su número y su nivel. Arrastrar la barra en
// horizontal = nivel (un gesto: deshacer, automatización); doble clic = 100 %; botón derecho: el menú del parámetro de esa
// barra (Reset, Set value, MIDI Learn)
class AnsRegisters : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit AnsRegisters (APVTS& s) : gut (AnsPlateView::gutters())
    {
        setTooltip ("ANS registers: gain of each half-octave band (36 tones), drawn at the height of the tones it filters. "
                    "Drag a bar sideways; double click = 100 %; right click: reset, set value, MIDI Learn.");
        for (int b = 0; b < 20; ++b)
            params[(size_t) b] = dynamic_cast<juce::RangedAudioParameter*> (s.getParameter ("ansReg" + juce::String (b + 1)));
        // Un solo menú para las 20 barras: el parámetro es el de la barra bajo el clic (mouseDown lo anota antes, porque
        // JUCE llama al componente antes que a sus oyentes)
        barMenu = std::make_unique<ParamMenu> (s, "ansReg1", *this);
        barMenu->paramSource = [this] { return menuBand >= 0 ? params[(size_t) menuBand] : nullptr; };
        startTimerHz (15);
    }

    void paint (juce::Graphics& g) override
    {
        const auto screen = getLocalBounds().toFloat();
        const Skin::ScreenScope screenScope; // pantalla: colores oscuros también en el skin claro
        Skin::screen (g, screen, 8.0f);
        const auto trace = Skin::trace();
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::bold));
        for (int b = 0; b < 20; ++b)
        {
            const auto row = rowArea (b).toFloat().reduced (0.0f, 1.0f);
            const auto bar = barArea (row);
            g.setColour (trace.withAlpha (0.08f));
            g.fillRect (bar);
            const auto level = params[(size_t) b] != nullptr ? params[(size_t) b]->getValue() : 1.0f;
            g.setColour (trace.withAlpha (0.25f));
            g.fillRect (bar.withWidth (bar.getWidth() * level).expanded (0.0f, 1.0f)); // halo
            g.setColour (trace.withAlpha (0.8f));
            g.fillRect (bar.withWidth (bar.getWidth() * level));
            g.setColour (trace.brighter (0.35f));
            g.drawText (juce::String (b + 1).paddedLeft ('0', 2) + juce::String (juce::roundToInt (level * 100.0f)).paddedLeft (' ', 4) + " %",
                        row.withX (10.0f).withWidth (labelWidth - 12.0f), juce::Justification::centredLeft);
        }
        Skin::glass (g, screen, 8.0f);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) // menú del parámetro (barMenu), sin tocar el nivel
        {
            menuBand = bandAt (e.position);
            return;
        }
        dragged = bandAt (e.position);
        if (dragged < 0 || params[(size_t) dragged] == nullptr) return;
        params[(size_t) dragged]->beginChangeGesture();
        setFrom (e.position);
    }
    void mouseDrag (const juce::MouseEvent& e) override { setFrom (e.position); }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (dragged >= 0 && params[(size_t) dragged] != nullptr)
            params[(size_t) dragged]->endChangeGesture();
        dragged = -1;
    }
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        const auto b = bandAt (e.position);
        if (b < 0 || params[(size_t) b] == nullptr) return;
        auto* p = params[(size_t) b];
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getDefaultValue());
        p->endChangeGesture();
    }

private:
    static constexpr float labelWidth = 74.0f; // "20 100 %" en 11 px negrita y márgenes

    // Fila de la banda b (0 = la grave, abajo), entre los mismos márgenes que la placa
    juce::Rectangle<int> rowArea (int b) const
    {
        const auto top = (float) gut.top, bottom = (float) (getHeight() - gut.bottom);
        const auto h = (bottom - top) / 20.0f;
        const auto y0 = bottom - (float) (b + 1) * h;
        return juce::Rectangle<float> (0.0f, y0, (float) getWidth(), h).toNearestInt();
    }
    juce::Rectangle<float> barArea (juce::Rectangle<float> row) const
    {
        return row.withX (labelWidth).withRight ((float) (getWidth() - 10));
    }
    int bandAt (juce::Point<float> p) const
    {
        for (int b = 0; b < 20; ++b)
            if (rowArea (b).toFloat().contains (p))
                return b;
        return -1;
    }
    void setFrom (juce::Point<float> p)
    {
        if (dragged < 0 || params[(size_t) dragged] == nullptr) return;
        const auto bar = barArea (rowArea (dragged).toFloat());
        params[(size_t) dragged]->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (p.x - bar.getX()) / bar.getWidth()));
    }

    // Niveles cambiados por MIDI, automatización o el menú: se repinta solo si alguno cambió (antes, 15 veces por segundo siempre)
    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        auto changed = false;
        for (size_t k = 0; k < params.size(); ++k)
            if (const auto v = params[k] != nullptr ? params[k]->getValue() : 0.0f; v != shownLevels[k])
            {
                shownLevels[k] = v;
                changed = true;
            }
        if (changed)
            repaint();
    }
    std::array<float, 20> shownLevels { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
                                        -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f };

    std::array<juce::RangedAudioParameter*, 20> params {};
    std::unique_ptr<ParamMenu> barMenu; // menú de la barra bajo el clic
    const AnsPlateView::Gutters gut;
    int dragged = -1, menuBand = -1;
};

//==============================================================================
// Lectura de una línea en pantalla de fósforo (lo que hay bajo el ratón en la placa, o la ayuda)
class PhosphorReadout : public juce::Component
{
public:
    void setText (const juce::String& t) { if (t != text) { text = t; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        const Skin::ScreenScope screenScope; // pantalla: colores oscuros también en el skin claro
        Skin::screen (g, r, 6.0f);
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), juce::jmin (16.0f, r.getHeight() * 0.55f), juce::Font::plain));
        g.setColour (Skin::trace());
        g.drawFittedText (text, r.reduced (12.0f, 0.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
        Skin::glass (g, r, 6.0f);
    }
private:
    juce::String text;
};

//==============================================================================
// Herramientas de dibujo de la placa (no son parámetros): Scratch, Erase, Line, Band, tamaño, profundidad, ajuste de tono,
// borde Soft/Hard y Clear plate, en una fila. Actúan sobre el pincel común (AnsPlateView::sharedBrush) y se resincronizan
// con él a 4 Hz: el bloque en el rack y su ventana flotante comparten lo elegido
class AnsTools : public juce::Component, private juce::Timer
{
public:
    std::function<void()> onClear;

    AnsTools()
    {
        static const char* toolNames[4] = { "Scratch", "Erase", "Line", "Band" };
        static const char* toolTips[4] = { "Add sound where you drag (repeated passes get louder).", "Remove sound where you drag.",
                                           "Drag from A to B: a straight tone or glissando with the brush's width.",
                                           "Drag a rectangle: a cluster or a noise band at the Depth level." };
        for (int t = 0; t < 4; ++t)
        {
            auto& b = tools[(size_t) t];
            b.setButtonText (toolNames[t]);
            b.setTooltip (juce::String (toolTips[t]) + " Right drag: erase with the same tool.");
            b.setClickingTogglesState (true);
            b.setRadioGroupId (701);
            b.onClick = [this, t] { if (tools[(size_t) t].getToggleState()) brush().tool = (AnsPlateView::Tool) t; };
            addAndMakeVisible (b);
        }
        setupBar (size, 1.0, 36.0, " tones", "Brush size in tones (rows): 1-36. 72 tones = one octave.",
                  [this] { brush().size = (int) size.getValue(); });
        setupBar (depth, 10.0, 100.0, " %", "How much each pass adds (or removes) at the brush centre.",
                  [this] { brush().depth = (float) depth.getValue() / 100.0f; });
        snap.addItemList ({ "Snap: off", "Snap: semitone", "Snap: quarter tone" }, 1);
        snap.setTooltip ("Snap the pitch of strokes to the ANS's semitones (6 tones) or quarter tones (3 tones), counted from "
                         "tone 0 (21.09 Hz). The keyboard transposes in the same semitone steps.");
        snap.onChange = [this] { brush().snap = snap.getSelectedId() == 2 ? 6 : snap.getSelectedId() == 3 ? 3 : 0; };
        addAndMakeVisible (snap);
        for (int k = 0; k < 2; ++k)
        {
            auto& b = edges[(size_t) k];
            b.setButtonText (k == 0 ? "Soft" : "Hard");
            b.setTooltip (k == 0 ? "Soft edge: the brush fades towards its rim." : "Hard edge: full level up to the rim.");
            b.setClickingTogglesState (true);
            b.setRadioGroupId (702);
            b.onClick = [this, k] { if (edges[(size_t) k].getToggleState()) brush().soft = k == 0; };
            addAndMakeVisible (b);
        }
        clear.setButtonText ("Clear plate");
        clear.setTooltip ("Erase the whole plate (one undo step).");
        clear.onClick = [this] { if (onClear) onClear(); };
        addAndMakeVisible (clear);
        sync();
        startTimerHz (4);
    }

    // Ancho de la fila completa: 4 × 84 + 8 + 2 × 150 + 8 + 190 + 12 + 2 × 64 + 12 + 110
    static constexpr int preferredWidth = 1104;

    void resized() override
    {
        // Una fila: herramientas, tamaño y profundidad (deslizador + valor de 58 px), ajuste de tono, borde y Clear plate
        auto row = getLocalBounds();
        for (auto& t : tools) t.setBounds (row.removeFromLeft (84).reduced (3, 0));
        row.removeFromLeft (8);
        size.setBounds (row.removeFromLeft (150).reduced (3, 2));
        depth.setBounds (row.removeFromLeft (150).reduced (3, 2));
        row.removeFromLeft (8);
        snap.setBounds (row.removeFromLeft (190).reduced (3, 2));
        row.removeFromLeft (12);
        for (auto& e : edges) e.setBounds (row.removeFromLeft (64).reduced (3, 0));
        row.removeFromLeft (12);
        clear.setBounds (row.removeFromLeft (110).reduced (3, 0));
    }

private:
    static AnsPlateView::Brush& brush() { return AnsPlateView::sharedBrush(); }

    void setupBar (juce::Slider& s, double lo, double hi, const juce::String& suffix, const juce::String& tip, std::function<void()> changed)
    {
        // Deslizador con su valor a la derecha (LinearBar parecía un campo de texto)
        s.setSliderStyle (juce::Slider::LinearHorizontal);
        s.setTextBoxStyle (juce::Slider::TextBoxRight, false, 58, 20);
        s.setRange (lo, hi, 1.0);
        s.setTextValueSuffix (suffix);
        s.setNumDecimalPlacesToDisplay (0);
        s.setTooltip (tip);
        s.onValueChange = std::move (changed);
        addAndMakeVisible (s);
    }

    // Controles = pincel común. Sin notificar (no reescribe el pincel); un deslizador que se está arrastrando no se toca.
    // La herramienta y el borde elegidos llevan el acento del skin (sin buttonOnColourId propio no se distinguían del
    // resto); se reaplica aquí para seguir un cambio de skin
    void sync()
    {
        const auto on = Skin::accent().withAlpha (0.8f);
        for (auto& t : tools) t.setColour (juce::TextButton::buttonOnColourId, on);
        for (auto& e : edges) e.setColour (juce::TextButton::buttonOnColourId, on);
        const auto& b = brush();
        for (int t = 0; t < 4; ++t)
            tools[(size_t) t].setToggleState ((int) b.tool == t, juce::dontSendNotification);
        if (! size.isMouseButtonDown())  size.setValue (b.size, juce::dontSendNotification);
        if (! depth.isMouseButtonDown()) depth.setValue (std::round (b.depth * 100.0f), juce::dontSendNotification);
        snap.setSelectedId (b.snap == 6 ? 2 : b.snap == 3 ? 3 : 1, juce::dontSendNotification);
        for (int k = 0; k < 2; ++k)
            edges[(size_t) k].setToggleState (b.soft == (k == 0), juce::dontSendNotification);
    }
    void timerCallback() override { if (! isShowing()) return; sync(); }

    std::array<juce::TextButton, 4> tools;
    std::array<juce::TextButton, 2> edges;
    juce::Slider size, depth;
    juce::ComboBox snap;
    juce::TextButton clear;
};

//==============================================================================
// El ANS en su bloque del rack, a todo el ancho de la fila como los paneles de aparato: a la izquierda Speed y Emulsion y una
// pantalla con la longitud de la placa y la posición del cursor; en medio la placa (todo el ancho que quede); a la derecha
// los 20 registros a la altura de sus tonos. Debajo, la lectura bajo el ratón y las herramientas en una fila
class AnsRack : public juce::Component, private juce::Timer
{
public:
    // Columna de mandos, registros y separación; mínimo: la fila de herramientas bajo la placa
    static constexpr int leftWidth = 150, regWidth = 190, gap = 12;
    static constexpr int minWidth = leftWidth + gap + AnsTools::preferredWidth;

    explicit AnsRack (KoniSynthProcessor& p) : koni (p), plate (p), registers (p.apvts), speed (p.apvts, "ansSpeed", "SPEED"),
                                               emulsion (p.apvts, "ansEmulsion", "EMULSION")
    {
        readout.setText (help);
        plate.onHover = [this] (const juce::String& t) { readout.setText (t.isEmpty() ? help : t); };
        tools.onClear = [this] { plate.clearPlate(); };
        for (auto* c : std::initializer_list<juce::Component*> { &speed, &emulsion, &info, &plate, &registers, &readout, &tools })
            addAndMakeVisible (*c);
        startTimerHz (10);
        timerCallback();
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto toolsRow = r.removeFromBottom (30);
        r.removeFromBottom (8);
        auto readoutRow = r.removeFromBottom (28);
        r.removeFromBottom (8);
        auto left = r.removeFromLeft (leftWidth);
        r.removeFromLeft (gap);
        registers.setBounds (r.removeFromRight (regWidth)); // mismo alto y márgenes que la placa: cada barra a la altura de sus tonos
        r.removeFromRight (gap);
        plate.setBounds (r);
        readout.setBounds (readoutRow.withX (r.getX()).withRight (r.getRight()));
        tools.setBounds (toolsRow.withTrimmedLeft (leftWidth + gap));
        // Mandos arriba (118 px cada uno: dial, rótulo y valor) y la pantalla debajo, hasta 110 px
        speed.setBounds (left.removeFromTop (118));
        left.removeFromTop (6);
        emulsion.setBounds (left.removeFromTop (118));
        left.removeFromTop (12);
        info.setBounds (left.removeFromTop (juce::jmin (110, left.getHeight())).reduced (6, 0));
    }

private:
    // Pantalla de la columna izquierda: longitud de la placa y posición del cursor, en mm y en segundos a la velocidad actual
    struct Info : juce::Component
    {
        juce::String plate, cursor;
        void paint (juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat();
            const Skin::ScreenScope screenScope; // pantalla: colores oscuros también en el skin claro
            Skin::screen (g, r, 6.0f);
            const auto ink = Skin::trace();
            auto a = r.reduced (12.0f, 10.0f);
            g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain));
            const auto line = [&] (const juce::String& text, juce::Colour c) { g.setColour (c); g.drawText (text, a.removeFromTop (16.0f), juce::Justification::centredLeft); };
            line ("PLATE", ink.withAlpha (0.6f));
            line (plate, ink.brighter (0.35f));
            a.removeFromTop (4.0f);
            line ("CURSOR", ink.withAlpha (0.6f));
            line (cursor, ink.brighter (0.35f));
            Skin::glass (g, r, 6.0f);
        }
    };

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        const auto v = koni.apvts.getRawParameterValue ("ansSpeed")->load();
        const auto secs = [v] (float mm) { return v > 0.0f ? juce::String (mm / v, 1) + " s" : juce::String ("-"); };
        const auto col = (float) koni.getAnsColumn();
        const auto plateText = juce::String (AnsScore::kColumns) + " mm  " + secs ((float) AnsScore::kColumns);
        const auto cursorText = juce::String (juce::roundToInt (col)) + " mm  " + secs (col);
        if (plateText != info.plate || cursorText != info.cursor)
        {
            info.plate = plateText;
            info.cursor = cursorText;
            info.repaint();
        }
    }

    KoniSynthProcessor& koni;
    AnsPlateView plate;
    AnsRegisters registers;
    Knob speed, emulsion;
    Info info;
    PhosphorReadout readout;
    AnsTools tools;
    const juce::String help { "Left drag: draw with the tool. Right drag: erase. Up: higher pitch (72 tones per octave). Right: later in time." };
};
