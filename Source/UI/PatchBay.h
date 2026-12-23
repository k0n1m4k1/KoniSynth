// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Panel de conexiones (PATCH): clavijas y cables como en un panel de módulos. Es la vista y el mando de parámetros de
// enrutado que ya existen (qué modula a qué, qué se sincroniza, adónde va un LFO); las cantidades siguen siendo perillas.
// Genérico: un Model dice qué clavijas hay, qué cables resultan de los parámetros y qué hace conectar o desenchufar
// (complexPatch y lfoPatch, al final del fichero).
//  - Arrastrar de una salida a una entrada (o al revés) conecta, si el modelo lo admite.
//  - Arrastrar la clavija de una entrada y soltarla fuera la desenchufa (si es removible; si no, vuelve a su sitio); soltarla
//    en otra entrada la cambia de sitio.
//  - Cada cambio es un gesto del parámetro (un paso de deshacer); clic derecho en una clavija con parámetro: su menú
//    (MIDI Learn, Set value, Reset, macro).
// Al aparecer un cable, oscila ~0,35 s (solo dibujo). Los parámetros se sondean a 15 Hz (presets, automatización, MIDI).
// Se incluye desde KoniSynth.cpp (mismo TU), tras UI/Widgets.h.
#pragma once

class PatchBay : public juce::Component, public juce::TooltipClient, private juce::Timer
{
public:
    struct Jack
    {
        juce::String name, sub, tip; // rótulo, mando equivalente (bajo las entradas) y ayuda
        bool output = false;
        const char* menuParam = nullptr; // parámetro del menú contextual de esta clavija (o ninguno)
        juce::String group;              // entradas: grupo (rótulo sobre las clavijas seguidas del mismo grupo)
    };
    // thin: cable secundario (más fino); label: texto en su punto medio (p. ej. la cantidad)
    struct Cable { int out, in; juce::Colour colour; bool faint; juce::String label {}; bool thin = false; };
    struct Model
    {
        juce::String title;
        std::vector<Jack> jacks;                                // las salidas, primero
        std::function<std::vector<Cable>()> cables;             // los cables según los parámetros
        std::function<bool (int out, int in)> connect;          // fija parámetros; false = conexión no válida
        std::function<bool (int out, int in)> removable;        // ese cable, soltado fuera, se quita (si no, vuelve a su sitio)
        std::function<void (int out, int in)> unplug;           // quitar ese cable
        std::function<bool (int jack)> visible;                 // clavijas ocultas en este contexto (opcional)
        // Opcionales: conectar sabiendo de qué entrada viene la clavija (-1 = cable nuevo desde una salida); en su lugar de
        // connect si está. Menú del clic derecho en una entrada. Brillo 0..1 del LED de una salida (latido). Aviso de una
        // conexión rechazada (lo escribe el modelo; el panel lo entrega a onNotice durante 4 s)
        std::function<bool (int out, int in, int fromIn)> connectFrom;
        std::function<void (int in, juce::Component& anchor)> inputMenu;
        std::function<float (int out)> activity;
        std::shared_ptr<juce::String> note;
        // > 0: disposición en parrilla, salidas en una columna a la izquierda y entradas en filas de gridColumns columnas,
        // empaquetadas por grupos (un grupo no se parte si cabe en una fila: si no cabe en lo que queda, pasa a la siguiente)
        int gridColumns = 0;
    };

    PatchBay (APVTS& s, Model m) : apvts (s), model (std::move (m))
    {
        setInterceptsMouseClicks (true, true);
        setMouseCursor (juce::MouseCursor::PointingHandCursor); // solo donde hitTest acepta: las clavijas
        for (size_t j = 0; j < model.jacks.size(); ++j)
            if (model.jacks[j].menuParam != nullptr)
            {
                auto& h = handles.emplace_back (std::make_unique<JackHandle> (*this, (int) j));
                h->setTooltip (model.jacks[j].tip);
                addAndMakeVisible (*h);
                menus.push_back (std::make_unique<ParamMenu> (s, model.jacks[j].menuParam, *h));
            }
        jacks.resize (model.jacks.size());
        addChildComponent (zoom);
        zoom.onClick = [this] { if (onZoom) onZoom(); };
        startTimerHz (15);
    }

    // Aviso de una conexión rechazada, para que lo muestre el dueño donde se lea (línea del título); vacío = ya pasó
    std::function<void (const juce::String&)> onNotice;

    // Lupa en la columna de salidas (parrilla), entre las dos primeras: abre el mismo panel más grande
    void setZoom (std::function<void()> fn, const juce::String& tip)
    {
        onZoom = std::move (fn);
        zoom.setTooltip (tip);
        resized();
    }

    // Panel ampliado (parrilla): la escala crece hasta maxK y la columna de salidas con ella, en vez de parar en 1,6
    void setMaxScale (float maxK) { largeK = maxK; resized(); }

    // Ancho que pide: 40 px de rótulos de fila y 52 por columna (la fila con más clavijas); en parrilla, la columna de
    // salidas (gridLeft) y 58 por columna
    int preferredWidth() const
    {
        return model.gridColumns > 0 ? (int) gridLeftBase + 6 + 58 * model.gridColumns : 40 + 52 * juce::jmax (1, columns());
    }

    // Acoplado en su padre (oscilador complejo): de x = left hasta 10 px del borde derecho y de top hasta bottom px del de
    // abajo; todo el hueco que dejan los controles (Section::controlsWidth)
    void dockFrom (int left, int top, int bottom)
    {
        dock = { left, top, bottom };
        parentSizeChanged();
    }

    void parentSizeChanged() override
    {
        if (dock.left > 0)
            if (auto* p = getParentComponent())
                setBounds (dock.left, dock.top, juce::jmax (0, p->getWidth() - 10 - dock.left), juce::jmax (0, p->getHeight() - dock.top - dock.bottom));
    }

    bool hitTest (int x, int y) override
    {
        return nearestJack ({ (float) x, (float) y }, 9.0f * k) >= 0 || (zoom.isVisible() && zoom.getBounds().contains (x, y));
    }

    juce::String getTooltip() override
    {
        const auto j = nearestJack (getMouseXYRelative().toFloat(), 12.0f * k);
        return j >= 0 ? model.jacks[(size_t) j].tip : juce::String();
    }

    void resized() override
    {
        // Fila OUT arriba, fila IN debajo; cada fila reparte sus clavijas visibles en todo el ancho. En alto: OUT al 30 %
        // (mínimo: título, si lo hay, y rótulo encima) e IN al 64 % (debajo, sus dos líneas de rótulo). Escala k de clavijas,
        // cables y rótulos: lo que dé el sitio respecto al tamaño base (52 px por columna, 150 px de alto), entre 1 y 1,6
        const auto r = getLocalBounds().toFloat().reduced (3.0f); // 3 px de margen: los rótulos no tocan el borde de la placa
        if (model.gridColumns > 0)
        {
            layoutGrid (r);
            placeHandles();
            return;
        }
        const auto colW = (r.getWidth() - 40.0f) / (float) juce::jmax (1, columns());
        k = juce::jlimit (1.0f, 1.6f, juce::jmin (colW / 52.0f, r.getHeight() / 150.0f));
        const auto top = model.title.isEmpty() ? 4.0f : 18.0f;
        const auto outY = juce::jmax (top + 28.0f * k, r.getHeight() * 0.30f);
        // IN: sus dos líneas de rótulo (hasta 35·k px bajo la clavija) dentro de la placa, con su margen
        const auto inY = juce::jmin (juce::jmax (outY + 54.0f * k, r.getHeight() * 0.62f), r.getHeight() - 35.0f * k);
        for (const auto output : { true, false })
        {
            std::vector<int> row;
            for (size_t j = 0; j < model.jacks.size(); ++j)
                if (model.jacks[j].output == output && shown ((int) j)) row.push_back ((int) j);
            const auto w = (r.getWidth() - 40.0f) / (float) juce::jmax (1, (int) row.size());
            (output ? outLabelW : inLabelW) = w - 4.0f; // rótulos como mucho del ancho de su columna (no invaden la vecina)
            for (size_t n = 0; n < row.size(); ++n)
                jacks[(size_t) row[n]] = { r.getX() + 40.0f + w * ((float) n + 0.5f), r.getY() + (output ? outY : inY) };
        }
        placeHandles();
    }

