// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (tras DynamicsPanel.h); usa las declaraciones
// previas (JUCE, Skin, FormantFilter, Dyn, TransferCurve, KoniSynthProcessor). No es una cabecera independiente.
#pragma once

//==============================================================================
// Pantallas de los módulos del rack de efectos (maqueta User/UI/FX): de fósforo, 160 px de ancho, solo de lectura. Las de
// parámetros dibujan lo que harán los mandos con un golpe o una nota de referencia, con las mismas fórmulas que el audio;
// las de medida leen lo que publica el procesador (meterGr de compresor y limitador, búfer del display).
//==============================================================================
class FxScreen : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    FxScreen (KoniSynthProcessor& p, int hz) : koni (p) { setInterceptsMouseClicks (false, false); startTimerHz (hz); }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        const Skin::ScreenScope screenScope; // pantalla: colores oscuros también en el skin claro
        Skin::screen (g, r, 4.0f);
        draw (g, r.reduced (6.0f, 5.0f));
        Skin::glass (g, r, 4.0f);
    }

protected:
    float raw (const char* id) const
    {
        const auto* v = koni.apvts.getRawParameterValue (id);
        return v != nullptr ? v->load() : 0.0f;
    }
    bool on (const char* id) const { return raw (id) > 0.5f; }
    juce::Colour ink (bool active = true) const { return Skin::trace().withAlpha (active ? 1.0f : 0.4f); }
    static juce::Font small() { return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 10.5f, juce::Font::plain)); }
    void label (juce::Graphics& g, juce::Rectangle<float> a, const juce::String& t, juce::Justification j, bool active = true) const
    {
        g.setColour (ink (active).withMultipliedAlpha (0.8f));
        g.setFont (small());
        g.drawText (t, a.toNearestInt(), j, false);
    }
    // Firma de lo que se muestra: solo se repinta si cambia (las de medida devuelven otra cosa en cada fotograma)
    virtual juce::String signature() = 0;
    virtual void draw (juce::Graphics& g, juce::Rectangle<float> a) = 0;

    KoniSynthProcessor& koni;

private:
    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        auto s = signature() + juce::String (Skin::current());
        if (s != shown) { shown = s; repaint(); }
    }
    juce::String shown;
};

//==============================================================================
// Formant: carta de vocales F1 (horizontal, 200-1000 Hz) / F2 (vertical, 500-2600 Hz, abajo los graves), en escala log.
// Las 5 vocales de la voz elegida (tabla de FormantFilter, Csound) con Shift aplicado, unidas en el orden A E I O U; el
// tramo que barre el Morph (Vowel ± Depth) resaltado y la vocal actual como punto. Interpolación en log2 (como setVowel)
class FormantView : public FxScreen
{
public:
    explicit FormantView (KoniSynthProcessor& p) : FxScreen (p, 15)
    {
        setTooltip ("Vowel chart: first formant (F1) across, second (F2) up. The dot is the current vowel; the bright stretch is "
                    "what Morph sweeps (Vowel ± Depth). Shift moves the whole chart.");
    }

private:
    juce::String signature() override
    {
        return juce::String (raw ("formantVoice")) + "|" + juce::String (raw ("formantVowel")) + "|" + juce::String (raw ("formantShift"))
             + "|" + juce::String (raw ("formantDepth")) + "|" + juce::String ((int) on ("formantOn"));
    }

    // F1 y F2 (Hz) de la vocal continua v (0..4) en la voz 'voice', con Shift (factor)
    static juce::Point<float> formants (int voice, float v, float shift)
    {
        const auto& set = FormantFilter::table[voice];
        const auto i = juce::jlimit (0, 3, (int) v);
        const auto t = juce::jlimit (0.0f, 1.0f, v - (float) i);
        const auto f = [&] (int b) { return shift * std::exp2 ((1.0f - t) * std::log2 (set[i].f[b]) + t * std::log2 (set[i + 1].f[b])); };
        return { f (0), f (1) };
    }

