// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Mandos y dibujos de los paneles de las Alisa 1377 y 1387: perilla con su escala, pulsador con enclavamiento, rueda,
// piloto y serigrafía. Todo en px de diseño (1600 x 548). La base común está en UI/DevicePanel.h. La incluye
// UI/AlisaPanel.h. No es una cabecera independiente.
#pragma once

#include "AlisaText.h"

//==============================================================================
// Colores y serigrafía
namespace AlisaLook
{
using Point = juce::Point<float>;
using Anchor = DeviceDraw::Anchor;

inline const juce::Colour ink { 0xffece9dd };
inline const juce::Colour gold { 0xffe2c78f };     // lo que no está en los aparatos
inline const juce::Colour goldLine { 0xffc9a35b };
inline const juce::Colour black { 0xff0b0b0b };

struct LabelStyle
{
    float size = 10.5f;
    float alpha = 1.0f;
    Anchor anchor = Anchor::middle;
    float spacing = 0.3f;
    juce::Colour colour = ink;
};

inline void english (juce::Graphics& g, Point at, const juce::String& text, const LabelStyle& style = {})
{
    const auto colour = style.colour.withMultipliedAlpha (style.alpha);
    DeviceDraw::text (g, at, text, { style.size, colour, true, style.anchor, style.spacing });
}

// original: UTF-8, de AlisaText
inline void russian (juce::Graphics& g, Point at, const char* original, const LabelStyle& style = {})
{
    const auto colour = style.colour.withMultipliedAlpha (0.78f * style.alpha);
    DeviceDraw::text (g, at, juce::String::fromUTF8 (original), { style.size, colour, true, style.anchor, 0.5f });
}

// Rótulo doble: el inglés y, debajo, el original
struct Caption
{
    const char* english;
    const char* russian = nullptr;
};

inline void caption (juce::Graphics& g, Point at, const Caption& words, const LabelStyle& style = {})
{
    english (g, at, words.english, style);
    if (words.russian == nullptr)
        return;
    auto small = style;
    small.size = 7.5f;
    russian (g, at.translated (0.0f, 10.0f), words.russian, small);
}

inline void stroke (juce::Graphics& g, const juce::Path& path, float width, float alpha = 1.0f)
{
    g.setColour (ink.withMultipliedAlpha (alpha));
    g.strokePath (path, juce::PathStrokeType (width, juce::PathStrokeType::curved));
}

inline void polyline (juce::Graphics& g, std::initializer_list<Point> points, float width, float alpha = 1.0f)
{
    juce::Path path;
    path.startNewSubPath (*points.begin());
    for (const auto& point : points)
        path.lineTo (point);
    stroke (g, path, width, alpha);
}

//==============================================================================
// Símbolos de onda
enum class Wave { triangle, roundTriangle, saw, pulse, harmonics, width, modulatedWidth };

inline juce::Path wavePath (Wave wave)
{
    const auto through = [] (std::initializer_list<Point> points)
    {
        juce::Path path;
        path.startNewSubPath (*points.begin());
        for (const auto& point : points)
            path.lineTo (point);
        return path;
    };
    switch (wave)
    {
        case Wave::triangle:
            return through ({ { -12, 4 }, { -6, -5 }, { 4, 5 }, { 10, -4 } });
        case Wave::roundTriangle: // en la 1387, el triángulo va dibujado con las puntas redondas
        {
            juce::Path path;
            path.startNewSubPath (-11.0f, 3.0f);
            path.quadraticTo (-6.0f, -9.0f, -1.0f, 0.0f);
            path.quadraticTo (4.0f, 9.0f, 10.0f, -3.0f);
            return path;
        }
        case Wave::saw:
            return through ({ { -12, 5 }, { -1, -5 }, { -1, 5 }, { 10, -5 } });
        case Wave::pulse:
            return through ({ { -11, 5 }, { -11, -5 }, { -1, -5 }, { -1, 5 }, { 10, 5 }, { 10, -5 } });
        case Wave::harmonics:
            return through ({ { -13, 5 }, { -8, -5 }, { -4, 2 }, { -1, -2 },
                              { 4, 5 }, { 9, -2 }, { 10, 4 }, { 15, -5 } });
        case Wave::width:
        case Wave::modulatedWidth:
            break;
    }
    return through ({ { -11, 5 }, { -11, -5 }, { -7, -5 }, { -7, 5 }, { 10, 5 }, { 10, -5 } });
}

inline void waveSymbol (juce::Graphics& g, Point centre, Wave wave, float alpha = 1.0f)
{
    auto path = wavePath (wave);
    path.applyTransform (juce::AffineTransform::translation (centre));
    stroke (g, path, 1.7f, alpha);

    const auto pulse = juce::Rectangle<float> (-7.0f, -5.0f, 13.0f, 10.0f).translated (centre.x, centre.y);
    g.setColour (ink.withMultipliedAlpha (alpha));
    if (wave == Wave::modulatedWidth)
        g.fillRect (pulse);
    if (wave != Wave::width)
        return;
    const std::array<float, 2> dashes { 2.0f, 1.6f };
    const juce::Line<float> top (pulse.getTopLeft(), pulse.getTopRight());
    const juce::Line<float> side (pulse.getTopRight(), pulse.getBottomRight());
    g.drawDashedLine (top, dashes.data(), (int) dashes.size(), 1.4f);
    g.drawDashedLine (side, dashes.data(), (int) dashes.size(), 1.4f);
}

//==============================================================================
// Símbolos de contorno, con el tramo que manda el mando en trazo grueso
enum class Contour { fourStages, twoStages, held };

inline void contourSymbol (juce::Graphics& g, Point centre, Contour shape, int thickStage, float alpha = 1.0f)
{
    static const std::vector<Point> fourStages { { -17, 6 }, { -8, -8 }, { -3, -2 }, { 9, -2 }, { 16, 6 } };
    static const std::vector<Point> twoStages { { -16, 6 }, { -9, -7 }, { 16, 5 } };
    static const std::vector<Point> held { { -16, 6 }, { -10, -6 }, { 2, -6 }, { 16, 5 } };
    const auto* points = &fourStages;
    if (shape == Contour::twoStages)
        points = &twoStages;
    if (shape == Contour::held)
        points = &held;

    for (size_t stage = 0; stage + 1 < points->size(); ++stage)
    {
        const auto isThick = (int) stage == thickStage;
        polyline (g, { centre + (*points)[stage], centre + (*points)[stage + 1] }, isThick ? 4.0f : 1.3f, alpha);
    }
}

//==============================================================================
// Escalas impresas alrededor de una perilla
struct Mark
{
    float position; // de 0 a 10 a lo largo del giro
    const char* text;
};

using Marks = std::vector<Mark>;

inline const Marks evenMarks { { 0, "0" }, { 2, "2" }, { 4, "4" }, { 6, "6" }, { 8, "8" }, { 10, "10" } };
inline const Marks widthMarks { { 0, "0" }, { 2, "2" }, { 4, "4" }, { 6, "6" }, { 10, "10" } };
inline const Marks pwmMarks { { 0, "0" }, { 4, "4" }, { 6, "6" }, { 10, "10" } };
inline const Marks harmonicsMarks { { 0, "0" }, { 4, "4" }, { 6, "6" }, { 8, "8" }, { 10, "10" } };
inline const Marks fiveTenMarks { { 5, "5" }, { 10, "10" } }; // en la 1377, sin «0» impreso
inline const Marks zeroFiveTenMarks { { 0, "0" }, { 5, "5" }, { 10, "10" } };
inline const Marks plusMinusOneMarks { { 0, "-1" }, { 5, "0" }, { 10, "+1" } };
inline const Marks pitchMarks { { 0, AlisaText::flat }, { 5, "0" }, { 10, AlisaText::sharp } };
inline const Marks signMarks { { 0, AlisaText::minus }, { 5, "0" }, { 10, "+" } };
inline const Marks voicesMarks { { 0, "2" }, { 5, "5" }, { 10, "8" } };

// El giro de las perillas de los dos aparatos, medido en las fotos: de -135 a +135 grados desde las doce
inline float knobAngle (float share)
{
    return juce::degreesToRadians (-135.0f + 270.0f * share);
}
} // namespace AlisaLook

