// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Base de los paneles que dibujan un aparato entero a escala (Aelita, Alisa): textos, mandos ligados a un parámetro y
// el panel que los coloca. Todo se dibuja en px de diseño: cada pieza sabe dónde está y se escala con place().
// La incluye KoniSynth.cpp tras UI/Vl1Panel.h (VlLook) y UI/Widgets.h (Knob, ParamMenu). No es una cabecera
// independiente.
#pragma once

//==============================================================================
// Dibujo común
namespace DeviceDraw
{
enum class Anchor { start, middle, end };

struct TextStyle
{
    float size = 10.0f; // cuerpo, en px de diseño
    juce::Colour colour = juce::Colours::white;
    bool isBold = false;
    Anchor anchor = Anchor::middle;
    float spacing = 0.0f; // px de más entre letras
};

// Texto con la línea base en at.y. Bahnschrift, como el panel del Polivoks; en otro sistema, la que JUCE sustituya
inline void text (juce::Graphics& g, juce::Point<float> at, const juce::String& content, const TextStyle& style)
{
    const auto weight = style.isBold ? juce::Font::bold : juce::Font::plain;
    const auto options = juce::FontOptions ("Bahnschrift", style.size, weight).withPointHeight (style.size);
    const auto font = juce::Font (options).withExtraKerningFactor (style.spacing / style.size);
    const auto width = juce::GlyphArrangement::getStringWidth (font, content);
    auto left = at.x;
    if (style.anchor == Anchor::middle)
        left -= 0.5f * width;
    if (style.anchor == Anchor::end)
        left -= width;

    juce::GlyphArrangement glyphs;
    glyphs.addLineOfText (font, content, left, at.y);
    g.setColour (style.colour);
    glyphs.draw (g);
}

inline void line (juce::Graphics& g, juce::Point<float> from, juce::Point<float> to, juce::Colour colour, float width)
{
    g.setColour (colour);
    g.drawLine (juce::Line<float> (from, to), width);
}

// Recuadro de lo que no está en el aparato
inline void dashedBox (juce::Graphics& g, juce::Rectangle<float> area, float corner, juce::Colour colour, float width)
{
    juce::Path border;
    border.addRoundedRectangle (area, corner);
    juce::Path dashes;
    const std::array<float, 2> dashLengths { 5.0f, 3.0f };
    juce::PathStrokeType (width).createDashedStroke (dashes, border, dashLengths.data(), (int) dashLengths.size());
    g.setColour (colour);
    g.fillPath (dashes);
}
} // namespace DeviceDraw

//==============================================================================
// Pieza de un panel: posición, atenuación y burbuja con el valor
class DeviceItem : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit DeviceItem (juce::Rectangle<float> area) : designArea (area) {}

    ~DeviceItem() override { hideBubble(); }

    // Cuándo no hace nada con los demás mandos como están: se atenúa al 35 %, pero se puede mover
    std::function<bool()> hasNoEffect;

    // origin: dónde cae el (0, 0) del diseño, en px del panel
    void place (float newScale, juce::Point<float> origin)
    {
        scale = newScale;
        const auto toPanel = juce::AffineTransform::scale (scale).translated (origin);
        setBounds (designArea.transformedBy (toPanel).toNearestInt());
        toLocal = toPanel.translated (-getPosition().toFloat());
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope keepsItsColours;
        g.addTransform (toLocal);
        paintItem (g);
    }

    // El panel la llama 30 veces por segundo: repinta solo si cambia algo de lo que se ve
    virtual void refresh()
    {
        const auto isInert = hasNoEffect != nullptr && hasNoEffect();
        setAlpha (isInert ? 0.35f : 1.0f);
    }

    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

protected:
    // En px de diseño del panel
    virtual void paintItem (juce::Graphics& g) = 0;

    // Lo que se mueve: la burbuja sale encima
    virtual juce::Rectangle<float> handleArea() const { return designArea; }

    // De px de la pieza a px de diseño
    juce::Point<float> toDesign (juce::Point<int> local) const
    {
        return local.toFloat().transformedBy (toLocal.inverted());
    }

    void showBubble (const juce::String& text)
    {
        auto* top = getTopLevelComponent();
        if (top == nullptr)
            return;
        if (bubble.getParentComponent() != top)
            top->addChildComponent (bubble);
        bubble.setInterceptsMouseClicks (false, false);
        bubble.text = text;

        const juce::Font font (juce::FontOptions (15.0f, juce::Font::bold)); // la de Knob::Bubble
        const auto width = juce::roundToInt (juce::GlyphArrangement::getStringWidth (font, bubble.text)) + 24;
        const auto handle = top->getLocalArea (this, handleArea().transformedBy (toLocal).toNearestInt());
        const auto area = juce::Rectangle<int> (width, 28).withCentre ({ handle.getCentreX(), handle.getY() - 22 });
        bubble.setBounds (area.constrainedWithin (top->getLocalBounds()));
        bubble.setVisible (true);
        bubble.toFront (false);
        bubble.repaint();
    }

    void hideBubble()
    {
        bubble.setVisible (false);
        if (auto* parent = bubble.getParentComponent())
            parent->removeChildComponent (&bubble);
    }

    bool isBubbleShown() const { return bubble.isShowing(); }

    const juce::Rectangle<float> designArea;
    float scale = 1.0f;

