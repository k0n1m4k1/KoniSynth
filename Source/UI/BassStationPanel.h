// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Panel del Novation Bass Station Rack (motor 21). Arriba, su frontal con cada mando en su sitio; debajo, lo que no
// está en el aparato: entrada externa, polifonía y pantallas. Inventario y medidas en User/Bass Station/PANEL.md.
// La incluye
// KoniSynth.cpp tras UI/DevicePanel.h. No es una cabecera independiente.
#pragma once

#include "BassStationControls.h"

//==============================================================================
// Las curvas de las pantallas
namespace BassStationPlots
{
using Controls = BassStation::Controls;
using Area = juce::Rectangle<float>;

inline void stroke (juce::Graphics& g, const juce::Path& path, juce::Colour colour)
{
    g.setColour (colour);
    g.strokePath (path, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// Traza valueAt (0 a 1, de izquierda a derecha), que da de 0 (abajo) a 1 (arriba)
template <typename Function>
juce::Path plot (Area area, Function&& valueAt)
{
    constexpr int numPoints = 160;
    juce::Path path;
    for (int point = 0; point <= numPoints; ++point)
    {
        const auto across = (float) point / (float) numPoints;
        const auto height = juce::jlimit (0.0f, 1.0f, (float) valueAt (across));
        const auto position = area.getRelativePoint (across, 1.0f - height);
        if (point == 0)
            path.startNewSubPath (position);
        else
            path.lineTo (position);
    }
    return path;
}

inline float lfoShapeAt (BassStation::LfoShape shape, float cycles)
{
    const auto phase = cycles - std::floor (cycles);
    if (shape == BassStation::LfoShape::saw)
        return 1.0f - 2.0f * phase;
    if (shape == BassStation::LfoShape::triangle)
        return 1.0f - 4.0f * std::abs (phase - 0.5f);
    constexpr std::array<float, 8> steps { 0.3f, -0.8f, 0.9f, -0.2f, 0.6f, -0.5f, 0.1f, -1.0f }; // azar de muestra
    return steps[(size_t) std::floor (cycles) % steps.size()];
}

// La espera de DELAY y, después, el LFO
inline void lfo (juce::Graphics& g, Area area, const Controls& controls)
{
    const auto start = 0.06f * controls.lfoDelay;
    const auto numCycles = 0.8f * controls.lfoSpeed;
    const auto valueAt = [&] (float across)
    {
        if (across <= start || controls.lfoSpeed <= 0.0f)
            return 0.5f;
        return 0.5f + 0.45f * lfoShapeAt (controls.lfoShape, (across - start) * numCycles);
    };
    stroke (g, plot (area, valueAt), BassStationLook::title);
}

inline float oscillatorShapeAt (const BassStation::OscillatorKnobs& knobs, float cycles)
{
    const auto phase = cycles - std::floor (cycles);
    if (! knobs.isPulse)
        return phase;
    const auto isManual = knobs.pulseSource == BassStation::PulseSource::manual;
    const auto high = isManual ? 0.5f - 0.045f * (knobs.pulseWidth + 5.0f) : 0.5f; // de la mitad a un pulso fino
    return phase < high ? 1.0f : 0.0f;
}

// Las dos ondas, más tenue la que MIX deja fuera
inline void oscillators (juce::Graphics& g, Area area, const Controls& controls)
{
    constexpr float firstAlone = 3.1f, numCycles = 3.0f, faintest = 0.2f;
    const auto towardsSecond = juce::jlimit (0.0f, 1.0f, (controls.mix - firstAlone) / (10.0f - firstAlone));
    const auto semitones = (float) controls.semitone + 12.0f * (float) (controls.range - 1) + 0.1f * controls.detune;
    const std::array<float, 2> levels { 1.0f - towardsSecond, towardsSecond };
    const std::array<float, 2> ratios { 1.0f, std::exp2 (semitones / 12.0f) };
    for (size_t which = 0; which < 2; ++which)
    {
        const auto half = which == 0 ? area.removeFromTop (0.45f * area.getHeight()) : area.withTrimmedTop (8.0f);
        const auto valueAt = [&] (float across)
        {
            const auto cycles = across * numCycles;
            // Sincronizado, el 2 vuelve a empezar con cada ciclo del 1
            const auto own = which == 1 && controls.isSynced ? cycles - std::floor (cycles) : cycles;
            return oscillatorShapeAt (controls.oscillators[which], own * ratios[which]);
        };
        const auto alpha = juce::jmax (faintest, levels[which]);
        stroke (g, plot (half, valueAt), BassStationLook::title.withAlpha (alpha));
    }
}

// Respuesta de un filtro de dos o cuatro polos con ese corte y esa resonancia
inline float filterResponseAt (float across, float cutoff, float resonance, bool is12dB)
{
    constexpr float octavesShown = 10.0f, restingLevel = 0.62f, decibelsShown = 48.0f;
    const auto ratio = std::exp2 (octavesShown * (across - 0.1f * cutoff));
    const auto damping = 1.0f - 0.085f * resonance;
    const auto difference = 1.0f - ratio * ratio;
    const auto power = difference * difference + 2.0f * damping * damping * ratio * ratio;
    const auto numSections = is12dB ? 1.0f : 2.0f;
    return restingLevel - numSections * 10.0f * std::log10 (juce::jmax (1.0e-6f, power)) / decibelsShown;
}

// La respuesta en reposo y, en amarillo, adonde la lleva la envolvente 2
inline void filter (juce::Graphics& g, Area area, const Controls& controls)
{
    const auto draw = [&] (float cutoff, juce::Colour colour)
    {
        const auto valueAt = [&] (float across)
        {
            return filterResponseAt (across, cutoff, controls.resonance, controls.is12dB);
        };
        stroke (g, plot (area, valueAt), colour);
    };
    if (std::abs (controls.filterEnvelopeDepth) > 0.05f)
        draw (juce::jlimit (0.0f, 10.0f, controls.cutoff + controls.filterEnvelopeDepth),
              BassStationLook::utility.withAlpha (0.55f));
    draw (controls.cutoff, BassStationLook::title);
}

// Ataque, caída, sostenido y relajación, con la tecla suelta a tres cuartos del ancho
inline juce::Path envelopeOutline (Area area, const BassStation::EnvelopeKnobs& knobs)
{
    constexpr float longestStage = 0.03f, noteOff = 0.75f; // partes del ancho, por unidad del mando
    const auto attackEnd = longestStage * knobs.attack;
    const auto decayEnd = juce::jmin (noteOff, attackEnd + longestStage * knobs.decay);
    const auto sustain = 1.0f - 0.1f * knobs.sustain;
    juce::Path path;
    path.startNewSubPath (area.getBottomLeft());
    path.lineTo (area.getRelativePoint (attackEnd, 0.0f));
    path.lineTo (area.getRelativePoint (decayEnd, sustain));
    path.lineTo (area.getRelativePoint (noteOff, sustain));
    path.lineTo (area.getRelativePoint (noteOff + 0.025f * knobs.release, 1.0f));
    return path;
}

inline void envelopes (juce::Graphics& g, Area area, const Controls& controls)
{
    stroke (g, envelopeOutline (area, controls.envelopes[1]), BassStationLook::utility.withAlpha (0.7f));
    stroke (g, envelopeOutline (area, controls.envelopes[0]), BassStationLook::title);
}
} // namespace BassStationPlots

//==============================================================================
class BassStationPanel : public DevicePanel
{
public:
    explicit BassStationPanel (KoniSynthProcessor& processorToUse)
        : DevicePanel (processorToUse, { 0.0f, 0.0f, designWidth, designHeight }, juce::Colour (0xff131416))
    {
        parameters.bind ([this] (const juce::String& id) { return processor.apvts.getRawParameterValue (id); });
        addUtilities();
        addLfo();
        addOscillators();
        addModulation();
        addFilter();
        addEnvelopes();
        addExtras();
        showEditedParts();
    }

protected:
    void refresh() override
    {
        DevicePanel::refresh();
        copyFirstEnvelope();
        showEditedParts();
        const auto controls = parameters.read();
        const auto program = BassStation::programFrom (controls);
        if (program == shownProgram)
            return;
        shownProgram = program;
        for (auto* screen : screens)
            screen->show (controls);
    }

    void paintDevice (juce::Graphics& g) override
    {
        const juce::Rectangle<float> front (0.0f, 0.0f, designWidth, frontHeight);
        const juce::Colour lighter (0xff2c2d2f), darker (0xff1b1c1e);
        g.setGradientFill (juce::ColourGradient::vertical (lighter, darker, front));
        g.fillRoundedRectangle (front, 6.0f);
        for (const auto& section : sections())
            paintSection (g, section);
        paintBrand (g);

        const auto strip = juce::Rectangle<float>::leftTopRightBottom (4.0f, frontHeight + 8.0f, designWidth - 4.0f,
                                                                       designHeight - 4.0f);
        DeviceDraw::dashedBox (g, strip, 5.0f, BassStationLook::title.withAlpha (0.6f), 1.2f);
        DeviceDraw::TextStyle style;
        style.size = 9.5f;
        style.colour = BassStationLook::utility;
        style.anchor = Anchor::start;
        DeviceDraw::text (g, strip.getPosition().translated (12.0f, 17.0f), "NOT ON THE ORIGINAL", style);
    }

private:
    using Anchor = DeviceDraw::Anchor;
    using Knobs = std::vector<BassStationKnob*>;

    // Las cinco perillas de una envolvente, como acaban sus ids
    static constexpr std::array<const char*, 5> stages { "Attack", "Decay", "Sustain", "Release", "Velocity" };

    static constexpr float designWidth = 1600.0f;
    static constexpr float designHeight = 528.0f; // la forma del módulo con la ventana maximizada (PanelProportions)
    static constexpr float frontHeight = 316.0f;
    static constexpr float knobRow = 72.0f;     // centros de las perillas
    static constexpr float bandTop = 122.0f;    // banda clara con sus nombres
    static constexpr float titleRow = 170.0f;   // nombre de la sección
    static constexpr float switchRow = 208.0f;  // centros de los conmutadores
    static constexpr float captionRow = 256.0f; // y sus nombres

    //==============================================================================
    // Serigrafía
    struct Caption
    {
        float x;
        const char* text;
    };

    struct FrontSection
    {
        float left;
        float right;
        const char* title;
        std::vector<Caption> knobs;
        std::vector<Caption> switches;
    };

    static const std::vector<FrontSection>& sections()
    {
        static const std::vector<FrontSection> all {
            { 20.0f, 164.0f, "", { { 56.0f, "VOLUME" }, { 128.0f, "PORTAMENTO" } }, {} },
            { 168.0f, 500.0f, "", {}, {} },
            { 504.0f, 636.0f, "LFO", { { 538.0f, "SPEED" }, { 602.0f, "DELAY" } },
              { { 538.0f, "SPEED" }, { 598.0f, "SHAPE" } } },
            { 640.0f, 714.0f, "OSC 1", { { 677.0f, "MIX" } }, { { 677.0f, "WAVEFORM" } } },
            { 718.0f, 850.0f, "OSC 2", { { 751.0f, "DETUNE" }, { 817.0f, "SEMI-TONE" } },
              { { 755.0f, "RANGE" }, { 818.0f, "WAVEFORM" } } },
            { 854.0f, 1050.0f, "OSC 1-2 MOD/SYNC.",
              { { 886.0f, "ENVELOPE" }, { 951.0f, "LFO" }, { 1016.0f, "PULSE WIDTH" } },
              { { 886.0f, "OSC1-2 SYNC" }, { 947.0f, "OSCILLATOR" }, { 1012.0f, "PWM SOURCE" } } },
            { 1054.0f, 1250.0f, "FILTER",
              { { 1086.0f, "FREQUENCY" }, { 1152.0f, "RESONANCE" }, { 1217.0f, "MOD DEPTH" } },
              { { 1086.0f, "CUT-OFF" }, { 1211.0f, "MOD SOURCE" } } },
            { 1254.0f, 1580.0f, "ENVELOPES",
              { { 1288.0f, "ATTACK" }, { 1352.0f, "DECAY" }, { 1416.0f, "SUSTAIN" }, { 1480.0f, "RELEASE" },
                { 1544.0f, "VELOCITY" } },
              { { 1296.0f, "ENVELOPE" }, { 1416.0f, "TRIGGERING" } } },
        };
        return all;
    }

    static void paintSection (juce::Graphics& g, const FrontSection& section)
    {
        const auto frame = juce::Rectangle<float>::leftTopRightBottom (section.left, 12.0f, section.right,
                                                                       frontHeight - 12.0f);
        g.setColour (juce::Colour (0xff8d8e8a));
        g.drawRect (frame, 1.0f);
        if (! section.knobs.empty())
        {
            g.setColour (BassStationLook::band);
            g.fillRect (frame.withY (bandTop).withHeight (18.0f));
        }
        for (const auto& [x, text] : section.knobs)
            BassStationLook::label (g, { x, bandTop + 13.0f }, text, 9.5f, juce::Colour (0xff1a1b1c));
        BassStationLook::label (g, { frame.getCentreX(), titleRow }, section.title, 16.0f, BassStationLook::title);
        for (const auto& [x, text] : section.switches)
            BassStationLook::label (g, { x, captionRow }, text, 9.0f, BassStationLook::ink);
    }

    // En texto corriente: no se copian los logotipos
    static void paintBrand (juce::Graphics& g)
    {
        BassStationLook::label (g, { 450.0f, 46.0f }, "novation", 20.0f, BassStationLook::ink);
        BassStationLook::label (g, { 1524.0f, 214.0f }, "BassStation", 17.0f, BassStationLook::title);
        BassStationLook::label (g, { 1544.0f, 234.0f }, "Rack", 15.0f, BassStationLook::utility);
        BassStationLook::label (g, { 1498.0f, 290.0f }, "ANALOGUE SYNTHESISER MODULE", 8.5f, BassStationLook::ink);
        BassStationLook::label (g, { 294.0f, 294.0f }, "DATA ENTRY", 9.5f, BassStationLook::ink);
    }

    //==============================================================================
    // Mandos del frontal
    BassStationKnob& addKnob (const juce::String& id, const juce::String& name, float x, const char* lowest = "0",
                              const char* highest = "10")
    {
        return add<BassStationKnob> (id, name, BassStationKnob::Look { { x, knobRow }, lowest, highest });
    }

    BassStationKnob& addBipolarKnob (const juce::String& id, const juce::String& name, float x)
    {
        return addKnob (id, name, x, "-5", "+5");
    }

    BassStationSwitch& addSwitch (const juce::String& id, const juce::String& name, float x,
                                  const juce::StringArray& labels, const std::vector<int>& options,
                                  float spacing = 20.0f)
    {
        return add<BassStationSwitch> (id, name, BassStationSlot { { x, switchRow }, labels, spacing }, options);
    }

    // Las utilidades del teclado, con la numeración del aparato
    void addUtilities()
    {
        struct Utility
        {
            const char* id;
            const char* name;
            const char* caption;
        };
        static constexpr std::array<Utility, 11> utilities {{
            { "bsBend", "Pitch Bend Range", "1 PITCH BEND" },
            { "bsWheelPitch", "Wheel to Pitch", "2 PITCH MOD" },
            { "bsWheelFilter", "Wheel to Filter", "3 FILTER MOD" },
            { "bsTouchPitch", "Aftertouch to Pitch", "4 AT P.MOD" },
            { "bsTouchFilter", "Aftertouch to Filter", "5 AT F.MOD" },
            { "bsTouchBias", "Aftertouch to Env Bias", "6 AT EG BIAS" },
            { "bsBreathPitch", "Breath to Pitch", "4 BTH P.MOD" },
            { "bsBreathFilter", "Breath to Filter", "5 BTH F.MOD" },
            { "bsBreathBias", "Breath to Env Bias", "6 BTH EG BIAS" },
            { "bsLfoClock", "LFO Clock", "7 LFO CLK" },
            { "bsTuning", "Tuning", "9 TUNING" },
        }};
        constexpr int perRow = 3;
        constexpr float left = 178.0f, top = 22.0f, columnStep = 72.0f, rowStep = 62.0f;
        for (size_t index = 0; index < utilities.size(); ++index)
        {
            const auto column = (float) ((int) index % perRow), row = (float) ((int) index / perRow);
            const juce::Rectangle<float> key (left + column * columnStep, top + row * rowStep, 64.0f, 32.0f);
            const auto& [id, name, caption] = utilities[index];
            add<BassStationUtility> (id, name, key, caption);
        }
        // La tecla 0 es POLY MODE: encadena aparatos, uno por nota. Aquí, las voces de KoniSynth
        add<BassStationButton> ("bsPoly", "POLY MODE", juce::Rectangle<float> (400.0f, 74.0f, 96.0f, 24.0f));
        auto& voices = add<BassStationUtility> ("bsVoices", "Poly Voices",
                                                juce::Rectangle<float> (418.0f, 108.0f, 64.0f, 32.0f), "VOICES");
        voices.hasNoEffect = [this] { return ! isOn ("bsPoly"); };
    }

    void addLfo()
    {
        addKnob ("outputGain", "VOLUME", 56.0f, "-30", "+24"); // la salida común de KoniSynth
        addKnob ("bsPortamento", "PORTAMENTO", 128.0f);
        addKnob ("bsLfoSpeed", "LFO SPEED", 538.0f).hasNoEffect = [this] { return isOn ("bsLfoClock"); };
        addKnob ("bsLfoDelay", "LFO DELAY", 602.0f);
        addItem (std::make_unique<BassStationLamp> (processor, Point { 538.0f, switchRow }));
        addSwitch ("bsLfoShape", "LFO SHAPE", 598.0f, { "R'DOM", "TRI", "SAW" }, { 0, 1, 2 }, 25.0f);
    }

    void addOscillators()
    {
        add<BassStationKnob> ("bsMix", "MIX", BassStationKnob::Look { { 677.0f, knobRow }, "EXT.", "OSC2", true });
        addKnob ("bsDetune", "DETUNE", 751.0f, "-", "+");
        addKnob ("bsSemitone", "SEMI-TONE", 817.0f, "0", "+12");
        addSwitch ("bsOsc1Wave", "OSC 1 WAVEFORM", 677.0f, { "SAW", "PULSE" }, { 0, 1 }, 28.0f);
        addSwitch ("bsRange", "OSC 2 RANGE", 755.0f, { "16'", "8'", "4'", "2'" }, { 0, 1, 2, 3 }, 18.0f);
        addSwitch ("bsOsc2Wave", "OSC 2 WAVEFORM", 818.0f, { "SAW", "PLS" }, { 0, 1 }, 24.0f);
    }

    // Las tres perillas y PWM SOURCE, una vez por oscilador: se ven las del que elige OSCILLATOR
    void addModulation()
    {
        for (size_t which = 0; which < 2; ++which)
        {
            const auto number = juce::String ((int) which + 1);
            const auto id = "bsOsc" + number;
            const auto name = "OSC " + number + " ";
            auto& shared = modulation[which];
            shared.push_back (&addBipolarKnob (id + "Env", name + "ENVELOPE", 886.0f));
            shared.push_back (&addBipolarKnob (id + "Lfo", name + "LFO", 951.0f));
            shared.push_back (&addBipolarKnob (id + "Pw", name + "PULSE WIDTH", 1016.0f));
            shared.push_back (&addSwitch (id + "PwmSource", name + "PWM SOURCE", 1012.0f, { "ENV2", "MAN.", "LFO" },
                                          { 2, 1, 0 }, 24.0f));
        }
        addSwitch ("bsSync", "OSC1-2 SYNC", 886.0f, { "OFF", "ON" }, { 0, 1 }, 24.0f);
        oscillatorSelector = &addSelector ({ { 947.0f, switchRow }, { "1", "2" } },
                                           "Which oscillator the three knobs above and PWM SOURCE edit. It does not "
                                           "change the sound.", "bsEditedOsc");
    }

    void addFilter()
    {
        addKnob ("bsCutoff", "FREQUENCY", 1086.0f);
        addKnob ("bsResonance", "RESONANCE", 1152.0f);
        filterDepths[0] = &addBipolarKnob ("bsModLfo", "MOD DEPTH, LFO", 1217.0f);
        filterDepths[1] = &addBipolarKnob ("bsModEnv2", "MOD DEPTH, ENV 2", 1217.0f);
        addSwitch ("bsSlope", "CUT-OFF", 1086.0f, { "12dB", "24dB" }, { 0, 1 }, 28.0f);
        addSwitch ("bsModSource", "MOD SOURCE", 1211.0f, { "LFO", "ENV2" }, { 0, 1 }, 27.0f);
    }

    void addEnvelopes()
    {
        for (size_t which = 0; which < 2; ++which)
            for (size_t stage = 0; stage < stages.size(); ++stage)
            {
                const auto number = juce::String ((int) which + 1);
                const auto name = "ENV " + number + " " + juce::String (stages[stage]).toUpperCase();
                auto& knob = addKnob ("bsEnv" + number + stages[stage], name, 1288.0f + 64.0f * (float) stage);
                envelopeKnobs[which].push_back (&knob);
            }
        envelopeSelector = &addSelector ({ { 1296.0f, switchRow }, { "1", "2", "1&2" } },
                                         "Which envelope the knobs edit: 1, the volume; 2, the modulation. With 1&2 "
                                         "you see envelope 1 and move both. It does not change the sound.",
                                         "bsEditedEnv");
        addSwitch ("bsTriggering", "TRIGGERING", 1416.0f, { "AUTOGLIDE", "SINGLE", "MULTI" }, { 2, 1, 0 }, 44.0f);
    }

    // La posición se guarda con el proyecto
    BassStationSelector& addSelector (const BassStationSlot& slot, const juce::String& tooltip,
                                      const juce::Identifier& property)
    {
        auto& selector = addItem (std::make_unique<BassStationSelector> (slot, tooltip));
        selector.choose ((int) processor.apvts.state.getProperty (property, 0));
        selector.onChange = [this, property] (int position)
        {
            processor.apvts.state.setProperty (property, position, nullptr);
            showEditedParts();
        };
        return selector;
    }

    void addExtras()
    {
        add<BassStationButton> ("bsExternal", "EXTERNAL INPUT", juce::Rectangle<float> (18.0f, 400.0f, 140.0f, 26.0f));
        const auto addScreen = [this] (float left, float right, const char* title, BassStationScreen::Painter painter)
        {
            const auto area = juce::Rectangle<float>::leftTopRightBottom (left, frontHeight + 16.0f, right,
                                                                          designHeight - 12.0f);
            screens.push_back (&addItem (std::make_unique<BassStationScreen> (area, title, std::move (painter))));
        };
        addScreen (178.0f, 500.0f, "LFO", BassStationPlots::lfo);
        addScreen (504.0f, 850.0f, "OSCILLATORS 1 AND 2, AS MIX LEAVES THEM", BassStationPlots::oscillators);
        addScreen (854.0f, 1250.0f, "FILTER (yellow: at the top of envelope 2)", BassStationPlots::filter);
        addScreen (1254.0f, 1580.0f, "ENVELOPES (blue: 1, volume; yellow: 2)", BassStationPlots::envelopes);
    }

    //==============================================================================
    // En el aparato unos mandos sirven para dos cosas: se ven los de la elegida
    void showEditedParts()
    {
        for (size_t which = 0; which < 2; ++which)
        {
            for (auto* item : modulation[which])
                item->setVisible ((int) which == oscillatorSelector->getPosition());
            const auto showsSecond = envelopeSelector->getPosition() == 1; // con 1&2 se ve la 1
            const auto isEdited = showsSecond == (which == 1);
            for (auto* knob : envelopeKnobs[which])
                knob->setVisible (isEdited);
            filterDepths[which]->setVisible (isOn ("bsModSource") == (which == 1));
        }
    }

    // Con 1&2, la envolvente 2 sigue a la perilla de la 1 que se mueve con el ratón. Cargar un preset no la toca
    void copyFirstEnvelope()
    {
        constexpr int bothEnvelopes = 2;
        if (envelopeSelector->getPosition() != bothEnvelopes)
            return;
        for (size_t stage = 0; stage < envelopeKnobs[0].size(); ++stage)
        {
            if (! envelopeKnobs[0][stage]->isMouseOverOrDragging())
                continue;
            const auto value = processor.apvts.getParameter (juce::String ("bsEnv1") + stages[stage])->getValue();
            auto& second = *processor.apvts.getParameter (juce::String ("bsEnv2") + stages[stage]);
            if (second.getValue() != value)
                VlLook::setGesture (second, value);
        }
    }

    BassStationParams::Pointers parameters;
    BassStation::Program shownProgram {};
    std::vector<BassStationScreen*> screens;
    std::array<std::vector<DeviceItem*>, 2> modulation;
    std::array<Knobs, 2> envelopeKnobs;
    std::array<BassStationKnob*, 2> filterDepths {}; // LFO y ENV 2, como las opciones de bsModSource
    BassStationSelector* oscillatorSelector = nullptr;
    BassStationSelector* envelopeSelector = nullptr;
};
