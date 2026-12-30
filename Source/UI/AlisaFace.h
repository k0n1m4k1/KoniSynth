// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Lo común a las caras de la Alisa 1377 y de la 1387: caja, nombre, mandos añadidos y conectores, que solo se dibujan.
// Maqueta aprobada: User/Alisa/Panel/mockup-rack.html (sus alturas, menos los 47 px de la cabecera del módulo).
// La incluye UI/AlisaPanel.h. No es una cabecera independiente.
#pragma once

#include "AlisaControls.h"

class AlisaFace : public DevicePanel
{
public:
    explicit AlisaFace (KoniSynthProcessor& processorToUse)
        : DevicePanel (processorToUse, { designWidth, designHeight }, juce::Colour (0xff131416))
    {
        parameters.bind ([this] (const char* id) { return processor.apvts.getRawParameterValue (id); });
    }

protected:
    using Anchor = AlisaLook::Anchor;
    using Caption = AlisaLook::Caption;
    using LabelStyle = AlisaLook::LabelStyle;
    using Wave = AlisaLook::Wave;
    using Contour = AlisaLook::Contour;

    static constexpr float designWidth = 1600.0f;
    static constexpr float designHeight = 548.0f;
    static constexpr float bandBottom = 541.0f; // de la franja inferior: añadidos y conectores
    static constexpr float extrasLeft = 284.0f;
    static constexpr float extrasWidth = 340.0f;
    static constexpr float rearLeft = 640.0f;
    static constexpr float rearWidth = 938.0f;

    //==============================================================================
    // Mandos

    // circuit: lo que da el circuito con ese valor; nullptr si la cifra del panel ya lo dice todo
    AlisaKnob& addKnob (const juce::String& id, const juce::String& name, const AlisaKnob::Look& look,
                        AlisaParams::CircuitText circuit = nullptr)
    {
        auto& knob = add<AlisaKnob> (id, name, look);
        if (circuit != nullptr)
            knob.circuitText = [this, circuit] { return circuit (controlsNow()); };
        return knob;
    }

    AlisaPushButton& addButton (const juce::String& id, const juce::String& name, Point centre,
                                AlisaPushButton::Legend legend)
    {
        return add<AlisaPushButton> (id, name, centre, std::move (legend));
    }

    // Atenuar un mando mientras ese interruptor está suelto
    std::function<bool()> whileOff (const juce::String& id) const
    {
        return [this, id] { return ! isOn (id); };
    }

    void addLamp (Point centre) { addItem (std::make_unique<AlisaLamp> (processor, centre)); }

    // Lo que no está en los aparatos. bandTop: donde empieza la franja inferior
    void addExtras (float bandTop, AlisaKnob::Cap cap)
    {
        const auto row = extrasRow (bandTop);
        AlisaKnob::Look look;
        look.centre = { extrasLeft + 62.0f, row };
        look.marks = &AlisaLook::evenMarks;
        look.cap = cap;
        look.radius = 18.0f;
        addKnob ("alDrift", "DRIFT", look);

        addButton ("alPoly", "POLY", { extrasLeft + 170.0f, row },
                   AlisaLegend::words ({ extrasLeft + 170.0f, row + 48.0f }, { "POLY" }, 34.0f, AlisaLook::gold));

        look.centre = { extrasLeft + 278.0f, row };
        look.marks = &AlisaLook::voicesMarks;
        look.numTicks = 7; // de 2 a 8 voces
        addKnob ("alVoices", "VOICES", look).hasNoEffect = whileOff ("alPoly");
    }

    //==============================================================================
    // Dibujo

