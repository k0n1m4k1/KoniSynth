// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Mandos del panel de la Aelita: deslizador, botón redondo, tecla cuadrada, perilla y pedal, cada uno ligado a un
// parámetro. La incluye UI/AelitaPanel.h. No es una cabecera independiente.
// Todo se dibuja en px de diseño del panel (1600 x 512): cada mando sabe dónde está y se escala con place().
#pragma once

//==============================================================================
// Colores y dibujo común
namespace AelitaLook
{
inline const juce::Colour silk { 0xffeceadb };
inline const juce::Colour extra { 0xffc9a56a }; // lo que no está en el aparato
inline const juce::Colour pressed { 0xffff2f38 };
inline const juce::Colour pressedOff { 0xff3a1416 };
inline const juce::Colour black { 0xff050506 };
inline const juce::Colour outline { 0xff0b0c0c };

struct CapColours
{
    juce::Colour light;
    juce::Colour main;
    juce::Colour dark;
};

inline const CapColours red { juce::Colour (0xfff0333c), juce::Colour (0xffd3141f), juce::Colour (0xff8d0a12) };
inline const CapColours yellow { juce::Colour (0xffffdf4a), juce::Colour (0xfff2bd14), juce::Colour (0xffa97c00) };
inline const CapColours brown { juce::Colour (0xff6d6345), juce::Colour (0xff4d4530), juce::Colour (0xff2b2619) };
inline const CapColours blue { juce::Colour (0xff46b2ea), juce::Colour (0xff1f8fd0), juce::Colour (0xff0f5681) };

enum class Anchor { start, middle, end };

struct TextStyle
{
    float size = 10.0f; // cuerpo, en px de diseño
    juce::Colour colour = silk;
    bool isBold = false;
    Anchor anchor = Anchor::middle;
};

// Texto con la línea base en at.y. Bahnschrift, como el panel del Polivoks; en otro sistema, la que JUCE sustituya
inline void text (juce::Graphics& g, juce::Point<float> at, const juce::String& content, const TextStyle& style)
{
    const auto weight = style.isBold ? juce::Font::bold : juce::Font::plain;
    const juce::Font font (juce::FontOptions ("Bahnschrift", style.size, weight).withPointHeight (style.size));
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
} // namespace AelitaLook

//==============================================================================
// Lo común a todos los mandos: posición, ayuda, menú del parámetro (clic derecho: Reset, Set value, MIDI Learn), punto
// que avisa de que el valor no es el del preset, y burbuja con el valor
class AelitaControl : public juce::Component, public juce::SettableTooltipClient
{
public:
    AelitaControl (KoniSynthProcessor& processorToUse, const juce::String& id, const juce::String& shownName,
                   juce::Rectangle<float> area)
        : processor (processorToUse),
          parameter (*processorToUse.apvts.getParameter (id)),
          menu (processorToUse.apvts, id, *this),
          name (shownName),
          designArea (area)
    {
        setTooltip (name + ": " + paramTooltip (processor.apvts, id));
    }

    ~AelitaControl() override { hideBubble(); }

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
        paintControl (g);
        if (isDotShown)
            paintPresetDot (g);
    }

    // Repinta solo si cambia algo de lo que se ve. El panel la llama 30 veces por segundo
    void refresh()
    {
        const auto isInert = hasNoEffect != nullptr && hasNoEffect();
        setAlpha (isInert ? 0.35f : 1.0f);

        const Shown now { parameter.getValue(), WheelGate::armed (*this), differsFromPreset() && Knob::blinkOn() };
        if (now == shown)
            return;
        shown = now;
        isDotShown = now.hasDot;
        repaint();
        if (bubble.isShowing())
            showBubble();
    }

    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

protected:
    // En px de diseño del panel
    virtual void paintControl (juce::Graphics& g) = 0;

    // Lo que se mueve: la burbuja sale encima
    virtual juce::Rectangle<float> handleArea() const { return designArea; }

    // En un grupo de botones, solo lleva el punto el que está pulsado
    virtual bool canShowDot() const { return true; }

    bool isHighlighted() const { return isMouseOverOrDragging() || WheelGate::armed (*this); }