    // Parrilla: columna de salidas de gridLeft px (LED + rótulo + clavija, repartidas en el alto) y, a su derecha, las
    // entradas en celdas iguales. Cada celda: línea del grupo 19·k px sobre la clavija y dos rótulos hasta 35·k px debajo, así
    // que la clavija va 6·k px por encima del centro de su fila. Escala k: la que den la celda (58 x 66 px base) y 1..1,6
    void layoutGrid (juce::Rectangle<float> r)
    {
        const auto cols = model.gridColumns;
        std::vector<std::pair<int, int>> cell (model.jacks.size(), { -1, -1 });
        int row = 0, col = 0;
        juce::String group;
        bool first = true;
        for (size_t j = 0; j < model.jacks.size(); ++j)
        {
            const auto& d = model.jacks[j];
            if (d.output || ! shown ((int) j)) continue;
            if (first || d.group != group) // empieza un grupo: si no cabe en lo que queda de la fila, a la siguiente
            {
                int n = 0;
                for (auto m = j; m < model.jacks.size() && model.jacks[m].group == d.group; ++m)
                    if (! model.jacks[m].output && shown ((int) m)) ++n;
                if (col > 0 && col + juce::jmin (n, cols) > cols) { ++row; col = 0; }
                group = d.group;
                first = false;
            }
            if (col >= cols) { ++row; col = 0; }
            cell[j] = { row, col++ };
        }
        const auto rows = row + 1;
        const auto rowH = r.getHeight() / (float) rows;
        if (largeK > 0.0f)
        {
            k = juce::jlimit (1.0f, largeK, juce::jmin (r.getWidth() / (gridLeftBase + 58.0f * (float) cols), rowH / 66.0f));
            gridLeft = gridLeftBase * k;
        }
        const auto colW = (r.getWidth() - gridLeft) / (float) cols;
        if (largeK <= 0.0f)
            k = juce::jlimit (1.0f, 1.6f, juce::jmin (colW / 58.0f, rowH / 66.0f));
        inLabelW = colW - 4.0f;
        outLabelW = gridLeft - 30.0f * (largeK > 0.0f ? k : 1.0f); // a su izquierda, el LED
        int outs = 0;
        for (size_t j = 0; j < model.jacks.size(); ++j)
            if (model.jacks[j].output && shown ((int) j)) ++outs;
        int n = 0;
        for (size_t j = 0; j < model.jacks.size(); ++j)
        {
            if (! shown ((int) j)) continue;
            if (model.jacks[j].output) // rótulo 17·k encima: la clavija, 8·k por debajo del centro de su tramo
                jacks[j] = { r.getX() + 0.5f * gridLeft + 6.0f, r.getY() + r.getHeight() * ((float) n++ + 0.5f) / (float) juce::jmax (1, outs) + 8.0f * k };
            else
                jacks[j] = { r.getX() + gridLeft + colW * ((float) cell[j].second + 0.5f),
                             r.getY() + rowH * ((float) cell[j].first + 0.5f) - 6.0f * k };
        }
        placeZoom (r);
    }

    // Lupa: en el hueco entre la clavija de la primera salida y el rótulo de la segunda (23·k px sobre su clavija), hacia la
    // izquierda de la columna para no quedar bajo los cables; sin sitio (< 16 px) no se muestra
    void placeZoom (juce::Rectangle<float> r)
    {
        std::vector<int> outs;
        for (size_t j = 0; j < model.jacks.size(); ++j)
            if (model.jacks[j].output && shown ((int) j)) outs.push_back ((int) j);
        const auto room = onZoom && outs.size() > 1;
        const auto y0 = room ? jacks[(size_t) outs[0]].y + 10.0f * k : 0.0f, y1 = room ? jacks[(size_t) outs[1]].y - 24.0f * k : 0.0f;
        const auto size = juce::jmin (28.0f, y1 - y0 - 2.0f);
        zoom.setVisible (room && size >= 16.0f);
        if (zoom.isVisible())
            zoom.setBounds (juce::Rectangle<float> (size, size).withCentre ({ r.getX() + 0.5f * gridLeft - 10.0f, 0.5f * (y0 + y1) }).toNearestInt());
    }

    void placeHandles()
    {
        const auto handle = juce::roundToInt (18.0f * k);
        for (auto& h : handles)
        {
            h->setVisible (shown (h->jack));
            h->setBounds (juce::Rectangle<int> (handle, handle).withCentre (jacks[(size_t) h->jack].roundToInt()));
        }
    }

    void paint (juce::Graphics& g) override
    {
        paintPlate (g);
        for (size_t j = 0; j < jacks.size(); ++j)
            if (shown ((int) j)) paintJack (g, jacks[j]);
        const auto now = juce::Time::getMillisecondCounterHiRes();
        for (const auto& c : current)
        {
            if (! shown (c.out) || ! shown (c.in) || (c.out == dragOut && c.in == pickedIn))
                continue;
            const auto it = wobbleStart.find (key (c));
            paintCable (g, jacks[(size_t) c.out], jacks[(size_t) c.in], c.colour.withMultipliedAlpha (c.faint ? 0.4f : 1.0f),
                        k * (c.thin ? thinWidth : model.jacks[(size_t) c.out].name == "OSC 1" ? mainWidth : cableWidth),
                        it != wobbleStart.end() ? wobble (now, it->second) : 1.0f);
        }
        // Rótulos de los cables (cantidad de los secundarios): en el punto medio de la curva, en una pastilla del color del cable
        g.setFont (juce::FontOptions (9.0f * k, juce::Font::bold));
        for (const auto& c : current)
        {
            if (c.label.isEmpty() || ! shown (c.out) || ! shown (c.in) || (c.out == dragOut && c.in == pickedIn))
                continue;
            const auto a = jacks[(size_t) c.out], b = jacks[(size_t) c.in];
            const auto drop = juce::jlimit (10.0f * k, 40.0f * k, 0.3f * a.getDistanceFrom (b));
            const auto mid = (a + b) * 0.5f + juce::Point<float> (0.0f, 0.75f * drop);
            const auto w = juce::GlyphArrangement::getStringWidth (juce::FontOptions (9.0f * k, juce::Font::bold), c.label) + 8.0f;
            const auto box = juce::Rectangle<float> (w, 12.0f * k).withCentre (mid);
            g.setColour (Skin::black().withAlpha (0.75f));
            g.fillRect (box);
            g.setColour (c.colour.withMultipliedAlpha (c.faint ? 0.5f : 1.0f));
            g.drawRect (box, 1.0f);
            g.drawText (c.label, box, juce::Justification::centred);
        }
        if (dragFrom >= 0) // cable en la mano: del conector fijo al ratón
            paintCable (g, jacks[(size_t) dragFrom], dragPoint, dragColour, k * cableWidth, 1.0f);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        dragFrom = dragOut = pickedIn = -1;
        if (e.mods.isPopupMenu())
        {
            const auto j = nearestJack (e.position, 12.0f * k);
            if (j >= 0 && ! model.jacks[(size_t) j].output && model.inputMenu)
                model.inputMenu (j, *this);
            return;
        }
        const auto j = nearestJack (e.position, 12.0f * k);
        if (j < 0) return;
        dragFrom = j;
        dragColour = Skin::white().withAlpha (0.8f);
        if (model.jacks[(size_t) j].output)
            dragOut = j;
        else // entrada con cable: se coge la clavija (la última dibujada); el cable cuelga de su salida
            for (const auto& c : current)
                if (c.in == j) { dragFrom = dragOut = c.out; pickedIn = j; dragColour = c.colour; }
        dragPoint = e.position;
        repaint();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragFrom < 0) return;
        dragPoint = e.position;
        repaint();
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (dragFrom < 0) return;
        const auto target = nearestJack (e.position, 14.0f * k);
        const auto targetIn = target >= 0 && ! model.jacks[(size_t) target].output;
        if (pickedIn >= 0 && target != pickedIn && model.removable (dragOut, pickedIn) && (targetIn || target < 0))
            model.unplug (dragOut, pickedIn); // la clavija sale de su entrada (a otra entrada o fuera)
        if (target >= 0 && target != pickedIn)
        {
            const auto out = dragOut >= 0 ? dragOut : (model.jacks[(size_t) target].output ? target : -1);
            const auto in = targetIn ? target : (! model.jacks[(size_t) dragFrom].output ? dragFrom : -1);
            if (out >= 0 && in >= 0)
            {
                const auto ok = model.connectFrom ? model.connectFrom (out, in, pickedIn) : model.connect (out, in);
                const auto rejected = ! ok && model.note != nullptr && model.note->isNotEmpty();
                noteSince = rejected ? juce::Time::getMillisecondCounterHiRes() : -1.0e9;
                noticeShown = rejected;
                if (onNotice) onNotice (rejected ? *model.note : juce::String()); // una conexión correcta quita el aviso anterior
            }
        }
        dragFrom = dragOut = pickedIn = -1;
        timerCallback(); // el cambio se ve (y oscila) ya, sin esperar al temporizador
        repaint();
    }

    // Fija un parámetro con su gesto (un paso de deshacer); para los modelos
    static void setParam (APVTS& s, const char* id, float value)
    {
        if (auto* p = s.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (value));
            p->endChangeGesture();
        }
    }
    static float param (APVTS& s, const char* id)
    {
        auto* v = s.getRawParameterValue (id);
        return v != nullptr ? v->load() : 0.0f;
    }

