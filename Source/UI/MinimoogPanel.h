// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, tras UI/N64Panel.h y antes de UI/Editor.h, dentro de la misma unidad de compilación;
// usa las declaraciones previas (JUCE, Params, Widgets: ParamMenu, paramTooltip, RackSurface; WheelGate; Vl1Panel: VlLook;
// Skin: MonitorLed). No es una cabecera independiente.
#pragma once

//==============================================================================
// Panel del motor Minimoog Model D con la disposición del aparato (maqueta aprobada: User/Minimoog/Panel/mockup-rack.html).
// Coordenadas leídas de la foto ortogonal del panel (2576 x 659 px, User/Minimoog/Panel/commons/Minimoog_panel.jpg): cada
// mando va donde está en el original. Diseño de 1600 x 505 px (panel arriba; debajo, el controlador de la mano izquierda y el
// listón de madera con la insignia), escalado al módulo.
// La cara cambia con el modelo (mmModel):
//   Model D (1970): panel negro, balancines crema y de control rojo-anaranjados, todas las cifras grabadas, ruedas
//     translúcidas, "VOL.", nogal (unidad R. A. Moog de la Bob Moog Foundation y n.º 1077; escalas del n.º 1001).
//   Model D (1978): balancines azules y rojos, solo las cifras pares, ruedas blancas estriadas, caoba oscura.
//   Model C (prototipo de 1970, foto de EMEAPP): balancines azules, contornos RISE / FALL TIME, sin A-440 (un jack).
// Marcas solo en texto, sin logotipos. Recuadros discontinuos: lo que no está en el aparato (DRIFT, OUTPUT FEEDBACK y el
// A-440 del Model C). PHONES VOLUME (no hay salida de auriculares propia) mueve el mismo VOLUME de salida.

namespace MmLook
{
    using C = juce::Colour;

    struct Variant
    {
        C panel, wood, woodDark, mixSw, mixSwDark, ctlSw, ctlSwDark;
        bool full, clearWheels, riseFall, noA440, badgeSerif;
        const char* vol;
        const char* ext1;      // primera línea del rótulo de EXT (vacía: una sola línea)
        const char* ext2;
        const char* noise;
        const char* modMix;
        const char* badge;
    };

    inline const Variant& variant (int model)
    {
        static const Variant c { C (0xff17181a), C (0xff7a4a2a), C (0xff52301a), C (0xff3f86c0), C (0xff2b5f8a), C (0xff3f86c0), C (0xff2b5f8a),
                                 false, false, true, true, false, "VOL.", "", "EXT. INPUT VOL.", "NOISE VOL.", "MODULATION MIX", "R. A. MOOG" };
        static const Variant d70 { C (0xff17181a), C (0xff8a5230), C (0xff5e3418), C (0xffe9e0c4), C (0xffb5ab8c), C (0xffee4a26), C (0xffa8301a),
                                   true, true, false, false, false, "VOL.", "", "EXT. INPUT VOL.", "NOISE VOL.", "MODULATION MIX.", "R. A. MOOG" };
        static const Variant d78 { C (0xff1a1a1a), C (0xff4a281a), C (0xff311710), C (0xff3f86c0), C (0xff2b5f8a), C (0xffd63a2c), C (0xff9c2419),
                                   false, false, false, false, true, "VOLUME", "EXTERNAL", "INPUT VOLUME", "NOISE VOLUME", "MODULATION MIX", "MOOG" };
        return model == 0 ? c : model == 2 ? d78 : d70;
    }

    inline const C silk { 0xffecebe6 }, rule { 0xffd8d6cf }, addition { 0xffc9a35b };
}

// Mando del panel: perilla de faldón negro y capuchón metálico, perilla de flecha (RANGE, WAVEFORM) o balancín. Solo el
// cuerpo: la escala y los rótulos son serigrafía del panel (MinimoogPanel::paint)
struct MmControl : juce::Component, public juce::SettableTooltipClient
{
    enum class Kind { knob, pointer, rocker, rockerV };

    MmControl (KoniSynthProcessor& p, const juce::String& id, Kind k) : kind (k), param (p.apvts.getParameter (id))
    {
        jassert (param != nullptr);
        menu = std::make_unique<ParamMenu> (p.apvts, id, *this);
        WheelGate::enable (*this);
        setTooltip (paramTooltip (p.apvts, id));
    }

