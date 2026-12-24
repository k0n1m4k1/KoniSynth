// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspPanel.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Diálogos Edit... del panel del DDSP: los ajustes finos de cada sección
namespace DdspUi
{
inline std::unique_ptr<Board> makeDialogBoard (std::shared_ptr<PanelState> state, float width, float height)
{
    return std::make_unique<Board> (std::move (state), juce::Rectangle<float> (0, 0, width, height), Board::Plate::own);
}

//==============================================================================
inline void paintMathDialog (Pen& pen)
{
    pen.silk (10, 22, "MATH", 610);
    paintLines (pen, 10, 86, 18, Face::label,
                { { "Portable (default): KoniSynth's own exp, log, sine and tanh and a fixed summation order, made so that", labelText },
                  { "a project renders the same on Windows, Linux and macOS.", labelText },
                  { "Native: the math library of each system; results can differ in the last bits.", labelText },
                  { "Saved with the project. Not a parameter: it is not automated and not stored in presets.", labelText } });
}

inline std::unique_ptr<Board> makeModelDialog (std::shared_ptr<PanelState> state)
{
    auto board = makeDialogBoard (state, 620, 170);
    board->paintBackground = paintMathDialog;
    auto& math = board->twoWaySwitch (10, 38, 190, "Portable", "Native",
                                      "Math: Portable (default) uses KoniSynth's own math functions, so a project renders the same on every system. Native uses the math library of "
                                      "each system. Saved with the project; not automatable, not in presets.");
    math.getPosition = [&koni = state->koni] { return koni.isDdspNative() ? 1 : 0; };
    math.setPosition = [&koni = state->koni] (int position) { koni.setDdspNative (position == 1); };
    return board;
}

//==============================================================================
inline void paintArticulationDialog (Pen& pen)
{
    pen.silk (10, 16, dotted ("COLOUR ~ how it follows"), 970);
    paintCaptions (pen, 110, 246, 0, { "Slew: the model reads it 50 times/s." });
    paintCaptions (pen, 440, 246, 14, { "Key Track: high notes move to slot 1", "(Voices: the vowel opens toward a)." });
    pen.silk (10, 316, dotted ("TECHNIQUE ~ onset and release"), 480);
    pen.silk (500, 316, "PRESSURE", 770);
    paintCaptions (pen, 585, 359, 14, { "Aftertouch or MPE pressure adds to", "Effort while the note is held." });
    pen.silk (790, 316, "CONSONANT", 970);
    paintCaptions (pen, 875, 359, 14, { "How marked", "it is." });
}

inline void paintSlew (PanelState& state, Pen& pen, View&, float width, float height) // un cambio de color y lo que recibe el modelo, por tramas
{
    constexpr int length = 400, frame = 20, changeTime = 40; // ms
    const Axis times { 0.0f, (float) length, 24, width - 10 }, share { 0.0f, 1.0f, height - 24, 34 };
    const auto slew = std::max (0.1f, state.value ("ddspColorSlew"));
    const auto pointAt = [&] (int time, int valueTime)
    {
        const auto value = valueTime < changeTime ? 0.0f : 1.0f - std::exp (-(float) (valueTime - changeTime) / slew);
        return Point (times.pixelOf ((float) time), share.pixelOf (value));
    };
    std::vector<Point> smoothCurve, frames;
    for (int time = 0; time <= length; time += 2)
        smoothCurve.push_back (pointAt (time, time));
    for (int time = 0; time < length; time += frame)
    {
        frames.push_back (pointAt (time, time));
        frames.push_back (pointAt (time + frame, time));
    }
    pen.text (8, 14, dotted ("SLEW ~ a colour change, 20 ms frames"), Face::mono, trace);
    pen.polyline (smoothCurve, state.isHot ("ddspColorSlew") ? white : trace, 1.6f, true);
    pen.polyline (frames, amber, 1.2f);
    pen.text (24, 30, state.colourName ("ddspColorTo"), Face::small);
    pen.text (24, height - 12, state.colourName ("ddspColorFrom"), Face::small);
    pen.text (width - 8, height - 8, dotted ("400 ms ~ amber: what the model gets"), Face::small, amber, Anchor::right);
}

inline void paintKeyTrackCurve (PanelState& state, Pen& pen, View&, float width, float height)
{
    constexpr int lowest = 36, highest = 96;
    const Axis notes { (float) lowest, (float) highest, 24, width - 10 }, share { 0.0f, 1.0f, height - 24, 34 };
    const auto [low, high] = state.trainedRange();
    const auto centre = 0.5f * (low + high), amount = state.value ("ddspColorKeyTrack");
    const auto pointOf = [&] (float shownNote, float note) { return Point (notes.pixelOf (shownNote), share.pixelOf (clamp01 (amount * (note - centre) / 12.0f))); };

    std::vector<Point> curve;
    for (int note = lowest; note <= highest; ++note)
        curve.push_back (pointOf ((float) note, (float) note));
    pen.text (8, 14, dotted ("KEY TRACK ~ pull toward slot 1"), Face::mono, trace);
    pen.dashedLine ({ notes.pixelOf (centre), 24 }, { notes.pixelOf (centre), height - 24 }, white, 1, 2, 3);
    pen.text (notes.pixelOf (centre) + 3, 30, "centre " + noteName (centre), Face::small, white);
    pen.polyline (curve, state.isHot ("ddspColorKeyTrack") ? white : trace, 1.6f, true);
    for (int note = lowest; note <= highest; note += 12)
        pen.text (notes.pixelOf ((float) note), height - 8, noteName ((float) note), Face::small, traceDim, Anchor::centre);
    for (const auto& held : state.heldNotes())
        pen.dot (pointOf (clamp ((float) held.note, (float) lowest, (float) highest), (float) held.note), 3.5f, amber);
}

inline void paintLfoMode (PanelState& state, Pen& pen, View&, float width, float) // cuatro voces, juntas o cada una con su fase
{
    constexpr int numShown = 4, lfo = 1;
    const auto isGlobal = state.isOn ("ddspColorLfoMode");
    const auto rate = std::max (0.02f, state.value ("ddspColorModRate"));
    pen.text (8, 14, dotted ("LFO MODE ~ 4 voices ~ " + state.valueText ("ddspColorLfoMode")), Face::mono, trace);
    for (int voice = 0; voice < numShown; ++voice)
    {
        const auto y = 44.0f + 34.0f * (float) voice;
        const auto shift = isGlobal ? 0.0 : (double) (hash ((float) voice * 5.1f) / rate);
        pen.line ({ 36, y }, { width - 20, y }, traceFaint);
        pen.text (10, y + 4, "v" + juce::String (voice + 1), Face::small);
        pen.dot ({ lerp (36, width - 20, state.morphAt (state.playingTime + shift)), y }, 5, layerColours[voice], true);
    }
    if (state.choice ("ddspColorModSrc") != lfo)
        pen.text (0.5f * width, 174, "acts only with the LFO as source", Face::small, amber, Anchor::centre);
}

inline void paintTechniqueShare (PanelState& state, Pen& pen, View&, float width, float height) // cuánta Tech B, en la frase de muestra
{
    constexpr int numSteps = 160;
    pen.text (6, 12, "SHARE OF TECH B", Face::small);
    if (state.family().techniques.isEmpty())
    {
        pen.text (0.5f * width, 50, "not in this model", Face::small, amber, Anchor::centre);
        return;
    }
    const Axis times { 0.0f, TestPhrase::length, 6, width - 6 }, share { 0.0f, 1.0f, height - 8, 20 };
    const auto onsetTime = 0.001f * state.value ("ddspOnsetTime"), releaseTime = 0.001f * state.value ("ddspRelease");
    std::vector<Point> curve;
    for (int step = 0; step <= numSteps; ++step)
    {
        const auto time = TestPhrase::length * (float) step / (float) numSteps;
        auto amount = state.value ("ddspTechBlend");
        if (time < onsetTime)
            amount += state.value ("ddspOnsetTech") * (1.0f - time / onsetTime);
        if (time > TestPhrase::noteOff)
            amount += state.value ("ddspReleaseTech") * std::min (1.0f, (time - TestPhrase::noteOff) / releaseTime);
        curve.push_back ({ times.pixelOf (time), share.pixelOf (clamp01 (amount)) });
    }
    pen.polyline (curve, white, 1.5f, true);
    const auto noteOffX = times.pixelOf (TestPhrase::noteOff);
    pen.dashedLine ({ noteOffX, 18 }, { noteOffX, height - 6 }, eventLine, 1, 4, 3);
}

inline std::unique_ptr<Board> makeArtDialog (std::shared_ptr<PanelState> state)
{
    constexpr auto live = View::Refresh::live, onChange = View::Refresh::onChange;
    constexpr auto onScreen = View::Backdrop::screen;
    auto board = makeDialogBoard (state, 980, 420);
    board->paintBackground = paintArticulationDialog;
    board->view ({ 10, 26, 310, 180 }, onChange, onScreen, paintSlew);
    board->view ({ 332, 26, 310, 180 }, live, onScreen, paintKeyTrackCurve);
    board->view ({ 654, 26, 316, 180 }, live, onScreen, paintLfoMode);
    board->view ({ 310, 326, 170, 84 }, onChange, onScreen, paintTechniqueShare);
    board->keyRow ("ddspColorLfoMode", { 654, 226, 260, 34 }, { { "Per Voice", "pervoice" }, { "Global", "global" } });
    board->dials (Dial::Kind::fine, { { "ddspColorSlew", 60, 250, "Slew" },
                                      { "ddspColorKeyTrack", 390, 250, "Key Track" },
                                      { "ddspOnsetTech", 60, 366, "Onset" },
                                      { "ddspOnsetTime", 160, 366, "Onset Time" },
                                      { "ddspReleaseTech", 260, 366, "Release" },
                                      { "ddspAtEffort", 540, 366, "AT>Effort" },
                                      { "ddspConsonantAmount", 830, 366, "Amount" } });
    return board;
}

//==============================================================================
inline void paintPitchDialog (Pen& pen)
{
    pen.silk (670, 22, dotted ("LEGATO ~ RELEASE"), 970);
    pen.silk (670, 136, "VIBRATO DETAIL", 970);
    paintCaptions (pen, 670, 258, 16, { "Overshoot: past the note and back on legato jumps.", "Fall: drop after the note-off, over Fall Time.",
                                        "Rate Var: change of rate per cycle (100 % = 15 %).", "Wheel and AT add depth on top of the panel's Depth." });
}

inline std::unique_ptr<Board> makePitchDialog (std::shared_ptr<PanelState> state)
{
    auto board = makeDialogBoard (state, 980, 330);
    board->paintBackground = paintPitchDialog;
    board->view ({ 10, 10, 640, 310 }, View::Refresh::live, View::Backdrop::screen, paintPitchDetail);
    board->dials (Dial::Kind::fine, { { "ddspOvershoot", 706, 74, "Overshoot" },
                                      { "ddspJitter", 784, 74, "Jitter" },
                                      { "ddspFall", 862, 74, "Fall" },
                                      { "ddspFallTime", 940, 74, "Fall Time" },
                                      { "ddspVibRateVar", 706, 188, "Rate Var" },
                                      { "ddspVibLoud", 784, 188, "Vib>Loud" },
                                      { "ddspWheelVib", 862, 188, "Wheel>Vib" },
                                      { "ddspAtVib", 940, 188, "AT>Vib" } });
    return board;
}

//==============================================================================
inline void paintLoudnessDialog (Pen& pen)
{
    paintCaptions (pen, 556, 130, 16, { "The expression controller", "also moves the intention:", "a swell gets louder and", "more forte." });
}

inline void paintExpression (PanelState& state, Pen& pen, View&, float width, float height) // lo que hace el controlador de expresión de 0 a 127
{
    const Axis controller { 0.0f, 1.0f, 40, width - 40 }, levels { 0.0f, -40.0f, 30, height - 24 }, efforts { -1.0f, 1.0f, height - 24, 30 };
    pen.text (8, 14, dotted ("EXPRESSION ~ " + state.valueText ("ddspExprSource")), Face::mono, trace);
    for (const auto db : { 0.0f, -10.0f, -20.0f, -30.0f, -40.0f })
    {
        pen.line ({ 40, levels.pixelOf (db) }, { width - 40, levels.pixelOf (db) }, gridLine);
        pen.text (8, levels.pixelOf (db) + 3, number (db, 0), Face::small);
    }

    const auto isUsed = state.hasExpression();
    const auto effort = state.value ("ddspExprEffort");
    auto effortColour = state.isHot ("ddspExprEffort") ? white : amber;
    if (! isUsed)
        effortColour = Colour (0xff5a4a30);
    const auto left = controller.pixelOf (0.0f), right = controller.pixelOf (1.0f);
    pen.polyline ({ { left, levels.pixelOf (-state.value ("ddspExprDepth")) }, { right, levels.pixelOf (0.0f) } }, isUsed ? trace : traceFaint, 1.8f, isUsed);
    pen.polyline ({ { left, efforts.pixelOf (0.0f) }, { right, efforts.pixelOf (effort) } }, effortColour, 1.8f);
    pen.text (width - 44, efforts.pixelOf (effort) - 6, "effort " + percent (effort), Face::small, amber, Anchor::right);
    pen.text (width - 44, levels.pixelOf (0.0f) - 6, "loudness (dB)", Face::small, trace, Anchor::right);

    const auto now = state.liveMonitor().expr.load();
    pen.dashedLine ({ controller.pixelOf (now), 30 }, { controller.pixelOf (now), height - 24 }, white, 1, 2, 3);
    pen.text (controller.pixelOf (now) - 4, height - 10, "now " + number (127.0f * now, 0), Face::small, white, Anchor::right);
}

inline std::unique_ptr<Board> makeLoudDialog (std::shared_ptr<PanelState> state)
{
    auto board = makeDialogBoard (state, 700, 250);
    board->paintBackground = paintLoudnessDialog;
    board->view ({ 10, 10, 530, 230 }, View::Refresh::live, View::Backdrop::screen, paintExpression);
    board->dial ("ddspExprEffort", 610, 66, "Expr>Effort", Dial::Kind::fine);
    return board;
}

//==============================================================================
inline void paintEnsembleDialog (Pen& pen)
{
    pen.silk (10, 256, dotted ("SPREAD BETWEEN LAYERS ~ CPU CAP"), 400);
    pen.silk (430, 256, "SATB PART LEVELS", 770);
    pen.silk (790, 256, "AUTO HARMONY", 970);
    paintCaptions (pen, 430, 366, 0, { "Part levels: after the model, to balance families in SATB." });
    pen.text (970, 366, "Key and Scale act with Assign = Auto Harmony.", Face::tiny, captionText, Anchor::right);
}

inline std::unique_ptr<Board> makeEnsDialog (std::shared_ptr<PanelState> state)
{
    auto board = makeDialogBoard (state, 980, 370);
    board->paintBackground = paintEnsembleDialog;
    board->view ({ 10, 10, 460, 226 }, View::Refresh::live, View::Backdrop::screen, paintLargeStage);
    board->view ({ 480, 10, 490, 226 }, View::Refresh::live, View::Backdrop::screen, paintLayerTable);
    board->dials (Dial::Kind::fine, { { "ddspEnsColorSpread", 60, 312, "Colour" },
                                      { "ddspEnsEffortSpread", 150, 312, "Effort" },
                                      { "ddspEnsLoudSpread", 240, 312, "Loudness" },
                                      { "ddspMaxInstances", 340, 312, "Max Inst" },
                                      { "ddspPartLevelS", 474, 312, "S" },
                                      { "ddspPartLevelA", 552, 312, "A" },
                                      { "ddspPartLevelT", 630, 312, "T" },
                                      { "ddspPartLevelB", 708, 312, "B" } });
    board->dials (Dial::Kind::normal, { { "ddspHarmKey", 840, 312, "Key" }, { "ddspHarmScale", 925, 312, "Scale" } });
    return board;
}
} // namespace DdspUi
