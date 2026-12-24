// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspPanel.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Auto Harmony: los cuatro cantantes del coro, tocables. Arrastrar uno en vertical canta su nota (KoniSynthProcessor::ddspSing: al
// pulsar y cada vez que cambia; los otros tres los armoniza el motor) y en horizontal mueve el color (ddspColorMorph, tras una
// zona muerta para que un arrastre vertical no lo toque). Diseño propio: cada parte es una campana con su tocado, mayor cuanto más
// grave; sube por su riel con la nota que suena de verdad (Monitor), se ensancha y abre la boca con el nivel, y la boca toma la
// forma del color de ahora (en las voces, la vocal)
namespace DdspUi
{
namespace ChoirLayout // px de la vista
{
inline constexpr float sideMargin = 6.0f;                          // a cada lado de las cuatro columnas
inline constexpr float railTop = 52.0f, railBottomMargin = 66.0f;  // el riel va de railTop a (alto - railBottomMargin)
inline constexpr float railOvershoot = 4.0f;                       // lo que sobresale de la nota más alta y la más baja
inline constexpr float noteNameGap = 11.0f;                        // del pie del cantante a la línea base de su nota
inline constexpr float tagWidth = 60.0f, tagHeight = 17.0f, tagBottomMargin = 4.0f;
inline constexpr float dragTop = 20.0f, dragBottomMargin = 24.0f;  // zona de arrastre de cada columna (deja libre la etiqueta)
inline constexpr float colourDeadZone = 6.0f;                      // arrastre horizontal que no mueve el color
inline constexpr float colourDragSpan = 140.0f;                    // arrastre horizontal que recorre todo el Morph

inline float columnWidth (float viewWidth) { return (viewWidth - 2.0f * sideMargin) / (float) numParts; }
}

struct SingerShape
{
    Colour tint;
    float halfWidth, height; // px
};
inline const SingerShape singerShapes[numParts] = { { Colour (0xffff86b4), 13.0f, 32.0f }, { Colour (0xffffb35c), 15.0f, 36.0f },
                                                    { Colour (0xff9fe07a), 17.0f, 40.0f }, { Colour (0xff7fd4ff), 20.0f, 46.0f } };

//==============================================================================
struct Singer // ya colocado, con lo que crece al cantar
{
    int part = 0;
    float centreX = 0.0f, noteY = 0.0f; // su sitio en el riel
    float halfWidth = 0.0f, height = 0.0f;
    float mouthOpening = 0.0f;          // 0 callado .. 1 nivel máximo
    bool isDragged = false;
    Colour colour;

