// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, tras Widgets.h (Knob::blinkOn), dentro de la misma unidad de compilación. No es una cabecera
// independiente.
#pragma once

//==============================================================================
// Borde rojo que parpadea sobre el botón de cargar de un motor mientras le faltan los ficheros que aporta el usuario (ROM,
// patches, firmware, modelos). Es hijo del botón: lo sigue al cambiar de tamaño y se oculta con él
struct MissingFrame : juce::Component, private juce::Timer
{
    MissingFrame (juce::Component& button, std::function<bool()> isMissingNow) : isMissing (std::move (isMissingNow))
    {
        setInterceptsMouseClicks (false, false);
        button.addAndMakeVisible (*this);
        setBounds (button.getLocalBounds());
        startTimerHz (10);
    }

    void parentSizeChanged() override
    {
        if (const auto* button = getParentComponent())
            setBounds (button->getLocalBounds());
    }

    void paint (juce::Graphics& g) override
    {
        if (shown == Look::hidden)
            return;
        const auto red = juce::Colour (0xffff3030); // fijo, como los LED: no sigue el skin
        const auto area = getLocalBounds().toFloat();
        if (shown == Look::dim)
        {
            g.setColour (red.withAlpha (0.35f));
            g.drawRect (area, 1.0f);
            return;
        }
        for (int ring = 0; ring < glowRings; ++ring) // resplandor hacia dentro
        {
            g.setColour (red.withAlpha (0.4f * (float) (glowRings - ring) / (float) glowRings));
            g.drawRect (area.reduced ((float) (ring + 1)), 1.0f);
        }
        g.setColour (red);
        g.drawRect (area, 2.0f);
    }

private:
    enum class Look { hidden, dim, bright };
    static constexpr int glowRings = 5;

    void timerCallback() override
    {
        if (! isShowing())
            return;
        auto now = Look::hidden;
        if (isMissing())
            now = Knob::blinkOn() ? Look::bright : Look::dim;
        if (std::exchange (shown, now) != now)
            repaint();
    }

    std::function<bool()> isMissing;
    Look shown = Look::hidden;
};
