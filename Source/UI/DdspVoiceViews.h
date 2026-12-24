// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspPanel.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Vistas de la sección Voice / Instrument: mapa de timbres, resumen de lo elegido y teclado con las tesituras
namespace DdspUi
{
//==============================================================================
// Mapa de timbres: una isla por registro, con sus intérpretes y los tres puntos por los que pasa Character
struct TimbreIsland
{
    std::vector<Point> performers;
    Point typical, average, generic; // Character 0, 1 y 2
    float y = 0.0f, left = 0.0f, right = 0.0f;

    Point at (float character) const { return character <= 1.0f ? lerp (typical, average, character) : lerp (average, generic, character - 1.0f); }

    float characterAt (Point point) const // el del punto del camino más cercano
    {
        const auto first = amountAlong (point, typical, average);
        const auto second = amountAlong (point, average, generic);
        const auto isOnFirst = point.getDistanceFrom (at (first)) <= point.getDistanceFrom (lerp (average, generic, second));
        return isOnFirst ? first : 1.0f + second;
    }

    juce::Rectangle<float> bounds() const { return { left, y - 15.0f, right - left, 30.0f }; }
};

class TimbreMap
{
public:
    TimbreMap (const FamilyInfo& info, int family, float width, float height)
    {
        for (const auto& entry : info.registers)
        {
            axis.firstValue = std::min (axis.firstValue, middleOf (entry));
            axis.lastValue = std::max (axis.lastValue, middleOf (entry));
        }
        axis.firstValue -= 10.0f;
        axis.lastValue += 10.0f;
        axis.lastPixel = width - axis.firstPixel;

        const auto count = (int) info.registers.size();
        const auto spacing = std::min (48.0f, (height - 92.0f) / (float) std::max (1, count - 1));
        for (int index = 0; index < count; ++index)
            islands.push_back (makeIsland (info.registers[(size_t) index], index, family, 46.0f + (float) index * spacing, width));
    }

    Axis axis { 200.0f, 0.0f, 30.0f, 0.0f }; // nota del centro de la tesitura -> x
    std::vector<TimbreIsland> islands;

private:
    static float middleOf (const RegisterInfo& entry) { return 0.5f * (entry.lowNote + entry.highNote); }

    TimbreIsland makeIsland (const RegisterInfo& entry, int index, int family, float y, float width) const
    {
        TimbreIsland island;
        island.y = y;
        const auto count = std::max (1, entry.performers);
        const auto spacing = std::min (21.0f, 250.0f / (float) count);
        const auto firstX = axis.pixelOf (middleOf (entry)) - 0.5f * (float) (count - 1) * spacing;
        for (int performer = 0; performer < count; ++performer) // su sitio dentro de la isla es ilustrativo
        {
            const auto shiftX = 6.0f * (hash ((float) performer * 3.1f + (float) (index * 7 + family)) - 0.5f);
            const auto shiftY = 10.0f * (hash ((float) performer * 7.7f + (float) (index * 3 + family * 2)) - 0.5f);
            island.performers.push_back ({ firstX + (float) performer * spacing + shiftX, y + shiftY });
        }
        for (const auto place : island.performers)
            island.average += place / (float) count;
        island.typical = *std::min_element (island.performers.begin(), island.performers.end(), [&island] (Point a, Point b)
        {
            return a.getDistanceFrom (island.average) < b.getDistanceFrom (island.average);
        });
        island.generic = island.average + Point ((hash ((float) index * 9.1f + (float) family) - 0.5f) * 22.0f, -7.0f);
        island.left = island.performers.front().x - 18.0f;
        island.right = island.performers.back().x + 18.0f;
        keepInside (island, width);
        return island;
    }