private:
    // Lupa con un "+" dentro de la lente, en la tinta del skin; al pasar, en el color de acento. Cursor de mano
    struct ZoomButton : juce::Button
    {
        ZoomButton() : juce::Button ("Zoom") { setMouseCursor (juce::MouseCursor::PointingHandCursor); setWantsKeyboardFocus (false); }
        void paintButton (juce::Graphics& g, bool over, bool down) override
        {
            const auto b = getLocalBounds().toFloat().reduced (down ? 3.0f : 2.0f);
            const auto s = b.getWidth();
            const auto lens = juce::Rectangle<float> (0.66f * s, 0.66f * s).withPosition (b.getPosition());
            const auto c = lens.getCentre();
            const auto edge = c + juce::Point<float> (0.2333f * s, 0.2333f * s); // punto de la lente a 45° (0,33·s·cos 45°)
            g.setColour (over ? Skin::accent() : Skin::white().withAlpha (0.8f));
            g.drawLine ({ edge, b.getBottomRight().translated (-1.0f, -1.0f) }, 0.14f * s);
            g.drawEllipse (lens.reduced (0.04f * s), 0.085f * s);
            g.fillRect (juce::Rectangle<float> (0.30f * s, 0.075f * s).withCentre (c));
            g.fillRect (juce::Rectangle<float> (0.075f * s, 0.30f * s).withCentre (c));
        }
    };

    // Asa invisible sobre una clavija con parámetro: recibe el clic derecho (ParamMenu) y pasa el resto del ratón al panel
    struct JackHandle : juce::Component, juce::SettableTooltipClient
    {
        JackHandle (PatchBay& o, int j) : owner (o), jack (j) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
        void mouseDown (const juce::MouseEvent& e) override
        {
            forwarding = ! e.mods.isPopupMenu();
            if (forwarding) owner.mouseDown (e.getEventRelativeTo (&owner));
        }
        void mouseDrag (const juce::MouseEvent& e) override { if (forwarding) owner.mouseDrag (e.getEventRelativeTo (&owner)); }
        void mouseUp (const juce::MouseEvent& e) override
        {
            if (forwarding) owner.mouseUp (e.getEventRelativeTo (&owner));
            forwarding = false;
        }
        PatchBay& owner;
        const int jack;
        bool forwarding = false;
    };

    static int key (const Cable& c) { return c.out * 64 + c.in; }
    bool shown (int j) const { return ! model.visible || model.visible (j); }

    int columns() const
    {
        int outs = 0, ins = 0;
        for (size_t j = 0; j < model.jacks.size(); ++j)
            if (shown ((int) j)) ++(model.jacks[j].output ? outs : ins);
        return juce::jmax (outs, ins);
    }

    int nearestJack (juce::Point<float> p, float radius) const
    {
        int best = -1;
        auto bestD = radius;
        for (size_t j = 0; j < jacks.size(); ++j)
        {
            if (! shown ((int) j)) continue;
            const auto d = p.getDistanceFrom (jacks[j]);
            if (d <= bestD) { bestD = d; best = (int) j; }
        }
        return best;
    }

    // Oscilación al conectar: 1 + 0,8·e^(-t/80 ms)·sin(2π·6 Hz·t) durante 350 ms (a los 350 ms la envolvente es e^-4,4 = 1,2 %)
    static float wobble (double nowMs, double startMs)
    {
        const auto t = (nowMs - startMs) / 1000.0;
        if (t < 0.0 || t > 0.35) return 1.0f;
        return (float) (1.0 + 0.8 * std::exp (-t / 0.08) * std::sin (juce::MathConstants<double>::twoPi * 6.0 * t));
    }

    static constexpr float mainWidth = 4.5f, cableWidth = 3.6f, thinWidth = 2.4f; // grosor (px): OSC 1, normal, secundario

    // Placa serigrafiada: fondo más oscuro con tornillos en las esquinas, título, rótulos de fila y, bajo cada clavija, su
    // nombre (salidas en recuadro claro encima, como en los paneles de módulos; entradas debajo, con el mando equivalente)
    void paintPlate (juce::Graphics& g) const
    {
        const auto plate = getLocalBounds().toFloat();
        if (Skin::light())
        {
            // Modern (crema): placa de aluminio pulido. Degradado vertical de plata clara a gris medio, vetas del cepillado
            // (las de Brushed Metal), un brillo diagonal blanco al 35 % en el 30 % del recorrido y canto oscuro; la
            // serigrafía en tinta (Skin::white() es tinta en este skin) se lee sobre el metal claro
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffeef0f2), 0.0f, plate.getY(), juce::Colour (0xffb4b9bf), 0.0f, plate.getBottom(), false));
            g.fillRect (plate);
            g.setTiledImageFill (Skin::brushedTile(), 0, 0, 1.0f);
            g.fillRect (plate);
            juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.0f), plate.getTopLeft(), juce::Colours::white.withAlpha (0.0f), plate.getBottomRight(), false);
            sheen.addColour (0.3, juce::Colours::white.withAlpha (0.35f));
            g.setGradientFill (sheen);
            g.fillRect (plate);
            g.setColour (juce::Colours::white.withAlpha (0.8f)); // luz en el canto superior
            g.drawHorizontalLine (1, plate.getX() + 1.0f, plate.getRight() - 1.0f);
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.drawRect (plate, 1.0f);
        }
        else
        {
            g.setColour (Skin::black().withAlpha (0.35f));
            g.fillRoundedRectangle (plate, 0.0f);
            g.setColour (Skin::white().withAlpha (0.12f));
            g.drawRoundedRectangle (plate.reduced (0.5f), 0.0f, 1.0f);
        }
        // Serigrafía: tinta del skin. Sobre el aluminio claro (Modern) los alfas del panel oscuro dejaban los rótulos
        // secundarios grises (subrótulos al 45 %): +0,25 de opacidad, hasta 1
        const auto ink = [] (float alpha) { return Skin::white().withAlpha (Skin::light() ? juce::jmin (1.0f, alpha + 0.25f) : alpha); };
        for (auto c : { plate.getTopLeft() + juce::Point<float> (7.0f, 7.0f), plate.getTopRight() + juce::Point<float> (-7.0f, 7.0f),
                        plate.getBottomLeft() + juce::Point<float> (7.0f, -7.0f), plate.getBottomRight() + juce::Point<float> (-7.0f, -7.0f) })
        {
            const auto screw = juce::Rectangle<float> (6.0f, 6.0f).withCentre (c);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffc8ccd0), screw.getX(), screw.getY(), juce::Colour (0xff50555a),
                                                     screw.getRight(), screw.getBottom(), false));
            g.fillEllipse (screw);
            g.setColour (juce::Colour (0xff30343a));
            g.drawLine ({ c.translated (-2.0f, 1.0f), c.translated (2.0f, -1.0f) }, 0.9f);
        }
        g.setColour (ink (0.75f));
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        if (model.title.isNotEmpty()) // sin título si ya lo lleva la sección (MOD PATCH)
            g.drawText (model.title, plate.withHeight (16.0f).withTrimmedLeft (16.0f).translated (0.0f, 3.0f), juce::Justification::centredLeft);
        g.setFont (juce::FontOptions (9.5f * k, juce::Font::bold));
        g.setColour (ink (0.5f));
        if (model.gridColumns > 0) // parrilla: línea entre la columna de salidas y las entradas
        {
            g.setColour (ink (0.12f));
            g.drawVerticalLine (juce::roundToInt (3.0f + gridLeft - 4.0f), 10.0f, plate.getBottom() - 10.0f);
            g.setColour (ink (0.5f)); // los rótulos de fila siguientes, en su color (la línea lo cambiaba)
        }
        for (const auto output : { true, false }) // rótulo de fila, una vez, a la altura de su primera clavija visible
            for (size_t j = 0; j < (model.gridColumns > 0 ? 0 : jacks.size()); ++j)
                if (shown ((int) j) && model.jacks[j].output == output)
                {
                    g.drawText (output ? "OUT" : "IN", juce::Rectangle<float> (6.0f, jacks[j].y - 6.0f * k, 34.0f, 12.0f * k),
                                juce::Justification::centredLeft);
                    break;
                }
        // Grupos de entradas: rótulo y una línea sobre las clavijas seguidas del mismo grupo (como la serigrafía de un panel)
        for (size_t j = 0; j < jacks.size();)
        {
            const auto& d = model.jacks[j];
            if (d.output || d.group.isEmpty() || ! shown ((int) j)) { ++j; continue; }
            auto last = j;
            for (auto n = j + 1; n < jacks.size() && model.jacks[n].group == d.group; ++n)
                if (shown ((int) n))
                {
                    if (std::abs (jacks[n].y - jacks[j].y) > 1.0f) break; // otra fila de la parrilla
                    last = n;
                }
            const auto x0 = jacks[j].x - 0.42f * inLabelW, x1 = jacks[last].x + 0.42f * inLabelW, y = jacks[j].y - 19.0f * k;
            g.setColour (ink (0.28f));
            g.drawHorizontalLine (juce::roundToInt (y), x0, x1);
            g.drawVerticalLine (juce::roundToInt (x0), y, y + 4.0f * k);
            g.drawVerticalLine (juce::roundToInt (x1), y, y + 4.0f * k);
            const auto tw = juce::GlyphArrangement::getStringWidth (juce::FontOptions (8.5f * k, juce::Font::bold), d.group) + 8.0f;
            const auto label = juce::Rectangle<float> (tw, 10.0f * k).withCentre ({ 0.5f * (x0 + x1), y });
            g.setColour (Skin::black().withAlpha (0.55f));
            g.fillRect (label);
            g.setColour (ink (0.6f));
            g.setFont (juce::FontOptions (8.5f * k, juce::Font::bold));
            g.drawText (d.group, label, juce::Justification::centred);
            for (j = last + 1; j < jacks.size() && ! shown ((int) j); ++j) {}
        }
        for (size_t j = 0; j < jacks.size(); ++j)
        {
            if (! shown ((int) j)) continue;
            const auto& d = model.jacks[j];
            const auto at = jacks[j];
            if (d.output) // encima de la clavija: los cables bajan desde ella y no lo tapan
            {
                const auto box = juce::Rectangle<float> (juce::jmin (46.0f * k, outLabelW), 12.0f * k).withCentre (at.translated (0.0f, -17.0f * k));
                if (model.activity) // LED de actividad a la izquierda del rótulo: late con la salida
                    paintLed (g, ledRect ((int) j), model.activity ((int) j));
                g.setColour (Skin::white().withAlpha (0.78f));
                g.fillRoundedRectangle (box, 0.0f);
                g.setColour (Skin::black());
                g.setFont (juce::FontOptions (9.5f * k, juce::Font::bold));
                g.drawFittedText (d.name, box.toNearestInt(), juce::Justification::centred, 1, 0.7f);
                continue;
            }
            g.setColour (ink (0.85f));
            g.setFont (juce::FontOptions (9.5f * k, juce::Font::bold));
            g.drawFittedText (d.name, juce::Rectangle<float> (juce::jmin (50.0f * k, inLabelW), 12.0f * k).withCentre (at.translated (0.0f, 17.0f * k)).toNearestInt(),
                              juce::Justification::centred, 1, 0.7f);
            g.setColour (ink (0.45f));
            g.setFont (juce::FontOptions (9.0f * k));
            g.drawFittedText (d.sub, juce::Rectangle<float> (juce::jmin (54.0f * k, inLabelW), 11.0f * k).withCentre (at.translated (0.0f, 29.0f * k)).toNearestInt(),
                              juce::Justification::centred, 1, 0.7f);
        }
    }

    juce::Rectangle<float> ledRect (int j) const
    {
        const auto at = jacks[(size_t) j];
        const auto half = 0.5f * juce::jmin (46.0f * k, outLabelW);
        return juce::Rectangle<float> (7.0f * k, 7.0f * k).withCentre (at.translated (-half - 7.0f * k, -17.0f * k));
    }
    // LED de actividad de una salida (late con su LFO): monitor, verde (MonitorLed, Skin.h) por la norma de la interfaz;
    // el rojo queda para "función encendida"
    static void paintLed (juce::Graphics& g, juce::Rectangle<float> r, float level)
    {
        level = juce::jlimit (0.0f, 1.0f, level);
        g.setColour (Skin::black().withAlpha (0.6f));
        g.fillEllipse (r.expanded (1.0f));
        g.setColour (MonitorLed::off.interpolatedWith (MonitorLed::on, level));
        g.fillEllipse (r);
        if (level > 0.05f)
        {
            g.setColour (MonitorLed::on.withAlpha (0.35f * level));
            g.fillEllipse (r.expanded (2.5f));
        }
    }

    // Hembra del panel: tuerca metálica (degradado radial, luz arriba a la izquierda), aro de sombra y el agujero
    void paintJack (juce::Graphics& g, juce::Point<float> c) const
    {
        const auto nut = juce::Rectangle<float> (14.0f * k, 14.0f * k).withCentre (c);
        g.setColour (Skin::black().withAlpha (0.45f));
        g.fillEllipse (nut.translated (0.6f, 1.2f).expanded (0.8f));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8dce0), nut.getX() + 3.0f, nut.getY() + 3.0f,
                                                 juce::Colour (0xff4a4f55), nut.getRight(), nut.getBottom(), true));
        g.fillEllipse (nut);
        g.setColour (juce::Colour (0xff22262a));
        g.drawEllipse (nut.reduced (0.5f), 0.8f);
        const auto hole = juce::Rectangle<float> (6.0f * k, 6.0f * k).withCentre (c);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff000000), hole.getCentreX(), hole.getCentreY(),
                                                 juce::Colour (0xff30343a), hole.getRight(), hole.getBottom(), true));
        g.fillEllipse (hole);
    }

    // Cable colgante entre dos puntos: el vientre baja con la distancia (de 10 a 40 px), escalado por sag
    void paintCable (juce::Graphics& g, juce::Point<float> a, juce::Point<float> b, juce::Colour colour, float width, float sag) const
    {
        const auto drop = juce::jlimit (10.0f * k, 40.0f * k, 0.3f * a.getDistanceFrom (b)) * sag;
        const auto c1 = a + (b - a) / 3.0f + juce::Point<float> (0.0f, drop), c2 = a + (b - a) * (2.0f / 3.0f) + juce::Point<float> (0.0f, drop);
        juce::Path p;
        p.startNewSubPath (a);
        p.cubicTo (c1, c2, b);
        strokeCable (g, p, a, c1, b, c2, colour, width);
    }

    // Cable de goma con volumen: sombra proyectada difusa (dos trazos), borde oscuro, cuerpo, núcleo más claro desplazado
    // hacia la luz (arriba a la izquierda) y brillo especular fino. Después, las dos clavijas, orientadas hacia su punto de
    // control (la dirección por la que sale el cable)
    void strokeCable (juce::Graphics& g, const juce::Path& p, juce::Point<float> a, juce::Point<float> ca,
                             juce::Point<float> b, juce::Point<float> cb, juce::Colour colour, float width) const
    {
        const auto alpha = colour.getFloatAlpha();
        const auto stroke = [&] (float w, juce::Colour c, juce::Point<float> off)
        {
            g.setColour (c);
            g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                          juce::AffineTransform::translation (off.x, off.y));
        };
        stroke (width + 6.0f, Skin::black().withAlpha (0.12f * alpha), { 2.0f, 4.0f });
        stroke (width + 2.5f, Skin::black().withAlpha (0.22f * alpha), { 1.2f, 2.6f });
        stroke (width + 1.6f, colour.darker (0.9f), {});
        stroke (width, colour, {});
        stroke (width * 0.45f, colour.brighter (0.45f).withMultipliedAlpha (0.8f), { -0.25f * width, -0.25f * width });
        stroke (0.9f, juce::Colours::white.withAlpha (0.45f * alpha), { -0.32f * width, -0.32f * width });
        paintPlug (g, a, ca, colour, width);
        paintPlug (g, b, cb, colour, width);
    }

    // Clavija enchufada vista desde delante: funda de alivio (del color del cable, se estrecha hasta el cable a lo largo de
    // su salida, con dos estrías), collar metálico sobre la hembra y capuchón del color del cable con reflejo
    void paintPlug (juce::Graphics& g, juce::Point<float> at, juce::Point<float> toward, juce::Colour colour, float width) const
    {
        const auto alpha = colour.getFloatAlpha();
        auto dir = toward - at;
        const auto len = dir.getDistanceFromOrigin();
        dir = len > 0.001f ? dir / len : juce::Point<float> (0.0f, 1.0f);
        const juce::Point<float> nrm (-dir.y, dir.x);
        // Funda: trapecio de 14 px, de 9 px de ancho junto al collar al ancho del cable
        const auto bootLen = 14.0f * k, w0 = 4.5f * k, w1 = 0.5f * width + 0.3f;
        const auto p0 = at + dir * (4.0f * k), p1 = at + dir * bootLen;
        juce::Path boot;
        boot.startNewSubPath (p0 + nrm * w0);
        boot.lineTo (p1 + nrm * w1);
        boot.lineTo (p1 - nrm * w1);
        boot.lineTo (p0 - nrm * w0);
        boot.closeSubPath();
        g.setColour (Skin::black().withAlpha (0.25f * alpha));
        g.fillPath (boot, juce::AffineTransform::translation (1.2f, 2.6f));
        g.setGradientFill (juce::ColourGradient (colour.brighter (0.35f), p0 + nrm * w0, colour.darker (0.7f), p0 - nrm * w0, false));
        g.fillPath (boot);
        g.setColour (colour.darker (1.0f).withAlpha (0.6f * alpha));
        for (auto t : { 7.0f * k, 10.0f * k }) // estrías
        {
            const auto c = at + dir * t;
            const auto half = w0 + (w1 - w0) * (t - 4.0f * k) / (bootLen - 4.0f * k);
            g.drawLine ({ c + nrm * half, c - nrm * half }, 0.9f);
        }
        // Collar metálico (más ancho que la hembra) y capuchón
        const auto collar = juce::Rectangle<float> (15.0f * k, 15.0f * k).withCentre (at);
        g.setColour (Skin::black().withAlpha (0.4f * alpha));
        g.fillEllipse (collar.translated (0.8f, 1.8f));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff0f2f4).withAlpha (alpha), collar.getX() + 3.0f, collar.getY() + 3.0f,
                                                 juce::Colour (0xff5a6068).withAlpha (alpha), collar.getRight(), collar.getBottom(), true));
        g.fillEllipse (collar);
        g.setColour (juce::Colour (0xff202428).withAlpha (alpha));
        g.drawEllipse (collar.reduced (0.4f), 0.8f);
        const auto cap = collar.reduced (3.5f * k);
        g.setGradientFill (juce::ColourGradient (colour.brighter (0.6f), cap.getX() + 1.5f, cap.getY() + 1.5f,
                                                 colour.darker (0.8f), cap.getRight(), cap.getBottom(), true));
        g.fillEllipse (cap);
        g.setColour (juce::Colours::white.withAlpha (0.55f * alpha));
        g.fillEllipse (juce::Rectangle<float> (2.6f, 2.0f).withCentre (cap.getPosition() + juce::Point<float> (2.6f, 2.4f)));
    }

    // Sondea los cables: los nuevos oscilan; si cambia la visibilidad (otro motor), recoloca. A 60 Hz solo mientras algo
    // oscila; si no, 15 Hz
    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        const auto now = juce::Time::getMillisecondCounterHiRes();
        auto next = model.cables();
        bool changed = next.size() != current.size();
        for (const auto& c : next)
        {
            const auto same = std::find_if (current.begin(), current.end(), [&] (const Cable& o) { return key (o) == key (c); });
            if (same == current.end()) { wobbleStart[key (c)] = now; changed = true; }
            else if (same->faint != c.faint) changed = true;
        }
        unsigned visibleMask = 0;
        for (size_t j = 0; j < model.jacks.size() && j < 32; ++j)
            visibleMask |= shown ((int) j) ? 1u << j : 0u;
        if (visibleMask != lastVisible) { lastVisible = visibleMask; resized(); changed = true; }
        if (changed)
        {
            current = std::move (next);
            repaint();
        }
        double latest = -1.0e9;
        for (const auto& w : wobbleStart) latest = juce::jmax (latest, w.second);
        const auto animating = now - latest < 400.0;
        if (animating) repaint();
        if (model.activity) // LED: solo su rectángulo
            for (size_t j = 0; j < model.jacks.size(); ++j)
                if (model.jacks[j].output && shown ((int) j)) repaint (ledRect ((int) j).expanded (4.0f).toNearestInt());
        if (noticeShown && now - noteSince > 4000.0) // se acabó el aviso
        {
            noticeShown = false;
            if (onNotice) onNotice ({});
        }
        const auto hz = animating ? 60 : model.activity ? 30 : 15;
        if (getTimerInterval() != 1000 / hz) startTimerHz (hz);
    }

    APVTS& apvts;
    Model model;
    std::vector<juce::Point<float>> jacks;
    std::vector<std::unique_ptr<JackHandle>> handles; // antes que menus: los ParamMenu se destruyen primero
    std::vector<std::unique_ptr<ParamMenu>> menus;
    std::vector<Cable> current;
    std::map<int, double> wobbleStart;
    unsigned lastVisible = ~0u;
    struct Dock { int left = 0, top = 0, bottom = 0; } dock;
    float k = 1.0f; // escala de clavijas, cables y rótulos (resized)
    float outLabelW = 46.0f, inLabelW = 54.0f; // ancho máximo de los rótulos: el de la columna de su fila (resized)
    static constexpr float gridLeftBase = 84.0f; // parrilla: ancho de la columna de salidas (LED, rótulo y clavija)
    float gridLeft = gridLeftBase;               // el actual: crece con la escala en el panel ampliado
    float largeK = 0.0f;                         // > 0: panel ampliado, con esta escala máxima (setMaxScale)
    ZoomButton zoom;
    std::function<void()> onZoom;
    bool noticeShown = false;
    int dragFrom = -1, dragOut = -1, pickedIn = -1;
    double noteSince = -1.0e9; // cuándo se rechazó la última conexión (aviso)
    juce::Colour dragColour;
    juce::Point<float> dragPoint;
};

