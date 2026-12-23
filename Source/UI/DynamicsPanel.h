// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación; usa las declaraciones previas de
// KoniSynth.cpp (JUCE, Dyn, Section, KoniSynthProcessor). No es una cabecera independiente.
#pragma once

//==============================================================================
// UI: curva de transferencia del compresor (entrada -> salida en dB, de -60 a 0 dB en ambos ejes) con el nivel actual del
// detector como punto, y medidor de reducción de ganancia del compresor (barra + pico retenido 1 s); con withLimiter, también
// el techo y el medidor del limitador. En el bloque Compressor del rack (grupo DYNAMICS) va sin el limitador, que es de OUTPUT.
// La curva sale de la misma función que el audio (Dyn::gainReductionDb), con el maquillaje sumado. Editable: asa en el codo
// (Threshold en horizontal, Makeup en vertical), asa en 0 dB de entrada (Ratio) y la línea del techo del limitador (Ceiling)
class TransferCurve : public juce::Component, private juce::Timer
{
public:
    explicit TransferCurve (KoniSynthProcessor& p, bool withLimiter = true)
        : koni (p), apvts (p.apvts), showLimiter (withLimiter),
          kneeDot (p.apvts, "compThreshold", "compMakeup", "Drag: left/right = Threshold, up/down = Makeup."),
          ratioDot (p.apvts, nullptr, "compRatio", "Drag up/down: the output at 0 dB input sets the Ratio."),
          ceilingDot (p.apvts, nullptr, "limCeiling", "Drag up/down: limiter ceiling.")
    {
        for (auto* d : { &kneeDot, &ratioDot }) addAndMakeVisible (*d);
        if (showLimiter) addAndMakeVisible (ceilingDot);
        kneeDot.onDrag = [this] (juce::Point<float> q)
        {
            const auto thr = juce::jlimit (-60.0f, 0.0f, dbX (q.x));
            ParamDot::set (kneeDot.px, thr);
            // Makeup para que la curva pase por el puntero en el umbral
            ParamDot::set (kneeDot.py, dbY (q.y) - (thr - Dyn::gainReductionDb (thr, thr, raw ("compRatio"), knee())));
        };
        ratioDot.onDrag = [this] (juce::Point<float> q)
        {
            // Rejilla del parámetro (1001 valores): el ratio cuya salida a 0 dB queda más cerca del puntero
            auto* p = ratioDot.py;
            const auto target = dbY (q.y), thr = raw ("compThreshold"), makeup = raw ("compMakeup");
            auto best = p->getValue();
            auto bestCost = std::numeric_limits<float>::max();
            for (int k = 0; k <= 1000; ++k)
            {
                const auto u = (float) k / 1000.0f;
                const auto c = std::abs (-Dyn::gainReductionDb (0.0f, thr, p->convertFrom0to1 (u), knee()) + makeup - target);
                if (c < bestCost - 1.0e-6f) { bestCost = c; best = u; }
            }
            p->setValueNotifyingHost (best);
        };
        ceilingDot.onDrag = [this] (juce::Point<float> q) { ParamDot::set (ceilingDot.py, dbY (q.y)); };
        startTimerHz (30);
    }

