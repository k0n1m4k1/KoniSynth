// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspPanel.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Vistas de las secciones Tone y Voices: espectro de la última trama, salida, voces y carga
namespace DdspUi
{
//==============================================================================
class SpectrumPlot // frecuencia logarítmica y dB respecto al armónico mayor
{
public:
    static constexpr float lowestHz = 30.0f, highestHz = 16000.0f, floorDb = -80.0f;

    SpectrumPlot (float width, float height)
        : frequencies { std::log (lowestHz), std::log (highestHz), 28.0f, width - 8 }, levels { 0.0f, floorDb, 22.0f, height - 20 }
    {
    }

    float left() const { return frequencies.firstPixel; }
    float right() const { return frequencies.lastPixel; }
    float top() const { return levels.firstPixel; }
    float bottom() const { return levels.lastPixel; }

    float xOf (float hz) const { return frequencies.pixelOf (std::log (clamp (hz, lowestHz, highestHz))); }
    float yOf (float db) const { return levels.pixelOf (clamp (db, floorDb, 0.0f)); }
    float frequencyAt (float x) const { return std::exp (frequencies.valueAt (x)); }
    float levelAt (float y) const { return levels.valueAt (y); }

private:
    Axis frequencies, levels;
};

inline void paintSpectrumGrid (Pen& pen, const SpectrumPlot& plot)
{
    for (const auto db : { -20.0f, -40.0f, -60.0f })
    {
        pen.line ({ plot.left(), plot.yOf (db) }, { plot.right(), plot.yOf (db) }, gridLine);
        pen.text (3, plot.yOf (db) + 3.5f, number (db, 0), Face::small);
    }
    for (const auto& [hz, name] : { std::pair { 100.0f, "100" }, std::pair { 1000.0f, "1k" }, std::pair { 10000.0f, "10k" } })
    {
        pen.line ({ plot.xOf (hz), plot.top() }, { plot.xOf (hz), plot.bottom() }, gridLine);
        pen.text (plot.xOf (hz), plot.bottom() + 13, name, Face::small, traceDim, Anchor::centre);
    }
}

inline float noiseLevel (const PanelState& state, size_t band, float loudest) // dB, sin el mando Noise
{
    constexpr float equivalentSine = 0.102f; // banda de 344,5 Hz de ruido uniforme (0,577 eficaz en 22,05 kHz)
    return decibel (equivalentSine * state.monitor().noise[band].load() / loudest);
}

inline void paintNoiseSpectrum (const PanelState& state, Pen& pen, const SpectrumPlot& plot, float loudest)
{
    constexpr float bandWidth = 344.53f;
    constexpr size_t numShown = 47; // hasta 16 kHz
    std::vector<Point> outline { { plot.left(), plot.bottom() } };
    for (size_t band = 0; band < numShown; ++band)
    {
        const auto centre = bandWidth * (float) band;
        const auto y = plot.yOf (noiseLevel (state, band, loudest) + state.value ("ddspNoise"));
        outline.push_back ({ plot.xOf (centre - 172.0f), y });
        outline.push_back ({ plot.xOf (centre + 172.0f), y });
    }
    outline.push_back ({ plot.right(), plot.bottom() });
    const auto isHot = state.isHot ("ddspNoise");
    const auto area = Pen::pathOf (outline, true);
    pen.fill (area, (isHot ? white : trace).withAlpha (isHot ? 0.2f : 0.1f));
    pen.stroke (area, isHot ? white : traceDim, 1);
}

inline void paintHarmonicSpectrum (const PanelState& state, Pen& pen, View& view, const SpectrumPlot& plot, float fundamental, float loudest)
{
    const auto& harmonics = state.monitor().harm;
    const auto colour = state.isHot ("ddspBright") ? white : trace;
    for (size_t index = 0; index < harmonics.size(); ++index)
    {
        const auto hz = (float) (index + 1) * fundamental;
        const auto db = decibel (harmonics[index].load() / loudest);
        if (hz >= SpectrumPlot::highestHz)
            break;
        if (db > SpectrumPlot::floorDb)
            pen.line ({ plot.xOf (hz), plot.bottom() }, { plot.xOf (hz), plot.yOf (db) }, colour, index < 20 ? 1.5f : 1.0f);
    }
    const auto limit = state.choice ("ddspHarmonics");
    const auto limitHz = (float) limit * fundamental;
    if (limit >= (int) harmonics.size() || limitHz >= SpectrumPlot::highestHz)
        return;
    const auto x = plot.xOf (1.02f * limitHz);
    pen.dashedLine ({ x, plot.top() }, { x, plot.bottom() }, state.isHot ("ddspHarmonics") ? white : amber, 1, 3, 2);
    view.tag (pen, x + 3, plot.top() + 9, juce::String (limit) + " harm.", "ddspHarmonics");
}

inline void addToneHandles (PanelState& state, Pen& pen, View& view, const SpectrumPlot& plot, float fundamental, float loudest)
{
    constexpr float tiltLevel = -10.0f, tiltHz = 8000.0f, formantHz = 1000.0f, noiseHz = 4000.0f; // dónde va cada asa
    constexpr size_t noiseBand = 12;
    const auto tiltOctaves = std::log2 (tiltHz / fundamental);
    const Point tiltEnd (plot.xOf (tiltHz), plot.yOf (tiltLevel + state.value ("ddspBright") * tiltOctaves));
    pen.dashedLine ({ plot.xOf (fundamental), plot.yOf (tiltLevel) }, tiltEnd, state.isHot ("ddspBright") ? white : amber, 1.2f, 6, 3);
    view.tag (pen, tiltEnd.x - 8, tiltEnd.y + 14, "tilt", "ddspBright", Anchor::right);

    const auto formantY = plot.bottom() - 10;
    const auto formantX = plot.xOf (formantHz * std::pow (2.0f, state.value ("ddspFormant") / 12.0f));
    pen.line ({ plot.xOf (formantHz), formantY }, { formantX, formantY }, amber, 1.4f);
    view.tag (pen, formantX + 9, plot.bottom() - 6, "formant " + state.valueText ("ddspFormant"), "ddspFormant");

    view.handle (pen, tiltEnd, "ddspBright", nullptr, [&state, plot, tiltOctaves] (Point point) { state.set ("ddspBright", (plot.levelAt (point.y) - tiltLevel) / tiltOctaves); });
    view.handle (pen, { formantX, formantY }, "ddspFormant", nullptr, [&state, plot] (Point point) { state.set ("ddspFormant", 12.0f * std::log2 (plot.frequencyAt (point.x) / formantHz)); });

    const auto learned = noiseLevel (state, noiseBand, loudest);
    const auto noiseY = plot.yOf (learned + state.value ("ddspNoise"));
    view.tag (pen, plot.xOf (noiseHz) - 9, noiseY + 4, "noise", "ddspNoise", Anchor::right);
    view.handle (pen, { plot.xOf (noiseHz), noiseY }, "ddspNoise", nullptr, [&state, plot, learned] (Point point) { state.set ("ddspNoise", plot.levelAt (point.y) - learned); });
}

inline void paintSpectrum (PanelState& state, Pen& pen, View& view, float width, float height)
{
    const SpectrumPlot plot (width, height);
    const auto fundamental = std::max (16.0f, state.monitor().f0.load());
    const auto loudest = Pipeline::loudestHarmonic (state);
    juce::String title = "SPECTRUM ~ no model";
    if (state.family().isLoaded)
        title = "SPECTRUM ~ " + noteName (midiOf (fundamental)) + (state.isPlaying() ? " ~ playing" : " ~ test note");
    pen.text (8, 14, dotted (title), Face::mono, trace);
    paintSpectrumGrid (pen, plot);
    if (state.family().isLoaded)
        paintNoiseSpectrum (state, pen, plot, loudest);
    paintHarmonicSpectrum (state, pen, view, plot, fundamental, loudest);
    addToneHandles (state, pen, view, plot, fundamental, loudest);
}

//==============================================================================
inline void paintOutputMeter (PanelState& state, Pen& pen, View&, float, float)
{
    constexpr float top = 17.0f, tallest = 48.0f, rangeDb = 48.0f;
    const auto& live = state.liveMonitor();
    const auto levelOf = [&state] (const std::atomic<float>& peak) { return state.isPlaying() ? decibel (peak.load()) : -90.0f; };
    const auto left = levelOf (live.peakL), right = levelOf (live.peakR);
    const auto paintBar = [&pen] (float x, float level)
    {
        const auto height = tallest * clamp01 (1.0f + level / rangeDb);
        pen.rect (x, top, 12, tallest, Colour (0xff0e1a12));
        pen.rect (x, top + tallest - height, 12, height, green.withAlpha (0.85f));
    };
    pen.text (29, 12, "OUT", Face::small, traceDim, Anchor::centre);
    paintBar (12, left);
    paintBar (32, right);
    pen.text (29, 76, state.isPlaying() ? number (std::max (left, right)) : juce::String ("silent"), Face::small, state.isPlaying() ? green : amber, Anchor::centre);
}

inline void paintVoiceSlots (PanelState& state, Pen& pen, View&, float, float)
{
    constexpr int numSlots = 16, perRow = 8;
    const auto notes = state.heldNotes();
    const auto allowed = state.choice ("ddspPolyMode") == 0 ? state.choice ("ddspVoices") : 1;
    for (int slot = 0; slot < numSlots; ++slot)
    {
        const Skin::ScreenScope screenColours; // casillas de pantalla; el pie va sobre la placa
        const auto x = 35.5f * (float) (slot % perRow), y = 20.0f * (float) (slot / perRow);
        const auto isUsed = slot < (int) notes.size(), isAllowed = slot < allowed;
        auto fill = Colour (isAllowed ? 0xff14232a : 0xff111417);
        if (isUsed)
            fill = green;
        pen.rect (x, y, 31, 16, fill, 2);
        pen.frame (x, y, 31, 16, isAllowed ? controlFrame : Colour (0xff2a2f36), 2);
        if (isUsed)
            pen.text (x + 15.5f, y + 11.5f, noteName ((float) notes[(size_t) slot].note), Face::small, dark, Anchor::centre);
    }
    pen.text (0, 54, dotted (juce::String ((int) notes.size()) + " held ~ " + juce::String (allowed) + " allowed ~ 16 max"), Face::tiny, captionText);
}

//==============================================================================
inline juce::String counted (int count, const juce::String& singular, const juce::String& plural) { return juce::String (count) + " " + (count == 1 ? singular : plural); }

inline void paintLoad (PanelState& state, Pen& pen, View&, float, float)
{
    constexpr float left = 9.0f, barWidth = 266.0f, mostInstances = 64.0f;
    constexpr float gigaflopsPerInstance = 0.2335f, megaPartialsPerInstance = 3.528f; // 4,67 MFLOP x 50 tramas/s; 80 armónicos x 44,1 kHz
    const auto& live = state.liveMonitor();
    const auto instances = live.instances.load(), cap = state.choice ("ddspMaxInstances"), dropped = live.dropped.load();
    pen.rect (8, 8, 268, 18, dark, 3);
    pen.frame (8, 8, 268, 18, controlFrame);
    pen.rect (left, 9, barWidth * clamp01 ((float) instances / mostInstances), 16, green.withAlpha (0.45f));
    const auto x = left + barWidth * (float) cap / mostInstances;
    pen.fill (Pen::pathOf ({ { x - 4, 4 }, { x + 4, 4 }, { x, 9 } }, true), amber);
    pen.fill (Pen::pathOf ({ { x - 4, 30 }, { x + 4, 30 }, { x, 25 } }, true), amber);
    auto summary = juce::String (instances) + " instances ~ cap " + juce::String (cap);
    if (dropped > 0)
        summary << " ~ " << dropped << " dropped";
    pen.text (14, 21, dotted (summary), Face::mono, white);

    constexpr int satbOnly = 1;
    const auto layers = state.isEnsembleOn() && state.choice ("ddspEnsMode") != satbOnly ? state.choice ("ddspEnsSize") : 1;
    int loadedFamilies = 0;
    juce::int64 bytes = 0;
    for (const auto& info : state.families)
    {
        if (! info.isLoaded)
            continue;
        ++loadedFamilies;
        bytes += (juce::int64) info.parameters * (juce::int64) sizeof (float);
    }
    paintLines (pen, 8, 48, 18, Face::small,
                { { "each note = " + counted (layers, "instance", "instances"), trace },
                  { "decoder   " + number ((float) instances * gigaflopsPerInstance) + " GFLOP/s (0.23 each)", trace },
                  { "osc bank  " + number ((float) instances * megaPartialsPerInstance, 0) + " M partial-samples/s", traceDim },
                  { "weights   " + counted (loadedFamilies, "family, ", "families, ") + number ((float) bytes / 1.0e6f) + " MB in memory", trace },
                  { "latency   noise FIR 1.45 ms + audio buffer", traceDim } });
}
} // namespace DdspUi