    void showBubble()
    {
        auto* top = getTopLevelComponent();
        if (top == nullptr)
            return;
        if (bubble.getParentComponent() != top)
            top->addChildComponent (bubble);
        bubble.setInterceptsMouseClicks (false, false);
        bubble.text = name + ":  " + parameter.getCurrentValueAsText();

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

    KoniSynthProcessor& processor;
    juce::RangedAudioParameter& parameter;
    ParamMenu menu;
    const juce::String name;
    const juce::Rectangle<float> designArea;
    float scale = 1.0f;

private:
    struct Shown
    {
        float value = -1.0f;
        bool isArmed = false;
        bool hasDot = false;

        bool operator== (const Shown&) const = default;
    };

    bool differsFromPreset() const
    {
        const auto reference = processor.presetManager.presetValue (parameter.getParameterID());
        constexpr float tolerance = 1.0e-4f; // la de PresetManager::isDirty, en la escala de 0 a 1
        return canShowDot() && reference.has_value() && std::abs (parameter.getValue() - *reference) > tolerance;
    }

    void paintPresetDot (juce::Graphics& g) const
    {
        const auto corner = designArea.getPosition().translated (1.0f, 1.0f);
        const auto dot = juce::Rectangle<float> (5.0f, 5.0f).withPosition (corner);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillEllipse (dot.expanded (1.0f));
        g.setColour (Skin::accent());
        g.fillEllipse (dot);
    }

    juce::AffineTransform toLocal;
    Knob::Bubble bubble;
    Shown shown;
    bool isDotShown = false;
};

//==============================================================================
// Mando que se arrastra. Con Mayúsculas va cinco veces más fino; con la rueda, tras 300 ms quieto (WheelGate); con
// doble clic se escribe el valor
class AelitaDragControl : public AelitaControl
{
public:
    AelitaDragControl (KoniSynthProcessor& processorToUse, const juce::String& id, const juce::String& shownName,
                       juce::Rectangle<float> area)
        : AelitaControl (processorToUse, id, shownName, area)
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
        showBubble();
    }

    void mouseDrag (const juce::MouseEvent& event) override
    {
        if (! isDragging)
            return;
        const auto fineness = event.mods.isShiftDown() ? 0.2f : 1.0f;
        const auto change = valueChange (event.getOffsetFromDragStart().toFloat() / scale) * fineness;
        parameter.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, startValue + change));
        showBubble();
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
class AelitaFader : public AelitaDragControl
{
public:
    // start y end: posición de la primera y la última cifra de la escala, de izquierda a derecha o de arriba abajo
    struct Track
    {
        bool isVertical = true;
        float cross = 0.0f; // la otra coordenada
        float start = 0.0f;
        float end = 0.0f;
        bool startsHigh = false; // el valor más alto está al principio: MASTER, con el 5 arriba
    };

    AelitaFader (KoniSynthProcessor& processorToUse, const juce::String& id, const juce::String& shownName,
                 const Track& trackToUse, const AelitaLook::CapColours& capColours)
        : AelitaDragControl (processorToUse, id, shownName, areaOf (trackToUse)),
          track (trackToUse),
          colours (capColours)
    {
    }

protected:
    void paintControl (juce::Graphics& g) override
    {
        paintSlot (g);
        const auto cap = handleArea();
        if (isHighlighted())
        {
            g.setColour (AelitaLook::silk.withAlpha (0.25f));
            g.fillRoundedRectangle (cap.expanded (3.0f), 4.0f);
        }
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (cap.translated (0.0f, 2.0f), 2.5f);
        g.setColour (colours.main);
        g.fillRoundedRectangle (cap, 2.5f);
        g.setColour (colours.dark);
        g.drawRoundedRectangle (cap, 2.5f, 1.0f);
        paintCapRelief (g, cap);
    }

    juce::Rectangle<float> handleArea() const override
    {
        const auto position = track.start + (track.end - track.start) * travelled();
        const auto centre = track.isVertical ? juce::Point<float> (track.cross, position)
                                             : juce::Point<float> (position, track.cross);
        return juce::Rectangle<float> (26.0f, 23.0f).withCentre (centre.translated (0.0f, -0.5f));
    }