//==============================================================================
// Perilla negra de falda alta con raya blanca. La escala va con ella: se atenúan juntas
class AlisaKnob : public DeviceDragControl
{
public:
    enum class Cap { black, brown }; // 1377 y 1387

    struct Look
    {
        juce::Point<float> centre;
        const AlisaLook::Marks* marks = &AlisaLook::zeroFiveTenMarks;
        Cap cap = Cap::black;
        float radius = 21.0f;
        int numTicks = 11;
        juce::Range<float> zone;  // arco impreso, en posiciones de la escala: autooscilación o saturación
        float zoneWidth = 2.0f;
    };

    AlisaKnob (KoniSynthProcessor& processorToUse, const juce::String& id, const juce::String& shownName,
               const Look& lookToUse)
        : DeviceDragControl (processorToUse, id, shownName, circle (lookToUse.centre, lookToUse.radius + 26.0f)),
          look (lookToUse)
    {
    }

    // La escala no se agarra: las de dos perillas vecinas se pisan
    bool hitTest (int x, int y) override
    {
        return toDesign ({ x, y }).getDistanceFrom (look.centre) <= look.radius + 5.0f;
    }

protected:
    void paintControl (juce::Graphics& g) override
    {
        paintScale (g);
        paintBody (g);
        const auto angle = AlisaLook::knobAngle (parameter.getValue());
        DeviceDraw::line (g, at (0.3f * look.radius, angle), at (look.radius - 4.5f, angle), juce::Colour (0xfffbfaf4),
                          2.2f);
    }

