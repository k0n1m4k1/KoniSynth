// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, tras UI/OplBoardPanel.h y antes de UI/Editor.h, dentro de la misma unidad de compilación;
// usa las declaraciones previas (JUCE, Params, ChipPanel: ChipLook, RackSurface, WheelGate, ParamMenu, VlLook, PvLook,
// Displays: GusDisplay). No es una cabecera independiente.
#pragma once

//==============================================================================
// Panel del motor Gravis UltraSound con la tarjeta (maqueta aprobada: User/GUS/Panel/mockup-rack.html; de ahí salen todas las
// coordenadas). Diseño de 1600 x 500 px. Lo fiel es la tarjeta en sí (disposición de la UltraSound Classic): PCB rojo, ocho
// zócalos de DRAM a la izquierda, el GF1 (ICS11614) en su zócalo PLCC, las cabeceras CD IN, el conector ISA dorado y la chapa
// con las cuatro tomas y el puerto de joystick. La tarjeta no tenía mandos: todo mando va dibujado encima como añadido
// (recuadro discontinuo = no está en el original). Los zócalos de DRAM son la RAM (chips montados = memoria), los ajustes del
// driver son puentes y a la derecha va el mapa de voces (GusDisplay). Colores fijos: no siguen el skin (salvo el mapa).

namespace GusLook
{
    using C = juce::Colour;
    inline const C silk { 0xfff4eee6 }, add { 0xffffd27a }, phos { 0xff7dffb0 }, phosDim { 0xff3fbf80 }, phosOn { 0xffb8ffd6 },
                   phosBar { 0xff123826 }, screen1 { 0xff03080c }, screen2 { 0xff061016 }, trace { 0xff8a1012 }, socket { 0xffd8cfbf },
                   pin { 0xffc9b37a }, warn { 0xffffb3a0 };
    inline juce::Font font (float px) { return ChipLook::font (px); }
    inline juce::Font mono (float px) { return ChipLook::mono (px); }
    inline juce::ColourGradient vertical (C top, C bottom, juce::Rectangle<float> r)
    {
        return juce::ColourGradient (top, 0.0f, r.getY(), bottom, 0.0f, r.getBottom(), false);
    }
    inline void ic (juce::Graphics& g, juce::Rectangle<float> r, float radius)
    {
        g.setGradientFill (vertical (C (0xff2d2b2b), C (0xff1a1919), r));
        g.fillRoundedRectangle (r, radius);
    }
    inline void screen (juce::Graphics& g, juce::Rectangle<float> r, float radius, bool armed = false)
    {
        g.setGradientFill (vertical (screen1, screen2, r));
        g.fillRoundedRectangle (r, radius);
        g.setColour (armed ? phosDim : juce::Colours::black);
        g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
    }
}

//==============================================================================
// Mando de la tarjeta ligado a un parámetro de elección (o on/off): menú contextual, ayuda y cambio con gesto para el host.
// Dibuja en unidades de diseño por s (su rectángulo se coloca centrado y escalado con s)
struct GusControl : juce::Component, juce::SettableTooltipClient
{
    GusControl (KoniSynthProcessor& p, const juce::String& id, const juce::String& extraTip = {})
        : param (p.apvts.getParameter (id))
    {
        jassert (param != nullptr);
        menu = std::make_unique<ParamMenu> (p.apvts, id, *this);
        setTooltip (paramTooltip (p.apvts, id) + extraTip);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    juce::RangedAudioParameter* param;
    std::unique_ptr<ParamMenu> menu;
    float s = 1.0f;
    float shown = -1.0f;

    int steps() const { return juce::jmax (2, param->getNumSteps()); }
    int index() const { return PvLook::index (*param); }
    void setIndex (int i) { VlLook::setGesture (*param, (float) juce::jlimit (0, steps() - 1, i) / (float) (steps() - 1)); }
    void refresh()
    {
        if (const auto v = param->getValue(); std::abs (v - shown) > 1.0e-5f)
        {
            shown = v;
            repaint();
        }
    }
    juce::Rectangle<float> d (float x, float y, float w, float h) const { return { x * s, y * s, w * s, h * s }; }
};

// DRAM: 4 bancos de 2 zócalos (256 KB por banco). Chips montados hasta el banco elegido; clic en un banco = esa memoria
struct GusBanks : GusControl
{
    explicit GusBanks (KoniSynthProcessor& p)
        : GusControl (p, "gusRam", " Click a bank: the chips fitted up to it are the card's memory. Not on the original.") {}
    bool soldered = false; // Extreme: 1 MB soldado (la RAM no tiene efecto)
    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        using namespace GusLook;
        const auto fitted = soldered ? 3 : index();
        for (int b = 0; b < 4; ++b)
        {
            const auto y = 12.0f + 58.0f * (float) b;
            g.setColour (silk);
            g.setFont (font (11.0f * s));
            g.drawText (juce::String (b + 1), d (6, y + 12, 12, 16), juce::Justification::centredLeft, false);
            for (const auto x : { 22.0f, 148.0f })
            {
                const auto sock = d (x, y, 114, 40);
                g.setColour (socket);
                g.fillRoundedRectangle (sock, 2.0f * s);
                if (b <= fitted)
                {
                    ic (g, d (x + 6, y + 4, 102, 32), 2.0f * s);
                    g.setColour (juce::Colours::black);
                    g.fillEllipse (d (x + 11, y + 17, 6, 6));
                }
                else
                {
                    // Zócalo vacío: el hueco con las dos filas de contactos
                    g.setColour (juce::Colour (0xff6f675c));
                    g.fillRoundedRectangle (d (x + 10, y + 14, 94, 12), 1.0f * s);
                    g.setColour (pin);
                    for (int k = 0; k < 13; ++k)
                    {
                        g.fillRect (d (x + 8 + 7.6f * (float) k, y + 5, 3, 5));
                        g.fillRect (d (x + 8 + 7.6f * (float) k, y + 30, 3, 5));
                    }
                }
            }
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu() || soldered)
            return;
        setIndex (juce::jlimit (0, 3, (int) ((e.position.y / s - 4.0f) / 58.0f)));
    }
};