private:
    juce::AffineTransform toLocal;
    Knob::Bubble bubble;
};

//==============================================================================
// Mando ligado a un parámetro: ayuda, menú (clic derecho: Reset, Set value, MIDI Learn) y punto que avisa de que el
// valor no es el del preset
class DeviceControl : public DeviceItem
{
public:
    DeviceControl (KoniSynthProcessor& processorToUse, const juce::String& id, const juce::String& shownName,
                   juce::Rectangle<float> area)
        : DeviceItem (area),
          processor (processorToUse),
          parameter (*processorToUse.apvts.getParameter (id)),
          menu (processorToUse.apvts, id, *this),
          name (shownName)
    {
        setTooltip (name + ": " + paramTooltip (processor.apvts, id));
    }

    // Lo que da el circuito con ese valor, entre paréntesis en la burbuja: «1.2 Hz». Opcional
    std::function<juce::String()> circuitText;

    void refresh() override
    {
        DeviceItem::refresh();
        const Shown now { parameter.getValue(), WheelGate::armed (*this), differsFromPreset() && Knob::blinkOn() };
        if (now == shown)
            return;
        shown = now;
        repaint();
        if (isBubbleShown())
            showValue();
    }

protected:
    virtual void paintControl (juce::Graphics& g) = 0;

    // En un grupo de botones, solo lleva el punto el que está pulsado
    virtual bool canShowDot() const { return true; }

    // Esquina del punto que avisa de que el valor no es el del preset
    virtual juce::Point<float> dotCorner() const { return designArea.getPosition().translated (1.0f, 1.0f); }

    bool isHighlighted() const { return isMouseOverOrDragging() || WheelGate::armed (*this); }

    void showValue()
    {
        auto text = name + ":  " + parameter.getCurrentValueAsText();
        if (circuitText != nullptr)
            text << " (" << circuitText() << ")";
        showBubble (text);
    }

    KoniSynthProcessor& processor;
    juce::RangedAudioParameter& parameter;
    ParamMenu menu;
    const juce::String name;

private:
    struct Shown
    {
        float value = -1.0f;
        bool isArmed = false;
        bool hasDot = false;

        bool operator== (const Shown&) const = default;
    };

    void paintItem (juce::Graphics& g) final
    {
        paintControl (g);
        if (shown.hasDot)
            paintPresetDot (g);
    }

    bool differsFromPreset() const
    {
        const auto reference = processor.presetManager.presetValue (parameter.getParameterID());
        constexpr float tolerance = 1.0e-4f; // la de PresetManager::isDirty, en la escala de 0 a 1
        return canShowDot() && reference.has_value() && std::abs (parameter.getValue() - *reference) > tolerance;
    }

    void paintPresetDot (juce::Graphics& g) const
    {
        const auto dot = juce::Rectangle<float> (5.0f, 5.0f).withPosition (dotCorner());
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillEllipse (dot.expanded (1.0f));
        g.setColour (Skin::accent());
        g.fillEllipse (dot);
    }

    Shown shown;
};

//==============================================================================
// Mando que se arrastra. Con Mayúsculas va cinco veces más fino; con la rueda, tras 300 ms quieto (WheelGate); con
// doble clic se escribe el valor
class DeviceDragControl : public DeviceControl
{
public:
    DeviceDragControl (KoniSynthProcessor& processorToUse, const juce::String& id, const juce::String& shownName,
                       juce::Rectangle<float> area)
        : DeviceControl (processorToUse, id, shownName, area)
    {
        WheelGate::enable (*this);
    }

    void mouseDown (const juce::MouseEvent& event) override
    {
        if (event.mods.isPopupMenu())
            return; // lo abre ParamMenu
        startValue = parameter.getValue();
        parameter.beginChangeGesture();
        isDragging = true;
        showValue();
    }

