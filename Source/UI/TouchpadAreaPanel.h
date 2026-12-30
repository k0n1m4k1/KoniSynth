// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (tras UI/TouchpadDeviceBox.h y
// UI/TouchpadPanel.h). No es una cabecera independiente.
#pragma once

//==============================================================================
// El pad de la pantalla con el marco que recorre el panel táctil: se arrastra para moverlo y por los bordes para
// cambiar su tamaño. Enseña los dedos apoyados
class TouchpadAreaView : public juce::Component, private juce::Timer
{
public:
    TouchpadAreaView (const TouchFingers& fingersToShow, juce::Image padPicture)
        : fingers (fingersToShow), picture (std::move (padPicture))
    {
        addAndMakeVisible (frame);
        frame.onMove = [this] { frameMoved(); };
        startTimerHz (refreshHz);
    }

    std::function<void (const TouchpadArea&)> onChange;

    void show (const TouchpadArea& areaToShow)
    {
        area = areaToShow;
        placeFrame();
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope;
        g.drawImage (picture, getLocalBounds().toFloat());
        g.setColour (juce::Colours::black.withAlpha (0.45f)); // fuera del marco, apagado
        juce::Path outside;
        outside.setUsingNonZeroWinding (false);
        outside.addRectangle (getLocalBounds());
        outside.addRectangle (frame.getBounds());
        g.fillPath (outside);
    }

    void paintOverChildren (juce::Graphics& g) override
    {
        paintTouchFingers (g, fingers, getLocalBounds().toFloat());
    }

    void resized() override { placeFrame(); }

private:
    static constexpr int refreshHz = 30;

    // El marco: un componente propio, para que JUCE lleve el arrastre y sus límites
    struct Frame : juce::Component, juce::SettableTooltipClient
    {
        Frame()
        {
            constexpr int smallest = 40, whole = 0xffffff; // px; whole: el marco no puede salirse del pad
            limits.setMinimumSize (smallest, smallest);
            limits.setMinimumOnscreenAmounts (whole, whole, whole, whole);
            addAndMakeVisible (border);
            border.setBorderThickness (juce::BorderSize<int> (borderWidth));
            setMouseCursor (juce::MouseCursor::DraggingHandCursor);
            setTooltip ("The part of the pad that the touchpad covers. Drag to move it; drag its edges to resize it.");
        }

        void paint (juce::Graphics& g) override
        {
            g.setColour (Skin::accent());
            g.drawRect (getLocalBounds(), 2);
        }
        void resized() override
        {
            border.setBounds (getLocalBounds());
            notify();
        }
        void moved() override { notify(); }
        void mouseDown (const juce::MouseEvent& e) override { dragger.startDraggingComponent (this, e); }
        void mouseDrag (const juce::MouseEvent& e) override { dragger.dragComponent (this, e, &limits); }

        void notify()
        {
            if (onMove)
                onMove();
        }

        static constexpr int borderWidth = 7; // px de borde que se agarran
        std::function<void()> onMove;
        juce::ComponentBoundsConstrainer limits;
        juce::ResizableBorderComponent border { this, &limits };
        juce::ComponentDragger dragger;
    };

    void placeFrame()
    {
        const juce::ScopedValueSetter<bool> placing (isPlacing, true);
        frame.limits.setFixedAspectRatio (area.keepsProportions ? settings->proportions() : 0.0);
        const auto width = (float) getWidth(), height = (float) getHeight();
        const juce::Rectangle<float> bounds (area.left * width, (1.0f - area.bottom - area.height) * height,
                                             area.width * width, area.height * height);
        frame.setBounds (bounds.toNearestInt());
        repaint();
    }

    void frameMoved()
    {
        if (isPlacing || getWidth() <= 0 || getHeight() <= 0)
            return;
        const auto bounds = frame.getBounds().toFloat();
        area.left = bounds.getX() / (float) getWidth();
        area.width = bounds.getWidth() / (float) getWidth();
        area.height = bounds.getHeight() / (float) getHeight();
        area.bottom = 1.0f - bounds.getBottom() / (float) getHeight();
        repaint();
        if (onChange)
            onChange (area);
    }

    void timerCallback() override // solo repinta mientras haya dedos, y una vez más al irse el último
    {
        const auto hasFingers = fingers.newest().isDown;
        if (hasFingers || hadFingers)
            repaint();
        hadFingers = hasFingers;
    }

    const TouchFingers& fingers;
    juce::SharedResourcePointer<TouchpadSettings> settings;
    juce::Image picture;
    TouchpadArea area;
    Frame frame;
    bool isPlacing = false, hadFingers = false;
};

