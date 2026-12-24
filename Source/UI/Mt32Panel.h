// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, tras UI/N64Panel.h y antes de UI/Editor.h, dentro de la misma unidad de compilación;
// usa las declaraciones previas (JUCE, Params, Displays: Mt32Lcd, ChipPanel: ChipControl, ChipButton, ChipTheme, ChipLook,
// RackSurface, WheelGate, ParamMenu). No es una cabecera independiente.
#pragma once

//==============================================================================
// Panel del motor Roland MT-32 con la disposición del frontal del aparato (maqueta aprobada: User/MT-32/Panel/mockup-rack.html;
// fotos en User/MT-32/Panel/ref). Diseño de 1600 x 470 px, escalado al módulo como los de las consolas.
// Arriba, el frontal: ventana ahumada con la marca en texto (sin logotipo), MULTI TIMBRE SOUND MODULE y el modelo (MT-32 o
// CM-32L según MODEL o la ROM elegida), el LCD de 20 caracteres con MIDI MESSAGE (Mt32Lcd); PART 1-5 / RHYTHM (3 x 2);
// SOUND GROUP / SOUND; VOLUME / MASTER VOLUME; y la perilla SELECT/VOLUME, que mueve lo del botón elegido, como en el aparato.
// Abajo, en recuadros discontinuos, lo que no está en el aparato: lista de programas con nombre, juego de ROM, salida, MIDI
// y los modos "nice" de Munt (todos apagados por defecto: el aparato real).
// LED: MIDI MESSAGE es un monitor (verde, MonitorLed), aunque en el aparato sea rojo. Colores fijos: no siguen el skin.

namespace Mt32Look
{
    using C = juce::Colour;
    inline const C face1 { 0xff1d1d20 }, face2 { 0xff151517 }, caseTop { 0xff2c2c2f }, smoke1 { 0xff0c0c0e }, smoke2 { 0xff050506 },
                   silk { 0xffc9c9c6 }, silk2 { 0xffa9a9a6 }, brand { 0xffd8d8d4 }, model { 0xffe4e4e0 }, btn1 { 0xff3a3a3e },
                   btn2 { 0xff232326 }, chosen { 0xffe8e8e4 }, addition { 0xffb08a4a }, additionText { 0xffc99a52 },
                   phos1 { 0xff0d1a12 }, phos2 { 0xff132419 }, phosOn { 0xff7dffb0 }, phosDim { 0xff3f7a58 }, phosBar { 0xff1d3b29 };

    // body, body2, edge, block, blockEdge, trim, accent, silk, silk2, cap1, cap2, btn, btnSel, btnText, screen, screenText,
    // led, vent, ventDark, lcd, lcdInk, addition
    inline const ChipTheme& theme()
    {
        static const ChipTheme t { face2, face1, C (0xff3a3a3e), face1, C (0xff3a3a3e), C (0xff000000), silk, silk, silk2,
                                   C (0xff3c3c40), C (0xff111113), C (0xff2e2e32), C (0xff6a6a72), chosen, C (0xff0a0a0c), phosOn,
                                   C (0xffff3b2f), C (0xff2c2c30), C (0xff1a1a1d), C (0xff0a0a0c), phosOn, addition };
        return t;
    }

    // Tecla del frontal: cuadrada, gris oscuro; la elegida con el marco claro (la maqueta: el aparato no lleva LED en ellas)
    inline void key (juce::Graphics& g, juce::Rectangle<float> r, bool chosenKey, float s)
    {
        g.setGradientFill (juce::ColourGradient (btn1, 0.0f, r.getY(), btn2, 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 3.0f * s);
        g.setColour (chosenKey ? chosen : juce::Colours::black);
        g.drawRoundedRectangle (r.reduced (chosenKey ? 1.2f * s : 0.5f), 3.0f * s, chosenKey ? 2.5f * s : 1.0f);
    }
}

class Mt32Panel : public juce::Component, public RackSurface, private juce::Timer
{
public:
    static constexpr float designW = 1600.0f, designH = 470.0f;

    std::function<void()> onRoms; // lo pone el editor: menú ROMs... (estado, carpeta, abrir, volver a buscar)