    static void keepInside (TimbreIsland& island, float width)
    {
        constexpr float margin = 4.0f;
        const auto shift = std::max (0.0f, margin - island.left) + std::min (0.0f, width - margin - island.right);
        for (auto* place : { &island.typical, &island.average, &island.generic })
            place->x += shift;
        for (auto& place : island.performers)
            place.x += shift;
        island.left += shift;
        island.right += shift;
    }
};

enum class IslandRole { other, main, second }; // el registro elegido y el de la mezcla

inline void paintIsland (const PanelState& state, Pen& pen, const TimbreIsland& island, const juce::String& name, IslandRole role)
{
    const auto isMain = role == IslandRole::main, isSecond = role == IslandRole::second;
    const auto area = island.bounds();
    auto frameColour = traceFaint, nameColour = traceDim;
    if (isMain)
        frameColour = nameColour = trace;
    else if (isSecond)
    {
        frameColour = traceDim;
        nameColour = paleText;
    }
    pen.rect (area.getX(), area.getY(), area.getWidth(), area.getHeight(), trace.withAlpha (isMain ? 0.09f : 0.03f), 15);
    pen.frame (area.getX(), area.getY(), area.getWidth(), area.getHeight(), frameColour, 15, isMain ? 1.4f : 0.8f);
    pen.text (island.left + 2, island.y - 18, name.toUpperCase(), Face::small, nameColour);

    for (size_t index = 0; index < island.performers.size(); ++index)
    {
        auto colour = Colour (0xff3f6d80).withAlpha (0.5f);
        if (isMain || isSecond)
            colour = layerColours[index % std::size (layerColours)].withAlpha (isMain ? 0.75f : 0.45f);
        pen.dot (island.performers[index], 5.0f, colour);
    }
    if (role == IslandRole::other)
        return;

    auto pathColour = traceDim;
    if (isMain)
        pathColour = state.isHot ("ddspCharacter") ? white : trace;
    pen.dashedPolyline ({ island.typical, island.average, island.generic }, pathColour);
    pen.ring (island.typical, 8.5f, white, 1.2f);
    const auto centre = island.average, corner = island.generic;
    pen.line (centre - Point (5, 0), centre + Point (5, 0), white, 1.6f);
    pen.line (centre - Point (0, 5), centre + Point (0, 5), white, 1.6f);
    pen.stroke (Pen::pathOf ({ corner - Point (0, 5), corner + Point (5, 0), corner + Point (0, 5), corner - Point (5, 0) }, true), white, 1.3f);
    if (isSecond)
        pen.dot (island.at (state.value ("ddspCharacter")), 4, paleText);
}

inline void chooseRegister (PanelState& state, int index, bool asSecond)
{
    if (! asSecond)
    {
        state.choose ("ddspRegister", (float) index);
        return;
    }
    state.choose ("ddspRegisterB", (float) index);
    if (state.blendObstacle().isEmpty() && state.value ("ddspRegBlend") == 0.0f)
        state.choose ("ddspRegBlend", 0.5f);
}

inline void paintBlend (PanelState& state, Pen& pen, View& view, Point from, Point to)
{
    const auto amount = state.value ("ddspRegBlend");
    const auto place = lerp (from, to, amount);
    pen.polyline ({ from, to }, trace, state.isHot ("ddspRegBlend") ? 2.4f : 1.4f, true);
    view.tag (pen, place.x + 10, place.y + 4, percent (amount), "ddspRegBlend");
    view.handle (pen, place, "ddspRegBlend", nullptr, [&state, from, to] (Point point) { state.set ("ddspRegBlend", amountAlong (point, from, to)); });
}

inline void paintTimbreMap (PanelState& state, Pen& pen, View& view, float width, float height)
{
    const TimbreMap map (state.family(), state.familyIndex(), width, height);
    for (auto note = 12 * (int) std::ceil (map.axis.firstValue / 12.0f); (float) note <= map.axis.lastValue; note += 12)
    {
        const auto x = map.axis.pixelOf ((float) note);
        pen.line ({ x, 24 }, { x, height - 32 }, gridLine);
        pen.text (x, height - 23, noteName ((float) note), Face::small, traceDim, Anchor::centre);
    }
    pen.text (8, 14, dotted ("TIMBRE MAP ~ click = Register ~ Shift+click = B"), Face::mono, trace);
    pen.text (8, height - 12, "x: centre of the trained range. o typical, + average, diamond generic", Face::small);
    pen.text (8, height - 3, "dots: training performers, anonymous; their layout is illustrative", Face::small);

    const auto main = state.registerIndex(), second = state.registerIndex ("ddspRegisterB");
    for (int index = 0; index < (int) map.islands.size(); ++index)
    {
        const auto& island = map.islands[(size_t) index];
        auto role = IslandRole::other;
        if (index == main && ! state.isAutoRegister())
            role = IslandRole::main;
        else if (index == second && state.isBlending())
            role = IslandRole::second;
        paintIsland (state, pen, island, state.family().registers[(size_t) index].name, role);
        view.clickArea ({ island.left, island.y - 26, island.right - island.left, 41 }, [&state, index] (bool isShiftDown) { chooseRegister (state, index, isShiftDown); });
    }
    if (state.isAutoRegister())
        return;

    const auto character = state.value ("ddspCharacter");
    const auto& island = map.islands[(size_t) main];
    const auto place = island.at (character);
    if (state.isBlending())
        paintBlend (state, pen, view, place, map.islands[(size_t) second].at (character));
    else if (state.value ("ddspRegBlend") > 0.0f)
        view.tag (pen, width - 8, 30, "blend off: " + state.blendObstacle(), "ddspRegBlend", Anchor::right);

    const Point handleOffset (0.0f, 13.0f); // bajo el punto, para no taparlo
    pen.dot (place, state.isHot ("ddspCharacter") ? 7.0f : 5.5f, white, true);
    view.handle (pen, place + handleOffset, "ddspCharacter", nullptr, [&state, island, handleOffset] (Point point)
    {
        state.set ("ddspCharacter", island.characterAt (point - handleOffset));
    });
}

//==============================================================================
struct CharacterText
{
    juce::String name, meaning;
};

inline CharacterText describeCharacter (float character)
{
    if (character < 0.02f)
        return { "Typical", "medoid: one real performer" };
    if (std::abs (character - 1.0f) < 0.02f)
        return { "Average", "centroid: mean of the register" };
    if (character > 1.98f)
        return { "Generic", "learned type vector" };
    return { number (character, 2), "interpolated vectors (EXP)" };
}

inline TextLine describeRegister (const PanelState& state)
{
    const auto& info = state.family();
    if (! state.isAutoRegister())
    {
        const auto& chosen = state.mainRegister();
        return { "REGISTER  " + chosen.name + " ~ " + juce::String (chosen.performers) + (chosen.performers == 1 ? " performer" : " performers") + " (anonymous)", trace };
    }
    juce::StringArray split;
    for (int index = 0; index < (int) info.autoOrder.size(); ++index)
        split.add (shortRegisterName (info.registers[(size_t) info.autoOrder[(size_t) index]].name) + " " + autoSpanText (info, index));
    return { "AUTO      " + (split.isEmpty() ? juce::String ("needs a model") : split.joinIntoString (" ~ ")), white };
}

inline juce::String describeRange (const PanelState& state)
{
    if (state.isAutoRegister())
        return "RANGE     " + percent (state.family().autoFit) + " of the split is inside the trained range";
    const auto [low, high] = state.trainedRange();
    return "RANGE     " + number (hertz (low), 0) + "-" + number (hertz (high), 0) + " Hz ~ " + noteName (low) + " to " + noteName (high) + " (trained)";
}

inline TextLine describeBlend (const PanelState& state)
{
    const auto amount = state.value ("ddspRegBlend");
    const auto obstacle = state.blendObstacle();
    const auto colour = obstacle.isNotEmpty() && amount > 0.0f ? amber : traceDim;
    if (state.isAutoRegister())
        return { "BLEND     off: auto by pitch", colour };
    if (amount == 0.0f)
        return { "BLEND     off", colour };
    if (obstacle.isNotEmpty())
        return { "BLEND     not allowed: " + obstacle, colour };
    return { "BLEND     " + percent (amount) + " toward " + state.secondRegister().name, colour };
}

inline void paintVoiceSummary (PanelState& state, Pen& pen, View&, float, float)
{
    const auto character = describeCharacter (state.value ("ddspCharacter"));
    const TextLine lines[] = { describeRegister (state),
                               { "CHARACTER " + character.name + " = " + character.meaning, white },
                               { describeRange (state), trace },
                               describeBlend (state),
                               { "VECTOR    8 values; switching Character is instant", traceDim } };
    auto face = state.isAutoRegister() ? Face::small : Face::mono; // el reparto de Auto es largo
    auto y = 18.0f;
    for (const auto& line : lines)
    {
        pen.text (8, y, dotted (line.text), face, line.colour);
        face = Face::mono;
        y += 17.0f;
    }
}

//==============================================================================
// Teclado con las tesituras. De arriba abajo: una fila por registro con su rango entrenado; las franjas con nombre (Auto by pitch:
// una octava por registro, la primera y la última hasta el borde; sin Auto, la tesitura de lo que se toca); las teclas, y las
// notas pulsadas. Se resalta el registro que suena de verdad (Monitor::reg): el motor lo elige al empezar la nota y lo mantiene
class RangeKeyboard
{
public:
    RangeKeyboard (const PanelState& panelState, Pen& target, float totalWidth)
        : state (panelState), pen (target), width (totalWidth), whiteWidth (totalWidth / (float) whiteKeysBefore (highest + 1)),
          isSplit (state.isAutoRegister() && ! state.family().autoOrder.empty()), trained (state.trainedRange())
    {
        const auto& live = state.liveMonitor();
        if (state.isPlaying() && live.family.load() == state.familyIndex())
            sounding = live.reg.load();
        const auto rows = (float) state.family().registers.size();
        bandTop = rows * rowSpacing + 2.0f;
        keysTop = bandTop + bandHeight + 2.0f;
    }