    void mouseDrag (const juce::MouseEvent& event) override
    {
        if (! isDragging)
            return;
        const auto fineness = event.mods.isShiftDown() ? 0.2f : 1.0f;
        const auto change = valueChange (event.getOffsetFromDragStart().toFloat() / scale) * fineness;
        parameter.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, startValue + change));
        showValue();
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (! isDragging)
            return;
        parameter.endChangeGesture();
        isDragging = false;
        hideBubble();
    }

    void mouseDoubleClick (const juce::MouseEvent&) override { menu.askValue (parameter, *this); }

    void mouseWheelMove (const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override
    {
        if (! WheelGate::armed (*this) || wheel.deltaY == 0.0f)
        {
            juce::Component::mouseWheelMove (event, wheel); // desplaza el rack
            return;
        }
        const auto oneStep = 1.0f / (float) juce::jmax (1, parameter.getNumSteps() - 1);
        const auto step = juce::jmax (0.01f, oneStep);
        VlLook::setGesture (parameter, parameter.getValue() + (wheel.deltaY > 0.0f ? step : -step));
    }

protected:
    // Cuánto cambia el valor, de 0 a 1, con un arrastre en px de diseño
    virtual float valueChange (juce::Point<float> offset) const { return -offset.y / 120.0f; }

private:
    float startValue = 0.0f;
    bool isDragging = false;
};

//==============================================================================
// Mando de dos posiciones. Con option, el botón de una lista: pulsarlo la elige, como los que se sueltan entre sí
class DeviceSwitch : public DeviceControl
{
public:
    static constexpr int isToggle = -1;

    DeviceSwitch (KoniSynthProcessor& processorToUse, const juce::String& id, const juce::String& shownName,
                  juce::Rectangle<float> area, int optionToChoose = isToggle)
        : DeviceControl (processorToUse, id, shownName, area),
          option (optionToChoose)
    {
    }

    void mouseDown (const juce::MouseEvent& event) override
    {
        if (event.mods.isPopupMenu())
            return; // lo abre ParamMenu
        if (option == isToggle)
            VlLook::setGesture (parameter, isPressed() ? 0.0f : 1.0f);
        else if (! isPressed())
            VlLook::setGesture (parameter, parameter.convertTo0to1 ((float) option));
    }

protected:
    bool isPressed() const
    {
        if (option == isToggle)
            return parameter.getValue() > 0.5f;
        return juce::roundToInt (parameter.convertFrom0to1 (parameter.getValue())) == option;
    }

    bool canShowDot() const override { return option == isToggle || isPressed(); }

private:
    const int option;
};

//==============================================================================
// El panel: crea las piezas, las coloca con una sola escala y las refresca
class DevicePanel : public juce::Component, public RackSurface, private juce::Timer
{
public:
    // surround: color de lo que sobra a los lados si el módulo es más ancho que el aparato
    // newDesignArea: la parte del dibujo que se ve, en px de diseño
    DevicePanel (KoniSynthProcessor& processorToUse, juce::Rectangle<float> newDesignArea, juce::Colour newSurround)
        : processor (processorToUse),
          designArea (newDesignArea),
          surround (newSurround)
    {
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope keepsItsColours;
        g.fillAll (surround);
        g.addTransform (juce::AffineTransform::scale (scale).translated (origin));
        paintDevice (g);
    }

    // Una sola escala, para que los círculos no se deformen
    void resized() override
    {
        scale = juce::jmin ((float) getWidth() / designArea.getWidth(), (float) getHeight() / designArea.getHeight());
        origin = getLocalBounds().toFloat().getCentre() - designArea.getCentre() * scale;
        for (auto& item : items)
            item->place (scale, origin);
    }

protected:
    using Point = juce::Point<float>;

    // En px de diseño
    virtual void paintDevice (juce::Graphics& g) = 0;

    // Cada 1/30 s con el panel a la vista
    virtual void refresh()
    {
        for (auto& item : items)
            item->refresh();
    }

    template <typename Item>
    Item& addItem (std::unique_ptr<Item> item)
    {
        auto& added = *item;
        addAndMakeVisible (added);
        items.push_back (std::move (item));
        return added;
    }

    // Mando ligado al parámetro id
    template <typename Control, typename... Arguments>
    Control& add (const juce::String& id, const juce::String& name, Arguments&&... arguments)
    {
        return addItem (std::make_unique<Control> (processor, id, name, std::forward<Arguments> (arguments)...));
    }

    float valueOf (const juce::String& id) const { return processor.apvts.getRawParameterValue (id)->load(); }
    bool isOn (const juce::String& id) const { return valueOf (id) > 0.5f; }

    // Repinta una zona dada en px de diseño
    void repaintDesign (juce::Rectangle<float> area)
    {
        const auto toPanel = juce::AffineTransform::scale (scale).translated (origin);
        repaint (area.transformedBy (toPanel).getSmallestIntegerContainer());
    }

    KoniSynthProcessor& processor;

private:
    void timerCallback() override
    {
        if (isShowing()) // no, con otro motor, el bloque plegado o la ventana minimizada
            refresh();
    }

    const juce::Rectangle<float> designArea;
    const juce::Colour surround;
    std::vector<std::unique_ptr<DeviceItem>> items;
    float scale = 1.0f;
    Point origin;
};