// Oscilador complejo y sincronías de los osciladores. Salidas: OSC 1, OSC 2, OSC 3, NOISE, INT (el modulador interno: Mod
// Wave y Ratio). Entradas:
//  - CARR = complexOn: solo desde OSC 1 (la portadora).
//  - MOD = complexModSource (Internal, Osc 2, Osc 3, Noise): siempre tiene cable; quitarlo vuelve a INT.
//  - SYNC = modSync: Osc 1 se reinicia con el modulador; solo desde la salida que ya va a MOD (hay un único modulador) y no
//    desde NOISE (no tiene ciclo).
//  - SYNC 2 = osc2Sync, SYNC 3 = osc3Sync: Osc 2 / Osc 3 se reinician con Osc 1; solo desde OSC 1.
inline PatchBay::Model complexPatch (APVTS& s)
{
    enum { osc1, osc2, osc3, noise, intMod, carr, mod, sync, sync2, sync3 };
    // Salida de cada Mod Src: las Wavetable y los Sample de Osc 2 / Osc 3 (4-7) salen de su oscilador, con su afinación y su ciclo
    const auto outOf = [] (int src) { return src == 1 || src == 4 || src == 5 ? (int) osc2 : src == 2 || src == 6 || src == 7 ? (int) osc3
                                             : src == 3 ? (int) noise : (int) intMod; };
    PatchBay::Model m;
    m.title = "PATCH";
    m.jacks = {
        { "OSC 1", {}, "OSC 1 output. Drag a cable to CARR (Osc 1 goes through the complex oscillator) or to SYNC 2 / SYNC 3.", true },
        { "OSC 2", {}, "OSC 2 output. Drag a cable to MOD: Osc 2 modulates Osc 1 (FM, AM / ring).", true },
        { "OSC 3", {}, "OSC 3 output. Drag a cable to MOD: Osc 3 modulates Osc 1 (FM, AM / ring).", true },
        { "NOISE", {}, "NOISE output (its current colour). Drag a cable to MOD: noise modulates Osc 1 (noisy FM, AM / ring).", true },
        { "INT", {}, "INT: the internal modulator of the complex oscillator (Mod Wave and Ratio). Drag a cable to MOD.", true },
        { "CARR", "= On", "CARR (carrier): plugged from OSC 1 = Complex On; Osc 1 goes through the complex oscillator. Drag the "
                          "plug out to turn it off. Right-click: MIDI Learn, value, reset.", false, "complexOn" },
        { "MOD", "= Mod Src", "MOD: the modulator of Osc 1. INT = the internal one (Mod Wave and Ratio); OSC 2 / OSC 3 = that "
                              "oscillator as tuned in its tab; NOISE = the noise. Drag the plug out to go back to INT. Right-click: "
                              "MIDI Learn, value, reset.", false, "complexModSource" },
        { "SYNC", "= Sync", "SYNC: plugged = Osc 1 restarts its cycle with each cycle of the modulator (hard sync). Only from the "
                            "output plugged into MOD, not from NOISE. Drag the plug out to turn it off.", false, "modSync" },
        { "SYNC 2", "= Osc 2 Sync", "SYNC 2: plugged from OSC 1 = Osc 2 restarts with each cycle of Osc 1 (hard sync; raise "
                                    "the tuning of Osc 2 for the classic sync lead). Drag the plug out to turn it off.", false, "osc2Sync" },
        { "SYNC 3", "= Osc 3 Sync", "SYNC 3: plugged from OSC 1 = Osc 3 restarts with each cycle of Osc 1 (hard sync). Drag "
                                    "the plug out to turn it off.", false, "osc3Sync" } };
    const auto on = [&s] { return PatchBay::param (s, "complexOn") > 0.5f; };
    const auto src = [&s] { return juce::jlimit (0, 7, (int) PatchBay::param (s, "complexModSource")); };
    m.cables = [&s, on, src, outOf]
    {
        std::vector<PatchBay::Cable> c;
        auto osc1Sounds = PatchBay::param (s, "osc1Level") > 0.0f;
        for (int i = 1; i <= ModMatrix::numSlots && ! osc1Sounds; ++i)
            osc1Sounds = juce::roundToInt (PatchBay::param (s, ("mtxDst" + juce::String (i)).toRawUTF8())) == ModMatrix::dstOsc1Level
                      && juce::roundToInt (PatchBay::param (s, ("mtxSrc" + juce::String (i)).toRawUTF8())) != ModMatrix::srcNone;
        const auto faint = ! on() || ! osc1Sounds; // con el complejo apagado o sin Osc 1, MOD y SYNC no actúan
        c.push_back ({ outOf (src()), mod, Skin::c (0xffe0a040), faint });
        if (PatchBay::param (s, "modSync") > 0.5f) c.push_back ({ outOf (src()), sync, Skin::c (0xff60c080), faint || src() == 3 }); // el ruido no tiene ciclo
        if (PatchBay::param (s, "osc2Sync") > 0.5f) c.push_back ({ osc1, sync2, Skin::c (0xffb080e0), false });
        if (PatchBay::param (s, "osc3Sync") > 0.5f) c.push_back ({ osc1, sync3, Skin::c (0xffb080e0), false });
        if (on()) c.push_back ({ osc1, carr, Skin::accent(), false });
        return c;
    };
    m.connect = [&s, src, outOf] (int out, int in)
    {
        if (in == carr && out == osc1)                       PatchBay::setParam (s, "complexOn", 1.0f);
        else if (in == mod && out != osc1)                   PatchBay::setParam (s, "complexModSource", out == intMod ? 0.0f : out == osc2 ? 1.0f : out == osc3 ? 2.0f : 3.0f);
        else if (in == sync && out == outOf (src()) && out != noise) PatchBay::setParam (s, "modSync", 1.0f);
        else if (in == sync2 && out == osc1)                 PatchBay::setParam (s, "osc2Sync", 1.0f);
        else if (in == sync3 && out == osc1)                 PatchBay::setParam (s, "osc3Sync", 1.0f);
        else return false;
        return true;
    };
    m.removable = [] (int, int) { return true; };
    m.unplug = [&s] (int, int in)
    {
        static const std::map<int, const char*> ids { { carr, "complexOn" }, { mod, "complexModSource" }, { sync, "modSync" },
                                                      { sync2, "osc2Sync" }, { sync3, "osc3Sync" } };
        if (const auto it = ids.find (in); it != ids.end())
            PatchBay::setParam (s, it->second, 0.0f); // MOD: Internal
    };
    return m;
}