    explicit Mt32Panel (KoniSynthProcessor& p) : koni (p), lcd (p), list (*this)
    {
        using K = ChipControl::Kind;
        const auto& T = Mt32Look::theme();
        const auto add = [this, &T] (const juce::String& id, K k, float x, float y, float w, float h, const juce::String& title = {},
                                     const juce::String& extra = " Not on the original.") -> ChipControl&
        {
            auto& c = *controls.emplace_back (std::make_unique<ChipControl> (koni, id, k, paramTooltip (koni.apvts, id) + extra));
            c.theme = &T;
            c.title = title;
            c.pointer = juce::Colour (0xffd8d8d4);
            addAndMakeVisible (c);
            places.push_back ({ x, y, w, h });
            return c;
        };

        addAndMakeVisible (lcd);
        // Munt solo escribe en la pantalla principal el volumen master ("1 2 3 4 5 R |vol:100", Display.cpp, Mode_MAIN): con
        // VOLUME elegido, y 1,5 s tras cualquier cambio del volumen de la parte, el campo tras '|' (7 caracteres) pasa a ser el
        // de la parte del teclado: "P1: 80" o, en Rhythm, "R:  80". Con MULTI no (los volúmenes son los del .mid). Los demás
        // textos de Munt (cambio de programa, mensajes SysEx) no se tocan
        lcd.transform = [this] (const juce::String& t)
        {
            const auto showPart = function == volume || juce::Time::getMillisecondCounter() < partVolumeShownUntil;
            if (! showPart || intValue ("mt32Multi") == 1 || t.length() != 20 || t.substring (12, 17) != "|vol:")
                return t;
            const auto tag = intValue ("mt32Mode") == 1 ? juce::String ("R:  ") : "P" + juce::String (juce::jlimit (1, 5, intValue ("mt32Part"))) + ": ";
            return t.substring (0, 13) + tag + juce::String (juce::jlimit (0, 100, intValue ("mt32PartVolume"))).paddedLeft (' ', 3);
        };

        // PART 1-5 / RHYTHM y las cuatro teclas de función
        for (int i = 0; i < 6; ++i)
            addAndMakeVisible (*partKeys.emplace_back (std::make_unique<PartKey> (*this, i)));
        for (int i = 0; i < 4; ++i)
            addAndMakeVisible (*fnKeys.emplace_back (std::make_unique<FnKey> (*this, i)));
        addAndMakeVisible (select);
        addAndMakeVisible (list);

        // Lo que no está en el aparato
        auto& model = add ("mt32Model", K::segV, 446, 318, 146, 62);
        model.labels = { "MT-32 (1987)", "CM-32L (1989)" };
        modelControl = &model;
        add ("mt32Rom", K::knob, 636, 294, 108, 132, "ROM");
        add ("mt32Reverb", K::toggle, 800, 330, 110, 22);
        add ("mt32Dac", K::knob, 904, 294, 100, 132, "DAC");
        add ("mt32Multi", K::toggle, 1046, 330, 110, 22);
        add ("mt32Queue", K::knob, 1132, 294, 92, 132, "MIDI QUEUE");
        add ("mt32MidiDelay", K::knob, 1234, 294, 92, 132, "MIDI DELAY");
        add ("mt32NiceAmp", K::toggle, 1462, 306, 110, 22);
        add ("mt32NicePan", K::toggle, 1462, 342, 110, 22);
        add ("mt32NiceMix", K::toggle, 1462, 378, 110, 22);

        romsButton.text = juce::String::fromUTF8 ("ROMs\xe2\x80\xa6");
        romsButton.theme = &T;
        romsButton.setTooltip ("ROMs...: the Roland ROMs (control + PCM) are not included. Put yours in a folder and choose it here; "
                               "they are recognised by size and SHA-1 (MT-32 v1.04-2.07, CM-32L, LAPC-I; halves are merged). Not on the original.");
        romsButton.onClick = [this] { if (onRoms) onRoms(); };
        addAndMakeVisible (romsButton);

        timerCallback();
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
        using namespace Mt32Look;
        const auto box = [this] (float x, float y, float w, float h) { return juce::Rectangle<float> (x * sx, y * sy, w * sx, h * sy); };
        // Texto con la línea base en y (como en la maqueta SVG); x según j: borde izquierdo, centro o borde derecho
        const auto text = [&] (const juce::String& str, float x, float baseline, float px, juce::Colour c, float width,
                               juce::Justification j = juce::Justification::centredLeft, bool italic = false)
        {
            g.setColour (c);
            g.setFont (italic ? ChipLook::font (px * s).italicised() : ChipLook::font (px * s));
            const auto w = width * sx, h = px * s * 1.5f, y = (baseline - 0.36f * px) * sy;
            const auto left = j == juce::Justification::centred ? x * sx - 0.5f * w : j == juce::Justification::centredRight ? x * sx - w : x * sx;
            g.drawFittedText (str, juce::Rectangle<float> (left, y - 0.5f * h, w, h).toNearestInt(), j, 1, 0.7f);
        };
        const auto u8 = [] (const char* str) { return juce::String::fromUTF8 (str); };
        const auto dashed = [&] (float x, float y, float w, float h, const juce::String& title)
        {
            juce::Path p, d;
            p.addRoundedRectangle (box (x, y, w, h), 4.0f * s);
            const float dash[] = { 6.0f * s, 4.0f * s };
            juce::PathStrokeType (1.4f * s).createDashedStroke (d, p, dash, 2);
            g.setColour (addition);
            g.fillPath (d);
            text (u8 ("NOT ON THE ORIGINAL \xc2\xb7 ") + title, x + 10, y + 16, 12, additionText, w - 14);
        };

        // ---- Caja: tapa, frontal y la banda de abajo
        const auto all = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff101012));
        g.fillRoundedRectangle (all, 8.0f * s);
        g.setColour (caseTop);
        g.fillRect (box (0, 0, 1600, 16).withTrimmedTop (4.0f));
        g.setGradientFill (juce::ColourGradient (face1, 0.0f, 16.0f * sy, face2, 0.0f, 252.0f * sy, false));
        g.fillRect (box (0, 16, 1600, 236));
        g.setColour (juce::Colour (0xff2c2c30));
        g.fillRect (box (0, 252, 1600, 4));
        g.setColour (juce::Colour (0xff3a3a3e));
        g.drawRoundedRectangle (all.reduced (0.5f), 8.0f * s, 1.0f);

