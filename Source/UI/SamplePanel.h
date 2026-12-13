// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

// Gesto de parámetro desde la UI (arrastre de un marcador)
static void setParameterReal (APVTS& s, const juce::String& id, float value)
{
    if (auto* p = s.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (value));
}

// Parámetros de cada sample: el mismo panel para la fuente Sample, Osc 2 y Osc 3 del Synth y para el sample propio de cada motor de
// consola. level y root pueden faltar (nullptr): los de consola no tienen nivel propio y el DPCM no tiene Root
// Edición del sample del Synth (Layout.h), en el orden de la fila Edit: Fine, Keytrack, Reverse, Fade In, Fade Out, Normalize,
// Loop Start, Loop End, Loop X-Fade, Ping-Pong y Keep Length
static constexpr int sampleEditCount = 11;
static const char* const sampleEditIds[3][sampleEditCount] = {
    { "sampleFine", "sampleKeytrack", "sampleReverse", "sampleFadeIn", "sampleFadeOut", "sampleNormalize",
      "sampleLoopStart", "sampleLoopEnd", "sampleLoopXfade", "samplePingPong", "sampleKeepLength" },
    { "osc2SampleFine", "osc2SampleKeytrack", "osc2SampleReverse", "osc2SampleFadeIn", "osc2SampleFadeOut", "osc2SampleNormalize",
      "osc2SampleLoopStart", "osc2SampleLoopEnd", "osc2SampleLoopXfade", "osc2SamplePingPong", "osc2SampleKeepLength" },
    { "osc3SampleFine", "osc3SampleKeytrack", "osc3SampleReverse", "osc3SampleFadeIn", "osc3SampleFadeOut", "osc3SampleNormalize",
      "osc3SampleLoopStart", "osc3SampleLoopEnd", "osc3SampleLoopXfade", "osc3SamplePingPong", "osc3SampleKeepLength" } };
static const char* const sampleEditLabels[sampleEditCount] = { "Fine", "Keytrack", "Reverse", "Fade In", "Fade Out", "Normalize",
                                                               "Loop Start", "Loop End", "X-Fade", "Ping-Pong", "Keep Length" };

struct SampleIds
{
    int which; // KoniSynthProcessor::sourceSample, osc2Sample, osc3Sample, dpcmSample, mdSample, snesSample o n64Sample
    const char *level, *root, *start, *length, *loop, *title;
    const char* const* edit = nullptr; // sampleEditIds de las fuentes del Synth; los samples de consola no tienen edición

    static SampleIds of (int which)
    {
        using K = KoniSynthProcessor;
        switch (which)
        {
            case K::osc2Sample: return { which, "osc2SampleLevel", "osc2SampleRoot", "osc2SampleStart", "osc2SampleLength", "osc2SampleLoop", "Osc 2 Sample", sampleEditIds[1] };
            case K::osc3Sample: return { which, "osc3SampleLevel", "osc3SampleRoot", "osc3SampleStart", "osc3SampleLength", "osc3SampleLoop", "Osc 3 Sample", sampleEditIds[2] };
            case K::dpcmSample: return { which, nullptr, nullptr, "dpcmSampleStart", "dpcmSampleLength", "chipDpcmLoop", "8-Bit/DPCM Sample" };
            case K::mdSample:   return { which, nullptr, "mdSampleRoot", "mdSampleStart", "mdSampleLength", "mdSampleLoop", "Mega Drive Sample" };
            case K::snesSample: return { which, nullptr, "snesSampleRoot", "snesSampleStart", "snesSampleLength", "snesSampleLoop", "SNES Sample" };
            case K::n64Sample:  return { which, nullptr, "n64SampleRoot", "n64SampleStart", "n64SampleLength", "n64SampleLoop", "N64 Sample" };
            default:            return { which, "sampleLevel", "sampleRoot", "sampleStart", "sampleLength", "sampleLoop", "Sample", sampleEditIds[0] };
        }
    }
};

