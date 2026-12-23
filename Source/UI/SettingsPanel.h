// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

// UI: contenedor a tamaño lógico que dibuja flechas de flujo de señal entre secciones consecutivas de una cadena y, en el
// rack, el halo del módulo al que lleva la tira SIGNAL (flash: se apaga en 1 s)
struct FlowContent : juce::Component, private juce::Timer
{
    void flash (juce::Rectangle<float> area)
    {
        highlight = area;
        highlightAlpha = 1.0f;
        startTimerHz (30);
        repaint();
    }

    void paintOverChildren (juce::Graphics& g) override
    {
        if (highlightAlpha <= 0.0f)
            return;
        g.setColour (Skin::accent().withAlpha (0.9f * highlightAlpha));
        g.drawRoundedRectangle (highlight, 0.0f, 2.5f);
        g.setColour (Skin::accent().withAlpha (0.12f * highlightAlpha));
        g.fillRoundedRectangle (highlight, 0.0f);
    }

    void paint (juce::Graphics& g) override
    {
        g.setColour (Skin::c (0xff42a2c8).withAlpha (0.8f));
        for (auto p : arrows) // triángulo de 7 × 10 px apuntando a la derecha
        {
            juce::Path t;
            t.addTriangle (p.x - 3.5f, p.y - 5.0f, p.x - 3.5f, p.y + 5.0f, p.x + 3.5f, p.y);
            g.fillPath (t);
        }
        g.setFont (juce::FontOptions (10.0f));
        for (auto& l : arrowLabels) // rótulo bajo la flecha (enlaces que no son audio en serie: "mod" = moduladora)
            g.drawText (l.second, juce::Rectangle<float> (28.0f, 12.0f).withCentre (l.first.translated (0.0f, 12.0f)),
                        juce::Justification::centred);
        g.setColour (Skin::white().withAlpha (0.18f));
        for (auto& d : dividers) // separador vertical entre bloques no relacionados de una misma fila
            g.fillRect (d);
    }

    std::vector<juce::Point<float>> arrows;
    std::vector<std::pair<juce::Point<float>, juce::String>> arrowLabels;
    std::vector<juce::Rectangle<float>> dividers;

private:
    void timerCallback() override
    {
        highlightAlpha -= 1.0f / 30.0f; // 1 s
        if (highlightAlpha <= 0.0f) { highlightAlpha = 0.0f; stopTimer(); }
        repaint (highlight.expanded (4.0f).getSmallestIntegerContainer());
    }

    juce::Rectangle<float> highlight;
    float highlightAlpha = 0.0f;
};