    void paint()
    {
        const auto notes = placeHeldNotes();
        paintRegisters();
        {
            const Skin::ScreenScope screenColours; // franjas y teclas llevan su fondo oscuro; el resto va sobre la placa
            pen.rect (0, bandTop, width, bandHeight, dark, 2);
            if (isSplit)
                paintSplitBands();
            else
                paintTrainedBand();
            paintKeys();
        }
        for (const auto& note : notes)
            paintNoteName (note);
    }

private:
    static constexpr int lowest = 28, highest = 96;
    static constexpr float rowSpacing = 4.5f, bandHeight = 13.0f, whiteHeight = 50.0f, blackHeight = 30.0f;
    enum Guard { guardOff, guardWarn, guardFold };
    enum class Held { no, inRange, outOfRange };

    struct PlacedNote
    {
        PanelState::HeldNote held;
        int shownNote;       // con Fold, la octava en la que suena
        float outsideBy;     // semitonos fuera de la tesitura; 0, dentro
        juce::String prefix; // parte y registro
    };

    static bool isBlack (int note) { return juce::MidiMessage::isMidiNoteBlack (note); }

    static int whiteKeysBefore (int note)
    {
        int count = 0;
        for (int key = lowest; key < note; ++key)
            count += isBlack (key) ? 0 : 1;
        return count;
    }