    const MmLook::Variant* look = &MmLook::variant (1);
    bool control = false;       // balancín de control (rojo) o del mezclador / salida (crema o azul)
    bool topIsOff = false;      // balancín vertical encendido abajo (WHITE / PINK: arriba es WHITE, el valor 0)
    float s = 1.0f;

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // aparato: sus colores, también en el skin claro
        const auto r = getLocalBounds().toFloat();
        const auto armed = WheelGate::armed (*this);
        const auto v = param->getValue();
        if (kind == Kind::rocker || kind == Kind::rockerV)
        {
            const auto b = r.reduced (2.0f * s);
            if (armed)
            {
                g.setColour (MmLook::addition.withAlpha (0.5f));
                g.fillRoundedRectangle (r, 3.0f * s);
            }
            const auto col = control ? look->ctlSw : look->mixSw, dark = control ? look->ctlSwDark : look->mixSwDark;
            g.setColour (dark);
            g.fillRoundedRectangle (b, 2.0f * s);
            const auto on = topIsOff ? v < 0.5f : v > 0.5f;
            // La mitad pulsada, más clara: a la izquierda (horizontal) o arriba (vertical) con el interruptor encendido
            auto lit = kind == Kind::rocker ? (on ? b.withWidth (b.getWidth() * 0.5f + 4.0f * s) : b.withTrimmedLeft (b.getWidth() * 0.5f))
                                            : (on ? b.withHeight (b.getHeight() * 0.5f) : b.withTrimmedTop (b.getHeight() * 0.5f));
            g.setGradientFill (juce::ColourGradient (col.brighter (0.15f), lit.getX(), lit.getY(), col.darker (0.1f), lit.getX(), lit.getBottom(), false));
            g.fillRoundedRectangle (lit, 2.0f * s);
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.drawRoundedRectangle (b, 2.0f * s, 1.0f);
            return;
        }
        const auto c = r.getCentre();
        const auto R = juce::jmin (r.getWidth(), r.getHeight()) / (kind == Kind::pointer ? 2.4f : 2.2f);
        const auto a = juce::degreesToRadians (-150.0f + 300.0f * v);
        const juce::Point<float> u (std::sin (a), -std::cos (a));
        if (armed)
        {
            g.setColour (MmLook::addition.withAlpha (0.5f));
            g.fillEllipse (juce::Rectangle<float> (2.0f * R + 8.0f * s, 2.0f * R + 8.0f * s).withCentre (c));
        }
        const auto skirt = juce::Rectangle<float> (2.0f * R, 2.0f * R).withCentre (c);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2a2a), c.x, c.y - 0.2f * R, juce::Colour (0xff050505), c.x, c.y + R, true));
        g.fillEllipse (skirt);
        g.setColour (juce::Colours::black);
        g.drawEllipse (skirt, 1.0f);
        const auto capFill = [&] (float rad)
        {
            const auto cap = juce::Rectangle<float> (2.0f * rad, 2.0f * rad).withCentre (c);
            juce::ColourGradient grad (juce::Colour (0xfff4f4f2), cap.getX() + 0.4f * cap.getWidth(), cap.getY() + 0.35f * cap.getHeight(),
                                       juce::Colour (0xff7a7a76), cap.getRight(), cap.getBottom(), true);
            grad.addColour (0.6, juce::Colour (0xffb8b8b4));
            g.setGradientFill (grad);
            g.fillEllipse (cap);
        };
        if (kind == Kind::pointer)
        {
            g.setColour (juce::Colour (0xffe8e2c8));
            g.drawLine (juce::Line<float> (c, c + u * (R * 1.15f)), R * 0.22f);
            capFill (R * 0.5f);
        }
        else
        {
            capFill (R * 0.64f);
            // raya blanca del faldón
            g.setColour (MmLook::silk);
            g.drawLine (juce::Line<float> (c + u * (R * 0.70f), c + u * (R * 0.96f)), juce::jmax (1.5f, R * 0.11f));
        }
    }

    void refresh()
    {
        const auto v = param->getValue();
        const auto armed = WheelGate::armed (*this);
        if (std::abs (v - shown) > 1.0e-5f || armed != shownArmed)
        {
            shown = v;
            shownArmed = armed;
            repaint();
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
            return; // el menú contextual lo abre ParamMenu
        if (kind == Kind::rocker || kind == Kind::rockerV)
        {
            VlLook::setGesture (*param, param->getValue() > 0.5f ? 0.0f : 1.0f);
            return;
        }
        param->beginChangeGesture();
        gesture = true;
        dragStart = param->getValue();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! gesture)
            return;
        // 250 px de recorrido; con Mayúsculas, 5 veces más fino
        const auto travel = (e.mods.isShiftDown() ? 5.0f : 1.0f) * 250.0f;
        param->setValueNotifyingHost (snap (dragStart - (float) e.getDistanceFromDragStartY() / travel));
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (gesture)
            param->endChangeGesture();
        gesture = false;
    }

    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        if ((kind == Kind::knob || kind == Kind::pointer) && menu != nullptr)
            menu->askValue (*param, *this);
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (! WheelGate::armed (*this) || w.deltaY == 0.0f)
        {
            juce::Component::mouseWheelMove (e, w); // sin armar: la rueda desplaza el rack
            return;
        }
        const auto n = param->getNumSteps();
        const auto step = n > 1 && n <= 128 ? 1.0f / (float) (n - 1) : 0.01f;
        VlLook::setGesture (*param, snap (param->getValue() + (w.deltaY > 0.0f ? step : -step)));
    }

