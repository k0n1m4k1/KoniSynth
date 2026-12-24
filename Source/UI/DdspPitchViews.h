// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspPanel.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Vistas de la sección Pitch: la altura de la frase de muestra, calculada con las mismas fórmulas que el motor, y el vibrato en
// cifras
namespace DdspUi
{
struct PitchSettings // tiempos en s, alturas en cents
{
    explicit PitchSettings (const PanelState& state)
        : scoop (state.value ("ddspScoop")), scoopTime (0.001f * state.value ("ddspScoopTime")), glide (0.001f * state.value ("ddspGlide")),
          overshoot (state.value ("ddspOvershoot")), fall (state.value ("ddspFall")), fallTime (0.001f * state.value ("ddspFallTime")),
          drift (state.value ("ddspDrift")), jitter (state.value ("ddspJitter")),
          vibratoRate (state.value ("ddspVibRate")), rateVariation (state.value ("ddspVibRateVar")), vibratoDepth (state.vibratoDepth()),
          vibratoDelay (0.001f * state.value ("ddspVibDelay")), vibratoFade (0.001f * state.value ("ddspVibFade"))
    {
    }

    float scoop, scoopTime, glide, overshoot, fall, fallTime, drift, jitter;
    float vibratoRate, rateVariation, vibratoDepth, vibratoDelay, vibratoFade;

    bool hasScoop() const { return scoop > 0.5f; }
    bool hasFall() const { return fall > 0.5f; }
    float fullVibratoTime() const { return vibratoDelay + vibratoFade; }
};

struct PitchPoint
{
    float time;    // s
    float base;    // sin vibrato ni deriva; cents desde E4
    float vibrato; // su amplitud
    float drift;
    float sounding;
};

class PitchCurve
{
public:
    static constexpr float interval = 300.0f; // de E4 a G4

    static std::vector<PitchPoint> of (const PitchSettings& settings)
    {
        constexpr float step = 0.004f; // s
        constexpr int numSteps = 600;
        std::vector<PitchPoint> curve;
        auto phase = 0.0f, rate = settings.vibratoRate;
        int cycle = 0;
        for (int index = 0; index <= numSteps; ++index)
        {
            const auto time = (float) index * step;
            const auto base = baseAt (settings, time);
            const auto vibrato = settings.vibratoDepth * vibratoFadeAt (settings, time);
            const auto drift = settings.drift * (0.6f * std::sin (1.948f * time + 1.0f) + 0.4f * std::sin (4.587f * time + 2.3f));
            const auto jitter = settings.jitter * bipolarHash ((float) index * 7.3f);
            curve.push_back ({ time, base, vibrato, drift, base + drift + vibrato * std::sin (phase) + jitter });

            phase += juce::MathConstants<float>::twoPi * rate * step;
            if (phase > juce::MathConstants<float>::twoPi * (float) (cycle + 1)) // cada ciclo, su velocidad
            {
                ++cycle;
                rate = settings.vibratoRate * (1.0f + 0.15f * settings.rateVariation * bipolarHash ((float) cycle));
            }
        }
        return curve;
    }

private:
    static float bipolarHash (float seed) { return 2.0f * hash (seed) - 1.0f; }

    static float baseAt (const PitchSettings& settings, float time)
    {
        auto cents = 0.0f;
        if (time >= TestPhrase::secondNote)
        {
            cents = legatoAt (settings, time - TestPhrase::secondNote);
        }
        else if (settings.hasScoop() && time < settings.scoopTime)
        {
            const auto remaining = 1.0f - time / settings.scoopTime;
            cents = -settings.scoop * remaining * remaining;
        }
        if (time > TestPhrase::noteOff && settings.hasFall())
            cents -= settings.fall * smooth ((time - TestPhrase::noteOff) / std::max (0.001f, settings.fallTime));
        return cents;
    }

    static float legatoAt (const PitchSettings& settings, float elapsed) // el salto, que se pasa un poco y vuelve
    {
        constexpr float settlingTime = 0.06f; // s
        const auto glide = std::max (0.001f, settings.glide);
        const auto progress = elapsed / glide;
        if (progress < 1.0f)
            return interval * smooth (progress) + settings.overshoot * progress * progress;
        return interval + settings.overshoot * std::exp (-(elapsed - glide) / settlingTime);
    }

