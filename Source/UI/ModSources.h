// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Fichas de las fuentes de la matriz de modulación (Dsp/ModMatrix.h), para arrastrarlas sobre un mando: al soltar una sobre un
// mando que es destino (Knob::itemDropped) se crea su ruta en la primera ranura libre al +25 %. Dos grupos: continuas (LFO,
// envolventes, rueda, aftertouch, timbre MPE, bend: un valor que se mueve) y por nota (Velocity, Key Track, Random: fijas
// desde el note-on de cada nota; ficha con la marca cuadrada). El color es el de la fuente (MatrixUi::sourceColour).
// Se incluye desde KoniSynth.cpp (mismo TU), tras UI/Widgets.h.
#pragma once

class ModSourceChips : public juce::Component
{
public:
    ModSourceChips()
    {
        for (int src = 1; src < ModMatrix::numSources; ++src)
            if (! MatrixUi::perNote (src)) add (src);
        for (int src = 1; src < ModMatrix::numSources; ++src)
            if (MatrixUi::perNote (src)) add (src);
    }

    // Ancho que piden todas en una fila: su texto + 34 px cada una (escalados con la letra) y 6 de separación
    int preferredWidth() const
    {
        int w = 0;
        for (auto& c : chips) w += c->preferredWidth() + 6;
        return w + 10;
    }

    void resized() override
    {
        // Letra de 13,5 px si caben todas en una fila; si no, se reduce de 0,5 en 0,5 hasta 10,5 (14 fichas: de ~1320 a ~1070 px
        // de ancho, estimado con ~6 px por carácter a 13,5 px). Una fila centrada en alto (hasta 28 px: el alto de la barra menos 1 px
        // por lado); si ni así cabe, dos de 24
        auto r = getLocalBounds().reduced (2, 0);
        for (auto size = Chip::maxFont; size >= Chip::minFont; size -= 0.5f)
        {
            for (auto& c : chips) c->fontSize = size;
            if (preferredWidth() <= r.getWidth()) break;
        }
        for (auto& c : chips) c->repaint();
        const auto rows = preferredWidth() > r.getWidth() ? 2 : 1;
        const auto h = rows == 1 ? juce::jlimit (20, 28, r.getHeight() - 2) : 24, gap = 6;
        auto y = r.getCentreY() - (rows * h + (rows - 1) * gap) / 2;
        auto x = r.getX();
        for (auto& c : chips)
        {
            const auto w = c->preferredWidth();
            if (x + w > r.getRight() && x > r.getX()) { x = r.getX(); y += h + gap; }
            c->setBounds (x, y, w, h);
            x += w + 6;
        }
    }

private:
    struct Chip : juce::Component, juce::SettableTooltipClient
    {
        explicit Chip (int s) : source (s)
        {
            setMouseCursor (juce::MouseCursor::DraggingHandCursor);
            setTooltip (juce::String ("Drag ") + ModMatrix::sourceNames()[s] + " onto a knob: it moves that knob (a new matrix route, "
                        "+25 %). The pilot lamps under the knob show it; click them to set the amount."
                        + (MatrixUi::perNote (s) ? " Per note: each note keeps its own value from its note-on." : ""));
        }
        float scale() const { return fontSize / maxFont; } // márgenes y marca, con la letra
        int preferredWidth() const
        {
            return juce::roundToInt (juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (fontSize, juce::Font::bold)),
                                                                             ModMatrix::sourceNames()[source]) + 34.0f * scale());
        }
        void paint (juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat().reduced (0.5f);
            const auto colour = MatrixUi::sourceColour (source);
            g.setColour (Skin::white().withAlpha (isMouseOver() ? 0.12f : 0.06f));
            g.fillRoundedRectangle (r, 0.0f);
            g.setColour (isMouseOver() ? Skin::accent() : Skin::white().withAlpha (0.16f));
            g.drawRoundedRectangle (r, 0.0f, 1.0f);
            const auto mark = juce::Rectangle<float> (10.0f * scale(), 10.0f * scale()).withCentre ({ r.getX() + 14.0f * scale(), r.getCentreY() });
            g.setColour (colour.withAlpha (0.35f));
            g.fillEllipse (mark.expanded (2.5f));
            g.setColour (colour);
            if (MatrixUi::perNote (source)) g.fillRoundedRectangle (mark, 0.0f); // por nota: marca cuadrada
            else g.fillEllipse (mark);
            g.setColour (Skin::white());
            g.setFont (juce::FontOptions (fontSize, juce::Font::bold));
            g.drawText (ModMatrix::sourceNames()[source], r.withTrimmedLeft (24.0f * scale()), juce::Justification::centredLeft);
        }
        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (e.getDistanceFromDragStart() < 4) return;
            if (auto* c = juce::DragAndDropContainer::findParentDragContainerFor (this); c != nullptr && ! c->isDragAndDropActive())
                c->startDragging ("modsrc:" + juce::String (source), this);
        }
        // el de la tira SIGNAL es 14 (regular); en negrita, 13,5 ocupa lo mismo. Menos si no caben (ModSourceChips::resized)
        static constexpr float maxFont = 13.5f, minFont = 10.5f;
        float fontSize = maxFont;
        const int source;
    };

    void add (int src)
    {
        auto& c = chips.emplace_back (std::make_unique<Chip> (src));
        addAndMakeVisible (*c);
    }

    std::vector<std::unique_ptr<Chip>> chips;
};