    float valueChange (juce::Point<float> offset) const override
    {
        const auto change = (track.isVertical ? offset.y : offset.x) / (track.end - track.start);
        return track.startsHigh ? -change : change;
    }

private:
    static constexpr float slotMargin = 9.0f; // la ranura sigue más allá de la escala

    static juce::Rectangle<float> slotOf (const Track& track)
    {
        const auto length = track.end - track.start + 2.0f * slotMargin;
        if (track.isVertical)
            return { track.cross - 3.0f, track.start - slotMargin, 6.0f, length };
        return { track.start - slotMargin, track.cross - 3.0f, length, 6.0f };
    }

    // La ranura con sitio para la tapa en los dos extremos
    static juce::Rectangle<float> areaOf (const Track& track)
    {
        if (track.isVertical)
            return slotOf (track).expanded (14.0f, 9.0f);
        return slotOf (track).expanded (9.0f, 14.0f);
    }

    float travelled() const
    {
        const auto value = parameter.getValue();
        return track.startsHigh ? 1.0f - value : value;
    }

    void paintSlot (juce::Graphics& g) const
    {
        const auto slot = slotOf (track);
        g.setColour (juce::Colour (0xff08090a));
        g.fillRoundedRectangle (slot, 3.0f);
        g.setColour (juce::Colour (0xff54575a));
        g.drawRoundedRectangle (slot, 3.0f, 0.8f);
        // Varilla metálica que se ve en el fondo
        const auto rod = track.isVertical ? slot.withSizeKeepingCentre (1.4f, slot.getHeight() - 6.0f)
                                          : slot.withSizeKeepingCentre (slot.getWidth() - 6.0f, 1.4f);
        g.setColour (juce::Colour (0xff82888a));
        g.fillRect (rod);
    }

    // Brillo de un lado y muesca central, cruzada a la ranura
    void paintCapRelief (juce::Graphics& g, juce::Rectangle<float> cap) const
    {
        const auto inside = cap.reduced (1.5f);
        g.setColour (colours.light);
        g.fillRoundedRectangle (track.isVertical ? inside.withHeight (8.0f) : inside.withWidth (9.0f), 1.5f);
        g.setColour (colours.dark);
        const auto notch = track.isVertical ? cap.withSizeKeepingCentre (24.0f, 2.2f)
                                            : cap.withSizeKeepingCentre (2.2f, 22.0f);
        g.fillRect (notch);
    }

    const Track track;
    const AelitaLook::CapColours colours;
};

//==============================================================================
// Mando de dos posiciones. Con option, el botón de una lista: pulsarlo la elige, como los que se sueltan entre sí
class AelitaSwitch : public AelitaControl
{
public:
    static constexpr int isToggle = -1;

    AelitaSwitch (KoniSynthProcessor& processorToUse, const juce::String& id, const juce::String& shownName,
                  juce::Rectangle<float> area, int optionToChoose)
        : AelitaControl (processorToUse, id, shownName, area),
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

// Botón redondo negro con aro cromado. Pulsado se hunde y el aro pasa a rojo: el aparato no tiene lámpara, se añade
// para que se vea el estado
class AelitaRoundButton : public AelitaSwitch
{
public:
    AelitaRoundButton (KoniSynthProcessor& processorToUse, const juce::String& id, const juce::String& shownName,
                       juce::Point<float> centreToUse, int optionToChoose = isToggle)
        : AelitaSwitch (processorToUse, id, shownName, juce::Rectangle<float> (38.0f, 38.0f).withCentre (centreToUse),
                        optionToChoose),
          centre (centreToUse)
    {
    }

protected:
    void paintControl (juce::Graphics& g) override
    {
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillEllipse (circle (15.5f).translated (0.0f, 2.0f));
        if (isPressed())
            paintGlow (g);
        g.setColour (AelitaLook::black);
        g.fillEllipse (circle (13.6f));
        paintRing (g);

        const auto cap = circle (isPressed() ? 10.6f : 12.0f);
        juce::ColourGradient shine (juce::Colour (0xff2b2e30), cap.getRelativePoint (0.4f, 0.3f), juce::Colours::black,
                                    cap.getRelativePoint (1.0f, 1.0f), true);
        shine.addColour (0.5, juce::Colour (0xff0c0d0e));
        g.setGradientFill (shine);
        g.fillEllipse (cap);
        if (isHighlighted())
        {
            g.setColour (AelitaLook::silk.withAlpha (0.5f));
            g.drawEllipse (cap, 1.0f);
        }
    }

private:
    juce::Rectangle<float> circle (float radius) const
    {
        return juce::Rectangle<float> (2.0f * radius, 2.0f * radius).withCentre (centre);
    }

