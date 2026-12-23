// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (JUCE ya incluido). No es una cabecera independiente.
#pragma once

// Panel del motor OPL: los operadores con sus registros nativos (columnas OP1..OP4, portadoras resaltadas; OP3/OP4 solo en
// modo de 4 operadores del OPL3)
class OplPanel : public juce::Component, private juce::Timer
{
public:
    explicit OplPanel (KoniSynthProcessor& p) : koni (p)
    {
        auto& s = p.apvts;
        // Conexión: 2 operadores (FM o AM, con Algorithm) o 4 operadores (OPL3); bloqueado en la que admite el modelo
        header.withHeaderControl ({}, connection, connection.preferredWidth())
              .withKnob (s, "oplAlgorithm", "Algorithm").withKnob (s, "oplFeedback", "Feedback");
        addAndMakeVisible (header);
        diagram.setJustificationType (juce::Justification::centredLeft);
        diagram.setFont (juce::FontOptions (13.0f));
        diagram.setMinimumHorizontalScale (0.7f);
        addAndMakeVisible (diagram);
        addAndMakeVisible (algorithm);
        for (int i = 0; i < 4; ++i)
        {
            auto& c = columns[(size_t) i];
            const auto pre = "opl" + juce::String (i + 1);
            c.title.setText ("OP" + juce::String (i + 1), juce::dontSendNotification);
            c.title.setJustificationType (juce::Justification::centred);
            c.title.setFont (juce::FontOptions (18.0f));
            addAndMakeVisible (c.title);
            const auto add = [&] (const char* field, const char* text, Knob::Style st = Knob::Style::rotary)
            {
                c.knobs.push_back (std::make_unique<Knob> (s, pre + field, text, st));
                addAndMakeVisible (*c.knobs.back());
            };
            // Fila 1: nivel, frecuencia, escalado; 2: envolvente (sliders); 3: forma de onda; interruptores AM VIB EGT KSR
            add ("Tl", "TL"); add ("Mult", "MULT"); add ("Ksl", "KSL");
            add ("Ar", "AR", Knob::Style::vertical); add ("Dr", "DR", Knob::Style::vertical);
            add ("Sl", "SL", Knob::Style::vertical); add ("Rr", "RR", Knob::Style::vertical);
            add ("Wave", "WAVE");
            c.env = std::make_unique<StageEnvView> (s, EngineEnv::oplOperator (i + 1));
            addAndMakeVisible (*c.env);
            static const char* flagNames[4][2] = { { "Am", "AM" }, { "Vib", "VIB" }, { "Egt", "EGT" }, { "Ksr", "KSR" } };
            for (size_t f = 0; f < 4; ++f)
            {
                auto& b = c.flags[f];
                b.setButtonText (flagNames[f][1]);
                c.attachments[f] = std::make_unique<APVTS::ButtonAttachment> (s, pre + flagNames[f][0], b);
                b.setTooltip (paramTooltip (s, pre + flagNames[f][0]));
                c.menus[f] = std::make_unique<ParamMenu> (s, pre + flagNames[f][0], b);
                addAndMakeVisible (b);
            }
        }
        startTimerHz (5);
        timerCallback();
    }

    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < 4; ++i)
        {
            const auto used = i < (fourOp ? 4 : 2);
            g.setColour (i >= 2 && shownModel != 2 ? Skin::black().withAlpha (0.04f) // no existe en este chip (solo OPL3)
                         : ! used ? Skin::black().withAlpha (0.12f)
                                : carrier[(size_t) i] ? Skin::c (0xff42a2c8).withAlpha (0.22f) : Skin::black().withAlpha (0.3f));
            g.fillRoundedRectangle (columnArea (i).toFloat(), 0.0f);
        }
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop (130);
        header.setBounds (top.removeFromLeft (260));
        top.reduce (16, 0);
        diagram.setBounds (top.removeFromBottom (18)); // conexiones en texto bajo el diagrama
        algorithm.setBounds (top);
        r.removeFromTop (8);
        grid = r;
        for (int i = 0; i < 4; ++i)
        {
            auto b = columnArea (i).reduced (4);
            auto& c = columns[(size_t) i];
            c.title.setBounds (b.removeFromTop (26));
            const auto envH = 130;
            const auto rowH = (b.getHeight() - 34 - envH - 8) / 4;
            auto row = [&] (int first, int count, int height)
            {
                auto line = b.removeFromTop (height);
                const auto w = line.getWidth() / count;
                for (int k = 0; k < count; ++k)
                    c.knobs[(size_t) (first + k)]->setBounds (line.removeFromLeft (w));
            };
            row (0, 3, rowH);          // TL MULT KSL
            row (3, 4, rowH * 2);      // AR DR SL RR
            c.env->setBounds (b.removeFromTop (envH).reduced (4, 0));
            b.removeFromTop (8);
            auto flagRow = b.removeFromTop (34);
            const auto fw = flagRow.getWidth() / 4;
            for (auto& f : c.flags) f.setBounds (flagRow.removeFromLeft (fw).reduced (2, 4));
            row (7, 1, b.getHeight()); // WAVE
        }
    }