    // Las asas siguen al trazado al cambiar de tamaño: el temporizador solo las recoloca si cambia un valor
    void resized() override { place(); }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // display: sus colores también en el skin claro
        auto meters = getLocalBounds().toFloat().reduced (6.0f).removeFromRight (metersW());
        const auto r = plot();
        Skin::well (g, r.expanded (Skin::current() == Skin::standard ? 2.0f : 0.0f), 0.35f); // Modern: el display 2 px por fuera del trazado
        g.setFont (juce::FontOptions (10.0f));
        auto px = [&r] (float db) { return r.getX() + r.getWidth() * (db + 60.0f) / 60.0f; };
        auto py = [&r] (float db) { return r.getBottom() - r.getHeight() * (db + 60.0f) / 60.0f; };
        for (float db = -60.0f; db <= 0.0f; db += 12.0f)
        {
            g.setColour (Skin::white().withAlpha (0.08f));
            g.drawVerticalLine (juce::roundToInt (px (db)), r.getY(), r.getBottom());
            g.drawHorizontalLine (juce::roundToInt (py (db)), r.getX(), r.getRight());
            g.setColour (Skin::white().withAlpha (0.45f));
            g.drawText (juce::String ((int) db), juce::Rectangle<float> (px (db) + 2, r.getBottom() - 12, 30, 12), juce::Justification::left);
        }
        g.setColour (Skin::white().withAlpha (0.2f));
        g.drawLine (r.getX(), r.getBottom(), r.getRight(), r.getY()); // 1:1
        const auto thr = raw ("compThreshold"), ratio = raw ("compRatio"), makeup = raw ("compMakeup");
        const auto knee = this->knee();
        juce::Path curve;
        for (int i = 0; i <= 120; ++i)
        {
            const auto x = -60.0f + 0.5f * (float) i;
            const auto y = juce::jlimit (-60.0f, 0.0f, x - Dyn::gainReductionDb (x, thr, ratio, knee) + makeup);
            if (i == 0) curve.startNewSubPath (px (x), py (y)); else curve.lineTo (px (x), py (y));
        }
        const auto on = raw ("compOn") > 0.5f;
        g.setColour (Skin::c (0xff42a2c8).withAlpha (on ? 1.0f : 0.4f));
        g.strokePath (curve, juce::PathStrokeType (2.0f));
        if (on && level > -60.0f)
        {
            const auto y = juce::jlimit (-60.0f, 0.0f, level - Dyn::gainReductionDb (level, thr, ratio, knee) + makeup);
            g.setColour (Skin::c (0xffffb000));
            g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ px (std::min (level, 0.0f)), py (y) }));
        }
        if (showLimiter) // techo del limitador (al final de la cadena: no está en esta curva, se dibuja como referencia de salida)
        {
            const auto limOn = raw ("limOn") > 0.5f;
            g.setColour (Skin::c (0xffd8402a).withAlpha (limOn ? 0.85f : 0.3f));
            const auto yc = py (raw ("limCeiling"));
            g.drawLine (r.getX(), yc, r.getRight(), yc, 1.2f);
            g.setFont (juce::FontOptions (10.0f));
            g.drawText ("LIM " + juce::String (raw ("limCeiling"), 1) + " dB", juce::Rectangle<float> (r.getX() + 4, yc + 2, 90, 12), juce::Justification::left);
        }
        g.setColour (Skin::white().withAlpha (0.6f));
        g.drawText ("in (dB) ->", r.reduced (4).removeFromBottom (26).removeFromTop (12), juce::Justification::centredRight); // sobre los números del eje
        if (showCompMeter)
            meter (g, meters.removeFromLeft (45.0f).reduced (6.0f, 0.0f), "COMP", comp, compPeak, on);
        if (showLimiter)
            meter (g, meters.reduced (6.0f, 0.0f), "LIM", lim, limPeak, raw ("limOn") > 0.5f);
    }