private:
    float snap (float v) const
    {
        v = juce::jlimit (0.0f, 1.0f, v);
        const auto n = param->getNumSteps();
        return n > 1 && n <= 128 ? std::round (v * (float) (n - 1)) / (float) (n - 1) : v;
    }

    Kind kind;
    juce::RangedAudioParameter* param;
    std::unique_ptr<ParamMenu> menu;
    bool gesture = false, shownArmed = false;
    float dragStart = 0.0f, shown = -1.0f;
};

class MinimoogPanel : public juce::Component, public RackSurface, private juce::Timer
{
public:
    static constexpr float designW = 1600.0f, designH = 505.0f;

    explicit MinimoogPanel (KoniSynthProcessor& p) : koni (p)
    {
        using K = MmControl::Kind;
        // Mandos del panel: centro en coordenadas de la foto y radio del faldón (px de la foto)
        const auto add = [this] (const char* id, K k, float x, float y, float r, bool ctl = false) -> MmControl&
        {
            auto& c = *controls.emplace_back (std::make_unique<MmControl> (koni, id, k));
            c.control = ctl;
            addAndMakeVisible (c);
            places.push_back ({ x, y, r, k, false });
            return c;
        };
        // CONTROLLERS
        add ("mmTune", K::knob, 163, 210, 42);
        add ("mmOscMod", K::rocker, 370, 222, 0, true);
        add ("mmGlide", K::knob, 90, 385, 42);
        add ("mmModMix", K::knob, 245, 385, 42);
        // OSCILLATOR BANK
        add ("mmOsc3Ctrl", K::rockerV, 398, 490, 0, true);
        const char* ranges[] = { "mmRange1", "mmRange2", "mmRange3" };
        const char* waves[] = { "mmWave1", "mmWave2", "mmWave3" };
        const float rows[] = { 130.0f, 295.0f, 460.0f };
        for (int o = 0; o < 3; ++o)
        {
            add (ranges[o], K::pointer, 490, rows[o], 44);
            add (waves[o], K::pointer, 830, rows[o], 44);
        }
        add ("mmFreq2", K::knob, 665, 305, 54);
        add ("mmFreq3", K::knob, 665, 468, 54);
        // MIXER: perillas y balancines (OSC 1, EXT, OSC 2, NOISE, OSC 3, como en el panel)
        add ("mmVol1", K::knob, 1005, 130, 44);
        add ("mmVol2", K::knob, 1005, 295, 44);
        add ("mmVol3", K::knob, 1005, 460, 44);
        const char* ons[] = { "mmOn1", "mmExtOn", "mmOn2", "mmNoiseOn", "mmOn3" };
        const float onY[] = { 140.0f, 225.0f, 310.0f, 395.0f, 480.0f };
        for (int i = 0; i < 5; ++i)
            add (ons[i], K::rocker, 1175, onY[i], 0);
        add ("mmExt", K::knob, 1335, 225, 42);
        add ("mmNoise", K::knob, 1335, 385, 42);
        add ("mmNoiseColor", K::rockerV, 1462, 400, 0).topIsOff = true;
        // MODIFIERS
        add ("mmFilterMod", K::rocker, 1580, 140, 0, true);
        add ("mmKbd1", K::rocker, 1580, 215, 0, true);
        add ("mmKbd2", K::rocker, 1580, 295, 0, true);
        add ("mmCutoff", K::knob, 1720, 140, 44);
        add ("mmEmphasis", K::knob, 1880, 140, 44);
        add ("mmContour", K::knob, 2055, 140, 44);
        add ("mmFAttack", K::knob, 1720, 302, 40);
        add ("mmFDecay", K::knob, 1880, 302, 40);
        add ("mmFSustain", K::knob, 2055, 300, 42);
        add ("mmLAttack", K::knob, 1720, 478, 40);
        add ("mmLDecay", K::knob, 1880, 478, 40);
        add ("mmLSustain", K::knob, 2055, 470, 42);
        // OUTPUT
        add ("mmVolume", K::knob, 2215, 140, 42);
        add ("mmMainOn", K::rocker, 2365, 140, 0);
        add ("mmA440", K::rocker, 2215, 305, 0);
        // PHONES VOLUME: no hay salida de auriculares propia; mueve el mismo VOLUME de salida (los dos mandos van juntos)
        add ("mmVolume", K::knob, 2215, 470, 42);
        // Controlador de la mano izquierda y lo añadido (coordenadas de diseño, banda inferior): designBand = true
        const auto band = [&] (const char* id, K k, float x, float y, float r)
        {
            auto& c = add (id, k, x, y, r);
            places.back().band = true;
            return &c;
        };
        band ("mmGlideOn", K::rocker, 60, 466, 0);
        band ("mmDecayOn", K::rocker, 140, 466, 0);
        band ("mmFeedback", K::rocker, 590, 460, 0);
        band ("mmDrift", K::knob, 510, 456, 15);
        // Poly y sus voces (apagado por defecto): a la derecha de lo añadido, en el hueco hasta la insignia
        band ("mmPoly", K::rocker, 680, 466, 0);
        voicesCtl = band ("mmVoices", K::knob, 760, 456, 15);

        applyModel();
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // aparato: sus colores, también en el skin claro
        const auto& v = MmLook::variant (model);
        const auto D = [this] (float x, float y) { return juce::Point<float> (x * sx, y * sy); }; // diseño -> pantalla
        const auto P = [&] (float x, float y) { return D (kOx + x * kPx, kOy + y * kPy); };          // foto -> pantalla
        const auto font = [this] (float px, bool bold = true)
        {
            return juce::Font (juce::FontOptions ("Arial", px * kPy * s, bold ? juce::Font::bold : juce::Font::plain));
        };
        // Texto centrado (o a un lado) con la línea base en y, en coordenadas de la foto (como la maqueta SVG)
        const auto T = [&] (float x, float y, float px, const juce::String& str, int anchor = 0, juce::Colour c = MmLook::silk, bool bold = true)
        {
            g.setColour (c);
            g.setFont (font (px, bold));
            const auto p = P (x, y);
            const auto w = 600.0f * s, h = px * kPy * s * 1.4f;
            const auto top = p.y - 0.78f * px * kPy * s;
            const auto box = anchor == 0 ? juce::Rectangle<float> (p.x - 0.5f * w, top, w, h)
                           : anchor < 0 ? juce::Rectangle<float> (p.x - w, top, w, h) : juce::Rectangle<float> (p.x, top, w, h);
            g.drawText (str, box, anchor == 0 ? juce::Justification::centredTop : anchor < 0 ? juce::Justification::topRight
                                                                                             : juce::Justification::topLeft, false);
        };
        const auto u8 = [] (const char* str) { return juce::String::fromUTF8 (str); };

        // ---- Madera y panel
        const auto all = getLocalBounds().toFloat();
        g.setGradientFill (juce::ColourGradient (v.wood, 0.0f, 0.0f, v.woodDark, 0.0f, all.getBottom(), false));
        g.fillRoundedRectangle (all, 8.0f * s);
        const auto panel = juce::Rectangle<float> (D (kOx, kOy), D (kOx + kPanelW, kOy + kPanelH));
        g.setColour (v.panel);
        g.fillRoundedRectangle (panel, 3.0f * s);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (panel, 3.0f * s, 1.0f);
        g.setColour (MmLook::rule);
        for (const auto x : { 370.0f, 930.0f, 1580.0f, 2135.0f, 2450.0f })
            g.drawLine (juce::Line<float> (P (x, 12), P (x, 645)), 1.0f);
        g.drawLine (juce::Line<float> (P (1580, 372), P (2135, 372)), 1.0f);

        // ---- Escalas: marcas y cifras alrededor de cada perilla (posición = valor normalizado del parámetro)
        using Labels = std::vector<std::pair<float, juce::String>>;
        const auto scale = [&] (float x, float y, float r, const Labels& labels, const std::vector<float>& ticks, float lr = 1.62f, bool waves = false, int waveSet = 0)
        {
            const auto c = P (x, y);
            const auto R = r * kPx * s;
            g.setColour (MmLook::rule);
            for (const auto t : ticks)
            {
                const auto a = juce::degreesToRadians (-150.0f + 300.0f * t);
                const juce::Point<float> u (std::sin (a), -std::cos (a));
                g.drawLine (juce::Line<float> (c + u * (R * 1.18f), c + u * (R * 1.36f)), 1.2f * s);
            }
            int i = 0;
            for (const auto& [t, txt] : labels)
            {
                const auto a = juce::degreesToRadians (-150.0f + 300.0f * t);
                const auto at = c + juce::Point<float> (std::sin (a), -std::cos (a)) * (R * lr);
                if (waves)
                    waveIcon (g, at, i++, waveSet);
                else
                {
                    g.setColour (MmLook::silk);
                    g.setFont (font (13.0f));
                    g.drawText (txt, juce::Rectangle<float> (60.0f * s, 16.0f * s).withCentre (at), juce::Justification::centred, false);
                }
            }
        };
        const auto norm = [this] (const char* id, float value) { return koni.apvts.getParameter (id)->convertTo0to1 (value); };
        const auto even = [] (int n) { std::vector<float> t; for (int i = 0; i <= n; ++i) t.push_back ((float) i / (float) n); return t; };
        // Cifras enteras de lo a hi; sin 'all' (D 1978), una de cada dos desde 'base' (FREQUENCY: -7, -5... 7; CUTOFF: -4... 4)
        const auto ints = [&] (const char* id, int lo, int hi, bool all, int base)
        {
            Labels l;
            for (int k = lo; k <= hi; ++k)
                if (all || (k - base) % 2 == 0)
                    l.push_back ({ norm (id, (float) k), juce::String (k) });
            return l;
        };
        const auto tickInts = [&] (const char* id, int lo, int hi) { std::vector<float> t; for (int k = lo; k <= hi; ++k) t.push_back (norm (id, (float) k)); return t; };
        Labels s010;
        for (int k = 0; k <= 10; ++k)
            if (v.full || k % 2 == 0) s010.push_back ({ (float) k / 10.0f, juce::String (k) });
        Labels sTime;
        {
            const char* full[] = { "10", "100", "200", "400", "600", "800", "1", "3", "5", "7", "9" };
            const char* evenOnly[] = { "10", "200", "600", "1", "5", "10" };
            if (v.full) for (int k = 0; k <= 10; ++k) sTime.push_back ({ (float) k / 10.0f, full[k] });
            else        for (int k = 0; k <= 5; ++k) sTime.push_back ({ (float) k / 5.0f, evenOnly[k] });
        }
        Labels six;
        {
            const char* rangeNames[] = { "LO", "32'", "16'", "8'", "4'", "2'" };
            for (int k = 0; k < 6; ++k) six.push_back ({ (float) k / 5.0f, rangeNames[k] });
        }
        const auto steps6 = even (5);
        const auto t10 = even (10);

        // CONTROLLERS
        T (190, 138, 17, "TUNE");
        scale (163, 210, 42, ints ("mmTune", -2, 2, true, 0), tickInts ("mmTune", -2, 2));
        T (370, 180, 15, "OSCILLATOR"); T (370, 197, 15, "MODULATION"); T (390, 266, 13, "ON");
        T (105, 320, 17, "GLIDE");
        scale (90, 385, 42, s010, t10);
        T (275, 320, 17, v.modMix);
        scale (245, 385, 42, s010, t10);
        T (245, 485, 13, "OSC. 3", -1); T (300, 485, 13, "NOISE", 1);
        T (185, 600, 40, "CONTROLLERS", 0, MmLook::silk, false);

        // OSCILLATOR BANK
        T (398, 410, 13, "OSC. 3"); T (398, 426, 13, "CONTROL");
        T (510, 52, 17, "RANGE");
        T (670, 52, 17, u8 ("OSCILLATOR \xe2\x80\x93" "1")); T (670, 72, 13, "FREQUENCY");
        T (850, 52, 17, "WAVEFORM");
        for (int o = 0; o < 3; ++o)
        {
            const float y = o == 0 ? 130.0f : o == 1 ? 295.0f : 460.0f;
            scale (490, y, 44, six, steps6);
            scale (830, y, 44, six, steps6, 1.62f, true, o == 2 ? 1 : 0);
        }
        T (670, 218, 17, u8 ("OSCILLATOR \xe2\x80\x93" "2"));
        scale (665, 305, 54, ints ("mmFreq2", -7, 7, v.full, -7), tickInts ("mmFreq2", -7, 7), 1.42f);
        T (670, 388, 17, u8 ("OSCILLATOR \xe2\x80\x93" "3"));
        scale (665, 468, 54, ints ("mmFreq3", -7, 7, v.full, -7), tickInts ("mmFreq3", -7, 7), 1.42f);
        T (645, 600, 40, "OSCILLATOR  BANK", 0, MmLook::silk, false);

        // MIXER
        T (1010, 52, 17, v.vol);
        for (const auto y : { 130.0f, 295.0f, 460.0f })
            scale (1005, y, 44, s010, t10);
        for (const auto y : { 140.0f, 225.0f, 310.0f, 395.0f, 480.0f })
            T (1215, y + 40, 13, "ON");
        g.setColour (MmLook::rule);
        for (const auto y : { 142.0f, 307.0f, 472.0f })
            g.drawLine (juce::Line<float> (P (1060, y), P (1130, y)), 1.0f);
        if (*v.ext1 != 0) T (1340, 125, 15, v.ext1);
        T (1340, 142, 15, v.ext2);
        scale (1335, 225, 42, s010, t10);
        T (1340, 322, 15, v.noise);
        scale (1335, 385, 42, s010, t10);
        T (1462, 192, 14, "OVERLOAD");
        {
            const auto c = P (1460, 228);
            const auto lit = overload;
            if (lit)
            {
                g.setColour (juce::Colour (0xffffb020).withAlpha (0.35f));
                g.fillEllipse (juce::Rectangle<float> (40.0f * kPx * s, 40.0f * kPx * s).withCentre (c));
            }
            g.setColour (juce::Colour (0xff3a2a12));
            g.fillEllipse (juce::Rectangle<float> (30.0f * kPx * s, 30.0f * kPx * s).withCentre (c));
            g.setColour (juce::Colour (0xff888888));
            g.drawEllipse (juce::Rectangle<float> (30.0f * kPx * s, 30.0f * kPx * s).withCentre (c), 1.0f);
            g.setColour (lit ? juce::Colour (0xffffc040) : juce::Colour (0xff6a4a10));
            g.fillEllipse (juce::Rectangle<float> (16.0f * kPx * s, 16.0f * kPx * s).withCentre (c));
        }
        T (1462, 342, 14, "WHITE"); T (1462, 468, 14, "PINK");
        T (1255, 600, 40, "MIXER", 0, MmLook::silk, false);

        // Interruptores del filtro
        T (1582, 100, 14, "FILTER"); T (1582, 116, 14, "MODULATION");
        T (1620, 176, 13, "ON"); T (1620, 196, 13, "ON"); T (1522, 222, 15, "1", -1);
        T (1582, 258, 14, "KEYBOARD"); T (1582, 274, 14, "CONTROL");
        T (1522, 300, 15, "2", -1); T (1620, 334, 13, "ON");

        // MODIFIERS
        const auto* attackName = v.riseFall ? "RISE TIME" : "ATTACK TIME";
        const auto* decayName = v.riseFall ? "FALL TIME" : "DECAY TIME";
        T (1885, 30, 20, "FILTER");
        T (1725, 50, 15, "CUTOFF  FREQUENCY"); T (1885, 50, 15, "EMPHASIS");
        if (v.full) T (2055, 50, 15, "AMOUNT OF CONTOUR"); else { T (2055, 30, 15, "AMOUNT"); T (2055, 50, 15, "OF CONTOUR"); }
        scale (1720, 140, 44, ints ("mmCutoff", -5, 5, v.full, -4), tickInts ("mmCutoff", -5, 5));
        scale (1880, 140, 44, s010, t10);
        scale (2055, 140, 44, s010, t10);
        T (1725, 222, 15, attackName); T (1890, 222, 15, decayName); T (2058, 222, 15, "SUSTAIN LEVEL");
        scale (1720, 302, 40, sTime, t10, 1.5f); scale (1880, 302, 40, sTime, t10, 1.5f); scale (2055, 300, 42, s010, t10);
        T (1668, 366, 10, "M-SEC."); T (1772, 366, 10, "SEC."); T (1828, 366, 10, "M-SEC."); T (1932, 366, 10, "SEC.");
        T (1890, 392, 17, "LOUDNESS CONTOUR");
        T (1725, 412, 14, attackName); T (1890, 412, 14, decayName); T (2058, 412, 14, "SUSTAIN LEVEL");
        scale (1720, 478, 40, sTime, t10, 1.5f); scale (1880, 478, 40, sTime, t10, 1.5f); scale (2055, 470, 42, s010, t10);
        T (1668, 536, 10, "M-SEC."); T (1772, 536, 10, "SEC."); T (1828, 536, 10, "M-SEC."); T (1932, 536, 10, "SEC.");
        T (1860, 600, 40, "MODIFIERS", 0, MmLook::silk, false);

        // OUTPUT
        T (2222, 48, 15, v.vol); T (2370, 48, 15, "MAIN OUTPUT");
        scale (2215, 140, 42, s010, t10);
        T (2400, 172, 13, "ON");
        T (2222, 270, 15, "A-440"); T (2255, 342, 13, "ON");
        if (v.noA440) // el Model C lleva un jack en su sitio: el tono de referencia queda como añadido
        {
            dashed (g, juce::Rectangle<float> (P (2140, 252), P (2300, 356)));
            T (2220, 372, 10, "NOT ON THE MODEL C", 0, MmLook::addition);
        }
        T (2222, 408, 15, v.vol);
        scale (2215, 470, 42, s010, t10);
        T (2365, 408, 15, "PHONES");
        {
            const auto c = P (2365, 470);
            g.setColour (juce::Colour (0xff9a9a96));
            g.fillEllipse (juce::Rectangle<float> (44.0f * kPx * s, 44.0f * kPx * s).withCentre (c));
            g.setColour (juce::Colour (0xff222222));
            g.fillEllipse (juce::Rectangle<float> (18.0f * kPx * s, 18.0f * kPx * s).withCentre (c));
        }
        T (2295, 600, 40, "OUTPUT", 0, MmLook::silk, false);
        // POWER: piloto rojo encendido (función) y el interruptor negro, decorativo
        {
            const auto c = P (2505, 352);
            g.setColour (juce::Colour (0xffc4161c).withAlpha (0.3f));
            g.fillEllipse (juce::Rectangle<float> (34.0f * kPx * s, 34.0f * kPx * s).withCentre (c));
            g.setColour (juce::Colour (0xffe8262c));
            g.fillEllipse (juce::Rectangle<float> (22.0f * kPx * s, 22.0f * kPx * s).withCentre (c));
            T (2505, 392, 13, "POWER"); T (2505, 418, 13, "ON");
            g.setColour (juce::Colour (0xff111111));
            g.fillRoundedRectangle (juce::Rectangle<float> (P (2491, 445), P (2519, 525)), 2.0f * s);
            g.setColour (juce::Colour (0xff555555));
            g.drawRoundedRectangle (juce::Rectangle<float> (P (2491, 445), P (2519, 525)), 2.0f * s, 1.0f);
        }

        // ---- Banda inferior: controlador de la mano izquierda, lo añadido y el listón con la insignia
        const auto by = kOy + kPanelH + 8.0f, bh = designH - by - 8.0f;
        const auto band = [&] (float x, float y, float w, float h) { return juce::Rectangle<float> (D (x, y), D (x + w, y + h)); };
        const auto bandText = [&] (const juce::String& str, float x, float y, float px, juce::Colour c = MmLook::silk, bool centred = true)
        {
            g.setColour (c);
            g.setFont (juce::Font (juce::FontOptions ("Arial", px * s, juce::Font::bold)));
            const auto p = D (x, y);
            g.drawText (str, juce::Rectangle<float> (centred ? p.x - 100.0f * s : p.x, p.y - px * s, 200.0f * s, px * s * 1.3f),
                        centred ? juce::Justification::centredTop : juce::Justification::topLeft, false);
        };
        g.setColour (juce::Colour (0xff151515));
        g.fillRoundedRectangle (band (14, by, 300, bh), 4.0f * s);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (band (14, by, 300, bh), 4.0f * s, 1.0f);
        bandText ("GLIDE", 60, by + 16, 9); bandText ("DECAY", 140, by + 16, 9);
        bandText ("ON", 90, by + 46, 8); bandText ("ON", 170, by + 46, 8);
        // Ruedas: muestran la rueda de tono y la de modulación de KoniSynth (las mismas que el teclado y el controlador)
        const auto wheel = [&] (float x, float pos, const char* label)
        {
            const auto r = band (x - 13, by + 6, 26, bh - 18);
            g.setColour (v.clearWheels ? juce::Colour (0x7396afc3) : juce::Colour (0xffe9e6dc));
            g.fillRoundedRectangle (r, 6.0f * s);
            g.setColour (v.clearWheels ? juce::Colour (0xffb8cbd8) : juce::Colour (0xff999999));
            g.drawRoundedRectangle (r, 6.0f * s, 1.0f);
            if (! v.clearWheels)
            {
                g.setColour (juce::Colour (0xffbdb8aa));
                for (auto k = by + 10.0f; k < by + bh - 14.0f; k += 4.0f)
                    g.drawLine (juce::Line<float> (D (x - 13, k), D (x + 13, k)), 1.0f);
            }
            // raya de la posición
            const auto y = r.getBottom() - 6.0f * s - (r.getHeight() - 12.0f * s) * juce::jlimit (0.0f, 1.0f, pos);
            g.setColour (juce::Colour (0xff202020));
            g.drawLine (r.getX() + 2.0f * s, y, r.getRight() - 2.0f * s, y, 3.0f * s);
            bandText (label, x, by + bh - 1, 8);
        };
        wheel (222, 0.5f + 0.5f * wheelPitch, "PITCH");
        wheel (276, wheelMod, "MOD.");
        // Lo añadido: DRIFT, OUTPUT FEEDBACK (la salida a EXTERNAL INPUT, el cable de los músicos), POLY y VOICES
        dashed (g, band (340, by + 4, 470, bh - 8));
        bandText ("NOT ON THE ORIGINAL", 352, by + 18, 9, MmLook::addition, false);
        bandText ("DRIFT", 510, by + 66, 9);
        bandText ("OUTPUT", 590, by + 24, 9); bandText ("FEEDBACK", 590, by + 54, 9);
        bandText ("POLY", 680, by + 16, 9); bandText ("ON", 710, by + 46, 8);
        bandText ("VOICES", 760, by + 66, 9);
        // Listón con la insignia (marca en texto, sin logotipo)
        g.setColour (juce::Colour (0xff101010));
        g.fillRoundedRectangle (band (1260, by + 8, 180, bh - 16), 3.0f * s);
        g.setColour (juce::Colour (0xff888888));
        g.drawRoundedRectangle (band (1260, by + 8, 180, bh - 16), 3.0f * s, 1.0f);
        g.setColour (juce::Colour (0xffe8e4d8));
        g.setFont (v.badgeSerif ? juce::Font (juce::FontOptions ("Georgia", 22.0f * s, juce::Font::plain))
                                : juce::Font (juce::FontOptions ("Arial", 15.0f * s, juce::Font::bold)));
        g.drawText (v.badge, band (1260, by + 8, 180, bh - 16), juce::Justification::centred, false);
        if (model == 0)
            bandText ("MODEL C  PROTOTYPE", 1350, by + bh - 6, 8);
    }

