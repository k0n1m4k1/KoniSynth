// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Rueda del ratón sobre los mandos: solo cambia un valor cuando el ratón lleva 300 ms quieto encima de ese mando (mando
// "armado"); antes, la rueda pasa al panel (Component::mouseWheelMove la sube hasta el Viewport) y desplaza la vista. Así,
// desplazar el panel con la rueda no cambia parámetros al pasar por encima de un mando.
// - Mandos: todo juce::Slider y los componentes con la propiedad "wheelGate" (displays con rueda: BPM, encoder del FM-1,
//   Q del ecualizador, pasos del secuenciador), que consultan armed() en su mouseWheelMove.
// - Sondeo a 30 Hz del componente bajo el ratón (no depende de que llegue un mouseEnter tras desplazar el panel bajo un
//   ratón quieto); un oyente global de la rueda reinicia la espera mientras la rueda desplaza el panel.
// - El mando armado lleva la propiedad "wheelArmed" (KoniLookAndFeel intensifica su halo de hover) y, si es un Slider,
//   setScrollWheelEnabled (true). El LookAndFeel, al dibujar cada Slider, deja la rueda apagada si no está armado: un
//   Slider que aún no ha pasado por aquí tampoco la acepta.
// Un único vigilante para todas las ventanas del plugin (editor, bloques desacoplados, diálogos) y todas sus instancias
// en el proceso: retain() / release() por editor. Hilo de mensajes.
struct WheelGate : private juce::MouseListener, private juce::Timer
{
    static constexpr double armMs = 300.0;

    static void retain()
    {
        auto& g = slot();
        if (g == nullptr)
        {
            g.reset (new WheelGate());
            juce::Desktop::getInstance().addGlobalMouseListener (g.get());
            g->startTimerHz (30);
        }
        ++g->users;
    }
    static void release()
    {
        auto& g = slot();
        if (g == nullptr || --g->users > 0)
            return;
        juce::Desktop::getInstance().removeGlobalMouseListener (g.get());
        g->stopTimer();
        g->setTarget (nullptr);
        g.reset();
    }

    // ¿La rueda puede cambiar ya el valor de este mando?
    static bool armed (const juce::Component& c) { return c.getProperties().getWithDefault (armedProp, false); }

    // Para los mandos propios (no Slider) que responden a la rueda: entran en la espera
    static void enable (juce::Component& c) { c.getProperties().set (gateProp, true); }

    static inline const juce::Identifier gateProp { "wheelGate" }, armedProp { "wheelArmed" };

private:
    WheelGate() = default;
    static std::unique_ptr<WheelGate>& slot() { static std::unique_ptr<WheelGate> g; return g; }

    // El mando que contiene a c (el propio c, o el Slider del que c es la caja de texto)
    static juce::Component* controlFor (juce::Component* c)
    {
        for (; c != nullptr; c = c->getParentComponent())
            if (dynamic_cast<juce::Slider*> (c) != nullptr || c->getProperties().contains (gateProp))
                return c;
        return nullptr;
    }

    static void setArmed (juce::Component& c, bool on)
    {
        if (armed (c) == on)
            return;
        c.getProperties().set (armedProp, on);
        if (auto* s = dynamic_cast<juce::Slider*> (&c))
            s->setScrollWheelEnabled (on);
        c.repaint();
    }

    void setTarget (juce::Component* c)
    {
        if (target.getComponent() == c)
            return;
        if (auto* old = target.getComponent())
        {
            setArmed (*old, false);
            old->repaint(); // quita el halo de hover
        }
        target = c;
        lastActivity = juce::Time::getMillisecondCounterHiRes();
        if (c != nullptr)
            c->repaint(); // halo de hover
    }

    void timerCallback() override
    {
        const auto source = juce::Desktop::getInstance().getMainMouseSource();
        setTarget (controlFor (source.getComponentUnderMouse()));
        const auto pos = source.getScreenPosition();
        const auto now = juce::Time::getMillisecondCounterHiRes();
        auto* c = target.getComponent();
        if (c == nullptr || armed (*c))
        {
            lastPos = pos;
            return;
        }
        if (pos.getDistanceFrom (lastPos) > 1.0f) // movido: la espera vuelve a empezar
            lastActivity = now;
        lastPos = pos;
        if (now - lastActivity >= armMs)
            setArmed (*c, true);
    }

    // La rueda sin armar desplaza el panel: mientras se usa, la espera vuelve a empezar
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override
    {
        if (auto* c = target.getComponent(); c != nullptr && ! armed (*c))
            lastActivity = juce::Time::getMillisecondCounterHiRes();
    }