    void paintGlow (juce::Graphics& g) const
    {
        juce::ColourGradient glow (AelitaLook::pressed.withAlpha (0.7f), centre, AelitaLook::pressed.withAlpha (0.0f),
                                   centre.translated (19.0f, 0.0f), true);
        glow.addColour (0.7, AelitaLook::pressed.withAlpha (0.7f)); // hasta el aro; de ahí al borde se apaga
        g.setGradientFill (glow);
        g.fillEllipse (circle (19.0f));
    }

    void paintRing (juce::Graphics& g) const
    {
        const auto ring = circle (13.6f);
        if (isPressed())
        {
            g.setColour (AelitaLook::pressed);
        }
        else
        {
            juce::ColourGradient chrome (juce::Colour (0xff8d9194), ring.getTopLeft(), juce::Colour (0xff5d6164),
                                         ring.getBottomRight(), false);
            chrome.addColour (0.45, juce::Colour (0xffe9ecee));
            g.setGradientFill (chrome);
        }
        g.drawEllipse (ring, 2.2f);
    }

    const juce::Point<float> centre;
};

// Tecla cuadrada con el hueco para el dedo. La raya roja, como el aro de los botones, es un añadido
class AelitaSquareKey : public AelitaSwitch
{
public:
    AelitaSquareKey (KoniSynthProcessor& processorToUse, const juce::String& id, const juce::String& shownName,
                     juce::Point<float> centreToUse)
        : AelitaSwitch (processorToUse, id, shownName, juce::Rectangle<float> (44.0f, 36.0f).withCentre (centreToUse),
                        isToggle),
          centre (centreToUse)
    {
    }

protected:
    void paintControl (juce::Graphics& g) override
    {
        const auto at = [this] (float x, float y, float width, float height)
        {
            return juce::Rectangle<float> (centre.x + x, centre.y + y, width, height);
        };
        g.setColour (AelitaLook::black);
        g.fillRoundedRectangle (at (-20.0f, -14.0f, 40.0f, 30.0f), 3.0f);

        const auto sunk = isPressed() ? 2.5f : 0.0f;
        const auto cap = at (-18.0f, -14.0f + sunk, 36.0f, 26.0f);
        g.setColour (juce::Colour (0xff17191b));
        g.fillRoundedRectangle (cap, 4.0f);
        g.setColour (isHighlighted() ? AelitaLook::silk.withAlpha (0.6f) : juce::Colour (0xff3f4346));
        g.drawRoundedRectangle (cap, 4.0f, 1.0f);
        g.setColour (juce::Colour (0xff0b0c0d));
        g.fillEllipse (at (-10.0f, -9.0f + sunk, 20.0f, 16.0f));

        juce::Path fingerEdge;
        fingerEdge.startNewSubPath (centre.x - 6.0f, centre.y + 3.0f + sunk);
        fingerEdge.quadraticTo (centre.x, centre.y + 8.0f + sunk, centre.x + 6.0f, centre.y + 3.0f + sunk);
        g.setColour (juce::Colour (0xff565b5f));
        g.strokePath (fingerEdge, juce::PathStrokeType (1.2f));

        g.setColour (isPressed() ? AelitaLook::pressed : AelitaLook::pressedOff);
        g.fillRoundedRectangle (at (-15.0f, -12.0f + sunk, 30.0f, 2.6f), 1.3f);
    }

private:
    const juce::Point<float> centre;
};

//==============================================================================
// Perilla de lo que no está en el aparato, con su rótulo y su valor debajo
class AelitaExtraKnob : public AelitaDragControl
{
public:
    AelitaExtraKnob (KoniSynthProcessor& processorToUse, const juce::String& id, const juce::String& shownName,
                     juce::Point<float> centreToUse)
        : AelitaDragControl (processorToUse, id, shownName,
                             { centreToUse.x - 30.0f, centreToUse.y - 18.0f, 60.0f, 62.0f }),
          centre (centreToUse)
    {
    }

protected:
    void paintControl (juce::Graphics& g) override
    {
        const auto dial = handleArea();
        g.setColour (juce::Colour (0xff26282a));
        g.fillEllipse (dial);
        g.setColour (isHighlighted() ? AelitaLook::extra : juce::Colour (0xff6e6048));
        g.drawEllipse (dial, 1.4f);

        const auto angle = juce::degreesToRadians (-140.0f + 280.0f * parameter.getValue());
        AelitaLook::line (g, centre.getPointOnCircumference (4.0f, angle),
                          centre.getPointOnCircumference (12.0f, angle), AelitaLook::extra, 2.2f);
        AelitaLook::text (g, centre.translated (0.0f, 28.0f), name, { 10.0f, AelitaLook::extra });
        AelitaLook::text (g, centre.translated (0.0f, 40.0f), parameter.getCurrentValueAsText(),
                          { 9.0f, AelitaLook::extra });
    }

