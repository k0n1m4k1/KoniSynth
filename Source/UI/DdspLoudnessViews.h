// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspPanel.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Vistas de la sección Loudness: el nivel que sale, el que oye el modelo y, entre los dos, lo que pone la ganancia
namespace DdspUi
{
struct LoudnessLevels // dB
{
    float output, model;
    float offset; // lo que quitan la velocidad y la expresión
};

inline float envelopeLevel (const PanelState& state, float time) // dB respecto al pico, en la frase de muestra
{
    constexpr float silence = -80.0f, decayRate = 5.0f, decayReach = 0.99326f; // 1 - e^-5
    const auto attack = 0.001f * state.value ("ddspAttack"), decay = 0.001f * state.value ("ddspDecay");
    const auto release = 0.001f * state.value ("ddspRelease"), sustain = state.value ("ddspSustain");
    const auto heldLevel = [=] (float elapsed)
    {
        if (elapsed < attack)
            return std::max (silence, decibel (std::max (1.0e-5f, elapsed / attack)));
        const auto progress = std::min (1.0f, (elapsed - attack) / decay);
        return sustain * (1.0f - std::exp (-decayRate * progress)) / decayReach;
    };
    if (time <= TestPhrase::noteOff)
        return heldLevel (time);
    const auto progress = (time - TestPhrase::noteOff) / release;
    return progress >= 1.0f ? silence : lerp (heldLevel (TestPhrase::noteOff), silence, progress);
}

inline LoudnessLevels loudnessAt (const PanelState& state, float time, float velocity)
{
    constexpr float modelFloor = -50.0f;
    const auto fromVelocity = state.value ("ddspVelLoud") * (1.0f - (velocity - 1.0f) / 126.0f);
    const auto fromExpression = state.hasExpression() ? state.value ("ddspExprDepth") * (1.0f - state.liveMonitor().expr.load()) : 0.0f;
    const auto offset = -fromVelocity - fromExpression;
    const auto peak = state.peakLevel();
    const auto output = peak + envelopeLevel (state, time) + offset;
    const auto model = clamp (peak + state.value ("ddspTimbreFollow") * (output - peak), modelFloor, 0.0f);
    return { output, model, offset };
}

//==============================================================================
class LoudnessPlot
{
public:
    static constexpr float floorDb = -66.0f;

    LoudnessPlot (float width, float height)
        : times { 0.0f, TestPhrase::length, 30.0f, width - 8 }, levels { 0.0f, floorDb, 22.0f, height - 20 }
    {
    }

    float left() const { return times.firstPixel; }
    float right() const { return times.lastPixel; }
    float top() const { return levels.firstPixel; }
    float bottom() const { return levels.lastPixel; }