// MODEL: tres botones de radio (Classic, MAX, Extreme) con el año y la memoria de cada uno
struct GusModelRadio : GusControl
{
    explicit GusModelRadio (KoniSynthProcessor& p) : GusControl (p, "gusModel", " Not on the original: the model is the card itself.") {}
    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        using namespace GusLook;
        static const char* names[] = { "CLASSIC", "MAX", "EXTREME" };
        static const char* notes[] = { "1992 \xc2\xb7 256 KB-1 MB", "1994 \xc2\xb7 512 KB-1 MB", "1996 \xc2\xb7 1 MB soldered" };
        for (int i = 0; i < 3; ++i)
        {
            const auto cy = 22.0f + 34.0f * (float) i;
            g.setColour (juce::Colour (0xff1d1f22));
            g.fillEllipse (d (14, cy - 8, 16, 16));
            g.setColour (silk);
            g.drawEllipse (d (14, cy - 8, 16, 16), 1.5f * s);
            if (i == index())
            {
                g.setColour (phos);
                g.fillEllipse (d (17.5f, cy - 4.5f, 9, 9));
            }
            g.setFont (font (13.0f * s));
            g.drawText (names[i], d (38, cy - 9, 120, 18), juce::Justification::centredLeft, false);
            g.setFont (font (11.0f * s));
            g.drawText (juce::String::fromUTF8 (notes[i]), d (110, cy - 9, 148, 18), juce::Justification::centredRight, false);
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! e.mods.isPopupMenu())
            setIndex (juce::jlimit (0, 2, (int) ((e.position.y / s - 5.0f) / 34.0f)));
    }
};