    float centreOf (int note) const
    {
        const auto key = juce::jlimit (lowest, highest, note);
        return ((float) whiteKeysBefore (key) + (isBlack (key) ? 0.0f : 0.5f)) * whiteWidth;
    }

    float xOf (float note) const // entre teclas, interpolada
    {
        const auto below = (int) std::floor (clamp (note, (float) lowest, (float) highest));
        return lerp (centreOf (below), centreOf (below + 1), clamp01 (note - (float) below));
    }

    std::pair<float, float> rangeOfRegister (const RegisterInfo& entry) const { return { entry.lowNote, entry.highNote }; }

    static bool isInside (float note, std::pair<float, float> range) { return note >= range.first - 0.5f && note <= range.second + 0.5f; }

    //==========================================================================
    std::vector<PlacedNote> placeHeldNotes()
    {
        const auto guard = state.choice ("ddspRangeGuard");
        std::vector<PlacedNote> placed;
        for (const auto& note : state.heldNotes())
        {
            const auto& registers = state.families[(size_t) note.family].registers;
            const auto& own = registers[(size_t) std::min (note.registerIndex, (int) registers.size() - 1)];
            const auto range = note.part >= 0 || isSplit ? rangeOfRegister (own) : trained;
            const auto isOutside = ! isInside ((float) note.note, range);

            auto outsideBy = 0.0f;
            if (isOutside)
                outsideBy = (float) note.note - ((float) note.note < range.first ? range.first : range.second);
            const auto shownNote = isOutside && guard == guardFold ? foldInto (note.note, range) : note.note;
            heldKeys[(size_t) juce::jlimit (0, 127, shownNote)] = isOutside && guard == guardWarn ? Held::outOfRange : Held::inRange;

            const auto part = note.part >= 0 ? partLetter (note.part) + " " : juce::String();
            placed.push_back ({ note, shownNote, outsideBy, part + (isSplit ? shortRegisterName (own.name) + " " : juce::String()) });
        }
        return placed;
    }

