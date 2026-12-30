// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Mandos del panel del Bass Station Rack: perilla azul, conmutador deslizante, casilla de utilidad, botón, piloto y
// pantalla. Todo en px de diseño (1600 x 528). La base común está en UI/DevicePanel.h. La incluye UI/BassStationPanel.h.
// No es una cabecera independiente.
#pragma once

//==============================================================================
// Colores y textos de la serigrafía
namespace BassStationLook
{
inline const juce::Colour ink { 0xffe8e8e2 };
inline const juce::Colour title { 0xff5f9ee0 };   // los nombres de las secciones
inline const juce::Colour utility { 0xfff0cf3a }; // los rótulos amarillos del modo UTILITY
inline const juce::Colour band { 0xffc4c4b8 };    // la banda clara con los nombres de las perillas

inline void label (juce::Graphics& g, juce::Point<float> at, const juce::String& text, float size, juce::Colour colour)
{
    DeviceDraw::TextStyle style;
    style.size = size;
    style.colour = colour;
    style.isBold = true;
    DeviceDraw::text (g, at, text, style);
}

inline juce::Rectangle<float> circle (juce::Point<float> centre, float radius)
{
    return juce::Rectangle<float> (2.0f * radius, 2.0f * radius).withCentre (centre);
}

inline void led (juce::Graphics& g, juce::Point<float> centre, juce::Colour colour, bool isLit)
{
    constexpr float radius = 5.0f;
    if (isLit)
    {
        g.setColour (colour.withAlpha (0.25f));
        g.fillEllipse (circle (centre, radius + 4.0f));
    }
    g.setColour (colour);
    g.fillEllipse (circle (centre, radius));
}

inline const juce::Colour redOn { 0xffff3b2f };
inline const juce::Colour redOff { 0xff4a1d1a };
} // namespace BassStationLook

//==============================================================================
// Perilla de tapa azul con once marcas. Recorre 140 grados a cada lado, medido sobre la foto del frontal
class BassStationKnob : public DeviceDragControl
{
public:
    struct Look
    {
        juce::Point<float> centre;
        const char* lowest = "0"; // rótulos de los extremos
        const char* highest = "10";
        bool isMix = false;       // la de MIX lleva además sus dos rótulos de arriba
    };

    BassStationKnob (KoniSynthProcessor& processorToUse, const juce::String& id, const juce::String& shownName,
                     const Look& lookToUse)
        : DeviceDragControl (processorToUse, id, shownName, areaFor (lookToUse.centre)),
          look (lookToUse)
    {
    }

    bool hitTest (int x, int y) override // las marcas de dos perillas vecinas se pisan: no se agarran
    {
        return toDesign ({ x, y }).getDistanceFrom (look.centre) <= radius + 5.0f;
    }

protected:
    void paintControl (juce::Graphics& g) override
    {
        paintMarks (g);
        g.setColour (juce::Colour (0xff0c0c0d));
        g.fillEllipse (handleArea());
        const auto cap = handleArea().reduced (5.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff8cc4ee), cap.getTopLeft(),
                                                 juce::Colour (0xff3f82bd), cap.getBottomRight(), false));
        g.fillEllipse (cap);
        if (isHighlighted())
        {
            g.setColour (juce::Colours::white.withAlpha (0.7f));
            g.drawEllipse (cap, 1.6f);
        }
        const auto angle = angleOf (parameter.getValue());
        DeviceDraw::line (g, at (6.0f, angle), at (radius - 6.0f, angle), juce::Colours::white, 3.6f);
    }

    juce::Rectangle<float> handleArea() const override { return BassStationLook::circle (look.centre, radius); }

    juce::Point<float> dotCorner() const override { return look.centre.translated (-radius - 2.0f, -radius - 2.0f); }

private:
    static constexpr float radius = 25.0f;

    static juce::Rectangle<float> areaFor (juce::Point<float> centre)
    {
        return juce::Rectangle<float> (70.0f, 104.0f).withCentre (centre.translated (0.0f, 8.0f));
    }

    static float angleOf (float value) { return juce::degreesToRadians (-140.0f + 280.0f * value); }

    juce::Point<float> at (float distance, float angle) const
    {
        return look.centre.getPointOnCircumference (distance, angle);
    }

    void paintMarks (juce::Graphics& g) const
    {
        constexpr int numMarks = 11;
        for (int mark = 0; mark < numMarks; ++mark)
        {
            const auto angle = angleOf ((float) mark / (float) (numMarks - 1));
            DeviceDraw::line (g, at (radius + 3.0f, angle), at (radius + 8.0f, angle), BassStationLook::ink, 1.3f);
        }
        constexpr float endsBelow = 41.0f, endsApart = 22.0f;
        const auto lowColour = look.isMix ? BassStationLook::utility : BassStationLook::ink;
        BassStationLook::label (g, look.centre.translated (-endsApart, endsBelow), look.lowest, 9.0f, lowColour);
        BassStationLook::label (g, look.centre.translated (endsApart, endsBelow), look.highest, 9.0f,
                                BassStationLook::ink);
        if (! look.isMix)
            return;
        BassStationLook::label (g, look.centre.translated (-21.0f, -34.0f), "OSC1", 9.0f, BassStationLook::ink);
        BassStationLook::label (g, look.centre.translated (21.0f, -34.0f), "1&2", 9.0f, BassStationLook::ink);
    }

    const Look look;
};

