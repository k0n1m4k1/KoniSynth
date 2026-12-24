// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspPanel.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Vistas de la sección Ensemble: las cuatro partes con su tesitura, el escenario con sus intérpretes y la tabla de partes
namespace DdspUi
{
inline Colour layerColour (const DdspEngine::Monitor& sound, int layer)
{
    const auto performer = sound.layer[(size_t) layer].who.load();
    return performer < 0 ? trace : layerColours[(size_t) performer % std::size (layerColours)];
}

inline juce::String layerName (const DdspEngine::Monitor& sound, int layer)
{
    const auto performer = sound.layer[(size_t) layer].who.load(), blendedWith = sound.layer[(size_t) layer].whoB.load();
    if (performer < 0)
        return "character";
    const auto name = "p" + juce::String (performer + 1);
    return blendedWith < 0 ? name : name + "+p" + juce::String (blendedWith + 1);
}

//==============================================================================
// Etiqueta de la familia de una parte: el clic pasa a la siguiente y Mayús, a la anterior
inline void addPartFamilyClick (PanelState& state, View& view, juce::Rectangle<float> tag, int part)
{
    view.clickArea (tag, [&state, part] (bool isShiftDown)
    {
        constexpr int numChoices = numFamilies + 1; // la del preset y las cinco
        const auto* id = PanelState::partFamilyId (part);
        const auto step = isShiftDown ? numChoices - 1 : 1;
        state.choose (id, (float) ((state.choice (id) + step) % numChoices));
    });
}

inline void paintPartRow (PanelState& state, Pen& pen, View& view, int part, Axis notes, const std::vector<PanelState::HeldNote>& held)
{
    const auto y = 42.0f + 36.0f * (float) part;
    const auto opacity = state.isSatb() ? 1.0f : 0.35f;
    const auto family = state.partFamily (part);
    const auto& info = state.families[(size_t) family];
    const auto& range = info.registers[(size_t) state.partRegister (part)];
    const auto* id = PanelState::partFamilyId (part);
    const auto xOf = [notes] (float note) { return notes.pixelOf (clamp (note, notes.firstValue, notes.lastValue)); };

    const juce::Rectangle<float> tag (24, y - 11, 70, 22);
    const auto inheritsFamily = state.choice (id) == 0;
    pen.text (10, y + 5, partLetter (part), Face::title, trace.withAlpha (opacity));
    pen.rect (tag.getX(), tag.getY(), tag.getWidth(), tag.getHeight(), dark, 3);
    pen.frame (tag.getX(), tag.getY(), tag.getWidth(), tag.getHeight(), (state.isHot (id) ? trace : controlFrame).withAlpha (opacity));
    pen.icon (familyIcon (family), 26, y - 7, (info.isLoaded ? trace : amber).withAlpha (opacity));
    pen.text (52, y + 4, shortFamilyNames[family], Face::small, (inheritsFamily ? paleText : white).withAlpha (opacity));

    const auto left = xOf (range.lowNote), right = xOf (range.highNote);
    pen.rect (left, y - 5, right - left, 10, (info.isLoaded ? trace : amber).withAlpha (0.18f * opacity), 5);
    pen.frame (left, y - 5, right - left, 10, (info.isLoaded ? traceDim : amber).withAlpha (opacity), 5);
    pen.text (left + 4, y - 8, range.name + (info.isLoaded ? "" : ": not loaded"), Face::small, (info.isLoaded ? softText : amber).withAlpha (opacity));
    for (const auto& note : held)
    {
        if (note.part != part)
            continue;
        const auto pitch = (float) note.note;
        const auto isOutside = pitch < range.lowNote - 0.5f || pitch > range.highNote + 0.5f;
        pen.dot ({ xOf (pitch), y }, 5, isOutside ? amber : white, true);
        pen.text (xOf (pitch), y + 16, noteName (pitch), Face::small, isOutside ? amber : white, Anchor::centre);
    }
    addPartFamilyClick (state, view, tag, part);
}

inline void paintSatb (PanelState& state, Pen& pen, View& view, float width, float height)
{
    const Axis notes { 28.0f, 96.0f, 100.0f, width - 10 };
    juce::String title = "SATB ~ click a tag = family of the part";
    if (! state.isEnsembleOn())
        title = "SATB ~ off (Ensemble off)";
    else if (! state.isSatb())
        title = "SATB ~ off (Unison mode)";
    pen.text (8, 14, dotted (title), Face::mono, trace);
    for (int note = 36; note <= 96; note += 12)
    {
        const auto x = notes.pixelOf ((float) note);
        pen.line ({ x, 22 }, { x, height - 20 }, gridLine);
        pen.text (x, height - 8, noteName ((float) note), Face::small, traceDim, Anchor::centre);
    }
    const auto held = state.heldNotes();
    for (int part = 0; part < numParts; ++part)
        paintPartRow (state, pen, view, part, notes, held);
}

//==============================================================================
// Escenario: cada intérprete en su panorama y, en vertical, su desafinación
struct StageLayout
{
    StageLayout (float width, float height, bool isLarge)
        : centreX (0.5f * width), halfWidth (centreX - 30.0f), floorY (height - 26.0f), middleY (floorY - (isLarge ? 70.0f : 34.0f)), pixelsPerCent (isLarge ? 2.2f : 0.8f)
    {
    }