    juce::Rectangle<float> handleArea() const override { return circle (look.centre, look.radius); }

    juce::Point<float> dotCorner() const override
    {
        return look.centre.translated (-look.radius - 4.0f, -look.radius - 4.0f);
    }

private:
    static juce::Rectangle<float> circle (juce::Point<float> centre, float radius)
    {
        return juce::Rectangle<float> (2.0f * radius, 2.0f * radius).withCentre (centre);
    }

    juce::Point<float> at (float radius, float angle) const
    {
        return look.centre.getPointOnCircumference (radius, angle);
    }

    void paintScale (juce::Graphics& g) const
    {
        for (int tick = 0; tick < look.numTicks; ++tick)
        {
            const auto angle = AlisaLook::knobAngle ((float) tick / (float) (look.numTicks - 1));
            DeviceDraw::line (g, at (look.radius + 4.0f, angle), at (look.radius + 10.0f, angle), AlisaLook::ink, 1.3f);
        }
        for (const auto& mark : *look.marks)
        {
            const auto text = juce::String::fromUTF8 (mark.text);
            const auto isSymbol = mark.text == AlisaText::flat || mark.text == AlisaText::sharp;
            AlisaLook::LabelStyle style;
            style.size = isSymbol ? 14.0f : 8.5f;
            style.spacing = 0.0f;
            const auto place = at (look.radius + 17.0f, AlisaLook::knobAngle (0.1f * mark.position));
            AlisaLook::english (g, place.translated (0.0f, 3.0f), text, style);
        }
        if (look.zone.isEmpty())
            return;
        juce::Path arc;
        const auto radius = look.radius + 11.0f;
        arc.addCentredArc (look.centre.x, look.centre.y, radius, radius, 0.0f,
                           AlisaLook::knobAngle (0.1f * look.zone.getStart()),
                           AlisaLook::knobAngle (0.1f * look.zone.getEnd()), true);
        AlisaLook::stroke (g, arc, look.zoneWidth);
    }