    static void paintCase (juce::Graphics& g)
    {
        const juce::Rectangle<float> body (6.0f, 0.0f, 1588.0f, designHeight);
        g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xff1b1c1e), juce::Colour (0xff101113), body));
        g.fillRoundedRectangle (body, 4.0f);
        g.setColour (juce::Colour (0xff0a0a0b)); // las mejillas
        g.fillRect (body.withWidth (9.0f));
        g.fillRect (body.withLeft (body.getRight() - 9.0f));
    }

    // El nombre, en texto corriente: no se copia el logotipo
    static void paintBrand (juce::Graphics& g, Point rightEnd, const juce::String& model)
    {
        LabelStyle style;
        style.anchor = Anchor::end;
        style.size = 40.0f;
        style.spacing = 1.5f;
        AlisaLook::english (g, rightEnd, juce::String::fromUTF8 (AlisaText::name), style);

        const auto line = rightEnd.translated (-178.0f, -2.0f);
        style.size = 11.0f;
        style.spacing = 1.0f;
        AlisaLook::english (g, line, juce::String::fromUTF8 (AlisaText::instrument) + " " + model, style);
        style.alpha = 0.75f;
        AlisaLook::english (g, line.translated (0.0f, -15.0f), "ALISA MELODIC SYNTHESIZER " + model, style);
    }

    static void paintPowerLamp (juce::Graphics& g, Point centre)
    {
        const juce::Colour red (0xffff3b30);
        AlisaLamp::paintLamp (g, centre, red.withAlpha (0.22f), red);
    }

    static void paintExtras (juce::Graphics& g, float bandTop)
    {
        const juce::Rectangle<float> area (extrasLeft, bandTop, extrasWidth, bandBottom - bandTop);
        DeviceDraw::dashedBox (g, area, 5.0f, AlisaLook::goldLine, 1.3f);
        LabelStyle style;
        style.size = 9.0f;
        style.anchor = Anchor::start;
        style.colour = AlisaLook::goldLine;
        AlisaLook::english (g, area.getPosition().translated (12.0f, 16.0f), "NOT ON THE ORIGINAL", style);

        style = {};
        style.colour = AlisaLook::gold;
        const auto y = extrasRow (bandTop) + 48.0f;
        AlisaLook::english (g, { extrasLeft + 62.0f, y }, "DRIFT", style);
        AlisaLook::english (g, { extrasLeft + 278.0f, y }, "VOICES", style);
    }

    //==============================================================================
    // Conectores: solo dibujados y atenuados. Aquí hacen su papel el MIDI y el anfitrión

    static constexpr float connectorAlpha = 0.42f;

    static void connectorBox (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& title)
    {
        g.setColour (juce::Colour (0xff0b0b0c));
        g.fillRoundedRectangle (area, 5.0f);
        g.setColour (juce::Colour (0xff4c4c4a));
        g.drawRoundedRectangle (area, 5.0f, 1.0f);
        LabelStyle style;
        style.size = 9.0f;
        style.anchor = Anchor::start;
        AlisaLook::english (g, area.getPosition().translated (12.0f, 16.0f), title, style);
    }

    static void connectorCaption (juce::Graphics& g, Point at, const Caption& words)
    {
        LabelStyle style;
        style.size = 9.5f;
        AlisaLook::caption (g, at, words, style);
    }

    static juce::Rectangle<float> circle (Point centre, float radius)
    {
        return juce::Rectangle<float> (2.0f * radius, 2.0f * radius).withCentre (centre);
    }

    // Conector DIN de cinco contactos
    static void paintDin (juce::Graphics& g, Point centre, float radius = 17.0f)
    {
        g.setColour (juce::Colour (0xff19191b));
        g.fillEllipse (circle (centre, radius));
        g.setColour (juce::Colour (0xffa7a08c));
        g.drawEllipse (circle (centre, radius), 3.0f);
        g.setColour (juce::Colour (0xffd8d3c4));
        for (const auto degrees : { -90.0f, -135.0f, 180.0f, 135.0f, 90.0f })
        {
            const auto angle = juce::degreesToRadians (degrees);
            g.fillEllipse (circle (centre.getPointOnCircumference (0.52f * radius, angle), 1.9f));
        }
    }

    static void paintRoundSwitch (juce::Graphics& g, Point centre)
    {
        g.setColour (juce::Colour (0xff1f1f22));
        g.fillEllipse (circle (centre, 11.0f));
        g.setColour (juce::Colour (0xff8a8a86));
        g.drawEllipse (circle (centre, 11.0f), 2.0f);
    }

    static void paintMains (juce::Graphics& g, Point centre)
    {
        const auto socket = juce::Rectangle<float> (56.0f, 28.0f).withCentre (centre);
        g.setColour (juce::Colour (0xff151517));
        g.fillRoundedRectangle (socket, 6.0f);
        g.setColour (juce::Colour (0xff8a8a86));
        g.drawRoundedRectangle (socket, 6.0f, 1.0f);
        g.setColour (juce::Colour (0xffc9c4b4));
        for (const auto offset : { -9.0f, 9.0f })
            g.fillRect (juce::Rectangle<float> (4.0f, 12.0f).withCentre (centre.translated (offset, 0.0f)));
    }

    static void paintFuse (juce::Graphics& g, Point centre)
    {
        g.setColour (juce::Colour (0xff1b1b1d));
        g.fillEllipse (circle (centre, 15.0f));
        g.setColour (juce::Colour (0xff8a8a86));
        g.drawEllipse (circle (centre, 15.0f), 1.0f);
        g.drawLine ({ centre.translated (-7.0f, 0.0f), centre.translated (7.0f, 0.0f) }, 3.0f);
    }

private:
    static float extrasRow (float bandTop) { return bandTop + 0.5f * (bandBottom - bandTop) + 4.0f; }

    Alisa::Controls controlsNow() const { return parameters.read (processor.getWheelMod()); }

    AlisaParams::Pointers parameters;
};
