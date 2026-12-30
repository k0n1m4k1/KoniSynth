// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (tras UI/XyPad.h y UI/ScaleBar.h). No es una
// cabecera independiente.
#pragma once

//==============================================================================
// Cara del pad X/Y en el Theremin. X (thereminPitch) = distancia de la mano a la antena de tono (Physical) o tono
// lineal (Ideal); Y (thereminVolume) = volumen, a 0 cuando la mano se aleja. La rejilla marca dónde suena cada semitono
// según el modelo activo, incluido el descenso de tono por el acoplamiento (frecuencia audible = √(Δf² - Lock²)); la
// zona sombreada es la de enganche (silencio)
class ThereminFace : public PadFace
{
public:
    explicit ThereminFace (APVTS& parameters) : state (parameters) {}

    const char* pitchId() const override { return "thereminPitch"; }
    const char* levelId() const override { return "thereminVolume"; }
    PadHand::Range range() const override { return { 0.0f, 1.0f }; } // la posición de la mano: su altura no es lineal

    bool refresh (const PadControls& controls) override
    {
        const Shown latest { valueOf ("thereminPitch"), valueOf ("thereminVolume"), valueOf ("thereminRange"),
                             valueOf ("thereminField"), valueOf ("thereminLock"), valueOf ("thereminZero"),
                             valueOf ("thereminModel") < 0.5f, controls.getVertical().position() };
        if (latest == shown)
            return false;
        shown = latest;
        field.configure (topHz(), shown.field, shown.zero);
        return true;
    }

    void paint (juce::Graphics& g, juce::Rectangle<float> r) const override
    {
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (r, 0.0f);
        // Antenas dibujadas (decorado): la de tono, vertical y cromada, en el borde derecho (la distancia X se mide
        // hacia ella); el lazo de volumen a la izquierda, tenue para no tapar la rejilla
        {
            const juce::Rectangle<float> rod (r.getRight() - 14.0f, r.getY() + 4.0f, 8.0f, r.getHeight() - 8.0f);
            juce::ColourGradient chrome (juce::Colour (0xff777777), rod.getX(), 0.0f,
                                         juce::Colour (0xff888888), rod.getRight(), 0.0f, false);
            chrome.addColour (0.45, juce::Colour (0xfff2f2f2));
            g.setGradientFill (chrome);
            g.fillRoundedRectangle (rod, 4.0f);
            const auto loopH = juce::jmin (r.getHeight() * 0.6f, 120.0f);
            g.setColour (juce::Colour (0xffc8c8c8).withAlpha (0.35f));
            const juce::Point<float> loopCentre (r.getX() + 6.0f + loopH * 0.3f, r.getCentreY());
            g.drawEllipse (juce::Rectangle<float> (loopH * 0.55f, loopH).withCentre (loopCentre), 4.0f);
        }
        g.setFont (juce::FontOptions (12.0f));

        const auto xToPixel = [&r] (double x) { return r.getX() + r.getWidth() * (float) x; };

        // Zona de enganche: entre el punto de batido cero y donde el batido alcanza Lock
        if (shown.physical && shown.lock > 0.0f)
        {
            const auto xZero = juce::jlimit (0.0, 1.0, ThereminField::xForDistance (shown.zero));
            const auto xLock = field.xForBeat (shown.lock);
            if (xLock > xZero)
            {
                g.setColour (juce::Colour (0xffc84242).withAlpha (0.15f));
                const auto zone = r.withLeft (xToPixel (xZero)).withRight (xToPixel (xLock));
                g.fillRect (zone);
                g.setColour (juce::Colours::white.withAlpha (0.35f));
                g.drawText ("lock", zone.withTop (r.getBottom() - 16.0f), juce::Justification::centred);
            }
        }

        // Rejilla: una línea por semitono hasta el tono máximo; naturales más visibles que alteraciones; C con etiqueta
        for (int note = 24; note <= 120; ++note)
        {
            const auto x = xOfNote (note);
            if (x < 0.0)
                continue;

            const auto px = xToPixel (x);
            const auto isC = note % 12 == 0;
            const auto isSharp = juce::MidiMessage::getMidiNoteName (note, true, false, 4).contains ("#");

            g.setColour (juce::Colours::white.withAlpha (isC ? 0.45f : (isSharp ? 0.06f : 0.16f)));
            g.drawVerticalLine (juce::roundToInt (px), r.getY(), r.getBottom());

            if (isC)
                g.drawText (juce::MidiMessage::getMidiNoteName (note, true, true, 4),
                            juce::Rectangle<float> (px + 3.0f, r.getBottom() - 16.0f, 40.0f, 14.0f),
                            juce::Justification::left);
        }
    }