    static int foldInto (int note, std::pair<float, float> range)
    {
        auto folded = note;
        while ((float) folded < range.first - 0.5f)
            folded += 12;
        while ((float) folded > range.second + 0.5f)
            folded -= 12;
        return folded;
    }

    //==========================================================================
    void paintRegisters()
    {
        const auto& registers = state.family().registers;
        for (int index = 0; index < (int) registers.size(); ++index)
        {
            const auto& entry = registers[(size_t) index];
            const auto y = (float) index * rowSpacing;
            const auto left = xOf (entry.lowNote), right = xOf (entry.highNote);
            const auto colour = registerColour (index);
            pen.rect (left, y, right - left, 4, colour, 2);

            const auto nameWidth = Pen::width (entry.name, Face::small); // a la derecha; las impares, a la izquierda si caben
            const auto isNameOnLeft = right + 8 + nameWidth > width || (index % 2 == 1 && left - 10 - nameWidth > 0);
            pen.text (isNameOnLeft ? left - 5 : right + 5, y + 5, entry.name, Face::small, colour, isNameOnLeft ? Anchor::right : Anchor::left);
        }
    }

    Colour registerColour (int index) const
    {
        if (sounding == index)
            return white;
        const auto isReady = sounding == none && (isSplit || index == state.registerIndex());
        return isReady ? trace : traceDim.withAlpha (0.6f);
    }

    //==========================================================================
    void paintBand (float left, float right, Colour colour, bool isSounding, const juce::String& name) // la que suena, con letra oscura
    {
        pen.rect (left, bandTop, right - left, bandHeight, colour.withAlpha (isSounding ? 0.9f : 0.3f), 2);
        if (isSounding)
            pen.frame (left + 0.5f, bandTop + 0.5f, right - left - 1, bandHeight - 1, white, 2, 1.2f);
        pen.text (0.5f * (left + right), bandTop + bandHeight - 3.4f, name, Face::button, isSounding ? dark : white, Anchor::centre);
    }

    static juce::String longestThatFits (float room, std::initializer_list<juce::String> names) // si no cabe ninguno, el último
    {
        for (const auto& name : names)
            if (Pen::width (name, Face::button) <= room)
                return name;
        return *(names.end() - 1);
    }

    void paintSplitBands()
    {
        constexpr float textMargin = 6.0f, narrowest = 6.0f;
        const auto& info = state.family();
        const auto count = (int) info.autoOrder.size();
        for (int index = 0; index < count; ++index)
        {
            const auto firstNote = 12.0f * (float) (info.autoOctave + index + 1) - 0.5f;
            const auto left = xOf (index == 0 ? (float) lowest : firstNote) + 1;
            const auto right = xOf (index == count - 1 ? (float) highest : firstNote + 12.0f) - 1;
            if (right - left < narrowest)
                continue;
            const auto registerIndex = info.autoOrder[(size_t) index];
            const auto& name = info.registers[(size_t) registerIndex].name;
            const auto text = longestThatFits (right - left - textMargin, { name + " " + autoSpanText (info, index), name, shortRegisterName (name) });
            paintBand (left, right, bandColours[(size_t) index % bandColours.size()], sounding == registerIndex, text);
        }
    }