        // ---- Ventana ahumada: marca, rótulo y modelo; el LCD es Mt32Lcd
        g.setGradientFill (juce::ColourGradient (smoke1, 0.0f, 30.0f * sy, smoke2, 0.0f, 238.0f * sy, false));
        g.fillRoundedRectangle (box (20, 30, 740, 208), 4.0f * s);
        g.setColour (juce::Colour (0xff2c2c30));
        g.drawRoundedRectangle (box (20, 30, 740, 208), 4.0f * s, 1.0f);
        text ("Roland", 44, 84, 40, juce::Colour (0xffecece8), 220, juce::Justification::centredLeft, true);
        text ("MULTI TIMBRE", 250, 62, 15, brand, 200);
        text ("SOUND MODULE", 250, 81, 15, brand, 200);
        text (modelName, 740, 82, 44, model, 260, juce::Justification::centredRight, true);
        if (! hasMachine)
            text ("no ROMs: see ROMs...", 48, 228, 11, juce::Colour (0xff8c8c88), 400);

        // ---- PART con su corchete; números y RHYTHM bajo las teclas
        text ("PART", 904, 50, 14, silk, 80, juce::Justification::centred);
        g.setColour (silk);
        g.fillRect (box (800, 44.5f, 80, 1.5f));
        g.fillRect (box (928, 44.5f, 80, 1.5f));
        const char* partNames[] = { "1", "2", "3", "4", "5", "RHYTHM" };
        for (int i = 0; i < 6; ++i)
            text (partNames[i], 832.0f + 72.0f * (float) (i % 3), i < 3 ? 132.0f : 218.0f, 14, silk, 90, juce::Justification::centred);

        // ---- Rótulos de las teclas de función y de la perilla
        text ("SOUND GROUP", 1104, 72, 13, silk, 150, juce::Justification::centred);
        text ("SOUND", 1104, 160, 13, silk, 150, juce::Justification::centred);
        text ("VOLUME", 1242, 72, 13, silk, 150, juce::Justification::centred);
        text ("MASTER VOLUME", 1242, 160, 13, silk, 150, juce::Justification::centred);
        text ("SELECT/VOLUME", 1460, 52, 13, silk, 200, juce::Justification::centred);
        text ("turns the function lit on the left", 1460, 222, 11, silk2, 240, juce::Justification::centred);

