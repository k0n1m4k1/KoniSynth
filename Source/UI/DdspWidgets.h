// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspUi.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Mandos del panel del DDSP: los genéricos del tema (Knob, ParamToggle, ComboBox y TextButton de KoniLookAndFeel) en las
// coordenadas de la maqueta, para que el panel siga al skin como el resto de la aplicación
namespace DdspUi
{
// Resalta en las vistas el parámetro del mando bajo el ratón, también sobre sus hijos. Durante un arrastre no hay mouseExit: el
// resalte dura lo que el gesto
struct HoverHighlight : juce::MouseListener
{
    HoverHighlight (PanelState& panelState, const std::string& parameterId, juce::Component& component) : state (panelState), id (parameterId), target (component)
    {
        target.addMouseListener (this, true);
    }
    ~HoverHighlight() override { target.removeMouseListener (this); }

    void mouseEnter (const juce::MouseEvent&) override { state.setHot (id); }
    void mouseExit (const juce::MouseEvent&) override
    {
        if (state.isHot (id))
            state.setHot ({});
    }

private:
    PanelState& state;
    const std::string id;
    juce::Component& target;
};

//==============================================================================
struct Control : juce::Component // ligado a un parámetro; al 35 % si no actúa en el estado actual
{
    Control (std::shared_ptr<PanelState> panelState, const char* parameterId) : state (std::move (panelState)), id (parameterId) {}

    float scale = 1.0f;

    virtual void refresh() // 30 Hz, solo con el tablero a la vista
    {
        const auto isInert = state->isInert (id);
        if (std::exchange (shownInert, isInert) != isInert)
            setAlpha (isInert ? 0.35f : 1.0f);
    }

protected:
    std::shared_ptr<PanelState> state;
    const std::string id;

private:
    bool shownInert = false;
    HoverHighlight highlight { *state, id, *this }; // el último: se da de baja antes de que muera el resto
};

//==============================================================================
// Perilla del tema. De 2 opciones, la tecla o palanca de Knob; de 3 a 16, conmutador por pasos
struct Dial : Control
{
    enum class Kind { normal, fine, experimental }; // fine: ajuste fino, rótulo ámbar; experimental: marca EXP

    static constexpr float width = 76.0f, above = 40.0f, below = 44.0f; // celda en px de la maqueta; el centro del dial, en (width / 2, above)

    Dial (std::shared_ptr<PanelState> panelState, const char* parameterId, const juce::String& text, Kind dialKind)
        : Control (std::move (panelState), parameterId), knob (state->koni.apvts, parameterId, text), kind (dialKind), isNamedByModel (PanelState::isNamedByModel (id))
    {
        setInterceptsMouseClicks (false, true); // fuera de la perilla, el clic es del tablero (arrastra el rack)
        if (isNamedByModel)
        {
            knob.slider.textFromValueFunction = [panel = state.get(), name = id] (double value) { return panel->optionText (name, juce::roundToInt (value)); };
            knob.slider.updateText();
        }
        if (id == "ddspSlur") // Knob::asLever deja "RE"
        {
            knob.key.upText = "RE-ATK";
            knob.key.downText = "KEEP";
        }
        addAndMakeVisible (knob);
    }

    void resized() override { knob.setBounds (getLocalBounds()); }

    void paint (juce::Graphics& g) override
    {
        if (kind != Kind::experimental)
            return;
        g.setColour (ink (amber));
        g.setFont (Pen::font (Face::small));
        g.drawText ("EXP", juce::Rectangle<int> (getWidth() - 30, 19, 29, 11), juce::Justification::centredRight, false);
    }

    void refresh() override
    {
        Control::refresh();
        if (isNamedByModel)
            refreshName();
        if (kind == Kind::fine)
            refreshLabelColour();
    }

private:
    void refreshName()
    {
        const auto text = state->valueText (id);
        if (std::exchange (shownText, text) != text)
            knob.slider.updateText();
    }

    void refreshLabelColour() // Knob lo quita al cambiar de padre o de skin (updateSurfaceInk): se repone aquí
    {
        const auto colour = ink (amber);
        const auto colourId = juce::Label::textColourId;
        if (! knob.label.isColourSpecified (colourId) || knob.label.findColour (colourId) != colour)
            knob.label.setColour (colourId, colour);
    }