    juce::Component::SafePointer<juce::Component> target;
    juce::Point<float> lastPos;
    double lastActivity = 0.0;
    int users = 0;
};

// Viewport del panel con desplazamiento suave, vertical u horizontal (rack: horizontal = true).
// - Rueda: cada muesca desplaza lo mismo que juce::Viewport (delta · 14 · 16 px; en Windows, 120/256 · 224 = 105 px por
//   muesca, juce_Windowing_windows.cpp:2799 y juce_Viewport.cpp:562), animado al refresco de la pantalla con una
//   aproximación exponencial (tau = 50 ms: el 95 % en 150 ms). Las muescas seguidas suman al destino. En horizontal, la
//   rueda vertical mueve el eje x (y la horizontal de un trackpad también). Trackpad (isSmooth): sin animación, directo.
// - animateTo: salto a una posición (la tira SIGNAL lleva el rack a un módulo) con una curva ease-in-out cúbica (acelera y
//   frena), de 250 a 600 ms según la distancia (0,25 s + 0,4 ms por px).
// - Arrastre en zonas sin función (enableInertDrag): pulsar con el botón izquierdo donde el predicado diga que no hay mando
//   (fondo, marco, título) y arrastrar más de 4 px desplaza la vista 1:1 con el ratón; lo demás (mandos, displays, cables)
//   recibe su arrastre como siempre. Por eso no se usa ScrollOnDragMode de JUCE, que actúa también sobre los mandos. Al
//   soltar, inercia: sigue con la velocidad del arrastre (media exponencial de los últimos movimientos; 0 si el ratón llevaba
//   80 ms quieto) y frena con decaimiento exponencial (tau = 325 ms: recorre v · 0,325 s más), hasta < 20 px/s o el tope
// - wheelScroll = false: la rueda no desplaza la vista (el rack: solo arrastre y barra); los mandos armados siguen con ella
// Con modificadores o sin barra en su eje, la rueda va como en JUCE. Si otro mueve la vista (la barra), se detiene
struct SmoothViewport : juce::Viewport
{
    SmoothViewport() : vblank (this, [this] (double t) { tick (t); }) {}
    ~SmoothViewport() override { if (panSource != nullptr) panSource->removeMouseListener (&pan); }

    bool horizontal = false;
    bool wheelScroll = true;

    // Escucha los clics de todo el componente visto (y sus hijos); inert(c, p): c no hace nada con un arrastre en p (coordenadas
    // de c)
    void enableInertDrag (juce::Component& viewed, std::function<bool (juce::Component*, juce::Point<int>)> inert)
    {
        pan.owner = this;
        pan.inert = std::move (inert);
        panSource = &viewed;
        viewed.addMouseListener (&pan, true);
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (! wheelScroll) // la rueda no mueve esta vista (ni la de un contenedor: el evento se queda aquí)
        {
            juce::ignoreUnused (e, w);
            return;
        }
        const auto delta = horizontal ? (w.deltaY != 0.0f ? w.deltaY : w.deltaX) : w.deltaY;
        const auto canScroll = horizontal ? getHorizontalScrollBar().isVisible() : getVerticalScrollBar().isVisible();
        if (e.eventComponent != this || delta == 0.0f || e.mods.isAnyModifierKeyDown() || ! canScroll || getViewedComponent() == nullptr)
        {
            mode = idle;
            return juce::Viewport::mouseWheelMove (e, w);
        }
        const auto d = (double) delta * 14.0 * 16.0;
        if (w.isSmooth)
        {
            mode = idle;
            setPos (juce::roundToInt (clampPos ((double) pos() - d)));
            return;
        }
        if (mode != wheel)
            y = target = (double) pos();
        target = clampPos (target - d);
        lastTime = 0.0;
        mode = wheel;
    }

    void animateTo (int p)
    {
        from = y = (double) pos();
        target = clampPos ((double) p);
        if (std::abs (target - from) < 1.0)
            return;
        duration = juce::jlimit (0.25, 0.6, 0.25 + std::abs (target - from) * 0.0004);
        startTime = -1.0;
        lastTime = 0.0;
        mode = tween;
    }

private:
    enum Mode { idle, wheel, tween, glide };

    struct Pan : juce::MouseListener
    {
        SmoothViewport* owner = nullptr;
        std::function<bool (juce::Component*, juce::Point<int>)> inert;
        bool armed = false, panning = false;
        float startX = 0.0f, startY = 0.0f;
        int startPos = 0;
        double velocity = 0.0, lastMove = 0.0, lastD = 0.0; // px/s de la vista, ms del último movimiento, desplazamiento

