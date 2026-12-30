// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspPanel.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Vistas de la sección Articulation: carta de colores (vocales o técnicas), lo que cambia con el color, Morph en el tiempo,
// técnicas de la voz, excitador y Effort
namespace DdspUi
{
inline void paintColourSummary (PanelState& state, Pen& pen, View&, float, float)
{
    if (state.isLyrics())
    {
        const auto singing = state.sungSyllable();
        const auto now = singing == DdspEngine::noSyllable ? juce::String ("play a note") : "now " + Ddsp::Lyrics::nameOf (state.lyrics.at (singing));
        pen.text (0, 16, dotted ("Lyrics ~ " + now), Face::mono, trace);
        return;
    }
    if (state.isSolfege())
    {
        const auto name = state.sungName();
        pen.text (0, 16, dotted (state.valueText ("ddspSolfege") + " ~ " + (name.isEmpty() ? juce::String ("play a note") : "now " + name)), Face::mono, trace);
        return;
    }
    const auto name = state.consonantName();
    const auto consonant = name.isEmpty() ? juce::String() : " ~ consonant " + name;
    if (state.isVowelPerKey())
    {
        const auto vowel = state.sungVowel();
        const auto now = vowel == DdspEngine::noVowel ? juce::String ("play a note") : "now " + state.family().colours[vowel];
        pen.text (0, 16, dotted ("random vowel ~ " + now + consonant), Face::mono, trace);
        return;
    }
    const auto group = state.familyIndex() == voicesFamily ? "vowel " : "technique ";
    pen.text (0, 16, dotted (group + state.colourName ("ddspColorFrom") + " -> " + state.colourName ("ddspColorTo") + "  " + percent (state.morphNow()) + consonant), Face::mono, trace);
}

//==============================================================================
// Carta de colores: cada uno en su sitio, From y To unidos y el Morph entre ellos
inline std::vector<Point> paintVowelChart (Pen& pen, int count, float width, float height) // devuelve el sitio de cada vocal
{
    const auto xOf = [width] (float f2) { return 34.0f + (width - 50.0f) * std::log (3000.0f / f2) / std::log (5.0f); };
    const auto yOf = [height] (float f1) { return 30.0f + (height - 64.0f) * std::log (f1 / 250.0f) / std::log (4.0f); };
    for (const auto f2 : { 2500.0f, 1500.0f, 1000.0f, 700.0f })
    {
        const auto name = f2 >= 1000.0f ? number (f2 / 1000.0f) + "k" : number (f2, 0);
        pen.line ({ xOf (f2), 24 }, { xOf (f2), height - 28 }, gridLine);
        pen.text (xOf (f2), height - 18, name, Face::small, traceDim, Anchor::centre);
    }
    for (const auto f1 : { 300.0f, 500.0f, 800.0f })
    {
        pen.line ({ 28, yOf (f1) }, { width - 10, yOf (f1) }, gridLine);
        pen.text (5, yOf (f1) + 3, number (f1, 0), Face::small);
    }
    pen.text (8, 14, dotted ("VOWEL CHART ~ F1 x F2"), Face::mono, trace);
    pen.text (width - 8, height - 5, "F2 across, F1 down: typical, illustrative", Face::small, traceDim, Anchor::right);

    std::vector<Point> places;
    for (int index = 0; index < count; ++index)
        places.push_back ({ xOf (vowels[index].f2), yOf (vowels[index].f1) });
    if (count >= 5) // i, e, a, o, u: el contorno
        pen.dashedPolyline ({ places[2], places[1], places[0], places[3], places[4], places[2] }, traceFaint, 1.2f, 4, 3);
    return places;
}

inline Point techniqueSpot (int family, int index) // 0..1 en la carta, ilustrativo
{
    static const std::vector<Point> spots[numFamilies] = {
        {},
        { { 0.5f, 0.16f }, { 0.5f, 0.5f }, { 0.1f, 0.3f }, { 0.9f, 0.3f }, { 0.2f, 0.84f }, { 0.8f, 0.84f } },
        { { 0.1f, 0.22f }, { 0.4f, 0.55f }, { 0.62f, 0.8f }, { 0.9f, 0.42f }, { 0.14f, 0.8f } },
        { { 0.2f, 0.45f }, { 0.8f, 0.45f } },
        { { 0.15f, 0.3f }, { 0.85f, 0.3f }, { 0.5f, 0.8f } } };
    const auto& known = spots[family];
    return juce::isPositiveAndBelow (index, (int) known.size()) ? known[(size_t) index] : Point (0.5f, 0.5f);
}

inline std::vector<Point> paintTechniqueChart (Pen& pen, int family, int count, float width, float height)
{
    struct AxisNames
    {
        const char *left, *middle, *right;
    };
    static constexpr AxisNames axisNames[numFamilies] = { { "", "", "" },
                                                          { "fingerboard", "bow contact", "bridge" },
                                                          { "open", "mute closure", "closed" },
                                                          { "sustained", "articulation", "short" },
                                                          { "sustained", "articulation", "short" } };
    const auto& names = axisNames[family];
    pen.text (8, 14, dotted ("TECHNIQUE ~ declared by the model"), Face::mono, trace);
    pen.arrow (30, height - 27, width - 16, guideLine);
    pen.text (30, height - 16, names.left, Face::small);
    pen.text (0.5f * width, height - 16, names.middle, Face::small, traceDim, Anchor::centre);
    pen.text (width - 16, height - 16, names.right, Face::small, traceDim, Anchor::right);
    pen.text (width - 8, height - 4, "positions illustrative", Face::small, traceDim, Anchor::right);

    std::vector<Point> places;
    for (int index = 0; index < count; ++index)
    {
        const auto spot = techniqueSpot (family, index);
        places.push_back ({ lerp (30, width - 34, spot.x), lerp (36, height - 58, spot.y) });
    }
    return places;
}

inline void paintMorphModulation (const PanelState& state, Pen& pen, View& view, Point from, Point to) // hasta dónde llega
{
    constexpr int lfo = 1;
    const auto source = state.choice ("ddspColorModSrc");
    const auto depth = state.value ("ddspColorModDepth");
    if (source == 0 || depth == 0.0f)
        return;
    const auto isLfo = source == lfo; // va a los dos lados; las demás, a uno
    const auto isHot = state.isAnyHot ({ "ddspColorModDepth", "ddspColorModRate" });
    const auto morph = state.value ("ddspColorMorph");
    const auto start = lerp (from, to, clamp01 (isLfo ? morph - std::abs (depth) : morph));
    const auto end = lerp (from, to, clamp01 (isLfo ? morph + std::abs (depth) : morph + depth));

    auto colour = amber;
    if (isLfo)
        colour = isHot ? white : trace;
    pen.stroke (Pen::pathOf ({ start, end }), colour.withAlpha (isHot ? 0.4f : 0.25f), 9);
    const auto amount = isLfo ? " +/-" + percent (std::abs (depth)) : " " + percent (depth);
    view.tag (pen, 0.5f * (start.x + end.x), std::max (start.y, end.y) + 34, state.valueText ("ddspColorModSrc") + amount, "ddspColorModDepth", Anchor::centre);
}

inline void paintKeyTrack (const PanelState& state, Pen& pen, View& view, Point current, Point firstColour) // las agudas tiran hacia el primer color
{
    const auto amount = state.value ("ddspColorKeyTrack");
    if (amount == 0.0f)
        return;
    const auto [low, high] = state.trainedRange();
    const auto note = midiOf (std::max (16.0f, state.monitor().f0.load()));
    const auto pull = clamp01 (amount * (note - 0.5f * (low + high)) / 12.0f);
    if (pull <= 0.02f)
        return;
    const auto place = lerp (current, firstColour, pull);
    pen.dashedLine (current, place, amber, 1.3f, 2, 2);
    view.tag (pen, place.x - 4, place.y + 14, "key track " + noteName (note), "ddspColorKeyTrack", Anchor::right);
}

inline void paintColourSpot (PanelState& state, Pen& pen, View& view, Point place, int index, bool isFrom, bool isTo, float width)
{
    const auto isUsed = isFrom || isTo;
    const auto radius = isUsed ? 9.0f : 7.0f;
    const auto colour = isFrom ? white : trace;
    const auto& name = state.family().colours[index];
    pen.dot (place, radius, dark, true);
    pen.ring (place, radius, colour, isUsed ? 1.8f : 1.0f);
    if (state.familyIndex() == voicesFamily)
    {
        pen.text (place.x, place.y + 3.7f, name, Face::mono, colour, Anchor::centre);
    }
    else
    {
        pen.dot (place, 2.5f, colour);
        pen.text (place.x, place.y + 21, name, Face::small, colour, Anchor::centre);
    }
    if (isUsed)
    {
        const auto isOnRight = place.x > 0.5f * width;
        pen.text (place.x + (isOnRight ? -13 : 13), place.y - 9, isFrom ? "FROM" : "TO", Face::small, colour, isOnRight ? Anchor::right : Anchor::left);
    }
    view.clickArea (juce::Rectangle<float> (26, 26).withCentre (place), [&state, index] (bool isShiftDown)
    {
        state.choose (isShiftDown ? "ddspColorTo" : "ddspColorFrom", (float) index);
    });
}

inline void paintColourChart (PanelState& state, Pen& pen, View& view, float width, float height)
{
    const auto count = state.family().colours.size();
    const auto places = state.familyIndex() == voicesFamily ? paintVowelChart (pen, count, width, height)
                                                            : paintTechniqueChart (pen, state.familyIndex(), count, width, height);
    if (state.isVowelPerKey())
    {
        for (int index = 0; index < count; ++index)
            paintColourSpot (state, pen, view, places[(size_t) index], index, false, false, width);
        if (const auto vowel = state.sungVowel(); vowel != DdspEngine::noVowel)
            pen.ring (places[(size_t) vowel], 12.0f, amber, 2.2f);
        return;
    }
    const auto fromIndex = std::min (state.choice ("ddspColorFrom"), count - 1);
    const auto toIndex = std::min (state.choice ("ddspColorTo"), count - 1);
    const auto from = places[(size_t) fromIndex], to = places[(size_t) toIndex];
    const auto current = lerp (from, to, clamp01 (state.morphNow()));

    pen.polyline ({ from, to }, trace.withAlpha (state.isInert ("ddspColorTo") ? 0.35f : 1.0f), 1.4f, true);
    paintMorphModulation (state, pen, view, from, to);
    paintKeyTrack (state, pen, view, current, places[0]);
    if (state.isEnsembleOn() && state.value ("ddspEnsColorSpread") > 0.0f)
    {
        const auto& sound = state.monitor();
        for (int index = 0; index < std::min (8, sound.layers.load()); ++index)
            pen.dot (lerp (from, to, clamp01 (state.morphNow() + sound.layer[(size_t) index].color.load())), 2.4f, layerColours[index % 7]);
    }
    for (int index = 0; index < count; ++index)
        paintColourSpot (state, pen, view, places[(size_t) index], index, index == fromIndex, index == toIndex, width);

    pen.dot (current, state.isHot ("ddspColorMorph") ? 7.0f : 5.0f, white, true);
    view.handle (pen, lerp (from, to, clamp01 (state.value ("ddspColorMorph"))), "ddspColorMorph", nullptr, [&state, from, to] (Point point)
    {
        state.set ("ddspColorMorph", amountAlong (point, from, to));
    });
}

//==============================================================================
// Lo que cambia con el color, ilustrativo: la boca, el punto de contacto del arco, la sordina o la forma de la nota
using ColourWeights = std::array<float, 6>;

inline void paintMouth (Pen& pen, const ColourWeights& weights, const juce::String& sungName, float width, float height)
{
    auto mouthWidth = 0.0f, mouthOpening = 0.0f;
    for (size_t index = 0; index < weights.size(); ++index)
    {
        mouthWidth += weights[index] * vowels[index].mouthWidth;
        mouthOpening += weights[index] * vowels[index].mouthOpening;
    }
    constexpr float widestRounded = 24.0f, widestOpening = 30.0f;
    pen.text (8, 14, "MOUTH (illustrative)", Face::small);
    pen.lips ({ 0.5f * width, 0.5f * height + 4 }, mouthWidth, mouthOpening, trace, 1.25f, true);
    pen.text (width - 8, 22, sungName, Face::title, amber, Anchor::right);
    pen.text (8, height - 7, "jaw " + percent (mouthOpening / widestOpening), Face::small);
    pen.text (width - 8, height - 7, mouthWidth < widestRounded ? "lips rounded" : "lips spread", Face::small, traceDim, Anchor::right);
}

inline float bowContact (const ColourWeights& weights) // 0, sobre el diapasón; 1, junto al puente
{
    constexpr size_t sulTasto = 2, sulPonticello = 3;
    auto contact = 0.0f;
    for (size_t index = 0; index < weights.size(); ++index)
    {
        auto place = 0.5f;
        if (index == sulTasto)
            place = 0.12f;
        else if (index == sulPonticello)
            place = 0.9f;
        contact += weights[index] * place;
    }
    return contact;
}

inline void paintBow (Pen& pen, const ColourWeights& weights, float width, float height)
{
    const auto y = 0.5f * height + 4;
    const auto x = lerp (64, width - 30, bowContact (weights));
    pen.text (8, 14, "BOW CONTACT (illustrative)", Face::small);
    pen.rect (8, y - 9, 46, 18, Colour (0xff13262f), 2);
    pen.frame (8, y - 9, 46, 18, traceDim);
    pen.text (31, y + 21, "fingerbd.", Face::small, traceDim, Anchor::centre);
    pen.line ({ 8, y }, { width - 16, y }, trace, 1.4f);
    pen.stroke (Pen::pathOf ({ { width - 22, y + 12 }, { width - 16, y }, { width - 10, y + 12 } }, true), trace, 1);
    pen.rect (x - 3, 22, 6, height - 44, noiseColour.withAlpha (0.3f), 2);
    pen.frame (x - 3, 22, 6, height - 44, white, 2);
}

inline float muteAmount (const ColourWeights& weights) { return weights[1] + weights[2] + weights[3]; } // straight, cup y stopped

inline void paintBell (Pen& pen, const ColourWeights& weights, float width, float height)
{
    const auto y = 0.5f * height + 2, right = width - 12;
    pen.text (8, 14, "MUTE IN THE BELL (illustrative)", Face::small);
    for (const auto side : { -1.0f, 1.0f })
    {
        juce::Path wall;
        wall.startNewSubPath (10, y + 4 * side);
        wall.lineTo (right - 60, y + 6 * side);
        wall.quadraticTo (right - 20, y + 10 * side, right, y + 32 * side);
        pen.stroke (wall, trace, 1.4f);
    }
    const auto inserted = clamp01 (muteAmount (weights));
    if (inserted <= 0.02f)
        return;
    const auto x = right - 6 - 40 * inserted;
    const auto mute = Pen::pathOf ({ { x, y - 5 }, { x + 46, y - 22 }, { x + 46, y + 22 }, { x, y + 5 } }, true);
    pen.fill (mute, trace.withAlpha (0.15f + 0.3f * inserted));
    pen.stroke (mute, white, 1.2f);
}

inline void paintNoteShape (Pen& pen, const ColourWeights& weights, float width, float height)
{
    constexpr float attack = 0.06f, release = 0.08f; // de 0 a 1, el ancho del dibujo
    const auto length = lerp (1.0f, 0.28f, weights[1]); // staccato
    const auto baseline = height - 22, tallest = height - 48;
    const auto levelAt = [length] (float time)
    {
        if (time < attack)
            return time / attack;
        if (time < length)
            return 1.0f - 0.15f * time / length;
        return clamp01 (0.85f - (time - length) / release);
    };
    std::vector<Point> shape;
    for (int step = 0; step <= 100; ++step)
    {
        const auto time = (float) step / 100.0f;
        shape.push_back ({ lerp (12, width - 12, time), baseline - tallest * levelAt (time) });
    }
    pen.text (8, 14, "NOTE SHAPE (illustrative)", Face::small);
    pen.line ({ 12, baseline }, { width - 12, baseline }, traceFaint);
    pen.polyline (shape, trace, 1.5f, true);

    const auto airDots = juce::roundToInt (40.0f * weights[2]); // breathy
    for (int index = 0; index < airDots; ++index)
    {
        const Point place (lerp (12, width - 12, hash ((float) index * 7.1f) * length), baseline - tallest * hash ((float) index * 3.7f));
        pen.dot (place, 1.1f, noiseColour.withAlpha (0.5f));
    }
}

inline void paintColourObject (PanelState& state, Pen& pen, View&, float width, float height)
{
    enum { voices, strings, brass };
    const auto weights = state.colourWeights();
    switch (state.familyIndex())
    {
        case voices:  paintMouth (pen, weights, state.sungName(), width, height); return;
        case strings: paintBow (pen, weights, width, height); break;
        case brass:   paintBell (pen, weights, width, height); break;
        default:      paintNoteShape (pen, weights, width, height); break;
    }
    const auto heaviest = std::max_element (weights.begin(), weights.end());
    const auto& names = state.family().colours;
    const auto& name = names[std::min ((int) (heaviest - weights.begin()), names.size() - 1)];
    pen.text (width - 8, height - 7, name + " " + percent (*heaviest), Face::small, white, Anchor::right);
}

//==============================================================================
inline void paintMorphScope (PanelState& state, Pen& pen, View&, float width, float height)
{
    constexpr float seconds = 4.0f;
    const Axis levels { 0.0f, 1.0f, height - 8, 20 };
    std::vector<Point> curve;
    for (int step = 0; step <= 160; ++step)
    {
        const auto time = (float) step / 40.0f;
        curve.push_back ({ lerp (6, width - 6, time / seconds), levels.pixelOf (state.morphAt (time)) });
    }
    pen.text (6, 12, dotted ("MORPH OVER TIME ~ 4 s"), Face::small);
    pen.polyline (curve, trace, 1.5f, true);
    if (! state.isPlaying())
        return;
    const auto y = levels.pixelOf (state.morphNow());
    pen.dashedLine ({ 6, y }, { width - 6, y }, white.withAlpha (0.6f), 1, 2, 3);
}

//==============================================================================
// Excitador de la familia: ilustrativo, sigue la técnica y el esfuerzo. valueAt da su valor en una fase del periodo (0..1), con
// ruido de aire entre -1 y 1
struct Exciter
{
    juce::String title, footer;
    std::function<float (float phase, float hiss)> valueAt;
};

inline Exciter glottalFlow (float drive, float belt, float air)
{
    const auto pi = juce::MathConstants<float>::pi;
    const auto normal = 1.0f - belt - air;
    const auto openShare = 0.6f * normal + 0.42f * belt + 0.85f * air;
    const auto closingShare = 0.38f * normal + 0.16f * belt + 0.5f * air;
    const auto peakPhase = openShare * (1.0f - closingShare);
    const auto leak = 0.32f * air;
    return { "GLOTTAL FLOW ~ AIR (illustrative)", "open " + percent (openShare) + " ~ leak " + percent (leak), [=] (float phase, float hiss)
    {
        auto flow = 0.0f;
        if (phase < peakPhase)
            flow = 0.5f * (1.0f - std::cos (pi * phase / peakPhase));
        else if (phase < openShare)
            flow = std::cos (0.5f * pi * (phase - peakPhase) / (openShare * closingShare));
        return leak + (1.0f - leak) * flow * (0.55f + 0.45f * drive) + 0.12f * air * hiss;
    } };
}

inline Exciter bowSlip (float contact)
{
    const auto slip = lerp (0.3f, 0.08f, contact);
    return { "STICK ~ SLIP OF THE BOW (illustrative)", "slip " + percent (slip) + " of the period", [=] (float phase, float)
    {
        const auto stick = 1.0f - slip;
        return 0.1f + 0.8f * (phase < stick ? phase / stick : 1.0f - (phase - stick) / slip);
    } };
}

inline Exciter lipOpening (float drive, float mute)
{
    const auto openShare = 0.55f - 0.3f * drive;
    return { "LIP OPENING (illustrative)", "open " + percent (openShare) + " of the period", [=] (float phase, float)
    {
        const auto opening = phase < openShare ? std::sin (juce::MathConstants<float>::pi * phase / openShare) : 0.0f;
        return opening * opening * (0.5f + 0.45f * drive) * (1.0f - 0.3f * mute);
    } };
}

inline Exciter airJet (float drive, float effort)
{
    return { "AIR JET (illustrative)", "effort " + signedInt (effort), [=] (float phase, float)
    {
        return 0.45f + 0.4f * std::sin (juce::MathConstants<float>::twoPi * phase) * (0.5f + 0.5f * drive);
    } };
}

inline Exciter reedOpening (float drive, float air)
{
    const auto closedShare = 0.05f + 0.4f * drive;
    return { "REED OPENING (illustrative)", "closed " + percent (closedShare), [=] (float phase, float hiss)
    {
        const auto openShare = 1.0f - closedShare;
        const auto opening = phase < openShare ? 0.5f * (1.0f - std::cos (juce::MathConstants<float>::twoPi * phase / openShare)) : 0.0f;
        return opening * (0.6f + 0.4f * drive) + 0.15f * air * hiss;
    } };
}

inline float techniqueWeight (const PanelState& state, int technique)
{
    const auto blend = state.value ("ddspTechBlend");
    const auto first = state.choice ("ddspTechA") == technique ? 1.0f - blend : 0.0f;
    const auto second = state.choice ("ddspTechB") == technique ? blend : 0.0f;
    return first + second;
}

inline Exciter exciterOf (const PanelState& state)
{
    enum { voices, strings, brass, woodwinds, saxophones };
    constexpr int belt = 1, breathy = 2, flute = 0;
    const auto weights = state.colourWeights();
    const auto effort = state.effortNow();
    const auto drive = 0.5f + 0.005f * effort; // 0..1
    switch (state.familyIndex())
    {
        case voices:     return glottalFlow (drive, techniqueWeight (state, belt), techniqueWeight (state, breathy));
        case strings:    return bowSlip (bowContact (weights));
        case brass:      return lipOpening (drive, muteAmount (weights));
        case woodwinds:  return state.registerIndex() == flute ? airJet (drive, effort) : reedOpening (drive, 0.0f);
        case saxophones: return reedOpening (drive, weights[breathy]);
        default:         break;
    }
    return reedOpening (drive, 0.0f);
}

inline void paintExciter (PanelState& state, Pen& pen, View&, float width, float height)
{
    constexpr int numSteps = 240, stepsPerPeriod = 80;
    const auto exciter = exciterOf (state);
    const auto baseline = height - 16, tallest = height - 44;
    std::vector<Point> curve;
    for (int step = 0; step <= numSteps; ++step)
    {
        const auto phase = std::fmod ((float) step / (float) stepsPerPeriod, 1.0f);
        const auto hiss = 2.0f * hash ((float) step * 1.37f) - 1.0f;
        const auto value = clamp (exciter.valueAt (phase, hiss), 0.0f, 1.1f);
        curve.push_back ({ lerp (8, width - 8, (float) step / (float) numSteps), baseline - value * tallest });
    }
    const auto isBelting = state.familyIndex() == voicesFamily && techniqueWeight (state, 1) > 0.35f;
    pen.text (8, 14, dotted (exciter.title), Face::small);
    pen.line ({ 8, baseline }, { width - 8, baseline }, traceFaint);
    pen.polyline (curve, isBelting ? Colour (0xffffd0a0) : trace, 1.6f, true);
    pen.text (width - 8, height - 4, dotted (exciter.footer), Face::small, traceDim, Anchor::right);
}

//==============================================================================
// Rueda de técnicas de la voz: A y B unidas y la mezcla entre ellas
inline void paintTechniqueSpot (PanelState& state, Pen& pen, View& view, Point place, Point centre, int index, bool isA, bool isB)
{
    const auto isUsed = isA || isB;
    auto colour = screenText;
    auto suffix = juce::String();
    if (isA)
    {
        colour = white;
        suffix = " ~ A";
    }
    else if (isB)
    {
        colour = trace;
        suffix = " ~ B";
    }
    pen.dot (place, isUsed ? 8.0f : 6.0f, dark, true);
    pen.ring (place, isUsed ? 8.0f : 6.0f, isA ? white : trace, isUsed ? 1.8f : 1.0f);

    constexpr float aligned = 2.0f; // el nombre va hacia fuera de la rueda
    auto anchor = Anchor::centre;
    auto shiftX = 0.0f, shiftY = 4.0f;
    if (place.x > centre.x + aligned)
    {
        anchor = Anchor::left;
        shiftX = 12.0f;
    }
    else if (place.x < centre.x - aligned)
    {
        anchor = Anchor::right;
        shiftX = -12.0f;
    }
    if (place.y < centre.y - aligned)
        shiftY = -12.0f;
    else if (place.y > centre.y + aligned)
        shiftY = 20.0f;
    pen.text (place.x + shiftX, place.y + shiftY, dotted (state.family().techniques[index] + suffix), Face::small, colour, anchor);
    view.clickArea (juce::Rectangle<float> (26, 26).withCentre (place), [&state, index] (bool isShiftDown)
    {
        state.choose (isShiftDown ? "ddspTechB" : "ddspTechA", (float) index);
    });
}

inline void paintTechniqueWheel (PanelState& state, Pen& pen, View& view, float width, float height)
{
    const auto count = state.family().techniques.size();
    if (count == 0)
    {
        paintExciter (state, pen, view, width, height);
        return;
    }
    const Point centre (0.5f * width, 0.5f * height + 8);
    const auto radius = 0.5f * std::min (width, height) - 58;
    std::vector<Point> places;
    for (int index = 0; index < count; ++index)
        places.push_back (centre.getPointOnCircumference (radius, juce::MathConstants<float>::twoPi * (float) index / (float) count));

    auto outline = places;
    outline.push_back (places.front());
    pen.dashedPolyline (outline, traceFaint, 1.2f, 4, 3);
    for (const auto place : places)
        pen.line (centre, place, gridLine);

    const auto indexA = std::min (state.choice ("ddspTechA"), count - 1), indexB = std::min (state.choice ("ddspTechB"), count - 1);
    const auto from = places[(size_t) indexA], to = places[(size_t) indexB];
    const auto blend = state.value ("ddspTechBlend");
    pen.text (8, 14, dotted ("TECHNIQUE ~ " + juce::String (count) + " learned"), Face::mono, trace);
    pen.polyline ({ from, to }, trace.withAlpha (state.isInert ("ddspTechB") ? 0.35f : 1.0f), 1.4f, true);
    if (const auto onset = state.value ("ddspOnsetTech"); onset > 0.0f)
    {
        const auto place = lerp (from, to, clamp01 (blend + onset));
        pen.ring (place, 3.5f, paleText);
        view.tag (pen, place.x + 8, place.y - 8, "onset " + state.valueText ("ddspOnsetTime"), "ddspOnsetTech");
    }
    if (const auto release = state.value ("ddspReleaseTech"); release > 0.0f)
    {
        const auto place = lerp (from, to, clamp01 (blend + release));
        pen.dot (place, 2.8f, amber);
        view.tag (pen, place.x - 8, place.y + 14, "release", "ddspReleaseTech", Anchor::right);
    }
    for (int index = 0; index < count; ++index)
        paintTechniqueSpot (state, pen, view, places[(size_t) index], centre, index, index == indexA, index == indexB);
    view.handle (pen, lerp (from, to, blend), "ddspTechBlend", nullptr, [&state, from, to] (Point point) { state.set ("ddspTechBlend", amountAlong (point, from, to)); });
}

inline void paintExciterOrManifest (PanelState& state, Pen& pen, View& view, float width, float height) // sin rueda, el excitador ocupa el sitio de esta
{
    if (! state.family().techniques.isEmpty())
    {
        paintExciter (state, pen, view, width, height);
        return;
    }
    static constexpr const char* effortMeaning[numFamilies] = { "", "bow pressure", "lip tension and air", "breath pressure", "breath pressure" };
    const std::pair<const char*, juce::String> rows[] = { { "colour", juce::String (state.family().colours.size()) + " techniques" },
                                                          { "tech", "in the colour group" },
                                                          { "effort", effortMeaning[state.familyIndex()] },
                                                          { "vibrato", "in Pitch: f0 is an input" } };
    pen.text (8, 14, dotted (juce::String ("MANIFEST ~ ") + familyNames[state.familyIndex()]), Face::mono, trace);
    auto y = 34.0f;
    for (const auto& [name, value] : rows)
    {
        pen.text (8, y, name, Face::small);
        pen.text (62, y, value, Face::small, paleText);
        y += 16.0f;
    }
}

//==============================================================================
inline void paintEffort (PanelState& state, Pen& pen, View& view, float width, float)
{
    constexpr float y = 44.0f, margin = 18.0f;
    const Axis axis { -100.0f, 100.0f, margin, width - margin };
    const auto xOf = [axis] (float effort) { return axis.pixelOf (clamp (effort, -100.0f, 100.0f)); };
    const auto effort = state.value ("ddspEffort"), fromVelocity = 100.0f * state.value ("ddspVelEffort");

    const auto wedge = Pen::pathOf ({ { margin, y - 2 }, { width - margin, y - 20 }, { width - margin, y + 20 }, { margin, y + 2 } }, true);
    pen.fill (wedge, trace.withAlpha (0.08f));
    pen.stroke (wedge, traceFaint, 1);
    if (fromVelocity != 0.0f)
    {
        const auto softest = xOf (effort - fromVelocity), loudest = xOf (effort + fromVelocity);
        const auto isHot = state.isHot ("ddspVelEffort");
        pen.rect (std::min (softest, loudest), y - 14, std::abs (loudest - softest), 28, (isHot ? white : trace).withAlpha (isHot ? 0.22f : 0.13f));
        const auto grows = softest < loudest;
        view.tag (pen, softest, y + 18, "vel 1", "ddspVelEffort", grows ? Anchor::left : Anchor::right);
        view.tag (pen, loudest, y + 18, "vel 127", "ddspVelEffort", grows ? Anchor::right : Anchor::left);
    }

    struct Mark
    {
        const char* name;
        float effort;
        Anchor anchor;
    };
    const Mark marks[] = { { "piano", -100.0f, Anchor::left },
                           { state.familyIndex() == voicesFamily ? "unspecified" : "mezzo", 0.0f, Anchor::centre },
                           { "forte", 100.0f, Anchor::right } };
    for (const auto& mark : marks)
    {
        const auto x = xOf (mark.effort);
        pen.line ({ x, y + 22 }, { x, y + 28 }, traceDim);
        pen.text (x, y + 40, mark.name, Face::small, traceDim, mark.anchor);
    }

    const auto now = state.effortNow();
    if (state.isEnsembleOn() && state.value ("ddspEnsEffortSpread") > 0.0f)
    {
        const auto& sound = state.monitor();
        for (int index = 0; index < std::min (8, sound.layers.load()); ++index)
            pen.dot ({ xOf (now + sound.layer[(size_t) index].effort.load()), y }, 2.4f, layerColours[index % 7]);
    }
    const auto x = xOf (now);
    const auto isNearRight = now > 40.0f;
    pen.polyline ({ { x, y - 22 }, { x, y + 22 } }, white, 2, true);
    pen.text (x + (isNearRight ? -5.0f : 5.0f), 14, (state.isPlaying() ? "live " : "at vel 100: ") + signedInt (now), Face::small, white, isNearRight ? Anchor::right : Anchor::left);
    view.handle (pen, { xOf (effort), y + 14 }, "ddspEffort", nullptr, [&state, axis] (Point point) { state.set ("ddspEffort", axis.valueAt (point.x)); });
}

//==============================================================================
inline void paintArticulationLine (PanelState& state, Pen& pen, View&, float, float) // todo lo que actúa ahora, en una línea
{
    const auto& live = state.liveMonitor();
    auto colour = state.colourName ("ddspColorTo") + " " + percent (state.morphNow());
    if (! state.family().techniques.isEmpty())
        colour = state.valueText ("ddspTechA") + "->" + state.valueText ("ddspTechB") + " " + percent (state.value ("ddspTechBlend"));
    const auto expression = state.hasExpression() ? percent (live.expr.load()) : juce::String ("off");
    pen.text (7, 15, dotted ("vel " + number (live.velocity.load(), 0) + " > effort " + signedInt (state.effortNow()) + " ~ " + colour + " ~ AT " + percent (live.touch.load()) + " ~ expr " + expression), Face::mono, trace);
}

inline void paintArticulationNotes (PanelState& state, Pen& pen, View&, float, float)
{
    struct Note
    {
        const char *first, *second;
    };
    static constexpr Note notes[numFamilies] = {
        { "Effort moves among the three classes the model learned (piano, unspecified, forte);", "Technique blends two of the six learned techniques. Loudness is set apart." },
        { "Effort = the dynamics (piano, mezzo, forte) as bow pressure. Vibrato is pitch.", "Technique is the colour (left)." },
        { "Effort = lip tension and air: brassier toward forte.", "Mutes, stopped horn and staccato are the colour (left)." },
        { "Effort = breath pressure. Technique (normal or staccato) is the colour, left.", "The data has no breathy takes to learn air from: use Noise in Tone." },
        { "Effort = breath pressure. Technique (normal, staccato, breathy) is the colour, left.", "Breathy is air learned with the tone, not the Noise knob of Tone." } };
    const auto& note = notes[state.familyIndex()];
    paintCaptions (pen, 0, 10, 13, { note.first, note.second });
}
} // namespace DdspUi