    bool isSinging() const { return mouthOpening > 0.05f; }
    float top() const { return noteY - 0.62f * height; }
    float bottom() const { return noteY + 0.38f * height; }
    float mouthY() const { return noteY + 0.04f * height; }
};

inline juce::Path singerBody (const Singer& singer) // campana de coronilla redonda y base recta con las esquinas romas
{
    constexpr float corner = 5.0f;
    const auto left = singer.centreX - singer.halfWidth, right = singer.centreX + singer.halfWidth;
    const auto top = singer.top(), bottom = singer.bottom();
    const auto shoulder = 0.9f * singer.halfWidth; // semiancho donde acaba la coronilla
    juce::Path body;
    body.startNewSubPath (left, bottom - corner);
    body.lineTo (singer.centreX - shoulder, top + singer.halfWidth);
    body.quadraticTo (singer.centreX - shoulder, top, singer.centreX, top);
    body.quadraticTo (singer.centreX + shoulder, top, singer.centreX + shoulder, top + singer.halfWidth);
    body.lineTo (right, bottom - corner);
    body.quadraticTo (right, bottom, right - corner, bottom);
    body.lineTo (left + corner, bottom);
    body.quadraticTo (left, bottom, left, bottom - corner);
    body.closeSubPath();
    return body;
}

inline void paintHeadwear (Pen& pen, const Singer& singer) // distingue a cada parte: moño, antenas, visera y pajarita
{
    enum { soprano, alto, tenor, bass };
    const auto x = singer.centreX, top = singer.top(), bottom = singer.bottom();
    switch (singer.part)
    {
        case soprano:
            pen.ring ({ x + 4.0f, top - 3.5f }, 3.5f, singer.colour, 1.4f);
            break;
        case alto:
            for (const auto side : { -1.0f, 1.0f })
            {
                const Point tip (x + 8.0f * side, top - 7.0f);
                pen.line ({ x + 4.0f * side, top + 1.0f }, tip, singer.colour, 1.3f);
                pen.dot (tip, 1.7f, singer.colour);
            }
            break;
        case tenor:
            pen.line ({ x - 0.75f * singer.halfWidth, top + 3.5f }, { x + 1.15f * singer.halfWidth, top + 3.5f }, singer.colour, 2.2f);
            break;
        case bass:
            for (const auto side : { -1.0f, 1.0f })
                pen.fill (Pen::pathOf ({ { x, bottom - 7.0f }, { x + 7.0f * side, bottom - 11.0f }, { x + 7.0f * side, bottom - 3.0f } }, true), singer.colour);
            break;
        default:
            break;
    }
}

inline void paintEyes (Pen& pen, const Singer& singer) // puntos; cantando, arcos (cerrados)
{
    const auto y = singer.top() + 0.72f * singer.halfWidth;
    for (const auto side : { -1.0f, 1.0f })
    {
        const auto x = singer.centreX + 0.4f * singer.halfWidth * side;
        if (singer.isSinging())
            pen.polyline ({ { x - 2.6f, y + 1.0f }, { x, y - 1.6f }, { x + 2.6f, y + 1.0f } }, white, 1.3f);
        else
            pen.dot ({ x, y }, 1.8f, white);
    }
}

inline void paintSingerMouth (Pen& pen, const Singer& singer, const ColourWeights& vowelWeights) // la vocal de ahora, por el nivel; callada, una sonrisa
{
    constexpr float widestVowel = 36.0f, tallestVowel = 30.0f; // de la tabla vowels
    auto relativeWidth = 0.0f, relativeHeight = 0.0f;
    for (size_t index = 0; index < vowelWeights.size(); ++index)
    {
        relativeWidth += vowelWeights[index] * vowels[index].mouthWidth / widestVowel;
        relativeHeight += vowelWeights[index] * vowels[index].mouthOpening / tallestVowel;
    }
    const auto x = singer.centreX, y = singer.mouthY();
    const auto halfWidth = std::max (2.5f, 0.62f * singer.halfWidth * relativeWidth);
    const auto halfHeight = 0.26f * singer.height * relativeHeight * singer.mouthOpening;
    if (halfHeight < 0.8f)
    {
        pen.polyline ({ { x - halfWidth, y - 1.0f }, { x, y + 1.6f }, { x + halfWidth, y - 1.0f } }, singer.colour, 1.4f);
        return;
    }
    const juce::Rectangle<float> mouth (x - halfWidth, y - halfHeight, 2.0f * halfWidth, 2.0f * halfHeight);
    pen.g.setColour (ink (Colour (0xff020508)));
    pen.g.fillEllipse (mouth);
    pen.g.setColour (ink (singer.colour));
    pen.g.drawEllipse (mouth, 1.2f);
}

inline void paintInstrumentMouth (Pen& pen, const Singer& singer, int family) // su icono y un anillo que crece con el nivel
{
    pen.icon (familyIcon (family), singer.centreX - 12.0f, singer.mouthY() - 5.0f, singer.colour);
    if (singer.isSinging())
        pen.ring ({ singer.centreX, singer.mouthY() + 2.0f }, 9.0f + 7.0f * singer.mouthOpening, singer.colour.withAlpha (0.5f), 1.2f);
}

inline void paintSinger (Pen& pen, const Singer& singer, int family, const ColourWeights& vowelWeights)
{
    const auto body = singerBody (singer);
    pen.fill (body, dark);
    pen.fill (body, singer.colour.withAlpha (0.22f + 0.30f * singer.mouthOpening));
    pen.stroke (body, singer.colour, singer.isDragged ? 2.2f : 1.5f, singer.isSinging());
    paintHeadwear (pen, singer);
    paintEyes (pen, singer);
    if (family == voicesFamily)
        paintSingerMouth (pen, singer, vowelWeights);
    else
        paintInstrumentMouth (pen, singer, family);
}

//==============================================================================
// El coro entre repintados: a quién se arrastra y dónde descansa cada uno
class Choir
{
public:
    void paint (PanelState& state, Pen& pen, View& view, float width, float height)
    {
        static constexpr const char* keyNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        const auto isMinor = state.choice ("ddspHarmScale") == 1;
        const auto key = juce::jlimit (0, 11, state.choice ("ddspHarmKey"));
        pen.text (8, 14, dotted (juce::String ("AUTO HARMONY ~ ") + keyNames[key] + (isMinor ? " minor" : " major")), Face::mono, trace);
        pen.text (width - 8, 14, "drag a singer: note / colour", Face::small, traceDim, Anchor::right);

        const auto held = state.heldNotes();
        for (int part = 0; part < numParts; ++part)
        {
            const auto columnWidth = ChoirLayout::columnWidth (width);
            const juce::Rectangle<float> column (ChoirLayout::sideMargin + columnWidth * (float) part, 0.0f, columnWidth, height);
            const auto sounding = std::find_if (held.rbegin(), held.rend(), [part] (const PanelState::HeldNote& note) { return note.part == part; });
            paintColumn (state, pen, view, column, part, sounding == held.rend() ? none : sounding->note);
        }
    }

private:
    static constexpr int none = -1;