//==============================================================================
// Ranura de los conmutadores deslizantes, con la tapa en una de sus posiciones y los rótulos debajo
struct BassStationSlot
{
    juce::Point<float> centre;
    juce::StringArray labels; // de izquierda a derecha
    float spacing = 20.0f;    // entre rótulos

    static constexpr float height = 20.0f;

    float width() const { return 18.0f * (float) labels.size() + 6.0f; }

    juce::Rectangle<float> area() const // con los rótulos
    {
        const auto wide = juce::jmax (width(), spacing * (float) labels.size() + 8.0f);
        return { centre.x - 0.5f * wide, centre.y - 0.5f * height - 2.0f, wide, height + 22.0f };
    }

    int positionAt (juce::Point<float> point) const
    {
        const auto left = centre.x - 0.5f * spacing * (float) labels.size();
        return juce::jlimit (0, labels.size() - 1, (int) std::floor ((point.x - left) / spacing));
    }

    void paint (juce::Graphics& g, int position, bool isHighlighted) const
    {
        const auto slot = juce::Rectangle<float> (width(), height).withCentre (centre);
        g.setColour (juce::Colour (0xff050506));
        g.fillRoundedRectangle (slot, 2.0f);
        g.setColour (juce::Colour (0xff55565a));
        g.drawRoundedRectangle (slot, 2.0f, 1.0f);
        const auto handle = juce::Rectangle<float> (18.0f, height - 6.0f)
                                .withPosition (slot.getX() + 3.0f + 18.0f * (float) position, slot.getY() + 3.0f);
        g.setColour (juce::Colour (isHighlighted ? 0xff8b8d92 : 0xff6a6c71));
        g.fillRoundedRectangle (handle, 1.5f);
        g.setColour (juce::Colour (0xff2a2b2e));
        for (const auto offset : { -4.0f, 0.0f, 4.0f })
            g.fillRect (juce::Rectangle<float> (1.5f, handle.getHeight() - 4.0f)
                            .withCentre (handle.getCentre().translated (offset, 0.0f)));
        for (int index = 0; index < labels.size(); ++index)
        {
            const auto x = centre.x + spacing * ((float) index - 0.5f * (float) (labels.size() - 1));
            BassStationLook::label (g, { x, centre.y + 25.0f }, labels[index], 8.5f, BassStationLook::ink);
        }
    }
};

// El que mueve un parámetro. options: qué opción del parámetro es cada posición, de izquierda a derecha
class BassStationSwitch : public DeviceControl
{
public:
    BassStationSwitch (KoniSynthProcessor& processorToUse, const juce::String& id, const juce::String& shownName,
                       BassStationSlot slotToUse, std::vector<int> optionsInOrder)
        : DeviceControl (processorToUse, id, shownName, slotToUse.area()),
          slot (std::move (slotToUse)),
          options (std::move (optionsInOrder))
    {
    }

    void mouseDown (const juce::MouseEvent& event) override
    {
        if (event.mods.isPopupMenu())
            return; // lo abre ParamMenu
        const auto option = options[(size_t) slot.positionAt (toDesign (event.getPosition()))];
        VlLook::setGesture (parameter, parameter.convertTo0to1 ((float) option));
    }

protected:
    void paintControl (juce::Graphics& g) override
    {
        const auto chosen = juce::roundToInt (parameter.convertFrom0to1 (parameter.getValue()));
        const auto found = std::find (options.begin(), options.end(), chosen);
        const auto position = found == options.end() ? 0 : (int) std::distance (options.begin(), found);
        slot.paint (g, position, isHighlighted());
    }

private:
    const BassStationSlot slot;
    const std::vector<int> options;
};

// El que solo elige qué se edita (OSCILLATOR y ENVELOPE): no es un parámetro ni cambia el sonido
class BassStationSelector : public DeviceItem
{
public:
    BassStationSelector (BassStationSlot slotToUse, const juce::String& tooltip)
        : DeviceItem (slotToUse.area()),
          slot (std::move (slotToUse))
    {
        setTooltip (tooltip);
    }

    std::function<void (int position)> onChange;

    int getPosition() const { return position; }

    void choose (int newPosition)
    {
        position = juce::jlimit (0, slot.labels.size() - 1, newPosition);
        repaint();
        if (onChange)
            onChange (position);
    }

    void mouseDown (const juce::MouseEvent& event) override
    {
        if (! event.mods.isPopupMenu())
            choose (slot.positionAt (toDesign (event.getPosition())));
    }

protected:
    void paintItem (juce::Graphics& g) override { slot.paint (g, position, isMouseOver()); }

private:
    const BassStationSlot slot;
    int position = 0;
};