// UI: forma de onda del sample (mín/máx por columna) con Start (arrastrable), fin de Length y zona de bucle.
class SampleWaveView : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    SampleWaveView (KoniSynthProcessor& p, SampleIds i) : koni (p), ids (i)
    {
        setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
        setTooltip ("Drag to move the sample Start point. Shaded area: the part that plays (Length / Loop).");
        startTimerHz (15);
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // display: sus colores también en el skin claro
        const auto r = Skin::well (g, getLocalBounds().toFloat(), 0.55f);
        if (overview.empty() || length <= 0)
        {
            g.setColour (Skin::white().withAlpha (0.4f));
            g.drawText (showInfo ? "No sample: Edit Sample..." : "No sample loaded: press Load", r, juce::Justification::centred);
            return;
        }

        auto& s = koni.apvts;
        const auto start = s.getRawParameterValue (ids.start)->load();
        const auto lengthMs = s.getRawParameterValue (ids.length)->load();
        const auto loop = s.getRawParameterValue (ids.loop)->load() > 0.5f;
        // Con edición: Reverse dibuja el fichero en espejo (las posiciones se cuentan en el sentido en que suena), el bucle propio
        // sombrea su tramo y las rampas se ven como líneas
        const auto ev = [&] (int k) { return ids.edit != nullptr ? s.getRawParameterValue (ids.edit[k])->load() : -1.0f; };
        const auto reversed = ev (2) > 0.5f;
        const auto loopFrom = ev (6), loopTo = ev (7);
        const auto custom = ids.edit != nullptr && loop && (loopFrom > 0.0f || loopTo < 1.0f);
        const auto startX = r.getX() + start * r.getWidth();
        auto endFrac = 1.0f;
        if (lengthMs >= 0.5f)
            endFrac = juce::jmin (1.0f, start + (float) (0.001 * lengthMs * rate / length));
        if (custom)
            endFrac = juce::jlimit (start, 1.0f, loopTo);
        const auto endX = r.getX() + endFrac * r.getWidth();

        g.setColour (Skin::c (0xff42a2c8).withAlpha (loop ? 0.22f : 0.12f));
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (startX, r.getY(), endX, r.getBottom()));
        if (custom) // el tramo que se repite, más marcado
        {
            const auto fromX = r.getX() + juce::jmax (start, loopFrom) * r.getWidth();
            g.setColour (Skin::c (0xff42a2c8).withAlpha (0.2f));
            g.fillRect (juce::Rectangle<float>::leftTopRightBottom (fromX, r.getY(), endX, r.getBottom()));
        }

        const auto mid = r.getCentreY();
        const auto half = r.getHeight() * 0.45f;
        g.setColour (Skin::c (0xffd8e6ee));
        for (size_t c = 0; c < overview.size(); ++c)
        {
            const auto col = reversed ? overview.size() - 1 - c : c;
            const auto x = r.getX() + (float) col * r.getWidth() / (float) overview.size();
            g.drawVerticalLine (juce::roundToInt (x), mid - overview[c].second * half, mid - overview[c].first * half + 1.0f);
        }

        if (ids.edit != nullptr && rate > 0.0 && length > 0) // rampas: Fade In desde Start; Fade Out hasta el final (sin bucle ni Length)
        {
            g.setColour (Skin::c (0xffffc040).withAlpha (0.8f));
            const auto msToFrac = (float) (0.001 * rate / length);
            if (const auto fi = ev (3); fi > 0.0f)
                g.drawLine (startX, r.getBottom(), juce::jmin (r.getRight(), startX + fi * msToFrac * r.getWidth()), r.getY(), 1.5f);
            if (const auto fo = ev (4); fo > 0.0f && ! loop && lengthMs < 0.5f)
                g.drawLine (juce::jmax (r.getX(), r.getRight() - fo * msToFrac * r.getWidth()), r.getY(), r.getRight(), r.getBottom(), 1.5f);
        }
        g.setColour (Skin::c (0xffff5050));
        g.fillRect (startX - 1.0f, r.getY(), 2.0f, r.getHeight());
        g.drawText ("Start", juce::Rectangle<float> (startX + 4.0f, r.getY() + 2.0f, 60.0f, 16.0f), juce::Justification::left);
        if (lengthMs >= 0.5f || loop)
        {
            g.setColour (Skin::c (0xffffc040));
            g.fillRect (endX - 1.0f, r.getY(), 2.0f, r.getHeight());
            g.drawText (loop ? "Loop end" : "Length", juce::Rectangle<float> (endX - 70.0f, r.getY() + 2.0f, 66.0f, 16.0f), juce::Justification::right);
        }
        g.setColour (Skin::white().withAlpha (0.7f));
        g.drawText (juce::String ((double) length / rate, 2) + " s  |  " + juce::String (rate / 1000.0, 1) + " kHz",
                    r.reduced (8.0f, 4.0f), juce::Justification::bottomRight);
        if (showInfo) // el fichero (módulos estrechos, sin texto en la cabecera)
            g.drawFittedText (lastInfo, r.reduced (8.0f, 4.0f).withTrimmedTop (r.getHeight() - 24.0f).withWidth (r.getWidth() * 0.55f).toNearestInt(), juce::Justification::bottomLeft, 1, 0.7f);
    }

    bool showInfo = false; // nombre del fichero abajo a la izquierda

    void resized() override { refresh(); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (auto* p = koni.apvts.getParameter (ids.start))
            p->beginChangeGesture();
        mouseDrag (e);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        setParameterReal (koni.apvts, ids.start, juce::jlimit (0.0f, 0.99f, (float) e.x / (float) juce::jmax (1, getWidth())));
        repaint();
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (auto* p = koni.apvts.getParameter (ids.start))
            p->endChangeGesture();
    }