    void draw (juce::Graphics& g, juce::Rectangle<float> a) override
    {
        const auto active = on ("formantOn");
        const auto voice = juce::jlimit (0, 1, (int) raw ("formantVoice"));
        const auto shift = std::exp2 (raw ("formantShift") / 12.0f);
        const auto vowel = juce::jlimit (0.0f, 4.0f, raw ("formantVowel"));
        const auto depth = raw ("formantDepth");
        const auto plot = a.withTrimmedLeft (4.0f).withTrimmedBottom (12.0f);
        const auto px = [&] (juce::Point<float> f)
        {
            const auto x = juce::jmap (std::log2 (juce::jlimit (150.0f, 1400.0f, f.x)), std::log2 (200.0f), std::log2 (1000.0f), plot.getX(), plot.getRight());
            const auto y = juce::jmap (std::log2 (juce::jlimit (400.0f, 3600.0f, f.y)), std::log2 (500.0f), std::log2 (2600.0f), plot.getBottom(), plot.getY());
            return juce::Point<float> (x, y);
        };
        // Recorrido entero (tenue) y tramo del Morph (vivo)
        juce::Path all, sweep;
        const auto lo = juce::jlimit (0.0f, 4.0f, vowel - depth), hi = juce::jlimit (0.0f, 4.0f, vowel + depth);
        for (int k = 0; k <= 80; ++k)
        {
            const auto v = 4.0f * (float) k / 80.0f;
            const auto q = px (formants (voice, v, shift));
            k == 0 ? all.startNewSubPath (q) : all.lineTo (q);
        }
        for (int k = 0; k <= 40; ++k)
        {
            const auto v = lo + (hi - lo) * (float) k / 40.0f;
            const auto q = px (formants (voice, v, shift));
            k == 0 ? sweep.startNewSubPath (q) : sweep.lineTo (q);
        }
        g.setColour (ink (active).withMultipliedAlpha (0.35f));
        g.strokePath (all, juce::PathStrokeType (1.0f));
        if (hi > lo)
        {
            g.setColour (ink (active));
            g.strokePath (sweep, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        static const char* names[5] = { "A", "E", "I", "O", "U" };
        for (int k = 0; k < 5; ++k)
        {
            const auto q = px (formants (voice, (float) k, shift));
            label (g, juce::Rectangle<float> (16.0f, 12.0f).withCentre (q.translated (0.0f, -8.0f)), names[k], juce::Justification::centred, active);
            g.fillEllipse (juce::Rectangle<float> (3.0f, 3.0f).withCentre (q));
        }
        const auto now = px (formants (voice, vowel, shift));
        g.setColour (ink (active));
        g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre (now));
        label (g, a.removeFromBottom (11.0f), "F1 " + juce::String (juce::roundToInt (formants (voice, vowel, shift).x)) + "  F2 "
                                                  + juce::String (juce::roundToInt (formants (voice, vowel, shift).y)) + " Hz",
               juce::Justification::centredLeft, active);
    }
};

//==============================================================================
// Transient: golpe de referencia (subida de 1 ms, caída exponencial de τ = 120 ms) pasado por el mismo shaper que el audio
// (TransientShaper: seguidores de 0,5 / 25 / 30 / 40 / 400 ms, ±12 dB como máximo), simulado a 4 kHz durante 400 ms. Línea
// discontinua: el golpe; continua: el resultado. Vertical en dB (-48 a +12)
class TransientView : public FxScreen
{
public:
    explicit TransientView (KoniSynthProcessor& p) : FxScreen (p, 15)
    {
        setTooltip ("A reference hit through the transient shaper: dashed = the hit, solid = the result. Attack lifts or softens the "
                    "start; Sustain the tail.");
    }

private:
    juce::String signature() override
    {
        return juce::String (raw ("transAttack")) + "|" + juce::String (raw ("transSustain")) + "|" + juce::String ((int) on ("transOn"));
    }