    Knob knob;
    const Kind kind;
    const bool isNamedByModel; // el registro y las técnicas toman su nombre del modelo cargado
    juce::String shownText;
};

//==============================================================================
// Fila de teclas de opción con el aspecto de SegmentedChoice (oscuras en todos los skins; la elegida, hundida y con su LED rojo).
// Propia porque el número, el texto y el icono de las opciones pueden depender del modelo cargado, y SegmentedChoice los fija al
// construirse
struct KeyRow : Control, juce::SettableTooltipClient
{
    struct Option
    {
        juce::String text, icon;
        float value;
    };
    using Options = std::function<std::vector<Option>()>;

    KeyRow (std::shared_ptr<PanelState> panelState, const char* parameterId, Options optionSource)
        : Control (std::move (panelState), parameterId), options (std::move (optionSource)), menu (state->koni.apvts, parameterId, *this)
    {
        setTooltip (paramTooltip (state->koni.apvts, parameterId));
        WheelGate::enable (*this);
    }

    void refresh() override
    {
        Control::refresh();
        const Shown latest { state->value (id), state->familiesStamp, state->familyIndex() };
        if (std::exchange (shown, latest) != latest)
            repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenColours;
        g.addTransform (juce::AffineTransform::scale (scale));
        g.setColour (juce::Colours::black.withAlpha (0.55f)); // ranura del panel donde van las teclas
        g.fillRoundedRectangle (0.0f, 0.0f, (float) getWidth() / scale, height(), 4.0f);

        Pen pen { g };
        const auto list = options();
        for (int index = 0; index < (int) list.size(); ++index)
            paintKey (pen, list, index);
    }

    void mouseMove (const juce::MouseEvent& e) override { setHovered (optionAt (e.position / scale)); }
    void mouseExit (const juce::MouseEvent&) override { setHovered (none); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
            return;
        if (const auto clicked = optionAt (e.position / scale); clicked != none)
            state->choose (id, options()[(size_t) clicked].value);
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
    {
        if (! WheelGate::armed (*this) || wheel.deltaY == 0.0f)
        {
            juce::Component::mouseWheelMove (e, wheel);
            return;
        }
        auto& parameter = state->parameter (id);
        const auto steps = parameter.getNumSteps();
        const auto step = steps > 1 && steps <= 128 ? 1.0f / (float) (steps - 1) : 0.01f;
        VlLook::setGesture (parameter, parameter.getValue() + (wheel.deltaY > 0.0f ? step : -step));
    }

private:
    static constexpr int none = -1;

    struct Shown
    {
        float value = -1.0f;
        int familiesStamp = -1, family = -1;
        bool operator== (const Shown&) const = default;
    };

    float height() const { return (float) getHeight() / scale; }

    juce::Rectangle<float> keyArea (int index, int count) const
    {
        const auto keyWidth = (float) getWidth() / scale / (float) std::max (1, count);
        return { (float) index * keyWidth, 0.0f, keyWidth, height() };
    }

    int optionAt (Point point) const
    {
        const auto count = (int) options().size();
        for (int index = 0; index < count; ++index)
            if (keyArea (index, count).contains (point))
                return index;
        return none;
    }

    void setHovered (int index)
    {
        if (std::exchange (hovered, index) != index)
            repaint();
    }

    bool isChosen (const std::vector<Option>& list, int index) const // un valor por encima de la última (otra familia) cae en ella
    {
        const auto current = state->value (id);
        const auto value = list[(size_t) index].value;
        const auto isLast = index == (int) list.size() - 1;
        return std::abs (current - value) < 0.02f || (isLast && current > value + 0.5f);
    }

    float inkAlpha (bool isOn, int index) const
    {
        if (isOn)
            return 0.95f;
        return index == hovered ? 0.82f : 0.62f;
    }

    void paintKey (Pen& pen, const std::vector<Option>& list, int index) const
    {
        constexpr float tallKey = 32.0f; // desde aquí, el icono va sobre el texto
        const auto& option = list[(size_t) index];
        const auto isOn = isChosen (list, index);
        const auto key = keyArea (index, (int) list.size()).reduced (1.5f).translated (0.0f, isOn ? 1.0f : 0.0f);
        const auto colour = white.withAlpha (inkAlpha (isOn, index));
        pen.key (key, isOn, index == hovered);

        if (height() >= tallKey)
        {
            pen.keyLed (key.getTopLeft() + Point (7.0f, 7.0f), isOn);
            pen.icon (option.icon, key.getCentreX() - 12.0f, key.getY() + 3.0f, colour);
            pen.text (key.getCentreX(), key.getBottom() - 4.5f, option.text, Face::button, colour, Anchor::centre);
        }
        else
        {
            const auto baseline = key.getCentreY() + 4.0f;
            pen.keyLed ({ key.getX() + 8.0f, key.getCentreY() }, isOn);
            if (option.icon.isEmpty())
            {
                pen.text (key.getCentreX() + 6.0f, baseline, option.text, Face::button, colour, Anchor::centre);
                return;
            }
            pen.icon (option.icon, key.getX() + 16.0f, key.getCentreY() - 7.0f, colour);
            pen.text (key.getX() + 44.0f, baseline, option.text, Face::button, colour);
        }
    }

    Options options;
    ParamMenu menu;
    Shown shown;
    int hovered = none;
};

//==============================================================================
struct Choice : Control // desplegable del tema (pantalla de fósforo de KoniLookAndFeel)
{
    Choice (std::shared_ptr<PanelState> panelState, const char* parameterId) : Control (std::move (panelState), parameterId)
    {
        setInterceptsMouseClicks (false, true);
        itemText = [this] (int index) { return optionName (index); };
        box.onChange = [this] { state->choose (id, (float) (box.getSelectedId() - 1)); };
        menu = std::make_unique<ParamMenu> (state->koni.apvts, parameterId, box);
        box.setTooltip (paramTooltip (state->koni.apvts, parameterId));
        addAndMakeVisible (box);
    }

