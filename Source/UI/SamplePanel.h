// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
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

// Lo que suena con la edición, sobre el resumen mín/máx del fichero (una columna por píxel, en el orden del fichero): Reverse
// lo da la vuelta, Normalize escala la región que suena, las rampas la atenúan y X-Fade mezcla el final del bucle con el
// tramo anterior a su comienzo, como hace SampleReader (Synth.h). Fracciones del fichero contadas en el sentido en que suena.
// Para los samples sin edición (consolas) devuelve el resumen tal cual. Aproximación de dibujo: el mín/máx de cada columna se
// escala y se mezcla columna a columna (la mezcla real es muestra a muestra)
struct SampleShape
{
    float start = 0.0f, end = 1.0f;          // Start y fin de lo que suena (Length, fin del bucle o del fichero)
    float loopFrom = 0.0f, loopTo = 1.0f;    // tramo del bucle (con Loop)
    float xfadeFrom = -1.0f;                 // comienzo del fundido de la vuelta (-1: sin fundido)
    float fadeInTo = -1.0f, fadeOutFrom = -1.0f;
    float gain = 1.0f;                       // Normalize
    bool loop = false, pingPong = false, reversed = false, edited = false;
};

static std::vector<std::pair<float, float>> shapedOverview (const std::vector<std::pair<float, float>>& raw, APVTS& s,
                                                             const SampleIds& ids, int length, double rate, SampleShape& out)
{
    out = {};
    const auto n = (int) raw.size();
    if (n == 0 || length <= 0 || rate <= 0.0)
        return raw;
    const auto v = [&s] (const char* id) { return s.getRawParameterValue (id)->load(); };
    const auto msToFrac = (float) (0.001 * rate / (double) length);
    out.start = v (ids.start);
    out.loop = v (ids.loop) > 0.5f;
    const auto lengthMs = v (ids.length);
    if (lengthMs >= 0.5f)
        out.end = juce::jmin (1.0f, out.start + lengthMs * msToFrac);
    out.loopFrom = out.start;
    if (ids.edit == nullptr)
    {
        out.loopTo = out.end;
        return raw;
    }
    const auto ev = [&] (int k) { return v (ids.edit[k]); };
    out.edited = true;
    out.reversed = ev (2) > 0.5f;
    out.pingPong = out.loop && ev (9) > 0.5f;
    const auto ls = ev (6), le = ev (7);
    if (out.loop)
    {
        if (ls > 0.0f || le < 1.0f)
        {
            out.loopFrom = juce::jmax (out.start, ls);
            out.loopTo = juce::jlimit (juce::jmin (1.0f, out.loopFrom + 2.0f / (float) length), 1.0f, le);
        }
        else
            out.loopTo = 1.0f;
        out.end = lengthMs >= 0.5f ? juce::jmin (out.end, out.loopTo) : out.loopTo;
    }
    const auto col = [n] (float f) { return juce::jlimit (0, n - 1, (int) (f * (float) n)); };
    const auto at = [&] (int c) { return raw[(size_t) (out.reversed ? n - 1 - c : c)]; };

    if (ev (5) > 0.5f) // Normalize: pico de la región que suena
    {
        float peak = 0.0f;
        for (int c = col (out.start); c <= col (out.end); ++c)
            peak = juce::jmax (peak, std::abs (at (c).first), std::abs (at (c).second));
        out.gain = peak > 1.0e-6f ? juce::jmin (64.0f, 1.0f / peak) : 1.0f;
    }
    if (const auto fi = ev (3); fi > 0.0f)
        out.fadeInTo = juce::jmin (1.0f, out.start + fi * msToFrac);
    if (const auto fo = ev (4); fo > 0.0f && (! out.loop || lengthMs >= 0.5f))
        out.fadeOutFrom = juce::jmax (out.start, out.end - fo * msToFrac);
    auto x = 0.0f;
    if (out.loop && ! out.pingPong && ev (8) > 0.0f)
    {
        x = juce::jmin (ev (8) * msToFrac, out.loopFrom, 0.5f * (out.loopTo - out.loopFrom));
        if (x * (float) n >= 1.0f)
            out.xfadeFrom = out.loopTo - x;
    }

    std::vector<std::pair<float, float>> shaped ((size_t) n);
    for (int c = 0; c < n; ++c)
    {
        const auto f = ((float) c + 0.5f) / (float) n;
        auto [lo, hi] = at (c);
        if (out.xfadeFrom >= 0.0f && f > out.xfadeFrom && f < out.loopTo)
        {
            const auto m = (f - out.xfadeFrom) / x;
            const auto other = at (col (f - (out.loopTo - out.loopFrom)));
            lo = (1.0f - m) * lo + m * other.first;
            hi = (1.0f - m) * hi + m * other.second;
        }
        auto g = out.gain;
        if (out.fadeInTo > 0.0f && f < out.fadeInTo)
            g *= juce::jlimit (0.0f, 1.0f, (f - out.start) / juce::jmax (1.0e-6f, out.fadeInTo - out.start));
        if (out.fadeOutFrom >= 0.0f && f > out.fadeOutFrom)
            g *= juce::jlimit (0.0f, 1.0f, (out.end - f) / juce::jmax (1.0e-6f, out.end - out.fadeOutFrom));
        shaped[(size_t) c] = { juce::jlimit (-1.0f, 1.0f, lo * g), juce::jlimit (-1.0f, 1.0f, hi * g) };
    }
    return shaped;
}