    Point at (float seconds, float db) const { return { times.pixelOf (seconds), yOf (db) }; }
    float xOf (float seconds) const { return times.pixelOf (seconds); }
    float yOf (float db) const { return levels.pixelOf (clamp (db, floorDb, 0.0f)); }
    float millisecondsAt (float x) const { return 1000.0f * times.valueAt (x); }
    float levelAt (float y) const { return levels.valueAt (y); }

private:
    Axis times, levels;
};

inline void paintLoudnessGrid (Pen& pen, const LoudnessPlot& plot)
{
    constexpr float modelFloor = -50.0f;
    for (const auto db : { -20.0f, -40.0f, -60.0f })
    {
        pen.line ({ plot.left(), plot.yOf (db) }, { plot.right(), plot.yOf (db) }, gridLine);
        pen.text (4, plot.yOf (db) + 3.5f, number (db, 0), Face::small);
    }
    const auto floorY = plot.yOf (modelFloor);
    pen.rect (plot.left(), floorY, plot.right() - plot.left(), plot.bottom() - floorY, amber.withAlpha (0.06f));
    pen.dashedLine ({ plot.left(), floorY }, { plot.right(), floorY }, amber.withAlpha (0.8f), 1, 4, 3);
    pen.text (plot.left() + 3, floorY + 11, "model floor -50 dB", Face::small, amber);

    const auto noteOffX = plot.xOf (TestPhrase::noteOff);
    pen.dashedLine ({ noteOffX, plot.top() }, { noteOffX, plot.bottom() }, eventLine, 1, 4, 3);
    pen.text (noteOffX + 3, plot.bottom() + 13, "note-off", Face::small);
    pen.text (plot.left(), plot.bottom() + 13, "line out, dashes model, hatch gain", Face::small);
}

inline float decayEndOf (const PanelState& state) // s, dentro de la nota
{
    const auto seconds = 0.001f * (state.value ("ddspAttack") + state.value ("ddspDecay"));
    return std::min (seconds, TestPhrase::noteOff - 0.001f);
}

inline void paintLoudnessCurves (const PanelState& state, Pen& pen, View& view, const LoudnessPlot& plot, float velocity)
{
    constexpr int numSteps = 240;
    constexpr float loudestVelocity = 127.0f;
    std::vector<Point> output, model, loudest;
    for (int step = 0; step <= numSteps; ++step)
    {
        const auto time = TestPhrase::length * (float) step / (float) numSteps;
        const auto levels = loudnessAt (state, time, velocity);
        output.push_back (plot.at (time, levels.output));
        model.push_back (plot.at (time, levels.model));
        loudest.push_back (plot.at (time, loudnessAt (state, time, loudestVelocity).output));
    }
    auto gain = model; // el área entre las dos
    gain.insert (gain.end(), output.rbegin(), output.rend());
    const auto isFollowHot = state.isHot ("ddspTimbreFollow");
    pen.hatch (Pen::pathOf (gain, true), isFollowHot ? 0.6f : 0.35f);
    if (state.value ("ddspVelLoud") > 0.0f)
    {
        constexpr float clearance = 0.08f, tagLength = 0.45f; // s: pasada el asa de Sustain y antes del note-off
        const auto tagTime = std::min (decayEndOf (state) + clearance, TestPhrase::noteOff - tagLength);
        const auto place = plot.at (tagTime, loudnessAt (state, tagTime, loudestVelocity).output);
        pen.dashedPolyline (loudest, ghostLine, 1, 2, 3);
        view.tag (pen, place.x, place.y - 4, "vel 127", "ddspVelLoud");
    }
    pen.dashedPolyline (model, isFollowHot ? white : paleText, 1.2f, 5, 3);
    pen.polyline (output, trace, 1.8f, true);
}

inline void addEnvelopeHandles (PanelState& state, Pen& pen, View& view, const LoudnessPlot& plot, float velocity)
{
    const auto attack = 0.001f * state.value ("ddspAttack"), release = 0.001f * state.value ("ddspRelease");
    const auto attackEnd = std::min (attack, TestPhrase::noteOff);
    const auto decayEnd = decayEndOf (state);
    const auto releaseEnd = std::min (TestPhrase::noteOff + release, TestPhrase::length);
    const auto sustainBase = state.peakLevel() + loudnessAt (state, 0.0f, velocity).offset;

    view.handle (pen, plot.at (attackEnd, loudnessAt (state, attackEnd, velocity).output), "ddspAttack", nullptr, [&state, plot] (Point point)
    {
        state.set ("ddspAttack", plot.millisecondsAt (point.x));
    });
    view.handle (pen, plot.at (decayEnd, loudnessAt (state, decayEnd, velocity).output), "ddspSustain", "ddspDecay", [&state, plot, attack, sustainBase] (Point point)
    {
        state.set ("ddspDecay", plot.millisecondsAt (point.x) - 1000.0f * attack);
        state.set ("ddspSustain", plot.levelAt (point.y) - sustainBase);
    });
    view.handle (pen, { plot.xOf (releaseEnd), plot.bottom() - 2 }, "ddspRelease", nullptr, [&state, plot] (Point point)
    {
        state.set ("ddspRelease", plot.millisecondsAt (point.x) - 1000.0f * TestPhrase::noteOff);
    });
}

inline void paintLoudness (PanelState& state, Pen& pen, View& view, float width, float height)
{
    const LoudnessPlot plot (width, height);
    const auto velocity = state.velocity();
    pen.text (8, 14, dotted ("LOUDNESS dB ~ same time axis as Pitch"), Face::mono, trace);
    paintLoudnessGrid (pen, plot);
    paintLoudnessCurves (state, pen, view, plot, velocity);

    const auto peakY = plot.yOf (state.peakLevel());
    pen.dashedLine ({ plot.left(), peakY }, { plot.right(), peakY }, state.isHot ("ddspLevel") ? white : guideLine, 1, 1, 3);
    view.tag (pen, plot.right() - 2, peakY - 3, "peak " + number (state.peakLevel()) + " dB", "ddspLevel", Anchor::right);
    addEnvelopeHandles (state, pen, view, plot, velocity);
}

//==============================================================================
inline void paintTimbreFollow (PanelState& state, Pen& pen, View&, float width, float) // qué parte del nivel de sostenido es timbre y cuál, ganancia
{
    constexpr float sustainTime = 1.2f; // s
    const Skin::ScreenScope screenColours; // una barra de pantalla sobre la placa
    const auto levels = loudnessAt (state, sustainTime, state.velocity());
    const auto peak = state.peakLevel();
    const auto timbreWidth = (width - 2) * state.value ("ddspTimbreFollow");
    pen.rect (0, 0, width, 18, dark, 3);
    pen.rect (1, 1, timbreWidth, 16, trace.withAlpha (0.35f));
    juce::Path gain;
    gain.addRectangle (1.0f + timbreWidth, 1.0f, width - 2.0f - timbreWidth, 16.0f);
    pen.hatch (gain);
    pen.frame (0.5f, 0.5f, width - 1, 17, state.isHot ("ddspTimbreFollow") ? trace : controlFrame);
    const auto text = "sustain " + number (levels.output - peak) + " dB: " + number (levels.model - peak) + " colour ~ " + number (levels.output - levels.model) + " gain";
    pen.text (6, 13, dotted (text), Face::mono, white, Anchor::left, true);
}
} // namespace DdspUi