    void resized() override
    {
        sx = (float) getWidth() / designW;
        sy = (float) getHeight() / designH;
        s = juce::jmin (sx, sy);
        for (size_t i = 0; i < controls.size(); ++i)
        {
            const auto& pl = places[i];
            auto& c = *controls[i];
            c.s = s;
            // Centro: foto -> diseño (o diseño, en la banda inferior); tamaño con s (los mandos no se deforman)
            const auto cx = pl.band ? pl.x : kOx + pl.x * kPx, cy = pl.band ? pl.y : kOy + pl.y * kPy;
            const auto centre = juce::Point<float> (cx * sx, cy * sy);
            juce::Rectangle<float> r;
            switch (pl.kind)
            {
                case MmControl::Kind::rocker:  r = pl.band ? juce::Rectangle<float> (38.0f * s, 18.0f * s) : juce::Rectangle<float> (88.0f * kPx * s, 42.0f * kPx * s); break;
                case MmControl::Kind::rockerV: r = juce::Rectangle<float> (42.0f * kPx * s, 88.0f * kPx * s); break;
                case MmControl::Kind::pointer: r = juce::Rectangle<float> (2.4f * pl.r * (pl.band ? 1.0f : kPx) * s, 2.4f * pl.r * (pl.band ? 1.0f : kPx) * s); break;
                default:                       r = juce::Rectangle<float> (2.2f * pl.r * (pl.band ? 1.0f : kPx) * s, 2.2f * pl.r * (pl.band ? 1.0f : kPx) * s); break;
            }
            c.setBounds (r.withCentre (centre).toNearestInt());
        }
    }