    std::function<juce::String (int)> itemText; // el nombre del parámetro, salvo que dependa del modelo cargado. Vacío: no se ofrece

    void resized() override { box.setBounds (getLocalBounds()); }

    void refresh() override
    {
        Control::refresh();
        const std::pair latest { state->familiesStamp, state->familyIndex() };
        if (std::exchange (shownNames, latest) != latest)
            listItems();
        showValue();
    }

private:
    int numOptions() const { return std::max (2, state->parameter (id).getNumSteps()); }

    juce::String optionName (int index) const { return state->parameter (id).getText ((float) index / (float) (numOptions() - 1), 64); }

    void listItems()
    {
        juce::StringArray names;
        for (int index = 0; index < numOptions(); ++index)
            if (const auto text = itemText (index); text.isNotEmpty())
                names.add (text);
        if (std::exchange (shownItems, names) == names)
            return;
        box.clear (juce::dontSendNotification);
        box.addItemList (names, 1);
        showValue();
        box.resized(); // la letra de fósforo se recalcula con los nombres nuevos
    }

    void showValue() // un valor por encima de la última (otra familia) cae en ella
    {
        const auto wanted = std::min (state->choice (id) + 1, box.getNumItems());
        if (box.getSelectedId() != wanted)
            box.setSelectedId (wanted, juce::dontSendNotification);
    }

    juce::ComboBox box;
    std::unique_ptr<ParamMenu> menu;
    std::pair<int, int> shownNames { -1, -1 }; // relectura de los modelos y familia
    juce::StringArray shownItems;
};

//==============================================================================
struct LevelBar : Control // barra del tema para un nivel en dB, con el valor dentro; se arrastra en vertical, como las perillas; doble clic, al defecto
{
    LevelBar (std::shared_ptr<PanelState> panelState, const char* parameterId) : Control (std::move (panelState), parameterId)
    {
        auto& parameters = state->koni.apvts;
        setInterceptsMouseClicks (false, true);
        slider.setSliderStyle (juce::Slider::LinearBarVertical);
        slider.setSliderSnapsToMousePosition (false); // arrastre relativo: la barra es baja para apuntar a un valor
        attachment = std::make_unique<APVTS::SliderAttachment> (parameters, parameterId, slider);
        menu = std::make_unique<ParamMenu> (parameters, parameterId, slider);
        slider.setDoubleClickReturnValue (true, parameters.getParameterRange (parameterId).convertFrom0to1 (state->parameter (id).getDefaultValue()));
        slider.setTooltip (paramTooltip (parameters, parameterId));
        addAndMakeVisible (slider);
    }