    juce::Rectangle<float> handleArea() const override
    {
        return juce::Rectangle<float> (28.0f, 28.0f).withCentre (centre);
    }

private:
    const juce::Point<float> centre;
};

//==============================================================================
// Pedal de volumen, visto de lado: a tope, la punta abajo
class AelitaPedal : public AelitaDragControl
{
public:
    // base: esquina superior izquierda de su chapa
    AelitaPedal (KoniSynthProcessor& processorToUse, const juce::String& id, const juce::String& shownName,
                 juce::Point<float> base)
        : AelitaDragControl (processorToUse, id, shownName, { base.x + 16.0f, base.y + 36.0f, 144.0f, 72.0f }),
          corner (base)
    {
    }

protected:
    void paintControl (juce::Graphics& g) override
    {
        paintBase (g);
        const auto closedDegrees = 12.0f;
        const auto openDegrees = -8.0f;
        const auto degrees = closedDegrees + (openDegrees - closedDegrees) * parameter.getValue();
        const auto axis = corner.translated (88.0f, 66.0f);

        const juce::Graphics::ScopedSaveState beforeTilt (g);
        g.addTransform (juce::AffineTransform::rotation (juce::degreesToRadians (degrees)).translated (axis));
        const juce::Rectangle<float> tread (-64.0f, -9.0f, 128.0f, 13.0f);
        g.setColour (juce::Colour (0xffb9bcbd));
        g.fillRoundedRectangle (tread, 3.0f);
        g.setColour (isHighlighted() ? AelitaLook::silk : juce::Colour (0xff55585a));
        g.drawRoundedRectangle (tread, 3.0f, 1.0f);
        constexpr int numRibs = 15;
        for (int rib = 0; rib < numRibs; ++rib)
        {
            const auto x = -56.0f + 8.0f * (float) rib;
            AelitaLook::line (g, { x, -8.0f }, { x, 3.0f }, juce::Colour (0xff7e8283), 1.4f);
        }
    }

private:
    void paintBase (juce::Graphics& g) const
    {
        juce::Path base;
        base.startNewSubPath (corner.translated (27.0f, 104.0f));
        base.lineTo (corner.translated (27.0f, 84.0f));
        base.lineTo (corner.translated (71.0f, 74.0f));
        base.lineTo (corner.translated (149.0f, 84.0f));
        base.lineTo (corner.translated (149.0f, 104.0f));
        base.closeSubPath();
        g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xffa9acad), corner.y + 74.0f,
                                                           juce::Colour (0xff76797a), corner.y + 104.0f));
        g.fillPath (base);
        g.setColour (juce::Colour (0xff3c3e3f));
        g.strokePath (base, juce::PathStrokeType (1.0f));
    }

    const juce::Point<float> corner;
};
