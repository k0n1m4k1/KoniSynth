// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspUi.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Iconos de las teclas del panel del DDSP, en una caja de 24 x 14 px: trazos (SVG) y puntos, macizos o huecos
namespace DdspUi
{
struct IconDot
{
    float x, y, radius;
    bool isFilled = true;
};

struct Icon
{
    const char* strokes = nullptr;
    std::vector<IconDot> dots;
};

inline const std::map<juce::String, Icon>& icons()
{
    static const std::map<juce::String, Icon> table {
        // Familias
        { "fam0", { "M14,4 Q17,6.5 14,9 M17,2 Q22,6.5 17,11 M4,13.5 Q8,10.5 12,13.5", { { 8.0f, 6.0f, 4.2f, false } } } },
        { "fam1", { "M12,0.5 L12,3 M9.5,3 Q6.5,4.5 8.5,7 Q5.5,10 9,13.5 L15,13.5 Q18.5,10 15.5,7 Q17.5,4.5 14.5,3 Z M10.5,6.5 L10.5,9.5 M13.5,6.5 L13.5,9.5", {} } },
        { "fam2", { "M1,7 L12,7 M12,7 L21,1.5 L21,12.5 Z M4,7 L4,3.5 M7,7 L7,3.5 M10,7 L10,3.5", {} } },
        { "fam3", { "M1,10.5 L23,3.5 M2,13 L23.5,6.2", { { 8.0f, 9.1f, 1.1f }, { 13.0f, 7.5f, 1.1f }, { 18.0f, 5.9f, 1.1f } } } },
        { "fam4", { "M8,0.5 L11,0.5 M9.5,0.5 L9.5,8.5 Q9.5,13.5 14,13.5 Q18.5,13.5 18.5,9 L21,6 M17,8 L22,8", {} } },
        // Character
        { "typical", { nullptr, { { 12.0f, 7.0f, 2.2f }, { 12.0f, 7.0f, 5.5f, false } } } },
        { "average", { "M9,7 L15,7 M12,4 L12,10", { { 12.0f, 1.5f, 1.2f }, { 18.0f, 4.5f, 1.2f }, { 17.0f, 11.5f, 1.2f }, { 7.0f, 11.5f, 1.2f }, { 6.0f, 4.5f, 1.2f } } } },
        { "generic", { "M12,1 L18,7 L12,13 L6,7 Z", { { 12.0f, 7.0f, 1.4f } } } },
        // Ensemble
        { "unison", { "M2,12 L22,12", { { 5.0f, 7.0f, 2.2f }, { 12.0f, 7.0f, 2.2f }, { 19.0f, 7.0f, 2.2f } } } },
        { "satb", { "M2,1.5 L22,1.5 M2,5 L22,5 M2,8.5 L22,8.5 M2,12 L22,12", { { 6.0f, 1.5f, 1.6f }, { 11.0f, 5.0f, 1.6f }, { 15.0f, 8.5f, 1.6f }, { 19.0f, 12.0f, 1.6f } } } },
        { "both", { "M2,1.5 L22,1.5 M2,8.5 L22,8.5 M2,13 L22,13", { { 5.0f, 1.5f, 1.5f }, { 9.0f, 1.5f, 1.5f }, { 13.0f, 8.5f, 1.5f }, { 17.0f, 8.5f, 1.5f } } } },
        // Range guard
        { "off", { "M8,11 L16,3", { { 12.0f, 7.0f, 5.5f, false } } } },
        { "warn", { "M12,0.5 L19.5,13 L4.5,13 Z M12,4.5 L12,9 M12,10.8 L12,11.2", {} } },
        { "fold", { "M7,13 L7,2 M3.5,5.5 L7,2 L10.5,5.5", {} } }, // y un 8: Pen::icon
        // Fuentes de modulación
        { "lfo", { "M1,7 Q4.5,-1 8,7 Q11.5,15 15,7 Q18.5,-1 22,7", {} } },
        { "wheel", { "M8,0.5 L16,0.5 L16,13.5 L8,13.5 Z M8,6 L16,6", {} } },
        { "at", { "M12,0.5 L12,7.5 M8.5,4.5 L12,8 L15.5,4.5 M4,12.5 L20,12.5", {} } },
        { "vel", { "M4,13 L4,10 M9,13 L9,7 M14,13 L14,4 M19,13 L19,1", {} } },
        { "rnd", { "M5.5,0.5 L18.5,0.5 L18.5,13.5 L5.5,13.5 Z", { { 9.0f, 4.0f, 1.1f }, { 15.0f, 10.0f, 1.1f }, { 12.0f, 7.0f, 1.1f } } } },
        // Glide, polifonía y LFO por voz
        { "always", { "M1,12 L8,12 L16,2 L23,2", {} } },
        { "legato", { "M1,12 L12,12 M12,2 L23,2 M8,12 Q10,4 16,2", {} } },
        { "poly", { "M3,2 L21,2 M3,7 L21,7 M3,12 L21,12", {} } },
        { "mono", { "M3,7 L21,7", {} } },
        { "leg", { "M2,11 L10,11 M14,3 L22,3 M8,11 Q12,2 16,3", {} } },
        { "pervoice", { nullptr, { { 4.0f, 3.0f, 1.8f }, { 14.0f, 7.0f, 1.8f }, { 8.0f, 11.0f, 1.8f }, { 20.0f, 11.0f, 1.8f } } } },
        { "global", { nullptr, { { 12.0f, 2.0f, 1.8f }, { 12.0f, 7.0f, 1.8f }, { 12.0f, 12.0f, 1.8f } } } },
    };
    return table;
}

inline void paintRegisterIcon (Pen& pen, int chosenLine, float x, float y, Colour colour) // cinco líneas, de aguda a grave, y la suya marcada
{
    for (int index = 0; index < 5; ++index)
    {
        const auto isChosen = index == chosenLine;
        const auto lineY = y + 1.5f + 2.8f * (float) index;
        pen.line ({ x + 4.0f, lineY }, { x + 20.0f, lineY }, isChosen ? colour : colour.withAlpha (0.3f), isChosen ? 2.2f : 1.0f);
    }
}

inline void Pen::icon (const juce::String& name, float x, float y, Colour colour)
{
    if (name.startsWith ("reg"))
    {
        paintRegisterIcon (*this, name.getTrailingIntValue(), x, y, colour);
        return;
    }
    const auto found = icons().find (name);
    if (found == icons().end())
        return;
    const auto& [strokes, dots] = found->second;
    if (strokes != nullptr)
        svg (strokes, x, y, colour);
    for (const auto& mark : dots)
    {
        const Point centre (x + mark.x, y + mark.y);
        if (mark.isFilled)
            dot (centre, mark.radius, colour);
        else
            ring (centre, mark.radius, colour, 1.2f);
    }
    if (name == "fold")
        text ((x + 13.0f) / stretchX, (y + 11.0f) / stretchY, "8", Face::small, colour);
}
} // namespace DdspUi