        // Posición en el viewport (que no se mueve con la vista): en px lógicos, con la escala del editor ya aplicada
        juce::Point<float> at (const juce::MouseEvent& e) const { return e.getEventRelativeTo (owner).position; }

        void mouseDown (const juce::MouseEvent& e) override
        {
            armed = panning = false;
            if (! e.mods.isLeftButtonDown() || e.mods.isAnyModifierKeyDown() || inert == nullptr
                || ! inert (e.originalComponent, e.getEventRelativeTo (e.originalComponent).getPosition()))
                return;
            armed = true;
            owner->mode = idle; // pulsar detiene la inercia
            startX = at (e).x;
            startY = at (e).y;
            startPos = owner->pos();
            velocity = lastD = 0.0;
            lastMove = juce::Time::getMillisecondCounterHiRes();
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (! armed)
                return;
            const auto d = owner->horizontal ? at (e).x - startX : at (e).y - startY;
            if (! panning && std::abs (d) < 4.0f)
                return;
            if (! panning)
            {
                panning = true;
                owner->mode = idle;
                e.originalComponent->setMouseCursor (juce::MouseCursor::DraggingHandCursor);
            }
            owner->setPos (juce::roundToInt (owner->clampPos ((double) startPos - (double) d)));
            const auto now = juce::Time::getMillisecondCounterHiRes();
            const auto dt = (now - lastMove) * 0.001;
            if (dt > 0.0005)
            {
                const auto v = -((double) d - lastD) / dt; // la vista va en sentido contrario al ratón
                velocity = velocity * 0.3 + v * 0.7;
                lastMove = now;
                lastD = (double) d;
            }
        }
        void mouseUp (const juce::MouseEvent& e) override
        {
            if (panning)
            {
                e.originalComponent->setMouseCursor (juce::MouseCursor::NormalCursor);
                const auto still = juce::Time::getMillisecondCounterHiRes() - lastMove > 80.0;
                if (! still && std::abs (velocity) > 20.0)
                {
                    owner->y = (double) owner->pos();
                    owner->velocity = velocity;
                    owner->lastTime = 0.0;
                    owner->mode = glide;
                }
            }
            armed = panning = false;
        }
    };
    Pan pan;
    juce::Component* panSource = nullptr;

    int pos() const { return horizontal ? getViewPositionX() : getViewPositionY(); }
    void setPos (int p) { if (horizontal) setViewPosition (p, getViewPositionY()); else setViewPosition (getViewPositionX(), p); }
    double clampPos (double p) const
    {
        const auto* vc = getViewedComponent();
        const auto maxP = vc == nullptr ? 0 : horizontal ? vc->getWidth() - getViewWidth() : vc->getHeight() - getViewHeight();
        return juce::jlimit (0.0, (double) juce::jmax (0, maxP), p);
    }

    void tick (double now)
    {
        if (mode == idle)
            return;
        if (pos() != shown && lastTime > 0.0) // otro ha movido la vista
        {
            mode = idle;
            return;
        }
        if (mode == glide) // inercia tras soltar un arrastre
        {
            const auto dt = lastTime > 0.0 ? juce::jlimit (0.0, 0.1, now - lastTime) : 1.0 / 60.0;
            y += velocity * dt;
            velocity *= std::exp (-dt / 0.325);
            const auto clamped = clampPos (y);
            if (clamped != y || std::abs (velocity) < 20.0) { y = clamped; mode = idle; }
        }
        else if (mode == wheel)
        {
            const auto dt = lastTime > 0.0 ? juce::jlimit (0.0, 0.1, now - lastTime) : 1.0 / 60.0;
            y += (target - y) * (1.0 - std::exp (-dt / 0.05));
            if (std::abs (target - y) < 0.5) { y = target; mode = idle; }
        }
        else
        {
            if (startTime < 0.0) startTime = now;
            const auto u = juce::jlimit (0.0, 1.0, (now - startTime) / duration);
            const auto ease = u < 0.5 ? 4.0 * u * u * u : 1.0 - std::pow (-2.0 * u + 2.0, 3.0) * 0.5; // ease-in-out cúbica
            y = from + (target - from) * ease;
            if (u >= 1.0) { y = target; mode = idle; }
        }
        lastTime = now;
        setPos (juce::roundToInt (y));
        shown = pos(); // tras el recorte de JUCE
    }

    double y = 0.0, target = 0.0, from = 0.0, lastTime = 0.0, startTime = -1.0, duration = 0.4, velocity = 0.0;
    int shown = 0;
    Mode mode = idle;
    juce::VBlankAttachment vblank; // al final: se destruye primero
};