// Barra MOD bajo la tira SIGNAL: rótulo MOD, las fichas, el botón Matrix (n)... (diálogo de la matriz, con el número de rutas
// activas) y Random Fade como perilla pequeña con su valor. Clic derecho en un hueco: Reset matrix to preset / to defaults (las 8 ranuras
// y Random Fade). Mismo fondo que SignalStrip. Con ENGINE acoplado va fija sobre el scroll; en su ventana flotante, como una
// fila más (por eso es una Section sin marco, como SignalStrip)
// Botón con el relieve de la ficha Mixer de la tira SIGNAL (UI/WaveView.h): sombra, cara en degradado, canto superior
// iluminado y contorno; texto de 14 px. Pulsado, sin sombra y 1 px más abajo
struct RaisedButton : juce::Button
{
    explicit RaisedButton (const juce::String& text) : juce::Button (text) {} // el constructor de juce::Button es protegido
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto b = getLocalBounds().toFloat().reduced (1.0f, 2.0f);
        if (down) b.translate (0.0f, 1.0f);
        else
        {
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillRoundedRectangle (b.translated (0.0f, 1.5f), 0.0f);
        }
        g.setGradientFill (juce::ColourGradient (Skin::c (over ? 0xff646c76 : 0xff59616b), 0.0f, b.getY(), Skin::c (0xff262a30), 0.0f, b.getBottom(), false));
        g.fillRoundedRectangle (b, 0.0f);
        g.setColour (juce::Colours::white.withAlpha (0.18f));
        g.drawHorizontalLine (juce::roundToInt (b.getY() + 1.0f), b.getX() + 3.0f, b.getRight() - 3.0f);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawRoundedRectangle (b, 0.0f, 1.0f);
        g.setColour (Skin::white().withAlpha (0.9f));
        g.setFont (juce::FontOptions (14.0f));
        g.drawText (getButtonText(), b, juce::Justification::centred, false);
    }
};

class ModSourceBar : public Section
{
public:
    explicit ModSourceBar (APVTS& s) : Section ({}), apvts (s), fadeAttachment (s, "mtxRandomFade", fade), fadeMenu (s, "mtxRandomFade", fade)
    {
        hideFrame();
        stretchToFill = true;
        addAndMakeVisible (chips);
        matrix.setTooltip ("Modulation matrix of the Synth engine: 8 slots, each a source (LFOs, envelopes, velocity, key, wheel, "
                           "aftertouch, MPE timbre, random, bend, Osc 2, Osc 3, noise) moving a destination per voice. The number in brackets is the "
                           "count of active routes; the pilot lamps under the knobs show them.");
        matrix.setMouseCursor (juce::MouseCursor::PointingHandCursor);
        matrix.onClick = [this] { if (onMatrix) onMatrix(); };
        addAndMakeVisible (matrix);
        fade.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        fade.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        fade.setTooltip (paramTooltip (s, "mtxRandomFade"));
        fade.onValueChange = [this] { fadeValue.setText (fade.getTextFromValue (fade.getValue()), juce::dontSendNotification); };
        fade.onValueChange();
        addAndMakeVisible (fade);
        for (auto* l : { &fadeLabel, &fadeValue })
        {
            l->setFont (juce::FontOptions (13.0f));
            l->setJustificationType (juce::Justification::centredLeft);
            l->setInterceptsMouseClicks (false, false);
            addAndMakeVisible (*l);
        }
        fadeLabel.setText ("Random Fade", juce::dontSendNotification);
    }

    std::function<void()> onMatrix;                  // abre el diálogo de la matriz (el editor)
    std::function<juce::StringArray()> matrixIds;    // parámetros del diálogo, para Reset matrix (al preset o a los valores por defecto)
    void setRoutes (int routes)
    {
        matrix.setButtonText (routes == 0 ? juce::String ("Matrix...") : "Matrix (" + juce::String (routes) + ")...");
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu() && e.originalComponent == this && matrixIds)
            showResetMenu (apvts, *this, "matrix", matrixIds);
    }

    float layoutWeight() const override { return 1.3f; }
    float naturalWidth() const override { return 420.0f; }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (0.0f, 1.0f);
        g.setColour (Skin::c (0xff14171b).withAlpha (0.85f));
        g.fillRoundedRectangle (r, 0.0f);
        g.setColour (Skin::c (0xff3a434d));
        g.drawRoundedRectangle (r.reduced (0.5f), 0.0f, 1.0f);
        g.setColour (Skin::white().withAlpha (0.55f));
        g.setFont (juce::FontOptions (12.5f)); // como SIGNAL
        g.drawText ("MOD", r.withX (r.getX() + 10.0f).withWidth (40.0f), juce::Justification::centredLeft);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (0, 1);
        r.removeFromLeft (52); // rótulo MOD (como SIGNAL en la tira de señal)
        auto right = r.removeFromRight (124 + 92 + 28 + 46);
        matrix.setBounds (right.removeFromLeft (124).reduced (4, 3));
        fadeLabel.setBounds (right.removeFromLeft (92).withTrimmedLeft (6));
        fade.setBounds (right.removeFromLeft (28).withSizeKeepingCentre (26, 26));
        fadeValue.setBounds (right.withTrimmedLeft (4));
        chips.setBounds (r);
    }

private:
    APVTS& apvts;
    ModSourceChips chips;
    RaisedButton matrix { "Matrix..." };
    juce::Slider fade;
    juce::Label fadeLabel, fadeValue;
    APVTS::SliderAttachment fadeAttachment; // tras fade: orden de construcción
    ParamMenu fadeMenu;
};