    static float vibratoFadeAt (const PitchSettings& settings, float time) // 0..1
    {
        if (time < settings.vibratoDelay)
            return 0.0f;
        if (settings.vibratoFade < 0.001f)
            return 1.0f;
        return std::min (1.0f, (time - settings.vibratoDelay) / settings.vibratoFade);
    }
};

//==============================================================================
class PitchPlot
{
public:
    static constexpr float lowest = -260.0f, highest = 460.0f; // cents

    PitchPlot (float width, float height)
        : times { 0.0f, TestPhrase::length, 32.0f, width - 10 }, cents { highest, lowest, 22.0f, height - 20 }
    {
    }

    float left() const { return times.firstPixel; }
    float right() const { return times.lastPixel; }
    float top() const { return cents.firstPixel; }
    float bottom() const { return cents.lastPixel; }

    float xOf (float seconds) const { return times.pixelOf (seconds); }
    float xInside (float seconds) const { return times.pixelOf (std::min (seconds, TestPhrase::length)); }
    float yOf (float value) const { return cents.pixelOf (clamp (value, lowest, highest)); }
    float millisecondsAt (float x) const { return 1000.0f * times.valueAt (x); }
    float centsAt (float y) const { return cents.valueAt (y); }

private:
    Axis times, cents;
};

inline void paintPitchGrid (Pen& pen, const PitchPlot& plot)
{
    for (const auto& [cents, name] : { std::pair { 0.0f, "E4" }, std::pair { PitchCurve::interval, "G4" } })
    {
        pen.dashedLine ({ plot.left(), plot.yOf (cents) }, { plot.right(), plot.yOf (cents) }, traceFaint);
        pen.text (4, plot.yOf (cents) + 3.5f, name, Face::small);
    }
    pen.line ({ plot.left(), plot.yOf (-200) }, { plot.right(), plot.yOf (-200) }, gridLine);
    pen.text (4, plot.yOf (-200) + 3.5f, "-200", Face::small);

    const auto captionY = plot.bottom() + 13;
    for (const auto seconds : { 0.5f, 1.5f })
        pen.text (plot.xOf (seconds), captionY, number (seconds) + " s", Face::small, traceDim, Anchor::centre);
    pen.text (plot.xOf (TestPhrase::secondNote), captionY, "G4 on", Face::small, traceDim, Anchor::centre);
    const auto noteOffX = plot.xOf (TestPhrase::noteOff);
    pen.dashedLine ({ noteOffX, plot.top() }, { noteOffX, plot.bottom() }, eventLine, 1, 4, 3);
    pen.text (noteOffX + 3, captionY, "note-off", Face::small);
}

inline void paintPitchHighlight (const PanelState& state, Pen& pen, View& view, const PitchPlot& plot, const PitchSettings& settings) // el tramo en el que actúa el mando bajo el ratón
{
    const auto paintSpan = [&] (float from, float to)
    {
        const auto left = plot.xInside (from);
        pen.rect (left, plot.top(), std::max (2.0f, plot.xInside (to) - left), plot.bottom() - plot.top(), white.withAlpha (0.07f));
    };
    const auto glideEnd = TestPhrase::secondNote + settings.glide;
    if (state.isAnyHot ({ "ddspScoop", "ddspScoopTime" }))
        paintSpan (0.0f, settings.scoopTime);
    if (state.isHot ("ddspGlide"))
        paintSpan (TestPhrase::secondNote, glideEnd);
    if (state.isHot ("ddspOvershoot"))
        paintSpan (glideEnd, glideEnd + 0.2f);
    if (state.isHot ("ddspVibDelay"))
        paintSpan (0.0f, settings.vibratoDelay);
    if (state.isHot ("ddspVibFade"))
        paintSpan (settings.vibratoDelay, settings.fullVibratoTime());
    if (state.isAnyHot ({ "ddspFall", "ddspFallTime" }))
        paintSpan (TestPhrase::noteOff, TestPhrase::noteOff + settings.fallTime);
    if (state.isAnyHot ({ "ddspVibRate", "ddspVibRateVar" }))
    {
        const auto start = clamp (settings.fullVibratoTime(), 0.5f, 2.0f);
        const auto period = 1.0f / std::max (0.5f, settings.vibratoRate);
        paintSpan (start, start + period);
        view.tag (pen, plot.xOf (start), plot.top() + 10, "1 cycle = " + number (1000.0f * period, 0) + " ms", "ddspVibRate");
    }
}

inline void paintPitchCurve (const PanelState& state, Pen& pen, const PitchPlot& plot, const PitchSettings& settings)
{
    constexpr float envelopeTail = 0.15f; // s tras el note-off
    std::vector<Point> upper, lower, held, released, drifting;
    for (const auto& point : PitchCurve::of (settings))
    {
        const auto x = plot.xOf (point.time);
        if (point.time <= TestPhrase::noteOff + envelopeTail)
        {
            upper.push_back ({ x, plot.yOf (point.base + point.vibrato) });
            lower.push_back ({ x, plot.yOf (point.base - point.vibrato) });
        }
        auto& part = point.time <= TestPhrase::noteOff ? held : released;
        part.push_back ({ x, plot.yOf (point.sounding) });
        drifting.push_back ({ x, plot.yOf (point.base + point.drift) });
    }
    const auto isDepthHot = state.isAnyHot ({ "ddspVibDepth", "ddspVibFade", "ddspWheelVib", "ddspAtVib" });
    pen.dashedPolyline (upper, isDepthHot ? white : ghostLine);
    pen.dashedPolyline (lower, isDepthHot ? white : ghostLine);
    if (state.isHot ("ddspDrift"))
        pen.polyline (drifting, amber, 1.4f);
    pen.polyline (held, state.isHot ("ddspJitter") ? white : trace, 1.7f, true);
    pen.polyline (released, traceDim, 1.4f);
}

inline void addVibratoHandles (PanelState& state, Pen& pen, View& view, const PitchPlot& plot, const PitchSettings& settings)
{
    const auto paintStart = [&] (float seconds, const char* id, const char* name, Anchor side)
    {
        if (seconds >= TestPhrase::length)
            return;
        constexpr float gap = 4.0f;
        const auto x = plot.xOf (seconds);
        pen.dashedLine ({ x, plot.top() + 24 }, { x, plot.bottom() }, guideLine, 1, 2, 3);
        view.tag (pen, side == Anchor::right ? x - gap : x + gap, plot.top() + 20, name, id, side);
    };
    const auto delay = settings.vibratoDelay, full = settings.fullVibratoTime();
    paintStart (delay, "ddspVibDelay", "delay", Anchor::right); // cada uno a su lado: con Fade In 0, las dos líneas coinciden
    paintStart (full, "ddspVibFade", "full", Anchor::left);
    view.handle (pen, { plot.xInside (delay), plot.bottom() - 2 }, "ddspVibDelay", nullptr, [&state, plot] (Point point) { state.set ("ddspVibDelay", plot.millisecondsAt (point.x)); });

    const auto note = full < TestPhrase::secondNote ? 0.0f : PitchCurve::interval;
    const auto fromControllers = settings.vibratoDepth - state.value ("ddspVibDepth");
    const Point depthPlace (plot.xOf (std::min (full, TestPhrase::noteOff)), plot.yOf (note + settings.vibratoDepth));
    view.handle (pen, depthPlace, "ddspVibDepth", "ddspVibFade", [&state, plot, delay, note, fromControllers] (Point point)
    {
        state.set ("ddspVibFade", plot.millisecondsAt (point.x) - 1000.0f * delay);
        state.set ("ddspVibDepth", plot.centsAt (point.y) - note - fromControllers);
    });
}

inline void addFallHandle (PanelState& state, Pen& pen, View& view, const PitchPlot& plot, const PitchSettings& settings)
{
    const Point place (plot.xInside (TestPhrase::noteOff + settings.fallTime), plot.yOf (PitchCurve::interval - settings.fall));
    view.tag (pen, place.x - 10, place.y + 4, "fall " + state.valueText ("ddspFall"), "ddspFall", Anchor::right);
    view.handle (pen, place, "ddspFall", "ddspFallTime", [&state, plot] (Point point)
    {
        state.set ("ddspFallTime", plot.millisecondsAt (point.x) - 1000.0f * TestPhrase::noteOff);
        state.set ("ddspFall", PitchCurve::interval - plot.centsAt (point.y));
    });
}

inline void addOvershootHandle (PanelState& state, Pen& pen, View& view, const PitchPlot& plot, const PitchSettings& settings)
{
    constexpr float shiftX = 26.0f, shiftY = 4.0f; // apartada de la de Glide
    const auto x = plot.xInside (TestPhrase::secondNote + settings.glide) + shiftX;
    const auto y = plot.yOf (PitchCurve::interval + settings.overshoot) - shiftY;
    view.tag (pen, x + 10, y + 3, "overshoot", "ddspOvershoot");
    view.handle (pen, { x, y }, "ddspOvershoot", nullptr, [&state, plot, shiftY] (Point point) { state.set ("ddspOvershoot", plot.centsAt (point.y + shiftY) - PitchCurve::interval); });
}

enum class PitchDetail { panel, dialog }; // el diálogo añade las asas de sus ajustes finos

inline void paintPitchPlot (PanelState& state, Pen& pen, View& view, float width, float height, PitchDetail detail)
{
    const PitchPlot plot (width, height);
    const PitchSettings settings (state);
    pen.text (8, 14, dotted ("f0 ~ E4 -> G4 legato ~ an input of the model"), Face::mono, trace);
    paintPitchGrid (pen, plot);
    paintPitchHighlight (state, pen, view, plot, settings);
    paintPitchCurve (state, pen, plot, settings);

    if (settings.hasScoop())
        view.tag (pen, plot.left() + 3, plot.yOf (-settings.scoop) + 13, "scoop", "ddspScoop");
    view.tag (pen, plot.xOf (TestPhrase::secondNote) - 5, plot.yOf (0.5f * PitchCurve::interval) + 3, "glide", "ddspGlide", Anchor::right);
    view.handle (pen, { plot.xOf (settings.scoopTime), plot.yOf (-settings.scoop) }, "ddspScoop", "ddspScoopTime", [&state, plot] (Point point)
    {
        state.set ("ddspScoopTime", plot.millisecondsAt (point.x));
        state.set ("ddspScoop", -plot.centsAt (point.y));
    });
    view.handle (pen, { plot.xInside (TestPhrase::secondNote + settings.glide), plot.yOf (PitchCurve::interval) }, "ddspGlide", nullptr, [&state, plot] (Point point)
    {
        state.set ("ddspGlide", plot.millisecondsAt (point.x) - 1000.0f * TestPhrase::secondNote);
    });
    addVibratoHandles (state, pen, view, plot, settings);
    if (detail == PitchDetail::dialog || settings.hasFall())
        addFallHandle (state, pen, view, plot, settings);
    if (detail == PitchDetail::dialog)
        addOvershootHandle (state, pen, view, plot, settings);
}

inline void paintPitch (PanelState& state, Pen& pen, View& view, float width, float height) { paintPitchPlot (state, pen, view, width, height, PitchDetail::panel); }
inline void paintPitchDetail (PanelState& state, Pen& pen, View& view, float width, float height) { paintPitchPlot (state, pen, view, width, height, PitchDetail::dialog); }

//==============================================================================
inline void paintVibratoValues (PanelState& state, Pen& pen, View&, float, float)
{
    const auto variation = state.value ("ddspVibRateVar"), depth = state.value ("ddspVibDepth"), delay = state.value ("ddspVibDelay");
    const auto range = variation > 0.0f ? " +/-" + number (15.0f * variation) + " %" : juce::String();
    const auto isRaised = state.vibratoDepth() > depth + 0.5f; // por la rueda o la presión
    paintLines (pen, 7, 17, 16, Face::mono,
                { { "rate   " + state.valueText ("ddspVibRate") + range, trace },
                  { "depth  +/-" + number (depth, 0) + " ct", trace },
                  { "now    +/-" + number (state.vibratoDepth(), 0) + " ct (wheel, AT)", isRaised ? amber : traceDim },
                  { "starts " + number (delay, 0) + " ms", traceDim },
                  { "full   " + number (delay + state.value ("ddspVibFade"), 0) + " ms", traceDim } });
}
} // namespace DdspUi