    void paintBody (juce::Graphics& g) const
    {
        const auto skirt = handleArea();
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (skirt.expanded (1.0f).translated (0.0f, 4.0f));

        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3a3a), skirt.getRelativePoint (0.45f, 0.35f),
                                                 juce::Colour (0xff060606), skirt.getRelativePoint (1.1f, 0.9f), true));
        g.fillEllipse (skirt);

        const auto cap = skirt.reduced (3.5f);
        g.setGradientFill (capGradient (cap));
        g.fillEllipse (cap);
        juce::ColourGradient chrome (juce::Colour (0xff8d8d8d), cap.getTopLeft(), juce::Colours::white,
                                     cap.getBottomRight(), false);
        chrome.addColour (0.55, juce::Colour (0xffd9d9d9));
        g.setGradientFill (chrome);
        g.drawEllipse (cap, isHighlighted() ? 2.6f : 1.8f);
    }

    juce::ColourGradient capGradient (juce::Rectangle<float> cap) const
    {
        if (look.cap == Cap::black)
            return { juce::Colour (0xff3b3734), cap.getTopLeft(), juce::Colour (0xff151413), cap.getBottomRight(),
                     false };
        juce::ColourGradient brown (juce::Colour (0xff6b625c), cap.getTopLeft(), juce::Colour (0xff2c2725),
                                    cap.getBottomRight(), false);
        brown.addColour (0.5, juce::Colour (0xff453d39));
        return brown;
    }

    const Look look;
};

//==============================================================================
// Pulsador cilíndrico con enclavamiento y aro blanco, sin luz. Pulsado queda más bajo. Lleva su rótulo, que se ilumina
// con él: el aparato no enseña el estado de otra forma
class AlisaPushButton : public DeviceSwitch
{
public:
    struct Legend
    {
        juce::Rectangle<float> area;
        std::function<void (juce::Graphics&, bool isPressed)> paint;
    };

    AlisaPushButton (KoniSynthProcessor& processorToUse, const juce::String& id, const juce::String& shownName,
                     juce::Point<float> centreToUse, Legend legendToUse)
        : DeviceSwitch (processorToUse, id, shownName, buttonArea (centreToUse).getUnion (legendToUse.area)),
          centre (centreToUse),
          legend (std::move (legendToUse))
    {
    }

    // Solo el botón y su rótulo, no el hueco del rectángulo que los une
    bool hitTest (int x, int y) override
    {
        const auto place = toDesign ({ x, y });
        return buttonArea (centre).contains (place) || legend.area.contains (place);
    }

protected:
    void paintControl (juce::Graphics& g) override
    {
        legend.paint (g, isPressed());
        const auto lift = isPressed() ? 0.0f : 5.0f;
        g.setColour (juce::Colours::black.withAlpha (0.65f));
        g.fillEllipse (circle (11.5f).translated (0.0f, 1.0f));
        g.setColour (AlisaLook::black);
        g.fillEllipse (circle (9.0f));
        g.fillRect (centre.x - 9.0f, centre.y - lift, 18.0f, lift + 1.0f);

        const auto cap = circle (8.6f).translated (0.0f, -lift);
        g.setColour (juce::Colour (isPressed() ? 0xff26262a : 0xff101012));
        g.fillEllipse (cap);
        g.setColour (isPressed() || isHighlighted() ? juce::Colours::white : juce::Colour (0xffb9b9b4));
        g.drawEllipse (circle (6.2f).translated (0.0f, -lift), 2.0f);
    }

    juce::Rectangle<float> handleArea() const override { return buttonArea (centre); }

    juce::Point<float> dotCorner() const override { return centre.translated (-14.0f, -14.0f); }

private:
    static juce::Rectangle<float> buttonArea (juce::Point<float> centre)
    {
        return juce::Rectangle<float> (30.0f, 32.0f).withCentre (centre.translated (0.0f, -2.0f));
    }