        // ---- Lo añadido
        dashed (20, 266, 400, 190, "PROGRAM LIST");
        dashed (432, 266, 340, 190, "ROM SET");
        text ("MODEL", 446, 310, 12, silk, 120);
        text (u8 ("folder \xc2\xb7 open \xc2\xb7 rescan"), 446, 446, 11, silk2, 150);
        dashed (784, 266, 236, 190, "OUTPUT");
        text ("REVERB", 800, 312, 12, silk, 100);
        text ("Auto = as the unit (Gen 1 on v1.x)", 800, 446, 11, silk2, 214);
        dashed (1032, 266, 300, 190, "MIDI");
        text ("MULTI", 1046, 312, 12, silk, 100);
        text ("channels as", 1046, 374, 11, silk2, 90);
        text ("they come", 1046, 389, 11, silk2, 90);
        text (u8 ("events \xc2\xb7 cable"), 1180, 446, 11, silk2, 140);
        dashed (1344, 266, 236, 190, "NICE");
        text ("AMP RAMP", 1356, 322, 12, silk, 104);
        text ("PANNING", 1356, 358, 12, silk, 104);
        text ("PARTIAL MIX", 1356, 394, 12, silk, 104);
        text ("all OFF = the real unit", 1356, 446, 11, silk2, 214);
    }

    void resized() override
    {
        sx = (float) getWidth() / designW;
        sy = (float) getHeight() / designH;
        s = juce::jmin (sx, sy);
        for (size_t i = 0; i < controls.size(); ++i)
        {
            const auto& pl = places[i];
            controls[i]->s = s;
            controls[i]->setBounds (scaled (pl.x, pl.y, pl.w, pl.h));
        }
        lcd.setBounds (juce::Rectangle<float> (40.0f * sx, 100.0f * sy, 712.0f * sx, 116.0f * sy).toNearestInt());
        for (int i = 0; i < 6; ++i)
            partKeys[(size_t) i]->setBounds (scaled (806.0f + 72.0f * (float) (i % 3), i < 3 ? 60.0f : 146.0f, 52, 52));
        const std::pair<float, float> fnAt[] = { { 1050.0f, 80.0f }, { 1050.0f, 168.0f }, { 1188.0f, 80.0f }, { 1188.0f, 168.0f } };
        for (int i = 0; i < 4; ++i)
            fnKeys[(size_t) i]->setBounds (scaled (fnAt[i].first, fnAt[i].second, 108, 40));
        select.setBounds (scaled (1394, 70, 132, 132));
        list.setBounds (juce::Rectangle<float> (30.0f * sx, 292.0f * sy, 380.0f * sx, 154.0f * sy).toNearestInt());
        romsButton.s = s;
        romsButton.setBounds (scaled (446, 392, 146, 34));
    }

    // Fondo sin función (arrastrar desplaza el rack): todo lo que no es un mando
    bool inertAt (juce::Point<int>) const override { return true; }