private:
    // Barra de reducción de ganancia, de arriba abajo, 0-24 dB
    static void meter (juce::Graphics& g, juce::Rectangle<float> r, const char* name, float gr, float peak, bool on)
    {
        g.setColour (Skin::white().withAlpha (0.6f));
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        g.drawText (name, r.removeFromTop (14.0f), juce::Justification::centred);
        auto val = r.removeFromBottom (14.0f);
        Skin::well (g, r, 0.35f);
        const auto h = r.getHeight() * juce::jlimit (0.0f, 1.0f, gr / 24.0f);
        g.setColour (Skin::c (0xffd8402a).withAlpha (on ? 1.0f : 0.3f));
        g.fillRect (r.withHeight (h));
        g.setColour (Skin::white());
        g.drawHorizontalLine (juce::roundToInt (r.getY() + r.getHeight() * juce::jlimit (0.0f, 1.0f, peak / 24.0f)), r.getX(), r.getRight());
        g.setFont (juce::FontOptions (10.0f));
        g.drawText ("-" + juce::String (peak, 1), val, juce::Justification::centred);
    }

    float raw (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    float knee() const { return (int) raw ("compMode") == Compressor::opto ? std::max (raw ("compKnee"), 12.0f) : raw ("compKnee"); }
    juce::Rectangle<float> plot() const
    {
        auto area = getLocalBounds().toFloat().reduced (6.0f);
        area.removeFromRight (metersW());
        return area.withSizeKeepingCentre (std::min (area.getWidth(), area.getHeight()), std::min (area.getWidth(), area.getHeight()));
    }
    float dbX (float x) const { const auto r = plot(); return -60.0f + 60.0f * (x - r.getX()) / r.getWidth(); }
    float dbY (float y) const { const auto r = plot(); return -60.0f + 60.0f * (r.getBottom() - y) / r.getHeight(); }
    void place()
    {
        const auto r = plot();
        const auto px = [&r] (float db) { return r.getX() + r.getWidth() * (db + 60.0f) / 60.0f; };
        const auto py = [&r] (float db) { return r.getBottom() - r.getHeight() * (juce::jlimit (-60.0f, 0.0f, db) + 60.0f) / 60.0f; };
        const auto thr = raw ("compThreshold"), ratio = raw ("compRatio"), makeup = raw ("compMakeup");
        const auto at = [] (ParamDot& d, float x, float y) { d.setBounds (juce::Rectangle<int> (20, 20).withCentre ({ juce::roundToInt (x), juce::roundToInt (y) })); };
        at (kneeDot, px (thr), py (thr - Dyn::gainReductionDb (thr, thr, ratio, knee()) + makeup));
        at (ratioDot, px (0.0f) - 10.0f, py (-Dyn::gainReductionDb (0.0f, thr, ratio, knee()) + makeup));
        if (showLimiter)
            at (ceilingDot, px (-6.0f), py (raw ("limCeiling")));
    }

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        const auto now = juce::Time::getMillisecondCounter();
        comp = koni.compressor.meterGr.load (std::memory_order_relaxed);
        lim = koni.limiter.meterGr.load (std::memory_order_relaxed);
        level = koni.compressor.meterLevel.load (std::memory_order_relaxed);
        if (comp >= compPeak || now - compAt > 1000) { compPeak = comp; compAt = now; }
        if (lim >= limPeak || now - limAt > 1000) { limPeak = lim; limAt = now; }
        // Solo si cambia algo de lo que se dibuja: medidores, punto del detector y parámetros de la curva (antes, 30 repintados
        // por segundo también en silencio, y cada uno obliga a presentar un fotograma de la ventana)
        const std::array<float, 13> now2 { comp, lim, level, compPeak, limPeak, raw ("compThreshold"), raw ("compRatio"), raw ("compMakeup"),
                                           raw ("compKnee"), raw ("compMode"), raw ("compOn"), raw ("limCeiling"), raw ("limOn") };
        if (now2 == shown)
            return;
        shown = now2;
        place();
        repaint();
    }
    std::array<float, 13> shown {};

    float metersW() const { return (showCompMeter ? 45.0f : 0.0f) + (showLimiter ? 45.0f : 0.0f); }

public:
    // Sin la barra COMP (bloque Compressor del rack: la reducción la dan el VU de aguja y su barra, UI/FxViews.h)
    void hideCompMeter() { showCompMeter = false; resized(); repaint(); }

private:
    bool showCompMeter = true;
    KoniSynthProcessor& koni;
    APVTS& apvts;
    bool showLimiter = true;
    ParamDot kneeDot, ratioDot, ceilingDot;
    float comp = 0, lim = 0, level = -120.0f, compPeak = 0, limPeak = 0;
    juce::uint32 compAt = 0, limAt = 0;
};