    juce::Rectangle<float> circle (float radius) const
    {
        return juce::Rectangle<float> (2.0f * radius, 2.0f * radius).withCentre (centre);
    }

    const juce::Point<float> centre;
    const Legend legend;
};

//==============================================================================
// Rótulos de los pulsadores
namespace AlisaLegend
{
using Legend = AlisaPushButton::Legend;
using Paint = std::function<void (juce::Graphics&, float alpha)>;

// Palabras: brillantes con el botón pulsado
inline Legend words (juce::Point<float> at, const AlisaLook::Caption& caption, float width,
                     juce::Colour colour = AlisaLook::ink)
{
    const auto height = caption.russian == nullptr ? 13.0f : 23.0f;
    const auto paint = [at, caption, colour] (juce::Graphics& g, bool isPressed)
    {
        AlisaLook::LabelStyle style;
        style.alpha = isPressed ? 1.0f : 0.5f;
        style.colour = colour;
        AlisaLook::caption (g, at, caption, style);
    };
    return { { at.x - 0.5f * width, at.y - 10.0f, width, height }, paint };
}

// El símbolo de la onda que enciende
inline Legend wave (juce::Point<float> centre, AlisaLook::Wave shape)
{
    const auto paint = [centre, shape] (juce::Graphics& g, bool isPressed)
    {
        AlisaLook::waveSymbol (g, centre, shape, isPressed ? 1.0f : 0.5f);
    };
    return { juce::Rectangle<float> (34.0f, 18.0f).withCentre (centre), paint };
}

// Dos posiciones separadas por una raya: brilla la activa. Se supone que la de arriba es el botón suelto
inline Legend split (juce::Point<float> middle, juce::Point<float> halfSize, Paint top, Paint bottom)
{
    const auto paint = [middle, halfSize, top, bottom] (juce::Graphics& g, bool isPressed)
    {
        constexpr float faint = 0.42f;
        top (g, isPressed ? faint : 1.0f);
        bottom (g, isPressed ? 1.0f : faint);
        DeviceDraw::line (g, middle.translated (-halfSize.x, 0.0f), middle.translated (halfSize.x, 0.0f),
                          AlisaLook::ink, 1.6f);
    };
    return { juce::Rectangle<float> (2.0f * halfSize.x, 2.0f * halfSize.y).withCentre (middle), paint };
}

// Triángulo arriba y cuadrada abajo: la onda del modulador y la del generador 2
inline Legend triangleOrSquare (juce::Point<float> middle, float halfWidth)
{
    const auto symbol = [middle] (AlisaLook::Wave shape, float offset)
    {
        return [centre = middle.translated (0.0f, offset), shape] (juce::Graphics& g, float alpha)
        {
            AlisaLook::waveSymbol (g, centre, shape, alpha);
        };
    };
    return split (middle, { halfWidth, 17.0f }, symbol (AlisaLook::Wave::triangle, -8.5f),
                  symbol (AlisaLook::Wave::pulse, 9.5f));
}
} // namespace AlisaLegend

//==============================================================================
// Rueda ГЛУБИНА de la 1387: es la rueda de modulación (CC 1). La mueven el controlador, la de la zona KEYS y esta
class AlisaWheel : public DeviceItem
{
public:
    // slot: la ranura. La escala en cuña va a su derecha
    AlisaWheel (KoniSynthProcessor& processorToUse, juce::Rectangle<float> slotToUse)
        : DeviceItem (slotToUse.expanded (3.0f)),
          processor (processorToUse),
          slot (slotToUse)
    {
        setTooltip ("DEPTH: the modulation wheel (CC 1). How much of the LFO reaches the pitch or the filter. Drag it, "
                    "or double-click for 0. Right-click: MIDI Learn.");
    }

    void refresh() override
    {
        DeviceItem::refresh();
        const auto position = processor.getWheelMod();
        if (juce::approximatelyEqual (position, shown))
            return;
        shown = position;
        repaint();
    }