//==============================================================================
// Diálogo del panel táctil en los pads X/Y (tecla TOUCHPAD): arriba, a todo el ancho, el pad con la parte que recorre;
// debajo, el aparato y las opciones en tres columnas. En las baterías, en su lugar, TouchpadDrumPanel
class TouchpadAreaPanel : public juce::Component
{
public:
    static constexpr int preferredWidth = 1400, preferredHeight = 420;

    TouchpadAreaPanel (KoniSynthProcessor& processor, juce::Component& pad)
        : state (processor.apvts), area (TouchpadPlayer::savedArea (processor.apvts)),
          padShape ((float) pad.getWidth() / (float) juce::jmax (1, pad.getHeight() - PadStrip::height)),
          view (processor.touchFingers, pictureOf (pad))
    {
        view.onChange = [this] (const TouchpadArea& newArea) { save (newArea); };
        device.onOrientationChange = [this] { keepProportions (area.keepsProportions); };
        proportions.setTooltip ("The frame keeps the shape of the touchpad, so a finger moves the same distance on "
                                "screen in every direction. Default: on.");
        proportions.onClick = [this] { keepProportions (proportions.getToggleState()); };
        wholePad.setTooltip ("The touchpad covers the whole pad, from the lowest to the highest note.");
        wholePad.onClick = [this] { useWholePad(); };
        help.setText ("Each finger plays its own note: left to right is the pitch, up is louder. Mono sounds follow "
                      "the last finger. SNAP also applies to the fingers.", juce::dontSendNotification);
        help.setJustificationType (juce::Justification::topLeft);
        help.setMinimumHorizontalScale (1.0f);
        addAndMakeVisible (view);
        addAndMakeVisible (device);
        addAndMakeVisible (proportions);
        addAndMakeVisible (wholePad);
        addAndMakeVisible (help);
        show();
    }

    void resized() override
    {
        constexpr int gap = 16, rowHeight = 26;
        auto bounds = getLocalBounds();

        // El pad, con su forma: todo el ancho, salvo que no quepa a lo alto
        const auto room = bounds.getHeight() - gap - TouchpadDeviceBox::wideHeight;
        const auto viewHeight = juce::jmin (room, juce::roundToInt ((float) bounds.getWidth() / padShape));
        const auto viewWidth = juce::jmin (bounds.getWidth(), juce::roundToInt ((float) viewHeight * padShape));
        view.setBounds (bounds.removeFromTop (viewHeight).withSizeKeepingCentre (viewWidth, viewHeight));
        bounds.removeFromTop (gap);

        auto options = bounds.removeFromTop (TouchpadDeviceBox::wideHeight);
        auto column = options.removeFromRight ((options.getWidth() - 2 * gap) / 3);
        options.removeFromRight (gap);
        device.setBounds (options);
        proportions.setBounds (column.removeFromTop (rowHeight));
        wholePad.setBounds (column.removeFromTop (rowHeight));
        column.removeFromTop (6);
        help.setBounds (column);
    }

private:
    static juce::Image pictureOf (juce::Component& pad) // sin la franja de las teclas
    {
        return pad.createComponentSnapshot (pad.getLocalBounds().withTrimmedTop (PadStrip::height));
    }

    void keepProportions (bool shouldKeep)
    {
        area.keepsProportions = shouldKeep;
        if (shouldKeep) // el ancho manda; si no cabe a lo alto, manda el alto
        {
            const auto heightPerWidth = padShape / settings->proportions();
            area.height = juce::jmin (1.0f, area.width * heightPerWidth);
            area.width = juce::jmin (1.0f, area.height / heightPerWidth);
            area.bottom = juce::jmin (area.bottom, 1.0f - area.height);
        }
        save (area);
        show();
    }

    void useWholePad()
    {
        area = { 0.0f, 0.0f, 1.0f, 1.0f, false };
        save (area);
        show();
    }

    void show()
    {
        proportions.setToggleState (area.keepsProportions, juce::dontSendNotification);
        view.show (area);
    }

    void save (const TouchpadArea& newArea)
    {
        area = newArea;
        TouchpadPlayer::saveArea (state, area);
    }

    APVTS& state;
    juce::SharedResourcePointer<TouchpadSettings> settings;
    TouchpadArea area;
    const float padShape; // ancho entre alto del pad
    TouchpadAreaView view;
    TouchpadDeviceBox device;
    juce::ToggleButton proportions { "Keep the touchpad proportions" };
    juce::TextButton wholePad { "Use the whole pad" };
    juce::Label help;
};