    void resized() override { slider.setBounds (getLocalBounds()); }

private:
    juce::Slider slider;
    std::unique_ptr<APVTS::SliderAttachment> attachment; // tras slider: muere antes
    std::unique_ptr<ParamMenu> menu;
};

struct Toggle : Control // interruptor del tema con LED rojo (función encendida)
{
    Toggle (std::shared_ptr<PanelState> panelState, const char* parameterId, const juce::String& text)
        : Control (std::move (panelState), parameterId), toggle (state->koni.apvts, parameterId, text)
    {
        setInterceptsMouseClicks (false, true);
        addAndMakeVisible (toggle);
    }

    void resized() override { toggle.setBounds (getLocalBounds()); }

private:
    ParamToggle toggle;
};

//==============================================================================
struct ActionButton : juce::TextButton // no es un parámetro
{
    ActionButton (const juce::String& text, const juce::String& tooltip, std::function<void()> action) : juce::TextButton (text)
    {
        setTooltip (tooltip);
        onClick = std::move (action);
    }

    std::function<int()> badgeCount;   // ajustes finos fuera de su defecto: insignia ámbar
    std::function<bool()> isLit;       // p. ej., su ventana está abierta
    std::function<bool()> asksToPress; // parpadea el borde con el reloj de Knob::blinkOn

    void refresh() // 30 Hz: solo repinta si cambia algo
    {
        setToggleState (isLit && isLit(), juce::dontSendNotification);
        const auto blinks = asksToPress && asksToPress();
        const Shown latest { badgeCount ? badgeCount() : 0, blinks, blinks && Knob::blinkOn() };
        if (std::exchange (shown, latest) != latest)
            repaint();
    }

    void paintButton (juce::Graphics& g, bool isHighlighted, bool isDown) override
    {
        juce::TextButton::paintButton (g, isHighlighted, isDown);
        if (shown.blinks)
            paintBlink (g);
        if (shown.badge > 0)
            paintBadge (g);
    }

private:
    struct Shown
    {
        int badge = 0;
        bool blinks = false, isBright = false;
        bool operator== (const Shown&) const = default;
    };

    void paintBlink (juce::Graphics& g) const
    {
        const auto area = getLocalBounds().toFloat();
        if (shown.isBright)
        {
            g.setColour (Skin::accent().withAlpha (0.25f));
            g.fillRect (area.reduced (1.0f));
        }
        g.setColour (Skin::accent().withAlpha (shown.isBright ? 1.0f : 0.3f));
        g.drawRect (area.reduced (0.5f), shown.isBright ? 2.0f : 1.0f);
    }

    void paintBadge (juce::Graphics& g) const
    {
        const auto area = getLocalBounds().toFloat();
        const auto badge = juce::Rectangle<float> (13.0f, 13.0f).withCentre ({ area.getRight() - 9.0f, area.getCentreY() });
        g.setColour (Colour (0xff3a2a12));
        g.fillEllipse (badge);
        g.setColour (amber);
        g.drawEllipse (badge, 1.0f);
        g.setFont (Pen::font (Face::small));
        g.drawText (juce::String (shown.badge), badge, juce::Justification::centred, false);
    }

    Shown shown;
};

//==============================================================================
// Conmutador de dos posiciones que no es un parámetro (Math, variante de los pesos), con el dibujo de SlideSwitch
struct TwoWaySwitch : juce::Component, juce::SettableTooltipClient
{
    static constexpr int unlocked = -1;

    TwoWaySwitch (const juce::String& left, const juce::String& right, const juce::String& tooltip) : texts { { left, right } } { setTooltip (tooltip); }

    std::function<int()> getPosition; // 0 o 1
    std::function<void (int)> setPosition;
    std::function<int()> getLock; // unlocked o la única posición que existe: la marca, apaga la otra y dibuja el candado

    void refresh()
    {
        const auto latestPosition = getPosition ? juce::jlimit (0, 1, getPosition()) : 0;
        const auto latestLock = getLock ? getLock() : unlocked;
        if (latestPosition == position && latestLock == lock)
            return;
        position = latestPosition;
        lock = latestLock;
        setAlpha (lock == unlocked ? 1.0f : 0.6f);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        SlideSwitch::drawSlide (g, getLocalBounds().toFloat(), texts, lock == unlocked ? position : lock, lock, isMouseOver());
    }

    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu() || lock != unlocked || ! setPosition || ! getLocalBounds().contains (e.getPosition()))
            return;
        setPosition (1 - position);
        refresh();
    }

private:
    std::array<juce::String, 2> texts;
    int position = 0, lock = unlocked;
};
} // namespace DdspUi