    void mouseDown (const juce::MouseEvent& event) override
    {
        if (event.mods.isPopupMenu())
        {
            juce::PopupMenu learnMenu;
            addMidiLearnItems (learnMenu, processor.midiLearn, MidiLearn::wheelBase + MidiLearn::wheelMod);
            learnMenu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this));
            return;
        }
        startPosition = shown;
        isDragging = true;
    }

    void mouseDrag (const juce::MouseEvent& event) override
    {
        if (! isDragging)
            return;
        const auto change = -(float) event.getDistanceFromDragStartY() / (scale * slot.getHeight());
        send (juce::jlimit (0.0f, 1.0f, startPosition + change));
        showBubble ("DEPTH:  " + juce::String (10.0f * juce::jlimit (0.0f, 1.0f, startPosition + change), 1));
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        isDragging = false;
        hideBubble();
    }

    void mouseDoubleClick (const juce::MouseEvent&) override { send (0.0f); }

protected:
    void paintItem (juce::Graphics& g) override
    {
        g.setColour (juce::Colour (0xff050505));
        g.fillRoundedRectangle (slot, 2.0f);
        g.setColour (isMouseOverOrDragging() ? AlisaLook::ink.withAlpha (0.6f) : juce::Colour (0xff2b2b2b));
        g.drawRoundedRectangle (slot, 2.0f, 1.0f);
        const auto across = [&] (float y, juce::Colour colour, float width)
        {
            DeviceDraw::line (g, { slot.getX() + 2.0f, y }, { slot.getRight() - 2.0f, y }, colour, width);
        };
        for (auto y = slot.getY() + 5.0f; y < slot.getBottom() - 3.0f; y += 4.0f)
            across (y, juce::Colour (0xff26262a), 1.0f);
        constexpr float margin = 6.0f;
        across (slot.getBottom() - margin - (slot.getHeight() - 2.0f * margin) * shown, juce::Colours::white, 2.4f);
    }

private:
    // Lo recoge el hilo de audio al principio del bloque, como un CC 1 más
    void send (float position)
    {
        processor.screenWheel[(size_t) MidiLearn::wheelMod].store (juce::roundToInt (127.0f * position));
    }

    KoniSynthProcessor& processor;
    const juce::Rectangle<float> slot;
    float shown = 0.0f;
    float startPosition = 0.0f;
    bool isDragging = false;
};

//==============================================================================
// Piloto del modulador. Rojo en los aparatos; aquí verde, como todo lo que solo enseña actividad (MonitorLed, Skin.h)
class AlisaLamp : public DeviceItem
{
public:
    AlisaLamp (KoniSynthProcessor& processorToUse, juce::Point<float> centreToUse)
        : DeviceItem (juce::Rectangle<float> (20.0f, 20.0f).withCentre (centreToUse)),
          processor (processorToUse),
          centre (centreToUse)
    {
        setInterceptsMouseClicks (false, false);
    }

    void refresh() override
    {
        DeviceItem::refresh();
        const auto glow = processor.getAlisaLampGlow();
        if (std::abs (glow - shown) < 0.01f)
            return;
        shown = glow;
        repaint();
    }

    static void paintLamp (juce::Graphics& g, juce::Point<float> at, juce::Colour halo, juce::Colour lens)
    {
        g.setColour (halo);
        g.fillEllipse (juce::Rectangle<float> (18.0f, 18.0f).withCentre (at));
        const auto body = juce::Rectangle<float> (8.0f, 8.0f).withCentre (at);
        g.setColour (lens);
        g.fillEllipse (body);
        g.setColour (juce::Colours::black);
        g.drawEllipse (body, 1.0f);
    }

protected:
    void paintItem (juce::Graphics& g) override
    {
        paintLamp (g, centre, MonitorLed::on.withAlpha (0.25f * shown),
                   MonitorLed::off.interpolatedWith (MonitorLed::on, shown));
    }

private:
    KoniSynthProcessor& processor;
    const juce::Point<float> centre;
    float shown = 0.0f;
};