// VOICES: lectura (voces y frecuencia del chip) y deslizador 14-32; rueda armada = de una en una
struct GusVoices : GusControl
{
    explicit GusVoices (KoniSynthProcessor& p) : GusControl (p, "gusVoices", " Not on the original: the driver sets this GF1 register.")
    {
        WheelGate::enable (*this);
    }
    static constexpr int lo = 14, hi = 32;
    int voices() const { return lo + juce::roundToInt (param->getValue() * (float) (hi - lo)); }
    float xOf (int v) const { return 8.0f + 220.0f * (float) (v - lo) / (float) (hi - lo); }
    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        using namespace GusLook;
        const auto v = voices();
        screen (g, d (0, 0, 236, 34), 3.0f * s);
        g.setColour (phos);
        g.setFont (mono (15.0f * s));
        // 617,4 kHz / voces (GF1: 1,6197 µs por voz; Layout.h)
        g.drawText (juce::String (v) + juce::String::fromUTF8 (" voices \xc2\xb7 ") + juce::String (1.0e6 / (1.619695497 * v) / 1000.0, 1) + " kHz",
                    d (10, 0, 220, 34), juce::Justification::centredLeft, false);
        g.setColour (juce::Colour (0xff3a0a0b));
        g.fillRoundedRectangle (d (8, 52, 220, 8), 4.0f * s);
        g.setColour (phos.withAlpha (0.55f));
        g.fillRoundedRectangle (d (8, 52, xOf (v) - 8.0f, 8), 4.0f * s);
        if (WheelGate::armed (*this))
        {
            g.setColour (add.withAlpha (0.6f));
            g.drawRoundedRectangle (d (6, 50, 224, 12), 5.0f * s, 1.0f);
        }
        const auto th = d (xOf (v) - 7.0f, 44, 14, 24);
        g.setColour (juce::Colour (0xff2d2b2b));
        g.fillRoundedRectangle (th, 2.0f * s);
        g.setColour (juce::Colour (0xffd9d6d0));
        g.drawRoundedRectangle (th, 2.0f * s, 1.0f);
        g.setColour (silk);
        g.setFont (font (11.0f * s));
        for (const auto t : { 14, 20, 24, 32 })
            g.drawText (juce::String (t), d (xOf (t) - 15.0f, 74, 30, 14), juce::Justification::centred, false);
    }
    void setFromX (float x)
    {
        const auto v = juce::jlimit (lo, hi, lo + juce::roundToInt ((x / s - 8.0f) / 220.0f * (float) (hi - lo)));
        param->setValueNotifyingHost ((float) (v - lo) / (float) (hi - lo));
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
            return;
        param->beginChangeGesture();
        gesture = true;
        setFromX (e.position.x);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (gesture) setFromX (e.position.x); }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (gesture)
            param->endChangeGesture();
        gesture = false;
    }
    void mouseDoubleClick (const juce::MouseEvent&) override { menu->askValue (*param, *this); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (! WheelGate::armed (*this) || w.deltaY == 0.0f)
        {
            juce::Component::mouseWheelMove (e, w); // sin armar: la rueda desplaza el rack
            return;
        }
        const auto v = juce::jlimit (lo, hi, voices() + (w.deltaY > 0.0f ? 1 : -1));
        VlLook::setGesture (*param, (float) (v - lo) / (float) (hi - lo));
    }
    bool gesture = false;
};

// Puente del driver: cabecera de 3 pines con el puente arriba (opción 0, la de fábrica) o abajo (opción 1); clic lo mueve
struct GusJumper : GusControl
{
    GusJumper (KoniSynthProcessor& p, const juce::String& id, const juce::String& up, const juce::String& down)
        : GusControl (p, id, " Not on the original: shunt up = default."), upText (up), downText (down) {}
    juce::String upText, downText;
    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        using namespace GusLook;
        g.setColour (juce::Colour (0xff1d1f22));
        g.fillRoundedRectangle (d (6, 4, 14, 70), 2.0f * s);
        g.setColour (pin);
        for (const auto y : { 16.0f, 39.0f, 62.0f })
            g.fillEllipse (d (10, y - 3, 6, 6));
        const auto down = index() > 0;
        const auto shunt = d (3, down ? 29.0f : 6.0f, 20, 44);
        g.setGradientFill (vertical (juce::Colour (0xff2a2a2a), juce::Colour (0xff141414), shunt));
        g.fillRoundedRectangle (shunt, 3.0f * s);
        g.setColour (juce::Colour (0xff555555));
        g.drawRoundedRectangle (shunt, 3.0f * s, 1.0f);
        g.setFont (font (11.0f * s));
        g.setColour (down ? silk.withAlpha (0.55f) : silk);
        g.drawText (upText, d (26, 8, 60, 16), juce::Justification::centredLeft, false);
        g.setColour (down ? silk : silk.withAlpha (0.55f));
        g.drawText (downText, d (26, 54, 60, 16), juce::Justification::centredLeft, false);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! e.mods.isPopupMenu())
            setIndex (index() > 0 ? 0 : 1);
    }
};