    void draw (juce::Graphics& g, juce::Rectangle<float> a) override
    {
        const auto active = on ("transOn");
        const auto attack = raw ("transAttack"), sustain = raw ("transSustain");
        constexpr double fs = 4000.0;
        constexpr int n = 1600; // 400 ms
        const auto aFast = Dyn::coefFor (0.5, fs), aSlow = Dyn::coefFor (25.0, fs), rAtk = Dyn::coefFor (30.0, fs);
        const auto rSusFast = Dyn::coefFor (40.0, fs), rSusSlow = Dyn::coefFor (400.0, fs);
        const auto follow = [] (float& e, float x, float at, float rl) { e = x > e ? at * e + (1.0f - at) * x : rl * e + (1.0f - rl) * x; };
        float fast = -80.0f, slow = -80.0f, susFast = -80.0f, susSlow = -80.0f;
        const auto plot = a.withTrimmedBottom (11.0f);
        const auto y = [&] (float db) { return juce::jmap (juce::jlimit (-48.0f, 12.0f, db), -48.0f, 12.0f, plot.getBottom(), plot.getY()); };
        juce::Path in, out;
        for (int i = 0; i < n; ++i)
        {
            const auto t = (double) i / fs;
            // 10 ms de silencio, subida de 1 ms y caída exponencial
            const auto env = t < 0.010 ? 0.0 : t < 0.011 ? (t - 0.010) / 0.001 : std::exp (-(t - 0.011) / 0.120);
            const auto x = std::max (-80.0f, Dyn::dbOf ((float) env));
            follow (fast, x, aFast, rAtk);
            follow (slow, x, aSlow, rAtk);
            follow (susFast, x, aFast, rSusFast);
            follow (susSlow, x, aFast, rSusSlow);
            const auto gain = attack * juce::jlimit (0.0f, 12.0f, fast - slow) + sustain * juce::jlimit (0.0f, 12.0f, susSlow - susFast);
            const auto xx = plot.getX() + plot.getWidth() * (float) i / (float) (n - 1);
            const auto pIn = juce::Point<float> (xx, y (x)), pOut = juce::Point<float> (xx, y (x + gain));
            i == 0 ? in.startNewSubPath (pIn) : in.lineTo (pIn);
            i == 0 ? out.startNewSubPath (pOut) : out.lineTo (pOut);
        }
        g.setColour (ink (active).withMultipliedAlpha (0.2f));
        g.drawHorizontalLine (juce::roundToInt (y (0.0f)), plot.getX(), plot.getRight()); // 0 dB
        juce::Path dashed;
        const float dash[] = { 3.0f, 3.0f };
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, in, dash, 2);
        g.setColour (ink (active).withMultipliedAlpha (0.5f));
        g.fillPath (dashed);
        g.setColour (ink (active));
        g.strokePath (out, juce::PathStrokeType (1.8f));
        label (g, a.removeFromBottom (11.0f), "ATK " + juce::String (juce::roundToInt (attack * 100.0f)) + "%  SUS "
                                                  + juce::String (juce::roundToInt (sustain * 100.0f)) + "%", juce::Justification::centredLeft, active);
    }
};

//==============================================================================
// Sidechain: respuesta del paso alto del detector (Butterworth de 12 dB/oct, Q = 0,7071: |H|² = r⁴ / (1 + r⁴), r = f / fc;
// Compressor::process), de 20 Hz a 2 kHz y de -36 a +3 dB; a 20 Hz está apagado (línea plana). Debajo, la llave
class ScHpfView : public FxScreen
{
public:
    explicit ScHpfView (KoniSynthProcessor& p) : FxScreen (p, 15)
    {
        setTooltip ("What the compressor listens to: the sidechain high-pass (12 dB/oct) and the key, the sound itself (Internal) "
                    "or the audio input (Audio In).");
    }

private:
    juce::String signature() override { return juce::String (raw ("compScHpf")) + "|" + juce::String (raw ("compSource")) + "|" + juce::String ((int) on ("compOn")); }

