// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspPanel.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Vistas de la sección Model: estado, ficha del fichero, familias cargadas y cómo suena una trama
namespace DdspUi
{
inline juce::String statusText (const PanelState& state)
{
    const auto instances = state.liveMonitor().instances.load();
    if (! state.family().isLoaded)
        return "silent";
    if (instances == 0)
        return "loaded ~ idle";
    return "running ~ " + juce::String (instances) + (instances == 1 ? " instance" : " instances");
}

inline void paintStatus (PanelState& state, Pen& pen, View&, float width, float)
{
    pen.led ({ 8.0f, 12.0f }, state.isPlaying(), green);
    pen.text (19, 16, dotted (statusText (state)), Face::tiny, state.family().isLoaded ? labelText : amber);
    const juce::String math = state.koni.isDdspNative() ? "Native" : "Portable";
    pen.text (width, 16, dotted ("Neural Differentiable DSP ~ technique 2020 ~ math " + math), Face::tiny, captionText, Anchor::right);
}

//==============================================================================
inline void paintMissingModel (PanelState& state, Pen& pen)
{
    const auto isAnyLoaded = state.isAnyLoaded();
    const auto title = isAnyLoaded ? juce::String (familyNames[state.familyIndex()]).toUpperCase() + ": NO MODEL" : juce::String ("NO MODEL LOADED");
    pen.text (12, 46, title, Face::title, amber);
    paintLines (pen, 12, 70, 16, Face::mono,
                { { "The engine is silent until a model file is loaded,", brightText },
                  { "as a ROM-based engine without its ROM.", brightText },
                  { "", softText },
                  { "Models are not inside the plugin: download one with", softText },
                  { "Get models..., then Load... it. The folder is remembered", softText },
                  { "as a global setting; presets keep Family and Register.", softText } });
    constexpr int longestStatus = 72;
    if (isAnyLoaded)
        pen.text (12, 170, state.koni.getDdspStatus().substring (0, longestStatus), Face::small, amber);
}

inline juce::String controlsText (const PanelState& state) // lo que declara el modelo
{
    const auto& info = state.family();
    const auto colours = juce::String (info.colours.size());
    if (state.familyIndex() == voicesFamily)
        return "Vowel " + colours + " ~ Technique " + juce::String (info.techniques.size()) + " ~ Effort 3";
    return "Technique " + colours + " ~ Effort 3";
}

inline void paintModelCard (PanelState& state, Pen& pen, View&, float, float)
{
    pen.text (8, 14, dotted ("MODEL FILE ~ a separate download, loaded like a ROM"), Face::mono, trace);
    const auto& info = state.family();
    if (! info.isLoaded)
    {
        paintMissingModel (state, pen);
        return;
    }

    const auto megabytes = number ((float) info.bytes / 1.0e6f, 2);
    const std::pair<const char*, TextLine> rows[] = {
        { "FILE", { info.file, white } },
        { "MODELS", { juce::String (familyNames[state.familyIndex()]) + " ~ KoniSynth models 2026 ~ v" + info.version, trace } },
        { "SIZE", { megabytes + " MB ~ " + (info.isFloat16 ? "float16" : "float32"), trace } },
        { "NETWORK", { juce::String (info.parameters) + " parameters", trace } },
        { "FRAMES", { "50 /s ~ hop 882 at 44.1 kHz ~ noise FIR +1.45 ms", traceDim } },
        { "CONTROLS", { controlsText (state), trace } } };
    constexpr float nameX = 10.0f, valueX = 76.0f;
    auto y = 34.0f;
    for (const auto& [name, value] : rows)
    {
        pen.text (nameX, y, name, Face::small);
        pen.text (valueX, y, dotted (value.text), Face::mono, value.colour);
        y += 16.0f;
    }
    pen.text (nameX, y + 2, "LICENSE", Face::small);
    pen.licence (valueX, y - 10, info.license, false);
    pen.text (nameX, y + 22, "DATA", Face::small);
    if (state.familyIndex() == voicesFamily)
    {
        pen.text (valueX, y + 22, "credit: VocalSet 1.2 + GTSinger", Face::mono, softText);
        return;
    }
    pen.text (valueX, y + 22, "credit: RWC Music Database: Musical Instrument", Face::mono, softText);
    pen.text (valueX, y + 35, "Sound (Zenodo 17170844)", Face::small, softText);
}

//==============================================================================
inline void paintFamilyKey (Pen& pen, const FamilyInfo& info, int family, bool isChosen, float y, float width)
{
    const Colour missing (0xff7a838d);
    auto colour = info.isLoaded ? keyText : missing;
    if (isChosen)
        colour = white;
    pen.rect (0.0f, y - 1.0f, width, 30.0f, juce::Colours::black.withAlpha (0.55f), 4.0f);
    pen.key ({ 1.0f, y, width - 2.0f, 28.0f }, isChosen);
    pen.keyLed ({ 10.0f, y + 14.0f }, isChosen);
    pen.icon (familyIcon (family), 19, y + 7, colour);
    pen.text (48, y + 18, familyNames[family], Face::button, colour);
    pen.text (116, y + 18, juce::String ((int) info.registers.size()) + " reg.", Face::small);
    if (! info.isLoaded)
    {
        pen.text (153, y + 18, "not loaded", Face::small, missing);
        return;
    }
    pen.licence (153, y + 7, info.license, true);
    pen.text (width - 6, y + 18, info.isFloat16 ? "fp16" : "fp32", Face::small, trace, Anchor::right);
}

inline void paintFamilies (PanelState& state, Pen& pen, View& view, float width, float)
{
    constexpr float spacing = 33.0f;
    const Skin::ScreenScope screenColours; // teclas como las de SegmentedChoice: oscuras en todos los skins
    for (int family = 0; family < numFamilies; ++family)
    {
        const auto y = spacing * (float) family;
        paintFamilyKey (pen, state.families[(size_t) family], family, state.familyIndex() == family, y, width);
        view.clickArea ({ 0.0f, y, width, 28.0f }, [&state, family] (bool) { state.choose ("ddspFamily", (float) family); });
    }
}

//==============================================================================
// Una trama, de izquierda a derecha: entradas, red, 80 armónicos y 65 bandas de ruido, audio. Cada parte se enciende con los
// mandos que actúan en ella
namespace Pipeline
{
inline constexpr float inputLeft = 10.0f, inputRight = 138.0f, outputLeft = 348.0f, outputWidth = 232.0f, audioLeft = 600.0f;
inline const Colour articulationColour { 0xffffb35c };

inline void paintHistory (Pen& pen, const std::array<float, 30>& history, float top, Axis scale, Colour colour) // en escalones, uno por trama
{
    constexpr float stepWidth = (inputRight - inputLeft) / 30.0f;
    std::vector<Point> steps;
    for (size_t index = 0; index < history.size(); ++index)
    {
        const auto x = inputLeft + stepWidth * (float) index;
        const auto y = top + clamp (scale.pixelOf (history[index]), 0.0f, 13.0f);
        steps.push_back ({ x, y });
        steps.push_back ({ x + stepWidth, y });
    }
    pen.polyline (steps, colour, 1.2f);
}

template <typename Values>
void paintVector (Pen& pen, const Values& values, size_t first, size_t count, float baseline, float barWidth, Colour colour, const std::function<float (size_t)>& xOf)
{
    constexpr float tallest = 9.0f;
    auto peak = 1.0e-3f;
    for (size_t index = 0; index < count; ++index)
        peak = std::max (peak, std::abs (values[first + index].load()));
    for (size_t index = 0; index < count; ++index)
    {
        const auto height = tallest * values[first + index].load() / peak; // negativa, hacia abajo
        pen.rect (xOf (index), baseline - std::max (height, 0.0f), barWidth, std::max (1.0f, std::abs (height)), colour.withAlpha (0.85f));
    }
    pen.line ({ inputLeft, baseline }, { inputRight, baseline }, traceFaint);
}

inline void paintInputs (const PanelState& state, Pen& pen)
{
    const auto& sound = state.monitor();
    const auto frequency = std::max (16.0f, sound.f0.load());
    const auto note = midiOf (frequency);
    const auto level = sound.db.load();
    const auto isPitchHot = state.isAnyHot ({ "ddspVibRate", "ddspVibDepth", "ddspVibDelay", "ddspVibFade", "ddspGlide", "ddspScoop", "ddspDrift", "ddspOctave" });
    const auto isLevelHot = state.isAnyHot ({ "ddspLevel", "ddspAttack", "ddspDecay", "ddspSustain", "ddspRelease", "ddspVelLoud", "ddspTimbreFollow", "ddspExprDepth" });
    const auto isRegisterHot = state.isAnyHot ({ "ddspRegister", "ddspCharacter", "ddspRegisterB", "ddspRegBlend", "ddspFamily" });
    const auto isArticulationHot = state.isAnyHot ({ "ddspColorFrom", "ddspColorTo", "ddspColorMorph", "ddspColorModSrc", "ddspColorModDepth", "ddspColorModRate",
                                                     "ddspTechA", "ddspTechB", "ddspTechBlend", "ddspEffort", "ddspVelEffort" });
    const auto title = [&pen] (float y, const juce::String& text, bool isHot) { pen.text (inputLeft, y, dotted (text), Face::small, isHot ? white : softText); };
    const auto historyOf = [&state] (const std::array<float, 30>& history, float now)
    {
        std::array<float, 30> still;
        still.fill (now);
        return state.isPlaying() ? history : still;
    };

    title (30, "f0 " + noteName (note) + " " + number (frequency) + " Hz", isPitchHot);
    paintHistory (pen, historyOf (state.noteHistory, note), 35, { note + 1.2f, note - 1.2f, 0.0f, 13.0f }, isPitchHot ? white : trace);
    title (64, "loudness " + number (level) + " dB", isLevelHot);
    paintHistory (pen, historyOf (state.levelHistory, level), 69, { 0.0f, -60.0f, 0.0f, 13.0f }, isLevelHot ? white : trace);

    title (98, "register vector ~ 8", isRegisterHot);
    paintVector (pen, sound.style, 0, 8, 114, 10, isRegisterHot ? white : trace, [] (size_t index) { return 14.0f + 15.5f * (float) index; });
    title (136, "articulation ~ 9 values", isArticulationHot);
    paintVector (pen, sound.style, 8, 9, 152, 9, isArticulationHot ? white : articulationColour, [] (size_t index)
    {
        constexpr size_t firstTechnique = 4, firstEffort = 7; // tres grupos, separados 5 px
        const auto gaps = (index >= firstTechnique ? 1 : 0) + (index >= firstEffort ? 1 : 0);
        return 14.0f + 12.0f * (float) index + 5.0f * (float) gaps;
    });
    pen.text (inputLeft, 172, dotted (state.family().techniques.isEmpty() ? "technique ~ effort" : "vowel ~ tech ~ effort"), Face::small);
}

inline void paintNetwork (const PanelState& state, Pen& pen) // activaciones de verdad: 5 de la primera capa, 7 de la memoria de la GRU y 5 de la última
{
    struct Layer
    {
        float x;
        int count;
        const char* name;
    };
    static constexpr Layer layers[] = { { 182.0f, 5, "MLP" }, { 232.0f, 7, "GRU 512" }, { 282.0f, 5, "MLP" } };
    const auto nodeOf = [] (const Layer& layer, int index) { return Point (layer.x, 40.0f + ((float) index + 0.5f) * 112.0f / (float) layer.count); };

    for (const auto y : { 42.0f, 74.0f, 112.0f, 146.0f })
        pen.line ({ 140, y }, { 176, 96 }, traceFaint, 0.8f);
    for (size_t layer = 0; layer + 1 < std::size (layers); ++layer)
        for (int from = 0; from < layers[layer].count; ++from)
            for (int to = 0; to < layers[layer + 1].count; ++to)
                pen.line (nodeOf (layers[layer], from), nodeOf (layers[layer + 1], to), Colour (0xff16313d), 0.7f);

    const auto& activity = state.monitor().activity;
    size_t first = 0;
    for (const auto& layer : layers)
    {
        auto strongest = 1.0e-3f; // cada columna, a su máximo
        for (int index = 0; index < layer.count; ++index)
            strongest = std::max (strongest, std::abs (activity[first + (size_t) index].load()));
        for (int index = 0; index < layer.count; ++index)
        {
            const auto centre = nodeOf (layer, index);
            pen.dot (centre, 5, dark);
            pen.dot (centre, 5, trace.withAlpha (0.1f + 0.9f * std::abs (activity[first + (size_t) index].load()) / strongest));
            pen.ring (centre, 5, traceDim, 0.8f);
        }
        pen.text (layer.x, 166, layer.name, Face::small, traceDim, Anchor::centre);
        first += (size_t) layer.count;
    }
    pen.svg ("M238,40 C252,24 212,24 226,40", 0, 0, trace, 1.1f);
    pen.text (260, 30, "memory", Face::small);
    pen.text (238, 180, dotted ("2.34 M weights ~ 4.67 MFLOP/frame"), Face::small, softText, Anchor::centre);
}

inline float loudestHarmonic (const PanelState& state)
{
    auto loudest = 1.0e-6f;
    for (const auto& amplitude : state.monitor().harm)
        loudest = std::max (loudest, amplitude.load());
    return loudest;
}

inline void paintOutputs (const PanelState& state, Pen& pen, float loudest) // en dB respecto al armónico mayor, 60 dB de alto
{
    constexpr float harmonicBase = 92.0f, noiseBase = 166.0f, right = outputLeft + outputWidth;
    const auto& sound = state.monitor();
    const auto isHarmonicHot = state.isAnyHot ({ "ddspBright", "ddspHarmonics", "ddspFormant" });
    const auto isNoiseHot = state.isHot ("ddspNoise");
    pen.arrow (292, 66, outputLeft - 4);
    pen.arrow (292, 140, outputLeft - 4);
    pen.text (outputLeft, 30, dotted ("harmonic amplitudes ~ 80"), Face::small, isHarmonicHot ? white : softText);
    pen.text (outputLeft, 110, dotted ("noise bands ~ 65 x 344.5 Hz"), Face::small, isNoiseHot ? white : softText);

    const auto harmonicWidth = outputWidth / (float) sound.harm.size();
    for (size_t index = 0; index < sound.harm.size(); ++index)
    {
        const auto height = 54.0f * clamp (1.0f + decibel (sound.harm[index].load() / loudest) / 60.0f, 0.02f, 1.0f);
        const auto x = outputLeft + ((float) index + 0.5f) * harmonicWidth;
        pen.line ({ x, harmonicBase }, { x, harmonicBase - height }, isHarmonicHot ? white : trace, 1.8f);
    }
    const auto noiseGain = std::pow (10.0f, state.value ("ddspNoise") / 20.0f);
    const auto bandWidth = outputWidth / (float) sound.noise.size();
    for (size_t index = 0; index < sound.noise.size(); ++index)
    {
        const auto height = 44.0f * clamp01 (1.0f + decibel (noiseGain * sound.noise[index].load() / loudest) / 60.0f);
        pen.rect (outputLeft + (float) index * bandWidth, noiseBase - height, bandWidth - 0.8f, height, (isNoiseHot ? white : noiseColour).withAlpha (0.45f));
    }
    pen.line ({ outputLeft, harmonicBase }, { right, harmonicBase }, traceFaint);
    pen.line ({ outputLeft, noiseBase }, { right, noiseBase }, traceFaint);
    pen.arrow (right + 4, 66, audioLeft - 2);
    pen.arrow (right + 4, 140, audioLeft - 2);
}

inline void paintAudio (const PanelState& state, Pen& pen, float loudest) // dos periodos de la suma de esos armónicos
{
    constexpr int samplesPerPeriod = 55, numSamples = 2 * samplesPerPeriod + 1;
    constexpr float inaudible = 1.0e-3f, axisY = 75.0f;
    std::array<float, numSamples> samples {};
    const auto& harmonics = state.monitor().harm;
    for (size_t index = 0; index < harmonics.size(); ++index)
    {
        const auto amplitude = harmonics[index].load() / loudest;
        if (amplitude <= inaudible)
            continue;
        const auto step = juce::MathConstants<float>::twoPi * (float) (index + 1) / (float) samplesPerPeriod;
        for (int sample = 0; sample < numSamples; ++sample)
            samples[(size_t) sample] += amplitude * std::sin (step * (float) sample);
    }
    auto peak = 1.0e-6f;
    for (const auto sample : samples)
        peak = std::max (peak, std::abs (sample));
    std::vector<Point> wave;
    for (int sample = 0; sample < numSamples; ++sample)
        wave.push_back ({ audioLeft + (float) sample, axisY - 34.0f * samples[(size_t) sample] / peak });

    pen.line ({ audioLeft, axisY }, { audioLeft + (float) (numSamples - 1), axisY }, traceFaint);
    pen.polyline (wave, trace, 1.2f, true);
    pen.text (audioLeft, 30, dotted ("audio ~ 2 periods"), Face::small);
    paintLines (pen, audioLeft, 128, 12, Face::small,
                { { "oscillator bank", screenText }, { "+ filtered noise", screenText }, { "FIR: +1.45 ms", screenText }, { "-> Tone -> effects", screenText } });
}
} // namespace Pipeline

inline void paintPipeline (PanelState& state, Pen& pen, View&, float width, float height)
{
    pen.text (8, 14, dotted ("HOW IT SOUNDS ~ one frame every 20 ms"), Face::mono, trace);
    if (! state.family().isLoaded)
    {
        pen.text (0.5f * width, 0.5f * height + 6, "NO MODEL LOADED", Face::title, amber, Anchor::centre);
        return;
    }
    const auto& sound = state.monitor();
    const auto family = juce::jlimit (0, numFamilies - 1, sound.family.load());
    const auto& registers = state.families[(size_t) family].registers;
    const auto& soundingRegister = registers[(size_t) juce::jlimit (0, (int) registers.size() - 1, sound.reg.load())];
    const auto source = juce::String (state.isPlaying() ? "playing " : "test note ") + noteName (midiOf (std::max (16.0f, sound.f0.load())));
    pen.text (width - 8, 14, dotted (source + " ~ " + shortFamilyNames[family] + " " + soundingRegister.name), Face::small, state.isPlaying() ? green : softText, Anchor::right);

    const auto loudest = Pipeline::loudestHarmonic (state);
    Pipeline::paintInputs (state, pen);
    Pipeline::paintNetwork (state, pen);
    Pipeline::paintOutputs (state, pen, loudest);
    Pipeline::paintAudio (state, pen, loudest);
}
} // namespace DdspUi