// PROGRAM: lista de fósforo de los 128 programas General MIDI, 6 filas y barra de desplazamiento (como la del MT-32): clic en
// una fila la elige; la barra y la rueda armada recorren la lista sin cambiar el sonido
struct GusProgramList : GusControl
{
    explicit GusProgramList (KoniSynthProcessor& p)
        : GusControl (p, "gusProgram", " Click a row to choose it; drag the bar, click its track or use the wheel to browse the 128 without "
                                       "changing the sound. Not on the original.")
    {
        WheelGate::enable (*this);
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param))
            names = choice->choices;
    }
    static constexpr int rows = 6, count = 128;
    juce::StringArray names;
    int top = 0, followed = -1, hoverRow = -1;
    bool dragging = false, overThumb = false;
    float grabOffset = 0.0f;

    int current() const { return index(); }
    void follow()
    {
        if (current() != followed)
        {
            followed = current();
            top = juce::jlimit (0, count - rows, followed - 2);
        }
    }
    void scrollTo (int t)
    {
        t = juce::jlimit (0, count - rows, t);
        if (t != top)
        {
            top = t;
            repaint();
        }
    }
    juce::Rectangle<float> track() const
    {
        const auto r = getLocalBounds().toFloat();
        return { r.getRight() - 20.0f * s, r.getY() + 5.0f * s, 16.0f * s, r.getHeight() - 10.0f * s };
    }
    float thumbH() const { return juce::jmax (22.0f * s, track().getHeight() * (float) rows / (float) count); }
    juce::Rectangle<float> thumb() const
    {
        const auto tr = track();
        return { tr.getX(), tr.getY() + (tr.getHeight() - thumbH()) * (float) top / (float) (count - rows), tr.getWidth(), thumbH() };
    }
    float rowH() const { return ((float) getHeight() - 8.0f * s) / (float) rows; }
    int rowAt (float y) const { return top + juce::jlimit (0, rows - 1, (int) ((y - 4.0f * s) / rowH())); }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        using namespace GusLook;
        follow();
        const auto r = getLocalBounds().toFloat();
        screen (g, r, 3.0f * s, WheelGate::armed (*this));
        const auto cur = current();
        for (int k = 0; k < rows; ++k)
        {
            const auto p = top + k;
            const auto row = juce::Rectangle<float> (r.getX() + 4.0f * s, r.getY() + 4.0f * s + rowH() * (float) k, r.getWidth() - 30.0f * s, rowH());
            if (p == cur || p == hoverRow)
            {
                g.setColour (p == cur ? phosBar : phosBar.withAlpha (0.45f));
                g.fillRect (row);
            }
            g.setColour (p == cur ? phosOn : phosDim);
            g.setFont (mono (17.0f * s));
            g.drawText (names[p], row.withTrimmedLeft (8.0f * s), juce::Justification::centredLeft, true);
        }
        const auto tr = track();
        g.setColour (juce::Colour (0xff0a120d));
        g.fillRoundedRectangle (tr, 4.0f * s);
        g.setColour (phosDim.withAlpha (0.5f));
        g.drawRoundedRectangle (tr, 4.0f * s, 1.0f);
        // Marca del programa elegido en el carril (se ve dónde está aunque quede fuera de la vista)
        const auto markY = tr.getY() + (tr.getHeight() - thumbH()) * (float) juce::jlimit (0, count - rows, cur - 2) / (float) (count - rows) + 0.5f * thumbH();
        g.setColour (phosOn);
        g.fillRect (tr.getX() + 2.0f * s, markY - 1.0f * s, tr.getWidth() - 4.0f * s, 2.0f * s);
        const auto th = thumb().reduced (2.0f * s, 1.0f * s);
        g.setColour (dragging || overThumb ? phosOn : phosDim);
        g.fillRoundedRectangle (th, 3.0f * s);
        g.setColour (juce::Colour (0xff0a120d));
        for (int k = -1; k <= 1; ++k) // estrías del cursor
            g.fillRect (th.getX() + 3.0f * s, th.getCentreY() + (float) k * 4.0f * s - 0.5f * s, th.getWidth() - 6.0f * s, 1.0f * s);
    }
    bool onBar (juce::Point<float> p) const { return p.x >= track().getX() - 4.0f * s; }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
            return;
        follow();
        if (onBar (e.position))
        {
            // Barra: arrastrar el cursor o, fuera de él, pasar una página hacia el clic
            const auto th = thumb();
            if (th.contains (e.position.withX (th.getCentreX())))
            {
                dragging = true;
                grabOffset = e.position.y - th.getY();
            }
            else
                scrollTo (top + (e.position.y < th.getY() ? -rows : rows));
            repaint();
            return;
        }
        setIndex (rowAt (e.position.y));
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragging)
            return;
        const auto tr = track();
        scrollTo (juce::roundToInt ((e.position.y - grabOffset - tr.getY()) / juce::jmax (1.0f, tr.getHeight() - thumbH()) * (float) (count - rows)));
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        dragging = false;
        repaint();
    }
    void mouseMove (const juce::MouseEvent& e) override
    {
        const auto bar = onBar (e.position);
        const auto over = bar && thumb().contains (e.position.withX (thumb().getCentreX()));
        const auto row = bar ? -1 : rowAt (e.position.y);
        setMouseCursor (bar ? juce::MouseCursor::NormalCursor : juce::MouseCursor::PointingHandCursor);
        if (over != overThumb || row != hoverRow)
        {
            overThumb = over;
            hoverRow = row;
            repaint();
        }
    }
    void mouseExit (const juce::MouseEvent&) override
    {
        overThumb = false;
        hoverRow = -1;
        repaint();
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (! WheelGate::armed (*this) || w.deltaY == 0.0f)
        {
            juce::Component::mouseWheelMove (e, w);
            return;
        }
        follow(); // rueda armada: 3 filas por muesca; el programa no cambia hasta hacer clic
        scrollTo (top + (w.deltaY > 0.0f ? -3 : 3));
    }
};