    void draw (juce::Graphics& g, juce::Rectangle<float> a) override
    {
        const auto active = on ("compOn");
        const auto fc = raw ("compScHpf");
        const auto off = fc <= 20.5f;
        const auto plot = a.withTrimmedBottom (11.0f);
        const auto xOf = [&] (float f) { return juce::jmap (std::log10 (f), std::log10 (20.0f), std::log10 (2000.0f), plot.getX(), plot.getRight()); };
        const auto yOf = [&] (float db) { return juce::jmap (juce::jlimit (-36.0f, 3.0f, db), -36.0f, 3.0f, plot.getBottom(), plot.getY()); };
        g.setColour (ink (active).withMultipliedAlpha (0.2f));
        for (const auto f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f })
            g.drawVerticalLine (juce::roundToInt (xOf (f)), plot.getY(), plot.getBottom());
        g.drawHorizontalLine (juce::roundToInt (yOf (0.0f)), plot.getX(), plot.getRight());
        juce::Path p;
        for (int k = 0; k <= 120; ++k)
        {
            const auto f = 20.0f * std::pow (100.0f, (float) k / 120.0f);
            const auto r4 = std::pow (f / fc, 4.0f);
            const auto db = off ? 0.0f : 10.0f * std::log10 (r4 / (1.0f + r4));
            const juce::Point<float> q (xOf (f), yOf (db));
            k == 0 ? p.startNewSubPath (q) : p.lineTo (q);
        }
        g.setColour (ink (active));
        g.strokePath (p, juce::PathStrokeType (1.8f));
        const auto key = raw ("compSource") > 0.5f ? "KEY AUDIO IN" : "KEY INTERNAL";
        label (g, a.removeFromBottom (11.0f), juce::String (key) + (off ? "  HPF OFF" : "  " + juce::String (juce::roundToInt (fc)) + " Hz"),
               juce::Justification::centredLeft, active);
    }
};

//==============================================================================
// VU de aguja de la reducción del compresor (0 a -20 dB, escala de un medidor GR: la aguja cae hacia la izquierda), con la
// balística de un VU (300 ms al 99 %: τ ≈ 65 ms) sobre meterGr (máximo de cada bloque de audio). A su derecha, la barra GR
// (0-24 dB, de arriba abajo, sin balística) con el pico retenido 1 s y su valor: la que antes iba junto a la curva
class NeedleVu : public FxScreen
{
public:
    NeedleVu (KoniSynthProcessor& p, std::function<float()> grDb) : FxScreen (p, 30), read (std::move (grDb))
    {
        setTooltip ("Gain reduction of the compressor, as a needle meter (0 to -20 dB).");
    }

private:
    juce::String signature() override
    {
        const auto raw = read ? read() : 0.0f;
        const auto target = juce::jlimit (0.0f, 20.0f, raw);
        needle += (target - needle) * (1.0f - std::exp (-1.0f / (30.0f * 0.065f))); // τ 65 ms a 30 Hz
        bar = juce::jlimit (0.0f, 24.0f, raw);
        const auto now = juce::Time::getMillisecondCounter();
        if (bar >= peak || now - peakAt > 1000) { peak = bar; peakAt = now; }
        return juce::String (needle, 2) + "|" + juce::String (bar, 1) + "|" + juce::String (peak, 1);
    }