// Marcas de la edición sobre la onda (r: el área de la onda): zona del bucle con su comienzo y fin, la rampa del fundido de
// la vuelta y, con Ping-Pong, la flecha de ida y vuelta
static void paintSampleShapeMarks (juce::Graphics& g, juce::Rectangle<float> r, const SampleShape& sh, juce::Colour accent)
{
    const auto X = [&r] (float f) { return r.getX() + f * r.getWidth(); };
    if (sh.loop)
    {
        const auto a = X (sh.loopFrom), b = X (sh.loopTo);
        g.setColour (accent.withAlpha (0.16f));
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (a, r.getY(), b, r.getBottom()));
        g.setColour (accent.withAlpha (0.9f));
        g.drawVerticalLine (juce::roundToInt (a), r.getY(), r.getBottom());
        g.drawVerticalLine (juce::roundToInt (b), r.getY(), r.getBottom());
        g.setFont (juce::FontOptions (11.0f));
        const auto label = juce::Rectangle<float> (a, r.getBottom() - 16.0f, juce::jmax (40.0f, b - a), 14.0f);
        g.drawText (sh.pingPong ? "<- LOOP ->" : "LOOP ->", label, juce::Justification::centred);
    }
    if (sh.xfadeFrom >= 0.0f) // rampa del fundido: del tramo del final al de antes del comienzo
    {
        const auto a = X (sh.xfadeFrom), b = X (sh.loopTo);
        g.setColour (accent.withAlpha (0.28f));
        juce::Path p;
        p.addTriangle (a, r.getBottom(), b, r.getY(), b, r.getBottom());
        g.fillPath (p);
        const auto w = b - a, a0 = X (sh.loopFrom) - w;
        g.setColour (accent.withAlpha (0.5f));
        g.drawRect (juce::Rectangle<float>::leftTopRightBottom (a0, r.getY(), X (sh.loopFrom), r.getBottom()), 1.0f);
    }
    g.setColour (accent.withAlpha (0.9f)); // rampas de Fade In / Fade Out
    if (sh.fadeInTo > 0.0f)
        g.drawLine (X (sh.start), r.getBottom(), X (sh.fadeInTo), r.getY(), 1.2f);
    if (sh.fadeOutFrom >= 0.0f)
        g.drawLine (X (sh.fadeOutFrom), r.getY(), X (sh.end), r.getBottom(), 1.2f);
}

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

        // Lo que suena: el fichero en gris tenue y encima la onda con la edición (Reverse, Normalize, rampas, X-Fade); fuera de
        // Start .. fin, oscurecido; marcas del bucle (con Ping-Pong, ida y vuelta) y del fundido
        SampleShape sh;
        const auto shaped = shapedOverview (overview, koni.apvts, ids, length, rate, sh);
        const auto X = [&r] (float f) { return r.getX() + f * r.getWidth(); };
        const auto startX = X (sh.start), endX = X (sh.end);
        const auto mid = r.getCentreY();
        const auto half = r.getHeight() * 0.45f;
        const auto column = [&] (const std::vector<std::pair<float, float>>& o, size_t c, bool mirrored)
        {
            const auto x = r.getX() + (float) (mirrored ? o.size() - 1 - c : c) * r.getWidth() / (float) o.size();
            g.drawVerticalLine (juce::roundToInt (x), mid - o[c].second * half, mid - o[c].first * half + 1.0f);
        };
        if (sh.edited) // el fichero sin editar, de referencia (en el sentido en que suena)
        {
            g.setColour (Skin::c (0xffd8e6ee).withAlpha (0.18f));
            for (size_t c = 0; c < overview.size(); ++c)
                column (overview, c, sh.reversed);
        }
        g.setColour (Skin::c (0xffd8e6ee));
        for (size_t c = 0; c < shaped.size(); ++c)
            column (shaped, c, false);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (r.getX(), r.getY(), startX, r.getBottom()));
        if (! sh.loop || sh.end < 1.0f)
            g.fillRect (juce::Rectangle<float>::leftTopRightBottom (endX, r.getY(), r.getRight(), r.getBottom()));
        paintSampleShapeMarks (g, r, sh, Skin::c (0xffffc040));

        g.setColour (Skin::c (0xffff5050));
        g.fillRect (startX - 1.0f, r.getY(), 2.0f, r.getHeight());
        g.drawText ("Start", juce::Rectangle<float> (startX + 4.0f, r.getY() + 2.0f, 60.0f, 16.0f), juce::Justification::left);
        if (! sh.loop && sh.end < 1.0f)
        {
            g.setColour (Skin::c (0xffffc040));
            g.fillRect (endX - 1.0f, r.getY(), 2.0f, r.getHeight());
            g.drawText ("Length", juce::Rectangle<float> (endX - 70.0f, r.getY() + 2.0f, 66.0f, 16.0f), juce::Justification::right);
        }
        if (sh.gain != 1.0f)
        {
            g.setColour (Skin::white().withAlpha (0.7f));
            g.drawText ("Normalize +" + juce::String (juce::Decibels::gainToDecibels (sh.gain), 1) + " dB",
                        r.reduced (8.0f, 4.0f), juce::Justification::topRight);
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
            {
                if (k == 6) // Loop otra vez aquí (es el mismo que el LED de la cabecera): los mandos del bucle dependen de él
                    editRow.withKnob (s, ids.loop, "Loop");
                editRow.withKnob (s, ids.edit[k], sampleEditLabels[k]);
            }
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
            // X-Fade necesita sitio antes del comienzo del bucle (Start o Loop Start por encima de 0)
            const auto room = juce::jmax (s.getRawParameterValue (ids.start)->load(), s.getRawParameterValue (ids.edit[6])->load()) > 0.0f;
            dim (8, ! loop || pingPong || ! room);
            dim (9, ! loop);
        }
    }

    KoniSynthProcessor& koni;
    const SampleIds ids;
    SampleWaveView wave;
    Section controls, editRow;
};