//==============================================================================
// Tecla del teclado DATA ENTRY con el valor de su utilidad en cifras rojas: se arrastra. En el aparato, la tecla elige
// la utilidad y el valor sale en el único display; aquí están todas a la vista
class BassStationUtility : public DeviceDragControl
{
public:
    BassStationUtility (KoniSynthProcessor& processorToUse, const juce::String& id, const juce::String& shownName,
                        juce::Rectangle<float> keyArea, const juce::String& captionToUse)
        : DeviceDragControl (processorToUse, id, shownName, keyArea.withHeight (keyArea.getHeight() + 13.0f)),
          key (keyArea),
          caption (captionToUse)
    {
    }

protected:
    void paintControl (juce::Graphics& g) override
    {
        g.setColour (juce::Colour (isHighlighted() ? 0xffb4b5ad : 0xff93948d));
        g.fillRoundedRectangle (key, 3.0f);
        const auto window = key.reduced (5.0f, 4.0f);
        g.setColour (juce::Colour (0xff1c0806));
        g.fillRoundedRectangle (window, 2.0f);
        BassStationLook::label (g, window.getCentre().translated (0.0f, 5.5f), parameter.getCurrentValueAsText(), 15.0f,
                                BassStationLook::redOn);
        BassStationLook::label (g, { key.getCentreX(), key.getBottom() + 10.0f }, caption, 8.0f,
                                BassStationLook::utility);
    }

    juce::Rectangle<float> handleArea() const override { return key; }

private:
    const juce::Rectangle<float> key;
    const juce::String caption;
};

//==============================================================================
// Botón con su piloto rojo: función encendida
class BassStationButton : public DeviceSwitch
{
public:
    BassStationButton (KoniSynthProcessor& processorToUse, const juce::String& id, const juce::String& shownName,
                       juce::Rectangle<float> area)
        : DeviceSwitch (processorToUse, id, shownName, area),
          text (shownName)
    {
    }

protected:
    void paintControl (juce::Graphics& g) override
    {
        const auto isLit = isPressed();
        BassStationLook::led (g, { designArea.getX() + 10.0f, designArea.getCentreY() },
                              isLit ? BassStationLook::redOn : BassStationLook::redOff, isLit);
        DeviceDraw::TextStyle style;
        style.size = 11.0f;
        style.colour = BassStationLook::ink.withAlpha (isHighlighted() ? 1.0f : 0.85f);
        style.isBold = true;
        style.anchor = DeviceDraw::Anchor::start;
        DeviceDraw::text (g, { designArea.getX() + 24.0f, designArea.getCentreY() + 4.0f }, text, style);
    }

private:
    const juce::String text;
};

//==============================================================================
// Piloto SPEED: sigue al LFO. Verde por ser un monitor; en el aparato es rojo
class BassStationLamp : public DeviceItem
{
public:
    BassStationLamp (KoniSynthProcessor& processorToUse, juce::Point<float> centre)
        : DeviceItem (BassStationLook::circle (centre, 11.0f)),
          processor (processorToUse)
    {
        setTooltip ("Blinks with the LFO.");
    }

    void refresh() override
    {
        const auto isLitNow = processor.isBassStationLfoLit();
        if (isLitNow == isLit)
            return;
        isLit = isLitNow;
        repaint();
    }

protected:
    void paintItem (juce::Graphics& g) override
    {
        BassStationLook::led (g, designArea.getCentre(), isLit ? MonitorLed::on : MonitorLed::off, isLit);
    }

private:
    KoniSynthProcessor& processor;
    bool isLit = false;
};

//==============================================================================
// Pantalla que dibuja lo que hacen unos mandos. Orientativa: no mide el sonido
class BassStationScreen : public DeviceItem
{
public:
    using Painter = std::function<void (juce::Graphics&, juce::Rectangle<float>, const BassStation::Controls&)>;

    BassStationScreen (juce::Rectangle<float> area, const juce::String& titleToShow, Painter painterToUse)
        : DeviceItem (area),
          title (titleToShow),
          painter (std::move (painterToUse))
    {
    }

    void show (const BassStation::Controls& newControls)
    {
        controls = newControls;
        repaint();
    }

protected:
    void paintItem (juce::Graphics& g) override
    {
        g.setColour (juce::Colour (0xff0b1013));
        g.fillRoundedRectangle (designArea, 4.0f);
        g.setColour (juce::Colour (0xff3a474e));
        g.drawRoundedRectangle (designArea.reduced (0.5f), 4.0f, 1.0f);
        DeviceDraw::TextStyle style;
        style.size = 9.0f;
        style.colour = BassStationLook::ink.withAlpha (0.6f);
        style.anchor = DeviceDraw::Anchor::start;
        DeviceDraw::text (g, designArea.getPosition().translated (8.0f, 14.0f), title, style);
        painter (g, designArea.reduced (10.0f, 8.0f).withTrimmedTop (14.0f), controls);
    }

private:
    const juce::String title;
    const Painter painter;
    BassStation::Controls controls;
};