    void draw (juce::Graphics& g, juce::Rectangle<float> a) override
    {
        const auto active = on ("compOn");
        // Barra GR a la derecha: rótulo, barra roja desde arriba, raya blanca del pico y su valor
        {
            auto b = a.removeFromRight (20.0f);
            a.removeFromRight (6.0f);
            label (g, b.removeFromTop (11.0f), "GR", juce::Justification::centred, active);
            auto val = b.removeFromBottom (12.0f);
            g.setColour (juce::Colours::black.withAlpha (0.4f));
            g.fillRect (b);
            g.setColour (juce::Colour (0xffd8402a).withAlpha (active ? 1.0f : 0.3f));
            g.fillRect (b.withHeight (b.getHeight() * bar / 24.0f));
            g.setColour (juce::Colours::white.withAlpha (active ? 0.9f : 0.3f));
            g.drawHorizontalLine (juce::roundToInt (b.getY() + b.getHeight() * peak / 24.0f), b.getX(), b.getRight());
            label (g, val.expanded (6.0f, 0.0f), "-" + juce::String (peak, 1), juce::Justification::centred, active);
        }
        // Esfera centrada en su caja: radio por el ancho (arco de ±0,75 rad) o por el alto, pivote visible abajo
        const auto radius = juce::jmax (10.0f, juce::jmin (a.getWidth() * 0.5f / std::sin (0.75f) - 12.0f, a.getHeight() - 40.0f));
        const auto faceH = radius + 22.0f;
        const auto pivot = juce::Point<float> (a.getCentreX(), a.getY() + (a.getHeight() - faceH) * 0.5f + 16.0f + radius);
        const auto angleOf = [] (float gr) { return juce::jmap (gr, 0.0f, 20.0f, 0.75f, -0.75f); }; // rad desde la vertical
        const auto pointAt = [&] (float ang, float rr) { return pivot + juce::Point<float> (std::sin (ang) * rr, -std::cos (ang) * rr); };
        juce::Path arc;
        arc.addCentredArc (pivot.x, pivot.y, radius, radius, 0.0f, -0.75f, 0.75f, true);
        g.setColour (ink (active).withMultipliedAlpha (0.6f));
        g.strokePath (arc, juce::PathStrokeType (1.2f));
        for (const auto gr : { 0.0f, 2.0f, 4.0f, 6.0f, 10.0f, 20.0f })
        {
            const auto ang = angleOf (gr);
            g.drawLine (juce::Line<float> (pointAt (ang, radius), pointAt (ang, radius - 6.0f)), 1.0f);
            label (g, juce::Rectangle<float> (22.0f, 11.0f).withCentre (pointAt (ang, radius + 8.0f)),
                   juce::String (-juce::roundToInt (gr)), juce::Justification::centred, active);
        }
        g.setColour (ink (active));
        g.drawLine (juce::Line<float> (pivot, pointAt (angleOf (needle), radius - 2.0f)), 1.6f);
        g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre (pivot));
        label (g, a.removeFromTop (11.0f), "GR dB", juce::Justification::centredLeft, active);
    }

    std::function<float()> read;
    float needle = 0.0f, bar = 0.0f, peak = 0.0f;
    juce::uint32 peakAt = 0;
};

//==============================================================================
// Dos pantallas apiladas (curva del compresor arriba y su VU debajo); top: fracción del alto para la de arriba
struct FxStack : juce::Component
{
    FxStack (juce::Component& a, juce::Component& b, float topShare) : upper (a), lower (b), share (topShare)
    {
        addAndMakeVisible (upper);
        addAndMakeVisible (lower);
    }
    void resized() override
    {
        auto r = getLocalBounds();
        upper.setBounds (r.removeFromTop (juce::roundToInt ((float) r.getHeight() * share)));
        r.removeFromTop (6);
        lower.setBounds (r);
    }
    juce::Component &upper, &lower;
    float share;
};

//==============================================================================
// Echo: golpe seco y repeticiones cada Time (o la figura de Sync al tempo; KoniSynthProcessor::echoGapSeconds), la primera
// a Mix y cada una ×Feedback; con Ping-Pong alternan arriba (L) y abajo (R). Ventana de 8 huecos
class EchoView : public FxScreen
{
public:
    explicit EchoView (KoniSynthProcessor& p) : FxScreen (p, 15)
    {
        setTooltip ("Repeats: the dry hit and each echo, every Time (or the Sync note value at the tempo), each one Feedback "
                    "times the previous. With Ping-Pong they alternate left (up) and right (down).");
    }

private:
    double gap() const
    {
        const auto g = koni.echoGapSeconds();
        return g > 0.0 ? g : 0.001 * raw ("echoTime"); // apagado: el tiempo libre
    }
    juce::String signature() override
    {
        return juce::String (gap(), 4) + "|" + juce::String (raw ("echoFeedback")) + "|" + juce::String (raw ("echoMix")) + "|"
             + juce::String ((int) on ("echoPingPong")) + juce::String ((int) on ("echoOn")) + juce::String (raw ("echoSync"));
    }