private:
    struct Place { float x, y, w, h; };

    juce::RangedAudioParameter& param (const char* id) const { return *koni.apvts.getParameter (id); }
    int intValue (const char* id) const { return juce::roundToInt (koni.apvts.getRawParameterValue (id)->load()); }
    void setInt (const char* id, int v)
    {
        auto& p = param (id);
        VlLook::setGesture (p, p.convertTo0to1 ((float) v));
    }

    //==========================================================================
    // PART 1-5 (Keys = Part con esa parte) y RHYTHM (Keys = Rhythm): radio, la elegida con el marco claro
    struct PartKey : juce::Component, juce::SettableTooltipClient
    {
        PartKey (Mt32Panel& o, int i) : owner (o), index (i)
        {
            menu = std::make_unique<ParamMenu> (o.koni.apvts, i < 5 ? "mt32Part" : "mt32Mode", *this);
            setTooltip (i < 5 ? "PART " + juce::String (i + 1) + ": your keyboard plays part " + juce::String (i + 1)
                                    + " of the MT-32 (MIDI channel " + juce::String (i + 2) + "), with SOUND and VOLUME. "
                                    "Dimmed with MULTI on (channels as they come)."
                              : juce::String ("RHYTHM: your keyboard plays the drum kit (MIDI channel 10). Dimmed with MULTI on."));
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
        }
        bool chosen() const
        {
            const auto rhythm = owner.intValue ("mt32Mode") == 1;
            return index == 5 ? rhythm : ! rhythm && owner.intValue ("mt32Part") == index + 1;
        }
        void paint (juce::Graphics& g) override { Mt32Look::key (g, getLocalBounds().toFloat().reduced (1.0f), chosen(), owner.s); }
        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu())
                return;
            if (index == 5)
                owner.setInt ("mt32Mode", 1);
            else
            {
                owner.setInt ("mt32Mode", 0);
                owner.setInt ("mt32Part", index + 1);
            }
        }
        Mt32Panel& owner;
        int index;
        std::unique_ptr<ParamMenu> menu;
    };

    //==========================================================================
    // SOUND GROUP, SOUND, VOLUME, MASTER VOLUME: eligen qué mueve SELECT/VOLUME (estado del panel, no es un parámetro; al
    // abrir, SOUND). Clic derecho: el menú del parámetro que mueven
    enum Function { soundGroup, sound, volume, master };
    static const char* functionParam (int f) { return f == volume ? "mt32PartVolume" : f == master ? "mt32MasterVolume" : "mt32Program"; }

    struct FnKey : juce::Component, juce::SettableTooltipClient
    {
        FnKey (Mt32Panel& o, int f) : owner (o), function (f)
        {
            menu = std::make_unique<ParamMenu> (o.koni.apvts, functionParam (f), *this);
            static const char* tips[] = {
                "SOUND GROUP: SELECT/VOLUME jumps to the first sound of the next or previous group (Piano, Organ, Brass... read "
                "from your control ROM).",
                "SOUND: SELECT/VOLUME steps through the 128 sounds of the part your keyboard plays (Program).",
                "VOLUME: SELECT/VOLUME sets the volume of the part your keyboard plays (or of the rhythm part), 0-100 as on the "
                "display; sent as MIDI volume. Default 80.",
                "MASTER VOLUME: SELECT/VOLUME sets the overall level, 0-100 (system memory). Default 100." };
            setTooltip (tips[f]);
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
        }
        void paint (juce::Graphics& g) override { Mt32Look::key (g, getLocalBounds().toFloat().reduced (1.0f), owner.function == function, owner.s); }
        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu())
                return;
            owner.function = function;
            for (auto& k : owner.fnKeys)
                k->repaint();
        }
        Mt32Panel& owner;
        int function;
        std::unique_ptr<ParamMenu> menu;
    };

    //==========================================================================
    // SELECT/VOLUME: perilla sin topes. Arrastrar en vertical (12 px por paso) o la rueda (con el mando armado) mueve un paso
    // de lo elegido con las teclas de función; la raya gira 30° por paso
    struct SelectKnob : juce::Component, juce::SettableTooltipClient
    {
        explicit SelectKnob (Mt32Panel& o) : owner (o)
        {
            WheelGate::enable (*this);
            o.koni.midiLearn.takePanelClicks(); // pasos que llegaron sin el panel: se descartan
            setTooltip ("SELECT/VOLUME: turns what the lit key on its left chooses (SOUND GROUP, SOUND, VOLUME or MASTER VOLUME). "
                        "Drag up or down, or use the mouse wheel. Right-click: MIDI Learn (a knob of the controller turns it "
                        "step by step).");
        }
        void paint (juce::Graphics& g) override
        {
            const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
            const auto r = getLocalBounds().toFloat();
            const auto c = r.getCentre();
            const auto sc = owner.s;
            const auto radius = 54.0f * sc;
            g.setColour (Mt32Look::silk2);
            for (int i = 0; i < 12; ++i) // escala de puntos alrededor
            {
                const auto a = juce::MathConstants<float>::twoPi * (float) i / 12.0f;
                g.fillEllipse (juce::Rectangle<float> (4.4f * sc, 4.4f * sc).withCentre (c + juce::Point<float> (std::sin (a), -std::cos (a)) * (radius + 10.0f * sc)));
            }
            const auto dial = juce::Rectangle<float> (2.0f * radius, 2.0f * radius).withCentre (c);
            if (WheelGate::armed (*this))
            {
                g.setColour (Mt32Look::silk.withAlpha (0.3f));
                g.fillEllipse (dial.expanded (5.0f * sc));
            }
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3c3c40), dial.getX() + 0.4f * dial.getWidth(), dial.getY() + 0.35f * dial.getHeight(),
                                                     juce::Colour (0xff111113), dial.getRight(), dial.getBottom(), true));
            g.fillEllipse (dial);
            g.setColour (juce::Colours::black);
            g.drawEllipse (dial, 1.5f * sc);
            g.setColour (juce::Colour (0xff2a2a2e)); // estrías
            for (int i = 0; i < 36; ++i)
            {
                const auto a = juce::MathConstants<float>::twoPi * (float) i / 36.0f;
                const juce::Point<float> u (std::sin (a), -std::cos (a));
                g.drawLine (juce::Line<float> (c + u * (radius - 13.0f * sc), c + u * (radius - 7.0f * sc)), 2.0f * sc);
            }
            const auto a = juce::degreesToRadians (-135.0f + 30.0f * (float) turns);
            g.setColour (juce::Colour (0xffd8d8d4));
            g.drawLine (juce::Line<float> (c, c + juce::Point<float> (std::sin (a), -std::cos (a)) * (radius - 10.0f * sc)), 3.0f * sc);
            if (learning())
            {
                g.setColour (Skin::c (0xffffb000));
                g.drawRect (getLocalBounds().toFloat().reduced (1.0f), 2.0f);
            }
        }
        void mouseDown (const juce::MouseEvent& e) override
        {
            dragSteps = 0;
            if (! e.mods.isPopupMenu())
                return;
            // MIDI Learn (MidiLearn::panelMt32Select): el CC se toma como diferencia, como un encoder del FM-1
            juce::PopupMenu m;
            m.addSectionHeader (MidiLearn::panelName (MidiLearn::panelMt32Select));
            addMidiLearnItems (m, owner.koni.midiLearn, MidiLearn::panelBase + MidiLearn::panelMt32Select);
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this));
        }
        bool learning() const { return owner.koni.midiLearn.learning.load() == MidiLearn::panelBase + MidiLearn::panelMt32Select; }
        // Pasos que llegan del CC asignado (Mt32Panel::timerCallback); marco ámbar mientras espera el CC
        void tick()
        {
            const auto clicks = juce::jlimit (-64, 64, owner.koni.midiLearn.takePanelClicks());
            for (int i = 0; i < std::abs (clicks); ++i)
                step (clicks > 0 ? 1 : -1);
            if (learning() != shownLearning)
            {
                shownLearning = learning();
                repaint();
            }
        }
        bool shownLearning = false;
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu())
                return;
            const auto target = -e.getDistanceFromDragStartY() / 12;
            while (dragSteps != target)
                step (target > dragSteps ? 1 : -1);
        }
        void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
        {
            if (! WheelGate::armed (*this) || w.deltaY == 0.0f)
            {
                juce::Component::mouseWheelMove (e, w); // sin armar: la rueda desplaza el rack
                return;
            }
            step (w.deltaY > 0.0f ? 1 : -1);
        }
        void step (int dir)
        {
            dragSteps += dir;
            turns += dir;
            owner.turn (dir);
            repaint();
        }
        Mt32Panel& owner;
        int turns = 0, dragSteps = 0;
    };

    // Un paso de SELECT/VOLUME sobre lo elegido. SOUND GROUP: al primer sonido del grupo siguiente; hacia atrás, al primero
    // del grupo actual si no se está en él, si no al del anterior (supuesto: el manual no lo detalla). Sin ROM (sin nombres
    // de grupo), de 8 en 8
    void turn (int dir)
    {
        if (function == volume || function == master)
        {
            const auto* id = functionParam (function);
            setInt (id, juce::jlimit (0, 100, intValue (id) + dir));
            return;
        }
        const auto current = juce::jlimit (0, 127, intValue ("mt32Program") - 1);
        auto next = current + dir;
        if (function == soundGroup)
        {
            const auto same = [this] (int a, int b) { return groups.size() == 128 && groups[a].isNotEmpty() ? groups[a] == groups[b] : a / 8 == b / 8; };
            const auto startOf = [&] (int p) { while (p > 0 && same (p - 1, p)) --p; return p; };
            if (dir > 0)
            {
                next = current;
                while (next < 128 && same (next, current))
                    ++next;
            }
            else
            {
                const auto start = startOf (current);
                next = start < current ? start : (start > 0 ? startOf (start - 1) : 0);
            }
        }
        if (next >= 0 && next < 128 && next != current)
            setInt ("mt32Program", next + 1);
    }

    //==========================================================================
    // Lista de programas con nombre (de la memoria del aparato): 6 filas alrededor del elegido; clic elige, la rueda (con la
    // lista armada) recorre. Clic derecho: el menú del parámetro (Reset, valor, MIDI Learn)
    struct ProgramList : juce::Component, juce::SettableTooltipClient
    {
        explicit ProgramList (Mt32Panel& o) : owner (o)
        {
            menu = std::make_unique<ParamMenu> (o.koni.apvts, "mt32Program", *this);
            WheelGate::enable (*this);
            setTooltip (paramTooltip (o.koni.apvts, "mt32Program") + " Click a row to choose it; drag the bar, click its track or use the "
                        "wheel to browse the 128 without changing the sound. Not on the original.");
        }
        static constexpr int rows = 6, count = 128;

        // Vista propia: se navega (barra, rueda) sin cambiar el programa; cuando el programa cambia (clic, SELECT, preset,
        // automatización) la vista lo sigue con dos filas por encima
        int top = 0, followed = -1;
        void follow()
        {
            const auto current = owner.intValue ("mt32Program") - 1;
            if (current != followed)
            {
                followed = current;
                top = juce::jlimit (0, count - rows, current - 2);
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

        // Geometría (px): filas a la izquierda, barra de 16 px de diseño a la derecha; el cursor mide al menos 22 px
        float sc() const { return owner.s; }
        juce::Rectangle<float> track() const
        {
            const auto r = getLocalBounds().toFloat();
            return { r.getRight() - 20.0f * sc(), r.getY() + 5.0f * sc(), 16.0f * sc(), r.getHeight() - 10.0f * sc() };
        }
        float thumbH() const { return juce::jmax (22.0f * sc(), track().getHeight() * (float) rows / (float) count); }
        juce::Rectangle<float> thumb() const
        {
            const auto tr = track();
            const auto travel = tr.getHeight() - thumbH();
            return { tr.getX(), tr.getY() + travel * (float) top / (float) (count - rows), tr.getWidth(), thumbH() };
        }
        float rowH() const { return ((float) getHeight() - 8.0f * sc()) / (float) rows; }

        void paint (juce::Graphics& g) override
        {
            const Skin::ScreenScope screenScope; // pantalla o aparato: sus colores, también en el skin claro
            using namespace Mt32Look;
            follow();
            const auto r = getLocalBounds().toFloat();
            const auto u = sc();
            g.setGradientFill (juce::ColourGradient (phos1, 0.0f, 0.0f, phos2, 0.0f, r.getBottom(), false));
            g.fillRoundedRectangle (r, 3.0f * u);
            g.setColour (WheelGate::armed (*this) ? phosDim : juce::Colours::black);
            g.drawRoundedRectangle (r.reduced (0.5f), 3.0f * u, 1.0f);
            const auto current = owner.intValue ("mt32Program") - 1;
            for (int k = 0; k < rows; ++k)
            {
                const auto p = top + k;
                const auto row = juce::Rectangle<float> (r.getX() + 4.0f * u, r.getY() + 4.0f * u + rowH() * (float) k, r.getWidth() - 30.0f * u, rowH());
                const auto name = owner.names.size() == count ? owner.names[p] : juce::String();
                const auto label = juce::String (p + 1) + " - " + (name.isNotEmpty() ? name : juce::String ("(name from your ROM)"));
                if (p == current)
                {
                    g.setColour (phosBar);
                    g.fillRect (row);
                }
                else if (p == hoverRow)
                {
                    g.setColour (phosBar.withAlpha (0.35f));
                    g.fillRect (row);
                }
                g.setColour (p == current ? phosOn : phosDim);
                g.setFont (ChipLook::mono ((p == current ? 16.0f : 13.0f) * u));
                g.drawText (label, row.withTrimmedLeft (8.0f * u), juce::Justification::centredLeft, true);
            }
            // Barra: carril, marca del programa elegido (si queda fuera de la vista, se ve dónde está) y cursor
            const auto tr = track();
            g.setColour (juce::Colour (0xff0a120d));
            g.fillRoundedRectangle (tr, 4.0f * u);
            g.setColour (phosDim.withAlpha (0.5f));
            g.drawRoundedRectangle (tr, 4.0f * u, 1.0f);
            const auto travel = tr.getHeight() - thumbH();
            const auto markY = tr.getY() + travel * (float) juce::jlimit (0, count - rows, current - 2) / (float) (count - rows) + 0.5f * thumbH();
            g.setColour (phosOn);
            g.fillRect (tr.getX() + 2.0f * u, markY - 1.0f * u, tr.getWidth() - 4.0f * u, 2.0f * u);
            const auto th = thumb().reduced (2.0f * u, 1.0f * u);
            g.setColour (dragging || overThumb ? phosOn : phosDim);
            g.fillRoundedRectangle (th, 3.0f * u);
            g.setColour (juce::Colour (0xff0a120d));
            for (int k = -1; k <= 1; ++k) // estrías del cursor
                g.fillRect (th.getX() + 3.0f * u, th.getCentreY() + (float) k * 4.0f * u - 0.5f * u, th.getWidth() - 6.0f * u, 1.0f * u);
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu())
                return;
            follow();
            if (e.position.x >= track().getX() - 4.0f * sc())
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
            const auto k = juce::jlimit (0, rows - 1, (int) ((e.position.y - 4.0f * sc()) / rowH()));
            owner.setInt ("mt32Program", top + k + 1);
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (! dragging)
                return;
            const auto tr = track();
            const auto travel = juce::jmax (1.0f, tr.getHeight() - thumbH());
            scrollTo (juce::roundToInt ((e.position.y - grabOffset - tr.getY()) / travel * (float) (count - rows)));
        }
        void mouseUp (const juce::MouseEvent&) override
        {
            dragging = false;
            repaint();
        }
        void mouseMove (const juce::MouseEvent& e) override
        {
            const auto onBar = e.position.x >= track().getX() - 4.0f * sc();
            const auto over = onBar && thumb().contains (e.position.withX (thumb().getCentreX()));
            const auto row = onBar ? -1 : top + juce::jlimit (0, rows - 1, (int) ((e.position.y - 4.0f * sc()) / rowH()));
            setMouseCursor (onBar ? juce::MouseCursor::NormalCursor : juce::MouseCursor::PointingHandCursor);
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
            // Rueda armada: desplaza la vista 3 filas por muesca; el programa no cambia hasta hacer clic
            follow();
            scrollTo (top + (w.deltaY > 0.0f ? -3 : 3));
        }
        Mt32Panel& owner;
        std::unique_ptr<ParamMenu> menu;
        bool dragging = false, overThumb = false;
        float grabOffset = 0.0f;
        int hoverRow = -1;
    };

    // Posición con sx / sy; tamaño con s, centrado en el rectángulo de diseño (los mandos no se deforman)
    juce::Rectangle<int> scaled (float x, float y, float w, float h) const
    {
        const auto c = juce::Point<float> ((x + 0.5f * w) * sx, (y + 0.5f * h) * sy);
        return juce::Rectangle<float> (w * s, h * s).withCentre (c).toNearestInt();
    }

    // Modelo serigrafiado: el de la ROM elegida (1-9 MT-32, 10-11 CM-32L, 12 CM-32LN: Layout.h, mt32Rom) o, con Auto, MODEL
    juce::String currentModelName() const
    {
        const auto rom = intValue ("mt32Rom");
        if (rom == 0)
            return intValue ("mt32Model") == 1 ? "CM-32L" : "MT-32";
        return rom <= 9 ? "MT-32" : rom <= 11 ? "CM-32L" : "CM-32LN";
    }

    void timerCallback() override
    {
        for (auto& c : controls)
            c->refresh();
        select.tick();
        // Volumen de la parte cambiado (VOLUME + SELECT, menú, automatización, preset): 1,5 s en el LCD; el primer tick no cuenta
        if (const auto pv = intValue ("mt32PartVolume"); pv != shownPartVolume)
        {
            if (shownPartVolume >= 0)
                partVolumeShownUntil = juce::Time::getMillisecondCounter() + 1500;
            shownPartVolume = pv;
        }
        // Estado que pinta el panel: modelo, ROM presente; teclas y lista según los parámetros
        const auto name = currentModelName();
        const auto has = koni.hasMt32Machine();
        if (name != modelName || has != hasMachine)
        {
            modelName = name;
            hasMachine = has;
            repaint();
        }
        const auto version = has ? koni.getMt32ProgramNamesVersion() : 0u;
        if (version != namesVersion)
        {
            namesVersion = version;
            names = has ? koni.getMt32ProgramNames() : juce::StringArray();
            groups = has ? koni.getMt32ProgramGroups() : juce::StringArray();
            list.repaint();
        }
        const auto state = intValue ("mt32Mode") * 1000 + intValue ("mt32Part") * 100 + intValue ("mt32Program") + (intValue ("mt32Multi") << 12)
                         + (intValue ("mt32Rom") << 14);
        if (state != shownState)
        {
            shownState = state;
            // Atenuados como updateInert: con MULTI el teclado no se enruta (PART, RHYTHM, la lista); en Rhythm la lista no
            // actúa; una ROM concreta fija el modelo
            const auto multi = intValue ("mt32Multi") == 1, rhythm = intValue ("mt32Mode") == 1;
            for (auto& k : partKeys)
            {
                k->setAlpha (multi ? 0.35f : 1.0f);
                k->repaint();
            }
            list.setAlpha (multi || rhythm ? 0.35f : 1.0f);
            list.repaint();
            modelControl->setAlpha (intValue ("mt32Rom") != 0 ? 0.35f : 1.0f);
        }
    }

    KoniSynthProcessor& koni;
    std::vector<std::unique_ptr<ChipControl>> controls;
    std::vector<Place> places;
    ChipControl* modelControl = nullptr;
    Mt32Lcd lcd;
    std::vector<std::unique_ptr<PartKey>> partKeys;
    std::vector<std::unique_ptr<FnKey>> fnKeys;
    SelectKnob select { *this };
    ProgramList list;
    ChipButton romsButton;
    juce::StringArray names, groups;
    juce::String modelName;
    bool hasMachine = false;
    MissingFrame romsMissing { romsButton, [this] { return ! hasMachine; } };
    juce::uint32 namesVersion = ~0u;
    int function = sound, shownState = -1;
    int shownPartVolume = -1;            // para mostrar en el LCD un cambio del volumen de la parte (lcd.transform)
    juce::uint32 partVolumeShownUntil = 0;
    float sx = 1.0f, sy = 1.0f, s = 1.0f;
};