    // Fondo sin función (arrastrar desplaza el rack): todo lo que no es un mando
    bool inertAt (juce::Point<int>) const override { return true; }

private:
    // Foto (2576 x 659) -> diseño: el panel ocupa x 14..1586 e y 8..417 del diseño
    static constexpr float kOx = 14.0f, kOy = 8.0f, kPanelW = designW - 28.0f, kPx = kPanelW / 2576.0f;
    static constexpr float kPanelH = 659.0f * 1600.0f / 2576.0f, kPy = kPanelH / 659.0f;

    struct Place { float x, y, r; MmControl::Kind kind; bool band; };

    void dashed (juce::Graphics& g, juce::Rectangle<float> r) const
    {
        juce::Path p, d;
        p.addRoundedRectangle (r, 4.0f * s);
        const float dash[] = { 5.0f * s, 3.0f * s };
        juce::PathStrokeType (1.2f * s).createDashedStroke (d, p, dash, 2);
        g.setColour (MmLook::addition);
        g.fillPath (d);
    }

    // Icono de forma de onda, como la serigrafía del selector: triángulo, tri-saw (Osc 3: sierra invertida), sierra, cuadrada,
    // pulso ancho y estrecho
    void waveIcon (juce::Graphics& g, juce::Point<float> c, int i, int set) const
    {
        const auto u = 5.2f * kPx * s * 1.6f;
        const auto x0 = c.x - 2.0f * u, y0 = c.y - u, y1 = c.y + u, x4 = x0 + 4.0f * u;
        juce::Path p;
        p.startNewSubPath (x0, y1);
        switch (i)
        {
            case 0: p.lineTo (c.x, y0); p.lineTo (x4, y1); break;
            case 1:
                if (set == 1) { p.lineTo (x0, y0); p.lineTo (x4, y1); }
                else { p.lineTo (c.x, y0); p.lineTo (c.x + u, c.y); p.lineTo (x4, y0); p.lineTo (x4, y1); }
                break;
            case 2: p.lineTo (x4, y0); p.lineTo (x4, y1); break;
            case 3: p.lineTo (x0, y0); p.lineTo (c.x, y0); p.lineTo (c.x, y1); p.lineTo (x4, y1); break;
            case 4: p.lineTo (x0, y0); p.lineTo (x0 + 1.2f * u, y0); p.lineTo (x0 + 1.2f * u, y1); p.lineTo (x4, y1); break;
            default: p.lineTo (x0, y0); p.lineTo (x0 + 0.6f * u, y0); p.lineTo (x0 + 0.6f * u, y1); p.lineTo (x4, y1); break;
        }
        g.setColour (MmLook::silk);
        g.strokePath (p, juce::PathStrokeType (1.4f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void applyModel()
    {
        model = juce::jlimit (0, 2, (int) koni.apvts.getRawParameterValue ("mmModel")->load());
        for (auto& c : controls)
        {
            c->look = &MmLook::variant (model);
            c->repaint();
        }
        repaint();
    }

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada
        for (auto& c : controls)
            c->refresh();
        // VOICES solo actúa con POLY: atenuado al 35 % en Mono, como los mandos sin efecto
        if (voicesCtl != nullptr)
            voicesCtl->setAlpha (koni.apvts.getRawParameterValue ("mmPoly")->load() > 0.5f ? 1.0f : 0.35f);
        if ((int) koni.apvts.getRawParameterValue ("mmModel")->load() != model)
            applyModel();
        const auto ov = koni.getMinimoogOverload() > 0.5f;
        const auto wp = koni.getWheelPitch(), wm = koni.getWheelMod();
        if (ov != overload)
        {
            overload = ov;
            repaint (juce::Rectangle<float> ((kOx + 1420.0f * kPx) * sx, (kOy + 190.0f * kPy) * sy, 90.0f * kPx * sx, 80.0f * kPy * sy).toNearestInt());
        }
        if (std::abs (wp - wheelPitch) > 1.0e-3f || std::abs (wm - wheelMod) > 1.0e-3f)
        {
            wheelPitch = wp;
            wheelMod = wm;
            repaint (juce::Rectangle<float> (190.0f * sx, (kOy + kPanelH) * sy, 120.0f * sx, (designH - kOy - kPanelH) * sy).toNearestInt());
        }
    }

    KoniSynthProcessor& koni;
    std::vector<std::unique_ptr<MmControl>> controls;
    std::vector<Place> places;
    MmControl* voicesCtl = nullptr; // VOICES: se atenúa sin POLY
    float sx = 1.0f, sy = 1.0f, s = 1.0f, wheelPitch = 0.0f, wheelMod = 0.0f;
    int model = 1;
    bool overload = false;
};