// Patch de los LFO: cada LFO tiene su destino principal (lfoTarget, lfo2Target; un cable grueso que se cambia de sitio, no se
// quita) y, además, cables secundarios a 21 de los destinos de la matriz: cada uno es una ranura de la matriz con
// LFO 1 / LFO 2 de fuente (cable fino con su cantidad). Sacar un cable nuevo de una salida crea una ranura (en la primera
// libre; si las 8 están ocupadas, avisa); quitar su clavija la libera; moverla a otra entrada cambia el destino y conserva
// la cantidad. Clic derecho en una entrada: la cantidad de sus cables secundarios. LFO 1 -> PWM sigue siendo pwmDepth (la
// perilla PWM de Osc 1, atenuador; existe si pwmDepth > 0). Principales: LFO 1 a PITCH (vibrato), AMP (trémolo) o CUTOFF;
// LFO 2, además, a PWM, PITCH 2 y WT POS. LED de cada salida: late a la frecuencia de su LFO (fase de la interfaz, como
// LfoView), apagado si el LFO no actúa. withLfo2 false (Theremin): solo LFO 1, a PITCH o AMP, sin matriz
inline PatchBay::Model lfoPatch (APVTS& s, std::function<bool()> withLfo2)
{
    // Orden de las entradas = parrilla de 7 columnas por filas: OSC (4) + WAVETABLE (3), COMPLEX (5) + AMP (2), MIXER (4) + FILTER (3)
    enum { lfo1, lfo2, pitch, pitch2, pitch3, pwm, wt1, wt2, wt3, fm, timbre, am, symm, tmod, amp, pan, lvl1, lvl2, lvl3, noise, cutoff, reso, drive, numJacks };
    // Destino de la matriz de cada entrada (ModMatrix::Destination)
    static const std::map<int, int> dstOf { { pitch, ModMatrix::dstPitch }, { pitch2, ModMatrix::dstOsc2Pitch }, { pitch3, ModMatrix::dstOsc3Pitch },
        { pwm, ModMatrix::dstPulseWidth }, { lvl1, ModMatrix::dstOsc1Level }, { lvl2, ModMatrix::dstOsc2Level }, { lvl3, ModMatrix::dstOsc3Level },
        { noise, ModMatrix::dstNoiseLevel }, { fm, ModMatrix::dstFmIndex }, { timbre, ModMatrix::dstTimbre }, { am, ModMatrix::dstAmDepth },
        { symm, ModMatrix::dstSymmetry }, { tmod, ModMatrix::dstTimbreMod }, { wt1, ModMatrix::dstWtPosition },
        { wt2, ModMatrix::dstOsc2WtPosition }, { wt3, ModMatrix::dstOsc3WtPosition }, { cutoff, ModMatrix::dstCutoff },
        { reso, ModMatrix::dstResonance }, { drive, ModMatrix::dstDrive }, { amp, ModMatrix::dstVolume }, { pan, ModMatrix::dstPan } };
    const auto inOf = [] (int dst) { for (const auto& [in, d] : dstOf) if (d == dst) return in; return -1; };
    // Destinos principales: índice de lfoTarget / lfo2Target -> entrada
    static constexpr int primary1[] { pitch, amp, cutoff };
    static constexpr int primary2[] { pitch, amp, cutoff, pwm, pitch2, wt1 };
    PatchBay::Model m;
    const auto osc = juce::String ("OSC"), mixer = juce::String ("MIXER"), cx = juce::String ("COMPLEX"), wt = juce::String ("WAVETABLE"),
               flt = juce::String ("FILTER"), vca = juce::String ("AMP");
    const auto in = [] (const char* name, const char* sub, const char* tip, const juce::String& group)
    {
        PatchBay::Jack j; j.name = name; j.sub = sub; j.tip = tip; j.group = group; return j;
    };
    // Sin título en la placa: ya lo lleva su sección ("Mod Patch")
    m.jacks = {
        { "LFO 1", {}, "LFO 1 output. Its thick cable is its main target (PITCH, AMP or CUTOFF: LFO Target; move the plug to change "
                       "it). Drag more cables from here to any input: each one is a slot of the modulation matrix (thin cable with its "
                       "amount; right-click the input to set it, drag the plug out to remove it). A cable to PWM is the PWM knob of Osc 1. "
                       "The lamp blinks at the LFO rate. Right-click: LFO Target (MIDI Learn, value, reset).", true, "lfoTarget" },
        { "LFO 2", {}, "LFO 2 output. Its thick cable is its main target (PITCH, AMP, CUTOFF, PWM, PITCH 2 or WT POS: LFO 2 Target). "
                       "Drag more cables to any input: each one is a slot of the modulation matrix (thin cable with its amount). The lamp "
                       "blinks at the LFO rate. Right-click: LFO 2 Target.", true, "lfo2Target" },
        in ("PITCH", "vibrato", "PITCH: the pitch of the voice (vibrato).", osc),
        in ("PITCH 2", "Osc 2", "PITCH 2: the pitch of Osc 2 only.", osc),
        in ("PITCH 3", "Osc 3", "PITCH 3: the pitch of Osc 3 only (matrix).", osc),
        in ("PWM", "pulse width", "PWM: the pulse width of Osc 1. From LFO 1: the PWM knob of Osc 1 is its amount; drag the plug out "
                                  "to turn it off.", osc),
        in ("WT 1", "position", "WT 1: the wavetable position of Osc 1.", wt),
        in ("WT 2", "position", "WT 2: the wavetable position of Osc 2 (matrix).", wt),
        in ("WT 3", "position", "WT 3: the wavetable position of Osc 3 (matrix).", wt),
        in ("FM", "index", "FM: the FM index of the complex oscillator (matrix).", cx),
        in ("TIMBRE", "folder", "TIMBRE: the wavefolder of the complex oscillator (matrix).", cx),
        in ("AM", "ring", "AM: the AM/Ring of the complex oscillator (matrix).", cx),
        in ("SYMM", "folder", "SYMM: the Symmetry of the wavefolder of the complex oscillator (matrix).", cx),
        in ("T.MOD", "folder", "T.MOD: how much the modulator moves the wavefolder of the complex oscillator (matrix).", cx),
        in ("AMP", "tremolo", "AMP: the volume (tremolo).", vca),
        in ("PAN", "stereo", "PAN: the voice panning (matrix).", vca),
        in ("LVL 1", "Osc 1", "LVL 1: the level of Osc 1 (matrix).", mixer),
        in ("LVL 2", "Osc 2", "LVL 2: the level of Osc 2 (matrix).", mixer),
        in ("LVL 3", "Osc 3", "LVL 3: the level of Osc 3 (matrix).", mixer),
        in ("NOISE", "level", "NOISE: the noise level (matrix).", mixer),
        in ("CUTOFF", "filter", "CUTOFF: the filter cutoff.", flt),
        in ("RESO", "filter", "RESO: the filter resonance (matrix).", flt),
        in ("DRIVE", "filter", "DRIVE: the filter drive (matrix).", flt) };
    m.gridColumns = 7;

    const auto srcOfOut = [] (int out) { return out == lfo1 ? (int) ModMatrix::srcLfo1 : (int) ModMatrix::srcLfo2; };
    const auto slotId = [] (const char* what, int i) { return juce::String (what) + juce::String (i + 1); };
    const auto pval = [&s, slotId] (const char* what, int i) { return PatchBay::param (s, slotId (what, i).toRawUTF8()); };
    const auto setSlot = [&s, slotId] (int i, int src, int dst, float amt)
    {
        PatchBay::setParam (s, slotId ("mtxSrc", i).toRawUTF8(), (float) src);
        PatchBay::setParam (s, slotId ("mtxDst", i).toRawUTF8(), (float) dst);
        PatchBay::setParam (s, slotId ("mtxAmt", i).toRawUTF8(), amt);
    };
    // Ranura de la matriz con esa fuente y ese destino (-1 si no hay)
    const auto findSlot = [pval] (int src, int dst)
    {
        for (int i = 0; i < ModMatrix::numSlots; ++i)
            if (juce::roundToInt (pval ("mtxSrc", i)) == src && juce::roundToInt (pval ("mtxDst", i)) == dst) return i;
        return -1;
    };
    // Cantidad inicial de un cable nuevo: medio semitono en las alturas, una octava en el corte, un tercio de la resonancia..
    const auto defaultAmount = [] (int dst)
    {
        switch (dst)
        {
            case ModMatrix::dstPitch: case ModMatrix::dstOsc1Pitch: case ModMatrix::dstOsc2Pitch: case ModMatrix::dstOsc3Pitch: return 0.02f; // 0,48 st
            case ModMatrix::dstCutoff:    return 0.2f;  // 1 octava
            case ModMatrix::dstFmIndex:   return 0.2f;  // índice 1
            case ModMatrix::dstResonance: return 0.25f;
            default:                      return 0.5f;
        }
    };
    const auto pct = [] (float a) { return (a > 0.0f ? "+" : "") + juce::String (juce::roundToInt (a * 100.0f)) + " %"; };
    auto lastAmount = std::make_shared<float> (0.0f); // cantidad del cable que se acaba de desenchufar (al moverlo, la conserva)
    auto lastPwm = std::make_shared<float> (0.3f);    // último pwmDepth distinto de 0 (para volver a conectar)
    const auto blue = Skin::c (0xff42a2c8), pink = Skin::c (0xffd070c0);
    const auto t1 = [&s] { return juce::jlimit (0, 2, (int) PatchBay::param (s, "lfoTarget")); };
    const auto t2 = [&s] { return juce::jlimit (0, 5, (int) PatchBay::param (s, "lfo2Target")); };

    m.cables = [&s, lastPwm, pval, inOf, pct, blue, pink, t1, t2, withLfo2]
    {
        std::vector<PatchBay::Cable> c;
        if (withLfo2()) // secundarios (matriz): debajo de los principales
            for (int i = 0; i < ModMatrix::numSlots; ++i)
            {
                const auto src = juce::roundToInt (pval ("mtxSrc", i)), in = inOf (juce::roundToInt (pval ("mtxDst", i)));
                if ((src != ModMatrix::srcLfo1 && src != ModMatrix::srcLfo2) || in < 0)
                    continue;
                const auto amt = pval ("mtxAmt", i);
                c.push_back ({ src == ModMatrix::srcLfo1 ? (int) lfo1 : (int) lfo2, in, src == ModMatrix::srcLfo1 ? blue : pink,
                               std::abs (amt) < 1.0e-4f, pct (amt), true });
            }
        if (withLfo2())
            c.push_back ({ lfo2, primary2[t2()], pink, PatchBay::param (s, "lfo2On") < 0.5f });
        c.push_back ({ lfo1, primary1[t1()], blue, PatchBay::param (s, "lfoOn") < 0.5f });
        const auto pwmDepth = PatchBay::param (s, "pwmDepth");
        if (pwmDepth > 0.0f) // el último: en la entrada PWM es el que se coge primero (y el que va encima)
        {
            *lastPwm = pwmDepth;
            c.push_back ({ lfo1, pwm, blue, false, pct (pwmDepth / 0.45f) });
        }
        return c;
    };
    const auto isPrimary = [t1, t2] (int out, int in) { return out == lfo1 ? primary1[t1()] == in : primary2[t2()] == in; };
    const auto validPrimary1 = [] (int in) { for (auto p : primary1) if (p == in) return true; return false; };
    const auto validPrimary2 = [] (int in) { for (auto p : primary2) if (p == in) return true; return false; };
    auto note = std::make_shared<juce::String>();
    m.note = note;
    m.connect = [] (int, int) { return false; }; // sustituido por connectFrom
    m.connectFrom = [&s, lastPwm, lastAmount, note, findSlot, pval, setSlot, defaultAmount, srcOfOut, isPrimary,
                     validPrimary1, validPrimary2, withLfo2] (int out, int in, int fromIn)
    {
        *note = {};
        const auto dstIt = dstOf.find (in);
        if (dstIt == dstOf.end()) return false;
        // Mover el cable principal (en una entrada se coge el último dibujado: el principal va encima de los secundarios)
        if (fromIn >= 0 && isPrimary (out, fromIn))
        {
            if (out == lfo1 && validPrimary1 (in)) { PatchBay::setParam (s, "lfoTarget", (float) (std::find (std::begin (primary1), std::end (primary1), in) - std::begin (primary1))); return true; }
            if (out == lfo2 && validPrimary2 (in)) { PatchBay::setParam (s, "lfo2Target", (float) (std::find (std::begin (primary2), std::end (primary2), in) - std::begin (primary2))); return true; }
            *note = "Main cable: only " + juce::String (out == lfo1 ? "PITCH, AMP or CUTOFF" : "PITCH, AMP, CUTOFF, PWM, PITCH 2 or WT 1"); // corto: cabe en el título
            return false;
        }
        if (out == lfo1 && in == pwm && findSlot (ModMatrix::srcLfo1, ModMatrix::dstPulseWidth) < 0) // PWM de Osc 1 (pwmDepth)
        {
            PatchBay::setParam (s, "pwmDepth", fromIn >= 0 && *lastAmount != 0.0f ? juce::jlimit (0.0f, 0.45f, std::abs (*lastAmount) * 0.45f) : *lastPwm);
            return true;
        }
        if (fromIn < 0 && isPrimary (out, in))
            return true; // ya va ahí
        if (! withLfo2()) return false; // Theremin: sin matriz
        const auto src = srcOfOut (out), dst = dstIt->second;
        if (findSlot (src, dst) >= 0)
            return true; // ya hay un cable igual
        for (int i = 0; i < ModMatrix::numSlots; ++i) // primera ranura libre: sin fuente o sin destino
            if (juce::roundToInt (pval ("mtxSrc", i)) == ModMatrix::srcNone || juce::roundToInt (pval ("mtxDst", i)) == ModMatrix::dstNone)
            {
                setSlot (i, src, dst, fromIn >= 0 && *lastAmount != 0.0f ? *lastAmount : defaultAmount (dst));
                return true;
            }
        *note = "Matrix full (8 slots): free one in Matrix...";
        return false;
    };
    m.removable = [&s, findSlot, srcOfOut, isPrimary] (int out, int in)
    {
        if (out == lfo1 && in == pwm && PatchBay::param (s, "pwmDepth") > 0.0f) return true;
        if (isPrimary (out, in)) return false; // el principal cambia de sitio, no se quita (su secundario: menú del clic derecho)
        const auto it = dstOf.find (in);
        return it != dstOf.end() && findSlot (srcOfOut (out), it->second) >= 0; // los secundarios; los principales cambian de sitio
    };
    m.unplug = [&s, lastAmount, findSlot, pval, setSlot, srcOfOut] (int out, int in)
    {
        const auto it = dstOf.find (in);
        const auto slot = it != dstOf.end() ? findSlot (srcOfOut (out), it->second) : -1;
        if (slot >= 0)
        {
            *lastAmount = pval ("mtxAmt", slot);
            setSlot (slot, ModMatrix::srcNone, ModMatrix::dstNone, 0.0f);
        }
        else if (out == lfo1 && in == pwm)
        {
            *lastAmount = PatchBay::param (s, "pwmDepth") / 0.45f;
            PatchBay::setParam (s, "pwmDepth", 0.0f);
        }
    };
    // Clic derecho en una entrada: cantidad de cada cable secundario que llega (y quitarlo)
    m.inputMenu = [&s, findSlot, pval, setSlot, pct] (int in, juce::Component& anchor)
    {
        const auto it = dstOf.find (in);
        if (it == dstOf.end()) return;
        juce::PopupMenu menu;
        std::vector<std::pair<int, float>> actions; // (ranura o -1 para PWM, cantidad); quitar = NaN
        const auto addFor = [&] (const juce::String& name, int slot, float current)
        {
            juce::PopupMenu sub;
            for (const auto a : { -1.0f, -0.5f, -0.25f, -0.1f, -0.05f, -0.02f, 0.02f, 0.05f, 0.1f, 0.25f, 0.5f, 1.0f })
            {
                actions.push_back ({ slot, a });
                sub.addItem ((int) actions.size(), pct (a), true, std::abs (current - a) < 1.0e-4f);
            }
            sub.addSeparator();
            actions.push_back ({ slot, std::numeric_limits<float>::quiet_NaN() });
            sub.addItem ((int) actions.size(), "Remove cable");
            menu.addSubMenu (name + ": " + pct (current), sub);
        };
        for (const auto src : { (int) ModMatrix::srcLfo1, (int) ModMatrix::srcLfo2 })
            if (const auto slot = findSlot (src, it->second); slot >= 0)
                addFor (src == ModMatrix::srcLfo1 ? "LFO 1" : "LFO 2", slot, pval ("mtxAmt", slot));
        if (in == pwm && PatchBay::param (s, "pwmDepth") > 0.0f)
            addFor ("LFO 1 (PWM knob)", -1, PatchBay::param (s, "pwmDepth") / 0.45f);
        if (actions.empty())
        {
            menu.addItem (1000, "No thin cables here: drag one from LFO 1 or LFO 2", false, false);
        }
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&anchor).withTargetScreenArea (
                                juce::Rectangle<int> (juce::Desktop::getMousePosition(), juce::Desktop::getMousePosition() + juce::Point<int> (1, 1))),
                            [&s, actions, setSlot] (int r)
        {
            if (r < 1 || r > (int) actions.size()) return;
            const auto [slot, a] = actions[(size_t) r - 1];
            if (slot < 0) // PWM de Osc 1: pwmDepth (0..0,45; negativo no aplica)
                PatchBay::setParam (s, "pwmDepth", std::isnan (a) ? 0.0f : juce::jlimit (0.0f, 0.45f, std::abs (a) * 0.45f));
            else if (std::isnan (a))
                setSlot (slot, ModMatrix::srcNone, ModMatrix::dstNone, 0.0f);
            else
                PatchBay::setParam (s, ("mtxAmt" + juce::String (slot + 1)).toRawUTF8(), a);
        });
    };
    // LED: late a la frecuencia de su LFO (Params::lfoHz, con Sync al tempo), con la fase del reloj de la interfaz; apagado si
    // el LFO no actúa (apagado y sin cables de la matriz; LFO 1 también actúa por el PWM)
    m.activity = [&s, findSlot] (int out)
    {
        auto& params = dynamic_cast<KoniSynthProcessor&> (s.processor).getParams();
        const auto one = out == lfo1;
        auto used = PatchBay::param (s, one ? "lfoOn" : "lfo2On") > 0.5f || (one && PatchBay::param (s, "pwmDepth") > 0.0f);
        for (int i = 0; i < ModMatrix::numSlots && ! used; ++i)
            used = juce::roundToInt (PatchBay::param (s, ("mtxSrc" + juce::String (i + 1)).toRawUTF8())) == (one ? ModMatrix::srcLfo1 : ModMatrix::srcLfo2)
                && juce::roundToInt (PatchBay::param (s, ("mtxDst" + juce::String (i + 1)).toRawUTF8())) != ModMatrix::dstNone;
        if (! used) return 0.0f;
        const auto hz = params.lfoHz ((int) PatchBay::param (s, one ? "lfoSync" : "lfo2Sync"), PatchBay::param (s, one ? "lfoRate" : "lfo2Rate"));
        const auto t = juce::Time::getMillisecondCounterHiRes() / 1000.0;
        return (float) (0.5 + 0.5 * std::sin (juce::MathConstants<double>::twoPi * std::fmod (juce::jmin (hz, 30.0) * t, 1.0)));
    };
    m.visible = [withLfo2] (int j) { return withLfo2() || j == lfo1 || j == pitch || j == amp; }; // Theremin: sin filtro (Theremin.h:165)
    return m;
}