    void draw (juce::Graphics& g, juce::Rectangle<float> a) override
    {
        const auto active = on ("echoOn");
        const auto fb = juce::jmin (raw ("echoFeedback"), 1.1f), mix = raw ("echoMix");
        const auto pingPong = on ("echoPingPong");
        const auto plot = a.withTrimmedBottom (11.0f);
        const auto mid = pingPong ? plot.getCentreY() : plot.getBottom();
        const auto half = pingPong ? plot.getHeight() * 0.5f : plot.getHeight();
        const auto step = plot.getWidth() / 8.5f;
        g.setColour (ink (active).withMultipliedAlpha (0.25f));
        g.drawHorizontalLine (juce::roundToInt (mid), plot.getX(), plot.getRight());
        auto amp = 1.0f;
        for (int k = 0; k <= 8; ++k)
        {
            const auto h = half * juce::jlimit (0.0f, 1.0f, amp);
            const auto x = plot.getX() + 2.0f + step * (float) k;
            const auto up = ! pingPong || k % 2 == 1 || k == 0;
            g.setColour (ink (active).withMultipliedAlpha (k == 0 ? 0.55f : 1.0f));
            g.fillRect (juce::Rectangle<float> (x, up ? mid - h : mid, 3.0f, juce::jmax (1.0f, h)));
            amp = k == 0 ? mix : amp * fb;
        }
        const auto sync = juce::jlimit (0, 7, (int) raw ("echoSync"));
        static const char* beats[8] = { "", "1/4", "1/8D", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
        label (g, a.removeFromBottom (11.0f), juce::String (juce::roundToInt (gap() * 1000.0)) + " ms" + (sync > 0 ? juce::String ("  ") + beats[sync] : juce::String())
                                                  + (pingPong ? "  L/R" : ""), juce::Justification::centredLeft, active);
    }
};

//==============================================================================
// Plate: envolvente de la cola de un golpe: silencio durante el predelay, subida por la difusión y caída lineal en dB hasta
// -60 dB en el RT60 de Decay (Freeze: no cae). Ventana: predelay + 1,3 RT60 (de 0,5 a 30 s). Vertical de -60 a 0 dB
class PlateView : public FxScreen
{
public:
    explicit PlateView (KoniSynthProcessor& p) : FxScreen (p, 15)
    {
        setTooltip ("Plate tail of a hit: silence for the predelay, then the decay down to -60 dB at the Decay time (RT60). With "
                    "Freeze the tail holds.");
    }

private:
    juce::String signature() override
    {
        return juce::String (raw ("reverbDecay")) + "|" + juce::String (raw ("reverbPredelay")) + "|" + juce::String (raw ("reverbDiffusion"))
             + "|" + juce::String ((int) on ("reverbFreeze")) + juce::String ((int) on ("ambientOn"));
    }