    static Axis railOf (int part, float height) // nota -> y; rangos de DdspHarmony
    {
        return { (float) DdspHarmony::lowestNote[(size_t) part], (float) DdspHarmony::highestNote[(size_t) part], height - ChoirLayout::railBottomMargin, ChoirLayout::railTop };
    }

    static float mouthOpeningOf (const PanelState& state) // 0..1, del nivel que oye el modelo en la última trama (no hay nivel por parte)
    {
        constexpr float silentDb = -54.0f, loudDb = -12.0f;
        return clamp01 ((state.liveMonitor().db.load() - silentDb) / (loudDb - silentDb));
    }

    int shownNote (int part, int soundingNote) const // la que suena; si no, la del arrastre; si no, donde descansa
    {
        if (soundingNote != none)
            return soundingNote;
        return part == draggedPart && sungNote != none ? sungNote : restingNotes[(size_t) part];
    }

    void paintColumn (PanelState& state, Pen& pen, View& view, juce::Rectangle<float> column, int part, int soundingNote)
    {
        const auto rail = railOf (part, column.getHeight());
        paintRail (pen, column, rail);

        const auto family = state.partFamily (part);
        const auto isLoaded = state.families[(size_t) family].isLoaded;
        const auto& shape = singerShapes[part];
        const auto note = shownNote (part, soundingNote);
        Singer singer;
        singer.part = part;
        singer.centreX = column.getCentreX();
        singer.noteY = rail.pixelOf (clamp ((float) note, rail.firstValue, rail.lastValue));
        singer.mouthOpening = soundingNote != none ? mouthOpeningOf (state) : 0.0f;
        singer.halfWidth = shape.halfWidth * (1.0f + 0.10f * singer.mouthOpening); // cantando se hincha un poco
        singer.height = shape.height * (1.0f + 0.12f * singer.mouthOpening);
        singer.isDragged = part == draggedPart;
        singer.colour = isLoaded ? shape.tint : amber;
        paintSinger (pen, singer, family, state.colourWeights());
        pen.text (singer.centreX, singer.bottom() + ChoirLayout::noteNameGap, noteName ((float) note), Face::small, soundingNote != none ? white : softText, Anchor::centre);

        paintTag (state, pen, view, column, part);
        const auto dragArea = column.withTrimmedTop (ChoirLayout::dragTop).withTrimmedBottom (ChoirLayout::dragBottomMargin);
        view.dragArea (dragArea, [this, &state, part, rail] (Point point, View::DragPhase phase) { drag (state, part, rail, point, phase); });
    }

