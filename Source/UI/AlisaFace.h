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
        : DevicePanel (processorToUse, { 0.0f, 0.0f, designWidth, designHeight }, juce::Colour (0xff131416))
    {
        parameters.bind ([this] (const char* id) { return processor.apvts.getRawParameterValue (id); });
    }

protected:
    using Anchor = AlisaLook::Anchor;
    using Caption = AlisaLook::Caption;
    using LabelStyle = AlisaLook::LabelStyle;
    using Wave = AlisaLook::Wave;
    using Contour = AlisaLook::Contour;

    // La forma del módulo con la ventana maximizada (PanelProportions), sin conectores ni bandas vacías
    static constexpr float designWidth = 1310.0f;
    static constexpr float designHeight = 432.0f;
    static constexpr float faceLeft = 10.0f; // las placas y los recuadros llegan casi al borde
    static constexpr float faceRight = 1300.0f;
    static constexpr float bandBottom = 426.0f; // de la franja inferior: los añadidos y el nombre

    // Dónde van los añadidos en cada modelo
    struct ExtrasPlaces
    {
        juce::Rectangle<float> area;
        Point drift, poly, voices; // centros
        Point driftCaption, polyCaption, voicesCaption;
        float knobRadius;
    };

    static float across (float percent) { return faceLeft + 0.01f * (faceRight - faceLeft) * percent; }
    static Point at (float percent, float y) { return { across (percent), y }; }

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

    // Lo que no está en los aparatos
    void addExtras (const ExtrasPlaces& places, AlisaKnob::Cap cap)
    {
        AlisaKnob::Look look;
        look.centre = places.drift;
        look.marks = &AlisaLook::evenMarks;
        look.cap = cap;
        look.radius = places.knobRadius;
        addKnob ("alDrift", "DRIFT", look);

        addButton ("alPoly", "POLY", places.poly,
                   AlisaLegend::words (places.polyCaption, { "POLY" }, 34.0f, AlisaLook::gold));

        look.centre = places.voices;
        look.marks = &AlisaLook::voicesMarks;
        look.numTicks = 7; // de 2 a 8 voces
        addKnob ("alVoices", "VOICES", look).hasNoEffect = whileOff ("alPoly");
    }

    //==============================================================================
    // Dibujo

    static void paintCase (juce::Graphics& g)
    {
        const juce::Rectangle<float> body (0.0f, 0.0f, designWidth, designHeight);
        g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xff1b1c1e), juce::Colour (0xff101113), body));
        g.fillRoundedRectangle (body, 4.0f);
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

    static void paintExtras (juce::Graphics& g, const ExtrasPlaces& places)
    {
        DeviceDraw::dashedBox (g, places.area, 5.0f, AlisaLook::goldLine, 1.3f);
        LabelStyle style;
        style.size = 9.0f;
        style.anchor = Anchor::start;
        style.colour = AlisaLook::goldLine;
        AlisaLook::english (g, places.area.getPosition().translated (12.0f, 16.0f), "NOT ON THE ORIGINAL", style);

        style = {};
        style.colour = AlisaLook::gold;
        AlisaLook::english (g, places.driftCaption, "DRIFT", style);
        AlisaLook::english (g, places.voicesCaption, "VOICES", style);
    }

private:
    Alisa::Controls controlsNow() const { return parameters.read (processor.getWheelMod()); }

    AlisaParams::Pointers parameters;
};