    void draw (juce::Graphics& g, juce::Rectangle<float> a) override
    {
        const auto active = on ("ambientOn");
        const auto rt = raw ("reverbDecay"), pre = 0.001f * raw ("reverbPredelay");
        const auto diffusion = juce::jlimit (0.0f, 1.0f, raw ("reverbDiffusion"));
        const auto freeze = on ("reverbFreeze");
        const auto window = juce::jlimit (0.5f, 30.0f, pre + 1.3f * rt);
        const auto plot = a.withTrimmedBottom (11.0f);
        const auto xOf = [&] (float t) { return plot.getX() + plot.getWidth() * t / window; };
        const auto yOf = [&] (float db) { return juce::jmap (juce::jlimit (-60.0f, 0.0f, db), -60.0f, 0.0f, plot.getBottom(), plot.getY()); };
        const auto build = 0.005f + 0.045f * diffusion; // subida de la difusión (5-50 ms, representación)
        juce::Path fill;
        fill.startNewSubPath (xOf (0.0f), plot.getBottom());
        fill.lineTo (xOf (pre), plot.getBottom());
        for (int k = 0; k <= 100; ++k)
        {
            const auto t = pre + (window - pre) * (float) k / 100.0f;
            const auto since = t - pre;
            const auto rise = juce::jlimit (0.0f, 1.0f, since / build);
            const auto db = (freeze ? 0.0f : -60.0f * since / juce::jmax (0.05f, rt)) + Dyn::dbOf (juce::jmax (1.0e-3f, rise));
            fill.lineTo (xOf (t), yOf (db));
        }
        fill.lineTo (plot.getRight(), plot.getBottom());
        fill.closeSubPath();
        g.setColour (ink (active).withMultipliedAlpha (0.25f));
        g.fillPath (fill);
        g.setColour (ink (active));
        g.strokePath (fill, juce::PathStrokeType (1.5f));
        label (g, a.removeFromBottom (11.0f), (freeze ? juce::String ("FREEZE") : "RT60 " + (rt < 10.0f ? juce::String (rt, 1) : juce::String (juce::roundToInt (rt))) + " s")
                                                  + "  PRE " + juce::String (juce::roundToInt (pre * 1000.0f)) + " ms",
               juce::Justification::centredLeft, active);
    }
};

//==============================================================================
// Freq Shifter: espectro de un tono de referencia de 1 kHz: el seco (1 - Mix), la banda de arriba a 1 kHz + Shift con
// Mix · (1 + b) / 2 y la de abajo a |1 kHz - Shift| con Mix · (1 - b) / 2 (FrequencyShifter::process); 0-6 kHz lineal
class FshiftView : public FxScreen
{
public:
    explicit FshiftView (KoniSynthProcessor& p) : FxScreen (p, 15)
    {
        setTooltip ("A 1 kHz tone through the shifter: the dry line, the upper sideband (1 kHz + Shift) and the lower one "
                    "(1 kHz - Shift), weighted by Up/Down and Mix. Shifting is not transposing: harmonics stop being harmonic.");
    }

private:
    juce::String signature() override
    {
        return juce::String (raw ("fshiftHz")) + "|" + juce::String (raw ("fshiftBalance")) + "|" + juce::String (raw ("fshiftMix"))
             + "|" + juce::String ((int) on ("fshiftOn"));
    }

    void draw (juce::Graphics& g, juce::Rectangle<float> a) override
    {
        const auto active = on ("fshiftOn");
        const auto shift = raw ("fshiftHz"), b = raw ("fshiftBalance"), mix = raw ("fshiftMix");
        const auto plot = a.withTrimmedBottom (11.0f);
        const auto xOf = [&] (float f) { return plot.getX() + plot.getWidth() * juce::jlimit (0.0f, 6000.0f, f) / 6000.0f; };
        const auto bar = [&] (float f, float amp, float alpha)
        {
            if (amp <= 0.001f || f > 6000.0f) return;
            g.setColour (ink (active).withMultipliedAlpha (alpha));
            const auto h = plot.getHeight() * amp;
            g.fillRect (juce::Rectangle<float> (xOf (f) - 1.5f, plot.getBottom() - h, 3.0f, h));
        };
        g.setColour (ink (active).withMultipliedAlpha (0.2f));
        for (int k = 1; k < 6; ++k)
            g.drawVerticalLine (juce::roundToInt (xOf (1000.0f * (float) k)), plot.getY(), plot.getBottom());
        bar (1000.0f, 1.0f - mix, 0.45f);
        bar (1000.0f + shift, mix * 0.5f * (1.0f + b), 1.0f);
        bar (std::abs (1000.0f - shift), mix * 0.5f * (1.0f - b), 1.0f);
        label (g, a.removeFromBottom (11.0f), (shift >= 0.0f ? "+" : "") + (std::abs (shift) < 10.0f ? juce::String (shift, 2) : juce::String (juce::roundToInt (shift))) + " Hz",
               juce::Justification::centredLeft, active);
    }
};

//==============================================================================
// Medidores de OUTPUT: pico L y R de la salida final (los últimos 2048 valores del búfer del display, ≈ 43 ms a 48 kHz; tras
// el limitador) de -60 a 0 dBFS, con pico retenido 1 s, y reducción del limitador (meterGr, 0 a -12 dB) hacia abajo. Monitor:
// verde con señal (norma de LED del proyecto)
class OutputMeters : public FxScreen
{
public:
    explicit OutputMeters (KoniSynthProcessor& p) : FxScreen (p, 30)
    {
        setTooltip ("Output peak level, left and right, after the limiter (dBFS, with a 1 s peak hold), and the limiter's gain "
                    "reduction (GR).");
    }

private:
    juce::String signature() override
    {
        float pk[2] = { 0.0f, 0.0f };
        const auto pos = koni.scopeWritePos.load (std::memory_order_acquire);
        for (int i = 1; i <= 2048; ++i)
        {
            const auto idx = (size_t) ((pos - i) & (KoniSynthProcessor::scopeSize - 1));
            pk[0] = std::max (pk[0], std::abs (koni.scopeLeft[idx].load (std::memory_order_relaxed)));
            pk[1] = std::max (pk[1], std::abs (koni.scopeRight[idx].load (std::memory_order_relaxed)));
        }
        const auto now = juce::Time::getMillisecondCounter();
        for (int c = 0; c < 2; ++c)
        {
            const auto db = Dyn::dbOf (pk[c]);
            // caída de 45 dB/s hasta -61 dB (bajo la escala, -60): en silencio la firma deja de cambiar y no se repinta
            level[c] = db > level[c] ? db : std::max (-61.0f, level[c] - 1.5f);
            if (db >= hold[c] || now - holdAt[c] > 1000) { hold[c] = db; holdAt[c] = now; }
        }
        const auto target = juce::jlimit (0.0f, 12.0f, koni.limiter.meterGr.load (std::memory_order_relaxed));
        gr = target > gr ? target : gr * 0.85f;
        return juce::String (level[0], 1) + "|" + juce::String (level[1], 1) + "|" + juce::String (hold[0], 1) + juce::String (hold[1], 1)
             + "|" + juce::String (gr, 1) + juce::String ((int) on ("limOn"));
    }

