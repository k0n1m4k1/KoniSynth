// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (JUCE ya incluido). No es una cabecera independiente.
#pragma once

//==============================================================================
// UI: interruptor deslizante horizontal de N posiciones (PanelSwitch; el SlideSwitch de Widgets.h es el de dos posiciones de la UI) ligado a un parámetro de elección o booleano, para los paneles de
// aparato (ThereminPanel, StylophonePanel). Clic en una posición o en su rótulo la elige; clic en el nombre pasa a la
// siguiente. Clic derecho: ParamMenu (MIDI Learn, Set value, Reset), como el resto de mandos. Con 2 posiciones los rótulos
// van a los lados de la corredera; con 3 o más, encima de cada posición. Kind::button: pulsador cuadrado con LED y el nombre
// a la derecha (X, -1, -2 del canto del Gen X-2). Rótulos "~sq" y "~tri": icono de onda cuadrada y triangular
class PanelSwitch : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum class Kind { slide, button };

    // values: índices del parámetro de cada posición (vacío = todos en orden). Si el valor actual no está entre ellos
    // (lfoTarget = Filter en el Theremin), la corredera queda en medio, atenuada
    PanelSwitch (APVTS& s, const juce::String& id, juce::String nameText, juce::StringArray positionLabels,
                 std::vector<int> positionValues = {}, Kind k = Kind::slide)
        : param (*s.getParameter (id)), name (std::move (nameText)), labels (std::move (positionLabels)),
          values (std::move (positionValues)), kind (k),
          attachment (param, [this] (float) { repaint(); }, s.undoManager),
          menu (s, id, *this)
    {
        if (values.empty())
        {
            const auto* choice = dynamic_cast<juce::AudioParameterChoice*> (&param);
            const auto n = choice != nullptr ? choice->choices.size() : 2;
            for (int i = 0; i < n; ++i)
                values.push_back (i);
        }
        while (labels.size() < (int) values.size())
            labels.add ({});
        setTooltip ((name.isNotEmpty() ? name + ": " : juce::String()) + paramTooltip (s, id));
        setRepaintsOnMouseActivity (true);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        attachment.sendInitialUpdate();
    }

    juce::Colour ink { 0xffeeeeee }, track { 0xff0d0d10 }, rim { 0xff6a6f80 }, slider { 0xffc8ccd4 };
    float fontPx = 11.5f;

    // Ancho que necesita con su texto (el panel lo usa para colocarlo)
    int preferredWidth() const
    {
        if (kind == Kind::button)
            return 22 + textWidth (name, true) + 4;
        auto w = textWidth (name, true) + (name.isNotEmpty() ? 8 : 0) + trackWidth();
        if (values.size() == 2)
            w += sideWidth (0) + sideWidth (1) + 12;
        return w + 2;
    }
    int preferredHeight() const { return kind == Kind::button ? 22 : (values.size() == 2 ? 22 : 34); }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        const auto pos = position();
        const auto hover = isMouseOverOrDragging();
        if (kind == Kind::button)
        {
            const auto box = juce::Rectangle<float> (18.0f, 18.0f).withCentre ({ r.getX() + 10.0f, r.getCentreY() });
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.fillRoundedRectangle (box.translated (0.0f, 1.5f), 2.0f);
            g.setColour (track.brighter (hover ? 0.25f : 0.1f));
            g.fillRoundedRectangle (box, 2.0f);
            g.setColour (rim);
            g.drawRoundedRectangle (box, 2.0f, 1.0f);
            const auto lamp = box.reduced (5.5f);
            Skin::ledBack (g, lamp, pos == 1, juce::Colour (0xffff3030), 0.35f, 2.5f);
            g.setColour (pos == 1 ? juce::Colour (0xffff5a4a) : juce::Colour (0xff3a1414));
            g.fillEllipse (lamp);
            text (g, name, { box.getRight() + 6.0f, r.getY(), r.getRight() - box.getRight() - 6.0f, r.getHeight() },
                  juce::Justification::centredLeft, true);
            return;
        }
        const auto t = trackBounds();
        if (name.isNotEmpty())
            text (g, name, { r.getX(), t.getY() - 3.0f, (float) textWidth (name, true) + 2.0f, t.getHeight() + 6.0f },
                  juce::Justification::centredLeft, true);
        // Rótulos: a los lados (2 posiciones) o encima de cada posición
        for (int i = 0; i < (int) values.size(); ++i)
            text (g, labels[i], labelBounds (i), juce::Justification::centred, false, i == pos ? 1.0f : 0.55f);
        // Corredera hundida y su mando
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (t.translated (0.0f, 1.0f), 3.0f);
        g.setColour (track);
        g.fillRoundedRectangle (t, 3.0f);
        g.setColour (rim);
        g.drawRoundedRectangle (t, 3.0f, 1.0f);
        const auto cell = t.getWidth() / (float) values.size();
        const auto x = pos >= 0 ? t.getX() + cell * (float) pos : t.getCentreX() - cell * 0.5f;
        const auto knob = juce::Rectangle<float> (x + 2.0f, t.getY() + 2.0f, cell - 4.0f, t.getHeight() - 4.0f);
        g.setGradientFill (juce::ColourGradient (slider.brighter (0.25f), knob.getX(), knob.getY(), slider.darker (0.35f),
                                                 knob.getX(), knob.getBottom(), false));
        g.setOpacity (pos >= 0 ? 1.0f : 0.4f);
        g.fillRoundedRectangle (knob, 2.0f);
        g.setOpacity (1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.35f)); // estrías del mando
        for (int k = -1; k <= 1; ++k)
            g.drawVerticalLine (juce::roundToInt (knob.getCentreX() + 3.0f * (float) k), knob.getY() + 2.0f, knob.getBottom() - 2.0f);
        if (hover)
        {
            g.setColour (Skin::accent().withAlpha (0.6f));
            g.drawRoundedRectangle (t.expanded (1.5f), 4.0f, 1.0f);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
            return; // ParamMenu
        if (kind == Kind::button)
        {
            choose (position() == 1 ? 0 : 1);
            return;
        }
        for (int i = 0; i < (int) values.size(); ++i)
            if (cellBounds (i).contains (e.position) || labelBounds (i).expanded (2.0f).contains (e.position))
            {
                choose (i);
                return;
            }
        const auto pos = position();
        choose (pos < 0 ? 0 : (pos + 1) % (int) values.size()); // nombre: la siguiente
    }