private:
    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        if (const auto info = koni.getSampleInfo (ids.which); info != lastInfo)
        {
            lastInfo = info;
            refresh();
        }
        repaint();
    }

    void refresh() { overview = koni.getSampleOverview (juce::jmax (1, getWidth()), length, rate, ids.which); repaint(); }

    KoniSynthProcessor& koni;
    const SampleIds ids;
    std::vector<std::pair<float, float>> overview;
    int length = 0;
    double rate = 44100.0;
    juce::String lastInfo;
};

// Cuerpo del panel Sample: forma de onda + controles
class SamplePanel : public juce::Component, private juce::Timer
{
public:
    // Formatos que acepta cada sample: audio común (se recodifica al formato del chip) y, en SNES y 8-Bit/DPCM, el suyo tal cual
    static juce::String loadTooltip (int which)
    {
        using K = KoniSynthProcessor;
        const juce::String common = "Load an audio file (WAV, AIFF, FLAC, OGG) or a SoundFont (.sf2) sample";
        switch (which)
        {
            case K::dpcmSample: return common + ", converted to 1-bit DPCM; or a .dmc file, played as it is.";
            case K::mdSample:   return common + ", converted to the 8-bit DAC at the DAC Rate (an 8-bit WAV at that rate is the chip's own format).";
            case K::snesSample: return common + ", encoded to BRR; or a .brr / .spc file, played as it is.";
            case K::n64Sample:  return common + ", encoded to VADPCM.";
            default:            return common + " as a sound source.";
        }
    }

    SamplePanel (KoniSynthProcessor& p, SampleIds i, std::function<void()> chooseFile) : koni (p), ids (i), wave (p, i), controls { i.title }, editRow { "Edit" }
    {
        auto& s = p.apvts;
        controls.withExtraToggle (s, ids.loop, "Loop")
                .withHeaderButton ("Load", loadTooltip (ids.which), std::move (chooseFile))
                .withHeaderButton ("Clear", "Remove the loaded sample.", [this] { koni.clearSample (ids.which); });
        if (ids.level != nullptr) controls.withKnob (s, ids.level, "Level");
        if (ids.root != nullptr)  controls.withKnob (s, ids.root, "Root");
        controls.withKnob (s, ids.start, "Start").withKnob (s, ids.length, "Length");
        if (ids.edit != nullptr)
        {
            for (int k = 0; k < sampleEditCount; ++k)
                editRow.withKnob (s, ids.edit[k], sampleEditLabels[k]);
            addAndMakeVisible (editRow);
        }
        addAndMakeVisible (wave);
        addAndMakeVisible (controls);
        timerCallback();
        startTimerHz (4);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        if (ids.edit != nullptr)
        {
            editRow.setBounds (r.removeFromBottom (140));
            r.removeFromBottom (8);
        }
        controls.setBounds (r.removeFromBottom (140));
        r.removeFromBottom (8);
        wave.setBounds (r);
    }

private:
    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        const auto t = koni.getSampleInfo (ids.which);
        controls.setInfo (t.isEmpty() ? juce::String ("(no sample)") : t);
        if (ids.edit != nullptr) // mandos sin efecto ahora, al 35 % (como updateInert)
        {
            auto& s = koni.apvts;
            const auto loop = s.getRawParameterValue (ids.loop)->load() > 0.5f;
            const auto pingPong = s.getRawParameterValue (ids.edit[9])->load() > 0.5f;
            const auto lengthSet = s.getRawParameterValue (ids.length)->load() >= 0.5f;
            const auto dim = [this] (int k, bool inert)
            {
                if (auto* c = editRow.knobFor (ids.edit[k]); c != nullptr && c->getAlpha() != (inert ? 0.35f : 1.0f))
                    c->setAlpha (inert ? 0.35f : 1.0f);
            };
            dim (4, loop && ! lengthSet); // Fade Out: hasta el final sin bucle, o antes del corte de Length
            dim (6, ! loop);
            dim (7, ! loop);
            dim (8, ! loop || pingPong);
            dim (9, ! loop);
        }
    }

    KoniSynthProcessor& koni;
    const SampleIds ids;
    SampleWaveView wave;
    Section controls, editRow;
};