// PATCHES...: botón sin parámetro (menú de la carpeta de patches)
struct GusButton : juce::Button
{
    GusButton() : juce::Button ({}) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    juce::String text;
    float s = 1.0f;
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        if (down) r.translate (0.0f, 1.0f);
        g.setColour (over ? juce::Colour (0xff3a3737) : juce::Colour (0xff2d2b2b));
        g.fillRoundedRectangle (r, 3.0f * s);
        g.setColour (juce::Colour (0xffd9d6d0));
        g.drawRoundedRectangle (r, 3.0f * s, 1.0f);
        g.setColour (GusLook::silk);
        g.setFont (GusLook::font (12.0f * s));
        g.drawText (text, r, juce::Justification::centred, false);
    }
};

//==============================================================================
class GusPanel : public juce::Component, public RackSurface, private juce::Timer
{
public:
    static constexpr float designW = 1600.0f, designH = 500.0f;

    std::function<void()> onPatches; // lo pone el editor: el menú Patches... (carpeta, abrirla, volver a leer)

    explicit GusPanel (KoniSynthProcessor& p) : koni (p), voiceMap (p)
    {
        place (banks, { 12, 38, 270, 240 }, false);
        place (model, { 12, 340, 270, 110 }, false);
        place (voices, { 310, 340, 236, 92 }, false);
        place (program, { 582, 76, 306, 196 }, true);
        patches.text = juce::String::fromUTF8 ("PATCHES\xe2\x80\xa6");
        patches.setTooltip ("The Gravis patch set is not included: put your .PAT files (with Gravis' ULTRAMID.INI, a timidity.cfg or "
                            "DEFAULT.CFG) in a folder and choose it here. Not on the original.");
        patches.onClick = [this] { if (onPatches) onPatches(); };
        place (patches, { 808, 44, 82, 26 }, true);
        for (size_t i = 0; i < jumpers.size(); ++i)
            place (*jumpers[i], { jumperX[i] - 2.0f, 366, 74, 78 }, false);
        place (voiceMap, { 922, 40, 586, 408 }, true);
        startTimerHz (30);
        timerCallback();
    }

    void paint (juce::Graphics& g) override;

    void resized() override
    {
        sx = (float) getWidth() / designW;
        sy = (float) getHeight() / designH;
        s = juce::jmin (sx, sy);
        for (auto& pl : placed)
        {
            if (pl.stretch)
                pl.comp->setBounds (box (pl.r).toNearestInt());
            else
            {
                const auto c = juce::Point<float> (pl.r.getCentreX() * sx, pl.r.getCentreY() * sy);
                pl.comp->setBounds (juce::Rectangle<float> (pl.r.getWidth() * s, pl.r.getHeight() * s).withCentre (c).toNearestInt());
            }
        }
        for (auto* c : controls())
            c->s = s;
        patches.s = s;
    }

    // Fondo sin función (arrastrar desplaza el rack): todo lo que no es un mando
    bool inertAt (juce::Point<int>) const override { return true; }

private:
    struct Placed { juce::Component* comp; juce::Rectangle<float> r; bool stretch; };
    void place (juce::Component& c, juce::Rectangle<float> r, bool stretch)
    {
        addAndMakeVisible (c);
        placed.push_back ({ &c, r, stretch });
    }
    juce::Rectangle<float> box (juce::Rectangle<float> r) const { return { r.getX() * sx, r.getY() * sy, r.getWidth() * sx, r.getHeight() * sy }; }
    std::vector<GusControl*> controls() { return { &banks, &model, &voices, &program, &keys, &multi, &bits, &library }; }