    void paintTrainedBand()
    {
        const auto name = state.isBlending() ? juce::String ("Mix") : state.mainRegister().name;
        const auto full = dotted (name + " ~ trained " + noteName (trained.first) + "-" + noteName (trained.second));
        const auto left = xOf (trained.first), right = xOf (trained.second);
        paintBand (left, right, bandColours[1], sounding != none, longestThatFits (right - left - 6, { full, name }));
    }

    //==========================================================================
    Colour keyColour (int note) const
    {
        const auto held = heldKeys[(size_t) note];
        if (held != Held::no)
            return held == Held::outOfRange ? amber : white;
        const auto range = isSplit ? rangeOfRegister (state.family().registers[(size_t) state.autoRegister ((float) note)]) : trained;
        const auto isTrained = isInside ((float) note, range);
        if (isBlack (note))
            return Colour (isTrained ? 0xff1f5a72 : 0xff15181c);
        return Colour (isTrained ? 0xffa9dff4 : 0xffc9cfd6);
    }

    void paintKeys()
    {
        for (int note = lowest; note <= highest; ++note)
            if (! isBlack (note))
                paintWhiteKey (note);
        for (int note = lowest; note <= highest; ++note)
            if (isBlack (note))
                paintBlackKey (note);
        if (isSplit)
            return;
        for (const auto edge : { trained.first, trained.second })
            pen.dashedLine ({ xOf (edge), keysTop - 2 }, { xOf (edge), keysTop + whiteHeight + 2 }, white, 1.2f, 3, 2);
    }

    void paintWhiteKey (int note)
    {
        const auto centre = centreOf (note);
        const auto held = heldKeys[(size_t) note];
        pen.rect (centre - 0.5f * whiteWidth, keysTop, whiteWidth - 1, whiteHeight, keyColour (note), 2);
        if (held != Held::no)
            pen.dot ({ centre, keysTop + 41 }, 3.2f, Colour (held == Held::outOfRange ? 0xff5a3600 : 0xff2f86b0));
        else if (note % 12 == 0)
            pen.text (centre, keysTop + 47, noteName ((float) note), Face::small, Colour (0xff3c4550), Anchor::centre);
    }

    void paintBlackKey (int note)
    {
        constexpr float edge = 0.7f;
        const auto keyWidth = 0.6f * whiteWidth;
        const auto left = centreOf (note) - 0.5f * keyWidth;
        pen.rect (left, keysTop, keyWidth, blackHeight, Colour (0xff050607), 1.5f);
        pen.rect (left + edge, keysTop, keyWidth - 2.0f * edge, blackHeight - edge, keyColour (note), 1.5f);
    }

    void paintNoteName (const PlacedNote& note)
    {
        const auto guard = state.choice ("ddspRangeGuard");
        const auto x = centreOf (note.shownNote);
        auto text = note.prefix + noteName ((float) note.held.note);
        auto colour = brightText;
        if (note.outsideBy != 0.0f && guard == guardWarn)
        {
            text << (note.outsideBy > 0 ? " +" : " ") << number (note.outsideBy) << " st";
            colour = amber;
        }
        if (note.outsideBy != 0.0f && guard == guardFold)
        {
            text << "->" << noteName ((float) note.shownNote);
            colour = amber;
            const auto y = keysTop + 53.5f;
            pen.dashedLine ({ centreOf (note.held.note), y }, { x, y }, amber, 1.3f, 3, 2);
        }
        pen.text (x, keysTop + 62, text, Face::mono, colour, Anchor::centre);
    }

    static constexpr int none = -1;
    static inline const std::array<Colour, 4> bandColours { Colour (0xffe0a040), Colour (0xff5cc07a), Colour (0xff5aa0e0), Colour (0xffc070d0) };

    const PanelState& state;
    Pen& pen;
    const float width, whiteWidth;
    const bool isSplit; // Auto by pitch con modelo
    const std::pair<float, float> trained;
    int sounding = none; // el registro que suena
    float bandTop = 0.0f, keysTop = 0.0f;
    std::array<Held, 128> heldKeys {};
};

inline void paintRangeKeyboard (PanelState& state, Pen& pen, View&, float width, float) { RangeKeyboard (state, pen, width).paint(); }
} // namespace DdspUi