    float snapped (float hand) const override // la nota más cercana a la mano, de la escala del pie si está encendida
    {
        const auto scaleMask = ScaleBar::info (state).first;
        auto best = -1.0;
        for (int note = lowestNote; note <= highestNote; ++note)
        {
            const auto x = xOfNote (note);
            if (x < 0.0 || ! PadHand::isInScale (note, scaleMask))
                continue;
            if (best < 0.0 || std::abs (x - hand) < std::abs (best - hand))
                best = x;
        }
        return best < 0.0 ? hand : (float) best;
    }

    juce::String reading (const PadControls& controls) const override
    {
        juce::String text;
        if (shown.physical)
            text << juce::String (ThereminField::distanceForX (shown.pitch), 1) << " cm   ";
        text << pitchText() << "   vol " << juce::roundToInt (shown.volume * 100.0f) << " %";
        if (! controls.getVertical().movesLevel())
            text << "   " << controls.getVertical().text();
        return text;
    }

    juce::String hint (const PadControls&) const override
    {
        const juce::String across = shown.physical ? "hand distance (antenna on the right)" : "pitch";
        return "Click & drag: X = " + across + ", Y = volume. Right-click: options";
    }

private:
    static constexpr int lowestNote = 24, highestNote = 120; // las que dibuja la rejilla

    struct Shown // lo que se dibuja
    {
        float pitch = -1.0f, volume = 0.0f, range = 3.0f, field = 10.0f, lock = 12.0f, zero = 60.0f;
        bool physical = true;
        float vertical = 0.0f;
        bool operator== (const Shown&) const = default;
    };

    float valueOf (const char* parameterId) const { return state.getRawParameterValue (parameterId)->load(); }
    double topHz() const { return (double) Theremin::lowHz * std::exp2 ((double) shown.range); }

    // El tono estático en la posición de la mano, sin glide, LFO ni deriva. 0 con los osciladores enganchados
    double shownHz() const
    {
        if (! shown.physical)
            return Theremin::lowHz * std::exp2 (shown.range * shown.pitch);
        const auto beat = std::abs (field.beatAt (ThereminField::distanceForX (shown.pitch)));
        return beat > shown.lock ? std::sqrt (beat * beat - (double) shown.lock * shown.lock) : 0.0;
    }

    juce::String pitchText() const
    {
        constexpr double lowestAudible = 20.0; // Hz
        const auto hz = shownHz();
        if (hz < lowestAudible)
            return hz > 0.0 ? "sub-audio" : "locked";
        const auto midi = 69.0 + 12.0 * std::log2 (hz / 440.0);
        const auto nearest = juce::roundToInt (midi);
        const auto cents = juce::roundToInt (100.0 * (midi - nearest));
        const auto name = juce::MidiMessage::getMidiNoteName (nearest, true, true, 4);
        return name + (cents >= 0 ? " +" : " ") + juce::String (cents) + " ct   " + juce::String (hz, 1) + " Hz";
    }

    double xOfNote (int note) const // 0..1, con el campo configurado; negativo si el modelo no llega a ella
    {
        const auto hz = 440.0 * std::exp2 ((note - 69) / 12.0);
        if (hz > topHz() * 1.0001)
            return -1.0;
        if (shown.physical)
            return field.xForBeat (std::sqrt (hz * hz + (double) shown.lock * shown.lock)); // batido para oír hz
        return note < Theremin::lowNote ? -1.0 : (note - Theremin::lowNote) / (12.0 * shown.range);
    }

    APVTS& state;
    Shown shown;
    ThereminField field;
};