    // Texto de serigrafía: y es la línea base (como en la maqueta); x es el borde izquierdo o, con right, el derecho
    void text (juce::Graphics& g, const juce::String& t, float x, float y, float px, juce::Colour c = GusLook::silk, bool right = false,
               bool bold = true) const
    {
        juce::ignoreUnused (bold);
        g.setColour (c);
        g.setFont (GusLook::font (px * s));
        const auto w = 600.0f;
        g.drawText (t, box ({ right ? x - w : x, y - px, w, px * 1.3f }), right ? juce::Justification::centredRight : juce::Justification::centredLeft, false);
    }
    void dashed (juce::Graphics& g, juce::Rectangle<float> r) const
    {
        juce::Path p, d;
        p.addRoundedRectangle (box (r), 4.0f * s);
        const float dash[] = { 6.0f * s, 4.0f * s };
        juce::PathStrokeType (1.4f * s).createDashedStroke (d, p, dash, 2);
        g.setColour (GusLook::add);
        g.fillPath (d);
    }

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        for (auto* c : controls())
            c->refresh();
        // Atenuados (35 %), como updateInert: con Multitimbral los canales eligen su programa (KEYS y PROGRAM sin efecto); en
        // Rhythm, la lista; la Extreme lleva 1 MB soldado (RAM sin efecto)
        const auto multiOn = multi.index() > 0, rhythm = keys.index() > 0, extreme = model.index() == 2;
        const auto noBank = ! koni.hasGusBank();
        const auto state = (int) multiOn | ((int) rhythm << 1) | ((int) extreme << 2) | ((int) noBank << 3);
        if (state != shownState)
        {
            shownState = state;
            keys.setAlpha (multiOn ? 0.35f : 1.0f);
            program.setAlpha (multiOn || rhythm ? 0.35f : 1.0f);
            banks.setAlpha (extreme ? 0.35f : 1.0f);
            if (banks.soldered != extreme)
            {
                banks.soldered = extreme;
                banks.repaint();
            }
            repaint(); // línea de estado de los patches
        }
    }

    KoniSynthProcessor& koni;
    GusBanks banks { koni };
    GusModelRadio model { koni };
    GusVoices voices { koni };
    GusProgramList program { koni };
    GusJumper keys { koni, "gusMode", "PROG", "RHY" }, multi { koni, "gusMulti", "OFF", "ON" }, bits { koni, "gusPatchBits", "8", "16" },
              library { koni, "gusLibrary", "INI", "ALL" };
    std::array<GusJumper*, 4> jumpers { &keys, &multi, &bits, &library };
    static constexpr std::array<float, 4> jumperX { 582.0f, 662.0f, 742.0f, 806.0f };
    GusButton patches;
    MissingFrame patchesMissing { patches, [this] { return ! koni.hasGusBank(); } };
    GusDisplay voiceMap;
    std::vector<Placed> placed;
    int shownState = -1;
    float sx = 1.0f, sy = 1.0f, s = 1.0f;
};