    float centreX, halfWidth, floorY, middleY, pixelsPerCent;

    Point placeOf (float pan, float cents) const { return { centreX + halfWidth * pan, middleY - pixelsPerCent * cents }; }
};

inline void paintPerformer (const PanelState& state, Pen& pen, Point place, int family, const juce::String& name, Colour colour)
{
    juce::Path shoulders;
    shoulders.startNewSubPath (place.x - 11, place.y + 6);
    shoulders.quadraticTo (place.x, place.y - 9, place.x + 11, place.y + 6);
    shoulders.closeSubPath();
    pen.fill (shoulders, colour.withAlpha (0.45f));
    pen.stroke (shoulders, colour, 1);
    if (family == voicesFamily)
    {
        const auto head = place - Point (0.0f, 14.0f);
        pen.dot (head, 6.5f, dark);
        pen.ring (head, 6.5f, colour, 1.6f);
        pen.dot (place - Point (0.0f, 11.5f), state.isPlaying() ? 2.2f : 1.0f, colour); // la boca
    }
    else
    {
        pen.icon (familyIcon (family), place.x - 12, place.y - 21, colour);
    }
    pen.text (place.x, place.y - 27, name, Face::small, colour, Anchor::centre);
}

inline void addWidthHandle (PanelState& state, Pen& pen, View& view, const StageLayout& stage, Point outermost) // junto al intérprete más abierto
{
    constexpr float gap = 14.0f;
    const auto ensembleWidth = state.value ("ddspEnsWidth");
    const auto distance = std::abs (outermost.x - stage.centreX);
    const auto share = ensembleWidth > 0.01f ? distance / (stage.halfWidth * ensembleWidth) : 1.0f; // lo que ocupa del ancho pedido
    const auto fullWidth = stage.halfWidth * std::max (0.2f, share);
    const auto side = outermost.x >= stage.centreX ? 1.0f : -1.0f;
    view.handle (pen, { outermost.x + side * gap, outermost.y - 4 }, "ddspEnsWidth", nullptr, [&state, centreX = stage.centreX, fullWidth, gap] (Point point)
    {
        state.set ("ddspEnsWidth", std::max (0.0f, std::abs (point.x - centreX) - gap) / fullWidth);
    });
}

inline juce::String stageTitle (const PanelState& state, int layers)
{
    constexpr int satbOnly = 1;
    if (! state.family().isLoaded)
        return "STAGE ~ no model";
    if (! state.isEnsembleOn())
        return "STAGE ~ ensemble off: one performer";
    if (state.choice ("ddspEnsMode") == satbOnly)
        return "STAGE ~ one performer per part";
    return "STAGE ~ " + juce::String (layers) + " per note ~ seeded";
}

inline void paintStageOf (PanelState& state, Pen& pen, View& view, float width, const StageLayout& stage)
{
    constexpr int satbOnly = 1;
    const auto& sound = state.monitor();
    const auto layers = juce::jlimit (0, 8, sound.layers.load());
    const auto family = juce::jlimit (0, numFamilies - 1, sound.family.load());
    const auto hasLayers = state.isEnsembleOn() && state.choice ("ddspEnsMode") != satbOnly;

    pen.text (8, 14, dotted (stageTitle (state, layers)), Face::mono, trace);
    pen.dashedLine ({ 14, stage.floorY }, { width - 14, stage.floorY }, traceFaint);
    pen.text (8, stage.floorY + 18, "L", Face::mono);
    pen.text (width - 8, stage.floorY + 18, "R", Face::mono, traceDim, Anchor::right);
    if (state.isEnsembleOn() && state.isHot ("ddspEnsWidth"))
    {
        const auto half = stage.halfWidth * state.value ("ddspEnsWidth");
        pen.rect (stage.centreX - half, 20, 2.0f * half, stage.floorY - 14.0f, white.withAlpha (0.05f));
    }

    Point outermost (stage.centreX, stage.middleY);
    for (int index = 0; index < layers; ++index)
    {
        const auto& layer = sound.layer[(size_t) index];
        const auto place = stage.placeOf (layer.pan.load(), layer.detune.load());
        if (std::abs (place.x - stage.centreX) >= std::abs (outermost.x - stage.centreX))
            outermost = place;
        paintPerformer (state, pen, place, family, layerName (sound, index), layerColour (sound, index));
        if (! hasLayers)
            continue;
        pen.text (place.x, stage.floorY + 9, signedInt (layer.detune.load()), Face::small, state.isHot ("ddspEnsDetune") ? white : softText, Anchor::centre);
        pen.rect (place.x - 10, stage.floorY + 12, std::max (1.0f, 0.2f * layer.delay.load()), 3, state.isHot ("ddspEnsTiming") ? white : traceDim);
    }
    if (! hasLayers || layers < 2)
        return;
    pen.text (width - 8, 14, dotted ("cents ~ bar: delay"), Face::small, traceDim, Anchor::right);
    addWidthHandle (state, pen, view, stage, outermost);
}

inline void paintStage (PanelState& state, Pen& pen, View& view, float width, float height) { paintStageOf (state, pen, view, width, { width, height, false }); }
inline void paintLargeStage (PanelState& state, Pen& pen, View& view, float width, float height) { paintStageOf (state, pen, view, width, { width, height, true }); }

//==============================================================================
inline void paintPartTable (PanelState& state, Pen& pen, View&, float, float)
{
    constexpr int familyColumn = 9; // letras
    const auto familyCell = [] (int family) { return juce::String (shortFamilyNames[family]).paddedRight (' ', familyColumn); };
    pen.text (8, 14, "PART  FAMILY   REGISTER", Face::small);
    if (! state.isSatb())
    {
        const auto registerName = state.isAutoRegister() ? juce::String ("auto") : state.mainRegister().name;
        pen.text (8, 30, "all   " + familyCell (state.familyIndex()) + registerName, Face::small, trace);
        pen.text (8, 46, "Cast: " + state.valueText ("ddspEnsCast"), Face::small, traceDim);
        return;
    }
    for (int part = 0; part < numParts; ++part)
    {
        const auto family = state.partFamily (part);
        const auto& info = state.families[(size_t) family];
        const auto& registerName = info.registers[(size_t) state.partRegister (part)].name;
        pen.text (8, 30.0f + 14.0f * (float) part, partLetter (part) + "     " + familyCell (family) + registerName, Face::small, info.isLoaded ? trace : amber);
    }
}

inline void paintLayerTable (PanelState& state, Pen& pen, View&, float, float)
{
    const auto& sound = state.monitor();
    const auto cell = [] (const juce::String& text, int width) { return text.paddedLeft (' ', width); };
    pen.text (8, 16, "#  PERFORMER  PAN   DETUNE   DELAY  COLOUR EFFORT  LOUD", Face::mono, trace);
    for (int index = 0; index < juce::jlimit (0, 8, sound.layers.load()); ++index)
    {
        const auto& layer = sound.layer[(size_t) index];
        const auto row = juce::String (index + 1).paddedRight (' ', 3) + layerName (sound, index).paddedRight (' ', 9)
                       + cell (signedInt (100.0f * layer.pan.load()), 5) + cell (number (layer.detune.load()) + " ct", 9)
                       + cell (number (layer.delay.load(), 0) + " ms", 8) + cell (signedInt (100.0f * layer.color.load()) + " %", 8)
                       + cell (signedInt (layer.effort.load()), 7) + cell (number (layer.loud.load()), 6);
        pen.text (8, 38.0f + 22.0f * (float) index, row, Face::mono, layerColour (sound, index));
    }
    pen.text (8, 218, "p1, p2...: training performers of the register, anonymous", Face::small);
}
} // namespace DdspUi