// Cuerpo del diálogo "Mod Patch" (lupa del bloque): el mismo panel de los LFO, con clavijas y rótulos hasta 2,2 veces su
// tamaño base, y encima una línea con cómo se usa o, si se rechaza una conexión, el aviso. Los cables salen de los
// parámetros: los dos paneles muestran siempre lo mismo
class LfoPatchPanel : public juce::Component
{
public:
    LfoPatchPanel (APVTS& s, std::function<bool()> withLfo2) : bay (s, lfoPatch (s, std::move (withLfo2)))
    {
        addAndMakeVisible (bay);
        addChildComponent (notice);
        bay.setMaxScale (2.2f);
        bay.onNotice = [this] (const juce::String& text) { notice.setText (text); resized(); repaint(); };
    }
    void paint (juce::Graphics& g) override
    {
        if (notice.isVisible()) return;
        g.setColour (Skin::white().withAlpha (0.8f));
        g.setFont (juce::FontOptions (14.0f));
        g.drawFittedText ("Drag from LFO 1 or LFO 2 to an input. Drag a plug out to remove its cable. Right-click an input: the amount of its thin cables.",
                          getLocalBounds().removeFromTop (20), juce::Justification::centredLeft, 1, 0.75f);
    }
    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop (20);
        notice.setBounds (top.removeFromLeft (juce::jmin (top.getWidth(), notice.idealWidth())));
        r.removeFromTop (6);
        bay.setBounds (r);
    }

private:
    PatchBay bay;
    NoticeBar notice;
};