    static void paintRail (Pen& pen, juce::Rectangle<float> column, Axis rail) // con una marca y su nombre en cada Do
    {
        const auto x = column.getCentreX();
        pen.line ({ x, rail.lastPixel - ChoirLayout::railOvershoot }, { x, rail.firstPixel + ChoirLayout::railOvershoot }, traceFaint);
        for (auto note = (int) rail.firstValue; note <= (int) rail.lastValue; ++note)
        {
            if (note % 12 != 0)
                continue;
            const auto y = rail.pixelOf ((float) note);
            pen.line ({ x - 4.0f, y }, { x + 4.0f, y }, traceDim);
            pen.text (column.getX() + 3.0f, y + 3.0f, noteName ((float) note), Face::small, traceDim);
        }
    }

    static void paintTag (PanelState& state, Pen& pen, View& view, juce::Rectangle<float> column, int part)
    {
        using namespace ChoirLayout;
        const juce::Rectangle<float> tag (column.getCentreX() - 0.5f * tagWidth, column.getBottom() - tagBottomMargin - tagHeight, tagWidth, tagHeight);
        const auto family = state.partFamily (part);
        const auto* id = PanelState::partFamilyId (part);
        auto colour = white;
        if (! state.families[(size_t) family].isLoaded)
            colour = amber;
        else if (state.choice (id) == 0)
            colour = paleText; // hereda la familia del preset
        pen.rect (tag.getX(), tag.getY(), tag.getWidth(), tag.getHeight(), dark, 3);
        pen.frame (tag.getX(), tag.getY(), tag.getWidth(), tag.getHeight(), state.isHot (id) ? trace : controlFrame);
        pen.text (tag.getCentreX(), tag.getBottom() - 5.0f, partLetter (part) + "  " + shortFamilyNames[family], Face::small, colour, Anchor::centre);
        addPartFamilyClick (state, view, tag, part);
    }

    //==========================================================================
    void drag (PanelState& state, int part, Axis rail, Point point, View::DragPhase phase)
    {
        if (phase == View::DragPhase::release)
        {
            release (state);
            return;
        }
        if (phase == View::DragPhase::press)
        {
            draggedPart = part;
            sungNote = none;
            dragStart = point;
            movesColour = false;
        }
        const auto note = juce::roundToInt (clamp (rail.valueAt (point.y), rail.firstValue, rail.lastValue));
        if (std::exchange (sungNote, note) != note)
        {
            restingNotes[(size_t) part] = note;
            state.koni.ddspSing (part, note);
        }
        dragColour (state, point);
    }

    void dragColour (PanelState& state, Point point)
    {
        if (! movesColour && std::abs (point.x - dragStart.x) > ChoirLayout::colourDeadZone)
        {
            movesColour = true;
            dragStart.x = point.x;
            morphAtStart = state.value (morphId);
            state.beginGesture (morphId);
        }
        if (movesColour)
            state.set (morphId, clamp01 (morphAtStart + (point.x - dragStart.x) / ChoirLayout::colourDragSpan));
    }

    void release (PanelState& state) // también si la vista se destruye o se oculta con él pulsado
    {
        state.koni.ddspSing (-1, 0);
        if (std::exchange (movesColour, false))
            state.endGesture (morphId);
        draggedPart = none;
    }

    static constexpr const char* morphId = "ddspColorMorph";

    int draggedPart = none;
    int sungNote = none;      // la última enviada en este arrastre
    Point dragStart;          // al mover el color, desde donde se cuenta el arrastre horizontal
    float morphAtStart = 0.0f;
    bool movesColour = false; // el gesto de morphId está abierto
    std::array<int, numParts> restingNotes { { 72, 64, 57, 48 } };
};
} // namespace DdspUi