private:
    int position() const
    {
        const auto v = juce::roundToInt (param.convertFrom0to1 (param.getValue()));
        for (int i = 0; i < (int) values.size(); ++i)
            if (values[(size_t) i] == v)
                return i;
        return -1;
    }

    void choose (int i) { attachment.setValueAsCompleteGesture ((float) values[(size_t) i]); }

    juce::Font font (bool bold) const { return juce::Font (juce::FontOptions ("Bahnschrift", fontPx, bold ? juce::Font::bold : juce::Font::plain)).withExtraKerningFactor (0.06f); }
    int textWidth (const juce::String& s, bool bold) const
    {
        if (s.startsWith ("~")) return 18;
        return s.isEmpty() ? 0 : juce::roundToInt (juce::GlyphArrangement::getStringWidth (font (bold), s)) + 2;
    }
    // Celda por posición: 24 px, o el rótulo más ancho + 8 si van encima (3 o más posiciones: FILT / OSC / LFO)
    int cellWidth() const
    {
        auto w = 24;
        if (values.size() > 2)
            for (const auto& l : labels)
                w = std::max (w, textWidth (l, false) + 8);
        return w;
    }
    int trackWidth() const { return cellWidth() * (int) values.size(); }
    int sideWidth (int i) const { return textWidth (labels[i], false); }

    juce::Rectangle<float> trackBounds() const
    {
        const auto r = getLocalBounds().toFloat();
        auto x = r.getX() + (float) textWidth (name, true) + (name.isNotEmpty() ? 8.0f : 0.0f);
        if (values.size() == 2)
            x += (float) sideWidth (0) + 6.0f;
        const auto y = values.size() == 2 ? r.getCentreY() - 7.0f : r.getBottom() - 16.0f;
        return { x, y, (float) trackWidth(), 14.0f };
    }
    juce::Rectangle<float> cellBounds (int i) const
    {
        const auto t = trackBounds();
        const auto cell = t.getWidth() / (float) values.size();
        return { t.getX() + cell * (float) i, t.getY() - 2.0f, cell, t.getHeight() + 4.0f };
    }
    juce::Rectangle<float> labelBounds (int i) const
    {
        const auto t = trackBounds();
        if (values.size() == 2)
        {
            const auto w = (float) sideWidth (i);
            return i == 0 ? juce::Rectangle<float> (t.getX() - 6.0f - w, t.getY() - 3.0f, w, t.getHeight() + 6.0f)
                          : juce::Rectangle<float> (t.getRight() + 6.0f, t.getY() - 3.0f, w, t.getHeight() + 6.0f);
        }
        const auto c = cellBounds (i);
        return { c.getX(), t.getY() - 17.0f, c.getWidth(), 14.0f };
    }

    void text (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> area, juce::Justification j, bool bold, float alpha = 1.0f) const
    {
        if (s.startsWith ("~"))
        {
            // Iconos de onda: cuadrada (~sq) y triangular (~tri), 12 × 8 px
            const auto c = area.getCentre();
            juce::Path p;
            if (s == "~sq")
            {
                p.startNewSubPath (c.x - 7.0f, c.y + 4.0f); p.lineTo (c.x - 7.0f, c.y - 4.0f); p.lineTo (c.x, c.y - 4.0f);
                p.lineTo (c.x, c.y + 4.0f); p.lineTo (c.x + 7.0f, c.y + 4.0f); p.lineTo (c.x + 7.0f, c.y - 4.0f);
            }
            else
            {
                p.startNewSubPath (c.x - 7.0f, c.y + 4.0f); p.lineTo (c.x - 3.5f, c.y - 4.0f); p.lineTo (c.x + 3.5f, c.y + 4.0f);
                p.lineTo (c.x + 7.0f, c.y - 4.0f);
            }
            g.setColour (ink.withAlpha (alpha));
            g.strokePath (p, juce::PathStrokeType (1.4f));
            return;
        }
        g.setFont (font (bold));
        g.setColour (ink.withAlpha (alpha));
        g.drawText (s, area, j, false);
    }

    juce::RangedAudioParameter& param;
    juce::String name;
    juce::StringArray labels;
    std::vector<int> values;
    Kind kind;
    juce::ParameterAttachment attachment;
    ParamMenu menu;
};