    void draw (juce::Graphics& g, juce::Rectangle<float> a) override
    {
        auto head = a.removeFromTop (11.0f);
        const auto w = (a.getWidth() - 8.0f) / 3.0f;
        const auto yOf = [&] (float db) { return juce::jmap (juce::jlimit (-60.0f, 0.0f, db), -60.0f, 0.0f, a.getBottom(), a.getY()); };
        const juce::Colour live (0xff39d353); // verde de monitor
        for (int c = 0; c < 2; ++c)
        {
            const auto col = juce::Rectangle<float> (a.getX() + (w + 4.0f) * (float) c, a.getY(), w, a.getHeight());
            g.setColour (ink().withMultipliedAlpha (0.15f));
            g.fillRect (col);
            const auto top = yOf (level[c]);
            g.setColour (level[c] > -0.5f ? juce::Colour (0xffff3b2f) : level[c] > -60.0f ? live.withAlpha (0.85f) : ink().withMultipliedAlpha (0.2f));
            g.fillRect (col.withTop (top));
            if (hold[c] > -60.0f)
            {
                g.setColour (ink());
                g.drawHorizontalLine (juce::roundToInt (yOf (hold[c])), col.getX(), col.getRight());
            }
        }
        // GR del limitador: de arriba abajo, 0 a -12 dB
        const auto active = on ("limOn");
        const auto col = juce::Rectangle<float> (a.getX() + 2.0f * (w + 4.0f), a.getY(), w, a.getHeight());
        g.setColour (ink (active).withMultipliedAlpha (0.15f));
        g.fillRect (col);
        g.setColour (ink (active));
        g.fillRect (col.withHeight (col.getHeight() * gr / 12.0f));
        label (g, head.removeFromLeft (2.0f * w + 4.0f), "L  R", juce::Justification::centred);
        label (g, head, "GR", juce::Justification::centred, active);
    }

    float level[2] = { -120.0f, -120.0f }, hold[2] = { -120.0f, -120.0f }, gr = 0.0f;
    juce::uint32 holdAt[2] = { 0, 0 };
};

//==============================================================================
// Dibujo decorativo grande (FxDeco, Widgets.h) en el hueco de un módulo: tanque de muelles en Spring, casete en Media
struct FxDecor : juce::Component
{
    enum class Kind { springTank, cassette };
    explicit FxDecor (Kind k) : kind (k) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        kind == Kind::springTank ? FxDeco::springTank (g, r) : FxDeco::cassette (g, r);
    }
    const Kind kind;
};