private:
    juce::Rectangle<int> columnArea (int i) const
    {
        const auto w = grid.getWidth() / 4;
        return { grid.getX() + i * w, grid.getY(), w, grid.getHeight() };
    }

    void timerCallback() override
    {
        if (! isShowing()) return; // oculto (otro motor, bloque plegado) o ventana minimizada: nada que mostrar
        auto& s = koni.apvts;
        const auto four = (int) s.getRawParameterValue ("oplModel")->load() == 2 && s.getRawParameterValue ("oplFourOp")->load() > 0.5f;
        auto alg = juce::jlimit (0, 3, (int) s.getRawParameterValue ("oplAlgorithm")->load());
        if (! four) alg &= 1;
        // OPL2 y OPL3 en Multitimbral (driver DMX): solo 2 operadores; OPLL / VRC7: el instrumento User es siempre FM
        const auto model = (int) s.getRawParameterValue ("oplModel")->load();
        const auto opll = model >= 3; // oplModel: 0 OPL, 1 OPL2, 2 OPL3, 3 OPLL, 4 VRC7
        connection.setTexts (opll ? "FM" : "FM/AM", "4-Op");
        connection.setLock (model == 2 && s.getRawParameterValue ("oplGm")->load() < 0.5f ? -1 : 0);
        // OP3 y OP4 solo existen en el OPL3. En los demás chips se ven casi borrados (12 %), para distinguirlos del OPL3 en
        // 2 operadores, donde se pueden activar con 4-Op y quedan deshabilitados sin más
        const auto hasFourOps = model == 2;
        for (int k = 0; k < 4; ++k) // WAVE: el OPL (YM3526) solo tiene seno
            if (k < 2 || hasFourOps)
                columns[(size_t) k].knobs[7]->setAlpha (model == 0 ? 0.35f : 1.0f);
        if (alg == shownAlgorithm && four == fourOp && model == shownModel)
            return;
        shownAlgorithm = alg;
        fourOp = four;
        shownModel = model;
        for (int k = 2; k < 4; ++k)
        {
            auto& c = columns[(size_t) k];
            const auto a = hasFourOps ? 1.0f : 0.12f;
            c.title.setText ("OP" + juce::String (k + 1) + (hasFourOps ? "" : " (OPL3 only)"), juce::dontSendNotification);
            c.title.setAlpha (hasFourOps ? 1.0f : 0.35f);
            for (auto& kn : c.knobs) kn->setAlpha (a);
            for (auto& f : c.flags) f.setAlpha (a);
        }
        diagram.setText ((four ? "4-operator algorithm " : "2-operator connection ") + juce::String (alg) + ":   "
                         + OplEngine::describe (four, alg) + "   (feedback on OP1)", juce::dontSendNotification);
        algorithm.setGraph (AlgorithmGraph::opl (four, alg));
        const auto mask = OplEngine::carrierMask (four, alg);
        for (int k = 0; k < 4; ++k)
        {
            carrier[(size_t) k] = ((mask >> k) & 1) != 0;
            const auto used = k < (four ? 4 : 2);
            auto& c = columns[(size_t) k];
            for (auto& kn : c.knobs) kn->setEnabled (used);
            for (auto& f : c.flags) f.setEnabled (used);
            c.env->setEnabled (used);
            c.env->setAlpha (used ? 1.0f : k >= 2 && ! hasFourOps ? 0.12f : 0.35f);
        }
        repaint();
    }

    struct Column
    {
        juce::Label title;
        std::vector<std::unique_ptr<Knob>> knobs;
        std::array<juce::ToggleButton, 4> flags;
        std::array<std::unique_ptr<APVTS::ButtonAttachment>, 4> attachments;
        std::array<std::unique_ptr<ParamMenu>, 4> menus;
        std::unique_ptr<StageEnvView> env; // envolvente del operador con los tiempos del chip
    };

    KoniSynthProcessor& koni;
    SlideSwitch connection { koni.apvts, "oplFourOp", "FM/AM", "4-Op" }; // antes que header (componente de su cabecera)
    Section header { "OPL" };
    juce::Label diagram;
    AlgorithmDiagram algorithm; // cajas y conexiones del algoritmo (UI/AlgorithmDiagram.h)
    std::array<Column, 4> columns;
    std::array<bool, 4> carrier {};
    juce::Rectangle<int> grid;
    int shownAlgorithm = -1, shownModel = -1;
    bool fourOp = false;
};