inline void GusPanel::paint (juce::Graphics& g)
{
    using namespace GusLook;
    using C = juce::Colour;
    const auto u8 = [] (const char* t) { return juce::String::fromUTF8 (t); };
    g.fillAll (C (0xff141212));

    // PCB rojo (UltraSound Classic), lengüeta del conector ISA con sus dedos dorados (y la muesca) y pistas
    const auto pcb = box ({ 0, 0, 1530, 470 });
    g.setGradientFill (juce::ColourGradient (C (0xffb81d1f), pcb.getX(), pcb.getY(), C (0xff981416), pcb.getRight(), pcb.getBottom(), false));
    g.fillRoundedRectangle (pcb, 6.0f * s);
    g.fillRect (box ({ 300, 466, 1070, 34 }));
    for (const auto& seg : { std::pair<float, float> { 308.0f, 452.0f }, { 776.0f, 586.0f } })
    {
        g.setColour (C (0xff7d1010));
        g.fillRect (box ({ seg.first, 470, seg.second, 28 }));
        for (float x = seg.first; x + 10.0f <= seg.first + seg.second; x += 12.0f)
        {
            const auto f = box ({ x + 2.0f, 470, 8, 28 });
            g.setGradientFill (vertical (C (0xfff1cf6a), C (0xffb8892c), f));
            g.fillRoundedRectangle (f, 1.0f);
        }
    }
    {
        juce::Path t;
        const auto P = [this] (float x, float y) { return juce::Point<float> (x * sx, y * sy); };
        for (const auto& seg : std::initializer_list<std::array<float, 4>> { { 290, 160, 300, 160 }, { 560, 160, 572, 160 }, { 900, 120, 912, 120 },
                                                                            { 286, 420, 300, 420 }, { 560, 430, 572, 430 }, { 900, 440, 912, 440 },
                                                                            { 740, 466, 740, 440 }, { 1020, 466, 1020, 460 }, { 440, 466, 440, 456 },
                                                                            { 500, 466, 500, 456 }, { 620, 466, 620, 458 }, { 860, 466, 860, 458 },
                                                                            { 1180, 466, 1180, 460 }, { 1300, 466, 1300, 460 } })
        {
            t.startNewSubPath (P (seg[0], seg[1]));
            t.lineTo (P (seg[2], seg[3]));
        }
        t.startNewSubPath (P (560, 240));
        t.cubicTo (P (566, 240), P (566, 300), P (572, 300));
        g.setColour (trace);
        g.strokePath (t, juce::PathStrokeType (2.0f * s));
    }

    // Chapa metálica con las tomas del SDK (line in, mic in, line out, amp out) y el puerto de joystick
    {
        const auto br = box ({ 1530, 0, 70, 500 });
        juce::ColourGradient metal (C (0xff8f9398), br.getX(), 0.0f, C (0xff9da1a6), br.getRight(), 0.0f, false);
        metal.addColour (0.45, C (0xffd3d6da));
        g.setGradientFill (metal);
        g.fillRect (br);
        g.setColour (C (0xff6b6f74));
        g.drawVerticalLine (juce::roundToInt (br.getX()), br.getY(), br.getBottom());
        const auto jack = [&] (float cy, const char* name)
        {
            const auto c = juce::Point<float> (1565.0f * sx, cy * sy);
            g.setColour (C (0xff1d1f22));
            g.fillEllipse (juce::Rectangle<float> (26.0f * s, 26.0f * s).withCentre (c));
            g.setColour (C (0xff55595e));
            g.drawEllipse (juce::Rectangle<float> (26.0f * s, 26.0f * s).withCentre (c), 3.0f * s);
            g.setColour (juce::Colours::black);
            g.fillEllipse (juce::Rectangle<float> (10.0f * s, 10.0f * s).withCentre (c));
            g.setColour (C (0xff26292d));
            g.setFont (font (11.0f * s));
            g.drawText (name, box ({ 1530, cy + 18, 70, 14 }), juce::Justification::centred, false);
        };
        jack (34, "LINE IN");
        jack (92, "MIC IN");
        jack (318, "LINE OUT");
        jack (376, "AMP OUT");
        g.setColour (C (0xff4a4e53));
        g.fillRoundedRectangle (box ({ 1550, 140, 30, 128 }), 10.0f * s);
        g.setColour (C (0xff16181a));
        g.fillRoundedRectangle (box ({ 1556, 150, 18, 108 }), 6.0f * s);
        g.setColour (pin);
        for (int k = 0; k < 8; ++k)
            g.fillEllipse (juce::Rectangle<float> (4.0f * s, 4.0f * s).withCentre ({ 1561.0f * sx, (160.0f + 13.0f * (float) k) * sy }));
        for (int k = 0; k < 7; ++k)
            g.fillEllipse (juce::Rectangle<float> (4.0f * s, 4.0f * s).withCentre ({ 1569.0f * sx, (166.0f + 13.0f * (float) k) * sy }));
        g.setColour (C (0xff26292d));
        g.drawText ("JOYSTICK", box ({ 1530, 274, 70, 14 }), juce::Justification::centred, false);
        g.setColour (C (0xff6b6f74));
        g.fillEllipse (juce::Rectangle<float> (12.0f * s, 12.0f * s).withCentre ({ 1565.0f * sx, 452.0f * sy }));
    }

    // Columna 1: DRAM (RAM) y modelo
    text (g, "DRAM", 20, 30, 13);
    text (g, "256 KB PER BANK", 270, 30, 11, GusLook::silk, true);
    dashed (g, { 12, 38, 270, 270 });
    text (g, u8 ("RAM \xc2\xb7 NOT ON THE ORIGINAL"), 22, 284, 11, GusLook::add);
    text (g, "Click a bank: 256 / 512 / 768 KB / 1 MB", 22, 300, 11);
    dashed (g, { 12, 318, 270, 140 });
    text (g, u8 ("MODEL \xc2\xb7 NOT ON THE ORIGINAL"), 22, 336, 11, GusLook::add);

    // Columna 2: el GF1 en su zócalo PLCC y las voces activas
    {
        g.setColour (GusLook::silk);
        g.setFont (font (22.0f * s));
        // ULTRASOUND con espaciado ancho (4 px de diseño entre letras, como la serigrafía)
        auto x = 300.0f;
        for (auto ch : juce::String ("ULTRASOUND"))
        {
            const juce::String c = juce::String::charToString (ch);
            g.drawText (c, box ({ x, 10, 30, 28 }), juce::Justification::centredLeft, false);
            x += juce::GlyphArrangement::getStringWidth (font (22.0f), c) + 4.0f;
        }
    }
    g.setColour (C (0xff3b3836));
    g.fillRoundedRectangle (box ({ 306, 48, 244, 232 }), 6.0f * s);
    g.setColour (C (0xff1d1b1a));
    g.drawRoundedRectangle (box ({ 306, 48, 244, 232 }), 6.0f * s, 2.0f * s);
    g.setColour (C (0xffb9b2a6));
    for (float x = 318.0f; x < 538.0f; x += 8.0f)
    {
        g.fillRect (box ({ x + 2, 58, 4, 6 }));
        g.fillRect (box ({ x + 2, 264, 4, 6 }));
    }
    for (float y = 70.0f; y < 258.0f; y += 8.0f)
    {
        g.fillRect (box ({ 312, y + 2, 6, 4 }));
        g.fillRect (box ({ 538, y + 2, 6, 4 }));
    }
    ic (g, box ({ 322, 68, 212, 192 }), 3.0f * s);
    g.setColour (C (0xff0d0c0c));
    g.fillEllipse (box ({ 332, 78, 8, 8 }));
    g.setColour (C (0xffd9d6d0));
    g.setFont (font (40.0f * s));
    g.drawText ("GF1", box ({ 322, 110, 212, 48 }), juce::Justification::centred, false);
    g.setFont (font (17.0f * s));
    g.drawText ("ICS11614", box ({ 322, 166, 212, 20 }), juce::Justification::centred, false);
    g.setFont (font (13.0f * s));
    g.drawText (u8 ("32 VOICES \xc2\xb7 16-BIT LINEAR"), box ({ 322, 193, 212, 16 }), juce::Justification::centred, false);
    g.drawText ("INTERPOLATION", box ({ 322, 213, 212, 16 }), juce::Justification::centred, false);
    dashed (g, { 300, 294, 256, 164 });
    text (g, u8 ("VOICES \xc2\xb7 NOT ON THE ORIGINAL"), 310, 312, 11, GusLook::add);
    text (g, "GF1 register set by the driver", 310, 330, 11);
    text (g, u8 ("44.1 kHz (14) \xe2\x80\xa6 19.3 kHz (32)"), 310, 450, 11);

    // Columna 3: CD IN (fiel), programa y puentes del driver
    for (const auto& cd : { std::pair<float, const char*> { 578.0f, "CD IN 2" }, { 742.0f, "CD IN 1" } })
    {
        text (g, cd.second, cd.first, 22, 11);
        const auto x = cd.first + 62.0f;
        g.setColour (C (0xfff2efe6));
        g.fillRoundedRectangle (box ({ x, 11, 52, 16 }), 2.0f * s);
        g.setColour (pin);
        for (int k = 0; k < 4; ++k)
            g.fillRect (box ({ x + 6.0f + 12.0f * (float) k, 16, 5, 6 }));
    }
    dashed (g, { 572, 38, 326, 270 });
    text (g, u8 ("PROGRAM \xc2\xb7 NOT ON THE ORIGINAL"), 582, 56, 11, GusLook::add);
    if (! koni.hasGusBank())
        text (g, u8 ("no patches: see Patches\xe2\x80\xa6"), 582, 296, 11, warn);
    dashed (g, { 572, 318, 326, 140 });
    text (g, u8 ("DRIVER JUMPERS \xc2\xb7 NOT ON THE ORIGINAL"), 582, 336, 11, GusLook::add);
    const char* jumperNames[] = { "KEYS", "MULTI", "BITS", "LIBRARY" };
    for (size_t i = 0; i < 4; ++i)
    {
        juce::Graphics::ScopedSaveState state (g);
        if (jumpers[i]->getAlpha() < 1.0f)
            g.beginTransparencyLayer (jumpers[i]->getAlpha());
        text (g, jumperNames[i], jumperX[i], 360, 12);
        if (jumpers[i]->getAlpha() < 1.0f)
            g.endTransparencyLayer();
    }
    text (g, u8 ("Shunt up = default \xc2\xb7 click to move"), 582, 452, 11);

    // Columna 4: mapa de voces (GusDisplay)
    dashed (g, { 912, 14, 606, 444 });
    text (g, u8 ("VOICE MAP \xc2\xb7 NOT ON THE ORIGINAL (THE CARD HAD NO DISPLAY)"), 922, 32, 11, GusLook::add);
}
